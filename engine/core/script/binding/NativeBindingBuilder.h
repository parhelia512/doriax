#pragma once

#include "NativeBindings.h"

#include <array>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <unordered_map>

namespace doriax::NativeBinding {
namespace Detail {

template<class T> using Plain = std::remove_cv_t<std::remove_reference_t<T>>;
template<class T> struct Vector : std::false_type {};
template<class T, class A> struct Vector<std::vector<T, A>> : std::true_type { using Element = T; };
template<class T> struct Array : std::false_type {};
template<class T, size_t N> struct Array<std::array<T, N>> : std::true_type { using Element = T; static constexpr size_t length = N; };
template<class T, size_t N> struct Array<T[N]> : Array<std::array<T, N>> {};
template<class T> struct Map : std::false_type {};
template<class K, class V, class... Rest> struct Map<std::map<K, V, Rest...>> : std::true_type {};
template<class K, class V, class... Rest> struct Map<std::unordered_map<K, V, Rest...>> : std::true_type {};
template<class T> struct Optional : std::false_type {};
template<class T> struct Optional<std::optional<T>> : std::true_type { using Element = T; };
template<class T> struct Shared : std::false_type {};
template<class T> struct Shared<std::shared_ptr<T>> : std::true_type { using Element = T; };
template<class T> struct Callable : std::false_type {};
template<class R, class... A> struct Callable<std::function<R(A...)>> : std::true_type {};
template<class T> constexpr bool String = std::is_same_v<T, std::string> || std::is_same_v<T, std::string_view> || std::is_same_v<T, const char*>;
template<class T> constexpr bool Inline = std::is_arithmetic_v<T> || std::is_enum_v<T> || String<T> ||
    Vector<T>::value || Map<T>::value || Array<T>::value || Optional<T>::value || Callable<T>::value ||
    std::is_same_v<T, Value>;

template<class T> Value encode(T&& value, const Value* self = nullptr);
template<class T> decltype(auto) decode(const Value& value);
template<class T> int match(const Value& value);

inline bool nil(const Value& value) { return std::holds_alternative<std::monostate>(value.data); }
inline bool addScore(int& total, int score) {
    if (score < 0) return false;
    total += score;
    return true;
}

template<class T> int matchObject(const Value& value, bool writable) {
    const auto* object = std::get_if<Object>(&value.data);
    int distance = 0;
    return object && castObject(*object, typeid(T), writable, &distance) ? distance : -1;
}

template<class T> int match(const Value& value) {
    using U = Plain<T>;
    if constexpr (std::is_same_v<U, Value>) return 20;
    else if constexpr (Optional<U>::value) {
        if (nil(value)) return 1;
        const int score = match<typename Optional<U>::Element>(value);
        return score < 0 ? -1 : score + 1;
    } else if constexpr (std::is_same_v<U, bool>) return std::holds_alternative<bool>(value.data) ? 0 : -1;
    else if constexpr (std::is_enum_v<U>) return match<std::underlying_type_t<U>>(value);
    else if constexpr (std::is_integral_v<U>) {
        const auto* number = std::get_if<int64_t>(&value.data);
        if (!number) return -1;
        if constexpr (std::is_unsigned_v<U>) {
            if (*number < 0 || static_cast<uint64_t>(*number) > std::numeric_limits<U>::max()) return -1;
        } else if (*number < std::numeric_limits<U>::lowest() || *number > std::numeric_limits<U>::max()) return -1;
        return 0;
    } else if constexpr (std::is_floating_point_v<U>) {
        if (std::holds_alternative<double>(value.data)) return 0;
        return std::holds_alternative<int64_t>(value.data) ? 1 : -1;
    } else if constexpr (String<U>) return std::holds_alternative<std::string>(value.data) ? 0 : -1;
    else if constexpr (Callable<U>::value) return std::holds_alternative<Callback>(value.data) ? 0 : nil(value) ? 4 : -1;
    else if constexpr (Vector<U>::value || Array<U>::value) {
        const auto* items = std::get_if<Value::Array>(&value.data);
        if (!items) return -1;
        using Traits = std::conditional_t<Vector<U>::value, Vector<U>, Array<U>>;
        if constexpr (Array<U>::value) if (items->size() != Traits::length) return -1;
        int score = 0;
        for (const auto& item : *items) if (!addScore(score, match<typename Traits::Element>(item))) return -1;
        return score;
    } else if constexpr (Map<U>::value) {
        const auto* items = std::get_if<Value::Map>(&value.data);
        if (!items) return -1;
        int score = 0;
        for (const auto& item : *items) {
            if (!addScore(score, match<typename U::key_type>(item.first)) ||
                !addScore(score, match<typename U::mapped_type>(item.second))) return -1;
        }
        return score;
    } else if constexpr (std::is_pointer_v<U>) {
        if (nil(value)) return 4;
        using P = std::remove_pointer_t<U>;
        return matchObject<P>(value, !std::is_const_v<P>);
    } else if constexpr (Shared<U>::value) {
        if (nil(value)) return 4;
        using P = typename Shared<U>::Element;
        const auto* object = std::get_if<Object>(&value.data);
        return object && object->owner ? matchObject<P>(value, !std::is_const_v<P>) : -1;
    } else return matchObject<U>(value, std::is_lvalue_reference_v<T> && !std::is_const_v<std::remove_reference_t<T>>);
}

template<class T> struct CallbackCodec;
template<class R, class... A> struct CallbackCodec<std::function<R(A...)>> {
    using Function = std::function<R(A...)>;
    static Function from(const Value& value) {
        if (nil(value)) return {};
        auto callback = std::get<Callback>(value.data);
        return [callback = std::move(callback)](A... args) -> R {
            Value result = callback(Value::Array{encode(std::forward<A>(args))...});
            if constexpr (!std::is_void_v<R>) {
                static_assert(!std::is_reference_v<R>, "A script callback cannot return a C++ reference");
                if (match<R>(result) < 0) return R{};
                return decode<R>(result);
            }
        };
    }
    template<size_t... I> static Value invoke(const Function& fn, const Value::Array& args, std::index_sequence<I...>) {
        if (args.size() != sizeof...(A) || ((match<A>(args[I]) < 0) || ...))
            throw std::invalid_argument("invalid native callback arguments");
        if constexpr (std::is_void_v<R>) { fn(decode<A>(args[I])...); return {}; }
        else return encode(fn(decode<A>(args[I])...));
    }
    static Value to(const Function& fn) {
        if (!fn) return {};
        return Value{Callback([fn](const Value::Array& args) { return invoke(fn, args, std::index_sequence_for<A...>{}); })};
    }
};

template<class T> decltype(auto) decode(const Value& value) {
    using U = Plain<T>;
    if constexpr (std::is_same_v<U, Value>) return value;
    else if constexpr (Optional<U>::value) {
        return nil(value) ? U{} : U{decode<typename Optional<U>::Element>(value)};
    } else if constexpr (std::is_same_v<U, bool>) return std::get<bool>(value.data);
    else if constexpr (std::is_enum_v<U> || std::is_integral_v<U>) return static_cast<U>(std::get<int64_t>(value.data));
    else if constexpr (std::is_floating_point_v<U>) {
        if (const auto* number = std::get_if<double>(&value.data)) return static_cast<U>(*number);
        return static_cast<U>(std::get<int64_t>(value.data));
    } else if constexpr (std::is_same_v<U, std::string>) return std::get<std::string>(value.data);
    else if constexpr (std::is_same_v<U, std::string_view>) return std::string_view(std::get<std::string>(value.data));
    else if constexpr (std::is_same_v<U, const char*>) return std::get<std::string>(value.data).c_str();
    else if constexpr (Callable<U>::value) return CallbackCodec<U>::from(value);
    else if constexpr (Vector<U>::value || Array<U>::value) {
        using Traits = std::conditional_t<Vector<U>::value, Vector<U>, Array<U>>;
        const auto& args = std::get<Value::Array>(value.data);
        if constexpr (Vector<U>::value) {
            U result;
            result.reserve(args.size());
            for (const auto& item : args) result.emplace_back(decode<typename Traits::Element>(item));
            return result;
        } else {
            std::array<typename Traits::Element, Traits::length> result{};
            for (size_t i = 0; i < args.size(); ++i) result[i] = decode<typename Traits::Element>(args[i]);
            return result;
        }
    } else if constexpr (Map<U>::value) {
        U result;
        for (const auto& item : std::get<Value::Map>(value.data))
            result.emplace(decode<typename U::key_type>(item.first), decode<typename U::mapped_type>(item.second));
        return result;
    } else if constexpr (Shared<U>::value) {
        if (nil(value)) return U{};
        const auto& object = std::get<Object>(value.data);
        return U(object.owner, unwrap<typename Shared<U>::Element>(value));
    } else if constexpr (std::is_pointer_v<U>) return unwrap<std::remove_pointer_t<U>>(value);
    else {
        using P = std::conditional_t<std::is_lvalue_reference_v<T>, std::remove_reference_t<T>, const U>;
        return *unwrap<P>(value);
    }
}

inline void retain(Value& result, const Value& source) {
    auto* target = std::get_if<Object>(&result.data);
    if (target && !target->owner) {
        if (const auto* object = std::get_if<Object>(&source.data)) target->owner = object->owner;
    }
}

template<class T> Value encode(T&& value, const Value* self) {
    using U = Plain<T>;
    if constexpr (Vector<U>::value || Array<U>::value) {
        Value::Array items;
        for (const auto& item : value) items.emplace_back(encode(item));
        return Value{std::move(items)};
    } else if constexpr (Map<U>::value) {
        Value::Map items;
        for (const auto& item : value) items.emplace_back(encode(item.first), encode(item.second));
        return Value{std::move(items)};
    } else if constexpr (Optional<U>::value) return value ? encode(*value) : Value{};
    else if constexpr (Shared<U>::value) {
        auto result = wrap(value.get());
        if (auto* object = std::get_if<Object>(&result.data)) object->owner = value;
        return result;
    } else if constexpr (Callable<U>::value) return CallbackCodec<U>::to(value);
    else if constexpr (std::is_same_v<U, std::string_view>) return wrap(std::string(value));
    else if constexpr (std::is_pointer_v<U> && !String<U>) {
        auto result = wrap(value);
        if (self) retain(result, *self);
        return result;
    } else if constexpr (std::is_class_v<U> && !Inline<U> && std::is_lvalue_reference_v<T>) {
        if (self) {
            const auto* receiver = std::get_if<Object>(&self->data);
            auto result = wrap(std::addressof(value));
            retain(result, *self);
            if (auto* object = std::get_if<Object>(&result.data)) object->readOnly |= receiver && receiver->readOnly;
            return result;
        }
        if constexpr (std::is_copy_constructible_v<U>) return wrap(value);
        else return wrap(std::addressof(value));
    } else return wrap(std::forward<T>(value));
}

template<class T> struct Signature : Signature<decltype(&T::operator())> {};
template<class R, class... A> struct Signature<R(A...)> { using Tuple = std::tuple<A...>; };
template<class R, class... A> struct Signature<R(*)(A...)> : Signature<R(A...)> {};
template<class R, class... A> struct Signature<R(*)(A...) noexcept> : Signature<R(A...)> {};
template<class C, class R, class... A> struct Signature<R(C::*)(A...)> : Signature<R(A...)> { using Self = C*; };
template<class C, class R, class... A> struct Signature<R(C::*)(A...) const> : Signature<R(A...)> { using Self = const C*; };
template<class C, class R, class... A> struct Signature<R(C::*)(A...) noexcept> : Signature<R(C::*)(A...)> {};
template<class C, class R, class... A> struct Signature<R(C::*)(A...) const noexcept> : Signature<R(C::*)(A...) const> {};

inline const Value& argument(const Arguments& args, size_t i) {
    static const Value missing;
    return i < args.size() ? args[i] : missing;
}

template<size_t Offset, class Tuple, size_t... I> int matchArgs(const Arguments& args, std::index_sequence<I...>) {
    if (args.size() > sizeof...(I)) return -1;
    int score = 0;
    const bool matched = ((
        (I < args.size() || Optional<Plain<std::tuple_element_t<Offset + I, Tuple>>>::value) &&
        addScore(score, match<std::tuple_element_t<Offset + I, Tuple>>(argument(args, I)))) && ...);
    return matched ? score : -1;
}

template<class F, class... A> Value call(const Value* owner, F fn, A&&... args) {
    using R = std::invoke_result_t<F, A...>;
    if constexpr (std::is_void_v<R>) {
        std::invoke(fn, std::forward<A>(args)...);
        return {};
    } else return encode(std::invoke(fn, std::forward<A>(args)...), owner);
}

template<bool Instance, size_t Offset, class F, class Tuple, size_t... I>
Overload makeCall(F fn, std::index_sequence<I...> indices) {
    return {
        [indices](const Value& self, const Arguments& args) {
            int score = matchArgs<Offset, Tuple>(args, indices);
            if (score < 0) return -1;
            if constexpr (std::is_member_function_pointer_v<F>) {
                if (nil(self) || !addScore(score, match<typename Signature<F>::Self>(self))) return -1;
            } else if constexpr (Instance) {
                if (nil(self) || !addScore(score, match<std::tuple_element_t<0, Tuple>>(self))) return -1;
            }
            return score;
        },
        [fn](const Value& self, const Arguments& args) {
            if constexpr (std::is_member_function_pointer_v<F>) {
                using S = typename Signature<F>::Self;
                return call(&self, fn, decode<S>(self), decode<std::tuple_element_t<I, Tuple>>(argument(args, I))...);
            } else if constexpr (Instance) {
                return call(&self, fn, decode<std::tuple_element_t<0, Tuple>>(self),
                            decode<std::tuple_element_t<1 + I, Tuple>>(argument(args, I))...);
            } else return call(nullptr, fn, decode<std::tuple_element_t<I, Tuple>>(argument(args, I))...);
        }
    };
}

template<bool Instance, class F> Overload makeCall(F fn) {
    using Tuple = typename Signature<F>::Tuple;
    constexpr size_t offset = Instance && !std::is_member_function_pointer_v<F> ? 1 : 0;
    return makeCall<Instance, offset, F, Tuple>(fn, std::make_index_sequence<std::tuple_size_v<Tuple> - offset>{});
}

template<class T, class Tuple, size_t... I> Overload makeConstructor(std::index_sequence<I...> indices) {
    return {
        [indices](const Value&, const Arguments& args) { return matchArgs<0, Tuple>(args, indices); },
        [](const Value&, const Arguments& args) {
            auto value = std::make_shared<T>(decode<std::tuple_element_t<I, Tuple>>(argument(args, I))...);
            return Value{Object{typeid(T), value.get(), value, false}};
        }
    };
}

template<class C, class T> Overload fieldGet(T C::*field) {
    return {
        [](const Value& self, const Arguments& args) { return args.empty() ? matchObject<C>(self, false) : -1; },
        [field](const Value& self, const Arguments&) {
            if (const auto* object = std::get_if<Object>(&self.data); object && object->readOnly)
                return encode(unwrap<const C>(self)->*field, &self);
            return encode(unwrap<C>(self)->*field, &self);
        }
    };
}

template<class C, class T> void fieldSet(Function& fn, T C::*field) {
    if constexpr (std::is_array_v<T> && !std::is_const_v<std::remove_extent_t<T>> &&
                  std::is_copy_assignable_v<std::remove_extent_t<T>>) {
        fn.overloads.push_back({
            [](const Value& self, const Arguments& args) {
                const int score = matchObject<C>(self, true);
                return score < 0 || args.size() != 1 ? -1 : match<T>(args[0]);
            },
            [field](const Value& self, const Arguments& args) {
                auto values = decode<T>(args[0]);
                auto& target = unwrap<C>(self)->*field;
                for (size_t i = 0; i < values.size(); ++i) target[i] = std::move(values[i]);
                return Value{};
            }
        });
    } else if constexpr (!std::is_array_v<T> && std::is_assignable_v<T&, decltype(decode<T>(std::declval<const Value&>()))>) {
        fn.overloads.push_back(makeCall<true>([field](C& self, T value) { self.*field = std::move(value); }));
    }
}

} // namespace Detail

class Builder;
template<class T> class ClassBuilder;

template<class Parent> class NamespaceBuilder {
public:
    NamespaceBuilder(Parent parent, Scope& scope) : parent(std::move(parent)), scope(&scope) {}
    template<class V> NamespaceBuilder& addVariable(const char* name, V&& value) {
        scope->constants.insert_or_assign(name, Detail::encode(std::forward<V>(value)));
        return *this;
    }
    template<class... F> NamespaceBuilder& addFunction(const char* name, F... fn) {
        (scope->functions[name].overloads.push_back(Detail::makeCall<false>(fn)), ...);
        return *this;
    }
    Parent endNamespace() const { return parent; }
private:
    Parent parent;
    Scope* scope;
};

class Builder {
public:
    explicit Builder(Registry& registry) : target(&registry) {}
    NamespaceBuilder<Builder> beginNamespace(const char* name) { return {*this, target->globals.namespaces[name]}; }
    template<class V> Builder& addVariable(const char* name, V&& value) {
        target->globals.constants.insert_or_assign(name, Detail::encode(std::forward<V>(value)));
        return *this;
    }
    template<class... F> Builder& addFunction(const char* name, F... fn) {
        (target->globals.functions[name].overloads.push_back(Detail::makeCall<false>(fn)), ...);
        return *this;
    }
    template<class T> ClassBuilder<T> beginClass(const char* name);
    template<class T, class Base> ClassBuilder<T> deriveClass(const char* name);
private:
    Registry* target;
};

template<class T> class ClassBuilder {
public:
    ClassBuilder(Builder parent, Class& descriptor) : parent(parent), descriptor(&descriptor) {}
    template<class... S> ClassBuilder& addConstructor() {
        (addOneConstructor<S>(), ...);
        return *this;
    }
    template<class... F> ClassBuilder& addFunction(const char* name, F... fn) {
        (descriptor->instance.functions[name].overloads.push_back(Detail::makeCall<true>(fn)), ...);
        return *this;
    }
    template<class... F> ClassBuilder& addStaticFunction(const char* name, F... fn) {
        (descriptor->statics.functions[name].overloads.push_back(Detail::makeCall<false>(fn)), ...);
        return *this;
    }
    template<class G> ClassBuilder& addProperty(const char* name, G getter) {
        auto& property = descriptor->instance.properties[name];
        if constexpr (std::is_member_object_pointer_v<G>) {
            property.get.overloads.push_back(Detail::fieldGet(getter));
        } else property.get.overloads.push_back(Detail::makeCall<true>(getter));
        return *this;
    }
    template<class G, class S> ClassBuilder& addProperty(const char* name, G getter, S setter) {
        addProperty(name, getter);
        auto& fn = descriptor->instance.properties[name].set;
        if constexpr (std::is_member_object_pointer_v<S>) Detail::fieldSet(fn, setter);
        else fn.overloads.push_back(Detail::makeCall<true>(setter));
        return *this;
    }
    template<class G> ClassBuilder& addStaticProperty(const char* name, G getter) {
        auto& fn = descriptor->statics.properties[name].get;
        if constexpr (std::is_invocable_v<G>) fn.overloads.push_back(Detail::makeCall<false>(getter));
        else fn.overloads.push_back(Detail::makeCall<false>([getter] { return *getter; }));
        return *this;
    }
    template<class G, class S> ClassBuilder& addStaticProperty(const char* name, G getter, S setter) {
        addStaticProperty(name, getter);
        descriptor->statics.properties[name].set.overloads.push_back(Detail::makeCall<false>(setter));
        return *this;
    }
    NamespaceBuilder<ClassBuilder> beginNamespace(const char* name) { return {*this, descriptor->statics.namespaces[name]}; }
    Builder endClass() const { return parent; }
private:
    template<class S> void addOneConstructor() {
        using Tuple = typename Detail::Signature<S>::Tuple;
        descriptor->constructor.overloads.push_back(Detail::makeConstructor<T, Tuple>(std::make_index_sequence<std::tuple_size_v<Tuple>>{}));
    }
    Builder parent;
    Class* descriptor;
};

template<class T> ClassBuilder<T> Builder::beginClass(const char* name) {
    auto& desc = target->classes.emplace_back();
    desc.name = name;
    desc.type = typeid(T);
    return {*this, desc};
}

template<class T, class Base> ClassBuilder<T> Builder::deriveClass(const char* name) {
    auto builder = beginClass<T>(name);
    auto& desc = target->classes.back();
    desc.base = typeid(Base);
    desc.upcast = [](const void* pointer) -> const void* { return static_cast<const Base*>(static_cast<const T*>(pointer)); };
    return builder;
}

} // namespace doriax::NativeBinding
