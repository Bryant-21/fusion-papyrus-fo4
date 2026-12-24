#include "pch.h"

#include "Item.h"
#include "LaneAM.h"
#include "LaneF.h"
#include "LaneFPure.h"
#include "NVSE.h"
#include "NVSEPure.h"

#include <filesystem>
#include <fstream>
#include <mutex>
#include <sstream>
#include <unordered_map>

// xNVSE commands of New Vegas mods with no Fallout 4 Papyrus: cell reference walks, item condition, weapon mod flags,
// critical damage, weapon skill, swimming. Behaviour follows xNVSE's commands; the code is ours.
namespace fusionpapyrus::nvse {
namespace {
using Global = std::monostate;
namespace lf = lanef::pure;
using Mod = RE::BGSMod::Attachment::Mod;

std::int32_t MakeForms(const std::vector<RE::NiPointer<RE::TESObjectREFR>>& a_refs)
{
    std::vector<pure::Element> values;
    for (const auto& ref : a_refs) values.emplace_back(pure::FormRef{ ref->GetFormID() });
    std::scoped_lock lock(ArrayLock());
    return Arrays().FromValues(std::move(values));
}

RE::TESForm* BaseOf(RE::TESForm* a_form)
{
    auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr;
    return ref ? ref->GetObjectReference() : a_form;
}

// xNVSE item arguments: a weapon, a reference (its base) or an actor (its equipped weapon).
RE::TESObjectWEAP* WeaponOf(RE::TESForm* a_form)
{
    if (auto* actor = a_form ? a_form->As<RE::Actor>() : nullptr) return gameplay::EquippedWeapon(actor);
    auto* base = BaseOf(a_form);
    return base ? base->As<RE::TESObjectWEAP>() : nullptr;
}

const RE::ActorValueInfo* HealthAV()
{
    const auto* avs = RE::ActorValue::GetSingleton();
    return avs ? avs->health : nullptr;
}

// ---- Reference walks ------------------------------------------------------------------------------------------

struct RefFilter
{
    std::int32_t type = lf::kAnyType;
    bool includeTaken = false;
    float maxDistance = 0.0f;
    float maxAngle = 0.0f;
    RE::TESForm* base = nullptr;
};

// The cell, plus (exterior) the attached grid cells within a_depth grid steps of it; < 0 = every attached cell.
std::vector<RE::TESObjectCELL*> CellsAround(RE::TESObjectCELL* a_center, std::int32_t a_depth)
{
    std::vector<RE::TESObjectCELL*> cells;
    if (!a_center) return cells;
    cells.push_back(a_center);
    const auto* tes = RE::TES::GetSingleton();
    const auto* center = a_center->IsExterior() ? a_center->cellData.exterior : nullptr;
    const auto* grid = tes ? tes->gridCells : nullptr;
    if (!center || !grid || a_depth == 0) return cells;
    for (std::uint32_t x = 0; x < grid->dimension; ++x) {
        for (std::uint32_t y = 0; y < grid->dimension; ++y) {
            auto* cell = grid->GetCell(x, y);
            const auto* data = cell && cell != a_center && cell->IsAttached() && cell->IsExterior() ? cell->cellData.exterior : nullptr;
            if (data && lf::WithinDepth(data->cellX - center->cellX, data->cellY - center->cellY, a_depth)) cells.push_back(cell);
        }
    }
    return cells;
}

bool Passes(RE::TESObjectREFR& a_ref, const RefFilter& a_filter, const RE::PlayerCharacter* a_player)
{
    const auto* base = a_ref.GetObjectReference();
    if (!base || (!a_filter.includeTaken && a_ref.IsDeleted())) return false;
    if (a_filter.base && base != a_filter.base) return false;
    // shortcut: lights never count as carried inventory items (201); add the light's can-carry flag if a mod needs it.
    if (!lf::TypeMatches(a_filter.type, FnvFormTypeOf(base), a_ref.As<RE::Actor>() != nullptr, false)) return false;
    if (!a_player || (a_filter.maxDistance <= 0.0f && a_filter.maxAngle <= 0.0f)) return true;
    const auto delta = a_ref.GetPosition() - a_player->GetPosition();
    if (a_filter.maxDistance > 0.0f && delta.Length() > a_filter.maxDistance) return false;
    return a_filter.maxAngle <= 0.0f || lf::HeadingDelta(a_player->data.angle.z, delta.x, delta.y) <= a_filter.maxAngle;
}

std::vector<RE::NiPointer<RE::TESObjectREFR>> Walk(RE::TESObjectCELL* a_center, std::int32_t a_depth, const RefFilter& a_filter)
{
    std::vector<RE::NiPointer<RE::TESObjectREFR>> out;
    const auto* player = RE::PlayerCharacter::GetSingleton();
    for (auto* cell : CellsAround(a_center, a_depth)) {
        cell->ForEachReference([&](RE::TESObjectREFR* a_ref) {
            if (a_ref && Passes(*a_ref, a_filter, player)) out.emplace_back(a_ref);
            return RE::BSContainer::ForEachResult::kContinue;
        });
    }
    return out;
}

RE::TESObjectCELL* PlayerCell()
{
    const auto* player = RE::PlayerCharacter::GetSingleton();
    return player ? player->GetParentCell() : nullptr;
}

// GetFirstRef / GetNextRef: one walk at a time, as xNVSE's.
std::mutex g_walkLock;
std::vector<RE::ObjectRefHandle> g_walk;
std::size_t g_walkNext = 0;

RE::TESObjectREFR* NextRef()
{
    std::scoped_lock lock(g_walkLock);
    while (g_walkNext < g_walk.size()) {
        if (const auto ref = g_walk[g_walkNext++].get()) return ref.get();
    }
    return nullptr;
}

// ---- Item condition --------------------------------------------------------------------------------------------

// Full health of an item base: armor its own, weapons (none in Fallout 4) 100.
float FullHealth(const RE::TESForm* a_base)
{
    const auto* armor = a_base ? a_base->As<RE::TESObjectARMO>() : nullptr;
    return lf::FullHealthOr100(armor ? static_cast<float>(armor->armorData.health) : 0.0f);
}

float StackHealth(RE::ExtraDataList* a_extra, const RE::TESForm* a_base)
{
    const float fraction = a_extra && a_extra->HasType(RE::EXTRA_DATA_TYPE::kHealth) ? a_extra->GetHealthPerc() : 1.0f;
    return lf::AbsoluteHealth(fraction, FullHealth(a_base));
}

// ---- Weapon mod slots --------------------------------------------------------------------------------------------

bool SameAttachPoint(const Mod& a_mod, const RE::BGSTypedKeywordValue<RE::KeywordType::kAttachPoint>& a_point)
{
    return a_mod.attachPoint.keywordIndex == a_point.keywordIndex;
}

// The OMOD the porting tool made for a weapon's mod slot: on that slot's attach point, with a loose mod, targeting a
// keyword the weapon has (its ma_ association keyword; shared FNV attach points like "Damage" serve many weapons).
Mod* SlotMod(RE::TESObjectWEAP& a_weapon, std::size_t a_slot)
{
    if (a_slot >= a_weapon.attachParents.size) return nullptr;
    const auto& point = a_weapon.attachParents.array[a_slot];
    for (const auto& [constMod, misc] : RE::BGSMod::Attachment::GetAllLooseMods()) {
        auto* mod = const_cast<Mod*>(constMod);
        if (!mod || !misc || mod->targetFormType != RE::ENUM_FORM_ID::kWEAP || !SameAttachPoint(*mod, point)) continue;
        for (std::uint32_t i = 0; i < mod->filterKeywords.size; ++i) {
            const auto* keyword = RE::detail::BGSKeywordGetTypedKeywordByIndex(RE::KeywordType::kInstantiationFilter, mod->filterKeywords.array[i].keywordIndex);
            if (keyword && a_weapon.HasKeyword(keyword)) return mod;
        }
    }
    return nullptr;
}

// Per slot 1-3: the attached loose-mod OMOD on that slot's attach point (the porting tool's "Standard" parts have none).
std::vector<Mod*> AttachedSlotMods(RE::Actor* a_actor, RE::TESObjectWEAP& a_weapon)
{
    std::vector<Mod*> slots(std::min<std::uint32_t>(a_weapon.attachParents.size, 3), nullptr);
    gameplay::WithStack(a_actor, &a_weapon, -1, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) {
        const auto* instance = a_stack.extra ? a_stack.extra->GetByType<RE::BGSObjectInstanceExtra>() : nullptr;
        if (!instance || !instance->values) return;
        const auto& looseMods = RE::BGSMod::Attachment::GetAllLooseMods();
        for (const auto& index : instance->GetIndexData()) {
            auto* form = RE::TESForm::GetFormByID(index.objectID);
            auto* mod = form && !index.disabled ? form->As<Mod>() : nullptr;
            if (!mod || looseMods.find(mod) == looseMods.end()) continue;
            for (std::size_t s = 0; s < slots.size(); ++s)
                if (SameAttachPoint(*mod, a_weapon.attachParents.array[s])) slots[s] = mod;
        }
    });
    return slots;
}

// ---- Weapon skill --------------------------------------------------------------------------------------------------
// The LegacySkills catalogs, loaded once.
const std::unordered_map<std::string, std::int32_t>& LegacySkills()
{
    static const auto skills = [] {
        std::unordered_map<std::string, std::int32_t> out;
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator("Data/F4SE/Plugins/B21_LegendsOfTheWasteland/LegacySkills", ec)) {
            if (entry.path().extension() != ".json") continue;
            std::ifstream file(entry.path(), std::ios::binary);
            std::stringstream text;
            text << file.rdbuf();
            lf::ReadLegacySkills(text.str(), out);
        }
        return out;
    }();
    return skills;
}

std::int32_t WeaponSkill(RE::TESObjectWEAP& a_weapon)
{
    if (const auto skill = WeaponSkillOverride(a_weapon.GetFormID())) return *skill;
    if (const auto* file = a_weapon.GetFile(0)) {
        const auto local = a_weapon.GetFormID() & (file->IsLight() ? 0xFFFu : 0xFFFFFFu);
        const auto& skills = LegacySkills();
        if (const auto it = skills.find(lf::CatalogKey(local, file->GetFilename())); it != skills.end()) return it->second;
    }
    const bool energy = a_weapon.HasKeywordString("WeaponTypeLaser") || a_weapon.HasKeywordString("WeaponTypePlasma") ||
                        a_weapon.HasKeywordString("WeaponTypeGammaGun");
    return lf::FallbackSkill(std::to_underlying(a_weapon.weaponData.type.get()), energy);
}
}

bool RegisterLaneF(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    // Reference walks
    vm.BindNativeMethod(kScript, "GetRefs", +[](Global, std::int32_t a_type, std::int32_t a_depth, bool a_taken, float a_distance, float a_angle, RE::TESForm* a_base) {
        return MakeForms(Walk(PlayerCell(), a_depth, { a_type, a_taken, a_distance, a_angle, a_base }));
    });
    vm.BindNativeMethod(kScript, "GetRefsInCell", +[](Global, RE::TESObjectCELL* a_cell, std::int32_t a_type, std::int32_t a_depth, bool a_taken, float a_distance, float a_angle, RE::TESForm* a_base) {
        return MakeForms(Walk(a_cell, a_depth, { a_type, a_taken, a_distance, a_angle, a_base }));
    });
    vm.BindNativeMethod(kScript, "GetFirstRef", +[](Global, std::int32_t a_type, std::int32_t a_depth, bool a_taken) {
        const auto refs = Walk(PlayerCell(), a_depth, { a_type, a_taken });
        {
            std::scoped_lock lock(g_walkLock);
            g_walk.clear();
            for (const auto& ref : refs) g_walk.push_back(ref->GetHandle());
            g_walkNext = 0;
        }
        return NextRef();
    });
    vm.BindNativeMethod(kScript, "GetNextRef", +[](Global) { return NextRef(); });
    vm.BindNativeMethod(kScript, "GetInGrid", +[](Global, RE::TESObjectREFR* a_ref, std::int32_t a_depth, bool a_taken) {
        if (!a_ref || (!a_taken && a_ref->IsDeleted())) return false;
        const auto cells = CellsAround(PlayerCell(), a_depth);
        return std::ranges::find(cells, a_ref->GetParentCell()) != cells.end();
    });
    vm.BindNativeMethod(kScript, "IsPlayerSwimming", +[](Global) {
        const auto* player = RE::PlayerCharacter::GetSingleton();
        return player && player->IsSwimming();
    });

    // Item condition
    vm.BindNativeMethod(kScript, "GetHealth", +[](Global, RE::TESForm* a_form) {
        const auto* health = HealthAV();
        if (auto* actor = a_form ? a_form->As<RE::Actor>() : nullptr) return health ? actor->GetBaseActorValue(*health) : 0.0f;
        auto* base = BaseOf(a_form);
        if (auto* npc = base ? base->As<RE::TESNPC>() : nullptr) return health ? static_cast<RE::ActorValueOwner*>(npc)->GetBaseActorValue(*health) : 0.0f;
        return base && (base->Is(RE::ENUM_FORM_ID::kARMO) || base->Is(RE::ENUM_FORM_ID::kWEAP)) ? FullHealth(base) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "SetHealth", +[](Global, std::int32_t a_health, RE::TESForm* a_form) {
        const auto* health = HealthAV();
        if (auto* actor = a_form ? a_form->As<RE::Actor>() : nullptr) {
            if (!health) return false;
            actor->SetBaseActorValue(*health, static_cast<float>(a_health));
            return true;
        }
        auto* base = BaseOf(a_form);
        if (auto* npc = base ? base->As<RE::TESNPC>() : nullptr) {
            if (!health) return false;
            static_cast<RE::ActorValueOwner*>(npc)->SetBaseActorValue(*health, static_cast<float>(a_health));
            return true;
        }
        auto* armor = base ? base->As<RE::TESObjectARMO>() : nullptr;
        if (!armor || a_health < 0) return false;
        armor->armorData.health = static_cast<std::uint32_t>(a_health);
        return true;
    });
    vm.BindNativeMethod(kScript, "GetCurrentHealth", +[](Global, RE::TESObjectREFR* a_ref) {
        if (!a_ref) return 0.0f;
        if (auto* actor = a_ref->As<RE::Actor>()) {
            const auto* health = HealthAV();
            return health ? actor->GetActorValue(*health) : 0.0f;
        }
        return StackHealth(a_ref->extraList.get(), a_ref->GetObjectReference());
    });
    vm.BindNativeMethod(kScript, "GetEquippedCurrentHealth", +[](Global, RE::Actor* a_actor, std::int32_t a_slot) {
        auto* list = a_actor ? a_actor->inventoryList : nullptr;
        if (!list) return 0.0f;
        const auto mask = lf::BipedMaskForFnvSlot(a_slot);
        RE::BSAutoReadLock lock(list->rwLock);
        for (auto& item : list->data) {
            auto* armor = item.object ? item.object->As<RE::TESObjectARMO>() : nullptr;
            const bool matches = a_slot == lf::kFnvWeaponSlot ? item.object && item.object->Is(RE::ENUM_FORM_ID::kWEAP)
                                                              : armor && (armor->bipedModelData.bipedObjectSlots & mask);
            if (!matches) continue;
            for (auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get())
                if (stack->IsEquipped()) return StackHealth(stack->extra.get(), item.object);
        }
        return 0.0f;
    });

    // Weapon mods, critical damage, skill
    vm.BindNativeMethod(kScript, "GetEquippedWeaponModFlags", +[](Global, RE::Actor* a_actor) {
        auto* weapon = gameplay::EquippedWeapon(a_actor);
        if (!weapon) return 0;
        std::vector<bool> has;
        for (const auto* mod : AttachedSlotMods(a_actor, *weapon)) has.push_back(mod != nullptr);
        return lf::ModFlags(has);
    });
    vm.BindNativeMethod(kScript, "SetEquippedWeaponModFlags", +[](Global, RE::Actor* a_actor, std::int32_t a_flags) {
        auto* weapon = gameplay::EquippedWeapon(a_actor);
        if (!weapon || !gameplay::WithStack(a_actor, weapon, -1, [](auto&, auto, auto&) {})) return false;
        std::vector<std::pair<Mod*, bool>> changes;  // mod, attach
        const auto attached = AttachedSlotMods(a_actor, *weapon);
        for (std::size_t s = 0; s < attached.size(); ++s) {
            const bool wanted = lf::SlotWanted(a_flags, s);
            if (wanted && !attached[s]) {
                if (auto* mod = SlotMod(*weapon, s)) changes.emplace_back(mod, true);
            } else if (!wanted && attached[s]) {
                // shortcut: the slot is left empty; the porting tool's "Standard" stock part comes back at a workbench.
                changes.emplace_back(attached[s], false);
            }
        }
        if (changes.empty()) return true;
        gameplay::QueueStackWrite(a_actor, weapon, -1, [=](RE::TESObjectREFR& a_container, RE::BGSInventoryItem::StackDataCompareFunctor& a_compare) {
            for (const auto& [mod, attach] : changes) {
                bool success = false;
                RE::BGSInventoryItem::ModifyModDataFunctor write{ mod, gameplay::pure::ModSlotIndex(attach), attach, &success };
                write.transferEquippedToSplitStack = true;
                a_container.FindAndWriteStackDataForInventoryItem(weapon, a_compare, write);
            }
        });
        return true;
    });
    vm.BindNativeMethod(kScript, "SetWeaponCritDamage", +[](Global, std::int32_t a_damage, RE::TESForm* a_item) {
        auto* weapon = WeaponOf(a_item);
        if (!weapon) return false;
        weapon->weaponData.criticalDamageMult = lf::CritDamageMult(static_cast<float>(a_damage), static_cast<float>(weapon->weaponData.attackDamage));
        return true;
    });
    vm.BindNativeMethod(kScript, "GetWeaponSkill", +[](Global, RE::TESForm* a_item) {
        auto* weapon = WeaponOf(a_item);
        return weapon ? WeaponSkill(*weapon) : 0;
    });
    return true;
}
}
