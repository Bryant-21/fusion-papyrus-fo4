#pragma once

// Fusion:JIP SetActorVoiceType (base form), SetInteractionDisabled, SetWorldspaceClimate and SetWorldspaceImagespace
// (src/JIPForms.cpp). Like JIP's, the edits live in the loaded forms until the game quits: no co-save record.
namespace fusionpapyrus::jip::forms {
void Install();
bool Register(RE::BSScript::IVirtualMachine* a_vm);
}
