#pragma once

// FNV-gap natives of Fusion:JIP / Fusion:NVSE.
namespace fusionpapyrus::jip {
// Also hooks BSAudioManager::GetSoundHandle once (StopSound).
bool RegisterLaneF(RE::BSScript::IVirtualMachine* a_vm);
}
namespace fusionpapyrus::nvse {
bool RegisterLaneF(RE::BSScript::IVirtualMachine* a_vm);
}
