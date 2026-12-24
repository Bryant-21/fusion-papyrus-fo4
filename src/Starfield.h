#pragma once

// Fusion:Starfield: Starfield base-script functions Fallout 4 lacks or changed.
namespace fusionpapyrus::starfield {
inline constexpr auto kScript = "Fusion:Starfield";
bool Register(RE::BSScript::IVirtualMachine* a_vm);

// fusionframework::cosave handler: actor-value event registrations, quest timers, location actor values.
inline constexpr std::uint32_t kAvEventRecord = 'SFAV';
inline constexpr std::uint32_t kQuestTimerRecord = 'SFQT';
inline constexpr std::uint32_t kLocationValueRecord = 'SFLV';
void Save(const F4SE::SerializationInterface* a_intfc);
bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
void Revert();
}
