#pragma once

// Fusion:SKSE: SKSE64 Papyrus functions Fallout 4 and F4SE lack or changed.
namespace fusionpapyrus::skse {
inline constexpr auto kScript = "Fusion:SKSE";
bool Register(RE::BSScript::IVirtualMachine* a_vm);

// fusionframework::cosave handler: mod event registrations.
inline constexpr std::uint32_t kModEventRecord = 'SKME';
void Save(const F4SE::SerializationInterface* a_intfc);
bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
void Revert();
}
