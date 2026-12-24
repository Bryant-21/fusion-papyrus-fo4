#pragma once

namespace fusionpapyrus::jip {
inline constexpr auto kScript = "Fusion:JIP";
// Aux variables and ref-map arrays are saved through Fusion:Store's 'STOR' record; JIP adds no co-save record.
bool Register(RE::BSScript::IVirtualMachine* a_vm);

// src/JIPWorld.cpp: references, raycasts, projectiles, quest objectives and engine state; bound by Register.
namespace world {
bool Register(RE::BSScript::IVirtualMachine* a_vm);
}
}
