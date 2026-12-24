#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "GeckFnvx.h"
#include "GeckFnvxPure.h"
#include "fusionpapyrus/Providers.h"

#include "fusionframework/CoSave.h"
#include "fusionframework/Hooks.h"
#include "fusionui/fo4/MenuRefs.h"

#include <mutex>
#include <optional>
#include <unordered_set>

// Fusion:Geck natives for GECK commands the porting tool could not lower to Fallout 4 calls. Bound
// non-tasklet: they run on the main thread.
namespace fusionpapyrus::geck::fnvx {
namespace {
using Global = std::monostate;

// ---- Terminals --------------------------------------------------------------------------------------------------

// The terminal's own back button: TerminalMenu::ProcessMessage takes a "[BackLevel]" user event as a Cancel release,
// which goes up one menu level, or closes the terminal at the top level, as GECK ForceTerminalBack does.
void ForceTerminalBack(Global)
{
    static const RE::BSFixedString menu{ "TerminalMenu" };
    if (!fusionui::fo4::menurefs::IsOpen(menu)) return;
    RE::BSUIMessageData::SendUIStringMessage(menu, RE::UI_MESSAGE_TYPE::kUserEvent, "[BackLevel]");
}

// ---- Menus ------------------------------------------------------------------------------------------------------

// Fallout 4's own ShowRepairMenu command is empty (no item condition); the condition mod (B21_CND) supplies the menu.
void ShowRepairMenu(Global, RE::Actor* repairer)
{
    const auto* table = providers::Find<FusionPapyrus_Condition>(providers::kCondition);
    if (FUSIONPAPYRUS_PROVIDER_HAS(table, showRepairMenu) && table->showRepairMenu) table->showRepairMenu(repairer);
    else spdlog::info("Fusion:Geck: ShowRepairMenu without a condition provider does nothing (Fallout 4 has no item condition)");
}

void CloseAllMenus(Global)
{
    auto* ui = RE::UI::GetSingleton();
    if (!ui) return;
    using CloseAllMenus_t = void (*)(RE::UI*);
    static REL::Relocation<CloseAllMenus_t> closeAllMenus{ ids::UICloseAllMenus };
    closeAllMenus(ui);
}

// ---- Actors -----------------------------------------------------------------------------------------------------

RE::TESObjectREFR* GetPackageTarget(Global, RE::Actor* actor)
{
    if (!actor) return nullptr;
    using GetCurrentPackageTarget_t = RE::ObjectRefHandle* (*)(RE::Actor*, RE::ObjectRefHandle*);
    static REL::Relocation<GetCurrentPackageTarget_t> getTarget{ ids::ActorGetCurrentPackageTarget };
    RE::ObjectRefHandle handle;
    getTarget(actor, &handle);
    return handle.get().get();
}

// Rads per second from the radiation sources on the actor (rad zones, water, storms): what the Geiger counter clicks
// for. Magnitudes are after the actor's radiation resistance.
float GetRadiationLevel(Global, RE::Actor* actor)
{
    auto* list = actor ? actor->GetActiveEffectList() : nullptr;
    const auto* rads = RE::ActorValue::GetSingleton() ? RE::ActorValue::GetSingleton()->rads : nullptr;
    if (!list || !rads) return 0.0F;
    using Archetype = RE::EffectArchetypes::ArchetypeID;
    using SettingFlag = RE::EffectSetting::EffectSettingData::Flag;
    constexpr std::int32_t kConstantEffect = 0;
    float level = 0.0F;
    for (const auto& active : list->data) {
        const auto* setting = active && active->effect ? active->effect->effectSetting : nullptr;
        if (!setting) continue;
        const auto& data = setting->data;
        const auto archetype = data.archetype.get();
        const pure::RadEffect effect{
            archetype == Archetype::kValueModifier || archetype == Archetype::kPeakValueModifier,
            data.primaryAV == rads,
            data.flags.all(SettingFlag::kDetrimental),
            active->flags.all(RE::ActiveEffect::Flags::kInactive),
            active->duration > 0.0F || data.flags.all(SettingFlag::kNoDuration) || data.castingType.underlying() == kConstantEffect,
            active->magnitude
        };
        if (pure::IsRadExposure(effect)) level += effect.magnitude;
    }
    return level;
}

// ---- Subtitles --------------------------------------------------------------------------------------------------

std::mutex subtitleLock;
std::unordered_set<RE::TESFormID> alwaysSubtitled;

void AlwaysShowActorSubtitles(Global, RE::Actor* actor, bool always)
{
    if (!actor) return;
    const std::scoped_lock guard(subtitleLock);
    if (always) alwaysSubtitled.insert(actor->GetFormID());
    else alwaysSubtitled.erase(actor->GetFormID());
}

// Void on OG, bool on AE: the detour hands back whatever the original left in al.
using ShowSubtitle_t = bool (*)(void*, RE::TESObjectREFR*, void*, void*, bool);
ShowSubtitle_t originalShowSubtitle;

bool ShowSubtitle(void* a_manager, RE::TESObjectREFR* a_speaker, void* a_text, void* a_info, bool a_spokenToPlayer)
{
    bool always = false;
    if (a_speaker) {
        const std::scoped_lock guard(subtitleLock);
        always = alwaysSubtitled.contains(a_speaker->GetFormID());
    }
    auto* general = always ? RE::GetINISetting("bGeneralSubtitles:Interface") : nullptr;
    auto* dialogue = always ? RE::GetINISetting("bDialogueSubtitles:Interface") : nullptr;
    if (!general || !dialogue) return originalShowSubtitle(a_manager, a_speaker, a_text, a_info, a_spokenToPlayer);
    // ShowSubtitle reads these two player settings and nothing else to decide; the player's choice is put back after.
    const bool wasGeneral = general->GetBinary();
    const bool wasDialogue = dialogue->GetBinary();
    general->SetBinary(true);
    dialogue->SetBinary(true);
    const bool result = originalShowSubtitle(a_manager, a_speaker, a_text, a_info, a_spokenToPlayer);
    general->SetBinary(wasGeneral);
    dialogue->SetBinary(wasDialogue);
    return result;
}

// GECK: "cleared every game load".
void Revert()
{
    const std::scoped_lock guard(subtitleLock);
    alwaysSubtitled.clear();
}

// ---- Forms and the crosshair ------------------------------------------------------------------------------------

bool GetIsFormType(Global, RE::TESObjectREFR* ref, RE::BSFixedString type)
{
    const auto* base = ref ? ref->GetObjectReference() : nullptr;
    const char* signature = base ? base->GetFormTypeString() : nullptr;
    return signature && type.c_str() && pure::SameFormType(signature, type.c_str());
}

constexpr float kReticleReach = 16384.0F;

constexpr std::uint64_t Layer(RE::COL_LAYER a_layer) { return 1ULL << std::to_underlying(a_layer); }

// The reference under the crosshair: a ray from the camera along its view, as PlaceAtReticle casts it, but hitting
// actors and items too. The player's own body (third person) is stepped through.
RE::TESObjectREFR* ObjectUnderReticle(Global, std::int32_t, float maxDistance)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* camera = RE::Main::WorldRootCamera();
    auto* cell = player ? player->parentCell : nullptr;
    if (!camera || !cell || !cell->GetbhkWorld()) return nullptr;
    const auto& forward = camera->world.rotate.entry[0];
    const float reach = maxDistance > 0.0F ? maxDistance : kReticleReach;
    auto start = camera->world.translate;
    const RE::NiPoint3 end{ start.x + forward.x * reach, start.y + forward.y * reach, start.z + forward.z * reach };
    constexpr std::uint64_t layers = Layer(RE::COL_LAYER::kStatic) | Layer(RE::COL_LAYER::kAnimStatic) | Layer(RE::COL_LAYER::kClutter) |
                                     Layer(RE::COL_LAYER::kWeapon) | Layer(RE::COL_LAYER::kBiped) | Layer(RE::COL_LAYER::kTrees) |
                                     Layer(RE::COL_LAYER::kProps) | Layer(RE::COL_LAYER::kTerrain) | Layer(RE::COL_LAYER::kGround) |
                                     Layer(RE::COL_LAYER::kDebrisLarge) | Layer(RE::COL_LAYER::kClutterLarge) |
                                     Layer(RE::COL_LAYER::kDeadBip) | Layer(RE::COL_LAYER::kBipedNoCC);
    for (int attempt = 0; attempt < 4; ++attempt) {
        RE::bhkPickData pick;
        pick.SetStartEnd(start, end);
        pick.allowFailedPicks = false;
        pick.customCollideLayers = layers;
        (void)cell->Pick(pick);
        const float rayLength = pick.castQuery.m_ray.m_direction.w;
        if (pick.pickFailed || !pick.result.hitResult.val() || !(rayLength > 0.0F)) return nullptr;
        auto* hit = RE::TESObjectREFR::FindReferenceFor3D(pick.GetNiAVObject());
        if (hit != player) return hit;
        const float fraction = pick.result.fraction.val() / rayLength;
        if (!(fraction >= 0.0F && fraction < 1.0F)) return nullptr;
        // A unit past the player's body part, so the next cast does not hit it again.
        start = { start.x + (end.x - start.x) * fraction + forward.x, start.y + (end.y - start.y) * fraction + forward.y,
                  start.z + (end.z - start.z) * fraction + forward.z };
    }
    return nullptr;
}

// ---- Misc stats and flames ----------------------------------------------------------------------------------------

std::optional<std::int32_t> QueryStat(const RE::BSFixedString& a_stat)
{
    using QueryStat_t = bool (*)(const RE::BSFixedString&, std::int32_t&);
    static REL::Relocation<QueryStat_t> queryStat{ ids::MiscStatQueryStat };
    std::int32_t value{};
    if (!queryStat(a_stat, value)) return std::nullopt;
    return value;
}

// Fallout 4's stat by that name: its own, or the FNV stat OnGameDataReady added (pure::kFnvMiscStats).
std::int32_t GetPCMiscStat(Global, RE::BSFixedString stat)
{
    return QueryStat(stat).value_or(0);
}

// Fallout 4 keeps the GECK's HasFlames condition function: the reference's 3D has addon (flame) nodes.
bool HasFlames(Global, RE::TESObjectREFR* ref)
{
    return EvalCondition(ref, "HasFlames") != 0.0F;
}

void AddFnvMiscStats()
{
    constexpr std::int32_t kGeneral = 0;  // MiscStatManager::MISC_STAT_TYPE
    using AddStat_t = bool (*)(std::int32_t, const RE::BSFixedString&, const char*, std::int32_t, bool);
    static REL::Relocation<AddStat_t> addStat{ ids::MiscStatAddStat };
    std::size_t added = 0;
    for (const auto name : pure::kFnvMiscStats) {
        const RE::BSFixedString id{ name };
        if (!QueryStat(id) && addStat(kGeneral, id, name.data(), 0, false)) ++added;
    }
    spdlog::info("Fusion:Geck: {} of {} FNV misc stats added to Fallout 4's stat manager (the rest it has)", added, std::size(pure::kFnvMiscStats));
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "ForceTerminalBack", ForceTerminalBack, false, false);
    vm.BindNativeMethod(kScript, "ShowRepairMenu", ShowRepairMenu, false, false);
    vm.BindNativeMethod(kScript, "con_CloseAllMenus", CloseAllMenus, false, false);
    vm.BindNativeMethod(kScript, "GetPackageTarget", GetPackageTarget, false, false);
    vm.BindNativeMethod(kScript, "GetRadiationLevel", GetRadiationLevel, false, false);
    vm.BindNativeMethod(kScript, "AlwaysShowActorSubtitles", AlwaysShowActorSubtitles, false, false);
    vm.BindNativeMethod(kScript, "GetIsFormType", GetIsFormType, false, false);
    vm.BindNativeMethod(kScript, "ObjectUnderReticle", ObjectUnderReticle, false, false);
    vm.BindNativeMethod(kScript, "GetPCMiscStat", GetPCMiscStat, false, false);
    vm.BindNativeMethod(kScript, "HasFlames", HasFlames, false, false);
    spdlog::info("Fusion:Geck more natives bound");
    return true;
}
}

void OnGameDataReady()
{
    static bool installed = false;
    if (std::exchange(installed, true)) return;
    AddFnvMiscStats();
    if (!fusionframework::hooks::Install({ RE::ID::SubtitleManager::ShowSubtitle, reinterpret_cast<void*>(&ShowSubtitle),
                                             reinterpret_cast<void**>(&originalShowSubtitle) },
            "Fusion:Geck AlwaysShowActorSubtitles")) {
        spdlog::error("Fusion:Geck AlwaysShowActorSubtitles hook unavailable; those actors follow the subtitle settings");
    }
}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("Papyrus registration failed; Fusion:Geck more natives unavailable");
    fusionframework::cosave::Add({ nullptr, nullptr, Revert });
}
}
