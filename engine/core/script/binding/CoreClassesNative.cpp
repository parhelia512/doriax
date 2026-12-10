// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT
// Generated from CoreClassesLua.cpp by generate_native_bindings.py.

#include "NativeBindings.h"
#include "NativeBindingBuilder.h"

#include "CoreNativeCustom.h"
#include "object/Camera.h"
#include "Engine.h"
#include "Log.h"
#include "Scene.h"
#include "SceneManager.h"
#include "BundleManager.h"
#include "Input.h"
#include "System.h"
#include "AdMob.h"
#include "InAppPurchase.h"
#include "WebPortal.h"
#include "networking/Network.h"
#ifdef DORIAX_PHYSICS_2D
#include "Body2D.h"
#include "Contact2D.h"
#include "Manifold2D.h"
#endif
#ifdef DORIAX_PHYSICS_3D
#include "Body3D.h"
#include "Contact3D.h"
#include "CollideShapeResult3D.h"
#endif
#include "subsystem/ActionSystem.h"
#include "subsystem/AudioSystem.h"
#include "subsystem/MeshSystem.h"
#include "subsystem/PhysicsSystem.h"
#include "subsystem/RenderSystem.h"
#include "subsystem/UISystem.h"

#include <functional>
#include <utility>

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

// Recover the typed callback accepted by the native subscription overload.
template<class Signature>
std::function<Signature> callbackSignature(const FunctionSubscribe<Signature>&);

} // namespace

void registerCoreClasses(Registry& registry){
    NativeBinding::Builder(registry)
        .beginNamespace("Scaling")
        .addVariable("FITWIDTH", Scaling::FITWIDTH)
        .addVariable("FITHEIGHT", Scaling::FITHEIGHT)
        .addVariable("LETTERBOX", Scaling::LETTERBOX)
        .addVariable("CROP", Scaling::CROP)
        .addVariable("STRETCH", Scaling::STRETCH)
        .addVariable("NATIVE", Scaling::NATIVE)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("Platform")
        .addVariable("MacOS", Platform::MacOS)
        .addVariable("iOS", Platform::iOS)
        .addVariable("Web", Platform::Web)
        .addVariable("Android", Platform::Android)
        .addVariable("Linux", Platform::Linux)
        .addVariable("Windows", Platform::Windows)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("GraphicBackend")
        .addVariable("GLCORE", GraphicBackend::GLCORE)
        .addVariable("GLES3", GraphicBackend::GLES3)
        .addVariable("D3D11", GraphicBackend::D3D11)
        .addVariable("METAL", GraphicBackend::METAL)
        .addVariable("WGPU", GraphicBackend::WGPU)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("TextureStrategy")
        .addVariable("FIT", TextureStrategy::FIT)
        .addVariable("RESIZE", TextureStrategy::RESIZE)
        .addVariable("NONE", TextureStrategy::NONE)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("TextureType")
        .addVariable("TEXTURE_2D", TextureType::TEXTURE_2D)
        .addVariable("TEXTURE_3D", TextureType::TEXTURE_3D)
        .addVariable("TEXTURE_CUBE", TextureType::TEXTURE_CUBE)
        .addVariable("TEXTURE_ARRAY", TextureType::TEXTURE_ARRAY)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("ColorFormat")
        .addVariable("RED", ColorFormat::RED)
        .addVariable("RGBA", ColorFormat::RGBA)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("PrimitiveType")
        .addVariable("TRIANGLES", PrimitiveType::TRIANGLES)
        .addVariable("TRIANGLE_STRIP", PrimitiveType::TRIANGLE_STRIP)
        .addVariable("POINTS", PrimitiveType::POINTS)
        .addVariable("LINES", PrimitiveType::LINES)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("CullingMode")
        .addVariable("BACK", CullingMode::BACK)
        .addVariable("FRONT", CullingMode::FRONT)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("WindingOrder")
        .addVariable("CCW", WindingOrder::CCW)
        .addVariable("CW", WindingOrder::CW)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("MaterialAlphaMode")
        .addVariable("AUTO", MaterialAlphaMode::AUTO)
        .addVariable("ALPHA_OPAQUE", MaterialAlphaMode::ALPHA_OPAQUE)
        .addVariable("MASK", MaterialAlphaMode::MASK)
        .addVariable("BLEND", MaterialAlphaMode::BLEND)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("TextureFilter")
        .addVariable("NEAREST", TextureFilter::NEAREST)
        .addVariable("LINEAR", TextureFilter::LINEAR)
        .addVariable("NEAREST_MIPMAP_NEAREST", TextureFilter::NEAREST_MIPMAP_NEAREST)
        .addVariable("NEAREST_MIPMAP_LINEAR", TextureFilter::NEAREST_MIPMAP_LINEAR)
        .addVariable("LINEAR_MIPMAP_NEAREST", TextureFilter::LINEAR_MIPMAP_NEAREST)
        .addVariable("LINEAR_MIPMAP_LINEAR", TextureFilter::LINEAR_MIPMAP_LINEAR)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("TextureWrap")
        .addVariable("REPEAT", TextureWrap::REPEAT)
        .addVariable("MIRRORED_REPEAT", TextureWrap::MIRRORED_REPEAT)
        .addVariable("CLAMP_TO_EDGE", TextureWrap::CLAMP_TO_EDGE)
        .addVariable("CLAMP_TO_BORDER", TextureWrap::CLAMP_TO_BORDER)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("TextureAlphaBorder")
        .addVariable("AUTO", TextureAlphaBorder::AUTO)
        .addVariable("FIX", TextureAlphaBorder::FIX)
        .addVariable("KEEP", TextureAlphaBorder::KEEP)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobFormat")
        .addVariable("BANNER", AdMobFormat::BANNER)
        .addVariable("INTERSTITIAL", AdMobFormat::INTERSTITIAL)
        .addVariable("REWARDED", AdMobFormat::REWARDED)
        .addVariable("REWARDED_INTERSTITIAL", AdMobFormat::REWARDED_INTERSTITIAL)
        .addVariable("APP_OPEN", AdMobFormat::APP_OPEN)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobBannerSize")
        .addVariable("ADAPTIVE", AdMobBannerSize::ADAPTIVE)
        .addVariable("BANNER", AdMobBannerSize::BANNER)
        .addVariable("LARGE_BANNER", AdMobBannerSize::LARGE_BANNER)
        .addVariable("MEDIUM_RECTANGLE", AdMobBannerSize::MEDIUM_RECTANGLE)
        .addVariable("FULL_BANNER", AdMobBannerSize::FULL_BANNER)
        .addVariable("LEADERBOARD", AdMobBannerSize::LEADERBOARD)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobBannerPosition")
        .addVariable("TOP", AdMobBannerPosition::TOP)
        .addVariable("BOTTOM", AdMobBannerPosition::BOTTOM)
        .addVariable("TOP_LEFT", AdMobBannerPosition::TOP_LEFT)
        .addVariable("TOP_RIGHT", AdMobBannerPosition::TOP_RIGHT)
        .addVariable("BOTTOM_LEFT", AdMobBannerPosition::BOTTOM_LEFT)
        .addVariable("BOTTOM_RIGHT", AdMobBannerPosition::BOTTOM_RIGHT)
        .addVariable("CENTER", AdMobBannerPosition::CENTER)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobRating")
        .addVariable("UNSPECIFIED", AdMobRating::UNSPECIFIED)
        .addVariable("GENERAL", AdMobRating::GENERAL)
        .addVariable("PARENTAL_GUIDANCE", AdMobRating::PARENTAL_GUIDANCE)
        .addVariable("TEEN", AdMobRating::TEEN)
        .addVariable("MATURE_AUDIENCE", AdMobRating::MATURE_AUDIENCE)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobAgeRestriction")
        .addVariable("UNSPECIFIED", AdMobAgeRestriction::UNSPECIFIED)
        .addVariable("CHILD", AdMobAgeRestriction::CHILD)
        .addVariable("TEEN", AdMobAgeRestriction::TEEN)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobPersonalization")
        .addVariable("DEFAULT", AdMobPersonalization::DEFAULT)
        .addVariable("ENABLED", AdMobPersonalization::ENABLED)
        .addVariable("DISABLED", AdMobPersonalization::DISABLED)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobConsentStatus")
        .addVariable("UNKNOWN", AdMobConsentStatus::UNKNOWN)
        .addVariable("REQUIRED", AdMobConsentStatus::REQUIRED)
        .addVariable("NOT_REQUIRED", AdMobConsentStatus::NOT_REQUIRED)
        .addVariable("OBTAINED", AdMobConsentStatus::OBTAINED)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobDebugGeography")
        .addVariable("DISABLED", AdMobDebugGeography::DISABLED)
        .addVariable("EEA", AdMobDebugGeography::EEA)
        .addVariable("REGULATED_US_STATE", AdMobDebugGeography::REGULATED_US_STATE)
        .addVariable("OTHER", AdMobDebugGeography::OTHER)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("AdMobPrecision")
        .addVariable("UNKNOWN", AdMobPrecision::UNKNOWN)
        .addVariable("ESTIMATED", AdMobPrecision::ESTIMATED)
        .addVariable("PUBLISHER_PROVIDED", AdMobPrecision::PUBLISHER_PROVIDED)
        .addVariable("PRECISE", AdMobPrecision::PRECISE)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("ProductType")
        .addVariable("INAPP", ProductType::INAPP)
        .addVariable("SUBS", ProductType::SUBS)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("PurchaseState")
        .addVariable("UNSPECIFIED", PurchaseState::UNSPECIFIED)
        .addVariable("PURCHASED", PurchaseState::PURCHASED)
        .addVariable("PENDING", PurchaseState::PENDING)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("BillingResponse")
        .addVariable("SERVICE_TIMEOUT", BillingResponse::SERVICE_TIMEOUT)
        .addVariable("FEATURE_NOT_SUPPORTED", BillingResponse::FEATURE_NOT_SUPPORTED)
        .addVariable("SERVICE_DISCONNECTED", BillingResponse::SERVICE_DISCONNECTED)
        .addVariable("OK", BillingResponse::OK)
        .addVariable("USER_CANCELED", BillingResponse::USER_CANCELED)
        .addVariable("SERVICE_UNAVAILABLE", BillingResponse::SERVICE_UNAVAILABLE)
        .addVariable("BILLING_UNAVAILABLE", BillingResponse::BILLING_UNAVAILABLE)
        .addVariable("ITEM_UNAVAILABLE", BillingResponse::ITEM_UNAVAILABLE)
        .addVariable("DEVELOPER_ERROR", BillingResponse::DEVELOPER_ERROR)
        .addVariable("FATAL_ERROR", BillingResponse::FATAL_ERROR)
        .addVariable("ITEM_ALREADY_OWNED", BillingResponse::ITEM_ALREADY_OWNED)
        .addVariable("ITEM_NOT_OWNED", BillingResponse::ITEM_NOT_OWNED)
        .addVariable("NETWORK_ERROR", BillingResponse::NETWORK_ERROR)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("RecurrenceMode")
        .addVariable("INFINITE_RECURRING", RecurrenceMode::INFINITE_RECURRING)
        .addVariable("FINITE_RECURRING", RecurrenceMode::FINITE_RECURRING)
        .addVariable("NON_RECURRING", RecurrenceMode::NON_RECURRING)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("SubscriptionReplacementMode")
        .addVariable("WITH_TIME_PRORATION", SubscriptionReplacementMode::WITH_TIME_PRORATION)
        .addVariable("CHARGE_PRORATED_PRICE", SubscriptionReplacementMode::CHARGE_PRORATED_PRICE)
        .addVariable("WITHOUT_PRORATION", SubscriptionReplacementMode::WITHOUT_PRORATION)
        .addVariable("CHARGE_FULL_PRICE", SubscriptionReplacementMode::CHARGE_FULL_PRICE)
        .addVariable("DEFERRED", SubscriptionReplacementMode::DEFERRED)
        .addVariable("KEEP_EXISTING", SubscriptionReplacementMode::KEEP_EXISTING)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("NetworkState")
        .addVariable("OFFLINE", NetworkState::OFFLINE)
        .addVariable("CONNECTING", NetworkState::CONNECTING)
        .addVariable("CONNECTED", NetworkState::CONNECTED)
        .addVariable("HOSTING", NetworkState::HOSTING)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("WebPortalType")
        .addVariable("NONE", WebPortalType::NONE)
        .addVariable("CRAZYGAMES", WebPortalType::CRAZYGAMES)
        .addVariable("POKI", WebPortalType::POKI)
        .addVariable("GAMEDISTRIBUTION", WebPortalType::GAMEDISTRIBUTION)
        .addVariable("YANDEX", WebPortalType::YANDEX)
        .addVariable("YOUTUBE", WebPortalType::YOUTUBE)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("WebPortalAdType")
        .addVariable("MIDGAME", WebPortalAdType::MIDGAME)
        .addVariable("REWARDED", WebPortalAdType::REWARDED)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("WebPortalEnvironment")
        .addVariable("UNINITIALIZED", WebPortalEnvironment::UNINITIALIZED)
        .addVariable("DISABLED", WebPortalEnvironment::DISABLED)
        .addVariable("LOCAL", WebPortalEnvironment::LOCAL)
        .addVariable("PORTAL", WebPortalEnvironment::PORTAL)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("CursorType")
        .addVariable("ARROW", CursorType::ARROW)
        .addVariable("IBEAM", CursorType::IBEAM)
        .addVariable("CROSSHAIR", CursorType::CROSSHAIR)
        .addVariable("POINTING_HAND", CursorType::POINTING_HAND)
        .addVariable("RESIZE_EW", CursorType::RESIZE_EW)
        .addVariable("RESIZE_NS", CursorType::RESIZE_NS)
        .addVariable("RESIZE_NWSE", CursorType::RESIZE_NWSE)
        .addVariable("RESIZE_NESW", CursorType::RESIZE_NESW)
        .addVariable("RESIZE_ALL", CursorType::RESIZE_ALL)
        .addVariable("NOT_ALLOWED", CursorType::NOT_ALLOWED)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("MouseMode")
        .addVariable("NORMAL", MouseMode::NORMAL)
        .addVariable("HIDDEN", MouseMode::HIDDEN)
        .addVariable("CAPTURED", MouseMode::CAPTURED)
        .addVariable("CONFINED", MouseMode::CONFINED)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("NavigationDirection")
        .addVariable("NONE", NavigationDirection::NONE)
        .addVariable("UP", NavigationDirection::UP)
        .addVariable("DOWN", NavigationDirection::DOWN)
        .addVariable("LEFT", NavigationDirection::LEFT)
        .addVariable("RIGHT", NavigationDirection::RIGHT)
        .addVariable("NEXT", NavigationDirection::NEXT)
        .addVariable("PREVIOUS", NavigationDirection::PREVIOUS)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("ResourceLoadState")
        .addVariable("NotStarted", ResourceLoadState::NotStarted)
        .addVariable("Loading", ResourceLoadState::Loading)
        .addVariable("Finished", ResourceLoadState::Finished)
        .addVariable("Failed", ResourceLoadState::Failed)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("LightState")
        .addVariable("OFF", LightState::OFF)
        .addVariable("ON", LightState::ON)
        .addVariable("AUTO", LightState::AUTO)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("ShadowQuality")
        .addVariable("NONE", ShadowQuality::NONE)
        .addVariable("LOW", ShadowQuality::LOW)
        .addVariable("MEDIUM", ShadowQuality::MEDIUM)
        .addVariable("HIGH", ShadowQuality::HIGH)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("ToneMapping")
        .addVariable("NONE", ToneMapping::NONE)
        .addVariable("REINHARD", ToneMapping::REINHARD)
        .addVariable("ACES", ToneMapping::ACES)
        .addVariable("AGX", ToneMapping::AGX)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("UIEventState")
        .addVariable("NOT_SET", UIEventState::NOT_SET)
        .addVariable("ENABLED", UIEventState::ENABLED)
        .addVariable("DISABLED", UIEventState::DISABLED)
        .endNamespace();

    // only the types that can have a scene default shader
    NativeBinding::Builder(registry)
        .beginNamespace("ShaderType")
        .addVariable("MESH", ShaderType::MESH)
        .addVariable("UI", ShaderType::UI)
        .addVariable("SKYBOX", ShaderType::SKYBOX)
        .addVariable("POINTS", ShaderType::POINTS)
        .addVariable("LINES", ShaderType::LINES)
        .addVariable("WATER", ShaderType::WATER)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("EntityPool")
        .addVariable("User", EntityPool::User)
        .addVariable("System", EntityPool::System)
        .endNamespace();

    // The "no entity" sentinel, mirroring the C++ NULL_ENTITY macro. Scene:findEntity
    // returns this when no match is found.
    NativeBinding::Builder(registry)
        .addVariable("NULL_ENTITY", static_cast<Entity>(NULL_ENTITY));

    NativeBinding::Builder(registry)
        .beginClass<Engine>("Engine")

        .addStaticProperty("scene", &Engine::getScene, &Engine::setScene)
        .addStaticFunction("setScene", &Engine::setScene)
        .addStaticFunction("getScene", &Engine::getScene)
        .addStaticFunction("addSceneLayer", &Engine::addSceneLayer)
        .addStaticFunction("executeSceneOnce", &Engine::executeSceneOnce)
        .addStaticFunction("removeScene", &Engine::removeScene)
        .addStaticFunction("removeAllSceneLayers", &Engine::removeAllSceneLayers)
        .addStaticFunction("removeAllScenes", &Engine::removeAllScenes)
        .addStaticFunction("isSceneRunning", &Engine::isSceneRunning)
        .addStaticFunction("hasScenesToExecuteOnce", &Engine::hasScenesToExecuteOnce)
        .addStaticFunction("getMainScene", &Engine::getMainScene)
        .addStaticFunction("getLastScene", &Engine::getLastScene)
        .addStaticFunction("pauseGameEvents", &Engine::pauseGameEvents)
        .addStaticProperty("canvasWidth", &Engine::getCanvasWidth)
        .addStaticProperty("canvasHeight", &Engine::getCanvasHeight)
        .addStaticFunction("setCanvasSize", &Engine::setCanvasSize)
        .addStaticProperty("preferredCanvasWidth", &Engine::getPreferredCanvasWidth)
        .addStaticProperty("preferredCanvasHeight", &Engine::getPreferredCanvasHeight)
        .addStaticProperty("viewRect", &Engine::getViewRect)
        .addStaticProperty("integerScaleRenderSize", &Engine::getIntegerScaleRenderSize)
        .addStaticProperty("scalingMode", &Engine::getScalingMode, &Engine::setScalingMode)
        .addStaticProperty("textureStrategy", &Engine::getTextureStrategy, &Engine::setTextureStrategy)
        .addStaticProperty("callMouseInTouchEvent", &Engine::isCallMouseInTouchEvent, &Engine::setCallMouseInTouchEvent)
        .addStaticProperty("callTouchInMouseEvent", &Engine::isCallTouchInMouseEvent, &Engine::setCallTouchInMouseEvent)
        .addStaticFunction("setCallTouchInMouseEvent", &Engine::setCallTouchInMouseEvent)
        .addStaticProperty("useDegrees", &Engine::isUseDegrees, &Engine::setUseDegrees)
        .addStaticProperty("allowEventsOutCanvas", &Engine::isAllowEventsOutCanvas, &Engine::setAllowEventsOutCanvas)
        .addStaticProperty("ignoreEventsHandledByUI", &Engine::isIgnoreEventsHandledByUI, &Engine::setIgnoreEventsHandledByUI)
        .addStaticFunction("isUIEventReceived", &Engine::isUIEventReceived)
        .addStaticProperty("updateTime", &Engine::getUpdateTime, &Engine::setUpdateTime)
        .addStaticFunction("setUpdateTimeMS", &Engine::setUpdateTimeMS)
        .addStaticProperty("interpolationAlpha", &Engine::getInterpolationAlpha)
        .addStaticProperty("mouseCursor", &Engine::getMouseCursor, &Engine::setMouseCursor)
        .addStaticProperty("mouseMode", &Engine::getMouseMode, &Engine::setMouseMode)
        .addStaticFunction("setMousePosition", &Engine::setMousePosition)
        .addStaticProperty("platform", &Engine::getPlatform)
        .addStaticProperty("graphicBackend", &Engine::getGraphicBackend)
        .addStaticProperty("openGL", &Engine::isOpenGL)
        .addStaticProperty("framerate", &Engine::getFramerate)
        .addStaticProperty("deltatime", &Engine::getDeltatime)
        .addStaticProperty("systemTime", &Engine::getSystemTime)
        .addStaticProperty("asyncLoading", &Engine::isAsyncLoading, &Engine::setAsyncLoading)
        .addStaticFunction("startAsyncThread", &Engine::startAsyncThread)
        .addStaticFunction("commitThreadQueue", &Engine::commitThreadQueue)
        .addStaticFunction("endAsyncThread", &Engine::endAsyncThread)
        .addStaticFunction("isAsyncThread", &Engine::isAsyncThread)
        .addStaticFunction("isViewLoaded", &Engine::isViewLoaded)
        .addStaticFunction("setMaxResourceLoadingThreads", &Engine::setMaxResourceLoadingThreads)
        .addStaticFunction("getQueuedResourceCount", &Engine::getQueuedResourceCount)
        .addStaticProperty("framebuffer", &Engine::getFramebuffer, &Engine::setFramebuffer)
        .addStaticFunction("clearAllSubscriptions", &Engine::clearAllSubscriptions)
        .addStaticFunction("clearComponentSubscriptions", &Engine::clearComponentSubscriptions)

        .addStaticProperty("onViewLoaded", [] () { return &Engine::onViewLoaded; }, [] (decltype(callbackSignature(Engine::onViewLoaded)) callback) { Engine::onViewLoaded = std::move(callback); })
        .addStaticProperty("onCanvasChanged", [] () { return &Engine::onViewChanged; }, [] (decltype(callbackSignature(Engine::onViewChanged)) callback) { Engine::onViewChanged = std::move(callback); })
        .addStaticProperty("onViewDestroyed", [] () { return &Engine::onViewDestroyed; }, [] (decltype(callbackSignature(Engine::onViewDestroyed)) callback) { Engine::onViewDestroyed = std::move(callback); })
        .addStaticProperty("onDraw", [] () { return &Engine::onDraw; }, [] (decltype(callbackSignature(Engine::onDraw)) callback) { Engine::onDraw = std::move(callback); })
        .addStaticProperty("onUpdate", [] () { return &Engine::onUpdate; }, [] (decltype(callbackSignature(Engine::onUpdate)) callback) { Engine::onUpdate = std::move(callback); })
        .addStaticProperty("onFixedUpdate", [] () { return &Engine::onFixedUpdate; }, [] (decltype(callbackSignature(Engine::onFixedUpdate)) callback) { Engine::onFixedUpdate = std::move(callback); })
        .addStaticProperty("onPostUpdate", [] () { return &Engine::onPostUpdate; }, [] (decltype(callbackSignature(Engine::onPostUpdate)) callback) { Engine::onPostUpdate = std::move(callback); })
        .addStaticProperty("onPause", [] () { return &Engine::onPause; }, [] (decltype(callbackSignature(Engine::onPause)) callback) { Engine::onPause = std::move(callback); })
        .addStaticProperty("onResume", [] () { return &Engine::onResume; }, [] (decltype(callbackSignature(Engine::onResume)) callback) { Engine::onResume = std::move(callback); })
        .addStaticProperty("onShutdown", [] () { return &Engine::onShutdown; }, [] (decltype(callbackSignature(Engine::onShutdown)) callback) { Engine::onShutdown = std::move(callback); })
        .addStaticProperty("onSceneLoaded", [] () { return &Engine::onSceneLoaded; }, [] (decltype(callbackSignature(Engine::onSceneLoaded)) callback) { Engine::onSceneLoaded = std::move(callback); })
        .addStaticProperty("onTouchStart", [] () { return &Engine::onTouchStart; }, [] (decltype(callbackSignature(Engine::onTouchStart)) callback) { Engine::onTouchStart = std::move(callback); })
        .addStaticProperty("onTouchEnd", [] () { return &Engine::onTouchEnd; }, [] (decltype(callbackSignature(Engine::onTouchEnd)) callback) { Engine::onTouchEnd = std::move(callback); })
        .addStaticProperty("onTouchMove", [] () { return &Engine::onTouchMove; }, [] (decltype(callbackSignature(Engine::onTouchMove)) callback) { Engine::onTouchMove = std::move(callback); })
        .addStaticProperty("onTouchCancel", [] () { return &Engine::onTouchCancel; }, [] (decltype(callbackSignature(Engine::onTouchCancel)) callback) { Engine::onTouchCancel = std::move(callback); })
        .addStaticProperty("onMouseDown", [] () { return &Engine::onMouseDown; }, [] (decltype(callbackSignature(Engine::onMouseDown)) callback) { Engine::onMouseDown = std::move(callback); })
        .addStaticProperty("onMouseUp", [] () { return &Engine::onMouseUp; }, [] (decltype(callbackSignature(Engine::onMouseUp)) callback) { Engine::onMouseUp = std::move(callback); })
        .addStaticProperty("onMouseScroll", [] () { return &Engine::onMouseScroll; }, [] (decltype(callbackSignature(Engine::onMouseScroll)) callback) { Engine::onMouseScroll = std::move(callback); })
        .addStaticProperty("onMouseMove", [] () { return &Engine::onMouseMove; }, [] (decltype(callbackSignature(Engine::onMouseMove)) callback) { Engine::onMouseMove = std::move(callback); })
        .addStaticProperty("onMouseEnter", [] () { return &Engine::onMouseEnter; }, [] (decltype(callbackSignature(Engine::onMouseEnter)) callback) { Engine::onMouseEnter = std::move(callback); })
        .addStaticProperty("onMouseLeave", [] () { return &Engine::onMouseLeave; }, [] (decltype(callbackSignature(Engine::onMouseLeave)) callback) { Engine::onMouseLeave = std::move(callback); })
        .addStaticProperty("onKeyDown", [] () { return &Engine::onKeyDown; }, [] (decltype(callbackSignature(Engine::onKeyDown)) callback) { Engine::onKeyDown = std::move(callback); })
        .addStaticProperty("onKeyUp", [] () { return &Engine::onKeyUp; }, [] (decltype(callbackSignature(Engine::onKeyUp)) callback) { Engine::onKeyUp = std::move(callback); })
        .addStaticProperty("onCharInput", [] () { return &Engine::onCharInput; }, [] (decltype(callbackSignature(Engine::onCharInput)) callback) { Engine::onCharInput = std::move(callback); })
        .addStaticProperty("onGamepadConnect", [] () { return &Engine::onGamepadConnect; }, [] (decltype(callbackSignature(Engine::onGamepadConnect)) callback) { Engine::onGamepadConnect = std::move(callback); })
        .addStaticProperty("onGamepadDisconnect", [] () { return &Engine::onGamepadDisconnect; }, [] (decltype(callbackSignature(Engine::onGamepadDisconnect)) callback) { Engine::onGamepadDisconnect = std::move(callback); })
        .addStaticProperty("onGamepadButtonDown", [] () { return &Engine::onGamepadButtonDown; }, [] (decltype(callbackSignature(Engine::onGamepadButtonDown)) callback) { Engine::onGamepadButtonDown = std::move(callback); })
        .addStaticProperty("onGamepadButtonUp", [] () { return &Engine::onGamepadButtonUp; }, [] (decltype(callbackSignature(Engine::onGamepadButtonUp)) callback) { Engine::onGamepadButtonUp = std::move(callback); })
        .addStaticProperty("onGamepadAxisMove", [] () { return &Engine::onGamepadAxisMove; }, [] (decltype(callbackSignature(Engine::onGamepadAxisMove)) callback) { Engine::onGamepadAxisMove = std::move(callback); })

        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<PostProcessPass>("PostProcessPass")
        .addConstructor<void (*) (void)>()
        .addProperty("shader", &PostProcessPass::shader, &PostProcessPass::shader)
        .addProperty("enabled", &PostProcessPass::enabled, &PostProcessPass::enabled)
        .addFunction("setUniform",
            overload<const std::string&, const Vector4&>(&PostProcessPass::setUniform),
            overload<const std::string&, const Vector3&>(&PostProcessPass::setUniform),
            overload<const std::string&, const Vector2&>(&PostProcessPass::setUniform),
            overload<const std::string&, float>(&PostProcessPass::setUniform))
        .addFunction("getUniform", &PostProcessPass::getUniform)
        .addFunction("removeUniform", &PostProcessPass::removeUniform)
        .addFunction("setTexture", &PostProcessPass::setTexture)
        .addFunction("getTexture", &PostProcessPass::getTexture)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<SceneManager>("SceneManager")
        .addStaticFunction("registerScene",
            overload<uint32_t, const std::string&, std::function<void()>>(&SceneManager::registerScene),
            overload<uint32_t, const std::string&, std::function<void()>, std::function<void()>>(&SceneManager::registerScene))
        .addStaticFunction("loadScene",
            overload<uint32_t>(&SceneManager::loadScene),
            overload<const std::string&>(&SceneManager::loadScene))
        .addStaticFunction("addChildScene",
            overload<uint32_t>(&SceneManager::addChildScene),
            overload<const std::string&>(&SceneManager::addChildScene))
        .addStaticFunction("removeChildScene",
            overload<uint32_t>(&SceneManager::removeChildScene),
            overload<const std::string&>(&SceneManager::removeChildScene))
        .addStaticFunction("getSceneId", &SceneManager::getSceneId)
        .addStaticFunction("getSceneName", &SceneManager::getSceneName)
        .addStaticFunction("getSceneNames", &SceneManager::getSceneNames)
        .addStaticProperty("sceneCount", &SceneManager::getSceneCount)
        .addStaticProperty("currentSceneId", &SceneManager::getCurrentSceneId)
        .addStaticProperty("currentSceneName", &SceneManager::getCurrentSceneName)
        .addStaticProperty("loadPending", &SceneManager::isLoadPending)
        .addStaticFunction("setLoadingScene",
            overload<uint32_t>(&SceneManager::setLoadingScene),
            overload<const std::string&>(&SceneManager::setLoadingScene))
        .addStaticProperty("loadingSceneId", &SceneManager::getLoadingSceneId)
        .addStaticProperty("loadingDelay", &SceneManager::getLoadingDelay, &SceneManager::setLoadingDelay)
        .addStaticProperty("loadingTimeout", &SceneManager::getLoadingTimeout, &SceneManager::setLoadingTimeout)
        .addStaticProperty("loading", &SceneManager::isLoading)
        .addStaticProperty("loadingProgress", &SceneManager::getLoadingProgress)
        .addStaticFunction("holdLoading", &SceneManager::holdLoading)
        .addStaticFunction("releaseLoading", &SceneManager::releaseLoading)
        .addStaticFunction("isCoveredByLoading", &SceneManager::isCoveredByLoading)
        .addStaticFunction("preloadScene",
            overload<uint32_t>(&SceneManager::preloadScene),
            overload<const std::string&>(&SceneManager::preloadScene))
        .addStaticFunction("getPreloadProgress",
            overload<uint32_t>(&SceneManager::getPreloadProgress),
            overload<const std::string&>(&SceneManager::getPreloadProgress))
        .addStaticFunction("cancelPreload",
            overload<uint32_t>(&SceneManager::cancelPreload),
            overload<const std::string&>(&SceneManager::cancelPreload))
        .addStaticFunction("clearAll", &SceneManager::clearAll)
        .addStaticFunction("setScenePtr", &SceneManager::setScenePtr)
        .addStaticFunction("getScenePtr", &SceneManager::getScenePtr)
        .addStaticFunction("removeScenePtr", &SceneManager::removeScenePtr)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<BundleManager>("BundleManager")
        .addStaticFunction("createBundle",
            overload<uint32_t, Scene*>(&BundleManager::createBundle),
            overload<uint32_t, Scene*, Entity>(&BundleManager::createBundle),
            overload<uint32_t, Scene*, const std::string&>(&BundleManager::createBundle),
            overload<uint32_t, const EntityHandle&>(&BundleManager::createBundle),
            overload<const std::string&, Scene*>(&BundleManager::createBundle),
            overload<const std::string&, Scene*, Entity>(&BundleManager::createBundle),
            overload<const std::string&, Scene*, const std::string&>(&BundleManager::createBundle),
            overload<const std::string&, const EntityHandle&>(&BundleManager::createBundle))
        .addStaticFunction("destroyBundle", &BundleManager::destroyBundle)
        .addStaticFunction("loadBundle", &BundleManager::loadBundle)
        .addStaticFunction("unloadBundle", &BundleManager::unloadBundle)
        .addStaticFunction("isBundleLoaded", &BundleManager::isBundleLoaded)
        .addStaticFunction("getBundleId", &BundleManager::getBundleId)
        .addStaticFunction("getBundleName", &BundleManager::getBundleName)
        .addStaticFunction("getBundleNames", &BundleManager::getBundleNames)
        .addStaticProperty("bundleCount", &BundleManager::getBundleCount)
        .addStaticFunction("clearAll", &BundleManager::clearAll)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void()>>("FunctionSubscribe_V")
        .addFunction("__call", &FunctionSubscribe<void()>::call)
        .addFunction("call", &FunctionSubscribe<void()>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void()>::*)(const std::string&, std::function<void()>)>(&FunctionSubscribe<void()>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(float)>>("FunctionSubscribe_V_F")
        .addFunction("__call", &FunctionSubscribe<void(float)>::call)
        .addFunction("call", &FunctionSubscribe<void(float)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(float)>::*)(const std::string&, std::function<void(float)>)>(&FunctionSubscribe<void(float)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(float,float)>>("FunctionSubscribe_V_FF")
        .addFunction("__call", &FunctionSubscribe<void(float,float)>::call)
        .addFunction("call", &FunctionSubscribe<void(float,float)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(float,float)>::*)(const std::string&, std::function<void(float,float)>)>(&FunctionSubscribe<void(float,float)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(float,float,int)>>("FunctionSubscribe_V_FFI")
        .addFunction("__call", &FunctionSubscribe<void(float,float,int)>::call)
        .addFunction("call", &FunctionSubscribe<void(float,float,int)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(float,float,int)>::*)(const std::string&, std::function<void(float,float,int)>)>(&FunctionSubscribe<void(float,float,int)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int)>>("FunctionSubscribe_V_I")
        .addFunction("__call", &FunctionSubscribe<void(int)>::call)
        .addFunction("call", &FunctionSubscribe<void(int)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int)>::*)(const std::string&, std::function<void(int)>)>(&FunctionSubscribe<void(int)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int,int)>>("FunctionSubscribe_V_II")
        .addFunction("__call", &FunctionSubscribe<void(int,int)>::call)
        .addFunction("call", &FunctionSubscribe<void(int,int)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int,int)>::*)(const std::string&, std::function<void(int,int)>)>(&FunctionSubscribe<void(int,int)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int,int,float)>>("FunctionSubscribe_V_IIF")
        .addFunction("__call", &FunctionSubscribe<void(int,int,float)>::call)
        .addFunction("call", &FunctionSubscribe<void(int,int,float)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int,int,float)>::*)(const std::string&, std::function<void(int,int,float)>)>(&FunctionSubscribe<void(int,int,float)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int,float,float)>>("FunctionSubscribe_V_IFF")
        .addFunction("__call", &FunctionSubscribe<void(int,float,float)>::call)
        .addFunction("call", &FunctionSubscribe<void(int,float,float)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int,float,float)>::*)(const std::string&, std::function<void(int,float,float)>)>(&FunctionSubscribe<void(int,float,float)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int,float,float,int)>>("FunctionSubscribe_V_IFFI")
        .addFunction("__call", &FunctionSubscribe<void(int,float,float,int)>::call)
        .addFunction("call", &FunctionSubscribe<void(int,float,float,int)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int,float,float,int)>::*)(const std::string&, std::function<void(int,float,float,int)>)>(&FunctionSubscribe<void(int,float,float,int)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int,bool,int)>>("FunctionSubscribe_V_IBI")
        .addFunction("__call", &FunctionSubscribe<void(int,bool,int)>::call)
        .addFunction("call", &FunctionSubscribe<void(int,bool,int)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int,bool,int)>::*)(const std::string&, std::function<void(int,bool,int)>)>(&FunctionSubscribe<void(int,bool,int)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(wchar_t)>>("FunctionSubscribe_V_W")
        .addFunction("__call", &FunctionSubscribe<void(wchar_t)>::call)
        .addFunction("call", &FunctionSubscribe<void(wchar_t)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(wchar_t)>::*)(const std::string&, std::function<void(wchar_t)>)>(&FunctionSubscribe<void(wchar_t)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<float(float)>>("FunctionSubscribe_F_F")
        .addFunction("__call", &FunctionSubscribe<float(float)>::call)
        .addFunction("call", &FunctionSubscribe<float(float)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<float(float)>::*)(const std::string&, std::function<float(float)>)>(&FunctionSubscribe<float(float)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(int,std::string)>>("FunctionSubscribe_V_IS")
        .addFunction("__call", &FunctionSubscribe<void(int,std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(int,std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(int,std::string)>::*)(const std::string&, std::function<void(int,std::string)>)>(&FunctionSubscribe<void(int,std::string)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(AdMobFormat)>>("FunctionSubscribe_V_AMF")
        .addFunction("__call", &FunctionSubscribe<void(AdMobFormat)>::call)
        .addFunction("call", &FunctionSubscribe<void(AdMobFormat)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(AdMobFormat)>::*)(const std::string&, std::function<void(AdMobFormat)>)>(&FunctionSubscribe<void(AdMobFormat)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(AdMobFormat,int,std::string)>>("FunctionSubscribe_V_AMFIS")
        .addFunction("__call", &FunctionSubscribe<void(AdMobFormat,int,std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(AdMobFormat,int,std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(AdMobFormat,int,std::string)>::*)(const std::string&, std::function<void(AdMobFormat,int,std::string)>)>(&FunctionSubscribe<void(AdMobFormat,int,std::string)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(AdMobFormat,std::string,int)>>("FunctionSubscribe_V_AMFSI")
        .addFunction("__call", &FunctionSubscribe<void(AdMobFormat,std::string,int)>::call)
        .addFunction("call", &FunctionSubscribe<void(AdMobFormat,std::string,int)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(AdMobFormat,std::string,int)>::*)(const std::string&, std::function<void(AdMobFormat,std::string,int)>)>(&FunctionSubscribe<void(AdMobFormat,std::string,int)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(AdMobFormat,long long,std::string,AdMobPrecision)>>("FunctionSubscribe_V_AMFLLSAMP")
        .addFunction("__call", &FunctionSubscribe<void(AdMobFormat,long long,std::string,AdMobPrecision)>::call)
        .addFunction("call", &FunctionSubscribe<void(AdMobFormat,long long,std::string,AdMobPrecision)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(AdMobFormat,long long,std::string,AdMobPrecision)>::*)(const std::string&, std::function<void(AdMobFormat,long long,std::string,AdMobPrecision)>)>(&FunctionSubscribe<void(AdMobFormat,long long,std::string,AdMobPrecision)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(BillingResponse,std::string)>>("FunctionSubscribe_V_BRS")
        .addFunction("__call", &FunctionSubscribe<void(BillingResponse,std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(BillingResponse,std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(BillingResponse,std::string)>::*)(const std::string&, std::function<void(BillingResponse,std::string)>)>(&FunctionSubscribe<void(BillingResponse,std::string)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(PurchaseDetails)>>("FunctionSubscribe_V_PD")
        .addFunction("__call", &FunctionSubscribe<void(PurchaseDetails)>::call)
        .addFunction("call", &FunctionSubscribe<void(PurchaseDetails)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(PurchaseDetails)>::*)(const std::string&, std::function<void(PurchaseDetails)>)>(&FunctionSubscribe<void(PurchaseDetails)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(std::string,BillingResponse,std::string)>>("FunctionSubscribe_V_SBRS")
        .addFunction("__call", &FunctionSubscribe<void(std::string,BillingResponse,std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(std::string,BillingResponse,std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(std::string,BillingResponse,std::string)>::*)(const std::string&, std::function<void(std::string,BillingResponse,std::string)>)>(&FunctionSubscribe<void(std::string,BillingResponse,std::string)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(ProductType,BillingResponse,std::string)>>("FunctionSubscribe_V_PTBRS")
        .addFunction("__call", &FunctionSubscribe<void(ProductType,BillingResponse,std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(ProductType,BillingResponse,std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(ProductType,BillingResponse,std::string)>::*)(const std::string&, std::function<void(ProductType,BillingResponse,std::string)>)>(&FunctionSubscribe<void(ProductType,BillingResponse,std::string)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(WebPortalEnvironment)>>("FunctionSubscribe_V_WPE")
        .addFunction("__call", &FunctionSubscribe<void(WebPortalEnvironment)>::call)
        .addFunction("call", &FunctionSubscribe<void(WebPortalEnvironment)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(WebPortalEnvironment)>::*)(const std::string&, std::function<void(WebPortalEnvironment)>)>(&FunctionSubscribe<void(WebPortalEnvironment)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(WebPortalAdType)>>("FunctionSubscribe_V_WPAT")
        .addFunction("__call", &FunctionSubscribe<void(WebPortalAdType)>::call)
        .addFunction("call", &FunctionSubscribe<void(WebPortalAdType)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(WebPortalAdType)>::*)(const std::string&, std::function<void(WebPortalAdType)>)>(&FunctionSubscribe<void(WebPortalAdType)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(WebPortalAdType,std::string,std::string)>>("FunctionSubscribe_V_WPATSS")
        .addFunction("__call", &FunctionSubscribe<void(WebPortalAdType,std::string,std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(WebPortalAdType,std::string,std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(WebPortalAdType,std::string,std::string)>::*)(const std::string&, std::function<void(WebPortalAdType,std::string,std::string)>)>(&FunctionSubscribe<void(WebPortalAdType,std::string,std::string)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(std::string)>>("FunctionSubscribe_V_S")
        .addFunction("__call", &FunctionSubscribe<void(std::string)>::call)
        .addFunction("call", &FunctionSubscribe<void(std::string)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(std::string)>::*)(const std::string&, std::function<void(std::string)>)>(&FunctionSubscribe<void(std::string)>::add))
        .endClass();

#ifdef DORIAX_PHYSICS_2D
    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long)>>("FunctionSubscribe_V_B2ULB2UL")
        .addFunction("__call", &FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long)>::call)
        .addFunction("call", &FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long)>::*)(const std::string&, std::function<void(Body2D, unsigned long, Body2D, unsigned long)>)>(&FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long, Vector2, Vector2, float)>>("FunctionSubscribe_V_B2ULB2ULV2V2F")
        .addFunction("__call", &FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long, Vector2, Vector2, float)>::call)
        .addFunction("call", &FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long, Vector2, Vector2, float)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long, Vector2, Vector2, float)>::*)(const std::string&, std::function<void(Body2D, unsigned long, Body2D, unsigned long, Vector2, Vector2, float)>)>(&FunctionSubscribe<void(Body2D, unsigned long, Body2D, unsigned long, Vector2, Vector2, float)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long)>>("FunctionSubscribe_B_B2ULB2UL")
        .addFunction("__call", &FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long)>::call)
        .addFunction("call", &FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long)>::*)(const std::string&, std::function<bool(Body2D, unsigned long, Body2D, unsigned long)>)>(&FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long, Manifold2D)>>("FunctionSubscribe_B_B2ULB2ULM2")
        .addFunction("__call", &FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long, Manifold2D)>::call)
        .addFunction("call", &FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long, Manifold2D)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long, Manifold2D)>::*)(const std::string&, std::function<bool(Body2D, unsigned long, Body2D, unsigned long, Manifold2D)>)>(&FunctionSubscribe<bool(Body2D, unsigned long, Body2D, unsigned long, Manifold2D)>::add))
        .endClass();
#endif

#ifdef DORIAX_PHYSICS_3D
    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(Body3D)>>("FunctionSubscribe_V_B3")
        .addFunction("__call", &FunctionSubscribe<void(Body3D)>::call)
        .addFunction("call", &FunctionSubscribe<void(Body3D)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(Body3D)>::*)(const std::string&, std::function<void(Body3D)>)>(&FunctionSubscribe<void(Body3D)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(Collider3D, Collider3D, Contact3D)>>("FunctionSubscribe_V_CL3CL3C3")
        .addFunction("__call", &FunctionSubscribe<void(Collider3D, Collider3D, Contact3D)>::call)
        .addFunction("call", &FunctionSubscribe<void(Collider3D, Collider3D, Contact3D)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(Collider3D, Collider3D, Contact3D)>::*)(const std::string&, std::function<void(Collider3D, Collider3D, Contact3D)>)>(&FunctionSubscribe<void(Collider3D, Collider3D, Contact3D)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<void(Collider3D, Collider3D, unsigned long, unsigned long)>>("FunctionSubscribe_V_CL3CL3ULUL")
        .addFunction("__call", &FunctionSubscribe<void(Collider3D, Collider3D, unsigned long, unsigned long)>::call)
        .addFunction("call", &FunctionSubscribe<void(Collider3D, Collider3D, unsigned long, unsigned long)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<void(Collider3D, Collider3D, unsigned long, unsigned long)>::*)(const std::string&, std::function<void(Collider3D, Collider3D, unsigned long, unsigned long)>)>(&FunctionSubscribe<void(Collider3D, Collider3D, unsigned long, unsigned long)>::add))
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FunctionSubscribe<bool(Collider3D, Collider3D, Vector3, CollideShapeResult3D)>>("FunctionSubscribe_B_CL3CL3V3CR3")
        .addFunction("__call", &FunctionSubscribe<bool(Collider3D, Collider3D, Vector3, CollideShapeResult3D)>::call)
        .addFunction("call", &FunctionSubscribe<bool(Collider3D, Collider3D, Vector3, CollideShapeResult3D)>::call)
        .addFunction("add", static_cast<bool (FunctionSubscribe<bool(Collider3D, Collider3D, Vector3, CollideShapeResult3D)>::*)(const std::string&, std::function<bool(Collider3D, Collider3D, Vector3, CollideShapeResult3D)>)>(&FunctionSubscribe<bool(Collider3D, Collider3D, Vector3, CollideShapeResult3D)>::add))
        .endClass();
#endif

    NativeBinding::Builder(registry)
        .beginClass<Texture>("Texture")
        .addConstructor <void (*) (void), void (*) (const std::string&), void (*) (const std::string&, TextureData), void (*) (Framebuffer*)> ()
        .addFunction("setPath", &Texture::setPath)
        .addFunction("setData", &Texture::setData)
        .addFunction("setId", &Texture::setId)
        .addFunction("setCubePath", &Texture::setCubePath)
        .addFunction("setCubePaths", &Texture::setCubePaths)
        .addFunction("setFramebuffer", &Texture::setFramebuffer)
        .addFunction("load", &Texture::load)
        .addFunction("destroy", &Texture::destroy)
        .addFunction("getRender", &Texture::getRender)
        .addFunction("getPath", &Texture::getPath)
        .addFunction("getData", &Texture::getData)
        .addFunction("getId", &Texture::getId)
        .addFunction("getNumFaces", &Texture::getNumFaces)
        .addFunction("getType", &Texture::getType)
        .addFunction("isCubeMap", &Texture::isCubeMap)
        .addFunction("getWidth", &Texture::getWidth)
        .addFunction("getHeight", &Texture::getHeight)
        .addFunction("isTransparent", &Texture::isTransparent)
        .addProperty("releaseDataAfterLoad", &Texture::isReleaseDataAfterLoad, &Texture::setReleaseDataAfterLoad)
        .addFunction("releaseData", &Texture::releaseData)
        .addFunction("empty", &Texture::empty)
        .addFunction("isFramebuffer", &Texture::isFramebuffer)
        .addFunction("isFramebufferOutdated", &Texture::isFramebufferOutdated)
        .addProperty("minFilter", &Texture::getMinFilter, &Texture::setMinFilter)
        .addProperty("magFilter", &Texture::getMagFilter, &Texture::setMagFilter)
        .addProperty("wrapU", &Texture::getWrapU, &Texture::setWrapU)
        .addProperty("wrapV", &Texture::getWrapV, &Texture::setWrapV)
        .addProperty("svgScale", &Texture::getSvgScale, &Texture::setSvgScale)
        .addProperty("alphaBorder", &Texture::getAlphaBorder, &Texture::setAlphaBorder)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<TextureData>("TextureData")
        .addConstructor<
            void(),
            void(int, int, unsigned int, ColorFormat, int, void*),
            //void(unsigned char*, unsigned int), // TODO: missing constructor
            void(const char*)>()
        .addFunction("loadTextureFromFile", &TextureData::loadTextureFromFile)
        //.addFunction("loadTextureFromMemory", &TextureData::loadTextureFromMemory)
        .addFunction("releaseImageData", &TextureData::releaseImageData)
        .addFunction("hasAlpha", &TextureData::hasAlpha)
        .addFunction("resizePowerOfTwo", &TextureData::resizePowerOfTwo)
        .addFunction("fitPowerOfTwo", &TextureData::fitPowerOfTwo)
        .addFunction("resize", &TextureData::resize)
        .addFunction("crop", &TextureData::crop)
        .addFunction("fitSize", &TextureData::fitSize)
        .addFunction("flipVertical", &TextureData::flipVertical)
        .addFunction("getColorComponent", &TextureData::getColorComponent)
        .addProperty("dataOwned", &TextureData::getDataOwned, &TextureData::setDataOwned)
        .addProperty("svgScale", &TextureData::getSVGScale, &TextureData::setSVGScale)
        .addFunction("getWidth", &TextureData::getWidth)
        .addFunction("getHeight", &TextureData::getHeight)
        .addFunction("getOriginalWidth", &TextureData::getOriginalWidth)
        .addFunction("getOriginalHeight", &TextureData::getOriginalHeight)
        .addFunction("getSize", &TextureData::getSize)
        .addFunction("getColorFormat", &TextureData::getColorFormat)
        .addFunction("getChannels", &TextureData::getChannels)
        .addFunction("getData", &TextureData::getData)
        .addFunction("isTransparent", &TextureData::isTransparent)
        .addFunction("getMinNearestPowerOfTwo", &TextureData::getMinNearestPowerOfTwo)
        .endClass();

    NativeBinding::Builder(registry)
        // A load result, read-only on purpose
        .beginClass<TextureLoadResult>("TextureLoadResult")
        .addConstructor<void()>()
        .addProperty("id", &TextureLoadResult::id)
        .addProperty("state", &TextureLoadResult::state)
        .addProperty("errorMessage", &TextureLoadResult::errorMessage)
        .addProperty("data", &TextureLoadResult::data)
        .addFunction("__tostring", [] (const TextureLoadResult& result) {
            return "TextureLoadResult(id: " + result.id + ", state: " + std::to_string(static_cast<int>(result.state)) + ")";
        })
        .endClass();

    NativeBinding::Builder(registry)
        // Mesh::getMaterial hands back a copy, so these stay read-only: a write would look
        // like it worked and change nothing. Use Mesh::setMaterial.
        .beginClass<Material>("Material")
        .addProperty("baseColorFactor", &Material::baseColorFactor)
        .addProperty("metallicFactor", &Material::metallicFactor)
        .addProperty("roughnessFactor", &Material::roughnessFactor)
        .addProperty("alphaMode", &Material::alphaMode)
        .addProperty("alphaCutoff", &Material::alphaCutoff)
        .addProperty("foliageTransmission", &Material::foliageTransmission)
        .addProperty("emissiveFactor", &Material::emissiveFactor)
        .addProperty("baseColorTexture", &Material::baseColorTexture)
        .addProperty("emissiveTexture", &Material::emissiveTexture)
        .addProperty("metallicRoughnessTexture", &Material::metallicRoughnessTexture)
        .addProperty("occlusionTexture", &Material::occlusionTexture)
        .addProperty("normalTexture", &Material::normalTexture)
        .addProperty("shader", &Material::shader)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<Framebuffer>("Framebuffer")
        .addConstructor <void (*) (void)> ()
        .addFunction("create", &Framebuffer::create)
        .addFunction("destroy", &Framebuffer::destroy)
        .addFunction("isCreated", &Framebuffer::isCreated)
        .addFunction("getRender", &Framebuffer::getRender)
        .addFunction("getVersion", &Framebuffer::getVersion)
        .addFunction("create", &Framebuffer::create)
        .addFunction("width", &Framebuffer::getWidth, &Framebuffer::setWidth)
        .addFunction("height", &Framebuffer::getHeight, &Framebuffer::setHeight)
        .addProperty("minFilter", &Framebuffer::getMinFilter, &Framebuffer::setMinFilter)
        .addProperty("magFilter", &Framebuffer::getMagFilter, &Framebuffer::setMagFilter)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<TextureRender>("TextureRender")
        .addConstructor <void (*) (void)> ()
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<FramebufferRender>("FramebufferRender")
        .addConstructor <void (*) (void)> ()
        .addFunction("createFramebuffer", &FramebufferRender::createFramebuffer)
        .addFunction("destroyFramebuffer", &FramebufferRender::destroyFramebuffer)
        .addFunction("isCreated", &FramebufferRender::isCreated)
        .addFunction("getColorTexture", &FramebufferRender::getColorTexture)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<EntityRegistry>("EntityRegistry")
        .addConstructor <void (*) (void), void (*) (EntityPool)> ()
        .addFunction("createEntity", &EntityRegistry::createEntity)
        .addFunction("createUserEntity", &EntityRegistry::createUserEntity)
        .addFunction("createSystemEntity", &EntityRegistry::createSystemEntity)
        .addFunction("recreateEntity", &EntityRegistry::recreateEntity)
        .addFunction("isEntityCreated", &EntityRegistry::isEntityCreated)
        .addFunction("destroyEntity", &EntityRegistry::destroyEntity)
        .addFunction("setEntityName", &EntityRegistry::setEntityName)
        .addFunction("getEntityName", &EntityRegistry::getEntityName)
        .addFunction("findEntity",
            constOverload<const std::string&>(&EntityRegistry::findEntity),
            constOverload<const std::string&, Entity>(&EntityRegistry::findEntity))
        .addFunction("getSignature", &EntityRegistry::getSignature)
        .addFunction("addEntityChild", &EntityRegistry::addEntityChild)
        .addFunction("moveChildToIndex", &EntityRegistry::moveChildToIndex)
        .addFunction("moveChildToTop", &EntityRegistry::moveChildToTop)
        .addFunction("moveChildUp", &EntityRegistry::moveChildUp)
        .addFunction("moveChildDown", &EntityRegistry::moveChildDown)
        .addFunction("moveChildToBottom", &EntityRegistry::moveChildToBottom)
        .addFunction("findOldestParent", &EntityRegistry::findOldestParent)
        .addFunction("isParentOf", &EntityRegistry::isParentOf)
        .addFunction("findBranchLastIndex", &EntityRegistry::findBranchLastIndex)
        .addFunction("setDefaultEntityPool", &EntityRegistry::setDefaultEntityPool)
        .addFunction("getDefaultEntityPool", &EntityRegistry::getDefaultEntityPool)
        .addFunction("getLastEntity", &EntityRegistry::getLastEntity)
        .addFunction("getEntityList", &EntityRegistry::getEntityList)
        .addFunction("clear", &EntityRegistry::clear)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<Scene, EntityRegistry>("Scene")
        .addConstructor <void (*) (void), void (*) (EntityPool)> ()
        .addFunction("load", &Scene::load)
        .addFunction("destroy", &Scene::destroy)
        .addFunction("draw", &Scene::draw)
        .addFunction("update", &Scene::update)
        .addFunction("updateCameraSize", &Scene::updateCameraSize)
        .addProperty("camera", (Entity(Scene::*)()const)&Scene::getCamera, (void(Scene::*)(Entity))&Scene::setCamera)
        .addFunction("setCamera",
            overload<Camera*>(&Scene::setCamera),
            overload<Entity>(&Scene::setCamera))
        .addProperty("backgroundColor", &Scene::getBackgroundColor, (void (Scene::*)(Vector4))&Scene::setBackgroundColor)
        .addFunction("setBackgroundColor",
            overload<float, float, float>(&Scene::setBackgroundColor),
            overload<float, float, float, float>(&Scene::setBackgroundColor))
        .addProperty("shadowQuality", &Scene::getShadowQuality, &Scene::setShadowQuality)
        .addProperty("lightState", &Scene::getLightState, &Scene::setLightState)
        .addProperty("globalIlluminationColor", &Scene::getGlobalIlluminationColor, (void (Scene::*)(Vector3))&Scene::setGlobalIllumination)
        .addProperty("globalIlluminationIntensity", &Scene::getGlobalIlluminationIntensity, (void (Scene::*)(float))&Scene::setGlobalIllumination)
        .addFunction("getGlobalIlluminationColorLinear", &Scene::getGlobalIlluminationColorLinear)
        .addFunction("setGlobalIllumination",
            overload<float, Vector3>(&Scene::setGlobalIllumination),
            overload<float>(&Scene::setGlobalIllumination),
            overload<Vector3>(&Scene::setGlobalIllumination))
        .addProperty("skyLightingColor", &Scene::getSkyLightingColor, (void (Scene::*)(Vector3))&Scene::setSkyLighting)
        .addProperty("skyLightingIntensity", &Scene::getSkyLightingIntensity, (void (Scene::*)(float))&Scene::setSkyLighting)
        .addFunction("getSkyLightingColorLinear", &Scene::getSkyLightingColorLinear)
        .addFunction("setSkyLighting",
            overload<float, Vector3>(&Scene::setSkyLighting),
            overload<float>(&Scene::setSkyLighting),
            overload<Vector3>(&Scene::setSkyLighting))
        .addProperty("ambientLight2DColor", &Scene::getAmbientLight2DColor, (void (Scene::*)(Vector3))&Scene::setAmbientLight2D)
        .addProperty("ambientLight2DIntensity", &Scene::getAmbientLight2DIntensity, (void (Scene::*)(float))&Scene::setAmbientLight2D)
        .addFunction("getAmbientLight2DColorLinear", &Scene::getAmbientLight2DColorLinear)
        .addFunction("setAmbientLight2D",
            overload<float, Vector3>(&Scene::setAmbientLight2D),
            overload<float>(&Scene::setAmbientLight2D),
            overload<Vector3>(&Scene::setAmbientLight2D))
        .addProperty("shadow2DQuality", &Scene::getShadow2DQuality, &Scene::setShadow2DQuality)
        .addProperty("gravity2D", &Scene::getGravity2D, (void (Scene::*)(Vector2))&Scene::setGravity2D)
        .addFunction("setGravity2D",
            overload<Vector2>(&Scene::setGravity2D),
            overload<float, float>(&Scene::setGravity2D))
        .addProperty("gravity3D", &Scene::getGravity3D, (void (Scene::*)(Vector3))&Scene::setGravity3D)
        .addFunction("setGravity3D",
            overload<Vector3>(&Scene::setGravity3D),
            overload<float, float, float>(&Scene::setGravity3D))
        .addFunction("setShaderParameter",
            overload<const std::string&, const std::string&, const Vector4&>(&Scene::setShaderParameter),
            overload<const std::string&, const std::string&, const Vector3&>(&Scene::setShaderParameter),
            overload<const std::string&, const std::string&, const Vector2&>(&Scene::setShaderParameter),
            overload<const std::string&, const std::string&, float>(&Scene::setShaderParameter))
        .addFunction("getShaderParameter", &Scene::getShaderParameter)
        .addFunction("clearShaderParameter", &Scene::clearShaderParameter)
        .addFunction("setViewShaderParameter",
            overload<Entity, const std::string&, const std::string&, const Vector4&>(&Scene::setViewShaderParameter),
            overload<Entity, const std::string&, const std::string&, const Vector3&>(&Scene::setViewShaderParameter),
            overload<Entity, const std::string&, const std::string&, const Vector2&>(&Scene::setViewShaderParameter),
            overload<Entity, const std::string&, const std::string&, float>(&Scene::setViewShaderParameter))
        .addFunction("getViewShaderParameter", &Scene::getViewShaderParameter)
        .addFunction("clearViewShaderParameter", &Scene::clearViewShaderParameter)
        .addFunction("setMainViewShaderParameter",
            overload<const std::string&, const std::string&, const Vector4&>(&Scene::setMainViewShaderParameter),
            overload<const std::string&, const std::string&, const Vector3&>(&Scene::setMainViewShaderParameter),
            overload<const std::string&, const std::string&, const Vector2&>(&Scene::setMainViewShaderParameter),
            overload<const std::string&, const std::string&, float>(&Scene::setMainViewShaderParameter))
        .addFunction("getMainViewShaderParameter", &Scene::getMainViewShaderParameter)
        .addFunction("clearMainViewShaderParameter", &Scene::clearMainViewShaderParameter)
        .addProperty("gtaoEnabled", &Scene::isGTAOEnabled, &Scene::setGTAOEnabled)
        .addProperty("gtaoRadius", &Scene::getGTAORadius, &Scene::setGTAORadius)
        .addProperty("gtaoIntensity", &Scene::getGTAOIntensity, &Scene::setGTAOIntensity)
        .addProperty("gtaoThinOccluders", &Scene::getGTAOThinOccluders, &Scene::setGTAOThinOccluders)
        .addProperty("gtaoHalfResolution", &Scene::isGTAOHalfResolution, &Scene::setGTAOHalfResolution)
        .addProperty("gtaoDebug", &Scene::isGTAODebug, &Scene::setGTAODebug)
        // the SSAO names, removed in a later version
        .addProperty("ssaoEnabled", &Scene::isGTAOEnabled, &Scene::setGTAOEnabled) // deprecated
        .addProperty("ssaoRadius", &Scene::getGTAORadius, &Scene::setGTAORadius) // deprecated
        .addProperty("ssaoIntensity", &Scene::getGTAOIntensity, &Scene::setGTAOIntensity) // deprecated
        .addProperty("ssaoHalfResolution", &Scene::isGTAOHalfResolution, &Scene::setGTAOHalfResolution) // deprecated
        .addProperty("ssaoDebug", &Scene::isGTAODebug, &Scene::setGTAODebug) // deprecated
        .addProperty("ssaoBias", [] (Scene*) -> float { return 0.0f; }, [] (Scene*, float) {}) // deprecated
        .addProperty("meshLodEnabled", &Scene::isMeshLodEnabled, &Scene::setMeshLodEnabled)
        .addProperty("meshLodThreshold", &Scene::getMeshLodThreshold, &Scene::setMeshLodThreshold)
        .addProperty("depthPrepassEnabled", &Scene::isDepthPrepassEnabled, &Scene::setDepthPrepassEnabled)
        .addProperty("ssrEnabled", &Scene::isSSREnabled, &Scene::setSSREnabled)
        .addProperty("ssrMaxDistance", &Scene::getSSRMaxDistance, &Scene::setSSRMaxDistance)
        .addProperty("ssrThickness", &Scene::getSSRThickness, &Scene::setSSRThickness)
        .addProperty("ssrMaxSteps", &Scene::getSSRMaxSteps, &Scene::setSSRMaxSteps)
        .addProperty("ssrIntensity", &Scene::getSSRIntensity, &Scene::setSSRIntensity)
        .addProperty("ssrBlur", &Scene::getSSRBlur, &Scene::setSSRBlur)
        .addProperty("ssrDebugMode", &Scene::getSSRDebugMode, &Scene::setSSRDebugMode)
        .addProperty("bloomEnabled", &Scene::isBloomEnabled, &Scene::setBloomEnabled)
        .addProperty("bloomThreshold", &Scene::getBloomThreshold, &Scene::setBloomThreshold)
        .addProperty("bloomKnee", &Scene::getBloomKnee, &Scene::setBloomKnee)
        .addProperty("bloomIntensity", &Scene::getBloomIntensity, &Scene::setBloomIntensity)
        .addProperty("bloomRadius", &Scene::getBloomRadius, &Scene::setBloomRadius)
        .addProperty("hdrEnabled", &Scene::isHDREnabled, &Scene::setHDREnabled)
        .addProperty("exposure", &Scene::getExposure, &Scene::setExposure)
        .addProperty("toneMapping", &Scene::getToneMapping, &Scene::setToneMapping)
        .addProperty("fixedResolutionEnabled", &Scene::isFixedResolutionEnabled, &Scene::setFixedResolutionEnabled)
        .addProperty("fixedResolutionWidth", &Scene::getFixedResolutionWidth, &Scene::setFixedResolutionWidth)
        .addProperty("fixedResolutionHeight", &Scene::getFixedResolutionHeight, &Scene::setFixedResolutionHeight)
        .addProperty("fixedResolutionFilter", &Scene::getFixedResolutionFilter, &Scene::setFixedResolutionFilter)
        .addProperty("fixedResolutionIntegerScale", &Scene::isFixedResolutionIntegerScale, &Scene::setFixedResolutionIntegerScale)
        .addProperty("fixedResolutionSmoothScroll", &Scene::isFixedResolutionSmoothScroll, &Scene::setFixedResolutionSmoothScroll)
        .addFunction("setFixedResolutionSize", &Scene::setFixedResolutionSize)
        .addProperty("defaultMeshShader", &Scene::getDefaultMeshShader, &Scene::setDefaultMeshShader)
        .addProperty("defaultUIShader", &Scene::getDefaultUIShader, &Scene::setDefaultUIShader)
        .addProperty("defaultSkyShader", &Scene::getDefaultSkyShader, &Scene::setDefaultSkyShader)
        .addProperty("defaultPointsShader", &Scene::getDefaultPointsShader, &Scene::setDefaultPointsShader)
        .addProperty("defaultLinesShader", &Scene::getDefaultLinesShader, &Scene::setDefaultLinesShader)
        .addProperty("defaultWaterShader", &Scene::getDefaultWaterShader, &Scene::setDefaultWaterShader)
        .addFunction("setDefaultShaderUniform",
            overload<ShaderType, const std::string&, const Vector4&>(&Scene::setDefaultShaderUniform),
            overload<ShaderType, const std::string&, const Vector3&>(&Scene::setDefaultShaderUniform),
            overload<ShaderType, const std::string&, const Vector2&>(&Scene::setDefaultShaderUniform),
            overload<ShaderType, const std::string&, float>(&Scene::setDefaultShaderUniform))
        .addFunction("getDefaultShaderUniform", &Scene::getDefaultShaderUniform)
        .addFunction("removeDefaultShaderUniform", &Scene::removeDefaultShaderUniform)
        .addProperty("postProcessPasses", &Scene::getPostProcessPasses, &Scene::setPostProcessPasses)
        .addFunction("setPostProcessUniform",
            overload<unsigned int, const std::string&, const Vector4&>(&Scene::setPostProcessUniform),
            overload<unsigned int, const std::string&, const Vector3&>(&Scene::setPostProcessUniform),
            overload<unsigned int, const std::string&, const Vector2&>(&Scene::setPostProcessUniform),
            overload<unsigned int, const std::string&, float>(&Scene::setPostProcessUniform))
        .addFunction("getPostProcessUniform", &Scene::getPostProcessUniform)
        .addFunction("removePostProcessUniform", &Scene::removePostProcessUniform)
        .addFunction("setPostProcessTexture", &Scene::setPostProcessTexture)
        .addFunction("getPostProcessTexture", &Scene::getPostProcessTexture)
        .addFunction("setPostProcessPassEnabled", &Scene::setPostProcessPassEnabled)
        .addFunction("isPostProcessPassEnabled", &Scene::isPostProcessPassEnabled)
        .addFunction("canReceiveUIEvents", &Scene::canReceiveUIEvents)
        .addProperty("enableUIEvents", &Scene::getEnableUIEvents, (void (Scene::*)(UIEventState))&Scene::setEnableUIEvents)
        .addFunction("getActionSystem", [] (Scene* self) { return self->getSystem<ActionSystem>().get(); })
        .addFunction("getAudioSystem", [] (Scene* self) { return self->getSystem<AudioSystem>().get(); })
        .addFunction("getMeshSystem", [] (Scene* self) { return self->getSystem<MeshSystem>().get(); })
        .addFunction("getPhysicsSystem", [] (Scene* self) { return self->getSystem<PhysicsSystem>().get(); })
        .addFunction("getRenderSystem", [] (Scene* self) { return self->getSystem<RenderSystem>().get(); })
        .addFunction("getUISystem", [] (Scene* self) { return self->getSystem<UISystem>().get(); })
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<Log>("Log")
        .addStaticFunction("print", [] (const char* text) { Log::print("%s", text ? text : "(nil)"); })
        .addStaticFunction("verbose", [] (const char* text) { Log::verbose("%s", text ? text : "(nil)"); })
        .addStaticFunction("debug", [] (const char* text) { Log::debug("%s", text ? text : "(nil)"); })
        .addStaticFunction("warn", [] (const char* text) { Log::warn("%s", text ? text : "(nil)"); })
        .addStaticFunction("error", [] (const char* text) { Log::error("%s", text ? text : "(nil)"); })
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<Input>("Input")
        .addStaticProperty("MODIFIER_SHIFT", [] () -> int { return D_MODIFIER_SHIFT; })
        .addStaticProperty("MODIFIER_CONTROL", [] () -> int { return D_MODIFIER_CONTROL; })
        .addStaticProperty("MODIFIER_ALT", [] () -> int { return D_MODIFIER_ALT; })
        .addStaticProperty("MODIFIER_SUPER", [] () -> int { return D_MODIFIER_SUPER; })
        .addStaticProperty("MODIFIER_CAPS_LOCK", [] () -> int { return D_MODIFIER_CAPS_LOCK; })
        .addStaticProperty("MODIFIER_NUM_LOCK", [] () -> int { return D_MODIFIER_NUM_LOCK; })
        .addStaticProperty("KEY_UNKNOWN", [] () -> int { return D_KEY_UNKNOWN; })
        .addStaticProperty("KEY_SPACE", [] () -> int { return D_KEY_SPACE; })
        .addStaticProperty("KEY_APOSTROPHE", [] () -> int { return D_KEY_APOSTROPHE; })
        .addStaticProperty("KEY_COMMA", [] () -> int { return D_KEY_COMMA; })
        .addStaticProperty("KEY_MINUS", [] () -> int { return D_KEY_MINUS; })
        .addStaticProperty("KEY_PERIOD", [] () -> int { return D_KEY_PERIOD; })
        .addStaticProperty("KEY_SLASH", [] () -> int { return D_KEY_SLASH; })
        .addStaticProperty("KEY_0", [] () -> int { return D_KEY_0; })
        .addStaticProperty("KEY_1", [] () -> int { return D_KEY_1; })
        .addStaticProperty("KEY_2", [] () -> int { return D_KEY_2; })
        .addStaticProperty("KEY_3", [] () -> int { return D_KEY_3; })
        .addStaticProperty("KEY_4", [] () -> int { return D_KEY_4; })
        .addStaticProperty("KEY_5", [] () -> int { return D_KEY_5; })
        .addStaticProperty("KEY_6", [] () -> int { return D_KEY_6; })
        .addStaticProperty("KEY_7", [] () -> int { return D_KEY_7; })
        .addStaticProperty("KEY_8", [] () -> int { return D_KEY_8; })
        .addStaticProperty("KEY_9", [] () -> int { return D_KEY_9; })
        .addStaticProperty("KEY_SEMICOLON", [] () -> int { return D_KEY_SEMICOLON; })
        .addStaticProperty("KEY_EQUAL", [] () -> int { return D_KEY_EQUAL; })
        .addStaticProperty("KEY_A", [] () -> int { return D_KEY_A; })
        .addStaticProperty("KEY_B", [] () -> int { return D_KEY_B; })
        .addStaticProperty("KEY_C", [] () -> int { return D_KEY_C; })
        .addStaticProperty("KEY_D", [] () -> int { return D_KEY_D; })
        .addStaticProperty("KEY_E", [] () -> int { return D_KEY_E; })
        .addStaticProperty("KEY_F", [] () -> int { return D_KEY_F; })
        .addStaticProperty("KEY_G", [] () -> int { return D_KEY_G; })
        .addStaticProperty("KEY_H", [] () -> int { return D_KEY_H; })
        .addStaticProperty("KEY_I", [] () -> int { return D_KEY_I; })
        .addStaticProperty("KEY_J", [] () -> int { return D_KEY_J; })
        .addStaticProperty("KEY_K", [] () -> int { return D_KEY_K; })
        .addStaticProperty("KEY_L", [] () -> int { return D_KEY_L; })
        .addStaticProperty("KEY_M", [] () -> int { return D_KEY_M; })
        .addStaticProperty("KEY_N", [] () -> int { return D_KEY_N; })
        .addStaticProperty("KEY_O", [] () -> int { return D_KEY_O; })
        .addStaticProperty("KEY_P", [] () -> int { return D_KEY_P; })
        .addStaticProperty("KEY_Q", [] () -> int { return D_KEY_Q; })
        .addStaticProperty("KEY_R", [] () -> int { return D_KEY_R; })
        .addStaticProperty("KEY_S", [] () -> int { return D_KEY_S; })
        .addStaticProperty("KEY_T", [] () -> int { return D_KEY_T; })
        .addStaticProperty("KEY_U", [] () -> int { return D_KEY_U; })
        .addStaticProperty("KEY_V", [] () -> int { return D_KEY_V; })
        .addStaticProperty("KEY_W", [] () -> int { return D_KEY_W; })
        .addStaticProperty("KEY_X", [] () -> int { return D_KEY_X; })
        .addStaticProperty("KEY_Y", [] () -> int { return D_KEY_Y; })
        .addStaticProperty("KEY_Z", [] () -> int { return D_KEY_Z; })
        .addStaticProperty("KEY_LEFT_BRACKET", [] () -> int { return D_KEY_LEFT_BRACKET; })
        .addStaticProperty("KEY_BACKSLASH", [] () -> int { return D_KEY_BACKSLASH; })
        .addStaticProperty("KEY_RIGHT_BRACKET", [] () -> int { return D_KEY_RIGHT_BRACKET; })
        .addStaticProperty("KEY_GRAVE_ACCENT", [] () -> int { return D_KEY_GRAVE_ACCENT; })
        .addStaticProperty("KEY_WORLD_1", [] () -> int { return D_KEY_WORLD_1; })
        .addStaticProperty("KEY_WORLD_2", [] () -> int { return D_KEY_WORLD_2; })
        .addStaticProperty("KEY_ESCAPE", [] () -> int { return D_KEY_ESCAPE; })
        .addStaticProperty("KEY_ENTER", [] () -> int { return D_KEY_ENTER; })
        .addStaticProperty("KEY_TAB", [] () -> int { return D_KEY_TAB; })
        .addStaticProperty("KEY_BACKSPACE", [] () -> int { return D_KEY_BACKSPACE; })
        .addStaticProperty("KEY_INSERT", [] () -> int { return D_KEY_INSERT; })
        .addStaticProperty("KEY_DELETE", [] () -> int { return D_KEY_DELETE; })
        .addStaticProperty("KEY_RIGHT", [] () -> int { return D_KEY_RIGHT; })
        .addStaticProperty("KEY_LEFT", [] () -> int { return D_KEY_LEFT; })
        .addStaticProperty("KEY_DOWN", [] () -> int { return D_KEY_DOWN; })
        .addStaticProperty("KEY_UP", [] () -> int { return D_KEY_UP; })
        .addStaticProperty("KEY_PAGE_UP", [] () -> int { return D_KEY_PAGE_UP; })
        .addStaticProperty("KEY_PAGE_DOWN", [] () -> int { return D_KEY_PAGE_DOWN; })
        .addStaticProperty("KEY_HOME", [] () -> int { return D_KEY_HOME; })
        .addStaticProperty("KEY_END", [] () -> int { return D_KEY_END; })
        .addStaticProperty("KEY_CAPS_LOCK", [] () -> int { return D_KEY_CAPS_LOCK; })
        .addStaticProperty("KEY_SCROLL_LOCK", [] () -> int { return D_KEY_SCROLL_LOCK; })
        .addStaticProperty("KEY_NUM_LOCK", [] () -> int { return D_KEY_NUM_LOCK; })
        .addStaticProperty("KEY_PRINT_SCREEN", [] () -> int { return D_KEY_PRINT_SCREEN; })
        .addStaticProperty("KEY_PAUSE", [] () -> int { return D_KEY_PAUSE; })
        .addStaticProperty("KEY_F1", [] () -> int { return D_KEY_F1; })
        .addStaticProperty("KEY_F2", [] () -> int { return D_KEY_F2; })
        .addStaticProperty("KEY_F3", [] () -> int { return D_KEY_F3; })
        .addStaticProperty("KEY_F4", [] () -> int { return D_KEY_F4; })
        .addStaticProperty("KEY_F5", [] () -> int { return D_KEY_F5; })
        .addStaticProperty("KEY_F6", [] () -> int { return D_KEY_F6; })
        .addStaticProperty("KEY_F7", [] () -> int { return D_KEY_F7; })
        .addStaticProperty("KEY_F8", [] () -> int { return D_KEY_F8; })
        .addStaticProperty("KEY_F9", [] () -> int { return D_KEY_F9; })
        .addStaticProperty("KEY_F10", [] () -> int { return D_KEY_F10; })
        .addStaticProperty("KEY_F11", [] () -> int { return D_KEY_F11; })
        .addStaticProperty("KEY_F12", [] () -> int { return D_KEY_F12; })
        .addStaticProperty("KEY_F13", [] () -> int { return D_KEY_F13; })
        .addStaticProperty("KEY_F14", [] () -> int { return D_KEY_F14; })
        .addStaticProperty("KEY_F15", [] () -> int { return D_KEY_F15; })
        .addStaticProperty("KEY_F16", [] () -> int { return D_KEY_F16; })
        .addStaticProperty("KEY_F17", [] () -> int { return D_KEY_F17; })
        .addStaticProperty("KEY_F18", [] () -> int { return D_KEY_F18; })
        .addStaticProperty("KEY_F19", [] () -> int { return D_KEY_F19; })
        .addStaticProperty("KEY_F20", [] () -> int { return D_KEY_F20; })
        .addStaticProperty("KEY_F21", [] () -> int { return D_KEY_F21; })
        .addStaticProperty("KEY_F22", [] () -> int { return D_KEY_F22; })
        .addStaticProperty("KEY_F23", [] () -> int { return D_KEY_F23; })
        .addStaticProperty("KEY_F24", [] () -> int { return D_KEY_F24; })
        .addStaticProperty("KEY_F25", [] () -> int { return D_KEY_F25; })
        .addStaticProperty("KEY_KP_0", [] () -> int { return D_KEY_KP_0; })
        .addStaticProperty("KEY_KP_1", [] () -> int { return D_KEY_KP_1; })
        .addStaticProperty("KEY_KP_2", [] () -> int { return D_KEY_KP_2; })
        .addStaticProperty("KEY_KP_3", [] () -> int { return D_KEY_KP_3; })
        .addStaticProperty("KEY_KP_4", [] () -> int { return D_KEY_KP_4; })
        .addStaticProperty("KEY_KP_5", [] () -> int { return D_KEY_KP_5; })
        .addStaticProperty("KEY_KP_6", [] () -> int { return D_KEY_KP_6; })
        .addStaticProperty("KEY_KP_7", [] () -> int { return D_KEY_KP_7; })
        .addStaticProperty("KEY_KP_8", [] () -> int { return D_KEY_KP_8; })
        .addStaticProperty("KEY_KP_9", [] () -> int { return D_KEY_KP_9; })
        .addStaticProperty("KEY_KP_DECIMAL", [] () -> int { return D_KEY_KP_DECIMAL; })
        .addStaticProperty("KEY_KP_DIVIDE", [] () -> int { return D_KEY_KP_DIVIDE; })
        .addStaticProperty("KEY_KP_MULTIPLY", [] () -> int { return D_KEY_KP_MULTIPLY; })
        .addStaticProperty("KEY_KP_SUBTRACT", [] () -> int { return D_KEY_KP_SUBTRACT; })
        .addStaticProperty("KEY_KP_ADD", [] () -> int { return D_KEY_KP_ADD; })
        .addStaticProperty("KEY_KP_ENTER", [] () -> int { return D_KEY_KP_ENTER; })
        .addStaticProperty("KEY_KP_EQUAL", [] () -> int { return D_KEY_KP_EQUAL; })
        .addStaticProperty("KEY_LEFT_SHIFT", [] () -> int { return D_KEY_LEFT_SHIFT; })
        .addStaticProperty("KEY_LEFT_CONTROL", [] () -> int { return D_KEY_LEFT_CONTROL; })
        .addStaticProperty("KEY_LEFT_ALT", [] () -> int { return D_KEY_LEFT_ALT; })
        .addStaticProperty("KEY_LEFT_SUPER", [] () -> int { return D_KEY_LEFT_SUPER; })
        .addStaticProperty("KEY_RIGHT_SHIFT", [] () -> int { return D_KEY_RIGHT_SHIFT; })
        .addStaticProperty("KEY_RIGHT_CONTROL", [] () -> int { return D_KEY_RIGHT_CONTROL; })
        .addStaticProperty("KEY_RIGHT_ALT", [] () -> int { return D_KEY_RIGHT_ALT; })
        .addStaticProperty("KEY_RIGHT_SUPER", [] () -> int { return D_KEY_RIGHT_SUPER; })
        .addStaticProperty("KEY_MENU", [] () -> int { return D_KEY_MENU; })
        .addStaticProperty("KEY_LAST", [] () -> int { return D_KEY_LAST; })

        .addStaticProperty("MOUSE_BUTTON_1", [] () -> int { return D_MOUSE_BUTTON_1; })
        .addStaticProperty("MOUSE_BUTTON_2", [] () -> int { return D_MOUSE_BUTTON_2; })
        .addStaticProperty("MOUSE_BUTTON_3", [] () -> int { return D_MOUSE_BUTTON_3; })
        .addStaticProperty("MOUSE_BUTTON_4", [] () -> int { return D_MOUSE_BUTTON_4; })
        .addStaticProperty("MOUSE_BUTTON_5", [] () -> int { return D_MOUSE_BUTTON_5; })
        .addStaticProperty("MOUSE_BUTTON_6", [] () -> int { return D_MOUSE_BUTTON_6; })
        .addStaticProperty("MOUSE_BUTTON_7", [] () -> int { return D_MOUSE_BUTTON_7; })
        .addStaticProperty("MOUSE_BUTTON_8", [] () -> int { return D_MOUSE_BUTTON_8; })
        .addStaticProperty("MOUSE_BUTTON_LAST", [] () -> int { return D_MOUSE_BUTTON_LAST; })
        .addStaticProperty("MOUSE_BUTTON_LEFT", [] () -> int { return D_MOUSE_BUTTON_LEFT; })
        .addStaticProperty("MOUSE_BUTTON_RIGHT", [] () -> int { return D_MOUSE_BUTTON_RIGHT; })
        .addStaticProperty("MOUSE_BUTTON_MIDDLE", [] () -> int { return D_MOUSE_BUTTON_MIDDLE; })

        .addStaticProperty("GAMEPAD_BUTTON_A", [] () -> int { return D_GAMEPAD_BUTTON_A; })
        .addStaticProperty("GAMEPAD_BUTTON_B", [] () -> int { return D_GAMEPAD_BUTTON_B; })
        .addStaticProperty("GAMEPAD_BUTTON_X", [] () -> int { return D_GAMEPAD_BUTTON_X; })
        .addStaticProperty("GAMEPAD_BUTTON_Y", [] () -> int { return D_GAMEPAD_BUTTON_Y; })
        .addStaticProperty("GAMEPAD_BUTTON_LEFT_BUMPER", [] () -> int { return D_GAMEPAD_BUTTON_LEFT_BUMPER; })
        .addStaticProperty("GAMEPAD_BUTTON_RIGHT_BUMPER", [] () -> int { return D_GAMEPAD_BUTTON_RIGHT_BUMPER; })
        .addStaticProperty("GAMEPAD_BUTTON_BACK", [] () -> int { return D_GAMEPAD_BUTTON_BACK; })
        .addStaticProperty("GAMEPAD_BUTTON_START", [] () -> int { return D_GAMEPAD_BUTTON_START; })
        .addStaticProperty("GAMEPAD_BUTTON_GUIDE", [] () -> int { return D_GAMEPAD_BUTTON_GUIDE; })
        .addStaticProperty("GAMEPAD_BUTTON_LEFT_THUMB", [] () -> int { return D_GAMEPAD_BUTTON_LEFT_THUMB; })
        .addStaticProperty("GAMEPAD_BUTTON_RIGHT_THUMB", [] () -> int { return D_GAMEPAD_BUTTON_RIGHT_THUMB; })
        .addStaticProperty("GAMEPAD_BUTTON_DPAD_UP", [] () -> int { return D_GAMEPAD_BUTTON_DPAD_UP; })
        .addStaticProperty("GAMEPAD_BUTTON_DPAD_RIGHT", [] () -> int { return D_GAMEPAD_BUTTON_DPAD_RIGHT; })
        .addStaticProperty("GAMEPAD_BUTTON_DPAD_DOWN", [] () -> int { return D_GAMEPAD_BUTTON_DPAD_DOWN; })
        .addStaticProperty("GAMEPAD_BUTTON_DPAD_LEFT", [] () -> int { return D_GAMEPAD_BUTTON_DPAD_LEFT; })
        .addStaticProperty("GAMEPAD_BUTTON_LAST", [] () -> int { return D_GAMEPAD_BUTTON_LAST; })
        .addStaticProperty("GAMEPAD_BUTTON_CROSS", [] () -> int { return D_GAMEPAD_BUTTON_CROSS; })
        .addStaticProperty("GAMEPAD_BUTTON_CIRCLE", [] () -> int { return D_GAMEPAD_BUTTON_CIRCLE; })
        .addStaticProperty("GAMEPAD_BUTTON_SQUARE", [] () -> int { return D_GAMEPAD_BUTTON_SQUARE; })
        .addStaticProperty("GAMEPAD_BUTTON_TRIANGLE", [] () -> int { return D_GAMEPAD_BUTTON_TRIANGLE; })

        .addStaticProperty("GAMEPAD_AXIS_LEFT_X", [] () -> int { return D_GAMEPAD_AXIS_LEFT_X; })
        .addStaticProperty("GAMEPAD_AXIS_LEFT_Y", [] () -> int { return D_GAMEPAD_AXIS_LEFT_Y; })
        .addStaticProperty("GAMEPAD_AXIS_RIGHT_X", [] () -> int { return D_GAMEPAD_AXIS_RIGHT_X; })
        .addStaticProperty("GAMEPAD_AXIS_RIGHT_Y", [] () -> int { return D_GAMEPAD_AXIS_RIGHT_Y; })
        .addStaticProperty("GAMEPAD_AXIS_LEFT_TRIGGER", [] () -> int { return D_GAMEPAD_AXIS_LEFT_TRIGGER; })
        .addStaticProperty("GAMEPAD_AXIS_RIGHT_TRIGGER", [] () -> int { return D_GAMEPAD_AXIS_RIGHT_TRIGGER; })
        .addStaticProperty("GAMEPAD_AXIS_LAST", [] () -> int { return D_GAMEPAD_AXIS_LAST; })

        .addStaticFunction("isKeyPressed", &Input::isKeyPressed)
        .addStaticFunction("isMousePressed", &Input::isMousePressed)
        .addStaticFunction("isTouch", &Input::isTouch)
        .addStaticFunction("isMouseEntered", &Input::isMouseEntered)
        .addStaticFunction("getMousePosition", &Input::getMousePosition)
        .addStaticFunction("getMouseScroll", &Input::getMouseScroll)
        .addStaticFunction("getTouchPosition", &Input::getTouchPosition)
        .addStaticFunction("getTouches", &Input::getTouches)
        .addStaticFunction("numTouches", &Input::numTouches)
        .addStaticFunction("isGamepadConnected", &Input::isGamepadConnected)
        .addStaticFunction("getGamepadName", &Input::getGamepadName)
        .addStaticFunction("isGamepadButtonPressed", &Input::isGamepadButtonPressed)
        .addStaticFunction("getGamepadAxis", &Input::getGamepadAxis)
        .addStaticFunction("numGamepads", &Input::numGamepads)
        .addStaticFunction("getGamepadId", &Input::getGamepadId)
        .addStaticFunction("getModifiers", &Input::getModifiers)
        .addStaticFunction("findTouchIndex", &Input::findTouchIndex)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<System>("System")
        .addStaticFunction("getScreenWidth", [] () { return System::instance().getScreenWidth(); })
        .addStaticFunction("getScreenHeight", [] () { return System::instance().getScreenHeight(); })
        .addStaticFunction("showVirtualKeyboard", [] (std::wstring text) { System::instance().showVirtualKeyboard(text); })
        .addStaticFunction("hideVirtualKeyboard", [] () { System::instance().hideVirtualKeyboard(); })
        .addStaticFunction("isTouchDevice", [] () { return System::instance().isTouchDevice(); })
        .addStaticFunction("isFullscreen", [] () { return System::instance().isFullscreen(); })
        .addStaticFunction("requestFullscreen", [] () { System::instance().requestFullscreen(); })
        .addStaticFunction("exitFullscreen", [] () { System::instance().exitFullscreen(); })
        .addStaticFunction("isWindowMaximized", [] () { return System::instance().isWindowMaximized(); })
        .addStaticFunction("maximizeWindow", [] () { System::instance().maximizeWindow(); })
        .addStaticFunction("restoreWindow", [] () { System::instance().restoreWindow(); })
        .addStaticFunction("setWindowSize", [] (int width, int height) { System::instance().setWindowSize(width, height); })
        .addStaticFunction("isWindowResizable", [] () { return System::instance().isWindowResizable(); })
        .addStaticFunction("setWindowResizable", [] (bool resizable) { System::instance().setWindowResizable(resizable); })
        .addStaticFunction("setWindowTitle", [] (const std::string& title) { System::instance().setWindowTitle(title); })
        .addStaticFunction("quit", [] () { System::instance().quit(); })
        .addStaticFunction("getDirSeparator", [] () { return System::instance().getDirSeparator(); })
        .addStaticFunction("getAssetPath", [] () { return System::instance().getAssetPath(); })
        .addStaticFunction("getUserDataPath", [] () { return System::instance().getUserDataPath(); })
        .addStaticFunction("getLuaPath", [] () { return System::instance().getLuaPath(); })
        .addStaticFunction("getShaderPath", [] () { return System::instance().getShaderPath(); })

        //UserSettings not need here
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<AdMob>("AdMob")
        .addStaticProperty("errorNotAvailable", [] () -> int { return AdMob::errorNotAvailable; })
        .addStaticProperty("errorNotLoaded", [] () -> int { return AdMob::errorNotLoaded; })
        .addStaticFunction("initialize", &AdMob::initialize)
        .addStaticFunction("isInitialized", &AdMob::isInitialized)
        .addStaticFunction("setMaxAdContentRating", &AdMob::setMaxAdContentRating)
        .addStaticFunction("getMaxAdContentRating", &AdMob::getMaxAdContentRating)
        .addStaticFunction("setAgeRestriction", &AdMob::setAgeRestriction)
        .addStaticFunction("getAgeRestriction", &AdMob::getAgeRestriction)
        .addStaticFunction("setPersonalization", &AdMob::setPersonalization)
        .addStaticFunction("getPersonalization", &AdMob::getPersonalization)
        .addStaticFunction("setTestDeviceIds", &AdMob::setTestDeviceIds)
        .addStaticFunction("getTestDeviceIds", &AdMob::getTestDeviceIds)
        .addStaticFunction("requestConsent", &AdMob::requestConsent)
        .addStaticFunction("setConsentDebugGeography", &AdMob::setConsentDebugGeography)
        .addStaticFunction("getConsentDebugGeography", &AdMob::getConsentDebugGeography)
        .addStaticFunction("getConsentStatus", &AdMob::getConsentStatus)
        .addStaticFunction("canRequestAds", &AdMob::canRequestAds)
        .addStaticFunction("isPrivacyOptionsRequired", &AdMob::isPrivacyOptionsRequired)
        .addStaticFunction("showPrivacyOptionsForm", &AdMob::showPrivacyOptionsForm)
        .addStaticFunction("resetConsent", &AdMob::resetConsent)
        .addStaticFunction("loadBannerAd",
            [] (const std::string& adUnitId) { AdMob::loadBannerAd(adUnitId); },
            [] (const std::string& adUnitId, AdMobBannerSize size) { AdMob::loadBannerAd(adUnitId, size); },
            [] (const std::string& adUnitId, AdMobBannerSize size, AdMobBannerPosition position) { AdMob::loadBannerAd(adUnitId, size, position); })
        .addStaticFunction("isBannerAdLoaded", &AdMob::isBannerAdLoaded)
        .addStaticFunction("showBannerAd", &AdMob::showBannerAd)
        .addStaticFunction("hideBannerAd", &AdMob::hideBannerAd)
        .addStaticFunction("isBannerAdVisible", &AdMob::isBannerAdVisible)
        .addStaticFunction("setBannerAdPosition", &AdMob::setBannerAdPosition)
        .addStaticFunction("getBannerAdPosition", &AdMob::getBannerAdPosition)
        .addStaticFunction("removeBannerAd", &AdMob::removeBannerAd)
        .addStaticFunction("getBannerAdWidth", &AdMob::getBannerAdWidth)
        .addStaticFunction("getBannerAdHeight", &AdMob::getBannerAdHeight)
        .addStaticFunction("loadInterstitialAd", &AdMob::loadInterstitialAd)
        .addStaticFunction("isInterstitialAdLoaded", &AdMob::isInterstitialAdLoaded)
        .addStaticFunction("showInterstitialAd", &AdMob::showInterstitialAd)
        .addStaticFunction("loadRewardedAd", &AdMob::loadRewardedAd)
        .addStaticFunction("isRewardedAdLoaded", &AdMob::isRewardedAdLoaded)
        .addStaticFunction("showRewardedAd", &AdMob::showRewardedAd)
        .addStaticFunction("loadRewardedInterstitialAd", &AdMob::loadRewardedInterstitialAd)
        .addStaticFunction("isRewardedInterstitialAdLoaded", &AdMob::isRewardedInterstitialAdLoaded)
        .addStaticFunction("showRewardedInterstitialAd", &AdMob::showRewardedInterstitialAd)
        .addStaticFunction("loadAppOpenAd", &AdMob::loadAppOpenAd)
        .addStaticFunction("isAppOpenAdLoaded", &AdMob::isAppOpenAdLoaded)
        .addStaticFunction("showAppOpenAd", &AdMob::showAppOpenAd)
        .addStaticFunction("setServerSideVerificationOptions",
            [] (const std::string& userId) { AdMob::setServerSideVerificationOptions(userId, ""); },
            [] (const std::string& userId, const std::string& customData) { AdMob::setServerSideVerificationOptions(userId, customData); })
        .addStaticFunction("setAppVolume", &AdMob::setAppVolume)
        .addStaticFunction("setAppMuted", &AdMob::setAppMuted)
        .addStaticFunction("openAdInspector", &AdMob::openAdInspector)

        .addStaticProperty("onInitialized", [] () { return &AdMob::onInitialized; }, [] (decltype(callbackSignature(AdMob::onInitialized)) callback) { AdMob::onInitialized = std::move(callback); })
        .addStaticProperty("onConsentUpdated", [] () { return &AdMob::onConsentUpdated; }, [] (decltype(callbackSignature(AdMob::onConsentUpdated)) callback) { AdMob::onConsentUpdated = std::move(callback); })
        .addStaticProperty("onAdLoaded", [] () { return &AdMob::onAdLoaded; }, [] (decltype(callbackSignature(AdMob::onAdLoaded)) callback) { AdMob::onAdLoaded = std::move(callback); })
        .addStaticProperty("onAdFailedToLoad", [] () { return &AdMob::onAdFailedToLoad; }, [] (decltype(callbackSignature(AdMob::onAdFailedToLoad)) callback) { AdMob::onAdFailedToLoad = std::move(callback); })
        .addStaticProperty("onAdShown", [] () { return &AdMob::onAdShown; }, [] (decltype(callbackSignature(AdMob::onAdShown)) callback) { AdMob::onAdShown = std::move(callback); })
        .addStaticProperty("onAdFailedToShow", [] () { return &AdMob::onAdFailedToShow; }, [] (decltype(callbackSignature(AdMob::onAdFailedToShow)) callback) { AdMob::onAdFailedToShow = std::move(callback); })
        .addStaticProperty("onAdDismissed", [] () { return &AdMob::onAdDismissed; }, [] (decltype(callbackSignature(AdMob::onAdDismissed)) callback) { AdMob::onAdDismissed = std::move(callback); })
        .addStaticProperty("onAdClicked", [] () { return &AdMob::onAdClicked; }, [] (decltype(callbackSignature(AdMob::onAdClicked)) callback) { AdMob::onAdClicked = std::move(callback); })
        .addStaticProperty("onAdImpression", [] () { return &AdMob::onAdImpression; }, [] (decltype(callbackSignature(AdMob::onAdImpression)) callback) { AdMob::onAdImpression = std::move(callback); })
        .addStaticProperty("onUserEarnedReward", [] () { return &AdMob::onUserEarnedReward; }, [] (decltype(callbackSignature(AdMob::onUserEarnedReward)) callback) { AdMob::onUserEarnedReward = std::move(callback); })
        .addStaticProperty("onAdPaid", [] () { return &AdMob::onAdPaid; }, [] (decltype(callbackSignature(AdMob::onAdPaid)) callback) { AdMob::onAdPaid = std::move(callback); })
        .addStaticProperty("onAdInspectorClosed", [] () { return &AdMob::onAdInspectorClosed; }, [] (decltype(callbackSignature(AdMob::onAdInspectorClosed)) callback) { AdMob::onAdInspectorClosed = std::move(callback); })
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<PricingPhase>("PricingPhase")
        .addProperty("price", &PricingPhase::price)
        .addProperty("priceMicros", &PricingPhase::priceMicros)
        .addProperty("currencyCode", &PricingPhase::currencyCode)
        .addProperty("billingPeriod", &PricingPhase::billingPeriod)
        .addProperty("billingCycleCount", &PricingPhase::billingCycleCount)
        .addProperty("recurrenceMode", &PricingPhase::recurrenceMode)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<ProductOffer>("ProductOffer")
        .addProperty("offerToken", &ProductOffer::offerToken)
        .addProperty("offerId", &ProductOffer::offerId)
        .addProperty("basePlanId", &ProductOffer::basePlanId)
        .addProperty("tags", &ProductOffer::tags)
        .addProperty("pricingPhases", &ProductOffer::pricingPhases)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<ProductDetails>("ProductDetails")
        .addProperty("productId", &ProductDetails::productId)
        .addProperty("type", &ProductDetails::type)
        .addProperty("title", &ProductDetails::title)
        .addProperty("name", &ProductDetails::name)
        .addProperty("description", &ProductDetails::description)
        .addProperty("price", &ProductDetails::price)
        .addProperty("priceMicros", &ProductDetails::priceMicros)
        .addProperty("currencyCode", &ProductDetails::currencyCode)
        .addProperty("offers", &ProductDetails::offers)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<PurchaseDetails>("PurchaseDetails")
        .addProperty("orderId", &PurchaseDetails::orderId)
        .addProperty("productId", &PurchaseDetails::productId)
        .addProperty("productIds", &PurchaseDetails::productIds)
        .addProperty("productType", &PurchaseDetails::productType)
        .addProperty("purchaseToken", &PurchaseDetails::purchaseToken)
        .addProperty("purchaseTime", &PurchaseDetails::purchaseTime)
        .addProperty("state", &PurchaseDetails::state)
        .addProperty("quantity", &PurchaseDetails::quantity)
        .addProperty("acknowledged", &PurchaseDetails::acknowledged)
        .addProperty("autoRenewing", &PurchaseDetails::autoRenewing)
        .addProperty("suspended", &PurchaseDetails::suspended)
        .addProperty("restored", &PurchaseDetails::restored)
        .addProperty("packageName", &PurchaseDetails::packageName)
        .addProperty("obfuscatedAccountId", &PurchaseDetails::obfuscatedAccountId)
        .addProperty("obfuscatedProfileId", &PurchaseDetails::obfuscatedProfileId)
        .addProperty("originalJson", &PurchaseDetails::originalJson)
        .addProperty("signature", &PurchaseDetails::signature)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<InAppPurchase>("InAppPurchase")
        .addStaticFunction("initialize", &InAppPurchase::initialize)
        .addStaticFunction("isReady", &InAppPurchase::isReady)
        .addStaticFunction("queryProducts", &InAppPurchase::queryProducts)
        .addStaticFunction("hasProduct", &InAppPurchase::hasProduct)
        .addStaticFunction("getProduct", &InAppPurchase::getProduct)
        .addStaticFunction("getProducts", &InAppPurchase::getProducts)
        .addStaticFunction("purchase",
            [] (const std::string& productId) { InAppPurchase::purchase(productId); },
            [] (const std::string& productId, const std::string& offerToken) { InAppPurchase::purchase(productId, offerToken); })
        .addStaticFunction("changeSubscription",
            [] (const std::string& productId, const std::string& offerToken, const std::string& oldPurchaseToken) { InAppPurchase::changeSubscription(productId, offerToken, oldPurchaseToken); },
            [] (const std::string& productId, const std::string& offerToken, const std::string& oldPurchaseToken, SubscriptionReplacementMode mode) { InAppPurchase::changeSubscription(productId, offerToken, oldPurchaseToken, mode); })
        .addStaticFunction("acknowledgePurchase", &InAppPurchase::acknowledgePurchase)
        .addStaticFunction("consumePurchase", &InAppPurchase::consumePurchase)
        .addStaticFunction("queryPurchases", &InAppPurchase::queryPurchases)
        .addStaticFunction("restorePurchases", &InAppPurchase::restorePurchases)
        .addStaticFunction("getPurchases", &InAppPurchase::getPurchases)
        .addStaticFunction("isPurchased", &InAppPurchase::isPurchased)
        .addStaticFunction("setObfuscatedAccountId", &InAppPurchase::setObfuscatedAccountId)
        .addStaticFunction("setObfuscatedProfileId", &InAppPurchase::setObfuscatedProfileId)
        .addStaticFunction("openSubscriptionManagement",
            [] () { InAppPurchase::openSubscriptionManagement(); },
            [] (const std::string& productId) { InAppPurchase::openSubscriptionManagement(productId); })
        .addStaticFunction("showInAppMessages", &InAppPurchase::showInAppMessages)

        .addStaticProperty("onInitialized", [] () { return &InAppPurchase::onInitialized; }, [] (decltype(callbackSignature(InAppPurchase::onInitialized)) callback) { InAppPurchase::onInitialized = std::move(callback); })
        .addStaticProperty("onDisconnected", [] () { return &InAppPurchase::onDisconnected; }, [] (decltype(callbackSignature(InAppPurchase::onDisconnected)) callback) { InAppPurchase::onDisconnected = std::move(callback); })
        .addStaticProperty("onProductsQueried", [] () { return &InAppPurchase::onProductsQueried; }, [] (decltype(callbackSignature(InAppPurchase::onProductsQueried)) callback) { InAppPurchase::onProductsQueried = std::move(callback); })
        .addStaticProperty("onPurchaseUpdated", [] () { return &InAppPurchase::onPurchaseUpdated; }, [] (decltype(callbackSignature(InAppPurchase::onPurchaseUpdated)) callback) { InAppPurchase::onPurchaseUpdated = std::move(callback); })
        .addStaticProperty("onPurchaseFailed", [] () { return &InAppPurchase::onPurchaseFailed; }, [] (decltype(callbackSignature(InAppPurchase::onPurchaseFailed)) callback) { InAppPurchase::onPurchaseFailed = std::move(callback); })
        .addStaticProperty("onPurchasesQueried", [] () { return &InAppPurchase::onPurchasesQueried; }, [] (decltype(callbackSignature(InAppPurchase::onPurchasesQueried)) callback) { InAppPurchase::onPurchasesQueried = std::move(callback); })
        .addStaticProperty("onPurchaseAcknowledged", [] () { return &InAppPurchase::onPurchaseAcknowledged; }, [] (decltype(callbackSignature(InAppPurchase::onPurchaseAcknowledged)) callback) { InAppPurchase::onPurchaseAcknowledged = std::move(callback); })
        .addStaticProperty("onPurchaseConsumed", [] () { return &InAppPurchase::onPurchaseConsumed; }, [] (decltype(callbackSignature(InAppPurchase::onPurchaseConsumed)) callback) { InAppPurchase::onPurchaseConsumed = std::move(callback); })
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<WebPortal>("WebPortal")
        .addStaticFunction("getPortal", &WebPortal::getPortal)
        .addStaticFunction("initialize", &WebPortal::initialize)
        .addStaticFunction("getEnvironment", &WebPortal::getEnvironment)
        .addStaticFunction("isAvailable", &WebPortal::isAvailable)
        .addStaticFunction("requestAd", &WebPortal::requestAd)
        .addStaticFunction("gameplayStart", &WebPortal::gameplayStart)
        .addStaticFunction("gameplayStop", &WebPortal::gameplayStop)
        .addStaticFunction("loadingStart", &WebPortal::loadingStart)
        .addStaticFunction("loadingStop", &WebPortal::loadingStop)
        .addStaticFunction("happytime", &WebPortal::happytime)
        .addStaticFunction("loadData", &WebPortal::loadData)
        .addStaticFunction("saveData", &WebPortal::saveData)

        .addStaticProperty("onInitialized", [] () { return &WebPortal::onInitialized; }, [] (decltype(callbackSignature(WebPortal::onInitialized)) callback) { WebPortal::onInitialized = std::move(callback); })
        .addStaticProperty("onAdStarted", [] () { return &WebPortal::onAdStarted; }, [] (decltype(callbackSignature(WebPortal::onAdStarted)) callback) { WebPortal::onAdStarted = std::move(callback); })
        .addStaticProperty("onAdFinished", [] () { return &WebPortal::onAdFinished; }, [] (decltype(callbackSignature(WebPortal::onAdFinished)) callback) { WebPortal::onAdFinished = std::move(callback); })
        .addStaticProperty("onAdError", [] () { return &WebPortal::onAdError; }, [] (decltype(callbackSignature(WebPortal::onAdError)) callback) { WebPortal::onAdError = std::move(callback); })
        .addStaticProperty("onDataLoaded", [] () { return &WebPortal::onDataLoaded; }, [] (decltype(callbackSignature(WebPortal::onDataLoaded)) callback) { WebPortal::onDataLoaded = std::move(callback); })
        .addStaticProperty("onDataLoadFailed", [] () { return &WebPortal::onDataLoadFailed; }, [] (decltype(callbackSignature(WebPortal::onDataLoadFailed)) callback) { WebPortal::onDataLoadFailed = std::move(callback); })
        .addStaticProperty("onDataSaveFailed", [] () { return &WebPortal::onDataSaveFailed; }, [] (decltype(callbackSignature(WebPortal::onDataSaveFailed)) callback) { WebPortal::onDataSaveFailed = std::move(callback); })
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<Network>("Network")
        .addStaticProperty("ALL", [] () -> int { return Network::ALL; })
        .addStaticProperty("SERVER", [] () -> int { return Network::SERVER; })
        .addStaticFunction("host",
            [] (int port) { return Network::host((uint16_t)port); },
            [] (int port, int maxPeers) { return Network::host((uint16_t)port, maxPeers); })
        .addStaticFunction("hostOffline", &Network::hostOffline)
        .addStaticFunction("connect",
            [] (const std::string& address) { return Network::connect(address); },
            [] (const std::string& address, int port) { return Network::connect(address, (uint16_t)port); })
        .addStaticFunction("close", &Network::close)
        .addStaticFunction("disconnect", &Network::disconnect)
        .addStaticProperty("state", &Network::getState)
        .addStaticFunction("isServer", &Network::isServer)
        .addStaticFunction("isConnected", &Network::isConnected)
        .addStaticProperty("id", &Network::getId)
        .addStaticFunction("getPeers", &Network::getPeers)
        .addStaticFunction("getPing",
            [] () { return Network::getPing(); },
            [] (int peer) { return Network::getPing(peer); })
        .addStaticFunction("setVersion", &Network::setVersion)
        .addStaticFunction("setSimulation", &Network::setSimulation)
        .addStaticFunction("unregisterRpc", &Network::unregisterRpc)
        .addStaticFunction("spawn",
            [] (const std::string& bundle, Scene* scene) { return Network::spawn(bundle, scene); },
            [] (const std::string& bundle, Scene* scene, int owner) { return Network::spawn(bundle, scene, owner); })
        .addStaticFunction("getOwner", &Network::getOwner)
        .addStaticFunction("isOwner", &Network::isOwner)

        .addStaticProperty("onPeerConnected", [] () { return &Network::onPeerConnected; }, [] (decltype(callbackSignature(Network::onPeerConnected)) callback) { Network::onPeerConnected = std::move(callback); })
        .addStaticProperty("onPeerDisconnected", [] () { return &Network::onPeerDisconnected; }, [] (decltype(callbackSignature(Network::onPeerDisconnected)) callback) { Network::onPeerDisconnected = std::move(callback); })
        .addStaticProperty("onConnected", [] () { return &Network::onConnected; }, [] (decltype(callbackSignature(Network::onConnected)) callback) { Network::onConnected = std::move(callback); })
        .addStaticProperty("onConnectionFailed", [] () { return &Network::onConnectionFailed; }, [] (decltype(callbackSignature(Network::onConnectionFailed)) callback) { Network::onConnectionFailed = std::move(callback); })
        .addStaticProperty("onDisconnected", [] () { return &Network::onDisconnected; }, [] (decltype(callbackSignature(Network::onDisconnected)) callback) { Network::onDisconnected = std::move(callback); })
        .endClass();

    bindCoreNativeCustom(registry);
}

} // namespace doriax::NativeBinding
