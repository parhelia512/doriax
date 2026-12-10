// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include <cstdint>

namespace doriax {

    enum class ScriptType { CPP, LUA, PYTHON, RUBY };

    struct ScriptRuntimeHandle {
        ScriptType type = ScriptType::CPP;
        uintptr_t id = 0;
        unsigned int generation = 0;

        explicit operator bool() const { return id != 0; }
    };

}
