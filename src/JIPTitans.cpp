#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "JIP.h"
#include "JIPRender.h"
#include "NVSE.h"
#include "Settings.h"
#include "Store.h"
#include "Titans.h"

#include "fusionframework/Explosions.h"
#include "fusionframework/FileSize.h"
#include "fusionframework/Hooks.h"

#include <filesystem>
#include <fstream>
#include <shared_mutex>
#include <system_error>
#include <unordered_set>

// JIP LN commands New Vegas mods call on armor models, effects, actors and forms, plus the
// helpers the NVSE / JohnnyGuitar *Titans.cpp files share. Behaviour follows JIP LN's commands; the code is ours.
namespace fusionpapyrus::titans {
namespace {
using Global = std::monostate;
using S = std::string;
using nvse::pure::ArrayID;
using nvse::pure::Element;

constexpr std::string_view kStoreMod = "FNVFormData";
constexpr std::string_view kBipedListKey = "BipedModelList";
constexpr std::string_view kBaseFormKey = "BaseForm";
std::string BipedPathKey(std::int32_t a_which) { return "BipedModel" + std::to_string(a_which); }

ArrayID FormArray(const std::vector<RE::TESForm*>& a_forms)
{
    if (a_forms.empty()) return 0;
    std::scoped_lock lock(nvse::ArrayLock());
    std::vector<Element> values;
    for (auto* form : a_forms) values.emplace_back(nvse::pure::FormRef{ form->GetFormID() });
    return nvse::Arrays().FromValues(values);
}

// ---- FNVFormData catalog -----------------------------------------------------------------------------------------

std::once_flag catalogOnce;
std::unordered_map<RE::TESFormID, pure::FormData> catalog;

void LoadCatalog()
{
    auto* data = RE::TESDataHandler::GetSingleton();
    const std::filesystem::path dir{ "Data/F4SE/Plugins/FusionPapyrus/FNVFormData" };
    std::error_code ec;
    if (!data || !std::filesystem::is_directory(dir, ec)) return;
    std::vector<std::pair<std::uint32_t, std::filesystem::path>> files;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
        // path::string() throws on a name the ANSI code page cannot hold, and no loaded plugin can carry one.
        std::string plugin;
        try {
            plugin = entry.path().stem().string();
        } catch (const std::system_error&) {
            continue;
        }
        const auto* file = data->LookupModByName(plugin);
        if (file && file->compileIndex != 0xFF) files.emplace_back((file->compileIndex << 12) | file->smallFileCompileIndex, entry.path());
    }
    std::ranges::sort(files);
    for (const auto& [order, path] : files) {
        std::ifstream in(path, std::ios::binary);
        const std::string text{ std::istreambuf_iterator<char>(in), {} };
        for (const auto& [key, value] : pure::CatalogEntries(text))
            if (const auto id = data->LookupFormID(key.id & 0xFFFFFF, key.plugin)) pure::MergeFormData(catalog[id], value);
    }
    spdlog::info("Fusion: {} FNVFormData catalog entries", catalog.size());
}

// ---- Armor model edits (SetBipedModelPathAlt / SetBipedModelList), saved in Fusion:Store ------------------------

// shortcut: an addon shared by several armors changes for all of them, as JIP edits the one model; clone the addon
// per armor if a mod swaps models on armors that share one.
struct ArmorOriginal {
    std::vector<RE::TESObjectARMO::ArmorAddon> addons;
    std::array<std::string, 2> world;
};
struct AddonOriginal {
    std::array<std::string, 2> biped, firstPerson;
};
std::recursive_mutex editLock;
std::unordered_map<RE::TESFormID, ArmorOriginal> originalArmors;
std::unordered_map<RE::TESFormID, AddonOriginal> originalAddons;
std::unordered_map<RE::TESFormID, RE::TESBoundObject*> originalBases;  // reference -> its own base

void SaveArmor(RE::TESObjectARMO& a_armor)
{
    if (originalArmors.contains(a_armor.GetFormID())) return;
    ArmorOriginal original;
    for (const auto& addon : a_armor.modelArray) original.addons.push_back(addon);
    for (int i = 0; i < 2; ++i) original.world[i] = a_armor.worldModel[i].GetModel();
    originalArmors.emplace(a_armor.GetFormID(), std::move(original));
}

void SaveAddon(RE::TESObjectARMA& a_addon)
{
    if (originalAddons.contains(a_addon.GetFormID())) return;
    AddonOriginal original;
    for (int i = 0; i < 2; ++i) {
        original.biped[i] = a_addon.bipedModel[i].GetModel();
        original.firstPerson[i] = a_addon.bipedModel1stPerson[i].GetModel();
    }
    originalAddons.emplace(a_addon.GetFormID(), std::move(original));
}

}

RE::TESObjectARMA* PrimaryAddonOf(RE::TESObjectARMO& a_armor)
{
    std::vector<std::uint32_t> masks;
    for (const auto& addon : a_armor.modelArray) masks.push_back(addon.armorAddon ? addon.armorAddon->bipedModelData.bipedObjectSlots : 0);
    const int at = pure::PrimaryAddon(a_armor.bipedModelData.bipedObjectSlots, masks);
    return at < 0 ? nullptr : a_armor.modelArray[at].armorAddon;
}

namespace {

// a_path is already resolved (relative to Data\Meshes).
void ApplyBipedPath(RE::TESObjectARMO& a_armor, std::int32_t a_which, const S& a_path)
{
    std::scoped_lock guard(editLock);
    SaveArmor(a_armor);
    if (a_which >= 2) {
        a_armor.worldModel[a_which - 2].SetModel(a_path.c_str());
        return;
    }
    auto* addon = PrimaryAddonOf(a_armor);
    if (!addon) return;
    SaveAddon(*addon);
    addon->bipedModel[a_which].SetModel(a_path.c_str());
    // The porting tool gives legacy addons the <stem>_1stPerson.nif its NIF stage cuts; an addon without one keeps none.
    if (*addon->bipedModel1stPerson[a_which].GetModel()) addon->bipedModel1stPerson[a_which].SetModel(pure::FirstPersonModelPath(a_path).c_str());
}

// FNV's biped model list is the armor's extra addons: the porting tool expands it into the armor's addon list beside the
// addon holding the armor's own model, so a new list replaces every addon but that one.
void ApplyBipedList(RE::TESObjectARMO& a_armor, RE::BGSListForm* a_list)
{
    std::scoped_lock guard(editLock);
    SaveArmor(a_armor);
    auto* primary = PrimaryAddonOf(a_armor);
    std::vector<RE::TESObjectARMO::ArmorAddon> addons;
    if (a_list)
        a_list->ForEachForm([&](RE::TESForm* a_form) {
            if (auto* addon = a_form->As<RE::TESObjectARMA>(); addon && addon != primary) addons.push_back({ 0, addon });
            return RE::BSContainer::ForEachResult::kContinue;
        });
    if (primary) addons.push_back({ 0, primary });
    a_armor.modelArray.clear();
    for (const auto& addon : addons) a_armor.modelArray.push_back(addon);
}

void RestoreOriginals()
{
    std::scoped_lock guard(editLock);
    for (const auto& [id, original] : originalArmors)
        if (auto* armor = RE::TESForm::GetFormByID<RE::TESObjectARMO>(id)) {
            armor->modelArray.clear();
            for (const auto& addon : original.addons) armor->modelArray.push_back(addon);
            for (int i = 0; i < 2; ++i) armor->worldModel[i].SetModel(original.world[i].c_str());
        }
    for (const auto& [id, original] : originalAddons)
        if (auto* addon = RE::TESForm::GetFormByID<RE::TESObjectARMA>(id))
            for (int i = 0; i < 2; ++i) {
                addon->bipedModel[i].SetModel(original.biped[i].c_str());
                addon->bipedModel1stPerson[i].SetModel(original.firstPerson[i].c_str());
            }
    for (const auto& [id, base] : originalBases)
        if (auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(id)) ref->SetObjectReference(base);
    originalArmors.clear();
    originalAddons.clear();
    originalBases.clear();
}

void Reload3D(RE::TESObjectREFR* a_ref)
{
    render::OnMainThread([handle = a_ref->GetHandle()] {
        const auto ref = handle.get();
        if (!ref || ref->IsDisabled() || !ref->Get3D()) return;
        if (auto* actor = ref->As<RE::Actor>()) actor->Reset3D(false, 0, true, 0);
        else {
            ref->Disable();
            ref->Enable(false);
        }
    });
}

std::mutex refIndexLock;
pure::RefIndex refIndex;

void ApplyBaseForm(RE::TESObjectREFR& a_ref, RE::TESBoundObject& a_base)
{
    {
        std::scoped_lock guard(editLock);
        originalBases.try_emplace(a_ref.GetFormID(), a_ref.GetObjectReference());
    }
    a_ref.SetObjectReference(&a_base);
    {
        std::scoped_lock guard(refIndexLock);
        refIndex = {};
    }
    Reload3D(&a_ref);
}

// ---- Pending wearer refreshes ---------------------------------------------------------------------------------

std::mutex refreshLock;
std::unordered_set<RE::TESFormID> refreshItems;

bool Wears(RE::Actor& a_actor, const std::unordered_set<RE::TESFormID>& a_items)
{
    for (const bool firstPerson : { false, true }) {
        const auto& biped = a_actor.GetBiped(firstPerson);
        if (!biped) continue;
        for (const auto& object : biped->object)
            if (object.parent.object && a_items.contains(object.parent.object->GetFormID())) return true;
    }
    return false;
}

void RunRefresh()
{
    std::unordered_set<RE::TESFormID> items;
    {
        std::scoped_lock guard(refreshLock);
        items.swap(refreshItems);
    }
    for (auto* actor : LoadedActors())
        if (actor->Get3D() && Wears(*actor, items)) actor->Reset3D(false, 0, true, 0);
}

// ---- Descriptions (Get/SetFormDescription): TESDescription::GetDescription returns a set text ------------------

std::shared_mutex descriptionLock;
std::unordered_map<const RE::TESDescription*, S> descriptions;
using GetDescription_t = void(RE::TESDescription*, RE::BSString&, const RE::TESForm*);
GetDescription_t* originalGetDescription{};

void GetDescription(RE::TESDescription* a_this, RE::BSString& a_out, const RE::TESForm* a_form)
{
    originalGetDescription(a_this, a_out, a_form);
    std::shared_lock guard(descriptionLock);
    if (const auto it = descriptions.find(a_this); it != descriptions.end()) a_out.Set(it->second.c_str(), 0);  // 0: the whole string
}

RE::TESDescription* DescriptionOf(RE::TESForm* a_form)
{
    return a_form ? RE::fallout_cast<RE::TESDescription*>(a_form) : nullptr;
}

// ---- Explosion camera shake (Get/SetExplosionFlag 31) ----------------------------------------------------------

std::shared_mutex shakeLock;
std::unordered_set<RE::TESFormID> noShakeExplosions;
thread_local const RE::TESForm* initialisingExplosion{};
void (*originalShakeCamera)(float, const RE::NiPoint3*, float, float){};

// Around Explosion::CheckInit3D (FusionFramework explosions, order 100): it is what shakes the camera.
void BeforeInit3D(RE::Explosion* a_explosion) { initialisingExplosion = a_explosion ? a_explosion->GetObjectReference() : nullptr; }

void AfterInit3D(RE::Explosion*, bool) { initialisingExplosion = nullptr; }

void ShakeCamera(float a_strength, const RE::NiPoint3* a_position, float a_a, float a_b)
{
    if (initialisingExplosion) {
        std::shared_lock guard(shakeLock);
        if (noShakeExplosions.contains(initialisingExplosion->GetFormID())) return;
    }
    originalShakeCamera(a_strength, a_position, a_a, a_b);
}

// ---- Biped slot visibility (ToggleBipedSlotVisibility) --------------------------------------------------------

std::atomic<std::uint32_t> hiddenFnvSlots{ 0 };

void ApplySlotVisibility()
{
    const auto hidden = hiddenFnvSlots.load();
    for (auto* actor : LoadedActors())
        for (const bool firstPerson : { false, true }) {
            const auto& biped = actor->GetBiped(firstPerson);
            if (!biped) continue;
            for (int slot = 0; slot < 20; ++slot) {
                const int index = pure::Fo4BipedIndex(slot);
                if (index < 0) continue;
                if (auto* part = biped->object[index].partClone.get()) part->SetAppCulled((hidden >> slot) & 1);
            }
        }
}

RE::TESNPC* NpcOf(RE::TESForm* a_form)
{
    auto* base = BaseOf(a_form);
    return base ? base->As<RE::TESNPC>() : nullptr;
}

RE::bhkCharacterController* Controller(RE::TESObjectREFR* a_ref)
{
    auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
    auto* middle = actor && actor->currentProcess ? actor->currentProcess->middleHigh : nullptr;
    return middle ? middle->charController.get() : nullptr;
}

RE::TESContainer* ContainerOf(RE::TESForm* a_form)
{
    auto* base = BaseOf(a_form);
    return base ? RE::fallout_cast<RE::TESContainer*>(base) : nullptr;
}

// ---- Natives ----------------------------------------------------------------------------------------------------

// JIP SetBipedModelPathAlt: 0/1 male/female biped -> the armor's own addon (and its first-person model), 2/3
// male/female ground -> the armor's world model. FNV paths resolve to the converted mesh. Saved.
void SetBipedModelPathAlt(Global, RE::TESForm* a_armor, std::int32_t a_which, S a_path)
{
    auto* armor = a_armor ? a_armor->As<RE::TESObjectARMO>() : nullptr;
    if (!armor || a_which < 0 || a_which > 3) return;
    const auto path = ResolveMesh(a_path);
    ApplyBipedPath(*armor, a_which, path);
    store::Get().Set({ kStoreMod, armor->GetFormID() }, BipedPathKey(a_which), path);
    RefreshWearers(armor);
}

void SetBipedModelList(Global, RE::TESForm* a_armor, RE::BGSListForm* a_list)
{
    auto* armor = a_armor ? a_armor->As<RE::TESObjectARMO>() : nullptr;
    if (!armor) return;
    ApplyBipedList(*armor, a_list);
    store::Get().Set({ kStoreMod, armor->GetFormID() }, kBipedListKey, store::FormRef{ a_list ? a_list->GetFormID() : 0 });
    RefreshWearers(armor);
}

// JIP gravity multiplier = the character controller's gravity scale (bhkCharacterController::fGravity, 1 = normal).
void SetActorGravityMult(Global, RE::Actor* a_actor, float a_mult)
{
    if (auto* controller = Controller(a_actor)) controller->gravity = a_mult;
}

float GetFallTimeElapsed(Global, RE::Actor* a_actor)
{
    const auto* controller = Controller(a_actor);
    return controller ? controller->fallTime : 0.0f;
}

bool IsIdlePlayingEx(Global, RE::Actor* a_actor, RE::TESForm* a_idle)
{
    auto* middle = a_actor && a_actor->currentProcess ? a_actor->currentProcess->middleHigh : nullptr;
    return middle && a_idle && middle->currentIdle == a_idle;
}

S GetIdleAnimPath(Global, RE::TESForm* a_idle)
{
    auto* idle = a_idle ? a_idle->As<RE::TESIdleForm>() : nullptr;
    return idle && idle->animFileName.c_str() ? S(idle->animFileName.c_str()) : S();
}

// Rebuilds the actor's animation graph state from its current equipment and stance (the per-actor part of the
// ReloadAnimationGraphs console command), as JIP reloads the FNV actor's animation data.
void RefreshAnimData(Global, RE::Actor* a_actor)
{
    if (!a_actor) return;
    render::OnMainThread([handle = a_actor->GetHandle()] {
        const auto ref = handle.get();
        auto* actor = ref ? ref->As<RE::Actor>() : nullptr;
        if (!actor || !actor->Get3D()) return;
        static REL::Relocation<void (*)(RE::Actor*, bool)> initialize{ RE::ID::BGSAnimationSystemUtils::InitializeActorInstant };
        initialize(actor, true);
    });
}

std::int32_t GetActorProcessingLevel(Global, RE::Actor* a_actor)
{
    return a_actor && a_actor->currentProcess ? a_actor->currentProcess->processLevel : -1;
}

// The FNV material type of the surface the actor stands on (bhkCharacterController::supportMaterial, the havok
// material id of BGSMaterialType; +0x41C on OG and AE, read by SetSupportMaterial on both), -1 in the air.
std::int32_t GetGroundMaterial(Global, RE::Actor* a_actor)
{
    const auto* controller = Controller(a_actor);
    if (!controller || !controller->supportMaterial) return -1;
    static const auto types = [] {
        std::unordered_map<std::uint32_t, RE::BGSMaterialType*> out;
        if (auto* data = RE::TESDataHandler::GetSingleton())
            for (auto* type : data->GetFormArray<RE::BGSMaterialType>())
                if (type) out.emplace(type->materialID, type);
        return out;
    }();
    const auto it = types.find(controller->supportMaterial);
    for (auto* type = it == types.end() ? nullptr : it->second; type; type = type->parentType)
        if (const int fnv = pure::FnvMaterial(type->materialName.c_str() ? type->materialName.c_str() : ""); fnv >= 0) return fnv;
    return 0;
}

std::int32_t GetCreatureType(Global, RE::TESForm* a_actor)
{
    return CreatureTypeOf(a_actor);
}

std::int32_t GetNumEffects(Global, RE::TESForm* a_item)
{
    auto* item = a_item ? RE::fallout_cast<RE::MagicItem*>(a_item) : nullptr;
    return item ? static_cast<std::int32_t>(item->listOfEffects.size()) : 0;
}

RE::TESForm* GetNthEffectBase(Global, RE::TESForm* a_item, std::int32_t a_index)
{
    auto* item = a_item ? RE::fallout_cast<RE::MagicItem*>(a_item) : nullptr;
    if (!item || a_index < 0 || static_cast<std::uint32_t>(a_index) >= item->listOfEffects.size()) return nullptr;
    const auto* effect = item->listOfEffects[a_index];
    return effect ? effect->effectSetting : nullptr;
}

// The object effect (enchantment) of an armor or weapon; equipped items apply the new one when next equipped.
void SetObjectEffect(Global, RE::TESForm* a_item, RE::TESForm* a_enchantment)
{
    auto* item = BaseOf(a_item);
    auto* enchantable = item ? RE::fallout_cast<RE::TESEnchantableForm*>(item) : nullptr;
    auto* enchantment = a_enchantment ? a_enchantment->As<RE::EnchantmentItem>() : nullptr;
    if (enchantable && (enchantment || !a_enchantment)) enchantable->formEnchanting = enchantment;
}

S GetFormDescription(Global, RE::TESForm* a_form)
{
    auto* description = DescriptionOf(a_form);
    if (!description) return {};
    {
        std::shared_lock guard(descriptionLock);
        if (const auto it = descriptions.find(description); it != descriptions.end()) return it->second;
    }
    RE::BSString text;
    description->GetDescription(text, a_form);
    return S(text.c_str() ? text.c_str() : "");
}

// Runtime only, as JIP: Message.Show and every other description reader get the new text until the game exits.
void SetFormDescription(Global, RE::TESForm* a_form, S a_text)
{
    if (auto* description = DescriptionOf(a_form)) {
        std::unique_lock guard(descriptionLock);
        descriptions[description] = std::move(a_text);
    }
}

// The quest's GameMode block runs on timer 0 every GetQuestDelay seconds, so "a_elapsed seconds of the delay have passed" restarts that timer with what is left.
void SetDelayElapsed(Global, RE::TESQuest* a_quest, float a_elapsed)
{
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!a_quest || !vm) return;
    const float delay = geck::QuestDelay(a_quest, a_quest->data.questDelayTime > 0.0f ? a_quest->data.questDelayTime : 5.0f);
    const float remaining = std::max(delay - a_elapsed, 0.0f);
    auto* impl = static_cast<RE::BSScript::Internal::VirtualMachine*>(vm.get());
    const auto handle = impl->GetObjectHandlePolicy().GetHandleForObject(static_cast<std::uint32_t>(a_quest->GetFormType()), a_quest);
    std::vector<RE::BSFixedString> scripts;
    {
        RE::BSAutoLock lock(impl->attachedScriptsLock);
        if (const auto it = impl->attachedScripts.find(handle); it != impl->attachedScripts.end())
            for (const auto& script : it->second)
                if (const auto* type = script ? script->GetTypeInfo() : nullptr) scripts.emplace_back(type->GetName());
    }
    for (const auto& script : scripts) {
        const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<RE::BSScript::Variable>&)> arguments{ [remaining](auto& out) {
            RE::BSScrapArray<RE::BSScript::Variable> values{ 2u };
            values[0] = remaining;
            values[1] = 0;
            out = std::move(values);
            return true;
        } };
        vm->DispatchMethodCall(handle, script, "StartTimer", arguments, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    }
}

// Saved like JIP's (the change sticks across loads): Fusion:Store "BaseForm" on the reference.
void SetBaseForm(Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_base)
{
    auto* base = a_base ? a_base->As<RE::TESBoundObject>() : nullptr;
    if (!a_ref || !base || a_ref->As<RE::Actor>()) return;
    ApplyBaseForm(*a_ref, *base);
    store::Get().Set({ kStoreMod, a_ref->GetFormID() }, kBaseFormKey, store::FormRef{ base->GetFormID() });
}

// Value 1 of the perk's entry: the entry point's one-value or first of two values.
void SetNthPerkEntryValue1(Global, RE::BGSPerk* a_perk, std::int32_t a_index, float a_value)
{
    if (!a_perk || a_index < 0 || static_cast<std::uint32_t>(a_index) >= a_perk->perkEntries.size()) return;
    auto* entry = a_perk->perkEntries[a_index];
    static REL::Relocation<void*> perkEntry{ RE::RTTI::BGSPerkEntry }, entryPoint{ RE::RTTI::BGSEntryPointPerkEntry };
    if (!entry || !RE::RTDynamicCast(entry, 0, perkEntry.get(), entryPoint.get(), false)) return;
    // BGSEntryPointPerkEntry +0x18 pFunctionData; One/TwoValue keep value 1 at +0x18.
    auto* function = *reinterpret_cast<std::byte**>(reinterpret_cast<std::byte*>(entry) + 0x18);
    static REL::Relocation<void*> base{ RE::RTTI::BGSEntryPointFunctionData }, one{ RE::RTTI::BGSEntryPointFunctionDataOneValue },
        two{ RE::RTTI::BGSEntryPointFunctionDataTwoValue };
    if (function && (RE::RTDynamicCast(function, 0, base.get(), one.get(), false) || RE::RTDynamicCast(function, 0, base.get(), two.get(), false)))
        *reinterpret_cast<float*>(function + 0x18) = a_value;
}

// FNV armor sounds (an audio template's) play as Fallout 4 armor-addon footstep sets: the armor's addons take the
// template's footstep set (the template's own addon, or its first addon with one); None restores none.
void SetArmorAudioTemplate(Global, RE::TESForm* a_armor, RE::TESForm* a_template)
{
    auto* armor = a_armor ? a_armor->As<RE::TESObjectARMO>() : nullptr;
    auto* source = a_template ? a_template->As<RE::TESObjectARMO>() : nullptr;
    if (!armor) return;
    RE::BGSFootstepSet* footsteps = nullptr;
    if (source)
        for (const auto& addon : source->modelArray)
            if (addon.armorAddon && addon.armorAddon->footstepSet) {
                footsteps = addon.armorAddon->footstepSet;
                break;
            }
    for (const auto& addon : armor->modelArray)
        if (addon.armorAddon) addon.armorAddon->footstepSet = footsteps;
}

void SetPickupPutdownSound(RE::TESForm* a_form, RE::TESForm* a_sound, bool a_pickup)
{
    auto* base = BaseOf(a_form);
    auto* sounds = base ? RE::fallout_cast<RE::BGSPickupPutdownSounds*>(base) : nullptr;
    auto* sound = a_sound ? a_sound->As<RE::BGSSoundDescriptorForm>() : nullptr;
    if (!sounds || (a_sound && !sound)) return;
    (a_pickup ? sounds->pickupSound : sounds->putdownSound) = sound;
}

// Every reference of the base form in memory (loaded cells and persistent references); aiCellOnly nonzero keeps
// those in the player's cell.
ArrayID GetFormRefs(Global, RE::TESForm* a_base, std::int32_t a_cellOnly)
{
    if (!a_base) return 0;
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* cell = player ? player->GetParentCell() : nullptr;
    std::vector<RE::TESForm*> refs;
    const auto keep = [&](RE::TESObjectREFR* ref) { return ref && ref->GetObjectReference() == a_base && !ref->IsDeleted(); };
    if (a_cellOnly) {
        if (!cell) return FormArray(refs);
        cell->ForEachReference([&](RE::TESObjectREFR* ref) {
            if (keep(ref) && ref->GetParentCell() == cell) refs.push_back(ref);
            return RE::BSContainer::ForEachResult::kContinue;
        });
        return FormArray(refs);
    }
    std::vector<std::uint32_t> ids;
    {
        std::scoped_lock indexGuard(refIndexLock);
        const auto& [map, lock] = RE::TESForm::GetAllForms();
        RE::BSAutoReadLock guard(lock.get());
        if (!map) return 0;
        const auto now = pure::RefIndex::Clock::now();
        if (!refIndex.Fresh(map->size(), now)) {
            refIndex = { {}, map->size(), now };
            for (const auto& [id, form] : *map) {
                auto* ref = form ? form->As<RE::TESObjectREFR>() : nullptr;
                if (const auto* base = ref ? ref->GetObjectReference() : nullptr) refIndex.refsOf[base->GetFormID()].push_back(id);
            }
        }
        if (const auto found = refIndex.refsOf.find(a_base->GetFormID()); found != refIndex.refsOf.end()) ids = found->second;
    }
    for (const auto id : ids)
        if (auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(id); keep(ref)) refs.push_back(ref);
    return FormArray(refs);
}

std::int32_t GetExplosionFlag(Global, RE::TESForm* a_explosion, std::int32_t a_flag)
{
    auto* explosion = a_explosion ? a_explosion->As<RE::BGSExplosion>() : nullptr;
    if (!explosion) return 0;
    if (a_flag == pure::kExplosionShakeFlag) {
        std::shared_lock guard(shakeLock);
        return noShakeExplosions.contains(explosion->GetFormID()) ? 0 : 1;
    }
    return pure::IsExplosionDataFlag(a_flag) ? (explosion->data.flags >> a_flag) & 1 : 0;
}

void SetExplosionFlag(Global, RE::TESForm* a_explosion, std::int32_t a_flag, std::int32_t a_value)
{
    auto* explosion = a_explosion ? a_explosion->As<RE::BGSExplosion>() : nullptr;
    if (!explosion) return;
    if (a_flag == pure::kExplosionShakeFlag) {
        std::unique_lock guard(shakeLock);
        if (a_value) noShakeExplosions.erase(explosion->GetFormID());
        else noShakeExplosions.insert(explosion->GetFormID());
    } else if (pure::IsExplosionDataFlag(a_flag)) {
        const auto bit = 1u << a_flag;
        explosion->data.flags = a_value ? explosion->data.flags | bit : explosion->data.flags & ~bit;
    }
}

// Visible = 0 hides what actors wear in the FNV slot (the converted Fallout 4 slot), 1 shows it again; returns
// whether the slot is visible. shortcut: applied to the loaded actors' current biped parts; an item equipped later
// draws until the next call, add a biped attach hook if a mod hides slots while actors change clothes.
bool ToggleBipedSlotVisibility(Global, std::int32_t a_slot, std::int32_t a_visible)
{
    if (a_slot < 0 || a_slot >= 20) return false;
    if (a_visible >= 0) {
        const auto bit = 1u << a_slot;
        if (a_visible) hiddenFnvSlots &= ~bit;
        else hiddenFnvSlots |= bit;
        render::OnMainThread(ApplySlotVisibility);
    }
    return ((hiddenFnvSlots.load() >> a_slot) & 1) == 0;
}

ArrayID GetBaseItems(Global, RE::TESForm* a_container)
{
    auto* container = ContainerOf(a_container);
    if (!container) return 0;
    std::vector<RE::TESForm*> items;
    container->ForEachContainerObject([&](RE::ContainerObject& a_entry) {
        if (a_entry.obj) items.push_back(a_entry.obj);
        return true;
    });
    return FormArray(items);
}

std::int32_t BaseGetItemCount(Global, RE::TESForm* a_item, RE::TESForm* a_container)
{
    auto* container = ContainerOf(a_container);
    std::int32_t count = 0;
    if (container && a_item)
        container->ForEachContainerObject([&](RE::ContainerObject& a_entry) {
            if (a_entry.obj == a_item) count += a_entry.count;
            return true;
        });
    return count;
}

// Removes up to aiCount of the item from the base container (all entries of it), dropping emptied entries.
void BaseRemoveItem(Global, RE::TESForm* a_item, std::int32_t a_count, RE::TESForm* a_container)
{
    auto* container = ContainerOf(a_container);
    if (!container || !a_item || a_count <= 0) return;
    std::vector<RE::ContainerObject*> kept;
    for (std::uint32_t i = 0; i < container->numContainerObjects; ++i) {
        auto* entry = container->containerObjects[i];
        if (entry && entry->obj == a_item && a_count > 0) {
            const auto taken = std::min(a_count, entry->count);
            entry->count -= taken;
            a_count -= taken;
            if (entry->count <= 0) continue;
        }
        kept.push_back(entry);
    }
    container->CopyObjectList(kept);
}

// Fallout 4 converted weapons draw one world model for every mod combination (FNV's per-combination models are the
// catalog's): a swap of combination 0 sets the weapon's model, others are kept for GetWeaponModel. Session only.
std::mutex weaponModelLock;
std::unordered_map<RE::TESFormID, std::array<S, 8>> weaponModels;

S GetWeaponModel(Global, RE::TESForm* a_weapon, std::int32_t a_mods)
{
    auto* base = BaseOf(a_weapon);
    auto* weapon = base ? base->As<RE::TESObjectWEAP>() : nullptr;
    if (!weapon || a_mods < 0 || a_mods > 7) return {};
    {
        std::scoped_lock guard(weaponModelLock);
        if (const auto it = weaponModels.find(weapon->GetFormID()); it != weaponModels.end() && !it->second[a_mods].empty()) return it->second[a_mods];
    }
    if (const auto* data = CatalogData(weapon); data && static_cast<std::size_t>(a_mods) < data->models.size() && !data->models[a_mods].empty())
        return data->models[a_mods];
    return pure::FnvModelPath(static_cast<RE::TESModel*>(weapon)->GetModel());
}

void SetWeaponModel(Global, RE::TESForm* a_weapon, std::int32_t a_mods, S a_path)
{
    auto* base = BaseOf(a_weapon);
    auto* weapon = base ? base->As<RE::TESObjectWEAP>() : nullptr;
    if (!weapon || a_mods < 0 || a_mods > 7) return;
    const auto path = ResolveMesh(a_path);
    if (a_mods == 0) static_cast<RE::TESModel*>(weapon)->SetModel(path.c_str());
    {
        std::scoped_lock guard(weaponModelLock);
        weaponModels[weapon->GetFormID()][a_mods] = a_path;
    }
    RefreshWearers(weapon);
    std::vector<RE::TESObjectREFR*> refs;
    // Only a reference in an attached cell has 3D, so the loaded cells' references are the whole set.
    if (auto* tes = RE::TES::GetSingleton())
        tes->ForEachReference([&](RE::TESObjectREFR* ref) {
            if (ref->GetObjectReference() == weapon && ref->Get3D()) refs.push_back(ref);
            return RE::BSContainer::ForEachResult::kContinue;
        });
    for (auto* ref : refs) Reload3D(ref);
}
}

const pure::FormData* CatalogData(const RE::TESForm* a_form)
{
    std::call_once(catalogOnce, LoadCatalog);
    const auto it = a_form ? catalog.find(a_form->GetFormID()) : catalog.end();
    return it == catalog.end() ? nullptr : &it->second;
}

std::int32_t CreatureTypeOf(RE::TESForm* a_form)
{
    auto* npc = NpcOf(a_form);
    if (!npc) return -1;
    if (const auto* data = CatalogData(npc); data && data->creatureType) return *data->creatureType;
    auto* race = npc->GetFormRace();
    return pure::CreatureTypeFromKeywords([&](std::string_view a_keyword) {
        return npc->HasKeywordString(a_keyword) || (race && race->HasKeywordString(a_keyword));
    });
}

std::string ResolveMesh(std::string_view a_path)
{
    const auto candidates = pure::MeshCandidates(a_path);
    for (const auto& candidate : candidates)
        if (fusionframework::files::Size(("meshes\\" + candidate).c_str())) return candidate;
    return candidates.empty() ? std::string() : candidates.back();
}

std::vector<RE::Actor*> LoadedActors()
{
    std::vector<RE::Actor*> out;
    if (auto* player = RE::PlayerCharacter::GetSingleton()) out.push_back(player);
    auto* lists = RE::ProcessLists::GetSingleton();
    if (!lists) return out;
    for (const auto* handles : { &lists->highActorHandles, &lists->middleHighActorHandles, &lists->middleLowActorHandles, &lists->lowActorHandles })
        for (const auto& handle : *handles)
            if (const auto actor = handle.get()) out.push_back(actor.get());
    return out;
}

void RefreshWearers(const RE::TESForm* a_item)
{
    if (!a_item) return;
    bool first;
    {
        std::scoped_lock guard(refreshLock);
        first = refreshItems.empty();
        refreshItems.insert(a_item->GetFormID());
    }
    if (first) render::OnMainThread(RunRefresh);
}

RE::TESForm* BaseOf(RE::TESForm* a_form)
{
    auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr;
    return ref ? ref->GetObjectReference() : a_form;
}

void Install()
{
    const fusionframework::hooks::Hook description{ RE::ID::TESDescription::GetDescription, reinterpret_cast<void*>(&GetDescription),
        reinterpret_cast<void**>(&originalGetDescription) };
    if (!fusionframework::hooks::Install(description, "Fusion:JIP SetFormDescription"))
        spdlog::error("Fusion:JIP SetFormDescription reaches GetFormDescription only");
    const fusionframework::hooks::Hook shake{ ids::ShakeCamera, reinterpret_cast<void*>(&ShakeCamera), reinterpret_cast<void**>(&originalShakeCamera) };
    if (!settingspage::FrameworkLoaded() || !fusionframework::explosions::BeforeInit3D(100, &BeforeInit3D) || !fusionframework::explosions::AfterInit3D(100, &AfterInit3D) ||
        !fusionframework::hooks::Install(shake, "Fusion:JIP explosion camera shake"))
        spdlog::error("Fusion:JIP SetExplosionFlag 31 (camera shake) unavailable");
}

// kPostLoadGame / kNewGame: forget the previous save's edits, then redo the loaded save's (Fusion:Store was just read).
void ReapplyFormEdits()
{
    RestoreOriginals();
    auto& data = store::Get();
    for (const auto owner : data.Owners(kStoreMod, false)) {
        if (!owner) continue;
        auto* form = RE::TESForm::GetFormByID(owner);
        if (auto* armor = form ? form->As<RE::TESObjectARMO>() : nullptr) {
            if (const auto list = data.Get({ kStoreMod, owner }, kBipedListKey))
                if (const auto* id = std::get_if<store::FormRef>(&*list))
                    ApplyBipedList(*armor, id->id ? RE::TESForm::GetFormByID<RE::BGSListForm>(id->id) : nullptr);
            for (std::int32_t which = 0; which < 4; ++which)
                if (const auto path = data.Get({ kStoreMod, owner }, BipedPathKey(which)))
                    if (const auto* text = std::get_if<std::string>(&*path)) ApplyBipedPath(*armor, which, *text);
        } else if (auto* ref = form ? form->As<RE::TESObjectREFR>() : nullptr) {
            if (const auto base = data.Get({ kStoreMod, owner }, kBaseFormKey))
                if (const auto* id = std::get_if<store::FormRef>(&*base))
                    if (auto* object = RE::TESForm::GetFormByID<RE::TESBoundObject>(id->id)) ApplyBaseForm(*ref, *object);
        }
    }
    render::OnMainThread(ApplySlotVisibility);
}

bool RegisterJIP(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using jip::kScript;
    vm.BindNativeMethod(kScript, "SetBipedModelPathAlt", SetBipedModelPathAlt);
    vm.BindNativeMethod(kScript, "SetBipedModelList", SetBipedModelList);
    vm.BindNativeMethod(kScript, "SetActorGravityMult", SetActorGravityMult);
    vm.BindNativeMethod(kScript, "GetFallTimeElapsed", GetFallTimeElapsed);
    vm.BindNativeMethod(kScript, "IsIdlePlayingEx", IsIdlePlayingEx);
    vm.BindNativeMethod(kScript, "GetIdleAnimPath", GetIdleAnimPath);
    vm.BindNativeMethod(kScript, "RefreshAnimData", RefreshAnimData);
    vm.BindNativeMethod(kScript, "GetActorProcessingLevel", GetActorProcessingLevel);
    vm.BindNativeMethod(kScript, "GetGroundMaterial", GetGroundMaterial);
    vm.BindNativeMethod(kScript, "GetCreatureType", GetCreatureType);
    vm.BindNativeMethod(kScript, "GetNumEffects", GetNumEffects);
    vm.BindNativeMethod(kScript, "GetNthEffectBase", GetNthEffectBase);
    vm.BindNativeMethod(kScript, "SetObjectEffect", SetObjectEffect);
    vm.BindNativeMethod(kScript, "GetFormDescription", GetFormDescription);
    vm.BindNativeMethod(kScript, "SetFormDescription", SetFormDescription);
    vm.BindNativeMethod(kScript, "SetDelayElapsed", SetDelayElapsed);
    vm.BindNativeMethod(kScript, "SetBaseForm", SetBaseForm);
    vm.BindNativeMethod(kScript, "SetNthPerkEntryValue1", SetNthPerkEntryValue1);
    vm.BindNativeMethod(kScript, "SetArmorAudioTemplate", SetArmorAudioTemplate);
    vm.BindNativeMethod(kScript, "SetPickupSound", +[](Global, RE::TESForm* a_form, RE::TESForm* a_sound) { SetPickupPutdownSound(a_form, a_sound, true); });
    vm.BindNativeMethod(kScript, "SetPutdownSound", +[](Global, RE::TESForm* a_form, RE::TESForm* a_sound) { SetPickupPutdownSound(a_form, a_sound, false); });
    vm.BindNativeMethod(kScript, "GetFormRefs", GetFormRefs);
    vm.BindNativeMethod(kScript, "GetExplosionFlag", GetExplosionFlag);
    vm.BindNativeMethod(kScript, "SetExplosionFlag", SetExplosionFlag);
    vm.BindNativeMethod(kScript, "ToggleBipedSlotVisibility", ToggleBipedSlotVisibility);
    vm.BindNativeMethod(kScript, "GetBaseItems", GetBaseItems);
    vm.BindNativeMethod(kScript, "BaseGetItemCount", BaseGetItemCount);
    vm.BindNativeMethod(kScript, "BaseRemoveItem", BaseRemoveItem);
    vm.BindNativeMethod(kScript, "GetWeaponModel", GetWeaponModel);
    vm.BindNativeMethod(kScript, "SetWeaponModel", SetWeaponModel);
    spdlog::info("Fusion:JIP armor, weapon and actor natives bound");
    return true;
}
}
