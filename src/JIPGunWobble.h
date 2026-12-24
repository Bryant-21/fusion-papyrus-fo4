#pragma once

// Fusion:JIP.ToggleNoGunWobble (src/JIPGunWobble.cpp): no random fire cone for flagged actors.
namespace fusionpapyrus::jip::gunwobble {
void Install();
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// Load / new game: JIP keeps the flag in the live actor only, so a loaded save starts with none.
void Revert();
}
