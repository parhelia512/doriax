// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include "ScriptProxy.h"

#include <cstdint>
#include <pocketpy.h>

namespace doriax { class Scene; }

namespace doriax::PythonBindingInternal {

    // Runtime VM only. Root the borrowed reference on the Python stack before calling user code.
    py_Ref findInstance(std::uintptr_t instance);
    std::uintptr_t instanceId(py_Ref object);
    bool instanceLocation(std::uintptr_t instance, Scene*& scene, Entity& entity);

    bool accessProxy(std::uintptr_t instance, ScriptProxy::Operation op, const std::string& name,
            const std::vector<NativeBinding::Value>& args, NativeBinding::Value& out);

}
