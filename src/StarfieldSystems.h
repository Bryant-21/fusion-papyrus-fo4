#pragma once

// Fusion:Starfield companion/affinity natives: PauseTimer, GetPronoun, GetGravityScale here; affinity, condition
// forms, crew, ships, planets and the mission board through B21_ToTheStars (include/fusionpapyrus/ToTheStars.h).
namespace fusionpapyrus::starfield::systems {
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// At F4SE kPostLoad: looks up B21_ToTheStars' interface once.
void Connect();

// fusionframework::cosave handler: paused script timers.
inline constexpr std::uint32_t kPausedTimerRecord = 'SFPT';
void Save(const F4SE::SerializationInterface* a_intfc);
bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
void Revert();
}
