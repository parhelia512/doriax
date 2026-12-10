// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT
// Generated from ActionClassesLua.cpp by generate_native_bindings.py.

#include "NativeBindings.h"
#include "NativeBindingBuilder.h"

#include "action/Action.h"
#include "action/TimedAction.h"
#include "action/AlphaAction.h"
#include "action/ColorAction.h"
#include "action/PositionAction.h"
#include "action/RotationAction.h"
#include "action/ScaleAction.h"
#include "action/Animation.h"
#include "action/Particles.h"
#include "action/SpriteAnimation.h"
#include "action/Ease.h"
#include "action/keyframe/KeyframeTracks.h"
#include "action/keyframe/MorphTracks.h"
#include "action/keyframe/RotateTracks.h"
#include "action/keyframe/ScaleTracks.h"
#include "action/keyframe/TranslateTracks.h"

#include <functional>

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

void registerActionClasses(Registry& registry){
    NativeBinding::Builder(registry)
        .beginNamespace("EaseType")
        .addVariable("LINEAR", EaseType::LINEAR)
        .addVariable("STEP", EaseType::STEP)
        .addVariable("QUAD_IN", EaseType::QUAD_IN)
        .addVariable("QUAD_OUT", EaseType::QUAD_OUT)
        .addVariable("QUAD_IN_OUT", EaseType::QUAD_IN_OUT)
        .addVariable("CUBIC_IN", EaseType::CUBIC_IN)
        .addVariable("CUBIC_OUT", EaseType::CUBIC_OUT)
        .addVariable("CUBIC_IN_OUT", EaseType::CUBIC_IN_OUT)
        .addVariable("QUART_IN", EaseType::QUART_IN)
        .addVariable("QUART_OUT", EaseType::QUART_OUT)
        .addVariable("QUART_IN_OUT", EaseType::QUART_IN_OUT)
        .addVariable("QUINT_IN", EaseType::QUINT_IN)
        .addVariable("QUINT_OUT", EaseType::QUINT_OUT)
        .addVariable("QUINT_IN_OUT", EaseType::QUINT_IN_OUT)
        .addVariable("SINE_IN", EaseType::SINE_IN)
        .addVariable("SINE_OUT", EaseType::SINE_OUT)
        .addVariable("SINE_IN_OUT", EaseType::SINE_IN_OUT)
        .addVariable("EXPO_IN", EaseType::EXPO_IN)
        .addVariable("EXPO_OUT", EaseType::EXPO_OUT)
        .addVariable("EXPO_IN_OUT", EaseType::EXPO_IN_OUT)
        .addVariable("CIRC_IN", EaseType::CIRC_IN)
        .addVariable("CIRC_OUT", EaseType::CIRC_OUT)
        .addVariable("CIRC_IN_OUT", EaseType::CIRC_IN_OUT)
        .addVariable("ELASTIC_IN", EaseType::ELASTIC_IN)
        .addVariable("ELASTIC_OUT", EaseType::ELASTIC_OUT)
        .addVariable("ELASTIC_IN_OUT", EaseType::ELASTIC_IN_OUT)
        .addVariable("BACK_IN", EaseType::BACK_IN)
        .addVariable("BACK_OUT", EaseType::BACK_OUT)
        .addVariable("BACK_IN_OUT", EaseType::BACK_IN_OUT)
        .addVariable("BOUNCE_IN", EaseType::BOUNCE_IN)
        .addVariable("BOUNCE_OUT", EaseType::BOUNCE_OUT)
        .addVariable("BOUNCE_IN_OUT", EaseType::BOUNCE_IN_OUT)
        .addVariable("CUSTOM", EaseType::CUSTOM)
        .endNamespace();

    NativeBinding::Builder(registry)
        .beginNamespace("ActionState")
        .addVariable("Running", ActionState::Running)
        .addVariable("Paused", ActionState::Paused)
        .addVariable("Stopped", ActionState::Stopped)
        .endNamespace();

    NativeBinding::Builder(registry)
        .deriveClass<Action, EntityHandle>("Action")
        .addConstructor <void(Scene*), void(Scene*, Entity)> ()
        .addFunction("start", &Action::start)
        .addFunction("pause", &Action::pause)
        .addFunction("stop", &Action::stop)
        .addFunction("restart", &Action::restart)
        .addProperty("ownedTarget", &Action::getOwnedTarget, &Action::setOwnedTarget)
        .addProperty("target", (Entity(Action::*)()const)&Action::getTarget, (void(Action::*)(Entity))&Action::setTarget)
        .addFunction("setTarget",
            overload<doriax::Object*>(&Action::setTarget),
            overload<Entity>(&Action::setTarget))
        .addProperty("speed", &Action::getSpeed, &Action::setSpeed)
        .addProperty("weight", &Action::getWeight, &Action::setWeight)
        .addProperty("startOffset", &Action::getStartOffset, &Action::setStartOffset)
        .addProperty("randomStart", &Action::isRandomStart, &Action::setRandomStart)
        .addFunction("isRunning", &Action::isRunning)
        .addFunction("isStopped", &Action::isStopped)
        .addFunction("isPaused", &Action::isPaused)
        .addFunction("getTimeCount", &Action::getTimeCount)
        .addFunction("getActionComponent", &Action::getComponent<ActionComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<TimedAction, Action>("TimedAction")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setFunctionType", &TimedAction::setFunctionType)
        .addFunction("getTimedActionComponent", &TimedAction::getComponent<TimedActionComponent>)
        .addFunction("getTime", &TimedAction::getTime)
        .addFunction("getValue", &TimedAction::getValue)
        .addProperty("duration", &TimedAction::getDuration, &TimedAction::setDuration)
        .addProperty("loop", &TimedAction::isLoop, &TimedAction::setLoop)
        .addProperty("pingPong", &TimedAction::isPingPong, &TimedAction::setPingPong)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<AlphaAction, TimedAction>("AlphaAction")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setAction", &AlphaAction::setAction)
        .addFunction("getAlphaActionComponent", &AlphaAction::getComponent<AlphaActionComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<ColorAction, TimedAction>("ColorAction")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setAction",
            overload<Vector3, Vector3, float, bool>(&ColorAction::setAction),
            overload<Vector4, Vector4, float, bool>(&ColorAction::setAction))
        .addFunction("getColorActionComponent", &ColorAction::getComponent<ColorActionComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<PositionAction, TimedAction>("PositionAction")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setAction", &PositionAction::setAction)
        .addFunction("getPositionActionComponent", &PositionAction::getComponent<PositionActionComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<RotationAction, TimedAction>("RotationAction")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setAction", &RotationAction::setAction)
        .addFunction("setSpinAction", &RotationAction::setSpinAction)
        .addFunction("getRotationActionComponent", &RotationAction::getComponent<RotationActionComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<ScaleAction, TimedAction>("ScaleAction")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setAction", &ScaleAction::setAction)
        .addFunction("getScaleActionComponent", &ScaleAction::getComponent<ScaleActionComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<Particles, Action>("Particles")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("reset", &Particles::reset)
        .addProperty("rate", &Particles::getRate, &Particles::setRate)
        .addProperty("maxPerUpdate", &Particles::getMaxPerUpdate, &Particles::setMaxPerUpdate)
        .addProperty("emitter", &Particles::isEmitter, &Particles::setEmitter)
        .addProperty("loop", &Particles::isLoop, &Particles::setLoop)
        .addProperty("localSpace", &Particles::isLocalSpace, &Particles::setLocalSpace)
        .addProperty("emitterShape", &Particles::getPositionInitializerShape, &Particles::setPositionInitializerShape)
        .addFunction("setLifeInitializer",
            overload<float>(&Particles::setLifeInitializer),
            overload<float, float>(&Particles::setLifeInitializer))
        .addFunction("setPositionInitializer",
            overload<Vector3>(&Particles::setPositionInitializer),
            overload<Vector3, Vector3>(&Particles::setPositionInitializer))
        .addFunction("setSpherePositionInitializer",
            overload<float>(&Particles::setSpherePositionInitializer),
            overload<float, float>(&Particles::setSpherePositionInitializer))
        .addFunction("setHemispherePositionInitializer",
            overload<float>(&Particles::setHemispherePositionInitializer),
            overload<float, float>(&Particles::setHemispherePositionInitializer))
        .addFunction("setCirclePositionInitializer",
            overload<float>(&Particles::setCirclePositionInitializer),
            overload<float, float>(&Particles::setCirclePositionInitializer))
        .addFunction("setConePositionInitializer", &Particles::setConePositionInitializer)
        .addFunction("addBurst",
            overload<float, int>(&Particles::addBurst),
            overload<float, int, int>(&Particles::addBurst))
        .addFunction("setBursts", &Particles::setBursts)
        .addFunction("clearBursts", &Particles::clearBursts)
        .addFunction("setPositionModifier",
            overload<float, float, Vector3, Vector3>(&Particles::setPositionModifier),
            overload<float, float, Vector3, Vector3, EaseType>(&Particles::setPositionModifier),
            overload<float, float, Vector3, Vector3, Ease>(&Particles::setPositionModifier))
        .addFunction("setVelocityInitializer",
            overload<Vector3>(&Particles::setVelocityInitializer),
            overload<Vector3, Vector3>(&Particles::setVelocityInitializer))
        .addFunction("setVelocityModifier",
            overload<float, float, Vector3, Vector3>(&Particles::setVelocityModifier),
            overload<float, float, Vector3, Vector3, EaseType>(&Particles::setVelocityModifier),
            overload<float, float, Vector3, Vector3, Ease>(&Particles::setVelocityModifier))
        .addFunction("setAccelerationInitializer",
            overload<Vector3>(&Particles::setAccelerationInitializer),
            overload<Vector3, Vector3>(&Particles::setAccelerationInitializer))
        .addFunction("setAccelerationModifier",
            overload<float, float, Vector3, Vector3>(&Particles::setAccelerationModifier),
            overload<float, float, Vector3, Vector3, EaseType>(&Particles::setAccelerationModifier),
            overload<float, float, Vector3, Vector3, Ease>(&Particles::setAccelerationModifier))
        .addFunction("setColorInitializer",
            overload<Vector3>(&Particles::setColorInitializer),
            overload<Vector3, Vector3>(&Particles::setColorInitializer))
        .addFunction("setColorModifier",
            overload<float, float, Vector3, Vector3>(&Particles::setColorModifier),
            overload<float, float, Vector3, Vector3, EaseType>(&Particles::setColorModifier),
            overload<float, float, Vector3, Vector3, Ease>(&Particles::setColorModifier))
        .addFunction("addColorGradientStop", &Particles::addColorGradientStop)
        .addFunction("setColorGradient", &Particles::setColorGradient)
        .addFunction("clearColorGradient", &Particles::clearColorGradient)
        .addFunction("setColorGradientUseSRGB", &Particles::setColorGradientUseSRGB)
        .addFunction("setAlphaInitializer",
            overload<float>(&Particles::setAlphaInitializer),
            overload<float, float>(&Particles::setAlphaInitializer))
        .addFunction("setAlphaModifier",
            overload<float, float, float, float>(&Particles::setAlphaModifier),
            overload<float, float, float, float, EaseType>(&Particles::setAlphaModifier),
            overload<float, float, float, float, Ease>(&Particles::setAlphaModifier))
        .addFunction("setSizeInitializer",
            overload<float>(&Particles::setSizeInitializer),
            overload<float, float>(&Particles::setSizeInitializer))
        .addFunction("setSizeModifier",
            overload<float, float, float, float>(&Particles::setSizeModifier),
            overload<float, float, float, float, EaseType>(&Particles::setSizeModifier),
            overload<float, float, float, float, Ease>(&Particles::setSizeModifier))
        .addFunction("setSpriteIntializer",
            overload<std::vector<int>>(&Particles::setSpriteIntializer),
            overload<int, int>(&Particles::setSpriteIntializer))
        .addFunction("setSpriteModifier",
            overload<float, float, std::vector<int>>(&Particles::setSpriteModifier),
            overload<float, float, std::vector<int>, EaseType>(&Particles::setSpriteModifier),
            overload<float, float, std::vector<int>, Ease>(&Particles::setSpriteModifier))
        .addFunction("setRotationInitializer",
            overload<float>(&Particles::setRotationInitializer),
            overload<float, float>(&Particles::setRotationInitializer),
            overload<Quaternion>(&Particles::setRotationInitializer),
            overload<Quaternion, Quaternion>(&Particles::setRotationInitializer))
        .addFunction("setRotationModifier",
            overload<float, float, float, float>(&Particles::setRotationModifier),
            overload<float, float, float, float, EaseType>(&Particles::setRotationModifier),
            overload<float, float, float, float, Ease>(&Particles::setRotationModifier),
            overload<float, float, Quaternion, Quaternion>(&Particles::setRotationModifier),
            overload<float, float, Quaternion, Quaternion, EaseType>(&Particles::setRotationModifier),
            overload<float, float, Quaternion, Quaternion, Ease>(&Particles::setRotationModifier))
        .addFunction("setScaleInitializer",
            overload<float>(&Particles::setScaleInitializer),
            overload<Vector3>(&Particles::setScaleInitializer),
            overload<float, float>(&Particles::setScaleInitializer),
            overload<Vector3, Vector3>(&Particles::setScaleInitializer))
        .addFunction("setScaleModifier",
            overload<float, float, Vector3, Vector3>(&Particles::setScaleModifier),
            overload<float, float, float, float>(&Particles::setScaleModifier),
            overload<float, float, Vector3, Vector3, EaseType>(&Particles::setScaleModifier),
            overload<float, float, Vector3, Vector3, Ease>(&Particles::setScaleModifier))
        .addFunction("getParticlesComponent", &Particles::getComponent<ParticlesComponent>)
        // old misspelled name
        .addFunction("getParticlesomponent", &Particles::getComponent<ParticlesComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<SpriteAnimation, Action>("SpriteAnimation")
        .addConstructor <void (*) (Scene*), void (*) (Scene*, Entity)> ()
        .addFunction("setAnimation",
            overload<std::vector<int>, std::vector<int>, bool>(&SpriteAnimation::setAnimation),
            overload<int, int, int, bool>(&SpriteAnimation::setAnimation))
        .addFunction("getSpriteAnimationComponent", &SpriteAnimation::getComponent<SpriteAnimationComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<Animation, Action>("Animation")
        .addConstructor <void(Scene*), void(Scene*, Entity)> ()
        .addProperty("loop", &Animation::isLoop, &Animation::setLoop)
        .addProperty("ownedActions", &Animation::isOwnedActions, &Animation::setOwnedActions)
        .addProperty("blendWeight", &Animation::getBlendWeight, &Animation::setBlendWeight)
        .addProperty("defaultFadeTime", &Animation::getDefaultFadeTime, &Animation::setDefaultFadeTime)
        .addFunction("fadeIn", &Animation::fadeIn)
        .addFunction("fadeOut", &Animation::fadeOut)
        .addFunction("addActionFrame",
            overload<float, float, Entity, Entity>(&Animation::addActionFrame),
            overload<float, Entity, Entity>(&Animation::addActionFrame),
            overload<float, float, Entity>(&Animation::addActionFrame),
            overload<float, Entity>(&Animation::addActionFrame))
        .addFunction("getActionFrameSize", &Animation::getActionFrameSize)
        .addFunction("getActionFrame", &Animation::getActionFrame)
        .addFunction("setActionFrameStartTime", &Animation::setActionFrameStartTime)
        .addFunction("setActionFrameDuration", &Animation::setActionFrameDuration)
        .addFunction("setActionFrameEntity", &Animation::setActionFrameEntity)
        .addFunction("getAnimationComponent", &Animation::getComponent<AnimationComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<Ease, FunctionSubscribe<float(float)>>("Ease")
        .addConstructor <void (*) (void), void (*) (EaseType)> ()
        .addFunction("__call", &Ease::call)
        .addFunction("call", &Ease::call)
        .addFunction("add", overload<const std::string&, std::function<float(float)>>(&Ease::add))
        .addFunction("setFunction", overload<std::function<float(float)>>(&Ease::setFunction))
        .addProperty("type", &Ease::getType, &Ease::setType)
        .addFunction("getType", &Ease::getType)
        .addFunction("setType", &Ease::setType)
        .addFunction("getFunctionType", &Ease::getFunctionType)
        .addFunction("setFunctionType", &Ease::setFunctionType)
        .addStaticFunction("linear", &Ease::linear)
        .addStaticFunction("easeInQuad", &Ease::easeInQuad)
        .addStaticFunction("easeOutQuad", &Ease::easeOutQuad)
        .addStaticFunction("easeInOutQuad", &Ease::easeInOutQuad)
        .addStaticFunction("easeInCubic", &Ease::easeInCubic)
        .addStaticFunction("easeOutCubic", &Ease::easeOutCubic)
        .addStaticFunction("easeInOutCubic", &Ease::easeInOutCubic)
        .addStaticFunction("easeInQuart", &Ease::easeInQuart)
        .addStaticFunction("easeOutQuart", &Ease::easeOutQuart)
        .addStaticFunction("easeInQuint", &Ease::easeInQuint)
        .addStaticFunction("easeOutQuint", &Ease::easeOutQuint)
        .addStaticFunction("easeInOutQuint", &Ease::easeInOutQuint)
        .addStaticFunction("easeInSine", &Ease::easeInSine)
        .addStaticFunction("easeOutSine", &Ease::easeOutSine)
        .addStaticFunction("easeInOutSine", &Ease::easeInOutSine)
        .addStaticFunction("easeInExpo", &Ease::easeInExpo)
        .addStaticFunction("easeOutExpo", &Ease::easeOutExpo)
        .addStaticFunction("easeInOutExpo", &Ease::easeInOutExpo)
        .addStaticFunction("easeInCirc", &Ease::easeInCirc)
        .addStaticFunction("easeOutCirc", &Ease::easeOutCirc)
        .addStaticFunction("easeInOutCirc", &Ease::easeInOutCirc)
        .addStaticFunction("easeInElastic", &Ease::easeInElastic)
        .addStaticFunction("easeOutElastic", &Ease::easeOutElastic)
        .addStaticFunction("easeInOutElastic", &Ease::easeInOutElastic)
        .addStaticFunction("easeInBack", &Ease::easeInBack)
        .addStaticFunction("easeOutBack", &Ease::easeOutBack)
        .addStaticFunction("easeInOutBack", &Ease::easeInOutBack)
        .addStaticFunction("easeOutBounce", &Ease::easeOutBounce)
        .addStaticFunction("easeInBounce", &Ease::easeInBounce)
        .addStaticFunction("easeInOutBounce", &Ease::easeInOutBounce)

        .addStaticFunction("getFunction", &Ease::getFunction)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<KeyframeTracks, Action>("KeyframeTracks")
        .addConstructor <void(Scene*), void(Scene*, Entity)> ()
        .addFunction("setTimes", &KeyframeTracks::setTimes)
        .addFunction("setEasings", &KeyframeTracks::setEasings)
        .addFunction("setEasing", &KeyframeTracks::setEasing)
        .addProperty("loop", &KeyframeTracks::isLoop, &KeyframeTracks::setLoop)
        .addProperty("relative", &KeyframeTracks::isRelative, &KeyframeTracks::setRelative)
        .addFunction("getKeyframeTracksComponent", &KeyframeTracks::getComponent<KeyframeTracksComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<MorphTracks, KeyframeTracks>("MorphTracks")
        .addConstructor <void(Scene*), void(Scene*, Entity), void(Scene*, std::vector<float>, std::vector<std::vector<float>>)> ()
        .addFunction("setValues", &MorphTracks::setValues)
        .addFunction("getMorphTracksComponent", &MorphTracks::getComponent<MorphTracksComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<RotateTracks, KeyframeTracks>("RotateTracks")
        .addConstructor <void(Scene*), void(Scene*, Entity), void(Scene*, std::vector<float>, std::vector<Quaternion>)> ()
        .addFunction("setValues", &RotateTracks::setValues)
        .addFunction("getRotateTracksComponent", &RotateTracks::getComponent<RotateTracksComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<ScaleTracks, KeyframeTracks>("ScaleTracks")
        .addConstructor <void(Scene*), void(Scene*, Entity), void(Scene*, std::vector<float>, std::vector<Vector3>)> ()
        .addFunction("setValues", &ScaleTracks::setValues)
        .addFunction("getScaleTracksComponent", &ScaleTracks::getComponent<ScaleTracksComponent>)
        .endClass();

    NativeBinding::Builder(registry)
        .deriveClass<TranslateTracks, KeyframeTracks>("TranslateTracks")
        .addConstructor <void(Scene*), void(Scene*, Entity), void(Scene*, std::vector<float>, std::vector<Vector3>)> ()
        .addFunction("setValues", &TranslateTracks::setValues)
        .addFunction("getTranslateTracksComponent", &TranslateTracks::getComponent<TranslateTracksComponent>)
        .endClass();
}

} // namespace doriax::NativeBinding
