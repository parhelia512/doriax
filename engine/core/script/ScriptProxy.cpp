// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "ScriptProxy.h"
#include "ScriptRuntime.h"
#ifdef DORIAX_PYTHON
#include "PythonBindingInternal.h"
#endif
#ifdef DORIAX_RUBY
#include "RubyBinding.h"
#endif

namespace doriax::ScriptProxy {
namespace {

bool transferable(const NativeBinding::Value& value) {
    using Value = NativeBinding::Value;
    // VM-local values and closures cannot be passed into another VM.
    if (std::holds_alternative<NativeBinding::VmValue>(value.data) ||
        std::holds_alternative<Value::Callback>(value.data) ||
        std::holds_alternative<NativeBinding::ScriptInstance>(value.data)) return false;
    if (const auto* array = std::get_if<Value::Array>(&value.data)) {
        for (const auto& entry : *array) if (!transferable(entry)) return false;
    }
    if (const auto* map = std::get_if<Value::Map>(&value.data)) {
        for (const auto& [key, entry] : *map) {
            if (!transferable(key) || !transferable(entry)) return false;
        }
    }
    return true;
}

} // namespace

bool isAlive(ScriptRuntimeHandle handle) {
    return ScriptRuntime::isProxyTargetAlive(handle);
}

Member member(ScriptRuntimeHandle handle, const std::string& name) {
    if (!isAlive(handle)) return Member::Stale;
    if (ScriptRuntime::hasProxyProperty(handle, name)) return Member::Property;
    NativeBinding::Value out;
    if (access(handle, Operation::HasMethod, name, {}, out)) {
        const auto* result = std::get_if<bool>(&out.data);
        if (result && *result) return Member::Method;
    }
    return isAlive(handle) ? Member::Missing : Member::Stale;
}

bool access(ScriptRuntimeHandle handle, Operation op, const std::string& name,
            const Values& args, NativeBinding::Value& out) {
    if (!isAlive(handle) || name.empty() || name.find('\0') != std::string::npos) return false;
    if ((op == Operation::Get || op == Operation::Set) && !ScriptRuntime::hasProxyProperty(handle, name)) return false;
    if (op == Operation::Set && args.size() != 1) return false;
    for (const auto& arg : args) if (!transferable(arg)) return false;
    const auto instance = ScriptRuntime::getInstance(handle);
    if (!instance) return false;
    bool ok = false;
    switch (handle.type) {
        case ScriptType::LUA: ok = accessLua(instance, op, name, args, out); break;
#ifdef DORIAX_PYTHON
        case ScriptType::PYTHON: ok = PythonBindingInternal::accessProxy(instance, op, name, args, out); break;
#endif
#ifdef DORIAX_RUBY
        case ScriptType::RUBY: ok = RubyBinding::accessProxy(instance, op, name, args, out); break;
#endif
        default: break;
    }
    return ok && transferable(out);
}

} // namespace doriax::ScriptProxy
