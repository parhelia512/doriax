// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "ScriptProxy.h"
#include "LuaBinding.h"
#include "Log.h"
#include "math/Vector2.h"
#include "math/Vector3.h"
#include "math/Vector4.h"
#include "object/EntityHandle.h"
#include "lua.hpp"
#include "LuaBridge.h"

#include <new>

namespace doriax::ScriptProxy {
namespace {

using NativeBinding::Value;
constexpr char proxyType[] = "doriax.ScriptReference";

template<class T>
bool readObject(lua_State* L, int index, Value& out) {
    if (!luabridge::Stack<T>::isInstance(L, index)) return false;
    const auto value = luabridge::Stack<T>::get(L, index);
    if (!value) return false;
    out = NativeBinding::wrap(*value);
    return true;
}

bool read(lua_State* L, int index, Value& out) {
    switch (lua_type(L, index)) {
        case LUA_TNIL: out = {}; return true;
        case LUA_TBOOLEAN: out = NativeBinding::wrap(lua_toboolean(L, index) != 0); return true;
        case LUA_TNUMBER:
            out = lua_isinteger(L, index) ? NativeBinding::wrap(lua_tointeger(L, index))
                                         : NativeBinding::wrap(lua_tonumber(L, index));
            return true;
        case LUA_TSTRING: {
            size_t size;
            const auto* text = lua_tolstring(L, index, &size);
            out = NativeBinding::wrap(std::string(text, size));
            return true;
        }
        case LUA_TUSERDATA:
            return readObject<Vector2>(L, index, out) || readObject<Vector3>(L, index, out)
                || readObject<Vector4>(L, index, out) || readObject<EntityHandle>(L, index, out);
        default: return false;
    }
}

template<class T>
bool pushObject(lua_State* L, const Value& value) {
    const auto* object = NativeBinding::unwrap<const T>(value);
    return object && static_cast<bool>(luabridge::Stack<T>::push(L, *object));
}

bool push(lua_State* L, const Value& value) {
    if (std::holds_alternative<std::monostate>(value.data)) lua_pushnil(L);
    else if (const auto* b = std::get_if<bool>(&value.data)) lua_pushboolean(L, *b);
    else if (const auto* i = std::get_if<int64_t>(&value.data)) lua_pushinteger(L, static_cast<lua_Integer>(*i));
    else if (const auto* n = std::get_if<double>(&value.data)) lua_pushnumber(L, *n);
    else if (const auto* s = std::get_if<std::string>(&value.data)) lua_pushlstring(L, s->data(), s->size());
    else if (std::holds_alternative<NativeBinding::Object>(value.data)) {
        return pushObject<Vector2>(L, value) || pushObject<Vector3>(L, value)
            || pushObject<Vector4>(L, value) || pushObject<EntityHandle>(L, value);
    } else return false;
    return true;
}

ScriptRuntimeHandle* handleAt(lua_State* L, int index) {
    return static_cast<ScriptRuntimeHandle*>(luaL_testudata(L, index, proxyType));
}

int invoke(lua_State* L) {
    const auto handle = *handleAt(L, lua_upvalueindex(1));
    if (!isAlive(handle)) return luaL_error(L, "stale script reference");
    size_t size;
    const auto* name = lua_tolstring(L, lua_upvalueindex(2), &size);
    // A bound method accepts both proxy:method(...) and proxy.method(...).
    const int first = lua_rawequal(L, 1, lua_upvalueindex(1)) ? 2 : 1;
    const char* error = nullptr;
    {
        Values args;
        for (int i = first; i <= lua_gettop(L); ++i) {
            args.emplace_back();
            if (!read(L, i, args.back())) { error = "unsupported script method argument"; break; }
        }
        Value out;
        if (!error && !access(handle, Operation::Call, std::string(name, size), args, out))
            error = "cross-language script method failed";
        if (!error && push(L, out)) return 1;
    }
    return luaL_error(L, "%s", error ? error : "unsupported script method result");
}

int index(lua_State* L) {
    const auto handle = *handleAt(L, 1);
    size_t size;
    const auto* key = luaL_checklstring(L, 2, &size);
    const char* error = nullptr;
    {
        const std::string name(key, size);
        switch (member(handle, name)) {
            case Member::Stale: error = "stale script reference"; break;
            case Member::Missing: lua_pushnil(L); return 1;
            case Member::Method:
                lua_pushvalue(L, 1);
                lua_pushvalue(L, 2);
                lua_pushcclosure(L, invoke, 2);
                return 1;
            case Member::Property: {
                Value out;
                if (access(handle, Operation::Get, name, {}, out) && push(L, out)) return 1;
                error = "could not read cross-language script property";
                break;
            }
        }
    }
    return luaL_error(L, "%s", error);
}

int newIndex(lua_State* L) {
    const auto handle = *handleAt(L, 1);
    if (!isAlive(handle)) return luaL_error(L, "stale script reference");
    size_t size;
    const auto* name = luaL_checklstring(L, 2, &size);
    {
        Values args(1);
        Value out;
        if (read(L, 3, args.front()) && access(handle, Operation::Set, std::string(name, size), args, out)) return 0;
    }
    return luaL_error(L, "could not set cross-language script property");
}

struct Access {
    Operation op;
    const std::string& name;
    const Values& args;
    Value& out;
    bool ok = false;
};

int onLuaTarget(lua_State* L) {
    auto& access = *static_cast<Access*>(lua_touserdata(L, 1));
    if (!lua_istable(L, 2)) return 0;
    lua_pushlstring(L, access.name.data(), access.name.size());
    if (access.op == Operation::Set) {
        if (!push(L, access.args.front())) return 0;
        lua_settable(L, 2);
        access.ok = true;
        return 0;
    }
    lua_gettable(L, 2);
    if (access.op == Operation::HasMethod) {
        access.out = NativeBinding::wrap(lua_isfunction(L, -1) != 0);
        access.ok = true;
    } else if (access.op == Operation::Get) {
        access.ok = read(L, -1, access.out);
    } else if (lua_isfunction(L, -1) && lua_checkstack(L, static_cast<int>(access.args.size()) + 1)) {
        lua_pushvalue(L, 2);
        for (const auto& arg : access.args) if (!push(L, arg)) return 0;
        lua_call(L, static_cast<int>(access.args.size()) + 1, 1);
        access.ok = read(L, -1, access.out);
    }
    return 0;
}

} // namespace

void pushLua(lua_State* L, ScriptRuntimeHandle handle) {
    const auto* type = proxyType;
    if (luaL_newmetatable(L, type)) {
        lua_pushcfunction(L, index);
        lua_setfield(L, -2, "__index");
        lua_pushcfunction(L, newIndex);
        lua_setfield(L, -2, "__newindex");
        lua_pushliteral(L, "script reference");
        lua_setfield(L, -2, "__metatable");
    }
    new (lua_newuserdatauv(L, sizeof(handle), 0)) ScriptRuntimeHandle(handle);
    lua_insert(L, -2);
    lua_setmetatable(L, -2);
}

bool accessLua(uintptr_t instance, Operation op, const std::string& name,
               const Values& args, Value& out) {
    auto* L = LuaBinding::getLuaState();
    if (!L || !lua_checkstack(L, 4)) return false;
    const int top = lua_gettop(L);
    Access access{op, name, args, out};
    lua_pushcfunction(L, onLuaTarget);
    lua_pushlightuserdata(L, &access);
    lua_rawgeti(L, LUA_REGISTRYINDEX, static_cast<lua_Integer>(instance));
    const auto status = LuaBinding::pcallWithTraceback(L, 2, 0);
    if (status != LUA_OK) Log::error("Lua script proxy '%s': %s", name.c_str(), LuaBinding::getLuaStackErrorString(L).c_str());
    lua_settop(L, top);
    return status == LUA_OK && access.ok;
}

} // namespace doriax::ScriptProxy
