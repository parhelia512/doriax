// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "ScriptRuntime.h"
#include "LuaBinding.h"
#ifdef DORIAX_PYTHON
#include "PythonBinding.h"
#endif
#ifdef DORIAX_RUBY
#include "RubyBinding.h"
#endif
#include "io/Data.h"
#include "manager/BundleManager.h"
#include "manager/SceneManager.h"
#include "Scene.h"
#include "Log.h"
#include <algorithm>
#include <map>
#include <memory>

using namespace doriax;

struct ScriptRuntime::Backend {
    void (*create)();
    void (*init)();
    void (*cleanup)();
    void (*clearModules)();
    uintptr_t (*instantiate)(const ScriptEntry&, Scene*, Entity, const std::string&, const std::string&);
    void (*callInit)(uintptr_t);
    void (*release)(uintptr_t, Scene*);
    void (*setReference)(uintptr_t, const ScriptProperty&, Scene*, Entity, uintptr_t, ScriptRuntimeHandle);
    void (*setProperty)(uintptr_t, const ScriptProperty&);
    void (*getProperty)(uintptr_t, ScriptProperty&);
    bool (*readProperties)(const std::string&, const std::string&, const std::string&, std::vector<ScriptProperty>&);
};

const ScriptRuntime::Backend* ScriptRuntime::backendFor(ScriptType type) {
    static const Backend lua = {LuaBinding::createLuaState, LuaBinding::init, LuaBinding::cleanup,
        LuaBinding::clearLoadedProjectModules, LuaBinding::instantiate, LuaBinding::callInit,
        [](uintptr_t ref, Scene* scene) {
            LuaBinding::removeScriptSubscriptions(scene, static_cast<int>(ref));
            LuaBinding::release(ref);
        }, LuaBinding::setReference, nullptr, nullptr, nullptr};
    if (type == ScriptType::LUA) return &lua;
#ifdef DORIAX_PYTHON
    static const Backend python = {PythonBinding::create, PythonBinding::init, PythonBinding::cleanup,
        PythonBinding::clearLoadedProjectModules, PythonBinding::instantiate, PythonBinding::callInit,
        PythonBinding::release, PythonBinding::setReference, PythonBinding::setProperty,
        PythonBinding::getProperty, PythonBinding::readProperties};
    if (type == ScriptType::PYTHON) return &python;
#endif
#ifdef DORIAX_RUBY
    static const Backend ruby = {RubyBinding::create, RubyBinding::init, RubyBinding::cleanup,
        RubyBinding::clearLoadedProjectModules, RubyBinding::instantiate, RubyBinding::callInit,
        RubyBinding::release, RubyBinding::setReference, RubyBinding::setProperty,
        RubyBinding::getProperty, RubyBinding::readProperties};
    if (type == ScriptType::RUBY) return &ruby;
#endif
    return nullptr;
}

namespace {
constexpr ScriptType languages[] = {ScriptType::LUA, ScriptType::PYTHON, ScriptType::RUBY};
struct Instance {
    ScriptRuntimeHandle handle;
    Scene* scene;
    Entity entity;
    uintptr_t native;
};
struct Batch { bool cancelled = false; };
struct RuntimeState {
    unsigned int generation = 0;
    uintptr_t nextId = 1;
    bool active = false;
    size_t constructionDepth = 0;
    std::map<uintptr_t, Instance> instances;
    std::map<Scene*, std::shared_ptr<Batch>> batches;
    std::vector<ScriptRuntimeHandle> deferred;
};
RuntimeState& runtime() {
    // Static game scenes can outlive the engine during process teardown.
    static auto* state = new RuntimeState;
    return *state;
}
Instance* findInstance(const ScriptRuntimeHandle& handle) {
    auto& state = runtime();
    if (!handle || handle.generation != state.generation) return nullptr;
    auto it = state.instances.find(handle.id);
    if (it == state.instances.end() || it->second.handle.type != handle.type) return nullptr;
    return &it->second;
}
ScriptEntry* findEntry(const Instance& instance) {
    auto* component = instance.scene->findComponent<ScriptComponent>(instance.entity);
    if (!component) return nullptr;
    for (auto& entry : component->scripts) {
        if (entry.runtimeHandle.id == instance.handle.id && entry.runtimeHandle.generation == instance.handle.generation)
            return &entry;
    }
    return nullptr;
}
}

bool ScriptRuntime::isSceneActive(Scene* scene) {
    return runtime().batches.count(scene) != 0;
}

uintptr_t ScriptRuntime::getInstance(const ScriptRuntimeHandle& handle) {
    auto* record = findInstance(handle);
    return record ? record->native : 0;
}

ScriptRuntimeHandle ScriptRuntime::findHandle(ScriptType type, uintptr_t native) {
    if (!native) return {};
    for (const auto& [id, record] : runtime().instances) {
        if (record.handle.type == type && record.native == native) return record.handle;
    }
    return {};
}

bool ScriptRuntime::isProxyTargetAlive(const ScriptRuntimeHandle& handle) {
    auto* record = findInstance(handle);
    return record && record->native && findEntry(*record) && findEntry(*record)->enabled;
}

bool ScriptRuntime::hasProxyProperty(const ScriptRuntimeHandle& handle, const std::string& name) {
    auto* record = findInstance(handle);
    auto* entry = record ? findEntry(*record) : nullptr;
    if (!entry || !entry->enabled || !record->native) return false;
    return std::any_of(entry->properties.begin(), entry->properties.end(),
        [&name](const ScriptProperty& property) { return property.name == name; });
}

void ScriptRuntime::create() {
    auto& state = runtime();
    if (state.active) return;
    ++state.generation;
    for (auto language : languages) {
        if (auto* backend = backendFor(language)) backend->create();
    }
    state.active = true;
}

void ScriptRuntime::init() {
    for (auto language : languages) {
        if (auto* backend = backendFor(language)) backend->init();
    }
}

void ScriptRuntime::initializeScripts(Scene* scene) {
    auto& state = runtime();
    if (!scene || !state.active) return;
    auto& slot = state.batches[scene];
    if (!slot) slot = std::make_shared<Batch>();
    const auto batch = slot;
    std::vector<std::pair<Entity, size_t>> pending;
    auto scripts = scene->getComponentArray<ScriptComponent>();
    for (size_t i = 0; i < scripts->size(); ++i) {
        Entity entity = scripts->getEntity(i);
        if (BundleManager::isStopping(scene, entity)) continue;
        const auto& entries = scripts->getComponentFromIndex(i).scripts;
        for (size_t j = 0; j < entries.size(); ++j) {
            if (entries[j].enabled && entries[j].type != ScriptType::CPP) pending.emplace_back(entity, j);
        }
    }
    ++state.constructionDepth;
    for (const auto& [entity, index] : pending) {
        if (batch->cancelled) break;
        auto* component = scene->findComponent<ScriptComponent>(entity);
        if (!component || index >= component->scripts.size() || BundleManager::isStopping(scene, entity)) continue;
        auto& entry = component->scripts[index];
        if (!entry.enabled || entry.type == ScriptType::CPP) continue;
        auto* prior = findInstance(entry.runtimeHandle);
        if (prior && prior->scene == scene && prior->entity == entity && prior->handle.type == entry.type) continue;
        const Backend* backend = backendFor(entry.type);
        if (!backend) {
            Log::error("%s scripting is disabled for '%s'", entry.type == ScriptType::PYTHON ? "Python" : "Ruby", entry.path.c_str());
            continue;
        }
        const auto path = entry.path;
        const auto filename = entry.type == ScriptType::LUA ? LuaBinding::resolveScriptPath(path) : "lua://" + path;
        Data file;
        if (file.open(filename.c_str()) != FileErrors::FILEDATA_OK &&
            (filename != "lua://" + path || file.open(("lua://lua/" + path).c_str()) != FileErrors::FILEDATA_OK)) {
            Log::error("Script file not found: %s", path.c_str());
            continue;
        }
        const auto handle = ScriptRuntimeHandle{entry.type, state.nextId++, state.generation};
        entry.runtimeHandle = handle;
        state.instances.emplace(handle.id, Instance{handle, scene, entity, 0});
        // A constructor can start a nested bundle, replace the component, or unload this scene.
        const ScriptEntry snapshot = entry;
        const std::string source = file.length() ? std::string(reinterpret_cast<const char*>(file.getMemPtr()), file.length()) : std::string();
        const auto native = backend->instantiate(snapshot, scene, entity, source, path);
        auto* record = findInstance(handle);
        auto* live = record ? findEntry(*record) : nullptr;
        if (record) record->native = native;
        if (!native || !live || !live->enabled || live->type != snapshot.type || live->path != path || live->className != snapshot.className) {
            if (record) stopInstance(handle);
            else if (native) backend->release(native, batch->cancelled ? nullptr : scene);
            continue;
        }
        for (auto& prop : live->properties) prop.runtimeHandle = handle;
        const auto properties = live->properties;
        for (auto prop : properties) {
            if (!isAlive(handle)) break;
            if (prop.type != ScriptPropertyType::EntityReference) prop.syncToMember();
        }
        state.deferred.push_back(handle);
    }
    if (--state.constructionDepth != 0) return;
    std::vector<ScriptRuntimeHandle> started;
    started.swap(state.deferred);
    for (const auto& handle : started) {
        auto* record = findInstance(handle);
        auto* entry = record ? findEntry(*record) : nullptr;
        if (!entry || !entry->enabled) continue;
        const auto properties = entry->properties;
        for (const auto& prop : properties) {
            if (prop.type == ScriptPropertyType::EntityReference) syncToInstance(prop);
        }
    }
    for (const auto& handle : started) {
        auto* record = findInstance(handle);
        auto* entry = record ? findEntry(*record) : nullptr;
        if (entry && entry->enabled) backendFor(handle.type)->callInit(record->native);
    }
}

void ScriptRuntime::syncToInstance(const ScriptProperty& prop) {
    const auto* record = findInstance(prop.runtimeHandle);
    if (!record || !record->native) return;
    const auto* backend = backendFor(record->handle.type);
    if (prop.type != ScriptPropertyType::EntityReference) {
        if (backend->setProperty) backend->setProperty(record->native, prop);
        return;
    }
    const auto target = prop.getValue<EntityReference>();
    Scene* scene = target.sceneId ? SceneManager::getScenePtr(target.sceneId) : record->scene;
    uintptr_t targetInstance = 0;
    ScriptRuntimeHandle foreignTarget;
    if (scene && target.entity && scene->isEntityCreated(target.entity)) {
        if (auto* component = scene->findComponent<ScriptComponent>(target.entity)) {
            for (const auto& entry : component->scripts) {
                if (!entry.enabled || !entry.runtimeHandle ||
                    (!prop.ptrTypeName.empty() && prop.ptrTypeName != entry.className)) continue;
                const auto native = getInstance(entry.runtimeHandle);
                if (!native) continue;
                if (entry.type == record->handle.type) {
                    targetInstance = native;
                    break;
                }
                if (!foreignTarget) foreignTarget = entry.runtimeHandle;
            }
        }
    } else {
        scene = nullptr;
    }
    backend->setReference(record->native, prop, scene, scene ? target.entity : NULL_ENTITY,
                          targetInstance, foreignTarget);
}

void ScriptRuntime::syncFromInstance(ScriptProperty& prop) {
    auto* record = findInstance(prop.runtimeHandle);
    if (!record || !record->native) return;
    auto* backend = backendFor(record->handle.type);
    if (backend->getProperty) backend->getProperty(record->native, prop);
}

void ScriptRuntime::stopInstance(ScriptRuntimeHandle handle) {
    auto* found = findInstance(handle);
    if (!found) return;
    const Instance record = *found;
    runtime().instances.erase(handle.id);
    if (auto* entry = findEntry(record)) {
        entry->runtimeHandle = {};
        for (auto& prop : entry->properties) prop.runtimeHandle = {};
    }
    if (record.native) backendFor(handle.type)->release(record.native, record.scene);
}

void ScriptRuntime::cleanupScripts(Scene* scene, Entity entity) {
    if (!scene || runtime().instances.empty()) return;
    auto* component = scene->findComponent<ScriptComponent>(entity);
    if (!component) return;
    std::vector<ScriptRuntimeHandle> handles;
    for (const auto& entry : component->scripts) {
        const auto* found = findInstance(entry.runtimeHandle);
        if (found && found->scene == scene && found->entity == entity) handles.push_back(found->handle);
    }
    for (auto handle : handles) stopInstance(handle);
}

void ScriptRuntime::cleanupScripts(Scene* scene) {
    auto& state = runtime();
    auto batch = state.batches.find(scene);
    if (batch == state.batches.end()) return;
    batch->second->cancelled = true;
    state.batches.erase(batch);
    std::vector<ScriptRuntimeHandle> handles;
    for (const auto& [id, record] : state.instances) {
        if (record.scene == scene) handles.push_back(record.handle);
    }
    for (auto handle : handles) stopInstance(handle);
}

void ScriptRuntime::clearLoadedProjectModules() {
    auto& state = runtime();
    if (!state.active) return;
    while (!state.batches.empty()) cleanupScripts(state.batches.begin()->first);
    state.deferred.clear();
    for (auto language : languages) {
        if (const auto* backend = backendFor(language)) backend->clearModules();
    }
}

void ScriptRuntime::cleanup() {
    auto& state = runtime();
    if (!state.active) return;
    state.active = false;
    while (!state.batches.empty()) cleanupScripts(state.batches.begin()->first);
    state.deferred.clear();
    for (auto language : languages) {
        if (const auto* backend = backendFor(language)) backend->cleanup();
    }
}

bool ScriptRuntime::readProperties(ScriptType type, const std::string& source, const std::string& path,
                                   const std::string& className, std::vector<ScriptProperty>& out) {
    const auto* backend = backendFor(type);
    return backend && backend->readProperties && backend->readProperties(source, path, className, out);
}
