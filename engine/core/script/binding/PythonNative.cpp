// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "PythonNative.h"

#include "Log.h"
#include "script/PythonBinding.h"
#include "script/PythonBindingInternal.h"
#include "script/ScriptProxy.h"
#include "script/ScriptRuntime.h"
#include "object/EntityHandle.h"
#include "Scene.h"

#include <array>
#include <exception>
#include <limits>
#include <memory>
#include <new>
#include <string_view>
#include <thread>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace doriax::PythonNative {

bool fromValue(py_OutRef out, const NativeBinding::Value& value);
bool toValue(py_Ref object, NativeBinding::Value& out);

namespace {

namespace NB = NativeBinding;

enum class MethodKind { Function, Constructor, PropertyGet, PropertySet, Callback };

struct CallbackRoot {
    py_TValue function{};
    int vm = 0;
    std::uintptr_t owner = 0;
    std::thread::id thread;
    bool active = true;
};

struct Method {
    const NB::Class* type = nullptr;
    const NB::Function* function = nullptr;
    std::string name;
    MethodKind kind = MethodKind::Function;
    bool instance = false;
    bool permitted = true;
};

struct MethodRecord {
    Method method;
    NB::Callback callback;
};

struct VMState {
    std::unordered_map<std::type_index, py_Type> byNative;
    std::unordered_map<py_Type, const NB::Class*> byType;
    std::vector<std::unique_ptr<MethodRecord>> methods;
    std::vector<std::shared_ptr<CallbackRoot>> callbacks;
    std::vector<std::weak_ptr<CallbackRoot>> roots;
    decltype(py_Callbacks::gc_mark) previousMark = nullptr;
    std::uintptr_t owner = 0;
    py_Type recordType = 0;
    bool installed = false;
    bool inspectionOnly = false;
};

std::array<VMState, 16> states;

VMState& state() {
    return states[py_currentvm()];
}

void freeNativeObject(void* data) {
    if (data) static_cast<NB::Object*>(data)->~Object();
}

void markCallbacks(void (*mark)(py_Ref, void*), void* context) {
    auto& vm = state();
    if (vm.previousMark) vm.previousMark(mark, context);
    for (auto it = vm.roots.begin(); it != vm.roots.end();) {
        const auto root = it->lock();
        if (!root) {
            it = vm.roots.erase(it);
        } else {
            if (root->active && !py_isnil(&root->function)) mark(&root->function, context);
            ++it;
        }
    }
    for (const auto& root : vm.callbacks) {
        if (root->active && !py_isnil(&root->function)) mark(&root->function, context);
    }
}

class CallbackScope {
public:
    explicit CallbackScope(const CallbackRoot& root): previousVM(py_currentvm()) {
        PythonBinding::enterRuntimeCall();
        py_switchvm(root.vm);
        previousOwner = std::exchange(state().owner, root.owner);
    }

    ~CallbackScope() {
        state().owner = previousOwner;
        py_switchvm(previousVM);
        PythonBinding::leaveRuntimeCall();
    }

private:
    int previousVM;
    std::uintptr_t previousOwner;
};

void reportCallbackError(py_StackRef unwindTo) {
    if (char* message = py_formatexc()) {
        Log::error("Python callback: %s", message);
        py_free(message);
    }
    py_clearexc(unwindTo);
}

const NB::Class* classFor(py_Type type) {
    const auto it = state().byType.find(type);
    return it == state().byType.end() ? nullptr : it->second;
}

NB::Object* nativeObject(py_Ref object) {
    if (!object || !classFor(py_typeof(object)) || !object->is_ptr) return nullptr;
    return static_cast<NB::Object*>(py_touserdata(object));
}

bool invokeRoot(const std::shared_ptr<CallbackRoot>& root, const NB::Value::Array& args, NB::Value& result) {
    if (!root || !root->active || root->thread != std::this_thread::get_id()) return false;
    const int previousVM = py_currentvm();
    PythonBinding::enterRuntimeCall();
    py_switchvm(root->vm);
    const auto previousOwner = std::exchange(state().owner, root->owner);
    std::vector<py_TValue> values(args.size());
    bool ok = true;
    for (size_t i = 0; i < args.size(); ++i) {
        if (!fromValue(&values[i], args[i])) {
            ok = false;
            break;
        }
    }
    if (ok && py_call(&root->function, static_cast<int>(values.size()), values.empty() ? nullptr : values.data()))
        ok = toValue(py_retval(), result);
    if (!ok && py_checkexc()) reportCallbackError(nullptr);
    state().owner = previousOwner;
    py_switchvm(previousVM);
    PythonBinding::leaveRuntimeCall();
    return ok;
}

std::shared_ptr<CallbackRoot> retainRoot(py_Ref function, std::uintptr_t owner) {
    auto root = std::make_shared<CallbackRoot>();
    root->function = *function;
    root->vm = py_currentvm();
    root->owner = owner;
    root->thread = std::this_thread::get_id();
    state().callbacks.push_back(root);
    return root;
}

NB::InvocationAdapter invocationAdapter() {
    return {
        ScriptType::PYTHON,
        [](const NB::Value& value, const std::string* method) -> NB::RetainedCallback {
            auto& vm = state();
            std::uintptr_t owner = vm.owner;
            NB::Callback callback;
            if (method) {
                const auto* instance = std::get_if<NB::ScriptInstance>(&value.data);
                if (!instance || instance->handle.type != ScriptType::PYTHON) {
                    throw std::invalid_argument("Expected a Python script instance");
                }
                owner = instance->handle.id;
                auto* receiver = PythonBindingInternal::findInstance(owner);
                if (!receiver || !py_getattr(receiver, py_name(method->c_str()))) {
                    throw std::invalid_argument("Python RPC method not found");
                }
                auto root = retainRoot(py_retval(), owner);
                callback = [root](const NB::Value::Array& args) {
                    NB::Value result;
                    invokeRoot(root, args, result);
                    return result;
                };
            } else if (const auto* existing = std::get_if<NB::Callback>(&value.data)) {
                callback = *existing;
            } else {
                throw std::invalid_argument("Expected a Python callback or script instance");
            }
            return {std::move(callback), ownerTag(owner)};
        },
        [](const NB::Value& value, const std::string& field, const std::string* method) -> NB::SyncAccess {
            const auto* instance = std::get_if<NB::ScriptInstance>(&value.data);
            if (!instance || instance->handle.type != ScriptType::PYTHON) {
                throw std::invalid_argument("Expected a Python script instance");
            }
            Scene* scene = nullptr;
            Entity entity = NULL_ENTITY;
            if (!PythonBindingInternal::instanceLocation(instance->handle.id, scene, entity) || !scene) {
                throw std::invalid_argument("Python sync receiver has no native entity");
            }
            auto* receiver = PythonBindingInternal::findInstance(instance->handle.id);
            if (!receiver) throw std::invalid_argument("Python sync receiver is stale");
            const auto owner = instance->handle.id;
            auto root = std::make_shared<CallbackRoot>();
            root->function = *receiver;
            root->vm = py_currentvm();
            root->owner = owner;
            root->thread = std::this_thread::get_id();
            state().callbacks.push_back(root);
            const auto property = field;
            const auto changed = method ? *method : std::string();
            NB::Callback callback = [root, property, changed](const NB::Value::Array& args) {
                if (!root->active || root->thread != std::this_thread::get_id()) return NB::Value{};
                const int previousVM = py_currentvm();
                PythonBinding::enterRuntimeCall();
                py_switchvm(root->vm);
                const auto previousOwner = std::exchange(state().owner, root->owner);
                NB::Value result;
                py_Ref receiver = &root->function;
                if (args.empty()) {
                    if (py_getattr(receiver, py_name(property.c_str()))) toValue(py_retval(), result);
                } else {
                    py_TValue next;
                    if (fromValue(&next, args.front())) {
                        const bool assigned = py_setattr(receiver, py_name(property.c_str()), &next);
                        if (assigned && !changed.empty() && py_getattr(receiver, py_name(changed.c_str()))) {
                            py_TValue argument = next;
                            py_call(py_retval(), 1, &argument);
                        }
                        if (assigned) result = args.front();
                    }
                }
                if (py_checkexc()) reportCallbackError(nullptr);
                state().owner = previousOwner;
                py_switchvm(previousVM);
                PythonBinding::leaveRuntimeCall();
                return result;
            };
            return {scene, entity, {std::move(callback), ownerTag(owner)}};
        }
    };
}

bool dispatch(int argc, py_StackRef argv) {
    auto current = py_inspect_currentfunction();
    if (!current) return RuntimeError("Doriax native function has no call record");
    auto* slot = py_getslot(current, 0);
    auto** recordPointer = slot ? static_cast<MethodRecord**>(py_touserdata(slot)) : nullptr;
    if (!recordPointer || !*recordPointer) return RuntimeError("Doriax native function call record is invalid");
    const auto& record = **recordPointer;
    if (!record.method.permitted) return RuntimeError("Engine bindings are unavailable during property inspection");

    py_Ref tuple = nullptr;
    py_Ref receiverObject = nullptr;
    if (record.method.instance) {
        if (argc != 3) return TypeError("invalid Doriax method call");
        receiverObject = py_arg(0);
        tuple = py_arg(1);
    } else {
        if (argc != 2) return TypeError("invalid Doriax function call");
        tuple = py_arg(0);
    }
    if (!tuple || !py_istuple(tuple)) return TypeError("invalid Doriax argument tuple");

    NB::Value receiver;
    if (record.method.instance && record.method.kind != MethodKind::Constructor && !toValue(receiverObject, receiver))
        return TypeError("invalid Doriax receiver");

    NB::Arguments args;
    args.adapter = state().inspectionOnly ? nullptr : nullptr;
    NB::InvocationAdapter adapter;
    if (!state().inspectionOnly) {
        adapter = invocationAdapter();
        args.adapter = &adapter;
    }
    for (int i = 0; i < py_tuple_len(tuple); ++i) {
        args.emplace_back();
        if (!toValue(py_tuple_getitem(tuple, i), args.back())) {
            if (!py_checkexc()) TypeError("unsupported Doriax argument");
            return false;
        }
    }

    if (record.method.type && record.method.type->name.rfind("FunctionSubscribe_", 0) == 0 &&
        record.method.name == "add" && args.size() == 1 &&
        std::holds_alternative<NB::Callback>(args.front().data)) {
        args.insert(args.begin(), NB::wrap(ownerTag(state().owner) + record.method.name));
    }

    if (record.method.type && record.method.type->name.rfind("FunctionSubscribe_", 0) == 0 &&
        (record.method.name == "add" || record.method.name == "remove" || record.method.name == "has") && !args.empty()) {
        if (auto* tag = std::get_if<std::string>(&args.front().data)) *tag = ownerTag(state().owner) + *tag;
    }

    NB::Value result;
    try {
        if (record.method.kind == MethodKind::Callback) {
            if (!record.callback) return RuntimeError("Doriax callback is empty");
            result = record.callback(args);
        } else {
            result = record.method.function->invoke(receiver, args);
        }
    } catch (const std::exception& error) {
        return RuntimeError("%s", error.what());
    }

    if (record.method.kind == MethodKind::Constructor) {
        const auto* object = std::get_if<NB::Object>(&result.data);
        auto* target = nativeObject(receiverObject);
        if (!object || !target) return RuntimeError("invalid Doriax constructor result");
        *target = *object;
        py_newnone(py_retval());
        return true;
    }
    if (!fromValue(py_retval(), result)) {
        if (!py_checkexc()) TypeError("unsupported Doriax return value");
        return false;
    }
    return true;
}

bool allocateObject(int argc, py_StackRef argv) {
    if (argc != 3 || !py_istype(py_arg(0), tp_type)) return TypeError("invalid Doriax constructor");
    const auto type = py_totype(py_arg(0));
    void* data = py_newobject(py_retval(), type, -1, sizeof(NB::Object));
    new (data) NB::Object{};
    return true;
}

void attachRecord(py_Ref function, MethodRecord* record) {
    void* storage = py_newobject(py_getslot(function, 0), tp_object, 0, sizeof(MethodRecord*));
    *static_cast<MethodRecord**>(storage) = record;
}

void createFunction(py_OutRef out, const Method& method, NB::Callback callback = {}) {
    auto record = std::make_unique<MethodRecord>();
    record->method = method;
    record->callback = std::move(callback);
    auto* pointer = record.get();
    const auto signature = method.instance ? "fn(self, *args, **kwargs)" : "fn(*args, **kwargs)";
    py_newfunction(out, signature, dispatch, nullptr, 1);
    attachRecord(out, pointer);
    state().methods.push_back(std::move(record));
}

void setBinding(py_Ref target, const std::string& name, py_Ref value) {
    if (py_isdict(target)) {
        py_dict_setitem_by_str(target, name.c_str(), value);
    } else {
        py_setdict(target, py_name(name.c_str()), value);
    }
}

void bindFunction(py_Ref target, const std::string& name, const Method& method) {
    py_TValue function;
    createFunction(&function, method);
    setBinding(target, name, &function);
}

void bindProperty(py_Ref target, const std::string& name, const NB::Class* type, const NB::Property& property,
                  bool permitted) {
    py_TValue descriptor;
    py_newobject(&descriptor, tp_property, 2, 0);
    const Method getter{type, &property.get, name, MethodKind::PropertyGet, true, permitted};
    createFunction(py_getslot(&descriptor, 0), getter);
    if (property.set.overloads.empty()) {
        py_setslot(&descriptor, 1, py_None());
    } else {
        const Method setter{type, &property.set, name, MethodKind::PropertySet, true, permitted};
        createFunction(py_getslot(&descriptor, 1), setter);
    }
    setBinding(target, name, &descriptor);
}

void bindScope(py_Ref target, const NB::Scope& scope, bool permitted);

void bindScope(py_Ref target, const NB::Scope& scope, bool permitted) {
    for (const auto& [name, value] : scope.constants) {
        py_TValue output;
        if (fromValue(&output, value)) setBinding(target, name, &output);
    }
    for (const auto& [name, function] : scope.functions) {
        bindFunction(target, name, {nullptr, &function, name, MethodKind::Function, false, permitted});
    }
    for (const auto& [name, property] : scope.properties) {
        if (!property.get.overloads.empty()) {
            try {
                NB::Arguments args;
                args.adapter = nullptr;
                const auto value = property.get.invoke({}, args);
                py_TValue output;
                if (fromValue(&output, value)) setBinding(target, name, &output);
            } catch (...) {
            }
        }
    }
    for (const auto& [name, child] : scope.namespaces) {
        py_TValue nested;
        py_newdict(&nested);
        bindScope(&nested, child, permitted);
        setBinding(target, name, &nested);
    }
}

bool inspectionType(const NB::Class& type) {
    if (!type.path.empty()) return false;
    const std::string_view name = type.name;
    return name == "Vector2" || name == "Vector3" || name == "Vector4" || name == "Quaternion" ||
           name == "Matrix3" || name == "Matrix4" || name == "Rect" || name == "AABB" || name == "Plane";
}

py_Type defineClass(const NB::Class& descriptor, py_Ref module, bool permitted) {
    auto& vm = state();
    if (const auto found = vm.byNative.find(descriptor.type); found != vm.byNative.end()) return found->second;
    py_Type base = tp_object;
    if (descriptor.base != typeid(void)) {
        const auto parentIt = std::find_if(NB::registry().classes.begin(), NB::registry().classes.end(),
            [&](const NB::Class& candidate) { return candidate.type == descriptor.base; });
        if (parentIt != NB::registry().classes.end()) base = defineClass(*parentIt, module, permitted);
    }
    const auto type = py_newtype(descriptor.name.c_str(), base, module, freeNativeObject);
    vm.byNative.emplace(descriptor.type, type);
    vm.byType.emplace(type, &descriptor);
    return type;
}

void bindClass(const NB::Class& descriptor, py_Type type, bool permitted) {
    auto* target = py_tpobject(type);
    py_TValue allocator;
    py_newfunction(&allocator, "__new__(type, *args, **kwargs)", allocateObject, nullptr, 0);
    py_setdict(target, py_name("__new__"), &allocator);
    if (descriptor.constructor.overloads.empty()) {
        Method unavailable{&descriptor, nullptr, "__init__", MethodKind::Constructor, true, permitted};
        auto record = std::make_unique<MethodRecord>();
        record->method = unavailable;
        auto* pointer = record.get();
        py_TValue init;
        py_newfunction(&init, "__init__(self, *args, **kwargs)", dispatch, nullptr, 1);
        attachRecord(&init, pointer);
        state().methods.push_back(std::move(record));
        py_setdict(target, py_name("__init__"), &init);
    } else {
        Method constructor{&descriptor, &descriptor.constructor, "__init__", MethodKind::Constructor, true, permitted};
        bindFunction(target, "__init__", constructor);
    }
    for (const auto& [name, function] : descriptor.instance.functions)
        bindFunction(target, name, {&descriptor, &function, name, MethodKind::Function, true, permitted});
    for (const auto& [name, property] : descriptor.instance.properties)
        bindProperty(target, name, &descriptor, property, permitted);
    for (const auto& [name, function] : descriptor.statics.functions)
        bindFunction(target, name, {&descriptor, &function, name, MethodKind::Function, false, permitted});
    for (const auto& [name, scope] : descriptor.statics.namespaces) {
        py_TValue nested;
        py_newdict(&nested);
        bindScope(&nested, scope, permitted);
        py_setdict(target, py_name(name.c_str()), &nested);
    }
    for (const auto& [name, property] : descriptor.statics.properties) {
        if (property.get.overloads.empty()) continue;
        try {
            NB::Arguments args;
            const auto value = property.get.invoke({}, args);
            py_TValue output;
            if (!fromValue(&output, value)) {
                Log::error("Python static property '%s.%s' could not be converted",
                           descriptor.name.c_str(), name.c_str());
            } else {
                py_setdict(target, py_name(name.c_str()), &output);
            }
        } catch (const std::exception& error) {
            Log::error("Python static property '%s.%s' could not be registered: %s",
                       descriptor.name.c_str(), name.c_str(), error.what());
        }
    }
}

} // namespace

std::string ownerTag(std::uintptr_t owner) {
    return "__doriax_python_" + std::to_string(py_currentvm()) + "_" + std::to_string(owner) + "__";
}

std::uintptr_t exchangeOwner(std::uintptr_t owner) {
    return std::exchange(state().owner, owner);
}

void removeCallbacks(std::uintptr_t owner) {
    auto& vm = state();
    for (auto it = vm.roots.begin(); it != vm.roots.end();) {
        const auto root = it->lock();
        if (!root || root->owner == owner) {
            if (root) {
                root->active = false;
                py_newnil(&root->function);
            }
            it = vm.roots.erase(it);
        } else {
            ++it;
        }
    }
    for (auto it = vm.callbacks.begin(); it != vm.callbacks.end();) {
        if ((*it)->owner == owner) {
            (*it)->active = false;
            py_newnil(&(*it)->function);
            it = vm.callbacks.erase(it);
        } else {
            ++it;
        }
    }
}

void clearCallbacks() {
    auto& vm = state();
    for (const auto& weak : vm.roots) {
        if (const auto root = weak.lock()) {
            root->active = false;
            py_newnil(&root->function);
        }
    }
    for (const auto& root : vm.callbacks) {
        root->active = false;
        py_newnil(&root->function);
    }
    if (vm.installed && py_callbacks()->gc_mark == markCallbacks) py_callbacks()->gc_mark = vm.previousMark;
    vm = {};
}

bool fromValue(py_OutRef out, const NB::Value& value) {
    return std::visit([out](const auto& item) -> bool {
        using T = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T, std::monostate>) {
            py_newnone(out);
            return true;
        } else if constexpr (std::is_same_v<T, bool>) {
            py_newbool(out, item);
            return true;
        } else if constexpr (std::is_same_v<T, int64_t>) {
            py_newint(out, item);
            return true;
        } else if constexpr (std::is_same_v<T, double>) {
            py_newfloat(out, item);
            return true;
        } else if constexpr (std::is_same_v<T, std::string>) {
            if (item.size() > static_cast<size_t>(std::numeric_limits<int>::max())) return false;
            py_newstrv(out, {item.data(), static_cast<int>(item.size())});
            return true;
        } else if constexpr (std::is_same_v<T, NB::Object>) {
            const auto it = state().byNative.find(item.type);
            if (it == state().byNative.end() || !item.pointer) {
                py_newnone(out);
                return !item.pointer;
            }
            void* data = py_newobject(out, it->second, -1, sizeof(NB::Object));
            new (data) NB::Object(item);
            return true;
        } else if constexpr (std::is_same_v<T, NB::Value::Array>) {
            if (item.size() > static_cast<size_t>(std::numeric_limits<int>::max())) return false;
            py_newlistn(out, static_cast<int>(item.size()));
            for (size_t i = 0; i < item.size(); ++i) {
                if (!fromValue(py_list_getitem(out, static_cast<int>(i)), item[i])) return false;
            }
            return true;
        } else if constexpr (std::is_same_v<T, NB::Value::Map>) {
            py_newdict(out);
            for (const auto& [key, value] : item) {
                py_TValue pyKey, pyValue;
                if (!fromValue(&pyKey, key) || !fromValue(&pyValue, value) || !py_dict_setitem(out, &pyKey, &pyValue)) return false;
            }
            return true;
        } else if constexpr (std::is_same_v<T, NB::Callback>) {
            auto record = std::make_unique<MethodRecord>();
            record->method = {nullptr, nullptr, "<callback>", MethodKind::Callback, false, true};
            record->callback = item;
            auto* pointer = record.get();
            py_newfunction(out, "callback(*args, **kwargs)", dispatch, nullptr, 1);
            attachRecord(out, pointer);
            state().methods.push_back(std::move(record));
            return true;
        } else if constexpr (std::is_same_v<T, NB::ScriptInstance>) {
            if (item.handle.type == ScriptType::PYTHON) {
                if (auto* instance = PythonBindingInternal::findInstance(item.handle.id)) {
                    py_assign(out, instance);
                    return true;
                }
            }
            return ScriptProxy::pushPython(out, item.handle);
        } else if constexpr (std::is_same_v<T, NB::VmValue>) {
            if (!item.value) return false;
            py_assign(out, reinterpret_cast<py_Ref>(item.value));
            return true;
        } else {
            return false;
        }
    }, value.data);
}

bool toValue(py_Ref object, NB::Value& out) {
    if (!object || py_isnil(object) || py_isnone(object)) {
        out = {};
        return true;
    }
    if (py_isbool(object)) {
        out = NB::wrap(py_tobool(object));
        return true;
    }
    if (py_isint(object)) {
        out = NB::wrap(py_toint(object));
        return true;
    }
    if (py_isfloat(object)) {
        out = NB::wrap(py_tofloat(object));
        return true;
    }
    if (py_isstr(object)) {
        int size = 0;
        const auto* text = py_tostrn(object, &size);
        out = NB::wrap(std::string(text, static_cast<size_t>(size)));
        return true;
    }
    if (const auto id = PythonBindingInternal::instanceId(object)) {
        const auto handle = ScriptRuntime::findHandle(ScriptType::PYTHON, id);
        if (!handle) return false;
        out = NB::Value{NB::ScriptInstance{handle}};
        return true;
    }
    if (const auto* native = nativeObject(object)) {
        out = NB::Value{*native};
        return true;
    }
    if (py_islist(object) || py_istuple(object)) {
        NB::Value::Array values;
        const int size = py_islist(object) ? py_list_len(object) : py_tuple_len(object);
        values.reserve(size);
        for (int i = 0; i < size; ++i) {
            NB::Value value;
            const auto item = py_islist(object) ? py_list_getitem(object, i) : py_tuple_getitem(object, i);
            if (!toValue(item, value)) return false;
            values.push_back(std::move(value));
        }
        out = NB::wrap(std::move(values));
        return true;
    }
    if (py_isdict(object)) {
        struct Context { NB::Value::Map values; bool ok = true; } context;
        py_dict_apply(object, [](py_Ref key, py_Ref value, void* opaque) {
            auto& context = *static_cast<Context*>(opaque);
            NB::Value convertedKey, convertedValue;
            if (!toValue(key, convertedKey) || !toValue(value, convertedValue)) {
                context.ok = false;
                return false;
            }
            context.values.emplace_back(std::move(convertedKey), std::move(convertedValue));
            return true;
        }, &context);
        if (!context.ok) return false;
        out = NB::wrap(std::move(context.values));
        return true;
    }
    if (py_callable(object)) {
        auto root = retainRoot(object, state().owner);
        out = NB::Value{NB::Callback([root](const NB::Value::Array& args) {
            NB::Value result;
            invokeRoot(root, args, result);
            return result;
        })};
        return true;
    }
    return false;
}

bool registerBindings(py_Ref module, bool inspectionOnly) {
    if (!module) return false;
    auto& vm = state();
    if (vm.installed) return true;
    vm.inspectionOnly = inspectionOnly;
    vm.previousMark = py_callbacks()->gc_mark;
    py_callbacks()->gc_mark = markCallbacks;
    vm.installed = true;
    const auto& registry = NB::registry();
    for (const auto& descriptor : registry.classes) {
        const bool permitted = !inspectionOnly || inspectionType(descriptor);
        defineClass(descriptor, module, permitted);
    }
    for (const auto& descriptor : registry.classes) {
        const bool permitted = !inspectionOnly || inspectionType(descriptor);
        bindClass(descriptor, state().byNative.at(descriptor.type), permitted);
    }
    bindScope(module, registry.globals, !inspectionOnly);
    return !py_checkexc();
}

} // namespace doriax::PythonNative
