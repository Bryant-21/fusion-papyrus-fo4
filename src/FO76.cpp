#include "pch.h"

#include "FO76.h"
#include "EditorIdCache.h"
#include "FO76Pure.h"
#include "GameIDs.h"
#include "fusionui/fo4/MenuRefs.h"

namespace fusionpapyrus::fo76 {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;

std::int32_t Clock(std::int32_t pure::Clock::*field)
{
    return pure::LocalClock(std::time(nullptr)).*field;
}

// Resolves a ScriptObject argument to T when its handle is of that type; None and other types give nullptr.
template <class T>
T* Resolve(const Variable* a_var, std::uint32_t a_typeID)
{
    if (!a_var || !a_var->is<RE::BSScript::Object>()) return nullptr;
    const auto object = RE::BSScript::get<RE::BSScript::Object>(*a_var);
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!object || !vm) return nullptr;
    const auto& handles = vm->GetObjectHandlePolicy();
    const auto handle = object->GetHandle();
    if (!handles.HandleIsType(a_typeID, handle)) return nullptr;
    return static_cast<T*>(handles.GetObjectForHandle(a_typeID, handle));
}

RE::Setting* GameSetting(const std::string& a_name)
{
    auto* settings = RE::GameSettingCollection::GetSingleton();
    return settings ? settings->GetSetting(a_name) : nullptr;
}

// Player plus every high-process actor: the actors Game.FindClosestActor searches.
template <class F>
void ForEachLoadedActor(F&& a_visit)
{
    if (auto* player = RE::PlayerCharacter::GetSingleton()) a_visit(player);
    if (auto* lists = RE::ProcessLists::GetSingleton()) {
        for (const auto& handle : lists->highActorHandles) {
            if (const auto actor = handle.get()) a_visit(actor.get());
        }
    }
}

bool SameSpace(const RE::TESObjectREFR* a_ref, const RE::TESObjectREFR* a_space)
{
    const auto* a = a_ref->GetParentCell();
    const auto* b = a_space->GetParentCell();
    if (!a || !b) return false;
    if (a->IsInterior() || b->IsInterior()) return a == b;
    return a->worldSpace == b->worldSpace;
}

std::vector<RE::Actor*> ActorsInRadius(float a_x, float a_y, float a_z, float a_radius, RE::Actor* a_exclude, RE::TESObjectREFR* a_space)
{
    std::vector<RE::Actor*> out;
    const RE::NiPoint3 center{ a_x, a_y, a_z };
    ForEachLoadedActor([&](RE::Actor* actor) {
        if (actor == a_exclude || actor->IsDeleted() || (a_space && !SameSpace(actor, a_space))) return;
        if (actor->GetPosition().GetDistance(center) <= a_radius) out.push_back(actor);
    });
    return out;
}

bool InLocation(RE::BGSLocation* a_location, const RE::BGSLocation* a_root)
{
    for (; a_location; a_location = a_location->parentLoc) {
        if (a_location == a_root) return true;
    }
    return false;
}

std::vector<RE::Actor*> LocationActors(RE::BGSLocation* a_location, RE::BGSKeyword* a_required, RE::BGSKeyword* a_exclude)
{
    std::vector<RE::Actor*> out;
    if (!a_location) return out;
    ForEachLoadedActor([&](RE::Actor* actor) {
        if (!InLocation(actor->GetCurrentLocation(), a_location)) return;
        if (a_required && !actor->GetLinkedRef(a_required)) return;
        if (a_exclude && actor->GetLinkedRef(a_exclude)) return;
        out.push_back(actor);
    });
    return out;
}

// Item stacks whose base has every (abAll) or any keyword of the list. FO4 keeps one entry per base object.
template <class F>
void ForEachKeywordItem(RE::TESObjectREFR* a_ref, RE::BGSListForm* a_keywords, bool a_all, F&& a_visit)
{
    auto* inventory = a_ref ? a_ref->inventoryList : nullptr;
    if (!inventory || !a_keywords) return;
    std::vector<RE::BGSKeyword*> keywords;
    a_keywords->ForEachForm([&](RE::TESForm* form) {
        if (auto* keyword = form->As<RE::BGSKeyword>()) keywords.push_back(keyword);
        return RE::BSContainer::ForEachResult::kContinue;
    });
    if (keywords.empty()) return;
    RE::BSAutoReadLock lock{ inventory->rwLock };
    for (const auto& item : inventory->data) {
        const auto* form = item.object ? item.object->As<RE::BGSKeywordForm>() : nullptr;
        if (!form) continue;
        const auto has = [&](RE::BGSKeyword* keyword) { return form->HasKeyword(keyword); };
        if (a_all ? std::ranges::all_of(keywords, has) : std::ranges::any_of(keywords, has)) {
            a_visit(item.object, static_cast<std::int32_t>(item.GetCount()));
        }
    }
}

RE::bhkCharacterController* CharController(RE::Actor* a_actor)
{
    auto* process = a_actor ? a_actor->currentProcess : nullptr;
    auto* middle = process ? process->middleHigh : nullptr;
    return middle ? middle->charController.get() : nullptr;
}

// Engine layouts CommonLibF4 does not declare (unchanged OG to AE).
struct ExtraObjectHealth : RE::BSExtraData
{
    float health;  // 18
};

struct ActivateParent
{
    RE::ObjectRefHandle ref;  // 00
    float delay;              // 04
};

struct ExtraActivateRef : RE::BSExtraData
{
    std::uint8_t flags;                         // 18
    RE::BSSimpleList<ActivateParent*> parents;  // 20
};

struct ActorCause
{
    RE::ActorHandle actor;  // 00
};

// Loaded actors seated in (or, unless a_ignoreReserved, heading for) a_furniture; a_marker < 0 matches any marker.
std::vector<RE::Actor*> FurnitureUsers(RE::TESObjectREFR* a_furniture, std::int32_t a_marker, bool a_ignoreReserved)
{
    std::vector<RE::Actor*> out;
    if (!a_furniture) return out;
    ForEachLoadedActor([&](RE::Actor* actor) {
        auto* process = actor->currentProcess;
        const auto* middle = process ? process->middleHigh : nullptr;
        if (!middle) return;
        const auto uses = [&](const RE::ObjectRefHandle& handle, std::uint32_t marker) {
            return handle.get().get() == a_furniture && (a_marker < 0 || marker == static_cast<std::uint32_t>(a_marker));
        };
        if (uses(middle->occupiedFurniture, middle->occupiedFurnitureMarkerID) ||
            (!a_ignoreReserved && uses(middle->currentFurniture, middle->currentFurnitureMarkerID))) {
            out.push_back(actor);
        }
    });
    return out;
}

template <class F>
void ForEachActiveEffect(RE::TESObjectREFR* a_ref, F&& a_visit)
{
    auto* target = a_ref ? a_ref->GetMagicTarget() : nullptr;
    auto* list = target ? target->GetActiveEffectList() : nullptr;
    if (!list) return;
    for (const auto& effect : list->data) {
        if (effect) a_visit(effect.get());
    }
}

// Actor.SetBloodImpactMaterial: a per-actor override answered by a hook on every Actor::GetBloodImpactMaterial call.
using BloodImpactFn = RE::TESForm* (*)(RE::Actor*, std::int32_t);
BloodImpactFn g_bloodImpact = nullptr;
std::mutex g_bloodLock;
std::unordered_map<std::uint32_t, RE::TESForm*> g_bloodOverrides;

RE::TESForm* BloodImpactMaterial(RE::Actor* a_actor, std::int32_t a_limb)
{
    if (a_actor) {
        std::scoped_lock lock{ g_bloodLock };
        if (const auto it = g_bloodOverrides.find(a_actor->GetFormID()); it != g_bloodOverrides.end()) return it->second;
    }
    return g_bloodImpact(a_actor, a_limb);
}

// ObjectReference.AddTextReplacementValue: one runtime GlobalVariable per (reference, label), whose value the
// <Token.Value=Label> / <Token.ValueInt=Label> tags print. Runtime forms are not saved: after a load the token is
// empty until the script sets it again.
std::mutex g_textLock;
std::map<std::pair<std::uint32_t, std::string>, RE::TESGlobal*> g_textGlobals;

// ScriptObject.LockAcquire/LockRelease: held locks per (script object, lock id).
std::mutex g_scriptLocks;
std::set<std::pair<const void*, std::int32_t>> g_heldLocks;

std::pair<const void*, std::int32_t> LockKey(const Variable* a_self, std::int32_t a_id)
{
    const bool object = a_self && a_self->is<RE::BSScript::Object>();
    return { object ? RE::BSScript::get<RE::BSScript::Object>(*a_self).get() : nullptr, a_id };
}
}

void Install()
{
    const auto target = REL::Relocation<std::uintptr_t>{ ids::Actor::GetBloodImpactMaterial }.address();
    std::vector<std::uintptr_t> sites;
    for (const auto& id : ids::Actor::GetBloodImpactMaterialCallers) {
        const auto start = REL::Relocation<std::uintptr_t>{ id }.address();
        // The calls sit at most 0x580 bytes into these callers on OG and AE.
        for (auto at = start; at < start + 0x600; ++at) {
            std::int32_t rel = 0;
            std::memcpy(&rel, reinterpret_cast<const void*>(at + 1), sizeof(rel));
            if (*reinterpret_cast<const std::uint8_t*>(at) == 0xE8 && at + 5 + rel == target && std::ranges::find(sites, at) == sites.end()) {
                sites.push_back(at);
            }
        }
    }
    if (sites.empty()) {
        spdlog::error("Fusion:FO76 SetBloodImpactMaterial inactive: no call to Actor::GetBloodImpactMaterial found");
        return;
    }
    static REL::Trampoline trampoline{ "FusionPapyrus_FO76" };
    trampoline.create(14 * sites.size());
    for (const auto site : sites) {
        g_bloodImpact = reinterpret_cast<BloodImpactFn>(trampoline.write_call<5>(site, &BloodImpactMaterial));
    }
    spdlog::info("Fusion:FO76 blood impact override hooked at {} call sites", sites.size());
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    // ActiveMagicEffect / ImageSpaceModifier
    vm.BindNativeMethod(kScript, "GetDuration", +[](Global, const Variable* a_effectOrModifier) -> float {
        if (auto* effect = Resolve<RE::ActiveEffect>(a_effectOrModifier, RE::BSScript::ENUM_TYPE_ID::kActiveMagicEffect)) {
            return effect->duration;
        }
        if (auto* imod = Resolve<RE::TESImageSpaceModifier>(a_effectOrModifier, RE::BSScript::GetVMTypeID<RE::TESImageSpaceModifier>())) {
            return imod->data.duration;
        }
        return 0.0f;
    });
    vm.BindNativeMethod(kScript, "GetElapsedTime", +[](Global, RE::ActiveEffect* a_effect) { return a_effect ? a_effect->elapsedSeconds : 0.0f; });
    vm.BindNativeMethod(kScript, "GetMagnitude", +[](Global, RE::ActiveEffect* a_effect) { return a_effect ? a_effect->magnitude : 0.0f; });
    vm.BindNativeMethod(kScript, "GetSpell", +[](Global, RE::ActiveEffect* a_effect) -> RE::TESForm* { return a_effect ? a_effect->spell : nullptr; });

    // Actor
    vm.BindNativeMethod(kScript, "GetCurrentUsedFurniture", +[](Global, RE::Actor* a_actor) -> RE::TESObjectREFR* {
        auto* process = a_actor ? a_actor->currentProcess : nullptr;
        return process ? process->GetOccupiedFurniture().get().get() : nullptr;
    });
    vm.BindNativeMethod(kScript, "IsInAir", +[](Global, RE::Actor* a_actor) {
        const auto* controller = CharController(a_actor);
        if (!controller) return false;
        using State = RE::hknpCharacterState::hknpCharacterStateType;
        const auto state = controller->context.m_currentState;
        return state == State::kInAir || state == State::kJumping;
    });

    // Cell
    vm.BindNativeMethod(kScript, "GetWorldXY", +[](Global, RE::TESObjectCELL* a_cell) {
        std::vector<std::int32_t> xy;
        if (const auto* coords = a_cell ? a_cell->GetCoordinates() : nullptr) xy = { coords->cellX, coords->cellY };
        return xy;
    });

    // ConstructibleObject / Form / LeveledItem / Weapon
    vm.BindNativeMethod(kScript, "GetCreatedObject", +[](Global, RE::BGSConstructibleObject* a_recipe) -> RE::TESForm* {
        return a_recipe ? a_recipe->GetCreatedItem() : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetFormWeight", +[](Global, RE::TESForm* a_form) {
        const auto* weight = a_form ? a_form->As<RE::TESWeightForm>() : nullptr;
        return weight ? weight->GetFormWeight() : 0.0f;
    });
    vm.BindNativeMethod(kScript, "HasForm", +[](Global, RE::TESLevItem* a_list, RE::TESForm* a_form) {
        if (!a_list || !a_form) return false;
        for (std::uint8_t i = 0; i < a_list->baseListCount; ++i) {
            if (a_list->leveledLists[i].form == a_form) return true;
        }
        for (std::uint8_t i = 0; i < a_list->scriptListCount; ++i) {
            if (a_list->scriptAddedLists[i] && a_list->scriptAddedLists[i]->form == a_form) return true;
        }
        return false;
    });
    vm.BindNativeMethod(kScript, "IsMelee", +[](Global, RE::TESObjectWEAP* a_weapon) { return a_weapon && a_weapon->IsMeleeWeapon(); });
    vm.BindNativeMethod(kScript, "IsRanged", +[](Global, RE::TESObjectWEAP* a_weapon) { return a_weapon && a_weapon->IsRangedWeapon(); });

    // Furniture
    vm.BindNativeMethod(kScript, "GetMarkerCount", +[](Global, RE::TESFurniture* a_furniture) {
        return a_furniture ? static_cast<std::int32_t>(a_furniture->markersArray.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "IsMarkerEnabled", +[](Global, RE::TESFurniture* a_furniture, std::int32_t a_marker) {
        return a_furniture && a_marker >= 0 && a_marker < 24 && (a_furniture->furnFlags >> a_marker & 1) != 0;
    });

    // ObjectReference
    vm.BindNativeMethod(kScript, "SetOverrideName", +[](Global, RE::TESObjectREFR* a_ref, RE::BGSMessage* a_name) {
        if (!a_ref || !a_ref->extraList) return;
        // A None message restores the base name.
        const auto* base = a_ref->GetObjectReference();
        const std::string name{ a_name ? RE::TESFullName::GetFullName(*a_name) : base ? RE::TESFullName::GetFullName(*base) : "" };
        a_ref->extraList->SetOverrideName(name.c_str());
    });
    vm.BindNativeMethod(kScript, "GetItemCountKeywords", +[](Global, RE::TESObjectREFR* a_ref, RE::BGSListForm* a_keywords, bool a_all) {
        std::int32_t total = 0;
        ForEachKeywordItem(a_ref, a_keywords, a_all, [&](RE::TESBoundObject*, std::int32_t count) { total += count; });
        return total;
    });
    vm.BindNativeMethod(kScript, "GetHighestItemCountKeywords", +[](Global, RE::TESObjectREFR* a_ref, RE::BGSListForm* a_keywords, bool a_all) {
        std::int32_t highest = 0;
        ForEachKeywordItem(a_ref, a_keywords, a_all, [&](RE::TESBoundObject*, std::int32_t count) { highest = std::max(highest, count); });
        return highest;
    });
    vm.BindNativeMethod(kScript, "GetItemFormsWithKeywords", +[](Global, RE::TESObjectREFR* a_ref, RE::BGSListForm* a_keywords, bool a_all, RE::Actor*) {
        std::vector<RE::TESForm*> forms;
        ForEachKeywordItem(a_ref, a_keywords, a_all, [&](RE::TESBoundObject* object, std::int32_t) { forms.push_back(object); });
        return forms;
    });
    vm.BindNativeMethod(kScript, "GetOutfit", +[](Global, RE::TESObjectREFR* a_ref) -> RE::BGSOutfit* {
        auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
        auto* npc = actor ? actor->GetNPC() : nullptr;
        return npc ? npc->defOutfit : nullptr;
    });

    // Game
    vm.BindNativeMethod(kScript, "GetGameSettingBool", +[](Global, std::string a_name) {
        const auto* setting = GameSetting(a_name);
        return setting && setting->GetBinary();
    });
    vm.BindNativeMethod(kScript, "GetGameSettingUInt", +[](Global, std::string a_name) {
        const auto* setting = GameSetting(a_name);
        return setting ? static_cast<std::int32_t>(setting->GetUInt()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetFormByEditorID", +[](Global, std::string a_editorID) {
        return fusionpapyrus::edid::Find(a_editorID);
    });
    vm.BindNativeMethod(kScript, "GetAllLocations", +[](Global) {
        std::vector<RE::BGSLocation*> out;
        if (auto* data = RE::TESDataHandler::GetSingleton()) {
            for (auto* location : data->GetFormArray<RE::BGSLocation>()) {
                if (location) out.push_back(location);
            }
        }
        return out;
    });
    vm.BindNativeMethod(kScript, "FindClosestActor", +[](Global, float a_x, float a_y, float a_z, float a_radius, RE::Actor* a_exclude, RE::TESObjectREFR* a_space) -> RE::Actor* {
        const RE::NiPoint3 center{ a_x, a_y, a_z };
        RE::Actor* best = nullptr;
        float bestDistance = 0.0f;
        for (auto* actor : ActorsInRadius(a_x, a_y, a_z, a_radius, a_exclude, a_space)) {
            const float distance = actor->GetPosition().GetDistance(center);
            if (!best || distance < bestDistance) best = actor, bestDistance = distance;
        }
        return best;
    });
    vm.BindNativeMethod(kScript, "FindRandomActor", +[](Global, float a_x, float a_y, float a_z, float a_radius, RE::Actor* a_exclude, RE::TESObjectREFR* a_space) -> RE::Actor* {
        const auto actors = ActorsInRadius(a_x, a_y, a_z, a_radius, a_exclude, a_space);
        if (actors.empty()) return nullptr;
        return actors[pure::RandomIntsFromSeed(static_cast<std::int32_t>(GetTickCount64()), 1, 0, static_cast<std::int32_t>(actors.size()) - 1)[0]];
    });

    // Location
    vm.BindNativeMethod(kScript, "AddKeyword", +[](Global, RE::BGSLocation* a_location, RE::BGSKeyword* a_keyword) {
        if (a_location && a_keyword && !a_location->HasKeyword(a_keyword)) a_location->AddKeyword(a_keyword);
    });
    vm.BindNativeMethod(kScript, "RemoveKeyword", +[](Global, RE::BGSLocation* a_location, RE::BGSKeyword* a_keyword) {
        if (a_location && a_keyword) a_location->RemoveKeyword(a_keyword);
    });
    vm.BindNativeMethod(kScript, "GetActors", +[](Global, RE::BGSLocation* a_location, RE::BGSKeyword* a_required, RE::BGSKeyword* a_exclude) {
        return LocationActors(a_location, a_required, a_exclude);
    });
    vm.BindNativeMethod(kScript, "CountActors", +[](Global, RE::BGSLocation* a_location, RE::BGSKeyword* a_required, RE::BGSKeyword* a_exclude) {
        return static_cast<std::int32_t>(LocationActors(a_location, a_required, a_exclude).size());
    });
    vm.BindNativeMethod(kScript, "GetParentLocations", +[](Global, RE::BGSLocation* a_location, RE::BGSKeyword* a_keyword) {
        std::vector<RE::BGSLocation*> out;
        for (auto* parent = a_location ? a_location->parentLoc : nullptr; parent; parent = parent->parentLoc) {
            if (!a_keyword || parent->HasKeyword(a_keyword)) out.push_back(parent);
        }
        return out;
    });

    // Player
    vm.BindNativeMethod(kScript, "IsInVATS", +[](Global, RE::Actor*) {
        return fusionui::fo4::menurefs::IsOpen("VATSMenu");
    });
    vm.BindNativeMethod(kScript, "ShowPerksMenu", +[](Global) {
        if (auto* queue = RE::UIMessageQueue::GetSingleton()) queue->AddMessage("LevelUpMenu", RE::UI_MESSAGE_TYPE::kShow);
    });

    // Utility
    vm.BindNativeMethod(kScript, "Now", +[](Global) { return static_cast<float>(std::time(nullptr)); });
    vm.BindNativeMethod(kScript, "NowYear", +[](Global) { return Clock(&pure::Clock::year); });
    vm.BindNativeMethod(kScript, "NowMonth", +[](Global) { return Clock(&pure::Clock::month); });
    vm.BindNativeMethod(kScript, "NowDay", +[](Global) { return Clock(&pure::Clock::day); });
    vm.BindNativeMethod(kScript, "NowDayOfWeek", +[](Global) { return Clock(&pure::Clock::dayOfWeek); });
    vm.BindNativeMethod(kScript, "NowDayOfYear", +[](Global) { return Clock(&pure::Clock::dayOfYear); });
    vm.BindNativeMethod(kScript, "NowHour", +[](Global) { return Clock(&pure::Clock::hour); });
    vm.BindNativeMethod(kScript, "NowMinute", +[](Global) { return Clock(&pure::Clock::minute); });
    vm.BindNativeMethod(kScript, "NowSecond", +[](Global) { return Clock(&pure::Clock::second); });
    vm.BindNativeMethod(kScript, "IntToHex", +[](Global, std::int32_t a_id) { return pure::IntToHex(a_id); });
    vm.BindNativeMethod(kScript, "SplitStringChars", +[](Global, std::string a_text) { return pure::SplitStringChars(a_text); });
    vm.BindNativeMethod(kScript, "RandomIntsFromSeed", +[](Global, std::int32_t a_seed, std::int32_t a_count, std::int32_t a_min, std::int32_t a_max) {
        return pure::RandomIntsFromSeed(a_seed, a_count, a_min, a_max);
    });
    vm.BindNativeMethod(kScript, "RandomFloatsFromSeed", +[](Global, std::int32_t a_seed, std::int32_t a_count, float a_min, float a_max) {
        return pure::RandomFloatsFromSeed(a_seed, a_count, a_min, a_max);
    });

    // Actor (combat, magic, blood, outfit)
    vm.BindNativeMethod(kScript, "FindRandomCombatTarget", +[](Global, RE::Actor* a_actor, float a_range) -> RE::Actor* {
        if (!a_actor) return nullptr;
        const auto at = a_actor->GetPosition();
        auto actors = ActorsInRadius(at.x, at.y, at.z, a_range, a_actor, a_actor);
        std::erase_if(actors, [&](RE::Actor* other) { return other->IsDead(false) || !a_actor->GetHostileToActor(other); });
        if (actors.empty()) return nullptr;
        return actors[pure::RandomIntsFromSeed(static_cast<std::int32_t>(GetTickCount64()), 1, 0, static_cast<std::int32_t>(actors.size()) - 1)[0]];
    });
    vm.BindNativeMethod(kScript, "SetBloodImpactMaterial", +[](Global, RE::Actor* a_actor, RE::TESForm* a_material) {
        if (!a_actor) return;
        std::scoped_lock lock{ g_bloodLock };
        if (a_material) {
            g_bloodOverrides[a_actor->GetFormID()] = a_material;
        } else {
            g_bloodOverrides.erase(a_actor->GetFormID());
        }
    });
    vm.BindNativeMethod(kScript, "DispelPotion", +[](Global, RE::Actor* a_actor, RE::AlchemyItem* a_potion) {
        bool dispelled = false;
        ForEachActiveEffect(a_actor, [&](RE::ActiveEffect* effect) {
            if (a_potion && effect->spell == a_potion) {
                REL::Relocation<void (*)(RE::ActiveEffect*, bool)> dispel{ ids::ActiveEffect::Dispel };
                dispel(effect, false);
                dispelled = true;
            }
        });
        return dispelled;
    });
    vm.BindNativeMethod(kScript, "InternalGetSleepOutfit", +[](Global, RE::Actor* a_actor) -> RE::BGSOutfit* {
        auto* npc = a_actor ? a_actor->GetNPC() : nullptr;
        return npc ? npc->sleepOutfit : nullptr;
    });

    // ObjectReference
    vm.BindNativeMethod(kScript, "GetFurnitureUsers", +[](Global, RE::TESObjectREFR* a_ref, bool a_ignoreReserved) {
        return FurnitureUsers(a_ref, -1, a_ignoreReserved);
    });
    vm.BindNativeMethod(kScript, "GetFurnitureMarkerUser", +[](Global, RE::TESObjectREFR* a_ref, std::int32_t a_marker, bool a_ignoreReserved) -> RE::Actor* {
        const auto users = a_marker < 0 ? std::vector<RE::Actor*>{} : FurnitureUsers(a_ref, a_marker, a_ignoreReserved);
        return users.empty() ? nullptr : users.front();
    });
    vm.BindNativeMethod(kScript, "GetDestructibleHealthPercent", +[](Global, RE::TESObjectREFR* a_ref) {
        const auto* base = a_ref ? a_ref->GetObjectReference() : nullptr;
        const auto* form = base ? base->As<RE::BGSDestructibleObjectForm>() : nullptr;
        if (!form || !form->data) return 0.0f;
        // BGSDestructibleObjectForm::GetMaxHealth: an actor's is its base Health, anything else the form's health.
        const auto* actor = a_ref->As<RE::Actor>();
        const float max = actor ? actor->GetBaseActorValue(*RE::ActorValue::GetSingleton()->health) : static_cast<float>(form->data->health);
        const auto* extra = a_ref->extraList ? static_cast<const ExtraObjectHealth*>(a_ref->extraList->GetByType(RE::EXTRA_DATA_TYPE::kObjectHealth)) : nullptr;
        if (!extra) return 1.0f;  // no ExtraObjectHealth = never damaged
        return max > 0.0f ? std::clamp(extra->health / max, 0.0f, 1.0f) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "InternalSetTextReplacementValue", +[](Global, RE::TESObjectREFR* a_ref, std::string a_label, float a_value) {
        auto* data = a_ref && a_ref->extraList ? a_ref->extraList->GetByType<RE::ExtraTextDisplayData>() : nullptr;
        if (!data || !data->textPairs) return;
        std::scoped_lock lock{ g_textLock };
        auto& global = g_textGlobals[{ a_ref->GetFormID(), a_label }];
        if (!global) {
            auto* factory = RE::ConcreteFormFactory<RE::TESGlobal>::GetFormFactory();
            global = factory ? factory->Create() : nullptr;
            if (!global) return;
        }
        global->value = a_value;
        for (auto& pair : *data->textPairs) {
            if (pair.first == std::string_view{ a_label }) pair.second = global;
        }
    });
    vm.BindNativeMethod(kScript, "GetActivateParents", +[](Global, RE::TESObjectREFR* a_ref) {
        std::vector<RE::TESObjectREFR*> out;
        auto* extra = a_ref && a_ref->extraList ? static_cast<ExtraActivateRef*>(a_ref->extraList->GetByType(RE::EXTRA_DATA_TYPE::kActivateRef)) : nullptr;
        if (!extra) return out;
        for (const auto* parent : extra->parents) {
            if (const auto ref = parent ? parent->ref.get() : nullptr) out.push_back(ref.get());
        }
        return out;
    });
    vm.BindNativeMethod(kScript, "GetActorCause", +[](Global, RE::TESObjectREFR* a_ref) -> RE::Actor* {
        const auto* cause = a_ref ? reinterpret_cast<const ActorCause*>(a_ref->GetActorCause()) : nullptr;
        return cause ? cause->actor.get().get() : nullptr;
    });

    // Debug
    vm.BindNativeMethod(kScript, "ExecuteLocalConsole", +[](Global, std::string a_command) {
        if (a_command.empty()) return;
        // What the console does with a typed line: compile it into a temporary SCPT and run it on the selected reference.
        auto* factory = RE::ConcreteFormFactory<RE::Script>::GetFormFactory();
        auto* script = factory ? factory->Create() : nullptr;
        if (!script) return;
        RE::ScriptCompiler compiler;
        script->SetText(a_command);
        script->CompileAndRun(&compiler, RE::COMPILER_NAME::kSystemWindow, RE::Console::GetCurrentPickREFR().get().get());
        delete script;
    });
    vm.BindNativeMethod(kScript, "AutoTestGetSelectedRefr", +[](Global) { return RE::Console::GetCurrentPickREFR().get().get(); });
    vm.BindNativeMethod(kScript, "GetNumMapMarkers", +[](Global) {
        const auto* player = RE::PlayerCharacter::GetSingleton();
        return player ? static_cast<std::int32_t>(player->currentMapMarkers.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetMapMarkerByIndex", +[](Global, std::int32_t a_index) -> RE::TESObjectREFR* {
        const auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || a_index < 0 || static_cast<std::uint32_t>(a_index) >= player->currentMapMarkers.size()) return nullptr;
        return player->currentMapMarkers[a_index].get().get();
    });
    vm.BindNativeMethod(kScript, "InternalWeaponForms", +[](Global, RE::Actor* a_actor) {
        // Form[]: an RE::TESObjectWEAP packer cannot be specialized here (the precompiled header instantiates it first).
        std::vector<RE::TESForm*> out;
        auto* inventory = a_actor ? a_actor->inventoryList : nullptr;
        if (!inventory) return out;
        RE::BSAutoReadLock lock{ inventory->rwLock };
        for (const auto& item : inventory->data) {
            if (auto* weapon = item.object ? item.object->As<RE::TESObjectWEAP>() : nullptr; weapon && out.size() < pure::kMaxArray) out.push_back(weapon);
        }
        return out;
    });

    // Perk
    vm.BindNativeMethod(kScript, "InternalPerkSwf", +[](Global, RE::BGSPerk* a_perk) { return std::string{ a_perk ? a_perk->swfFile.c_str() : "" }; });

    // ScriptObject
    vm.BindNativeMethod(kScript, "InternalTryLock", +[](Global, const Variable* a_self, std::int32_t a_id) {
        std::scoped_lock lock{ g_scriptLocks };
        return g_heldLocks.insert(LockKey(a_self, a_id)).second;
    });
    vm.BindNativeMethod(kScript, "InternalUnlock", +[](Global, const Variable* a_self, std::int32_t a_id) {
        std::scoped_lock lock{ g_scriptLocks };
        g_heldLocks.erase(LockKey(a_self, a_id));
    });

    spdlog::info("Fusion:FO76 natives bound");
    return true;
}
}
