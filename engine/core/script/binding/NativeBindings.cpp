// (c) Eduardo Doria and contributors
// SPDX-License-Identifier: MIT

#include "NativeBindings.h"
#include "NativeBindingBuilder.h"
#include "CoreNativeCustom.h"
#include "object/EntityHandle.h"
#include "Scene.h"

#include <algorithm>
#include <stdexcept>
#include <typeindex>

namespace doriax::NativeBinding {

void registerActionClasses(Registry&);
void registerCoreClasses(Registry&);
void registerECSClasses(Registry&);
void registerIOClasses(Registry&);
void registerMathClasses(Registry&);
void registerObjectClasses(Registry&);
void registerThreadClasses(Registry&);
void registerUtilClasses(Registry&);

namespace {

Registry& mutableRegistry() {
    static Registry registry = [] {
        Registry value;
        registerCoreClasses(value);
        registerObjectClasses(value);
        registerActionClasses(value);
        registerECSClasses(value);
        registerIOClasses(value);
        registerMathClasses(value);
        registerUtilClasses(value);
        registerThreadClasses(value);
        return value;
    }();
    return registry;
}

const void* castRecursive(const Object& object, const Class& current, std::type_index target,
                         bool writable, int* distance) {
    if (current.type == target) {
        if (writable && object.readOnly) return nullptr;
        if (distance) *distance = 0;
        return object.pointer;
    }
    if (current.base == typeid(void) || !current.upcast) return nullptr;
    const auto* base = mutableRegistry().find(current.base);
    if (!base) return nullptr;
    Object promoted = object;
    promoted.pointer = current.upcast(object.pointer);
    if (distance) ++*distance;
    return castRecursive(promoted, *base, target, writable, distance);
}

} // namespace

const Registry& registry() {
    return mutableRegistry();
}

const Class* Registry::find(std::type_index type) const {
    const auto it = std::find_if(classes.begin(), classes.end(), [type](const Class& value) {
        return value.type == type;
    });
    return it == classes.end() ? nullptr : &*it;
}

Class* Registry::find(std::type_index type) {
    const auto it = std::find_if(classes.begin(), classes.end(), [type](const Class& value) {
        return value.type == type;
    });
    return it == classes.end() ? nullptr : &*it;
}

const void* castObject(const Object& object, std::type_index type, bool writable, int* distance) {
    if (!object.pointer || (writable && object.readOnly)) return nullptr;
    if (distance) *distance = 0;
    const auto* current = registry().find(object.type);
    if (!current) return object.type == type ? object.pointer : nullptr;
    return castRecursive(object, *current, type, writable, distance);
}

Value entityReference(Scene* scene, Entity entity, const std::string&) {
    if (!scene || entity == NULL_ENTITY || !scene->isEntityCreated(entity)) return {};
    auto owner = std::make_shared<EntityHandle>(scene, entity);
    return Value{Object{typeid(EntityHandle), owner.get(), owner, false}};
}

int Function::score(const Value& self, const Arguments& args) const {
    int best = -1;
    for (const auto& overload : overloads) {
        if (!overload.score) continue;
        const int current = overload.score(self, args);
        if (current >= 0 && (best < 0 || current < best)) best = current;
    }
    return best;
}

Value Function::invoke(const Value& self, const Arguments& args) const {
    const Overload* selected = nullptr;
    int best = -1;
    for (const auto& overload : overloads) {
        if (!overload.score || !overload.call) continue;
        const int current = overload.score(self, args);
        if (current >= 0 && (best < 0 || current < best)) {
            selected = &overload;
            best = current;
        }
    }
    if (!selected) throw std::invalid_argument("no matching Doriax native overload");
    return selected->call(self, args);
}

} // namespace doriax::NativeBinding
