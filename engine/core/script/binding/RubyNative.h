#pragma once

#include <cstdint>
#include <mruby.h>

#include "NativeBindings.h"

namespace doriax { class Scene; }

namespace doriax::RubyNative {

// Call once per VM, and call shutdown before mrb_close.
void registerBindings(mrb_state* mrb, bool allowEngineAccess = true);
void shutdown(mrb_state* mrb);

mrb_value push(mrb_state* mrb, const NativeBinding::Value& value);
NativeBinding::Value read(mrb_state* mrb, mrb_value value);

// The owner is restored by the caller after running a script entry point.
std::uintptr_t subscriptionOwner(mrb_state* mrb);
std::uintptr_t setSubscriptionOwner(mrb_state* mrb, std::uintptr_t owner);
void releaseSubscriptions(mrb_state* mrb, std::uintptr_t owner, Scene* scene = nullptr);

} // namespace doriax::RubyNative
