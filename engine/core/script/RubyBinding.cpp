// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "RubyBinding.h"

#include "Log.h"
#include "Scene.h"
#include "ScriptProxy.h"
#include "ScriptRuntime.h"
#include "binding/RubyNative.h"
#include "component/ScriptComponent.h"
#include "io/Data.h"
#include "manager/SceneManager.h"
#include "object/EntityHandle.h"

#include <mruby/array.h>
#include <mruby/class.h>
#include <mruby/error.h>
#include <mruby/hash.h>
#include <mruby/string.h>
#include <mruby/variable.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

namespace doriax {
namespace {

struct Module {
    mrb_value object = mrb_nil_value();
    bool ready = false;
};

struct Instance {
    mrb_value object;
    std::string path;
    Entity entity;
    uint32_t sceneId;
};

struct Vm {
    mrb_state* mrb = nullptr;
    std::map<std::string, Module> modules;
    std::map<uintptr_t, Instance> instances;
    std::string sourcePath;
    mrb_value activeModule = mrb_nil_value();
    bool mainExecuted = false;
};

Vm runtime;
uintptr_t nextInstance = 0;
size_t activeCalls = 0;
enum class Reset { None, Modules, Cleanup };
Reset pendingReset = Reset::None;

struct RuntimeCall {
    RuntimeCall() { RubyBinding::enterRuntimeCall(); }
    ~RuntimeCall() { RubyBinding::leaveRuntimeCall(); }
};

// Keep native state and C++ ownership outside the mruby longjmp boundary.
struct Arena {
    mrb_state* mrb;
    int index;
    explicit Arena(mrb_state* state): mrb(state), index(mrb_gc_arena_save(state)) {}
    ~Arena() { mrb_gc_arena_restore(mrb, index); }
};

struct SourceScope {
    Vm& vm;
    std::string previousPath;
    mrb_value previousModule;
    SourceScope(Vm& state, const std::string& path, mrb_value module):
        vm(state), previousPath(state.sourcePath), previousModule(state.activeModule) {
        vm.sourcePath = path;
        vm.activeModule = module;
    }
    ~SourceScope() {
        vm.sourcePath = std::move(previousPath);
        vm.activeModule = previousModule;
    }
};

struct OwnerScope {
    mrb_state* mrb;
    uintptr_t previous;
    OwnerScope(mrb_state* state, uintptr_t owner):
        mrb(state), previous(RubyNative::setSubscriptionOwner(state, owner)) {}
    ~OwnerScope() { RubyNative::setSubscriptionOwner(mrb, previous); }
};

template<class F>
bool protect(mrb_state* mrb, F&& operation, mrb_value& result) {
    mrb_bool failed = false;
    result = mrb_protect_error(mrb, [](mrb_state* state, void* data) -> mrb_value {
        return (*static_cast<std::remove_reference_t<F>*>(data))(state);
    }, &operation, &failed);
    if (!failed && mrb->exc) {
        result = mrb_obj_value(mrb->exc);
        mrb->exc = nullptr;
        mrb_gc_protect(mrb, result);
        return false;
    }
    return !failed;
}

void reportError(mrb_state* mrb, const char* where, const std::string& path, mrb_value error) {
    mrb_value message;
    if (protect(mrb, [&](mrb_state* state) {
        return mrb_funcall(state, error, "inspect", 0);
    }, message) && mrb_string_p(message)) {
        Log::error("Ruby %s (%s): %s", where, path.c_str(), RSTRING_PTR(message));
    } else {
        Log::error("Ruby %s (%s): unprintable exception", where, path.c_str());
    }
    mrb_value backtrace;
    if (protect(mrb, [&](mrb_state* state) {
        return mrb_funcall(state, error, "backtrace", 0);
    }, backtrace) && mrb_array_p(backtrace)) {
        for (mrb_int i = 0; i < RARRAY_LEN(backtrace); ++i) {
            const auto frame = mrb_ary_ref(mrb, backtrace, i);
            if (mrb_string_p(frame)) Log::error("  from %s", RSTRING_PTR(frame));
        }
    }
}

std::string normalizePath(std::string path) {
    std::replace(path.begin(), path.end(), '\\', '/');
    const auto scheme = path.find("://");
    std::string prefix;
    size_t start = 0;
    if (scheme != std::string::npos) {
        start = scheme + 3;
        prefix = path.substr(0, start);
    } else if (!path.empty() && path.front() == '/') {
        start = 1;
        prefix = "/";
    } else if (path.size() > 2 && path[1] == ':' && path[2] == '/') {
        start = 3;
        prefix = path.substr(0, start);
    }
    std::vector<std::string_view> parts;
    while (start < path.size()) {
        const size_t end = path.find('/', start);
        const std::string_view part = std::string_view(path).substr(start, end - start);
        if (part == ".." && !parts.empty() && parts.back() != "..") {
            parts.pop_back();
        } else if (!part.empty() && part != ".") {
            parts.push_back(part);
        }
        if (end == std::string::npos) break;
        start = end + 1;
    }
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) prefix += '/';
        prefix.append(parts[i]);
    }
    return prefix;
}

bool projectRelative(std::string_view path) {
    return !path.empty() && path != ".." && path.substr(0, 3) != "../" &&
        path.front() != '/' && path.find(':') == std::string_view::npos &&
        path.find('\0') == std::string_view::npos;
}

std::string logicalPath(std::string path) {
    path = normalizePath(std::move(path));
    if (path.compare(0, 6, "lua://") == 0) path.erase(0, 6);
    return path;
}

bool openProjectFile(const std::string& path, Data& data) {
    return projectRelative(path) &&
        (data.open(("lua://" + path).c_str()) == FileErrors::FILEDATA_OK ||
         data.open(("lua://lua/" + path).c_str()) == FileErrors::FILEDATA_OK);
}

bool loadModule(Vm& vm, const std::string& path, std::string_view source,
                mrb_value& object, mrb_value& error) {
    if (auto found = vm.modules.find(path); found != vm.modules.end()) {
        object = found->second.object;
        return true;
    }

    auto* mrb = vm.mrb;
    if (!protect(mrb, [](mrb_state* state) {
        const auto mod = mrb_obj_value(mrb_module_new(state));
        mrb_gc_register(state, mod);
        return mod;
    }, object)) {
        error = object;
        return false;
    }
    vm.modules.emplace(path, Module{object, false});
    SourceScope sourceScope(vm, path, object);
    if (!protect(mrb, [&](mrb_state* state) {
        const auto text = mrb_str_new(state, source.empty() ? "" : source.data(), source.size());
        const auto file = mrb_str_new(state, path.data(), path.size());
        return mrb_funcall(state, object, "module_eval", 2, text, file);
    }, error)) {
        vm.modules.erase(path);
        mrb_gc_unregister(mrb, object);
        return false;
    }
    vm.modules.at(path).ready = true;
    return true;
}

bool loadDependency(Vm& vm, const char* request, size_t length, bool relative, bool import,
                    mrb_value& result, mrb_value& error) {
    std::string name(request, length);
    std::replace(name.begin(), name.end(), '\\', '/');
    if (name.empty() || name.front() == '/' || name.find(':') != std::string::npos ||
        name.find('\0') != std::string::npos) return false;
    if (name.size() < 3 || name.compare(name.size() - 3, 3, ".rb") != 0) name += ".rb";

    const auto owner = vm.instances.find(RubyNative::subscriptionOwner(vm.mrb));
    const std::string& sourcePath = vm.sourcePath.empty() && owner != vm.instances.end()
        ? owner->second.path : vm.sourcePath;
    const auto slash = sourcePath.rfind('/');
    const std::string directory = slash == std::string::npos ? "" : sourcePath.substr(0, slash + 1);
    if (relative && sourcePath.empty()) return false;

    const std::string local = normalizePath(directory + name);
    const std::string root = normalizePath(name);
    std::string path;
    Data data;
    const bool localProjectPath = projectRelative(local);
    const bool absoluteEditorPath = !directory.empty() && local.compare(0, directory.size(), directory) == 0 &&
        (sourcePath.front() == '/' || (sourcePath.size() > 2 && sourcePath[1] == ':'));
    const bool explicitRelative = name.compare(0, 2, "./") == 0 || name.compare(0, 3, "../") == 0;
    if ((localProjectPath || absoluteEditorPath) && (vm.modules.count(local) ||
        (localProjectPath ? openProjectFile(local, data) : data.open(local.c_str()) == FileErrors::FILEDATA_OK))) {
        path = local;
    } else if (!relative && !explicitRelative && projectRelative(root) &&
               (vm.modules.count(root) || openProjectFile(root, data))) {
        path = root;
    } else {
        return false;
    }

    const bool wasLoaded = vm.modules.count(path) != 0;
    const char* bytes = reinterpret_cast<const char*>(data.getMemPtr());
    mrb_value module;
    if (!loadModule(vm, path, bytes ? std::string_view(bytes, data.length()) : std::string_view(), module, error)) {
        return false;
    }

    if (!mrb_nil_p(vm.activeModule) && vm.modules.at(path).ready &&
        mrb_ptr(module) != mrb_ptr(vm.activeModule)) {
        mrb_value ignored;
        if (!protect(vm.mrb, [&](mrb_state* mrb) {
            mrb_include_module(mrb, mrb_class_ptr(vm.activeModule), mrb_class_ptr(module));
            return mrb_nil_value();
        }, ignored)) {
            error = ignored;
            return false;
        }
    }
    result = import ? module : mrb_bool_value(!wasLoaded);
    return true;
}

mrb_value requireModule(mrb_state* mrb, bool relative, bool import) {
    const char* request;
    mrb_int length;
    mrb_get_args(mrb, "s", &request, &length);
    mrb_value result = mrb_nil_value();
    mrb_value error = mrb_nil_value();
    // Nested calls may resize the VM stack, so copy the requested path before evaluation.
    try {
        if (loadDependency(*static_cast<Vm*>(mrb->ud), request, static_cast<size_t>(length), relative,
                           import, result, error)) return result;
    } catch (const std::exception& e) {
        Log::error("Ruby dependency loader: %s", e.what());
    }
    if (!mrb_nil_p(error)) mrb_exc_raise(mrb, error);
    mrb_raise(mrb, E_SCRIPT_ERROR, "cannot load Ruby dependency from project resources");
    return mrb_nil_value();
}

mrb_value requireFile(mrb_state* mrb, mrb_value) { return requireModule(mrb, false, false); }
mrb_value requireRelative(mrb_state* mrb, mrb_value) { return requireModule(mrb, true, false); }
mrb_value importFile(mrb_state* mrb, mrb_value) { return requireModule(mrb, false, true); }

bool openVm(Vm& vm, bool allowEngineAccess) {
    vm.mrb = mrb_open();
    if (!vm.mrb) {
        Log::error("Ruby: could not open mruby VM");
        return false;
    }
    vm.mrb->ud = &vm;
    mrb_value error;
    bool success;
    {
        Arena arena(vm.mrb);
        success = protect(vm.mrb, [&](mrb_state* mrb) {
            RubyNative::registerBindings(mrb, allowEngineAccess);
            mrb_define_method(mrb, mrb->kernel_module, "require", requireFile, MRB_ARGS_REQ(1));
            mrb_define_method(mrb, mrb->kernel_module, "require_relative", requireRelative, MRB_ARGS_REQ(1));
            mrb_define_method(mrb, mrb->kernel_module, "import", importFile, MRB_ARGS_REQ(1));
            return mrb_nil_value();
        }, error);
        if (!success) reportError(vm.mrb, "VM setup", "", error);
    }
    if (!success) {
        RubyNative::shutdown(vm.mrb);
        mrb_close(vm.mrb);
        vm.mrb = nullptr;
    }
    return success;
}

void closeVm(Vm& vm) {
    if (!vm.mrb) return;
    RubyNative::shutdown(vm.mrb);
    mrb_close(vm.mrb);
    vm = {};
}

mrb_value scriptClass(mrb_state* mrb, mrb_value mod, const std::string& name) {
    size_t start = 0;
    while (start < name.size()) {
        const size_t end = name.find("::", start);
        const mrb_sym id = mrb_intern(mrb, name.data() + start, std::min(end, name.size()) - start);
        if (!mrb_const_defined_at(mrb, mod, id)) {
            mrb_raise(mrb, E_NAME_ERROR, "script class not found in Ruby module");
        }
        mod = mrb_const_get(mrb, mod, id);
        if (end == std::string::npos) break;
        if (!mrb_class_p(mod) && !mrb_module_p(mod)) {
            mrb_raise(mrb, E_TYPE_ERROR, "Ruby script class namespace is not a class or module");
        }
        start = end + 2;
    }
    if (!mrb_class_p(mod)) mrb_raise(mrb, E_TYPE_ERROR, "Ruby script entry is not a class");
    return mod;
}

std::string classNameFor(const std::string& name, const std::string& path) {
    if (!name.empty()) return name;
    const size_t slash = path.find_last_of('/');
    const size_t start = slash == std::string::npos ? 0 : slash + 1;
    const size_t end = path.find_last_of('.');
    std::string result;
    bool capitalize = true;
    for (size_t n = start; n < (end == std::string::npos || end < start ? path.size() : end); ++n) {
        char c = path[n];
        if (c == '_' || c == '-') {
            capitalize = true;
            continue;
        }
        if (capitalize && c >= 'a' && c <= 'z') c -= 'a' - 'A';
        capitalize = false;
        result += c;
    }
    return result;
}

mrb_value propertyValue(mrb_state* mrb, mrb_value object, const std::string& name, const std::string& ivar) {
    const auto getter = mrb_intern(mrb, name.data(), name.size());
    if (mrb_respond_to(mrb, object, getter)) return mrb_funcall_argv(mrb, object, getter, 0, nullptr);
    return mrb_iv_get(mrb, object, mrb_intern(mrb, ivar.data(), ivar.size()));
}

void assignProperty(mrb_state* mrb, mrb_value object, const std::string& setter,
                    const std::string& ivar, mrb_value value) {
    const auto method = mrb_intern(mrb, setter.data(), setter.size());
    if (mrb_respond_to(mrb, object, method)) mrb_funcall_argv(mrb, object, method, 1, &value);
    else mrb_iv_set(mrb, object, mrb_intern(mrb, ivar.data(), ivar.size()), value);
}

// Ruby callbacks can destroy the entity, so keep a copy of the handle and do not
// retain an iterator into the live instance map across calls back into the VM.
template<class F>
bool withInstance(uintptr_t handle, const char* action, F&& operation) {
    const auto it = runtime.instances.find(handle);
    if (it == runtime.instances.end()) return false;
    const Instance instance = it->second;
    RuntimeCall call;
    const auto mod = runtime.modules.find(instance.path);
    auto* mrb = runtime.mrb;
    Arena arena(mrb);
    SourceScope source(runtime, instance.path, mod == runtime.modules.end() ? mrb_nil_value() : mod->second.object);
    OwnerScope owner(mrb, handle);
    mrb_value result;
    if (!protect(mrb, [&](mrb_state* state) {
        mrb_gc_protect(state, instance.object);
        return operation(state, instance.object);
    }, result)) {
        reportError(mrb, action, instance.path, result);
        return false;
    }
    return true;
}

using Type = ScriptPropertyType;

bool numeric(mrb_value value, float& out) {
    if (mrb_integer_p(value)) out = static_cast<float>(mrb_integer(value));
    else if (mrb_float_p(value)) out = static_cast<float>(mrb_float(value));
    else return false;
    return std::isfinite(out);
}

bool vectorValue(mrb_state* mrb, mrb_value ruby, Type type, ScriptPropertyValue& out) {
    if (mrb_array_p(ruby)) {
        const int count = type == Type::Vector2 ? 2 : type == Type::Vector3 || type == Type::Color3 ? 3 : 4;
        float v[4] = {};
        if (RARRAY_LEN(ruby) != count) return false;
        for (int i = 0; i < count; ++i) if (!numeric(mrb_ary_ref(mrb, ruby, i), v[i])) return false;
        if (count == 2) out = Vector2(v[0], v[1]);
        else if (count == 3) out = Vector3(v[0], v[1], v[2]);
        else out = Vector4(v[0], v[1], v[2], v[3]);
        return true;
    }
    if (!mrb_data_p(ruby)) return false;
    const auto value = RubyNative::read(mrb, ruby);
    if (type == Type::Vector2) {
        if (const auto* v = NativeBinding::unwrap<Vector2>(value)) { out = *v; return true; }
    } else if (type == Type::Vector3 || type == Type::Color3) {
        if (const auto* v = NativeBinding::unwrap<Vector3>(value)) { out = *v; return true; }
    } else {
        if (const auto* v = NativeBinding::unwrap<Vector4>(value)) { out = *v; return true; }
    }
    return false;
}

bool readValue(mrb_state* mrb, mrb_value ruby, Type type, ScriptPropertyValue& out) {
    switch (type) {
        case Type::Bool:
            if (!mrb_true_p(ruby) && !mrb_false_p(ruby)) return false;
            out = static_cast<bool>(mrb_true_p(ruby));
            return true;
        case Type::Int:
            if (!mrb_integer_p(ruby) || mrb_integer(ruby) < std::numeric_limits<int>::min() ||
                mrb_integer(ruby) > std::numeric_limits<int>::max()) return false;
            out = static_cast<int>(mrb_integer(ruby));
            return true;
        case Type::Float: {
            float value;
            if (!numeric(ruby, value)) return false;
            out = value;
            return true;
        }
        case Type::String:
            if (!mrb_string_p(ruby)) return false;
            out = std::string(RSTRING_PTR(ruby), RSTRING_LEN(ruby));
            return true;
        case Type::EntityReference:
            if (!mrb_nil_p(ruby)) return false;
            out = EntityReference{};
            return true;
        default:
            return vectorValue(mrb, ruby, type, out);
    }
}

NativeBinding::Value toNative(const ScriptProperty& property) {
    switch (property.type) {
        case Type::Bool: return NativeBinding::wrap(property.getValue<bool>());
        case Type::Int: return NativeBinding::wrap(property.getValue<int>());
        case Type::Float: return NativeBinding::wrap(property.getValue<float>());
        case Type::String: return NativeBinding::wrap(property.getValue<std::string>());
        case Type::Vector2: return NativeBinding::wrap(property.getValue<Vector2>());
        case Type::Vector3:
        case Type::Color3: return NativeBinding::wrap(property.getValue<Vector3>());
        case Type::Vector4:
        case Type::Color4: return NativeBinding::wrap(property.getValue<Vector4>());
        case Type::EntityReference: return {};
    }
    return {};
}

bool rubyText(mrb_state* mrb, mrb_value value, std::string_view& text) {
    if (mrb_string_p(value)) {
        text = {RSTRING_PTR(value), static_cast<size_t>(RSTRING_LEN(value))};
    } else if (mrb_symbol_p(value)) {
        mrb_int length;
        const char* bytes = mrb_sym_name_len(mrb, mrb_symbol(value), &length);
        text = {bytes, static_cast<size_t>(length)};
    } else {
        return false;
    }
    return true;
}

mrb_value hashField(mrb_state* mrb, mrb_value hash, const char* field) {
    const mrb_value sym = mrb_symbol_value(mrb_intern_cstr(mrb, field));
    if (mrb_hash_key_p(mrb, hash, sym)) return mrb_hash_get(mrb, hash, sym);
    const mrb_value str = mrb_str_new_cstr(mrb, field);
    if (mrb_hash_key_p(mrb, hash, str)) return mrb_hash_get(mrb, hash, str);
    return mrb_nil_value();
}

bool validPropertyName(std::string_view name) {
    const auto alphabetic = [](unsigned char ch) {
        return ch == '_' || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch >= 0x80;
    };
    if (name.empty() || !alphabetic(name.front())) return false;
    return std::all_of(name.begin() + 1, name.end(), [&](unsigned char ch) {
        return alphabetic(ch) || (ch >= '0' && ch <= '9');
    });
}

bool explicitType(std::string_view type, ScriptProperty& property) {
    std::string lower(type);
    for (char& c : lower) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    if (lower == "bool" || lower == "boolean") property.type = Type::Bool;
    else if (lower == "int" || lower == "integer") property.type = Type::Int;
    else if (lower == "float" || lower == "number") property.type = Type::Float;
    else if (lower == "string") property.type = Type::String;
    else if (lower == "vector2") property.type = Type::Vector2;
    else if (lower == "vector3") property.type = Type::Vector3;
    else if (lower == "vector4") property.type = Type::Vector4;
    else if (lower == "color3") property.type = Type::Color3;
    else if (lower == "color4" || lower == "color") property.type = Type::Color4;
    else if (lower == "entity" || lower == "entityreference" || lower == "entity_reference") {
        property.type = Type::EntityReference;
        property.ptrTypeName = "EntityHandle";
    } else {
        const std::string className(type);
        const auto& registry = NativeBinding::registry();
        auto it = std::find_if(registry.classes.begin(), registry.classes.end(), [&](const auto& cls) {
            return cls.name == className;
        });
        if (it == registry.classes.end()) return false;
        const auto* cls = &*it;
        while (cls && cls->type != typeid(EntityHandle)) cls = registry.find(cls->base);
        if (!cls) return false;
        property.type = Type::EntityReference;
        property.ptrTypeName = className;
    }
    return true;
}

bool inferType(mrb_state* mrb, mrb_value value, ScriptProperty& property) {
    if (mrb_true_p(value) || mrb_false_p(value)) property.type = Type::Bool;
    else if (mrb_integer_p(value)) property.type = Type::Int;
    else if (mrb_float_p(value)) property.type = Type::Float;
    else if (mrb_string_p(value)) property.type = Type::String;
    else if (mrb_data_p(value)) {
        const auto native = RubyNative::read(mrb, value);
        if (NativeBinding::unwrap<Vector2>(native)) property.type = Type::Vector2;
        else if (NativeBinding::unwrap<Vector3>(native)) property.type = Type::Vector3;
        else if (NativeBinding::unwrap<Vector4>(native)) property.type = Type::Vector4;
        else return false;
    } else if (mrb_nil_p(value)) {
        property.type = Type::EntityReference;
        property.ptrTypeName = "EntityHandle";
    } else return false;
    return true;
}

bool describeProperty(mrb_state* mrb, mrb_value key, mrb_value descriptor, ScriptProperty& property) {
    std::string_view text;
    if (!rubyText(mrb, key, text) || !validPropertyName(text)) return false;
    property.name = text;
    property.displayName = property.name;
    auto value = descriptor;
    if (mrb_hash_p(descriptor)) {
        value = hashField(mrb, descriptor, "default");
        const auto type = hashField(mrb, descriptor, "type");
        if (!mrb_nil_p(type)) {
            if (!rubyText(mrb, type, text) || !explicitType(text, property)) return false;
        } else if (!inferType(mrb, value, property)) return false;
        auto label = hashField(mrb, descriptor, "display_name");
        if (mrb_nil_p(label)) label = hashField(mrb, descriptor, "displayName");
        if (rubyText(mrb, label, text)) property.displayName = text;
        if (property.type == Type::EntityReference) {
            const auto handleType = hashField(mrb, descriptor, "class");
            if (rubyText(mrb, handleType, text)) property.ptrTypeName = text;
        }
    } else if (!inferType(mrb, value, property)) return false;
    if (!readValue(mrb, value, property.type, property.defaultValue)) return false;
    property.value = property.defaultValue;
    return true;
}

} // namespace

void RubyBinding::create() {
    if (!runtime.mrb) openVm(runtime, true);
}

void RubyBinding::init() {
    if (!runtime.mrb || runtime.mainExecuted || pendingReset == Reset::Cleanup) return;
    Data data;
    if (!openProjectFile("main.rb", data)) return;
    RuntimeCall call;
    auto* mrb = runtime.mrb;
    Arena arena(mrb);
    OwnerScope owner(mrb, 0);
    mrb_value module, error;
    const char* bytes = reinterpret_cast<const char*>(data.getMemPtr());
    if (loadModule(runtime, "main.rb", bytes ? std::string_view(bytes, data.length()) : std::string_view(),
                   module, error)) {
        runtime.mainExecuted = true;
    } else {
        RubyNative::releaseSubscriptions(mrb, 0);
        reportError(mrb, "startup", "main.rb", error);
    }
}

void RubyBinding::enterRuntimeCall() {
    ++activeCalls;
}

void RubyBinding::leaveRuntimeCall() {
    if (--activeCalls != 0) return;
    const auto reset = std::exchange(pendingReset, Reset::None);
    if (reset == Reset::Cleanup) cleanup();
    else if (reset == Reset::Modules) clearLoadedProjectModules();
}

void RubyBinding::cleanup() {
    if (activeCalls) pendingReset = Reset::Cleanup;
    else closeVm(runtime);
}

void RubyBinding::clearLoadedProjectModules() {
    if (!runtime.mrb) return;
    if (activeCalls) {
        if (pendingReset == Reset::None) pendingReset = Reset::Modules;
        return;
    }
    RubyNative::releaseSubscriptions(runtime.mrb, 0);
    for (const auto& entry : runtime.modules) mrb_gc_unregister(runtime.mrb, entry.second.object);
    runtime.modules.clear();
    runtime.mainExecuted = false;
}

uintptr_t RubyBinding::instantiate(const ScriptEntry& entry, Scene* scene, Entity entity,
                                   const std::string& source, const std::string& path) {
    if (!runtime.mrb || pendingReset == Reset::Cleanup) return 0;
    RuntimeCall call;
    auto* mrb = runtime.mrb;
    const auto filename = logicalPath(path);
    const auto className = classNameFor(entry.className, filename);
    const auto handle = ++nextInstance;
    Arena arena(mrb);
    OwnerScope owner(mrb, handle);
    mrb_value module, result;
    const bool sceneWasActive = ScriptRuntime::isSceneActive(scene);
    const auto survivingScene = [&] {
        return !sceneWasActive || ScriptRuntime::isSceneActive(scene) ? scene : nullptr;
    };
    if (!loadModule(runtime, filename, source, module, result)) {
        reportError(mrb, "module load", filename, result);
        RubyNative::releaseSubscriptions(mrb, handle, survivingScene());
        return 0;
    }
    if (pendingReset == Reset::Cleanup || (sceneWasActive && !survivingScene())) {
        RubyNative::releaseSubscriptions(mrb, handle, survivingScene());
        return 0;
    }
    SourceScope sourceScope(runtime, filename, module);
    const auto sceneId = scene ? SceneManager::getScenePtrId(scene) : 0;
    const auto sceneValue = scene ? NativeBinding::wrap(scene) : NativeBinding::Value{};
    const auto entityValue = scene && entity != NULL_ENTITY
        ? NativeBinding::wrap(EntityHandle(scene, entity)) : NativeBinding::Value{};
    if (!protect(mrb, [&](mrb_state* state) {
        const auto cls = scriptClass(state, module, className);
        const auto object = mrb_funcall(state, cls, "allocate", 0);
        mrb_iv_set(state, object, mrb_intern_lit(state, "@scene"), RubyNative::push(state, sceneValue));
        mrb_iv_set(state, object, mrb_intern_lit(state, "@entity"), RubyNative::push(state, entityValue));
        mrb_funcall(state, object, "initialize", 0);
        mrb_gc_register(state, object);
        return object;
    }, result)) {
        reportError(mrb, "constructor", filename, result);
        RubyNative::releaseSubscriptions(mrb, handle, survivingScene());
        return 0;
    }
    if (pendingReset == Reset::Cleanup || (sceneWasActive && !survivingScene())) {
        RubyNative::releaseSubscriptions(mrb, handle, survivingScene());
        mrb_gc_unregister(mrb, result);
        return 0;
    }
    runtime.instances.emplace(handle, Instance{result, filename, entity, sceneId});
    return handle;
}

void RubyBinding::callInit(uintptr_t instance) {
    withInstance(instance, "init", [](mrb_state* state, mrb_value object) {
        const auto method = mrb_intern_lit(state, "init");
        if (mrb_respond_to(state, object, method)) return mrb_funcall_argv(state, object, method, 0, nullptr);
        return mrb_nil_value();
    });
}

void RubyBinding::release(uintptr_t instance, Scene* scene) {
    const auto it = runtime.instances.find(instance);
    if (it == runtime.instances.end()) return;
    const auto object = it->second.object;
    runtime.instances.erase(it);
    RubyNative::releaseSubscriptions(runtime.mrb, instance, scene);
    mrb_gc_unregister(runtime.mrb, object);
}

void RubyBinding::setProperty(uintptr_t instance, const ScriptProperty& property) {
    if (property.type == Type::EntityReference) return;
    const auto native = toNative(property);
    const auto setter = property.name + '=';
    const auto ivar = '@' + property.name;
    withInstance(instance, "set property", [&](mrb_state* state, mrb_value object) {
        assignProperty(state, object, setter, ivar, RubyNative::push(state, native));
        return mrb_nil_value();
    });
}

void RubyBinding::getProperty(uintptr_t instance, ScriptProperty& property) {
    const auto ivar = '@' + property.name;
    ScriptPropertyValue value;
    bool converted = false;
    if (withInstance(instance, "get property", [&](mrb_state* state, mrb_value object) {
        const auto ruby = propertyValue(state, object, property.name, ivar);
        if (property.type == Type::EntityReference && !mrb_nil_p(ruby)) {
            for (const auto& [id, target] : runtime.instances) {
                if (mrb_obj_eq(state, ruby, target.object)) {
                    value = EntityReference{target.entity, target.sceneId};
                    converted = true;
                    return mrb_nil_value();
                }
            }
            const auto native = RubyNative::read(state, ruby);
            if (const auto* handle = NativeBinding::unwrap<const EntityHandle>(native)) {
                value = EntityReference{handle->getEntity(), SceneManager::getScenePtrId(handle->getScene())};
                converted = true;
            }
        } else {
            converted = readValue(state, ruby, property.type, value);
        }
        return mrb_nil_value();
    }) && converted) property.value = std::move(value);
}

mrb_value RubyBinding::resolveInstance(mrb_state* state, uintptr_t instance) {
    if (!state || state != runtime.mrb) return mrb_nil_value();
    const auto target = runtime.instances.find(instance);
    return target == runtime.instances.end() ? mrb_nil_value() : target->second.object;
}

uintptr_t RubyBinding::instanceId(mrb_state* state, mrb_value object) {
    if (!state || state != runtime.mrb) return 0;
    for (const auto& [id, target] : runtime.instances) {
        if (mrb_obj_eq(state, object, target.object)) return id;
    }
    return 0;
}

void RubyBinding::setReference(uintptr_t instance, const ScriptProperty& property, Scene* scene,
                               Entity entity, uintptr_t sameLanguageInstance, ScriptRuntimeHandle foreignTarget) {
    const auto ruby = resolveInstance(runtime.mrb, sameLanguageInstance);
    const auto native = mrb_nil_p(ruby) && !foreignTarget && scene && entity != NULL_ENTITY
        ? NativeBinding::entityReference(scene, entity, property.ptrTypeName) : NativeBinding::Value{};
    const auto setter = property.name + '=';
    const auto ivar = '@' + property.name;
    withInstance(instance, "set entity reference", [&](mrb_state* state, mrb_value object) {
        auto value = ruby;
        if (mrb_nil_p(value) && foreignTarget) value = ScriptProxy::pushRuby(state, foreignTarget);
        if (mrb_nil_p(value)) value = RubyNative::push(state, native);
        assignProperty(state, object, setter, ivar, value);
        return mrb_nil_value();
    });
}

bool RubyBinding::accessProxy(uintptr_t instance, ScriptProxy::Operation operation, const std::string& name,
                              const std::vector<NativeBinding::Value>& args, NativeBinding::Value& result) {
    using Op = ScriptProxy::Operation;
    if (!validPropertyName(name) || (operation == Op::Set && args.size() != 1)) return false;
    const auto setter = name + '=';
    const auto ivar = '@' + name;
    std::vector<mrb_value> argv(args.size());
    bool found = false;
    const bool success = withInstance(instance, "proxy access", [&](mrb_state* state, mrb_value object) {
        const auto method = mrb_intern(state, name.data(), name.size());
        const bool responds = mrb_respond_to(state, object, method);
        switch (operation) {
            case Op::Get: {
                found = responds || mrb_iv_defined(state, object, mrb_intern(state, ivar.data(), ivar.size()));
                if (found) result = RubyNative::read(state, propertyValue(state, object, name, ivar));
                break;
            }
            case Op::Set:
                assignProperty(state, object, setter, ivar, RubyNative::push(state, args.front()));
                found = true;
                break;
            case Op::HasMethod:
                result = NativeBinding::wrap(responds);
                found = true;
                break;
            case Op::Call:
                if (!responds) break;
                for (size_t i = 0; i < args.size(); ++i) argv[i] = RubyNative::push(state, args[i]);
                result = RubyNative::read(state, mrb_funcall_argv(state, object, method,
                    static_cast<mrb_int>(argv.size()), argv.data()));
                found = true;
                break;
        }
        return mrb_nil_value();
    });
    return success && found;
}

bool RubyBinding::readProperties(const std::string& source, const std::string& path,
                                 const std::string& className, std::vector<ScriptProperty>& out) {
    Vm vm;
    if (!openVm(vm, false)) return false;
    struct VmScope {
        Vm& vm;
        ~VmScope() { closeVm(vm); }
    } close{vm};
    auto* mrb = vm.mrb;
    const auto filename = logicalPath(path);
    const auto name = classNameFor(className, filename);
    std::vector<ScriptProperty> values;
    Arena arena(mrb);
    mrb_value module, result;
    if (!loadModule(vm, filename, source, module, result)) {
        reportError(mrb, "property scan", filename, result);
        return false;
    }
    SourceScope sourceScope(vm, filename, module);
    if (!protect(mrb, [&](mrb_state* state) {
        const auto cls = scriptClass(state, module, name);
        const auto method = mrb_intern_lit(state, "properties");
        const auto constant = mrb_intern_lit(state, "PROPERTIES");
        auto properties = mrb_nil_value();
        if (mrb_respond_to(state, cls, method)) properties = mrb_funcall_argv(state, cls, method, 0, nullptr);
        else if (mrb_const_defined_at(state, cls, constant)) properties = mrb_const_get(state, cls, constant);
        if (!mrb_nil_p(properties) && !mrb_hash_p(properties)) {
            mrb_raise(state, E_TYPE_ERROR, "script properties must be declared as a Ruby Hash");
        }
        return properties;
    }, result)) {
        reportError(mrb, "property scan", filename, result);
        return false;
    }
    if (mrb_hash_p(result)) {
        const auto properties = result;
        mrb_value keys;
        if (!protect(mrb, [&](mrb_state* state) { return mrb_hash_keys(state, properties); }, keys)) {
            reportError(mrb, "property scan", filename, keys);
            return false;
        }
        for (mrb_int i = 0; i < RARRAY_LEN(keys); ++i) {
            ScriptProperty property;
            bool valid = false;
            Arena propertyArena(mrb);
            if (!protect(mrb, [&](mrb_state* state) {
                const auto key = mrb_ary_ref(state, keys, i);
                valid = describeProperty(state, key, mrb_hash_get(state, properties, key), property);
                return mrb_nil_value();
            }, result)) {
                reportError(mrb, "property scan", filename, result);
                return false;
            }
            if (!valid || std::any_of(values.begin(), values.end(), [&](const auto& entry) {
                return entry.name == property.name;
            })) {
                Log::error("Ruby property scan (%s): invalid or duplicate property '%s'", filename.c_str(), property.name.c_str());
                return false;
            }
            values.push_back(std::move(property));
        }
    }
    out = std::move(values);
    return true;
}

} // namespace doriax
