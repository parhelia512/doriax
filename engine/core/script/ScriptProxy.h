// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#pragma once

#include "binding/NativeBindings.h"

#ifdef DORIAX_PYTHON
#include <pocketpy.h>
#endif
#ifdef DORIAX_RUBY
#include <mruby.h>
#endif

struct lua_State;

namespace doriax::ScriptProxy {

enum class Operation { Get, Set, HasMethod, Call };
enum class Member { Stale, Missing, Property, Method };
using Values = NativeBinding::Value::Array;

bool isAlive(ScriptRuntimeHandle handle);
Member member(ScriptRuntimeHandle handle, const std::string& name);
bool access(ScriptRuntimeHandle handle, Operation op, const std::string& name,
            const Values& args, NativeBinding::Value& out);

void pushLua(lua_State* state, ScriptRuntimeHandle handle);
bool accessLua(uintptr_t instance, Operation op, const std::string& name,
               const Values& args, NativeBinding::Value& out);

#ifdef DORIAX_PYTHON
bool pushPython(py_OutRef out, ScriptRuntimeHandle handle);
#endif
#ifdef DORIAX_RUBY
mrb_value pushRuby(mrb_state* state, ScriptRuntimeHandle handle);
#endif

} // namespace doriax::ScriptProxy
