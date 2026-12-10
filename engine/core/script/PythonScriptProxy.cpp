// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "ScriptProxy.h"

#ifdef DORIAX_PYTHON
#include "binding/PythonNative.h"
#include <new>

namespace doriax::ScriptProxy {
namespace {

constexpr char moduleName[] = "_doriax_script_proxy";
constexpr char referenceType[] = "ScriptReference";
constexpr char methodType[] = "ScriptMethod";

bool rejectNew(int, py_Ref) {
    return TypeError("script references are created by the engine");
}

ScriptRuntimeHandle handleOf(py_Ref object) {
    return *static_cast<const ScriptRuntimeHandle*>(py_touserdata(object));
}

bool invoke(int argc, py_Ref argv) {
    const auto self = py_arg(0);
    const auto handle = handleOf(py_getslot(self, 0));
    if (!isAlive(handle)) return RuntimeError("stale script reference");
    int size;
    const auto* key = py_tostrn(py_getslot(self, 1), &size);
    const std::string name(key, size);
    Values args;
    args.reserve(argc - 1);
    for (int i = 1; i < argc; ++i) {
        args.emplace_back();
        if (!PythonNative::toValue(py_arg(i), args.back())) {
            return py_checkexc() ? false : TypeError("unsupported script method argument");
        }
    }
    NativeBinding::Value out;
    if (!access(handle, Operation::Call, name, args, out)) return RuntimeError("cross-language script method failed");
    if (!PythonNative::fromValue(py_retval(), out)) {
        return py_checkexc() ? false : TypeError("unsupported script method result");
    }
    return true;
}

bool getAttribute(py_Ref self, py_Name key) {
    const auto handle = handleOf(self);
    const auto text = py_name2sv(key);
    const std::string name(text.data, text.size);
    switch (member(handle, name)) {
        case Member::Stale: return RuntimeError("stale script reference");
        case Member::Missing: return AttributeError(self, key);
        case Member::Property: {
            NativeBinding::Value out;
            if (!access(handle, Operation::Get, name, {}, out)) return RuntimeError("could not read cross-language script property");
            if (!PythonNative::fromValue(py_retval(), out)) {
                return py_checkexc() ? false : TypeError("unsupported script property value");
            }
            return true;
        }
        case Member::Method: {
            const auto type = py_gettype(moduleName, py_name(methodType));
            if (!type) return RuntimeError("script method type is unavailable");
            py_push(self);
            py_newobject(py_retval(), type, 2, 0);
            py_setslot(py_retval(), 0, py_peek(-1));
            py_setslot(py_retval(), 1, py_name2ref(key));
            py_pop();
            return true;
        }
    }
    return AttributeError(self, key);
}

bool setAttribute(py_Ref self, py_Name key, py_Ref value) {
    const auto handle = handleOf(self);
    if (!isAlive(handle)) return RuntimeError("stale script reference");
    const auto text = py_name2sv(key);
    Values args(1);
    if (!PythonNative::toValue(value, args.front())) {
        return py_checkexc() ? false : TypeError("unsupported script property value");
    }
    NativeBinding::Value out;
    if (!access(handle, Operation::Set, std::string(text.data, text.size), args, out)) {
        return RuntimeError("could not set cross-language script property");
    }
    return true;
}

} // namespace

bool pushPython(py_OutRef out, ScriptRuntimeHandle handle) {
    auto type = py_gettype(moduleName, py_name(referenceType));
    if (!type) {
        auto module = py_getmodule(moduleName);
        if (!module) module = py_newmodule(moduleName);
        type = py_newtype(referenceType, tp_object, module, nullptr);
        py_tpsetfinal(type);
        py_bindmagic(type, py_name("__new__"), rejectNew);
        py_tphookattributes(type, getAttribute, setAttribute, nullptr, nullptr);
        const auto method = py_newtype(methodType, tp_object, module, nullptr);
        py_tpsetfinal(method);
        py_bindmagic(method, py_name("__new__"), rejectNew);
        py_bindmagic(method, py_name("__call__"), invoke);
    }
    new (py_newobject(out, type, 0, sizeof(handle))) ScriptRuntimeHandle(handle);
    return true;
}

} // namespace doriax::ScriptProxy
#endif
