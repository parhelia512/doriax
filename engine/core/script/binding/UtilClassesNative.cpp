// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT
// Generated from UtilClassesLua.cpp by generate_native_bindings.py.

#include "NativeBindings.h"
#include "NativeBindingBuilder.h"

#include "util/Angle.h"
#include "util/Base64.h"
#include "util/Color.h"

namespace doriax::NativeBinding {

namespace {

template<class... Args>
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
template<class... Args> constexpr NativeSignatureOverload<Args...> overload{};

} // namespace

void registerUtilClasses(Registry& registry){
    NativeBinding::Builder(registry)
        .beginClass<Angle>("Angle")
        .addStaticFunction("radToDefault", &Angle::radToDefault)
        .addStaticFunction("degToDefault", &Angle::degToDefault)
        .addStaticFunction("defaultToRad", &Angle::defaultToRad)
        .addStaticFunction("defaultToDeg", &Angle::defaultToDeg)
        .addStaticFunction("radToDeg", &Angle::radToDeg)
        .addStaticFunction("degToRad", &Angle::degToRad)
        .addStaticFunction("wrapRad", &Angle::wrapRad)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<Base64>("Base64")
        //.addStaticFunction("decode", &Base64::decode)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<Color>("Color")
        .addStaticFunction("linearTosRGB",
            overload<Vector3>(&Color::linearTosRGB),
            overload<Vector4>(&Color::linearTosRGB),
            overload<const float, const float, const float>(&Color::linearTosRGB),
            overload<const float, const float, const float, const float>(&Color::linearTosRGB))
        .addStaticFunction("sRGBToLinear",
            overload<Vector3>(&Color::sRGBToLinear),
            overload<Vector4>(&Color::sRGBToLinear),
            overload<const float, const float, const float>(&Color::sRGBToLinear),
            overload<const float, const float, const float, const float>(&Color::sRGBToLinear))
        .endClass();
}

} // namespace doriax::NativeBinding
