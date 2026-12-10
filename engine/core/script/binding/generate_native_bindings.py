#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Regenerate the native registration twins of the Lua bindings."""

import argparse
from pathlib import Path
import re


CATEGORIES = ("Action", "Core", "ECS", "IO", "Math", "Object", "Thread", "Util")
DIRECTORY = Path(__file__).resolve().parent
VM_TOKEN = re.compile(r"\bluabridge\b|\blua_\w+\b|\bLUA_\w+\b|\bLuaRef\b")
OBJECT_TOKEN = re.compile(
    r'/\*[\s\S]*?\*/|//[^\n]*|R"(?P<delimiter>[^\s()\\]{0,16})\([\s\S]*?\)(?P=delimiter)"'
    r"|\"(?:\\[\s\S]|[^\"\\])*\"|'(?:\\[\s\S]|[^'\\])*'"
    r'|(?<!:)\b(?P<engine_object>Object)\b'
)

OVERLOAD_HELPERS = """template<class... Args>
struct ConstOverload {
    template<class R, class C>
    constexpr auto operator()(R (C::*fn)(Args...) const) const { return fn; }
};

template<class... Args>
struct NativeSignatureOverload : ConstOverload<Args...> {
    using ConstOverload<Args...>::operator();

    template<class R, class C>
    constexpr auto operator()(R (C::*fn)(Args...)) const { return fn; }

    template<class R>
    constexpr auto operator()(R (*fn)(Args...)) const { return fn; }

    template<class R, class C, class CallbackR, class... CallbackArgs>
    constexpr auto operator()(R (C::*fn)(const std::string&, std::function<CallbackR(CallbackArgs...)>)) const { return fn; }
};

template<class... Args> constexpr ConstOverload<Args...> constOverload{};
template<class... Args> constexpr NativeSignatureOverload<Args...> overload{};"""

CONSTANT_COPY = """// Return a copy so script writes cannot change the original constant.
template<class T, const T& Value>
T constantCopy(){
    return Value;
}"""


# Match the Lua binding files' line-oriented registration form; match the
# entire adapter before removing or replacing it, never individual body lines.
def replace_expected(text, pattern, replacement, count=1):
    result, actual = re.subn(pattern, replacement, text, flags=re.MULTILINE)
    if actual != count:
        raise ValueError(f"expected {count}, found {actual}: {pattern}")
    return result


def translate_core(body):
    body = replace_expected(body, r'^        \.addFunction\("findScript",[^\n]*\n[\s\S]*?^        \}\)\n', "")
    body = replace_expected(body, r', lua_State\* L(?=\) \{ return self->getSystem<)', "", 6)
    body = replace_expected(body, r'&getLuaPeers', '&Network::getPeers')
    body = replace_expected(
        body,
        r'^        \.addStaticFunction\("(?:registerRpc|rpc|rpcUnreliable|sync)", &\w*Lua\w*\)\n',
        "", 4,
    )
    body = replace_expected(body, r'^        // Lua reads a number[^\n]*\n        //[^\n]*\n', "")

    def subscribe(match):
        signature = match[1]
        return (f'.addFunction("add", static_cast<bool (FunctionSubscribe<{signature}>::*)(const std::string&, '
                f'std::function<{signature}>)>(&FunctionSubscribe<{signature}>::add))')

    return re.sub(
        r'\.addFunction\("add", \(bool \(FunctionSubscribe<(.*)>::\*\)'
        r'\(const std::string&, lua_State\*\)\)&FunctionSubscribe<.*>::add\)',
        subscribe, body,
    )


def translate_math(body):
    def vector_mul(match):
        vector = match[1]
        return (f'.addFunction("__mul",\n'
                f'            constOverload<float>(&{vector}::operator*),\n'
                f'            constOverload<const {vector}&>(&{vector}::operator*))\n'
                f'        .addFunction("__rmul", constOverload<float>(&{vector}::operator*))')

    body = replace_expected(body, r'\.addFunction\("__mul", &vectorMul<(Vector[234])>\)', vector_mul, 3)
    body = replace_expected(body, r'^    add(?:ConstVectorMul|VectorFields)<Vector[234]>\(L\);\n', "", 6)

    def enum_constants(match):
        values = re.findall(r'\.addVariable\("(\w+)", ([\w:]+)\)[;\n]', match[0])
        if not values or len(values) != match[0].count(".addVariable("):
            raise ValueError("unexpected nested enum table")
        return (
            f'        .beginNamespace("{match[1]}")\n'
            + "".join(f'            .addVariable("{name}", {value})\n' for name, value in values)
            + "        .endNamespace()\n"
        )

    return replace_expected(
        body,
        r'^        \.addStaticProperty\("(Side|BoxType|CornerEnum)", \[\]\(lua_State\* L\) \{\n'
        r'[\s\S]*?^ *\}\)\n',
        enum_constants, 5,
    )


def translate_callbacks(body):
    def static_property(match):
        name, field = match.groups()
        return (f'.addStaticProperty("{name}", [] () {{ return &{field}; }}, '
                f'[] (decltype(callbackSignature({field})) callback) {{ '
                f'{field} = std::move(callback); }})')

    body = re.sub(
        r'\.addStaticProperty\("(\w+)", \[\] \(\) \{ return &(\w+::\w+); \}, '
        r'\[\] \(lua_State\* L\) \{ \2 = L; \}\)', static_property, body,
    )

    def member_property(match):
        name, owner, field = match.groups()
        return (f'.addProperty("{name}", [] ({owner}* self) {{ return &self->{field}; }}, '
                f'[] ({owner}* self, decltype(callbackSignature(std::declval<{owner}&>().{field})) callback) '
                f'{{ self->{field} = std::move(callback); }})')

    return re.sub(
        r'\.addProperty\("(\w+)", \[\] \((\w+)\* self, lua_State\* L\) \{ return &self->(\w+); \}, '
        r'\[\] \(\2\* self, lua_State\* L\) \{ self->\3 = L; \}\)', member_property, body,
    )


CALLBACK_HELPER = """// Recover the typed callback accepted by the native subscription overload.
template<class Signature>
std::function<Signature> callbackSignature(const FunctionSubscribe<Signature>&);"""


def generate(source, category):
    registration = re.search(
        rf'^void LuaBinding::register{category}Classes\(lua_State \*L\)\{{\n'
        r'#ifndef DISABLE_LUA_BINDINGS\n([\s\S]*?)^#endif //DISABLE_LUA_BINDINGS\s*\}\s*\Z',
        source, re.MULTILINE,
    )
    if not registration:
        raise ValueError("unexpected registration function layout")
    include_block = source[:source.index("using namespace doriax;")]
    includes = [
        line for line in include_block.splitlines()
        if line.startswith("#") and not re.search(r'"(?:LuaBinding.h|lua.hpp|LuaBridge.h|LuaBridgeAddon.h|ScriptRuntime.h)"', line)
    ]
    body = registration[1].strip("\n")
    body = body.replace("luabridge::getGlobalNamespace(L)", "NativeBinding::Builder(registry)")
    body = re.sub(r"\bluabridge::(?=(?:constOverload|overload)<)", "", body)
    body = translate_callbacks(body)
    if category == "Core":
        body = translate_core(body).rstrip() + "\n\n    bindCoreNativeCustom(registry);"
        includes.insert(0, '#include "CoreNativeCustom.h"\n#include "object/Camera.h"')
    if category == "Math":
        body = translate_math(body)
        includes.extend((
            '#include "Scene.h"',
            '#ifdef DORIAX_PHYSICS_2D', '#include "Body2D.h"', '#endif',
            '#ifdef DORIAX_PHYSICS_3D', '#include "Body3D.h"', '#endif',
        ))
        body = body.replace("the pointer would give Lua only the first corner", "the pointer only identifies the first corner")
    if category == "Action":
        body = replace_expected(body, r'\(bool \(Ease::\*\)\(const std::string&, lua_State\*\)\)&Ease::add',
                                'overload<const std::string&, std::function<float(float)>>(&Ease::add)')
        body = replace_expected(body, r'\(void \(Ease::\*\)\(lua_State\*\)\)&Ease::setFunction',
                                'overload<std::function<float(float)>>(&Ease::setFunction)')
    if category == "IO":
        body = body.replace("// a number would always be true in Lua, even 0", "// Convert the integer EOF result to a boolean.")
    if category == "Util":
        body = re.sub(r'^ *//\.addStaticFunction\("encode",.*\n', "", body, flags=re.MULTILINE)
    if VM_TOKEN.search(body):
        raise ValueError(f"unhandled VM token: {VM_TOKEN.search(body)[0]}")

    # NativeBinding::Object shadows the engine class in the emitted namespace.
    body = OBJECT_TOKEN.sub(lambda token: "doriax::Object" if token["engine_object"] else token[0], body)

    helpers = []
    if re.search(r"\b(?:constOverload|overload)<", body):
        helpers.append(OVERLOAD_HELPERS)
    if "constantCopy<" in body:
        helpers.append(CONSTANT_COPY)
    if "callbackSignature(" in body:
        helpers.append(CALLBACK_HELPER)
    standard_headers = []
    if "std::function<" in body:
        standard_headers.append("#include <functional>")
    if "callbackSignature(" in body:
        standard_headers.append("#include <utility>")
    helper_block = "namespace {\n\n" + "\n\n".join(helpers) + "\n\n} // namespace\n\n" if helpers else ""
    return (
        "// (c) Eduardo Doria and contributors\n// SPDX-License-Identifier: MIT\n"
        f"// Generated from {category}ClassesLua.cpp by generate_native_bindings.py.\n\n"
        '#include "NativeBindings.h"\n#include "NativeBindingBuilder.h"\n\n'
        + "\n".join(includes) + "\n\n"
        + ("\n".join(standard_headers) + "\n\n" if standard_headers else "")
        + "namespace doriax::NativeBinding {\n\n" + helper_block
        + f"void register{category}Classes(Registry& registry){{\n"
        + "\n".join(line.rstrip() for line in body.rstrip().splitlines())
        + "\n}\n\n} // namespace doriax::NativeBinding\n"
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="report stale files without writing")
    check = parser.parse_args().check
    output = {}
    for category in CATEGORIES:
        source = DIRECTORY / f"{category}ClassesLua.cpp"
        try:
            output[DIRECTORY / f"{category}ClassesNative.cpp"] = generate(source.read_text(encoding="utf-8"), category)
        except ValueError as error:
            parser.exit(1, f"{source.name}: {error}\n")
    stale = []
    for target, text in output.items():
        if target.is_file() and target.read_text(encoding="utf-8") == text:
            continue
        if check:
            stale.append(target.name)
        else:
            target.write_text(text, encoding="utf-8", newline="\n")
            print(target.name)
    if stale:
        parser.exit(1, f"stale native bindings: {', '.join(stale)}\n")


if __name__ == "__main__":
    main()
