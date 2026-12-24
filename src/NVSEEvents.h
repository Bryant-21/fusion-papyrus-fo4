#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

// xNVSE SetEventHandler and JIP LN SetOn*EventHandler / SetGameMainLoopCallback: a session-only registry of converted
// UDF scripts, fed by Fallout 4 event sinks and hooks, each event running the UDF's Global Call().
namespace fusionpapyrus::nvse::events {
// Fusion:NVSE natives (SetEventHandler, RemoveEventHandler, GetGameLoaded, GetGameRestarted).
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// Hooks (player update, Main::OnIdle, projectile impacts), at plugin load.
void Install();
// F4SE messages: load/new game state and the event sinks at game data ready.
void OnMessage(const F4SE::MessagingInterface::Message& a_message);

// JIP's events in the shared registry.
inline constexpr std::string_view kCriticalHit = "jip:criticalhit";
inline constexpr std::string_view kDialogTopic = "jip:dialogtopic";
inline constexpr std::string_view kFastTravel = "jip:fasttravel";
inline constexpr std::string_view kLocationDiscover = "jip:locationdiscover";
inline constexpr std::string_view kNoteAdded = "jip:noteadded";
inline constexpr std::string_view kProjectileImpact = "jip:projectileimpact";
inline constexpr std::string_view kMenuOpen = "jip:menuopen";
inline constexpr std::string_view kMenuClose = "jip:menuclose";
inline constexpr std::string_view kCrippledLimb = "jip:crippledlimb";
// Followed by the DirectInput key code (pure::FnvKeyCode).
inline constexpr std::string_view kKeyDownPrefix = "jip:keydown:";
// Followed by the Fallout 4 animation graph event (pure::FnvGroupTag), lower case.
inline constexpr std::string_view kPlayGroupPrefix = "jip:playgroup:";
// Followed by the Fallout 4 animation graph event (pure::FnvAnimActionTags), lower case; filters: actor, FNV action.
inline constexpr std::string_view kAnimActionPrefix = "jip:animaction:";
// JohnnyGuitar's events.
inline constexpr std::string_view kQuestStart = "jg:queststart";
inline constexpr std::string_view kQuestStop = "jg:queststop";
inline constexpr std::string_view kRenderUpdate = "jg:renderupdate";
inline constexpr std::string_view kQuestComplete = "jg:questcomplete";
inline constexpr std::string_view kQuestFail = "jg:questfail";
// JIP's SetOnQuestStageEventHandler: filters quest, stage.
inline constexpr std::string_view kQuestStage = "jip:queststage";
// ShowOff's "ShowOff:OnDisplayObjective" (SetEventHandler): called with the quest and the objective index.
inline constexpr std::string_view kObjectiveDisplayed = "showoff:ondisplayobjective";

// Adds (a_add) or removes a_udf's a_event handler (a_modeFlag: JohnnyGuitar's render-update flags); true when the
// registry changed.
bool SetHandler(std::string_view a_event, std::string_view a_udf, bool a_add, const std::array<std::uint32_t, 3>& a_filters = {}, int a_modeFlag = 0);
bool SetMainLoopCallback(std::string_view a_udf, bool a_add, int a_callDelay, int a_modeFlag);
RE::TESObjectREFR* LastHitAttacker(const RE::TESObjectREFR* a_target);
RE::TESForm* LastHitWeapon(const RE::TESObjectREFR* a_target);
}
