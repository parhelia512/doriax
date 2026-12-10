#pragma once

#include "../ScriptRuntimeHandle.h"
#include "ecs/Entity.h"

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <typeindex>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace doriax { class Scene; }

namespace doriax::NativeBinding {

struct Object {
    std::type_index type = typeid(void);
    const void* pointer = nullptr;
    std::shared_ptr<const void> owner;
    bool readOnly = false;
};

using NativeObject = Object;
struct ScriptInstance { ScriptRuntimeHandle handle; };
struct VmValue { uintptr_t value = 0; };

struct Value {
    using Array = std::vector<Value>;
    using Map = std::vector<std::pair<Value, Value>>;
    using Callback = std::function<Value(const Array&)>;
    std::variant<std::monostate, bool, int64_t, double, std::string, Object, Array, Map,
                 Callback, ScriptInstance, VmValue> data;
};

using Callback = Value::Callback;
struct RetainedCallback { Callback callback; std::string tag; };
struct SyncAccess { Scene* scene = nullptr; Entity entity{}; RetainedCallback access; };
struct InvocationAdapter {
    ScriptType scriptType = ScriptType::PYTHON;
    std::function<RetainedCallback(const Value&, const std::string*)> retainRpc;
    std::function<SyncAccess(const Value&, const std::string&, const std::string*)> retainSync;
};
struct Arguments : Value::Array {
    using Value::Array::Array;
    Arguments() = default;
    Arguments(const Value::Array& values) : Value::Array(values) {}
    Arguments(Value::Array&& values) : Value::Array(std::move(values)) {}
    const InvocationAdapter* adapter = nullptr;
};

struct Overload {
    std::function<int(const Value&, const Arguments&)> score;
    std::function<Value(const Value&, const Arguments&)> call;
};
struct Function {
    std::vector<Overload> overloads;
    int score(const Value& self, const Arguments& args) const;
    Value invoke(const Value& self, const Arguments& args) const;
};
struct Property { Function get, set; };
struct Scope {
    std::map<std::string, Scope> namespaces;
    std::map<std::string, Function> functions;
    std::map<std::string, Property> properties;
    std::map<std::string, Value> constants;
};
struct Class {
    std::string name;
    std::vector<std::string> path;
    std::type_index type = typeid(void), base = typeid(void);
    Function constructor;
    Scope instance, statics;
    const void* (*upcast)(const void*) = nullptr;
};
struct Registry {
    Scope globals;
    std::vector<Class> classes;
    const Class* find(std::type_index type) const;
    Class* find(std::type_index type);
};

const Registry& registry();
Value entityReference(Scene* scene, Entity entity, const std::string& typeName);
const void* castObject(const Object& object, std::type_index type, bool writable, int* distance = nullptr);

// Script objects own values passed to wrap, and borrow pointers unless a caller attaches an owner.
template<class T> Value wrap(T&& value) {
    using U = std::decay_t<T>;
    if constexpr (std::is_same_v<U, Value> || std::is_same_v<U, Object> ||
                  std::is_same_v<U, Value::Array> || std::is_same_v<U, Value::Map> ||
                  std::is_same_v<U, Callback> || std::is_same_v<U, ScriptInstance> ||
                  std::is_same_v<U, VmValue> || std::is_same_v<U, std::string> ||
                  std::is_same_v<U, bool>) {
        if constexpr (std::is_same_v<U, Value>) return std::forward<T>(value);
        else return Value{std::forward<T>(value)};
    } else if constexpr (std::is_same_v<U, std::nullptr_t>) {
        return {};
    } else if constexpr (std::is_enum_v<U> || std::is_integral_v<U>) {
        return Value{static_cast<int64_t>(value)};
    } else if constexpr (std::is_floating_point_v<U>) {
        return Value{static_cast<double>(value)};
    } else if constexpr (std::is_convertible_v<U, const char*>) {
        return value ? Value{std::string(value)} : Value{};
    } else if constexpr (std::is_pointer_v<U>) {
        using P = std::remove_pointer_t<U>;
        return value ? Value{Object{typeid(std::remove_cv_t<P>), value, {}, std::is_const_v<P>}} : Value{};
    } else {
        auto owner = std::make_shared<U>(std::forward<T>(value));
        return Value{Object{typeid(U), owner.get(), owner, false}};
    }
}

template<class T> T* unwrap(const Value& value) {
    const auto* object = std::get_if<Object>(&value.data);
    if (!object) return nullptr;
    const auto* pointer = static_cast<const std::remove_const_t<T>*>(
        castObject(*object, typeid(T), !std::is_const_v<T>));
    return const_cast<T*>(pointer);
}

} // namespace doriax::NativeBinding
