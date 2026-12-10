#pragma once

#include "NativeBindings.h"

#include <cstdint>
#include <string>
#include <pocketpy.h>

namespace doriax::PythonNative {

// All operations use pocketpy's current VM. Clear its state before resetting it.
bool registerBindings(py_Ref module, bool inspectionOnly = false);
bool fromValue(py_OutRef out, const NativeBinding::Value& value);
bool toValue(py_Ref object, NativeBinding::Value& out);

std::string ownerTag(std::uintptr_t owner);
std::uintptr_t exchangeOwner(std::uintptr_t owner);
void removeCallbacks(std::uintptr_t owner);
void clearCallbacks();

}
