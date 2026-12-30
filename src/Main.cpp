#include "pch.h"

#include "Debug.h"
#include "EditorIdCache.h"
#include "FO76.h"
#include "Geck.h"
#include "GameModeClock.h"
#include "GeckAI.h"
#include "GeckFnvx.h"
#include "GeckGaps.h"
#include "GeckOblivion.h"
#include "GeckGreet.h"
#include "GeckWorld.h"
// string-array: begin
#include "Array.h"
#include "Strings.h"
// string-array: end
// --- NVSE section ---
#include "NVSE.h"
#include "fusionframework/CoSave.h"
#include "fusionframework/Log.h"
// --- end NVSE section ---
#include "Serialization.h"
// ---- Fusion:Store / Fusion:Json ----
#include "JsonPapyrus.h"
#include "StorePapyrus.h"
// ---- end Fusion:Store / Fusion:Json ----
// gameplay: Fusion:Items / Fusion:Weapons / Fusion:Actors
#include "Actor.h"
#include "Item.h"
#include "Weapon.h"
// end gameplay
// ---- JohnnyGuitar / SUP ----
#include "JohnnyGuitar.h"
#include "SUP.h"
// ---- end JohnnyGuitar / SUP ----
// ---- Fusion:Skyrim ----
#include "Skyrim.h"
// ---- end Fusion:Skyrim ----
// ---- Fusion:SKSE ----
#include "SKSE.h"
// ---- end Fusion:SKSE ----
// ---- Fusion:Starfield ----
#include "Starfield.h"
#include "StarfieldSystems.h"
// ---- end Fusion:Starfield ----
// migrate: Fusion:Form / Fusion:UI, FO76 providers
#include "FO76Providers.h"
#include "Migrated.h"
// end migrate
// ---- FNV menu tiles (FusionHUD MenuXml provider) ----
#include "JIPUI.h"
#include "JIPRefMarkers.h"
#include "NVSEUI.h"
// ---- end FNV menu tiles ----
#include "Settings.h"
#include "fusionframework/Translations.h"
#include "fixes/ArrayLimit.h"
#include "fixes/ObjectQueues.h"
#include "fixes/PapyrusBufferedReads.h"
#include "fixes/PapyrusStackDumpLimit.h"
#include "fixes/VmLocks.h"
// --- JIP section ---
#include "JIP.h"
#include "JIPRender.h"  // render / sound / weather
#include "JIPNif.h"
#include "JIPRadio.h"
#include "kNVSE.h"
#include "hNVSE.h"
// --- end JIP section ---
#include "LaneD.h"
#include "LaneF.h"
#include "LaneAM.h"
#include "Titans.h"
#include "TriggerLeave.h"
#include "JIPGunWobble.h"
#include "JIPForms.h"
// ---- NVSE / JIP event handlers ----
#include "JIPEvents.h"
#include "JohnnyGuitarEvents.h"
#include "NVSEEvents.h"
#include "NVSEShowOff.h"
#include "Anh.h"
#include "JIPGameData.h"
// ---- end NVSE / JIP event handlers ----

static_assert(COMMONLIB_RUNTIMECOUNT == 3);
extern "C" F4SE::PluginVersionData F4SEPlugin_Version;

namespace {
// Before Main::StartUp starts the VM threads, as FusionFramework installed them.
void InstallEngineFixes()
{
    const auto s = fusionpapyrus::settings::Read(fusionpapyrus::settings::Toml().Load());
    fusionpapyrus::fixes::bufferedreads::Install(s.papyrusBufferedReads);
    fusionpapyrus::fixes::stackdump::Install(s.papyrusStackDumpLimit, s.papyrusStackDumpIntervalSeconds);
    fusionpapyrus::fixes::vmlocks::Install(s.lockProfiler, s.lockProfilerIntervalSeconds, s.spinLockPauseFirst);
}

void OnMessage(F4SE::MessagingInterface::Message* a_message)
{
    if (a_message->type == F4SE::MessagingInterface::kPostLoad) fusionpapyrus::settingspage::Register();
    if (a_message->type == F4SE::MessagingInterface::kPostLoad)
        fusionpapyrus::fixes::arraylimit::Install(fusionpapyrus::settings::Read(fusionpapyrus::settings::Toml().Load()).raiseArrayLimit);
    if (a_message->type == F4SE::MessagingInterface::kPostLoad) fusionpapyrus::starfield::systems::Connect();
    if (a_message->type == F4SE::MessagingInterface::kPostLoad) fusionpapyrus::skyrim::cart::Connect();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionframework::translations::Load("FusionPapyrus");
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::fixes::vmlocks::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady && a_message->data)
        fusionpapyrus::fixes::objectqueues::OnGameDataReady(fusionpapyrus::settings::Read(fusionpapyrus::settings::Toml().Load()).raiseObjectChangeLimit);
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::skyrim::OnGameDataReady();
    // F4SE keeps only the first listener a plugin registers for a sender, so every module's game-data setup runs here.
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::geck::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::geck::oblivion::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::geck::gaps::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::geck::fnvx::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::geck::world::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::geck::greet::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kPostLoadGame || a_message->type == F4SE::MessagingInterface::kNewGame)
        fusionpapyrus::nvse::ReapplyFormEdits();
    if (a_message->type == F4SE::MessagingInterface::kGameDataReady) fusionpapyrus::jip::nif::OnGameDataReady();
    if (a_message->type == F4SE::MessagingInterface::kPostLoadGame || a_message->type == F4SE::MessagingInterface::kNewGame)
        fusionpapyrus::jip::radio::ReapplyStations();
    if (a_message->type == F4SE::MessagingInterface::kPostLoadGame || a_message->type == F4SE::MessagingInterface::kNewGame)
        fusionpapyrus::titans::ReapplyFormEdits();
    if (a_message->type == F4SE::MessagingInterface::kPostLoadGame) fusionpapyrus::geck::RestoreWeaponUses();
    fusionpapyrus::nvse::events::OnMessage(*a_message);
}

// F4SE disables the whole plugin when Load throws or faults, which unbinds every native (GetQuestDelay
// answered 0, so every converted quest timer re-fired at once). A failing install step is logged and skipped instead.
using Step = void (*)();
std::uint32_t g_faultCode = 0;
std::uintptr_t g_faultAddress = 0;

int RecordFault(const EXCEPTION_POINTERS* a_info)
{
    g_faultCode = a_info->ExceptionRecord->ExceptionCode;
    g_faultAddress = reinterpret_cast<std::uintptr_t>(a_info->ExceptionRecord->ExceptionAddress);
    return EXCEPTION_EXECUTE_HANDLER;
}

void CallStep(const char* a_name, Step a_step)
{
    try {
        a_step();
    } catch (const std::exception& e) {
        spdlog::critical("load step {} threw ({}); skipped", a_name, e.what());
    }
}

// No objects to unwind here: __try cannot share a function with them.
bool CallStepGuarded(const char* a_name, Step a_step)
{
    __try {
        CallStep(a_name, a_step);
        return true;
    } __except (RecordFault(GetExceptionInformation())) {
        return false;
    }
}

void RunStep(const char* a_name, Step a_step)
{
    if (CallStepGuarded(a_name, a_step)) return;
    HMODULE module = nullptr;
    ::GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(g_faultAddress), &module);
    std::array<wchar_t, MAX_PATH> path{};
    if (module) ::GetModuleFileNameW(module, path.data(), static_cast<DWORD>(path.size()));
    spdlog::critical("load step {} faulted (exception {:08X} at {}+{:X}); skipped", a_name, g_faultCode,
        module ? std::filesystem::path(path.data()).filename().string() : "?", g_faultAddress - reinterpret_cast<std::uintptr_t>(module));
}
}

// Old-gen (1.10.163) loader path: its F4SE only reads the classic Query export.
F4SE_EXPORT bool F4SEAPI F4SEPlugin_Query(const F4SE::QueryInterface* a_f4se, F4SE::PluginInfo* a_info)
{
    if (!a_f4se || !a_info || a_f4se->IsEditor()) return false;
    if (a_f4se->RuntimeVersion() != F4SE::RUNTIME_1_10_163) return false;
    a_info->infoVersion = F4SE::PluginInfo::kVersion;
    a_info->name = "FusionPapyrus";
    a_info->version = F4SEPlugin_Version.pluginVersion;
    return true;
}

F4SE_PLUGIN_LOAD(const F4SE::LoadInterface* a_f4se)
{
    F4SE::InitInfo info{};
    info.log = false;  // CommonLibF4's own logger closes the game when the Documents folder does not fit the code page
    F4SE::Init(a_f4se, info);
    fusionframework::log::Init("FusionPapyrus");
    spdlog::info("FusionPapyrus " FUSIONPAPYRUS_VERSION " loaded (runtime {:08X})", a_f4se->RuntimeVersion().pack());
    RunStep("engine fixes", InstallEngineFixes);
    RunStep("EditorID cache", fusionpapyrus::edid::Install);
    if (auto* messaging = F4SE::GetMessagingInterface(); !messaging || !messaging->RegisterListener(OnMessage))
        spdlog::error("F4SE messaging unavailable; no settings page or lock profiler VM split");

    RunStep("Fusion:FO76 blood impact", fusionpapyrus::fo76::Install);

    auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(fusionpapyrus::fo76::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:FO76 natives unavailable");
    }

    // --- NVSE section ---
    if (!papyrus || !papyrus->Register(fusionpapyrus::nvse::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:NVSE natives unavailable");
    }
    // Co-save records go through the shared dispatcher (Serialization.h): Add here, Register once at the end.
    fusionframework::cosave::Add({ fusionpapyrus::nvse::Save, fusionpapyrus::nvse::LoadRecord, fusionpapyrus::nvse::Revert });
    // --- end NVSE section ---
    RunStep("Fusion:Geck", fusionpapyrus::geck::Load);
    RunStep("Fusion:GameMode", fusionpapyrus::gamemode::Load);
    RunStep("Fusion:Geck Oblivion", fusionpapyrus::geck::oblivion::Load);
    RunStep("Fusion:Geck gaps", fusionpapyrus::geck::gaps::Load);
    RunStep("Fusion:Geck more", fusionpapyrus::geck::fnvx::Load);
    RunStep("Fusion:Geck world", fusionpapyrus::geck::world::Load);
    RunStep("Fusion:Geck greets", fusionpapyrus::geck::greet::Load);
    RunStep("trigger leave", fusionpapyrus::triggerleave::Load);
    RunStep("Fusion:Geck AI", fusionpapyrus::geck::ai::Load);
    // string-array: begin
    if (!papyrus || !papyrus->Register(fusionpapyrus::strings::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Strings natives unavailable");
    }
    if (!papyrus || !papyrus->Register(fusionpapyrus::array::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Array natives unavailable");
    }
    // string-array: end
    // ---- Fusion:Store / Fusion:Json ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::store::Register) || !papyrus->Register(fusionpapyrus::json::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Store / Fusion:Json natives unavailable");
    }
    fusionframework::cosave::Add(fusionpapyrus::store::CoSaveHandler());
    // ---- end Fusion:Store / Fusion:Json ----

    // gameplay: Fusion:Items / Fusion:Weapons / Fusion:Actors
    if (!papyrus || !papyrus->Register(fusionpapyrus::gameplay::items::Register) ||
        !papyrus->Register(fusionpapyrus::gameplay::weapons::Register) ||
        !papyrus->Register(fusionpapyrus::gameplay::actors::Register)) {
        spdlog::error("Papyrus registration failed; Fusion gameplay natives unavailable");
    }
    // end gameplay
    // ---- JohnnyGuitar / SUP ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::johnnyguitar::Register) || !papyrus->Register(fusionpapyrus::sup::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:JohnnyGuitar / Fusion:SUP natives unavailable");
    }
    // ---- end JohnnyGuitar / SUP ----
    // --- JIP section: aux variables / ref maps ride on Fusion:Store's record, no cosave::Add ---
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP natives unavailable");
    }
    RunStep("Fusion:JIP render / sound", fusionpapyrus::render::Install);
    if (!papyrus || !papyrus->Register(fusionpapyrus::render::RegisterJIP) || !papyrus->Register(fusionpapyrus::render::RegisterNVSE) ||
        !papyrus->Register(fusionpapyrus::render::RegisterJohnnyGuitar)) {
        spdlog::error("Papyrus registration failed; render / sound / weather natives unavailable");
    }
    // NIF block edits: session-only, replayed on 3D load; the co-save handler only clears them on load / new game
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::nif::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP NIF natives unavailable");
    }
    fusionframework::cosave::Add({ nullptr, nullptr, fusionpapyrus::jip::nif::Revert });
    // Station edits are Fusion:Store data (mod "JIP:Radio"), no cosave::Add
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::radio::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP radio natives unavailable");
    }
    // --- end JIP section ---
    // FNV-gap natives of Fusion:JIP / Fusion:NVSE / Fusion:JohnnyGuitar (src/*LaneD.cpp)
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::RegisterLaneD) || !papyrus->Register(fusionpapyrus::nvse::RegisterLaneD) ||
        !papyrus->Register(fusionpapyrus::johnnyguitar::RegisterLaneD)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP / Fusion:NVSE / Fusion:JohnnyGuitar natives (1) unavailable");
    }
    // FNV-gap natives of Fusion:JIP / Fusion:NVSE for New Vegas mods (src/*LaneF.cpp)
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::RegisterLaneF) || !papyrus->Register(fusionpapyrus::nvse::RegisterLaneF)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP / Fusion:NVSE natives (2) unavailable");
    }
    // Weapon and list natives (src/LaneAM.cpp)
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::RegisterLaneAM) || !papyrus->Register(fusionpapyrus::nvse::RegisterLaneAM)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP / Fusion:NVSE natives (3) unavailable");
    }
    // Armor / weapon / actor / form natives (src/*Titans.cpp)
    RunStep("armor, weapon and actor natives", fusionpapyrus::titans::Install);
    if (!papyrus || !papyrus->Register(fusionpapyrus::titans::RegisterJIP) || !papyrus->Register(fusionpapyrus::titans::RegisterNVSE) ||
        !papyrus->Register(fusionpapyrus::titans::RegisterJohnnyGuitar)) {
        spdlog::error("Papyrus registration failed; armor, weapon and actor natives unavailable");
    }
    // Session-only flags (JIP keeps them in the live actor), cleared on load / new game
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::gunwobble::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP ToggleNoGunWobble unavailable");
    }
    fusionframework::cosave::Add({ nullptr, nullptr, fusionpapyrus::jip::gunwobble::Revert });
    // JIP form edits (voice type, interaction, worldspace climate / image space): until the game quits, no co-save
    RunStep("Fusion:JIP form edits", fusionpapyrus::jip::forms::Install);
    if (!papyrus || !papyrus->Register(fusionpapyrus::jip::forms::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:JIP form edit natives unavailable");
    }
    if (!papyrus || !papyrus->Register(fusionpapyrus::knvse::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:kNVSE natives unavailable");
    }
    if (!papyrus || !papyrus->Register(fusionpapyrus::hnvse::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:hNVSE natives unavailable");
    }
    // ---- NVSE / JIP event handlers (session only: no co-save record) ----
    RunStep("Fusion:NVSE events", fusionpapyrus::nvse::events::Install);
    if (!papyrus || !papyrus->Register(fusionpapyrus::nvse::events::Register) || !papyrus->Register(fusionpapyrus::jip::events::Register)
        || !papyrus->Register(fusionpapyrus::johnnyguitar::events::Register) || !papyrus->Register(fusionpapyrus::nvse::showoff::Register) || !papyrus->Register(fusionpapyrus::anh::Register)
        || !papyrus->Register(fusionpapyrus::jip::gamedata::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:NVSE / Fusion:JIP event handler natives unavailable");
    }
    // ---- end NVSE / JIP event handlers ----

    // ---- Fusion:Skyrim ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::skyrim::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Skyrim natives unavailable");
    }
    fusionframework::cosave::Add({ fusionpapyrus::skyrim::Save, fusionpapyrus::skyrim::LoadRecord, fusionpapyrus::skyrim::Revert });
    // ---- end Fusion:Skyrim ----
    // ---- Fusion:SKSE ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::skse::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:SKSE natives unavailable");
    }
    fusionframework::cosave::Add({ fusionpapyrus::skse::Save, fusionpapyrus::skse::LoadRecord, fusionpapyrus::skse::Revert });
    // ---- end Fusion:SKSE ----
    // migrate: Fusion:Form / Fusion:UI, FO76 provider natives (Providers.h)
    if (!papyrus || !papyrus->Register(fusionpapyrus::fo76::RegisterProviders)) {
        spdlog::error("Papyrus registration failed; Fusion:FO76 provider natives unavailable");
    }
    if (!papyrus || !papyrus->Register(fusionpapyrus::migrated::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Form / Fusion:UI natives unavailable");
    }
    // end migrate
    // ---- FNV menu tiles (FusionHUD MenuXml provider) ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::nvse::ui::Register) || !papyrus->Register(fusionpapyrus::jip::ui::Register) ||
        !papyrus->Register(fusionpapyrus::jip::refmarkers::Register)) {
        spdlog::error("Papyrus registration failed; FNV menu tile natives unavailable");
    }
    // ---- end FNV menu tiles ----
    // ---- Fusion:Starfield ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::starfield::Register) || !papyrus->Register(fusionpapyrus::starfield::systems::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Starfield natives unavailable");
    }
    fusionframework::cosave::Add({ fusionpapyrus::starfield::Save, fusionpapyrus::starfield::LoadRecord, fusionpapyrus::starfield::Revert });
    fusionframework::cosave::Add({ fusionpapyrus::starfield::systems::Save, fusionpapyrus::starfield::systems::LoadRecord,
        fusionpapyrus::starfield::systems::Revert });
    // ---- end Fusion:Starfield ----

    // Shared co-save: every namespace's cosave::Add comes before this single call (Serialization.h).
    if (!fusionpapyrus::serialization::Register()) spdlog::error("co-save unavailable; Fusion state is not saved");
    // ---- Debug (Fusion:Debug) ----
    if (!papyrus || !papyrus->Register(fusionpapyrus::debug::Register)) {
        spdlog::error("Papyrus registration failed; Fusion:Debug natives unavailable");
    }
    // ---- end Debug ----
    return true;
}
