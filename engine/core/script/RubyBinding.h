// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include "Export.h"
#include "ecs/Entity.h"
#include "ScriptRuntimeHandle.h"

#include <cstdint>
#include <string>
#include <vector>

struct mrb_state;
struct mrb_value;

namespace doriax {

    namespace NativeBinding { struct Value; }
    namespace ScriptProxy { enum class Operation; }
    class Scene;
    struct ScriptEntry;
    struct ScriptProperty;

    class DORIAX_API RubyBinding {
    public:
        static void create();
        static void init();
        static void cleanup();
        static void clearLoadedProjectModules();

        // Native callbacks participate in deferred VM teardown.
        static void enterRuntimeCall();
        static void leaveRuntimeCall();

        static uintptr_t instantiate(const ScriptEntry& entry, Scene* scene, Entity entity,
                                     const std::string& source, const std::string& path);
        static void callInit(uintptr_t instance);
        static void release(uintptr_t instance, Scene* scene = nullptr);
        static void setProperty(uintptr_t instance, const ScriptProperty& property);
        static void getProperty(uintptr_t instance, ScriptProperty& property);
        static void setReference(uintptr_t instance, const ScriptProperty& property, Scene* scene,
                                 Entity entity, uintptr_t sameLanguageInstance, ScriptRuntimeHandle foreignTarget = {});
        static mrb_value resolveInstance(mrb_state* state, uintptr_t instance);
        static uintptr_t instanceId(mrb_state* state, mrb_value object);
        static bool accessProxy(uintptr_t instance, ScriptProxy::Operation operation, const std::string& name,
                                const std::vector<NativeBinding::Value>& args, NativeBinding::Value& result);
        static bool readProperties(const std::string& source, const std::string& path,
                                   const std::string& className, std::vector<ScriptProperty>& out);
    };

}
