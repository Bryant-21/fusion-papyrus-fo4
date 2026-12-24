#pragma once

#include <xinput.h>

namespace fusionpapyrus::jip {
// The first connected XInput pad's state; false when none is connected.
bool ReadPad(XINPUT_STATE& a_state);
// Binds the JIP gamepad / actor-physics natives of src/JIPActor2.cpp on Fusion:JIP.
void RegisterActor2(RE::BSScript::IVirtualMachine& a_vm);
// array_var of forms in Fusion:NVSE's store (JIP.cpp).
std::int32_t MakeFormsArray(const std::vector<std::uint32_t>& a_ids);
}
