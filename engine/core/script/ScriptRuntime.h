// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include "Export.h"
#include "ecs/Entity.h"
#include "ScriptProperty.h"
#include <vector>

namespace doriax {

    class DORIAX_API ScriptRuntime {
        friend class Engine;
        struct Backend;
        static const Backend* backendFor(ScriptType type);
        static void stopInstance(ScriptRuntimeHandle handle);
        static void create();
        static void init();
        static void cleanup();

    public:
        static void initializeScripts(Scene* scene);
        static void cleanupScripts(Scene* scene, Entity entity);
        static void cleanupScripts(Scene* scene);
        static void clearLoadedProjectModules();
        static bool isSceneActive(Scene* scene);
        static uintptr_t getInstance(const ScriptRuntimeHandle& handle);
        static ScriptRuntimeHandle findHandle(ScriptType type, uintptr_t native);
        static bool isProxyTargetAlive(const ScriptRuntimeHandle& handle);
        static bool hasProxyProperty(const ScriptRuntimeHandle& handle, const std::string& name);
        static bool isAlive(const ScriptRuntimeHandle& handle) { return getInstance(handle) != 0; }
        static void syncToInstance(const ScriptProperty& property);
        static void syncFromInstance(ScriptProperty& property);
        static bool readProperties(ScriptType type, const std::string& source, const std::string& path,
                                   const std::string& className, std::vector<ScriptProperty>& out);
    };

}
