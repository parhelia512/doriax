// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#ifndef SCRIPT_COMPONENT_H
#define SCRIPT_COMPONENT_H

#include "ScriptProperty.h"
#include <vector>

namespace doriax{

    inline constexpr bool isLuaScriptType(ScriptType type) {
        return type == ScriptType::LUA;
    }

    inline constexpr bool isCppScriptType(ScriptType type) {
        return type == ScriptType::CPP;
    }

    inline constexpr bool isEmbeddedScriptType(ScriptType type) {
        return type == ScriptType::PYTHON || type == ScriptType::RUBY;
    }

    struct DORIAX_API ScriptEntry {
        ScriptType type = ScriptType::CPP;
        std::string path;        // .cpp, .lua, .py or .rb
        std::string headerPath;  // for C++; empty for interpreted scripts
        std::string className;   // C++ class or interpreted module name (file base name)
        bool enabled = false;
        std::vector<ScriptProperty> properties;

        ScriptRuntimeHandle runtimeHandle;
        void* instance = nullptr; // Native C++ instance
        size_t typeIndex = 0; // scriptTypeIndex of a C++ instance, 0 for non-C++ scripts
    };

    struct DORIAX_API ScriptComponent {
        std::vector<ScriptEntry> scripts;
    };

}

#endif //SCRIPT_COMPONENT_H
