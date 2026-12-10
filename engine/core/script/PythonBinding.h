// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include "component/ScriptComponent.h"
#include "ScriptRuntimeHandle.h"

#include <cstdint>
#include <string>
#include <vector>

namespace doriax {

    class Scene;

    class DORIAX_API PythonBinding {
    public:
        static void create();
        static void init();
        static void cleanup();
        static void clearLoadedProjectModules();

        static std::uintptr_t instantiate(const ScriptEntry& entry, Scene* scene, Entity entity,
                const std::string& source, const std::string& path);
        static void callInit(std::uintptr_t instance);
        static void release(std::uintptr_t instance, Scene* scene = nullptr);
        static void setProperty(std::uintptr_t instance, const ScriptProperty& property);
        static void getProperty(std::uintptr_t instance, ScriptProperty& property);
        static void setReference(std::uintptr_t instance, const ScriptProperty& property,
                Scene* scene, Entity entity, std::uintptr_t sameLanguageInstance,
                ScriptRuntimeHandle foreignTarget = {});
        static bool readProperties(const std::string& source, const std::string& path,
                const std::string& className, std::vector<ScriptProperty>& out);

        // The native adapter brackets externally dispatched callbacks with these calls.
        static void enterRuntimeCall();
        static void leaveRuntimeCall();
    };

}
