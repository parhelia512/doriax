// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "PythonBinding.h"
#include "PythonBindingInternal.h"

#include "Engine.h"
#include "Log.h"
#include "Scene.h"
#include "ScriptRuntime.h"
#include "binding/PythonNative.h"
#include "io/Data.h"
#include "manager/SceneManager.h"
#include "object/EntityHandle.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <map>
#include <string_view>
#include <utility>

namespace doriax {
namespace {

constexpr int runtimeVm = 0;
constexpr int inspectionVm = 1;

struct Instance {
    py_TValue object;
    std::string path;
    Entity entity;
    uint32_t sceneId;
};

struct Module {
    py_Ref object;
    bool ready = false;
};

std::map<std::uintptr_t, Instance> instances;
std::map<std::string, Module> modules;
std::uintptr_t lastInstance = 0;
size_t activeCalls = 0;
bool initialized = false;
bool runtimeReady = false;
bool mainExecuted = false;
bool inspecting = false;

// A VM reset invalidates all py_Refs, so it must wait until every stack scope exits.
enum class Reset { None, Project, Cleanup };
Reset pendingReset = Reset::None;

using GcMark = decltype(py_Callbacks::gc_mark);
GcMark nativeGcMark = nullptr;
std::string runtimeImportDir;
std::string inspectionImportDir;

void markInstances(void (*mark)(py_Ref, void*), void* ctx) {
    if (nativeGcMark) nativeGcMark(mark, ctx);
    for (auto& entry : instances) mark(&entry.second.object, ctx);
}

class VmScope {
    int previous;
public:
    explicit VmScope(int index): previous(py_currentvm()) {
        if (index != previous) py_switchvm(index);
    }
    ~VmScope() {
        if (previous != py_currentvm()) py_switchvm(previous);
    }
};

class StackScope {
    py_StackRef base = py_peek(0);
public:
    ~StackScope() {
        const auto count = py_peek(0) - base;
        if (count > 0) py_shrink(static_cast<int>(count));
    }
};

class CallScope {
public:
    CallScope() { PythonBinding::enterRuntimeCall(); }
    ~CallScope() { PythonBinding::leaveRuntimeCall(); }
};

class OwnerScope {
    std::uintptr_t previous;
public:
    explicit OwnerScope(std::uintptr_t owner): previous(PythonNative::exchangeOwner(owner)) {}
    ~OwnerScope() { PythonNative::exchangeOwner(previous); }
};

std::string normalizedPath(std::string path) {
    std::replace(path.begin(), path.end(), '\\', '/');
    return path;
}

class ImportScope {
    std::string& dir;
    std::string previous;
public:
    explicit ImportScope(const std::string& path)
        : dir(py_currentvm() == inspectionVm ? inspectionImportDir : runtimeImportDir),
          previous(std::move(dir)) {
        const auto normalized = normalizedPath(path);
        const auto sep = normalized.find_last_of('/');
        dir = sep == std::string::npos ? std::string() : normalized.substr(0, sep + 1);
    }
    ~ImportScope() { dir = std::move(previous); }
};

void reportError(const char* action, const std::string& path) {
    char* error = py_formatexc();
    if (error) {
        Log::error("Python %s (%s):\n%s", action, path.c_str(), error);
        py_free(error);
    } else {
        Log::error("Python %s (%s)", action, path.c_str());
    }
    if (py_checkexc()) py_clearexc(nullptr);
}

bool openProjectFile(const std::string& path, Data& data, std::string* resolved = nullptr) {
    std::string file = "lua://" + path;
    if (data.open(file.c_str()) != FileErrors::FILEDATA_OK) {
        file = "lua://lua/" + path;
        if (data.open(file.c_str()) != FileErrors::FILEDATA_OK) return false;
    }
    if (resolved) *resolved = std::move(file);
    return true;
}

char* importFile(const char* file, int* size) {
    const auto path = normalizedPath(file);
    // Prefer source files; project asset packs do not contain pocketpy bytecode.
    if (path.size() < 3 || path.compare(path.size() - 3, 3, ".py") != 0) return nullptr;

    Data data;
    const bool inspection = py_currentvm() == inspectionVm;
    const auto& dir = inspection ? inspectionImportDir : runtimeImportDir;
    bool found = false;
    if (!dir.empty()) {
        const auto sibling = dir + path;
        const bool explicitPath = dir.find("://") != std::string::npos
            || dir.front() == '/' || (dir.size() > 1 && dir[1] == ':');
        // Absolute paths are only expected when the editor is inspecting a source file.
        if (explicitPath) {
            if (inspection || dir.compare(0, 6, "lua://") == 0) {
                found = data.open(sibling.c_str()) == FileErrors::FILEDATA_OK;
            }
        } else {
            found = openProjectFile(sibling, data);
        }
    }
    if (!found && !openProjectFile(path, data)) return nullptr;
    const auto length = data.length();
    if (length > static_cast<unsigned>(std::numeric_limits<int>::max())) return nullptr;
    char* text = static_cast<char*>(py_malloc(static_cast<size_t>(length) + 1));
    if (!text) return nullptr;
    if (length != 0) std::memcpy(text, data.getMemPtr(), length);
    text[length] = '\0';
    if (size) *size = static_cast<int>(length);
    return text;
}

void printPython(const char* text) { Log::print("%s", text); }

bool configureVm(bool inspection) {
    py_callbacks()->importfile = importFile;
    py_callbacks()->print = printPython;
    const auto module = py_newmodule("doriax");
    if (!PythonNative::registerBindings(module, inspection)) {
        reportError("could not register engine bindings", "doriax");
        return false;
    }
    if (!inspection) {
        nativeGcMark = py_callbacks()->gc_mark;
        py_callbacks()->gc_mark = markInstances;
    }
    return true;
}

void resetRuntime(Reset reset) {
    VmScope vm(runtimeVm);
    // clearCallbacks also invalidates native callback closures retained outside pocketpy.
    PythonNative::clearCallbacks();
    for (const auto& entry : instances) Engine::removeSubscriptionsByTag(PythonNative::ownerTag(entry.first));
    Engine::removeSubscriptionsByTag(PythonNative::ownerTag(0));
    instances.clear();
    modules.clear();
    runtimeImportDir.clear();
    nativeGcMark = nullptr;
    py_callbacks()->gc_mark = nullptr;
    py_resetvm();
    mainExecuted = false;
    runtimeReady = reset == Reset::Project && configureVm(false);
}

void requestReset(Reset reset) {
    if (!initialized || (!runtimeReady && reset == Reset::Cleanup)) return;
    if (reset > pendingReset) pendingReset = reset;
    if (activeCalls == 0) {
        const auto requested = std::exchange(pendingReset, Reset::None);
        resetRuntime(requested);
    }
}

bool execute(const std::string& source, const std::string& path, py_Ref module) {
    if (source.find('\0') != std::string::npos) {
        Log::error("Python source contains a NUL byte (%s)", path.c_str());
        return false;
    }
    if (!py_exec(source.c_str(), path.c_str(), EXEC_MODE, module)) {
        reportError("execution failed", path);
        return false;
    }
    return true;
}

py_Ref findClass(py_Ref module, const std::string& name, const std::string& path) {
    const auto cls = py_getdict(module, py_name(name.c_str()));
    if (!cls || !py_istype(cls, tp_type)) {
        Log::error("Python class '%s' not found in '%s'", name.c_str(), path.c_str());
        return nullptr;
    }
    return cls;
}

bool setAttribute(py_Ref object, const std::string& name, py_Ref value, const std::string& path) {
    if (py_setattr(object, py_name(name.c_str()), value)) return true;
    reportError(("could not set attribute '" + name + "'").c_str(), path);
    return false;
}

bool marshal(py_OutRef out, const ScriptPropertyValue& value) {
    return std::visit([out](const auto& item) {
        using T = std::decay_t<decltype(item)>;
        if constexpr (std::is_same_v<T, std::monostate> || std::is_same_v<T, EntityReference>) {
            py_newnone(out);
            return true;
        } else if constexpr (std::is_same_v<T, bool>) {
            py_newbool(out, item);
            return true;
        } else if constexpr (std::is_same_v<T, int>) {
            py_newint(out, item);
            return true;
        } else if constexpr (std::is_same_v<T, float>) {
            py_newfloat(out, item);
            return true;
        } else if constexpr (std::is_same_v<T, std::string>) {
            if (item.size() > static_cast<size_t>(std::numeric_limits<int>::max())) return false;
            py_newstrv(out, {item.data(), static_cast<int>(item.size())});
            return true;
        } else {
            return PythonNative::fromValue(out, NativeBinding::wrap(T(item)));
        }
    }, value);
}

std::string readString(py_Ref object) {
    int length = 0;
    const char* chars = py_tostrn(object, &length);
    return {chars, static_cast<size_t>(length)};
}

template <typename T, int N>
bool readVector(py_Ref object, ScriptPropertyValue& out) {
    if (py_islist(object) || py_istuple(object)) {
        const bool list = py_islist(object);
        if ((list ? py_list_len(object) : py_tuple_len(object)) != N) return false;
        float elements[N];
        for (int i = 0; i < N; ++i) {
            const auto item = list ? py_list_getitem(object, i) : py_tuple_getitem(object, i);
            if (!py_isfloat(item) && !py_isint(item)) return false;
            elements[i] = py_isfloat(item) ? static_cast<float>(py_tofloat(item)) : static_cast<float>(py_toint(item));
        }
        if constexpr (N == 2) out = T(elements[0], elements[1]);
        if constexpr (N == 3) out = T(elements[0], elements[1], elements[2]);
        if constexpr (N == 4) out = T(elements[0], elements[1], elements[2], elements[3]);
        return true;
    }
    NativeBinding::Value value;
    if (!PythonNative::toValue(object, value)) return false;
    const auto vector = NativeBinding::unwrap<const T>(value);
    if (!vector) return false;
    out = *vector;
    return true;
}

bool unmarshal(py_Ref object, ScriptPropertyType type, ScriptPropertyValue& out) {
    switch (type) {
        case ScriptPropertyType::Bool:
            if (!py_isbool(object)) return false;
            out = py_tobool(object);
            return true;
        case ScriptPropertyType::Int: {
            if (!py_isint(object)) return false;
            const auto value = py_toint(object);
            if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) return false;
            out = static_cast<int>(value);
            return true;
        }
        case ScriptPropertyType::Float:
            if (!py_isint(object) && !py_isfloat(object)) return false;
            out = py_isint(object) ? static_cast<float>(py_toint(object)) : static_cast<float>(py_tofloat(object));
            return true;
        case ScriptPropertyType::String:
            if (!py_isstr(object)) return false;
            out = readString(object);
            return true;
        case ScriptPropertyType::Vector2:
            return readVector<Vector2, 2>(object, out);
        case ScriptPropertyType::Vector3:
        case ScriptPropertyType::Color3:
            return readVector<Vector3, 3>(object, out);
        case ScriptPropertyType::Vector4:
        case ScriptPropertyType::Color4:
            return readVector<Vector4, 4>(object, out);
        case ScriptPropertyType::EntityReference: {
            if (py_isnone(object)) {
                out = EntityReference{};
                return true;
            }
            for (const auto& entry : instances) {
                if (py_isidentical(object, const_cast<py_Ref>(&entry.second.object))) {
                    out = EntityReference{entry.second.entity, entry.second.sceneId};
                    return true;
                }
            }
            NativeBinding::Value value;
            if (!PythonNative::toValue(object, value)) return false;
            const auto handle = NativeBinding::unwrap<const EntityHandle>(value);
            if (!handle) return false;
            out = EntityReference{handle->getEntity(), SceneManager::getScenePtrId(handle->getScene())};
            return true;
        }
    }
    return false;
}

bool namedType(std::string name, ScriptPropertyType& result) {
    static constexpr std::pair<std::string_view, ScriptPropertyType> types[] = {
        {"bool", ScriptPropertyType::Bool}, {"int", ScriptPropertyType::Int},
        {"float", ScriptPropertyType::Float}, {"str", ScriptPropertyType::String},
        {"string", ScriptPropertyType::String}, {"vector2", ScriptPropertyType::Vector2},
        {"vector3", ScriptPropertyType::Vector3}, {"vector4", ScriptPropertyType::Vector4},
        {"color3", ScriptPropertyType::Color3}, {"color4", ScriptPropertyType::Color4},
        {"entityreference", ScriptPropertyType::EntityReference}, {"entity", ScriptPropertyType::EntityReference}
    };
    for (auto& ch : name) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
    for (const auto& type : types) {
        if (type.first == name) {
            result = type.second;
            return true;
        }
    }
    return false;
}

bool inferType(py_Ref value, ScriptPropertyType& type) {
    if (py_isstr(value)) type = ScriptPropertyType::String;
    else if (py_isbool(value)) type = ScriptPropertyType::Bool;
    else if (py_isint(value)) type = ScriptPropertyType::Int;
    else if (py_isfloat(value)) type = ScriptPropertyType::Float;
    else if (py_isnone(value)) type = ScriptPropertyType::EntityReference;
    else if (py_islist(value) || py_istuple(value)) {
        switch (py_islist(value) ? py_list_len(value) : py_tuple_len(value)) {
            case 2: type = ScriptPropertyType::Vector2; break;
            case 3: type = ScriptPropertyType::Vector3; break;
            case 4: type = ScriptPropertyType::Vector4; break;
            default: return false;
        }
    } else {
        return namedType(py_tpname(py_typeof(value)), type);
    }
    return true;
}

py_Ref dictItem(py_Ref dictionary, const char* key) {
    return py_dict_getitem_by_str(dictionary, key) == 1 ? py_retval() : nullptr;
}

bool readProperty(py_Ref key, py_Ref declaration, void* context) {
    if (!py_isstr(key)) return TypeError("property name must be a string");
    ScriptProperty property;
    property.name = readString(key);
    if (property.name.empty() || property.name.find('\0') != std::string::npos) {
        return ValueError("property names must be nonempty and contain no NUL bytes");
    }
    property.displayName = property.name;
    py_Ref value = declaration;
    bool explicitlyTyped = false;
    StackScope stack;
    if (py_isdict(declaration)) {
        if (auto type = dictItem(declaration, "type")) {
            explicitlyTyped = (py_isstr(type) && namedType(readString(type), property.type))
                || (py_istype(type, tp_type) && namedType(py_tpname(py_totype(type)), property.type));
            if (!explicitlyTyped) return TypeError("invalid type for property '%s'", property.name.c_str());
        }
        if (auto label = dictItem(declaration, "displayName")) {
            if (!py_isstr(label)) return TypeError("displayName for '%s' must be a string", property.name.c_str());
            property.displayName = readString(label);
        }
        if (auto target = dictItem(declaration, "ptrTypeName")) {
            if (!py_isstr(target)) return TypeError("ptrTypeName for '%s' must be a string", property.name.c_str());
            property.ptrTypeName = readString(target);
        }
        value = dictItem(declaration, "default");
        if (py_checkexc()) return false;
        if (value) {
            py_push(value);
            value = py_peek(-1);
        } else if (explicitlyTyped && property.type == ScriptPropertyType::EntityReference) {
            value = py_None();
        } else {
            return ValueError("missing default for property '%s'", property.name.c_str());
        }
    }
    if (!(explicitlyTyped || inferType(value, property.type)) || !unmarshal(value, property.type, property.defaultValue)) {
        if (py_checkexc()) return false;
        return TypeError("invalid default for property '%s'", property.name.c_str());
    }
    property.value = property.defaultValue;
    static_cast<std::vector<ScriptProperty>*>(context)->push_back(std::move(property));
    return true;
}

} // namespace

void PythonBinding::enterRuntimeCall() { ++activeCalls; }

void PythonBinding::leaveRuntimeCall() {
    if (--activeCalls == 0 && pendingReset != Reset::None) {
        const auto reset = std::exchange(pendingReset, Reset::None);
        resetRuntime(reset);
    }
}

void PythonBinding::create() {
    if (runtimeReady || pendingReset != Reset::None) return;
    if (!initialized) {
        py_initialize();
        initialized = true;
    }
    VmScope vm(runtimeVm);
    if (py_getmodule("doriax")) {
        PythonNative::clearCallbacks();
        py_resetvm();
    }
    runtimeReady = configureVm(false);
}

void PythonBinding::init() {
    if (!runtimeReady || mainExecuted || pendingReset != Reset::None) return;
    Data data;
    std::string path;
    if (!openProjectFile("main.py", data, &path)) return;
    mainExecuted = true;
    CallScope call;
    VmScope vm(runtimeVm);
    StackScope stack;
    OwnerScope owner(0);
    ImportScope imports(path);
    const auto dataPtr = reinterpret_cast<const char*>(data.getMemPtr());
    if (!execute(data.length() ? std::string(dataPtr, data.length()) : std::string(), path, py_getmodule("__main__"))) {
        PythonNative::removeCallbacks(0);
        Engine::removeSubscriptionsByTag(PythonNative::ownerTag(0));
    }
}

void PythonBinding::cleanup() {
    // py_finalize() is irreversible; the engine may start again in this process.
    requestReset(Reset::Cleanup);
}

void PythonBinding::clearLoadedProjectModules() { requestReset(Reset::Project); }

std::uintptr_t PythonBinding::instantiate(const ScriptEntry& entry, Scene* scene, Entity entity,
        const std::string& source, const std::string& path) {
    if (!runtimeReady || pendingReset != Reset::None || lastInstance == std::numeric_limits<std::uintptr_t>::max()) return 0;
    const auto id = ++lastInstance;
    CallScope call;
    VmScope vm(runtimeVm);
    StackScope stack;
    OwnerScope owner(id);
    ImportScope imports(path);
    const auto fail = [&]() -> std::uintptr_t {
        PythonNative::removeCallbacks(id);
        const auto tag = PythonNative::ownerTag(id);
        Engine::removeSubscriptionsByTag(tag);
        if (scene && ScriptRuntime::isSceneActive(scene)) scene->removeSubscriptionsByTag(tag);
        return 0;
    };

    // pocketpy modules cannot be unloaded individually. Evaluate each file only once per VM.
    auto [module, added] = modules.try_emplace(normalizedPath(path));
    if (added) {
        module->second.object = py_newmodule(("__doriax_script_" + std::to_string(id)).c_str());
        module->second.ready = execute(source, path, module->second.object);
    }
    if (!module->second.ready || pendingReset != Reset::None) return fail();
    const auto cls = findClass(module->second.object, entry.className, path);
    if (!cls) return fail();
    if (!py_call(cls, 0, nullptr)) {
        reportError("constructor failed", path);
        return fail();
    }
    py_push(py_retval());
    const auto self = py_peek(-1);
    py_pushnone();
    const auto value = py_peek(-1);
    if (pendingReset != Reset::None || (scene && !ScriptRuntime::isSceneActive(scene))) return fail();
    if (!PythonNative::fromValue(value, NativeBinding::wrap(scene))) {
        reportError("could not wrap scene", path);
        return fail();
    }
    if (!setAttribute(self, "scene", value, path)) return fail();
    py_newint(value, entity);
    if (!setAttribute(self, "entity", value, path)) return fail();
    if (!PythonNative::fromValue(value, NativeBinding::wrap(EntityHandle(scene, entity)))) {
        reportError("could not wrap entity", path);
        return fail();
    }
    if (!setAttribute(self, "object", value, path) || pendingReset != Reset::None) return fail();
    instances.emplace(id, Instance{*self, path, entity, SceneManager::getScenePtrId(scene)});
    return id;
}

void PythonBinding::callInit(std::uintptr_t id) {
    const auto entry = instances.find(id);
    if (!runtimeReady || pendingReset != Reset::None || entry == instances.end()) return;
    CallScope call;
    VmScope vm(runtimeVm);
    StackScope stack;
    OwnerScope owner(id);
    const auto path = entry->second.path;
    ImportScope imports(path);
    py_push(&entry->second.object);
    if (!py_getattr(py_peek(-1), py_name("init"))) {
        if (py_matchexc(tp_AttributeError)) py_clearexc(nullptr);
        else reportError("could not access init()", path);
        return;
    }
    py_push(py_retval());
    if (!py_call(py_peek(-1), 0, nullptr)) reportError("init() failed", path);
}

void PythonBinding::release(std::uintptr_t id, Scene* scene) {
    if (!runtimeReady || instances.erase(id) == 0) return;
    CallScope call;
    VmScope vm(runtimeVm);
    PythonNative::removeCallbacks(id);
    const auto tag = PythonNative::ownerTag(id);
    Engine::removeSubscriptionsByTag(tag);
    if (scene) scene->removeSubscriptionsByTag(tag);
}

void PythonBinding::setProperty(std::uintptr_t id, const ScriptProperty& property) {
    const auto entry = instances.find(id);
    if (!runtimeReady || pendingReset != Reset::None || entry == instances.end()
            || property.type == ScriptPropertyType::EntityReference) return;
    CallScope call;
    VmScope vm(runtimeVm);
    StackScope stack;
    OwnerScope owner(id);
    const auto path = entry->second.path;
    ImportScope imports(path);
    py_push(&entry->second.object);
    const auto self = py_peek(-1);
    py_pushnone();
    const auto value = py_peek(-1);
    if (marshal(value, property.value)) setAttribute(self, property.name, value, path);
    else reportError("could not convert property value", path);
}

void PythonBinding::getProperty(std::uintptr_t id, ScriptProperty& property) {
    const auto entry = instances.find(id);
    if (!runtimeReady || pendingReset != Reset::None || entry == instances.end()) return;
    CallScope call;
    VmScope vm(runtimeVm);
    StackScope stack;
    OwnerScope owner(id);
    const auto path = entry->second.path;
    ImportScope imports(path);
    py_push(&entry->second.object);
    if (!py_getattr(py_peek(-1), py_name(property.name.c_str()))) {
        if (py_matchexc(tp_AttributeError)) py_clearexc(nullptr);
        else reportError("could not read property", path);
        return;
    }
    py_push(py_retval());
    if (!unmarshal(py_peek(-1), property.type, property.value)) reportError("invalid property value", path);
}

void PythonBinding::setReference(std::uintptr_t id, const ScriptProperty& property,
        Scene* scene, Entity entity, std::uintptr_t sameLanguageInstance, ScriptRuntimeHandle foreignTarget) {
    const auto entry = instances.find(id);
    if (!runtimeReady || pendingReset != Reset::None || entry == instances.end()) return;
    CallScope call;
    VmScope vm(runtimeVm);
    StackScope stack;
    OwnerScope owner(id);
    const auto path = entry->second.path;
    ImportScope imports(path);
    py_push(&entry->second.object);
    const auto self = py_peek(-1);
    const auto target = instances.find(sameLanguageInstance);
    py_pushnone();
    const auto value = py_peek(-1);
    if (target != instances.end()) {
        py_assign(value, &target->second.object);
    } else if (foreignTarget && ScriptProxy::pushPython(value, foreignTarget)) {
        // Keep the proxy while the coordinator can resolve the foreign handle.
    } else if (py_checkexc()) {
        reportError("could not create script reference proxy", path);
        return;
    } else if (!scene || entity == NULL_ENTITY) py_newnone(value);
    else if (!PythonNative::fromValue(value, NativeBinding::entityReference(scene, entity, property.ptrTypeName))) {
        reportError("could not wrap entity reference", path);
        return;
    }
    setAttribute(self, property.name, value, path);
}

py_Ref PythonBindingInternal::findInstance(std::uintptr_t id) {
    if (!runtimeReady || pendingReset != Reset::None || py_currentvm() != runtimeVm) return nullptr;
    const auto entry = instances.find(id);
    return entry == instances.end() ? nullptr : &entry->second.object;
}

std::uintptr_t PythonBindingInternal::instanceId(py_Ref object) {
    if (!object || !runtimeReady || pendingReset != Reset::None || py_currentvm() != runtimeVm) return 0;
    for (const auto& [id, instance] : instances) {
        if (py_isidentical(object, const_cast<py_Ref>(&instance.object))) return id;
    }
    return 0;
}

bool PythonBindingInternal::instanceLocation(std::uintptr_t id, Scene*& scene, Entity& entity) {
    const auto entry = instances.find(id);
    if (!runtimeReady || pendingReset != Reset::None || entry == instances.end()) return false;
    scene = SceneManager::getScenePtr(entry->second.sceneId);
    entity = entry->second.entity;
    return scene != nullptr;
}

bool PythonBindingInternal::accessProxy(std::uintptr_t id, ScriptProxy::Operation op,
        const std::string& name, const std::vector<NativeBinding::Value>& args, NativeBinding::Value& out) {
    const auto entry = instances.find(id);
    if (!runtimeReady || pendingReset != Reset::None || entry == instances.end()) return false;
    CallScope call;
    VmScope vm(runtimeVm);
    if (py_checkexc()) return false;
    StackScope stack;
    OwnerScope owner(id);
    const auto path = entry->second.path;
    ImportScope imports(path);
    py_push(&entry->second.object);
    const auto self = py_peek(-1);
    const auto attribute = py_name(name.c_str());
    const auto fail = [&]() {
        reportError(("script proxy could not access '" + name + "'").c_str(), path);
        return false;
    };
    if (op == ScriptProxy::Operation::Set) {
        if (args.size() != 1) return false;
        py_pushnone();
        if (!PythonNative::fromValue(py_peek(-1), args.front())) return fail();
        return setAttribute(self, name, py_peek(-1), path);
    }
    if (!py_getattr(self, attribute)) {
        if (!py_matchexc(tp_AttributeError)) return fail();
        py_clearexc(nullptr);
        if (op != ScriptProxy::Operation::HasMethod) return false;
        out = NativeBinding::wrap(false);
        return true;
    }
    py_push(py_retval());
    const auto member = py_peek(-1);
    if (op == ScriptProxy::Operation::HasMethod) {
        out = NativeBinding::wrap(py_callable(member));
        return true;
    }
    if (op == ScriptProxy::Operation::Call) {
        if (!py_callable(member) || args.size() > std::numeric_limits<uint16_t>::max()) return false;
        py_pushnil();
        for (const auto& arg : args) {
            py_pushnone();
            if (!PythonNative::fromValue(py_peek(-1), arg)) return fail();
        }
        if (!py_vectorcall(static_cast<uint16_t>(args.size()), 0)) return fail();
        py_push(py_retval());
    }
    if (PythonNative::toValue(py_peek(-1), out)) return true;
    return py_checkexc() ? fail() : false;
}

bool PythonBinding::readProperties(const std::string& source, const std::string& path,
        const std::string& className, std::vector<ScriptProperty>& out) {
    if (inspecting) return false;
    if (!initialized) {
        py_initialize();
        initialized = true;
    }
    CallScope call;
    VmScope vm(inspectionVm);
    struct Inspection {
        Inspection() { inspecting = true; }
        ~Inspection() {
            PythonNative::clearCallbacks();
            py_resetvm();
            inspecting = false;
        }
    } inspection;
    StackScope stack;
    ImportScope imports(path);
    if (!configureVm(true)) return false;
    const auto module = py_getmodule("__main__");
    if (!execute(source, path, module)) return false;
    const auto cls = findClass(module, className, path);
    if (!cls) return false;
    auto properties = py_tpfindname(py_totype(cls), py_name("properties"));
    if (!properties) properties = py_tpfindname(py_totype(cls), py_name("__properties__"));
    std::vector<ScriptProperty> inspected;
    if (properties && (!py_isdict(properties) || !py_dict_apply(properties, readProperty, &inspected))) {
        reportError("invalid class properties dictionary", path);
        return false;
    }
    out = std::move(inspected);
    return true;
}

} // namespace doriax
