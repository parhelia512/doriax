// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT
// Generated from ThreadClassesLua.cpp by generate_native_bindings.py.

#include "NativeBindings.h"
#include "NativeBindingBuilder.h"

#include "thread/ResourceProgress.h"
#include "thread/ThreadPoolManager.h"

namespace doriax::NativeBinding {

void registerThreadClasses(Registry& registry){
    NativeBinding::Builder(registry)
        .beginNamespace("ResourceType")
        .addVariable("Shader", ResourceType::Shader)
        .addVariable("Texture", ResourceType::Texture)
        .addVariable("Model", ResourceType::Model)
        .addVariable("Sound", ResourceType::Sound)
        .endNamespace();

    NativeBinding::Builder(registry)
        // Progress reporting, read-only on purpose
        .beginClass<ResourceBuildInfo>("ResourceBuildInfo")
        .addProperty("type", &ResourceBuildInfo::type)
        .addProperty("name", &ResourceBuildInfo::name)
        .addProperty("progress", &ResourceBuildInfo::progress)
        .addProperty("isActive", &ResourceBuildInfo::isActive)
        .addProperty("startTime", &ResourceBuildInfo::startTime)
        .endClass();

    NativeBinding::Builder(registry)
        // Progress snapshot, read-only on purpose
        .beginClass<OverallBuildProgress>("OverallBuildProgress")
        .addProperty("totalProgress", &OverallBuildProgress::totalProgress)
        .addProperty("totalBuilds", &OverallBuildProgress::totalBuilds)
        .addProperty("completedBuilds", &OverallBuildProgress::completedBuilds)
        .addProperty("currentBuildName", &OverallBuildProgress::currentBuildName)
        .addProperty("currentBuildType", &OverallBuildProgress::currentBuildType)
        .addProperty("hasActiveBuilds", &OverallBuildProgress::hasActiveBuilds)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<ResourceProgress>("ResourceProgress")
        .addStaticFunction("startBuild", &ResourceProgress::startBuild)
        .addStaticFunction("updateProgress", &ResourceProgress::updateProgress)
        .addStaticFunction("completeBuild", &ResourceProgress::completeBuild)
        .addStaticFunction("failBuild", &ResourceProgress::failBuild)
        .addStaticFunction("hasActiveBuilds", &ResourceProgress::hasActiveBuilds)
        .addStaticFunction("getOverallProgress", &ResourceProgress::getOverallProgress)
        .addStaticFunction("getActiveBuildCount", &ResourceProgress::getActiveBuildCount)
        .addStaticFunction("getAllActiveBuilds", &ResourceProgress::getAllActiveBuilds)
        .addStaticFunction("getCurrentBuild", &ResourceProgress::getCurrentBuild)
        .addStaticFunction("getResourceTypeName", &ResourceProgress::getResourceTypeName)
        .endClass();

    NativeBinding::Builder(registry)
        .beginClass<ThreadPoolManager>("ThreadPoolManager")
        .addStaticFunction("getInstance", &ThreadPoolManager::getInstance)
        .addStaticFunction("initialize", &ThreadPoolManager::initialize)
        .addStaticFunction("shutdown", &ThreadPoolManager::shutdown)
        .addFunction("getQueueSize", &ThreadPoolManager::getQueueSize)
        .endClass();
}

} // namespace doriax::NativeBinding
