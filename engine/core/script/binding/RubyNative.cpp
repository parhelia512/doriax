// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "RubyNative.h"

#include "Engine.h"
#include "Log.h"
#include "Scene.h"
#include "object/EntityHandle.h"
#include "script/RubyBinding.h"
#include "script/ScriptRuntime.h"

#include <mruby/array.h>
#include <mruby/class.h>
#include <mruby/data.h>
#include <mruby/error.h>
#include <mruby/hash.h>
#include <mruby/proc.h>
#include <mruby/string.h>
#include <mruby/variable.h>

#include <algorithm>
#include <exception>
#include <limits>
#include <list>
#include <stdexcept>
#include <string_view>
#include <thread>
#include <unordered_map>

namespace doriax::RubyNative {
namespace {

namespace NB = NativeBinding;

struct CallbackRoot {
    mrb_state* mrb = nullptr;
    mrb_value callable = mrb_nil_value();
    std::uintptr_t owner = 0;
    const std::thread::id thread = std::this_thread::get_id();

    void reset() {
        if (mrb) mrb_gc_unregister(std::exchange(mrb, nullptr), callable);
    }
};

struct Method {
    enum Kind { Instance, Static, Constructor } kind;
    const NB::Class* type;
    const NB::Function* function;
    std::string name;
    bool permitted;
};

struct State {
    bool engineAccess;
    std::uintptr_t owner = 0;
    RClass* methodClass = nullptr;
    std::unordered_map<std::type_index, RClass*> classes;
    std::list<Method> methods;
    std::vector<std::shared_ptr<CallbackRoot>> roots;
};

std::unordered_map<mrb_state*, State> states;

void freeObject(mrb_state*, void* data) { delete static_cast<NB::Object*>(data); }
const mrb_data_type objectType{"Doriax native object", freeObject};

NB::Object* nativeObject(mrb_value value) {
    if (!mrb_data_p(value) || DATA_TYPE(value) != &objectType) return nullptr;
    return static_cast<NB::Object*>(DATA_PTR(value));
}

// Do not let a C++ exception leave an mruby protection frame or an mruby
// longjmp skip cleanup in its caller.
template<class F>
mrb_value protect(mrb_state* mrb, F body, mrb_bool& raised) {
    struct Call { F& body; std::exception_ptr exception; } call{body, {}};
    const auto result = mrb_protect_error(mrb, [](mrb_state* vm, void* data) {
        auto& call = *static_cast<Call*>(data);
        try {
            return call.body(vm);
        } catch (const std::exception&) {
            call.exception = std::current_exception();
            return mrb_nil_value();
        }
    }, &call, &raised);
    if (call.exception) std::rethrow_exception(call.exception);
    return result;
}

class Arena {
public:
    explicit Arena(mrb_state* vm) : mrb(vm), index(mrb_gc_arena_save(vm)) {}
    ~Arena() { mrb_gc_arena_restore(mrb, index); }
private:
    mrb_state* mrb;
    int index;
};

class RuntimeCall {
public:
    RuntimeCall() { RubyBinding::enterRuntimeCall(); }
    ~RuntimeCall() { RubyBinding::leaveRuntimeCall(); }
};

std::string tagFor(mrb_state* mrb, std::uintptr_t owner) {
    return "__doriax_ruby_" + std::to_string(reinterpret_cast<std::uintptr_t>(mrb)) +
           "_" + std::to_string(owner) + "__";
}

void pruneRoots(State& state) {
    auto& roots = state.roots;
    roots.erase(std::remove_if(roots.begin(), roots.end(), [](const auto& root) {
        if (root.use_count() != 1) return false;
        root->reset();
        return true;
    }), roots.end());
}

bool callable(mrb_state* mrb, mrb_value value) {
    const auto* method = states.at(mrb).methodClass;
    return mrb_proc_p(value) || (method && mrb_obj_is_kind_of(mrb, value, const_cast<RClass*>(method)));
}

using RubyCallback = std::function<mrb_value(mrb_state*, mrb_value, const NB::Value::Array&)>;
NB::Callback retain(mrb_state* mrb, mrb_value function, std::uintptr_t owner, RubyCallback invoke) {
    auto& state = states.at(mrb);
    if (!state.engineAccess) throw std::invalid_argument("Callbacks are unavailable during property inspection");
    auto root = std::make_shared<CallbackRoot>();
    root->owner = owner;
    root->callable = function;
    state.roots.push_back(root);
    mrb_gc_register(mrb, function);
    root->mrb = mrb;
    return [root, invoke = std::move(invoke)](const NB::Value::Array& args) -> NB::Value {
        if (root->thread != std::this_thread::get_id() || !root->mrb) return {};
        const auto keepAlive = root;
        auto* vm = keepAlive->mrb;
        RuntimeCall runtime;
        Arena arena(vm);
        const auto previous = setSubscriptionOwner(vm, keepAlive->owner);
        struct RestoreOwner {
            mrb_state* vm;
            std::uintptr_t previous;
            ~RestoreOwner() { setSubscriptionOwner(vm, previous); }
        } restore{vm, previous};
        try {
            mrb_bool raised = false;
            const auto result = protect(vm, [&](mrb_state* state) {
                mrb_gc_protect(state, keepAlive->callable);
                return invoke(state, keepAlive->callable, args);
            }, raised);
            if (!raised) return read(vm, result);
            const auto message = protect(vm, [&](mrb_state* state) {
                return mrb_inspect(state, result);
            }, raised);
            Log::error("Ruby callback: %s", !raised && mrb_string_p(message) ? RSTRING_PTR(message) : "Ruby exception");
        } catch (const std::exception& error) {
            Log::error("Ruby callback: %s", error.what());
        }
        return {};
    };
}

mrb_value callRuby(mrb_state* mrb, mrb_value self, mrb_sym method, const NB::Value::Array& args) {
    std::vector<mrb_value> argv(args.size());
    mrb_bool raised = false;
    const auto result = protect(mrb, [&](mrb_state* state) {
        for (std::size_t i = 0; i < args.size(); ++i) argv[i] = push(state, args[i]);
        return mrb_funcall_argv(state, self, method, static_cast<mrb_int>(argv.size()), argv.data());
    }, raised);
    // Unwind the vector before raising into the outer protected callback.
    if (raised) {
        std::vector<mrb_value>().swap(argv);
        mrb_exc_raise(mrb, result);
    }
    return result;
}

NB::Callback retainCallable(mrb_state* mrb, mrb_value function, std::uintptr_t owner) {
    const auto method = mrb_intern_lit(mrb, "call");
    return retain(mrb, function, owner, [method](mrb_state* vm, mrb_value self, const NB::Value::Array& args) {
        return callRuby(vm, self, method, args);
    });
}

NB::Value readValue(mrb_state* mrb, mrb_value value, unsigned depth) {
    if (depth == 64) throw std::invalid_argument("Ruby array/hash nesting is too deep or cyclic");
    if (mrb_nil_p(value)) return {};
    if (mrb_true_p(value) || mrb_false_p(value)) return NB::wrap(mrb_true_p(value) != 0);
    if (mrb_integer_p(value)) return NB::wrap(mrb_integer(value));
#ifndef MRB_NO_FLOAT
    if (mrb_float_p(value)) return NB::wrap(mrb_float(value));
#endif
    if (mrb_string_p(value)) return NB::wrap(std::string(RSTRING_PTR(value), RSTRING_LEN(value)));
    if (mrb_symbol_p(value)) {
        mrb_int size;
        const char* name = mrb_sym_name_len(mrb, mrb_symbol(value), &size);
        return NB::wrap(std::string(name, size));
    }
    if (const auto* object = nativeObject(value)) {
        auto result = *object;
        result.readOnly |= mrb_frozen_p(mrb_basic_ptr(value)) != 0;
        return NB::wrap(std::move(result));
    }
    if (mrb_array_p(value)) {
        NB::Value::Array array;
        const auto size = RARRAY_LEN(value);
        array.reserve(size);
        for (mrb_int i = 0; i < size; ++i) array.push_back(readValue(mrb, mrb_ary_ref(mrb, value, i), depth + 1));
        return NB::wrap(std::move(array));
    }
    if (mrb_hash_p(value)) {
        struct HashRead { NB::Value::Map map; unsigned depth; } data{{}, depth + 1};
        data.map.reserve(mrb_hash_size(mrb, value));
        mrb_hash_foreach(mrb, mrb_hash_ptr(value), [](mrb_state* vm, mrb_value key, mrb_value item, void* opaque) {
            auto& data = *static_cast<HashRead*>(opaque);
            data.map.emplace_back(readValue(vm, key, data.depth), readValue(vm, item, data.depth));
            return 0;
        }, &data);
        return NB::wrap(std::move(data.map));
    }
    return {};
}

mrb_value rubyArgument(const NB::Value& value) {
    if (const auto* token = std::get_if<NB::VmValue>(&value.data); token && token->value) {
        return *reinterpret_cast<const mrb_value*>(token->value);
    }
    return mrb_nil_value();
}

NB::InvocationAdapter invocationAdapter(mrb_state* mrb) {
    return {
        ScriptType::RUBY,
        [mrb](const NB::Value& value, const std::string* method) -> NB::RetainedCallback {
            const auto target = rubyArgument(value);
            auto owner = subscriptionOwner(mrb);
            NB::Callback callback;
            if (!method) {
                if (const auto* existing = std::get_if<NB::Callback>(&value.data)) callback = *existing;
                else if (callable(mrb, target)) callback = retainCallable(mrb, target, owner);
                else throw std::invalid_argument("Expected a Proc or Method for the RPC callback");
            } else {
                if (const auto id = RubyBinding::instanceId(mrb, target)) owner = id;
                if (mrb_nil_p(target)) throw std::invalid_argument("Expected a Ruby RPC receiver");
                const auto name = mrb_intern(mrb, method->data(), method->size());
                if (!mrb_respond_to(mrb, target, name)) throw std::invalid_argument("Ruby RPC method not found");
                callback = retain(mrb, target, owner, [name](mrb_state* vm, mrb_value self, const NB::Value::Array& args) {
                    return callRuby(vm, self, name, args);
                });
            }
            return {std::move(callback), tagFor(mrb, owner)};
        },
        [mrb](const NB::Value& value, const std::string& field, const std::string* method) -> NB::SyncAccess {
            const auto target = rubyArgument(value);
            if (mrb_nil_p(target)) throw std::invalid_argument("Expected a Ruby script sync receiver");
            auto owner = RubyBinding::instanceId(mrb, target);
            if (!owner) owner = subscriptionOwner(mrb);
            const auto entity = read(mrb, mrb_iv_get(mrb, target, mrb_intern_lit(mrb, "@entity")));
            const auto* handle = NB::unwrap<const EntityHandle>(entity);
            if (!handle || !handle->getScene()) throw std::invalid_argument("Ruby sync receiver has no native entity");
            const auto ivar = field.empty() || field.front() != '@' ? '@' + field : field;
            const auto property = mrb_intern(mrb, ivar.data(), ivar.size());
            const auto changed = method ? mrb_intern(mrb, method->data(), method->size()) : 0;
            if (changed && !mrb_respond_to(mrb, target, changed)) throw std::invalid_argument("Ruby sync change method not found");
            auto callback = retain(mrb, target, owner, [property, changed](mrb_state* vm, mrb_value self, const NB::Value::Array& args) {
                const auto old = mrb_iv_get(vm, self, property);
                if (args.empty()) return old;
                mrb_gc_protect(vm, old);
                const auto next = push(vm, args.front());
                mrb_iv_set(vm, self, property, next);
                if (changed && !mrb_equal(vm, old, next)) {
                    const mrb_value values[] = {next, old};
                    mrb_funcall_argv(vm, self, changed, 2, values);
                }
                return next;
            });
            return {handle->getScene(), handle->getEntity(), {std::move(callback), tagFor(mrb, owner)}};
        }
    };
}

mrb_value dispatch(mrb_state* mrb, mrb_value self) {
    const auto& method = *static_cast<const Method*>(mrb_cptr(mrb_cfunc_env_get(mrb, 0)));
    if (!method.permitted) mrb_raise(mrb, E_RUNTIME_ERROR, "Engine bindings are unavailable during property inspection");
    const mrb_value* argv;
    mrb_int argc;
    mrb_value block;
    mrb_get_args(mrb, "*&", &argv, &argc, &block);
    if (method.kind == Method::Constructor) {
        if (!mrb_data_p(self) || DATA_PTR(self)) mrb_raise(mrb, E_TYPE_ERROR, "Native object is already initialized");
        mrb_check_frozen_value(mrb, self);
    }
    mrb_value error = mrb_nil_value();
    {
        auto& state = states.at(mrb);
        pruneRoots(state);
        mrb_bool raised = false;
        NB::Value receiver, output;
        NB::Arguments args;
        std::vector<mrb_value> values(argv, argv + argc);
        if (!mrb_nil_p(block)) values.push_back(block);
        auto adapter = invocationAdapter(mrb);
        args.adapter = state.engineAccess ? &adapter : nullptr;
        try {
            const auto result = protect(mrb, [&](mrb_state* vm) -> mrb_value {
                args.reserve(values.size());
                for (const auto& input : values) {
                    if (state.engineAccess && callable(vm, input)) {
                        args.emplace_back(NB::wrap(retainCallable(vm, input, state.owner)));
                    } else {
                        auto converted = read(vm, input);
                        if (std::holds_alternative<std::monostate>(converted.data) && !mrb_nil_p(input)) {
                            converted = NB::wrap(NB::VmValue{reinterpret_cast<std::uintptr_t>(&input)});
                        }
                        args.push_back(std::move(converted));
                    }
                }
                if (method.kind == Method::Instance) {
                    receiver = read(vm, self);
                    if (!nativeObject(self)) throw std::invalid_argument("Expected an initialized Doriax receiver");
                }
                if (method.type && method.type->name.compare(0, 18, "FunctionSubscribe_") == 0 &&
                    method.name == "add" && args.size() == 1 &&
                    std::holds_alternative<NB::Callback>(args.front().data)) {
                    args.insert(args.begin(), NB::wrap(method.name));
                }
                if (method.type && method.type->name.compare(0, 18, "FunctionSubscribe_") == 0 && !args.empty() &&
                    (method.name == "add" || method.name == "remove" || method.name == "has")) {
                    if (auto* tag = std::get_if<std::string>(&args.front().data)) *tag = tagFor(vm, state.owner) + *tag;
                }
                output = method.function->invoke(receiver, args);
                if (method.kind == Method::Constructor) {
                    const auto* object = std::get_if<NB::Object>(&output.data);
                    if (!object || object->type != method.type->type) throw std::runtime_error("Invalid native constructor result");
                    mrb_data_init(self, new NB::Object(*object), &objectType);
                    return self;
                }
                return push(vm, output);
            }, raised);
            if (!raised) return result;
            error = result;
        } catch (const std::invalid_argument& e) {
            error = mrb_exc_new(mrb, E_ARGUMENT_ERROR, e.what(), static_cast<mrb_int>(std::char_traits<char>::length(e.what())));
        } catch (const std::exception& e) {
            error = mrb_exc_new(mrb, E_RUNTIME_ERROR, e.what(), static_cast<mrb_int>(std::char_traits<char>::length(e.what())));
        }
    }
    mrb_exc_raise(mrb, error);
    return mrb_nil_value();
}

bool inspectionType(const NB::Class& type) {
    if (!type.path.empty()) return false;
    const std::string_view name = type.name;
    return name == "Vector2" || name == "Vector3" || name == "Vector4" || name == "Quaternion" ||
           name == "Matrix3" || name == "Matrix4" || name == "Rect" || name == "AABB" || name == "Plane";
}

std::string constantName(std::string name) {
    if (!name.empty() && name.front() >= 'a' && name.front() <= 'z') name.front() -= 'a' - 'A';
    return name;
}

void bind(mrb_state* mrb, RClass* cls, const NB::Class* type, const NB::Function& function,
          const std::string& name, Method::Kind kind, bool permitted) {
    if (function.overloads.empty()) return;
    Arena arena(mrb);
    auto& method = states.at(mrb).methods.emplace_back(Method{kind, type, &function, name, permitted});
    const auto env = mrb_cptr_value(mrb, &method);
    auto* proc = mrb_proc_new_cfunc_with_env(mrb, dispatch, 1, &env);
    mrb_method_t native;
    MRB_METHOD_FROM_PROC(native, proc);
    if (kind == Method::Constructor) MRB_METHOD_SET_VISIBILITY(native, MRB_METHOD_PRIVATE_FL);
    mrb_define_method_raw(mrb, cls, mrb_intern(mrb, name.data(), name.size()), native);
}

std::string_view operatorAlias(std::string_view name) {
    if (name == "__add") return "+";
    if (name == "__sub") return "-";
    if (name == "__mul") return "*";
    if (name == "__div") return "/";
    if (name == "__eq") return "==";
    if (name == "__lt") return "<";
    if (name == "__unm") return "-@";
    if (name == "__tostring") return "to_s";
    if (name == "__call") return "call";
    return {};
}

RClass* namespaceUnder(mrb_state* mrb, RClass* parent, const std::string& name) {
    const auto rubyName = constantName(name);
    if (mrb_const_defined_at(mrb, mrb_obj_value(parent), mrb_intern_cstr(mrb, rubyName.c_str()))) {
        return mrb_class_ptr(mrb_const_get(mrb, mrb_obj_value(parent), mrb_intern_cstr(mrb, rubyName.c_str())));
    }
    return mrb_define_module_under(mrb, parent, rubyName.c_str());
}

void bindScope(mrb_state* mrb, RClass* cls, const NB::Scope& scope, const NB::Class* type,
               Method::Kind kind, bool permitted) {
    Arena arena(mrb);
    auto* target = kind == Method::Instance ? cls : mrb_singleton_class_ptr(mrb, mrb_obj_value(cls));
    for (const auto& [name, function] : scope.functions) {
        bind(mrb, target, type, function, name, kind, permitted);
        const auto alias = operatorAlias(name);
        if (!alias.empty() && scope.functions.find(std::string(alias)) == scope.functions.end()) {
            bind(mrb, target, type, function, std::string(alias), kind, permitted);
        }
    }
    for (const auto& [name, property] : scope.properties) {
        bind(mrb, target, type, property.get, name, kind, permitted);
        bind(mrb, target, type, property.set, name + '=', kind, permitted);
    }
    for (const auto& [name, value] : scope.constants) {
        Arena entry(mrb);
        mrb_define_const(mrb, cls, constantName(name).c_str(), push(mrb, value));
    }
    for (const auto& [name, child] : scope.namespaces) {
        Arena entry(mrb);
        bindScope(mrb, namespaceUnder(mrb, cls, name), child, type, Method::Static, permitted);
    }
}

RClass* defineClass(mrb_state* mrb, RClass* module, const NB::Class& type) {
    auto& classes = states.at(mrb).classes;
    if (const auto it = classes.find(type.type); it != classes.end()) return it->second;
    Arena arena(mrb);
    auto* base = mrb->object_class;
    if (const auto* registered = NB::registry().find(type.base)) base = defineClass(mrb, module, *registered);
    for (const auto& segment : type.path) module = namespaceUnder(mrb, module, segment);
    const auto cls = mrb_define_class_under(mrb, module, constantName(type.name).c_str(), base);
    MRB_SET_INSTANCE_TT(cls, MRB_TT_DATA);
    classes.emplace(type.type, cls);
    return cls;
}

mrb_value unavailableConstructor(mrb_state* mrb, mrb_value) {
    mrb_raise(mrb, E_TYPE_ERROR, "This Doriax class cannot be constructed directly");
    return mrb_nil_value();
}

} // namespace

void registerBindings(mrb_state* mrb, bool allowEngineAccess) {
    if (!mrb) return;
    const auto [entry, inserted] = states.try_emplace(mrb);
    if (!inserted) return;
    auto& state = entry->second;
    state.engineAccess = allowEngineAccess;
    Arena arena(mrb);
    auto* module = mrb_define_module(mrb, "Doriax");
    if (mrb_class_defined(mrb, "Method")) state.methodClass = mrb_class_get(mrb, "Method");
    const auto& registry = NB::registry();
    for (const auto& type : registry.classes) defineClass(mrb, module, type);
    bindScope(mrb, module, registry.globals, nullptr, Method::Static, allowEngineAccess);
    for (const auto& type : registry.classes) {
        auto* cls = state.classes.at(type.type);
        const bool permitted = allowEngineAccess || inspectionType(type);
        if (type.constructor.overloads.empty()) {
            mrb_define_method(mrb, cls, "initialize", unavailableConstructor, MRB_ARGS_ANY());
        } else {
            bind(mrb, cls, &type, type.constructor, "initialize", Method::Constructor, permitted);
        }
        bindScope(mrb, cls, type.instance, &type, Method::Instance, permitted);
        bindScope(mrb, cls, type.statics, &type, Method::Static, permitted);
    }
}

std::uintptr_t subscriptionOwner(mrb_state* mrb) {
    const auto it = states.find(mrb);
    return it == states.end() ? 0 : it->second.owner;
}

std::uintptr_t setSubscriptionOwner(mrb_state* mrb, std::uintptr_t owner) {
    const auto it = states.find(mrb);
    return it == states.end() ? 0 : std::exchange(it->second.owner, owner);
}

void releaseSubscriptions(mrb_state* mrb, std::uintptr_t owner, Scene* scene) {
    const auto it = states.find(mrb);
    if (it == states.end() || !it->second.engineAccess) return;
    const auto tag = tagFor(mrb, owner);
    Engine::removeSubscriptionsByTag(tag);
    if (scene) scene->removeSubscriptionsByTag(tag);
    auto& roots = it->second.roots;
    roots.erase(std::remove_if(roots.begin(), roots.end(), [owner](const auto& root) {
        if (root->owner != owner) return false;
        root->reset();
        return true;
    }), roots.end());
}

void shutdown(mrb_state* mrb) {
    const auto it = states.find(mrb);
    if (it == states.end()) return;
    while (!it->second.roots.empty()) releaseSubscriptions(mrb, it->second.roots.back()->owner);
    states.erase(it);
}

mrb_value push(mrb_state* mrb, const NB::Value& value) {
    if (const auto* boolean = std::get_if<bool>(&value.data)) return mrb_bool_value(*boolean);
    if (const auto* integer = std::get_if<int64_t>(&value.data)) {
        if (*integer < (std::numeric_limits<mrb_int>::min)() || *integer > (std::numeric_limits<mrb_int>::max)()) {
            mrb_raise(mrb, E_RANGE_ERROR, "Native integer exceeds the Ruby integer range");
        }
        return mrb_int_value(mrb, static_cast<mrb_int>(*integer));
    }
#ifndef MRB_NO_FLOAT
    if (const auto* number = std::get_if<double>(&value.data)) return mrb_float_value(mrb, *number);
#endif
    if (const auto* text = std::get_if<std::string>(&value.data)) return mrb_str_new(mrb, text->data(), text->size());
    if (const auto* object = std::get_if<NB::Object>(&value.data)) {
        if (!object->pointer) return mrb_nil_value();
        const auto& classes = states.at(mrb).classes;
        const auto cls = classes.find(object->type);
        if (cls == classes.end()) return mrb_nil_value();
        auto* data = mrb_data_object_alloc(mrb, cls->second, nullptr, &objectType);
        DATA_PTR(mrb_obj_value(data)) = new NB::Object(*object);
        return mrb_obj_value(data);
    }
    if (const auto* array = std::get_if<NB::Value::Array>(&value.data)) {
        const auto result = mrb_ary_new_capa(mrb, array->size());
        for (const auto& item : *array) {
            Arena entry(mrb);
            mrb_ary_push(mrb, result, push(mrb, item));
        }
        return result;
    }
    if (const auto* map = std::get_if<NB::Value::Map>(&value.data)) {
        const auto result = mrb_hash_new_capa(mrb, map->size());
        for (const auto& [key, item] : *map) {
            Arena entry(mrb);
            const auto rubyKey = push(mrb, key);
            mrb_hash_set(mrb, result, rubyKey, push(mrb, item));
        }
        return result;
    }
    if (const auto* script = std::get_if<NB::ScriptInstance>(&value.data); script && script->handle.type == ScriptType::RUBY) {
        return RubyBinding::resolveInstance(mrb, ScriptRuntime::getInstance(script->handle));
    }
    return mrb_nil_value();
}

NB::Value read(mrb_state* mrb, mrb_value value) {
    return readValue(mrb, value, 0);
}

} // namespace doriax::RubyNative
