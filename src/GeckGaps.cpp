#include "pch.h"

#include "GameIDs.h"
#include "Geck.h"
#include "GeckGaps.h"
#include "GeckGapsPure.h"
#include "Titans.h"

#include "fusionframework/CoSave.h"
#include "fusionframework/Hooks.h"

#include <atomic>
#include <cmath>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

// Fusion:Geck natives for FO3/FNV systems Fallout 4 lacks. Bound non-tasklet unless noted: they run on
// the main thread.
namespace fusionpapyrus::geck::gaps {
namespace {
using Global = std::monostate;
using RefrOrInventoryObj = RE::GameScript::RefrOrInventoryObj;
using Variable = RE::BSScript::Variable;
constexpr std::uint32_t kRecordVersion = 1;
constexpr std::uint32_t kLegacyAvRecord = 'LGAV';
constexpr std::uint32_t kOwnerHitRecord = 'OHIT';
constexpr std::uint32_t kWaterRemapRecord = 'WTRM';
constexpr std::uint32_t kActionRefRecord = 'ACTR';

RE::TESObjectREFR* RefByID(RE::TESFormID id)
{
    auto* form = id ? RE::TESForm::GetFormByID(id) : nullptr;
    return form ? form->As<RE::TESObjectREFR>() : nullptr;
}

auto VM()
{
    auto* game = RE::GameVM::GetSingleton();
    return game ? game->GetVM() : nullptr;
}

// ---- Legacy actor values ----------------------------------------------------------------------------------------

std::mutex legacyAvLock;
pure::LegacyAvs legacyAvs;

// What Papyrus Actor.ChangeAnimFaceArchetype does; the keyword stays on the reference, so the save keeps it.
void ApplyMood(RE::Actor* actor, float mood)
{
    const auto keywordID = pure::MoodFaceArchetype(mood);
    auto* keyword = keywordID ? RE::TESForm::GetFormByID<RE::BGSKeyword>(*keywordID) : nullptr;
    if (!keyword) return;
    using ChangeFaceArchetype_t = void (*)(RE::Actor*, RE::BGSKeyword*);
    static REL::Relocation<ChangeFaceArchetype_t> changeFaceArchetype{ ids::ActorChangeFaceArchetypeExpression };
    changeFaceArchetype(actor, keyword);
}

float GetLegacyActorValue(Global, RE::Actor* actor, RE::BSFixedString name)
{
    if (!actor) return 0.0F;
    const std::scoped_lock guard(legacyAvLock);
    return pure::GetLegacyAv(legacyAvs, actor->GetFormID(), name.c_str());
}

void SetLegacyActorValue(Global, RE::Actor* actor, RE::BSFixedString name, float value)
{
    if (!actor) return;
    {
        const std::scoped_lock guard(legacyAvLock);
        pure::SetLegacyAv(legacyAvs, actor->GetFormID(), name.c_str(), value);
    }
    if (pure::IsMood(name.c_str())) ApplyMood(actor, value);
}

void ModLegacyActorValue(Global, RE::Actor* actor, RE::BSFixedString name, float amount)
{
    if (!actor) return;
    float value{};
    {
        const std::scoped_lock guard(legacyAvLock);
        value = pure::ModLegacyAv(legacyAvs, actor->GetFormID(), name.c_str(), amount);
    }
    if (pure::IsMood(name.c_str())) ApplyMood(actor, value);
}

// ---- Owner hits (FNV weapon OnHit, GetOwnerLastTarget) ----------------------------------------------------------

std::mutex ownerHitLock;
// Saved: OnEquipped, where converted weapon scripts register, does not run again after a load.
std::vector<pure::OwnerHit> ownerHits;
// Aggressor -> what it hit last. Not saved: FNV forgets it with the process.
std::unordered_map<RE::TESFormID, RE::TESFormID> lastTargets;

// The script handle of an ObjectReference argument: an in-world reference's, or an inventory item's (its container and
// ExtraUniqueID). CommonLib unpacks an inventory item, which has no TESObjectREFR, only as self, so these natives take
// the argument as Var and BindItemNative declares it ObjectReference again.
std::uint64_t HandleOf(const Variable* a_item)
{
    const auto object = a_item && a_item->is<RE::BSScript::Object>() ? RE::BSScript::get<RE::BSScript::Object>(*a_item) : nullptr;
    return object ? object->GetHandle() : 0;
}

RE::TESBoundObject* ItemBase(std::uint64_t a_handle)
{
    const RefrOrInventoryObj item{ a_handle };
    if (auto* ref = item.Reference()) return ref->GetObjectReference();
    auto* inventory = item.Container() ? item.Container()->inventoryList : nullptr;
    if (!inventory || !item.UniqueID()) return nullptr;
    const RE::BSAutoReadLock guard(inventory->rwLock);
    for (auto& entry : inventory->data) {
        for (auto* stack = entry.stackData.get(); stack; stack = stack->nextStack.get()) {
            const auto* unique = stack->extra ? stack->extra->GetByType<RE::ExtraUniqueID>() : nullptr;
            if (unique && unique->uniqueID == item.UniqueID()) return entry.object;
        }
    }
    return nullptr;
}

void RegisterForOwnerHits(Global, const Variable* item, RE::Actor* owner)
{
    const auto handle = HandleOf(item);
    auto* base = handle ? ItemBase(handle) : nullptr;
    if (!owner || !base) return;
    const std::scoped_lock guard(ownerHitLock);
    pure::RegisterOwnerHit(ownerHits, { handle, owner->GetFormID(), base->GetFormID() });
}

void UnregisterForOwnerHits(Global, const Variable* item)
{
    const auto handle = HandleOf(item);
    const std::scoped_lock guard(ownerHitLock);
    pure::UnregisterOwnerHit(ownerHits, handle);
}

RE::TESObjectREFR* GetOwnerLastTarget(Global, const Variable* self)
{
    const auto handle = HandleOf(self);
    if (!handle) return nullptr;
    RE::Actor* owner = nullptr;
    RE::TESFormID target{};
    {
        const std::scoped_lock guard(ownerHitLock);
        const auto registered = pure::OwnerOf(ownerHits, handle);
        RE::TESForm* form = registered ? RE::TESForm::GetFormByID(*registered) : RefrOrInventoryObj{ handle }.Reference();
        owner = form ? form->As<RE::Actor>() : nullptr;
        if (const auto last = owner ? lastTargets.find(owner->GetFormID()) : lastTargets.end(); last != lastTargets.end()) target = last->second;
    }
    if (!owner) return nullptr;
    if (auto* ref = RefByID(target)) return ref;
    return owner->currentCombatTarget.get().get();
}

// ObjectReference.OnHit(akTarget, akAggressor, akSource, akProjectile, abPowerAttack, abSneakAttack, abBashAttack,
// abHitBlocked, apMaterial) to every script on each item.
void SendOwnerHit(const RE::TESHitEvent& a_event, const std::vector<std::uint64_t>& a_items)
{
    const auto vm = VM();
    if (!vm) return;
    const RE::NiPointer<RE::TESObjectREFR> target = a_event.target;
    const RE::NiPointer<RE::TESObjectREFR> aggressor = a_event.cause;
    auto* source = RE::TESForm::GetFormByID(a_event.sourceFormID);
    auto* projectile = RE::TESForm::GetFormByID<RE::BGSProjectile>(a_event.projectileFormID);
    const auto flag = [&](RE::HitData::Flag a_flag) { return a_event.usesHitData && a_event.hitData.flags.any(a_flag); };
    const bool power = flag(RE::HitData::Flag::kPowerAttack), sneak = flag(RE::HitData::Flag::kSneakAttack);
    const bool bash = flag(RE::HitData::Flag::kBash), blocked = flag(RE::HitData::Flag::kBlocked);
    const RE::BSFixedString material = a_event.material;
    const RE::BSTThreadScrapFunction<bool(RE::BSScrapArray<Variable>&)> arguments{ [=](RE::BSScrapArray<Variable>& out) {
        RE::BSScrapArray<Variable> values{ 9 };
        if (target) fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::TESObjectREFR>(), target.get(), values[0]);
        if (aggressor) fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::TESObjectREFR>(), aggressor.get(), values[1]);
        if (source) fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::TESForm>(), source, values[2]);
        if (projectile) fusionframework::papyrus::PackForm(*vm, RE::BSScript::GetVMTypeID<RE::BGSProjectile>(), projectile, values[3]);
        values[4] = power;
        values[5] = sneak;
        values[6] = bash;
        values[7] = blocked;
        values[8] = material;
        out = std::move(values);
        return true;
    } };
    const RE::BSTThreadScrapFunction<bool(const RE::BSTSmartPointer<RE::BSScript::Object>&)> all{ [](const auto&) { return true; } };
    auto& policy = vm->GetObjectHandlePolicy();
    for (const auto item : a_items) {
        // A sold, dropped or deleted item's handle no longer resolves; its registration goes with it.
        if (!policy.IsHandleObjectAvailable(item)) {
            const std::scoped_lock guard(ownerHitLock);
            pure::UnregisterOwnerHit(ownerHits, item);
            continue;
        }
        vm->SendEvent(item, "OnHit", arguments, all, RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor>{});
    }
}

class HitSink final : public RE::BSTEventSink<RE::TESHitEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESHitEvent& a_event, RE::BSTEventSource<RE::TESHitEvent>*) override
    {
        const auto* target = a_event.target.get();
        const auto* aggressor = a_event.cause.get();
        if (!target || !aggressor) return RE::BSEventNotifyControl::kContinue;
        std::vector<std::uint64_t> items;
        {
            const std::scoped_lock guard(ownerHitLock);
            lastTargets[aggressor->GetFormID()] = target->GetFormID();
            items = pure::OwnerHitItems(ownerHits, aggressor->GetFormID(), a_event.sourceFormID);
        }
        if (!items.empty()) SendOwnerHit(a_event, items);
        return RE::BSEventNotifyControl::kContinue;
    }
};

// ---- PlaceAtReticle ---------------------------------------------------------------------------------------------

// The crosshair ray's length when afMaxDistance is 0: past the loaded cell grid, so in practice unlimited.
constexpr float kReticleReach = 16384.0F;

constexpr std::uint64_t Layer(RE::COL_LAYER a_layer) { return 1ULL << std::to_underlying(a_layer); }

RE::TESObjectREFR* PlaceAtReticle(Global, RE::TESForm* form, std::int32_t count, float minDistance, float maxDistance)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* camera = RE::Main::WorldRootCamera();
    auto* cell = player ? player->parentCell : nullptr;
    if (!form || count < 1 || !camera || !cell || !cell->GetbhkWorld()) return nullptr;
    const auto eye = camera->world.translate;
    // FO4 keeps a camera's view direction in the first row of its world rotation.
    const auto& forward = camera->world.rotate.entry[0];
    const float reach = maxDistance > 0.0F ? maxDistance : kReticleReach;
    const RE::NiPoint3 end{ eye.x + forward.x * reach, eye.y + forward.y * reach, eye.z + forward.z * reach };
    RE::bhkPickData pick;
    pick.SetStartEnd(eye, end);
    pick.allowFailedPicks = false;
    pick.customCollideLayers = Layer(RE::COL_LAYER::kStatic) | Layer(RE::COL_LAYER::kAnimStatic) | Layer(RE::COL_LAYER::kTerrain) |
                               Layer(RE::COL_LAYER::kGround) | Layer(RE::COL_LAYER::kTrees) | Layer(RE::COL_LAYER::kProps) |
                               Layer(RE::COL_LAYER::kClutter) | Layer(RE::COL_LAYER::kClutterLarge) | Layer(RE::COL_LAYER::kDebrisLarge);
    (void)cell->Pick(pick);
    // The hit fraction in Havok units over the ray's Havok length.
    const float rayLength = pick.castQuery.m_ray.m_direction.w;
    if (pick.pickFailed || !pick.result.hitResult.val() || !(rayLength > 0.0F)) return nullptr;
    const float fraction = pick.result.fraction.val() / rayLength;
    if (!(fraction >= 0.0F && fraction <= 1.0F) || fraction * reach < minDistance) return nullptr;
    const RE::NiPoint3 at{ eye.x + (end.x - eye.x) * fraction, eye.y + (end.y - eye.y) * fraction, eye.z + (end.z - eye.z) * fraction };
    const RE::NiPoint3 angle{ 0.0F, 0.0F, player->data.angle.z };
    using PlaceAtMeHelper_t = RE::TESObjectREFR* (*)(const RE::NiPoint3&, const RE::NiPoint3&, RE::TESObjectCELL*, RE::TESWorldSpace*, RE::TESForm*,
        std::uint32_t, std::uint16_t, bool, bool, bool, RE::TESObjectREFR*);
    static REL::Relocation<PlaceAtMeHelper_t> placeAtMe{ ids::PlaceAtMeHelper };
    // As Papyrus PlaceAtMe with its defaults (not persistent, enabled, deleted when able), at the player's level.
    return placeAtMe(at, angle, cell, cell->IsExterior() ? cell->worldSpace : nullptr, form, static_cast<std::uint32_t>(count),
        static_cast<std::uint16_t>(player->GetLevel()), false, false, true, nullptr);
}

// ---- Explosives and mines ---------------------------------------------------------------------------------------

// Projectile::Manager (the AE constructor writes the same offsets): every live projectile, in three
// arrays under one spin lock.
struct ProjectileManager
{
    std::uint64_t unk00;
    RE::BSTArray<RE::Projectile*> unlimited;  // 08
    RE::BSTArray<RE::Projectile*> limited;    // 20
    RE::BSTArray<RE::Projectile*> pending;    // 38
    RE::BSSpinLock lock;                      // 50
};
static_assert(offsetof(ProjectileManager, limited) == 0x20 && offsetof(ProjectileManager, lock) == 0x50);

void DetonatePlacedExplosives(Global, RE::Actor* owner)
{
    if (!owner) return;
    static REL::Relocation<ProjectileManager**> manager{ ids::ProjectileManager };
    auto* projectiles = *manager;
    if (!projectiles) return;
    const auto shooter = owner->GetHandle().get_handle();
    const std::scoped_lock guard(projectiles->lock);
    for (auto* list : { &projectiles->unlimited, &projectiles->limited, &projectiles->pending }) {
        for (auto* projectile : *list) {
            // GrenadeProjectile::OnEnterTrigger sets the flag a mine's trigger sets: its next update explodes it.
            if (projectile && projectile->IsGrenadeProjectile() && projectile->shooter.get_handle() == shooter) projectile->OnEnterTrigger();
        }
    }
}

void DisableAllMines(Global)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* cell = player ? player->parentCell : nullptr;
    if (!cell) return;
    std::vector<RE::NiPointer<RE::TESObjectREFR>> mines;
    cell->ForEachReference([&](RE::TESObjectREFR* a_ref) {
        const auto* projectile = a_ref ? a_ref->As<RE::Projectile>() : nullptr;
        if (projectile && projectile->IsMine() && !a_ref->IsDisabled()) mines.emplace_back(a_ref);
        return RE::BSContainer::ForEachResult::kContinue;
    });
    // TESObjectREFR::Disable, what ObjectReference.Disable's functor runs; outside the cell's reference lock.
    for (const auto& mine : mines) mine->Disable();
}

// ---- Armor and difficulty ---------------------------------------------------------------------------------------

std::int32_t GetArmorRating(Global, RE::Actor* actor)
{
    if (!actor) return 0;
    using CalcArmorRating_t = float (*)(RE::Actor*);
    static REL::Relocation<CalcArmorRating_t> calcArmorRating{ RE::ID::Actor::CalcArmorRating1 };
    return static_cast<std::int32_t>(std::lround(calcArmorRating(actor)));
}

void SetHardcore(Global, bool hardcore)
{
    constexpr std::int32_t kSurvival = 6;
    constexpr std::int32_t kNormal = 2;
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player || (!hardcore && std::to_underlying(player->GetDifficultyLevel()) != kSurvival)) return;
    using SetDifficultyLevel_t = void (*)(RE::PlayerCharacter*, std::int32_t, bool, bool);
    static REL::Relocation<SetDifficultyLevel_t> setDifficultyLevel{ ids::PlayerSetDifficultyLevel };
    setDifficultyLevel(player, hardcore ? kSurvival : kNormal, false, true);
    // The settings menu re-applies worn armor after a difficulty change.
    player->WornArmorChanged(RE::BGSObjectInstance(nullptr, nullptr));
}

// ---- Water type remaps ------------------------------------------------------------------------------------------

std::shared_mutex waterLock;
std::unordered_map<RE::TESWaterForm*, RE::TESWaterForm*> waterRemaps;
std::atomic_bool hasWaterRemaps{ false };

RE::TESWaterForm* Remapped(RE::TESWaterForm* a_water)
{
    if (!a_water || !hasWaterRemaps.load(std::memory_order_relaxed)) return a_water;
    const std::shared_lock guard(waterLock);
    const auto to = waterRemaps.find(a_water);
    return to != waterRemaps.end() ? to->second : a_water;
}

using CellWaterType_t = RE::TESWaterForm* (*)(RE::TESObjectCELL*);
CellWaterType_t originalCellWaterType;
RE::TESWaterForm* CellWaterType(RE::TESObjectCELL* a_cell) { return Remapped(originalCellWaterType(a_cell)); }

using ActivatorWaterType_t = RE::TESWaterForm* (*)(const RE::TESObjectACTI*);
ActivatorWaterType_t originalActivatorWaterType;
RE::TESWaterForm* ActivatorWaterType(const RE::TESObjectACTI* a_activator) { return Remapped(originalActivatorWaterType(a_activator)); }

// Cell water comes from TESObjectCELL::GetWaterType (BGSAutoWater makes its planes from it); placed and generated water
// planes ask their activator (TESObjectACTI vtable 0x4B, read by AddWaterRefToWaterSystem).
void InstallWaterHooks()
{
    static bool installed = false;
    if (std::exchange(installed, true)) return;
    if (!fusionframework::hooks::Install({ ids::CellGetWaterType, reinterpret_cast<void*>(&CellWaterType), reinterpret_cast<void**>(&originalCellWaterType) },
            "Fusion:Geck RemapWaterType")) {
        spdlog::error("Fusion:Geck RemapWaterType cell hook unavailable; cell water keeps its type");
    }
    REL::Relocation<std::uintptr_t> activatorVtable{ RE::VTABLE::TESObjectACTI[0] };
    originalActivatorWaterType = reinterpret_cast<ActivatorWaterType_t>(activatorVtable.write_vfunc(0x4B, &ActivatorWaterType));
}

// Loaded water planes keep the water they were added with; adding them again picks up the remapped type.
void ReaddLoadedWater()
{
    auto* tes = RE::TES::GetSingleton();
    if (!tes) return;
    std::vector<RE::NiPointer<RE::TESObjectREFR>> water;
    tes->ForEachReference([&](RE::TESObjectREFR* a_ref) {
        if (a_ref && a_ref->IsWater()) water.emplace_back(a_ref);
        return RE::BSContainer::ForEachResult::kContinue;
    });
    static REL::Relocation<void (*)(RE::TESObjectREFR*)> removeWater{ ids::RemoveWaterRefFromWaterSystem };
    static REL::Relocation<void (*)(RE::TESObjectREFR*)> addWater{ ids::AddWaterRefToWaterSystem };
    for (const auto& ref : water) {
        removeWater(ref.get());
        addWater(ref.get());
    }
}

void RemapWaterType(Global, RE::TESForm* from, RE::TESForm* to)
{
    auto* fromWater = from ? from->As<RE::TESWaterForm>() : nullptr;
    auto* toWater = to ? to->As<RE::TESWaterForm>() : nullptr;
    if (!fromWater || !toWater) return;
    {
        const std::unique_lock guard(waterLock);
        if (fromWater == toWater) waterRemaps.erase(fromWater);
        else waterRemaps[fromWater] = toWater;
        hasWaterRemaps = !waterRemaps.empty();
    }
    ReaddLoadedWater();
}

// ---- Magic ------------------------------------------------------------------------------------------------------

// Script::CastImmediateOnSelfFunction, FO4's own CIOS: any magic item but an ability, through the instant caster,
// after InterruptCast, only in a loaded cell.
void CastImmediateOnSelf(Global, RE::TESObjectREFR* self, RE::TESForm* form)
{
    constexpr std::int32_t kAbility = 4;
    constexpr auto kInstant = static_cast<RE::MagicSystem::CastingSource>(3);
    auto* item = form ? form->As<RE::MagicItem>() : nullptr;
    if (!self || !item || static_cast<std::int32_t>(item->GetSpellType()) == kAbility) return;
    auto* caster = self->GetMagicCaster(kInstant);
    if (!caster) return;
    using InterruptCast_t = void (*)(RE::MagicCaster*, bool);
    static REL::Relocation<InterruptCast_t> interruptCast{ ids::MagicCasterInterruptCast };
    interruptCast(caster, false);
    // TES::IsCellLoaded(cell, true): attach queued, attaching or attached.
    const auto* cell = self->parentCell;
    if (!cell || std::to_underlying(cell->cellState) < std::to_underlying(RE::TESObjectCELL::CELL_STATE::kAttachQueued)) return;
    // MagicCaster::CastSpellImmediate(item, loadCast, target, effectiveness, hostileOnly, magnitude, blameActor): vtable
    // slot 2 of every caster on OG and AE (CommonLib has no MagicCaster layout).
    using CastSpellImmediate_t = void (*)(RE::MagicCaster*, RE::MagicItem*, bool, RE::TESObjectREFR*, float, bool, float, RE::Actor*);
    const auto castSpellImmediate = reinterpret_cast<CastSpellImmediate_t>((*reinterpret_cast<void***>(caster))[2]);
    castSpellImmediate(caster, item, false, self, 1.0F, false, 0.0F, nullptr);
}

// MagicTarget::Dispel(item, caster, except), what FO4's own Dispel command runs: every active effect of the item, from
// any caster (a null handle).
void Dispel(Global, RE::Actor* actor, RE::TESForm* form)
{
    auto* item = form ? form->As<RE::MagicItem>() : nullptr;
    if (!actor || !item) return;
    using Dispel_t = bool (*)(RE::MagicTarget*, const RE::MagicItem*, const RE::ActorHandle*, RE::ActiveEffect*);
    static REL::Relocation<Dispel_t> dispel{ ids::MagicTargetDispel };
    const RE::ActorHandle anyCaster{};
    dispel(actor, item, &anyCaster, nullptr);
}

// ---- ActionRef --------------------------------------------------------------------------------------------------

std::mutex actionLock;
// Activated reference -> what activated it.
std::unordered_map<RE::TESFormID, RE::TESFormID> actionRefs;

class ActivateSink final : public RE::BSTEventSink<RE::TESActivateEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESActivateEvent& a_event, RE::BSTEventSource<RE::TESActivateEvent>*) override
    {
        const auto* activated = a_event.objectActivated.get();
        const auto* activator = a_event.actionRef.get();
        if (activated && activator) {
            const std::scoped_lock guard(actionLock);
            actionRefs[activated->GetFormID()] = activator->GetFormID();
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};

RE::TESObjectREFR* GetActionRef(Global, RE::TESObjectREFR* self)
{
    if (!self) return nullptr;
    RE::TESFormID activator{};
    {
        const std::scoped_lock guard(actionLock);
        if (const auto it = actionRefs.find(self->GetFormID()); it != actionRefs.end()) activator = it->second;
    }
    return RefByID(activator);
}

// GECK GetWalkSpeed: the actor's current walk speed in units per second (Actor::GetWalkSpeed).
float GetWalkSpeed(Global, RE::Actor* a_actor)
{
    static REL::Relocation<float (*)(const RE::Actor*)> walkSpeed{ ids::ActorGetWalkSpeed };
    return a_actor ? walkSpeed(a_actor) : 0.0f;
}

// GECK GetIsCreatureType: Fallout 4's condition of that name always answers 0.
bool GetIsCreatureType(Global, RE::TESObjectREFR* a_self, std::int32_t a_type)
{
    return a_type >= 0 && titans::CreatureTypeOf(a_self) == a_type;
}

// ---- Registration and co-save -----------------------------------------------------------------------------------

// Binds (non-tasklet) a native whose first parameter, declared ObjectReference in Geck.psc, it takes as Var (HandleOf).
template <class Fn>
void BindItemNative(RE::BSScript::IVirtualMachine& a_vm, std::string_view a_name, Fn a_fn)
{
    auto* native = new RE::BSScript::NativeFunction(kScript, a_name, a_fn, false);
    native->descTable.entries[0].second = RE::BSScript::GetTypeInfo<RE::TESObjectREFR>().value_or(nullptr);
    if (!a_vm.BindNativeMethod(native)) spdlog::error("Fusion:Geck: {} not bound", a_name);
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "GetLegacyActorValue", GetLegacyActorValue, true, false);
    vm.BindNativeMethod(kScript, "SetLegacyActorValue", SetLegacyActorValue, false, false);
    vm.BindNativeMethod(kScript, "ModLegacyActorValue", ModLegacyActorValue, false, false);
    BindItemNative(vm, "RegisterForOwnerHits", RegisterForOwnerHits);
    BindItemNative(vm, "UnregisterForOwnerHits", UnregisterForOwnerHits);
    BindItemNative(vm, "GetOwnerLastTarget", GetOwnerLastTarget);
    vm.BindNativeMethod(kScript, "PlaceAtReticle", PlaceAtReticle, false, false);
    vm.BindNativeMethod(kScript, "DetonatePlacedExplosives", DetonatePlacedExplosives, false, false);
    vm.BindNativeMethod(kScript, "GetArmorRating", GetArmorRating, false, false);
    vm.BindNativeMethod(kScript, "SetHardcore", SetHardcore, false, false);
    vm.BindNativeMethod(kScript, "DisableAllMines", DisableAllMines, false, false);
    vm.BindNativeMethod(kScript, "RemapWaterType", RemapWaterType, false, false);
    vm.BindNativeMethod(kScript, "CastImmediateOnSelf", CastImmediateOnSelf, false, false);
    vm.BindNativeMethod(kScript, "Dispel", Dispel, false, false);
    vm.BindNativeMethod(kScript, "GetActionRef", GetActionRef, true, false);
    vm.BindNativeMethod(kScript, "GetWalkSpeed", GetWalkSpeed, true, false);
    vm.BindNativeMethod(kScript, "GetIsCreatureType", GetIsCreatureType, true, false);
    spdlog::info("Fusion:Geck gap natives bound");
    return true;
}

template <class T>
void WriteArray(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_type, const std::vector<T>& a_values, const char* a_what)
{
    if (!a_values.empty() && !a_serialization->WriteRecord(a_type, kRecordVersion, a_values.data(), static_cast<std::uint32_t>(a_values.size() * sizeof(T)))) {
        spdlog::error("Fusion:Geck: {} co-save write failed", a_what);
    }
}

template <class T>
std::optional<std::vector<T>> ReadArray(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_version, std::uint32_t a_length, const char* a_what)
{
    if (a_version != kRecordVersion || a_length % sizeof(T) != 0) {
        spdlog::error("Fusion:Geck: {} record v{} ({} bytes) unreadable", a_what, a_version, a_length);
        return std::nullopt;
    }
    std::vector<T> values(a_length / sizeof(T));
    if (a_serialization->ReadRecordData(values.data(), a_length) != a_length) return std::nullopt;
    return values;
}

void Revert()
{
    {
        const std::scoped_lock guard(legacyAvLock);
        legacyAvs.clear();
    }
    {
        const std::scoped_lock guard(ownerHitLock);
        ownerHits.clear();
        lastTargets.clear();
    }
    {
        const std::unique_lock guard(waterLock);
        waterRemaps.clear();
        hasWaterRemaps = false;
    }
    const std::scoped_lock guard(actionLock);
    actionRefs.clear();
}

void Save(const F4SE::SerializationInterface* a_serialization)
{
    {
        const std::scoped_lock guard(legacyAvLock);
        WriteArray(a_serialization, kLegacyAvRecord, pure::EncodeLegacyAvs(legacyAvs), "legacy actor value");
    }
    {
        const std::scoped_lock guard(ownerHitLock);
        WriteArray(a_serialization, kOwnerHitRecord, ownerHits, "owner hit");
    }
    {
        const std::shared_lock guard(waterLock);
        std::vector<pure::FormPair> pairs;
        for (const auto& [from, to] : waterRemaps) pairs.push_back({ from->GetFormID(), to->GetFormID() });
        WriteArray(a_serialization, kWaterRemapRecord, pairs, "water remap");
    }
    const std::scoped_lock guard(actionLock);
    std::vector<pure::FormPair> pairs;
    for (const auto& [activated, activator] : actionRefs) pairs.push_back({ activated, activator });
    WriteArray(a_serialization, kActionRefRecord, pairs, "action ref");
}

bool LoadRecord(const F4SE::SerializationInterface* a_serialization, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    switch (a_type) {
    case kLegacyAvRecord: {
        const auto bytes = ReadArray<std::byte>(a_serialization, a_version, a_length, "legacy actor value");
        pure::LegacyAvs saved;
        if (bytes && !pure::DecodeLegacyAvs(*bytes, saved)) spdlog::error("Fusion:Geck: legacy actor value record truncated");
        const std::scoped_lock guard(legacyAvLock);
        for (const auto& [key, value] : saved) {
            if (const auto actor = a_serialization->ResolveFormID(key.first)) legacyAvs[{ *actor, key.second }] = value;
        }
        return true;
    }
    case kOwnerHitRecord: {
        const auto hits = ReadArray<pure::OwnerHit>(a_serialization, a_version, a_length, "owner hit");
        const std::scoped_lock guard(ownerHitLock);
        for (const auto& hit : hits.value_or(std::vector<pure::OwnerHit>{})) {
            const auto item = a_serialization->ResolveHandle(hit.item);
            const auto owner = a_serialization->ResolveFormID(hit.owner);
            const auto weapon = a_serialization->ResolveFormID(hit.weapon);
            if (item && owner && weapon) pure::RegisterOwnerHit(ownerHits, { *item, *owner, *weapon });
        }
        return true;
    }
    case kWaterRemapRecord: {
        const auto pairs = ReadArray<pure::FormPair>(a_serialization, a_version, a_length, "water remap");
        const std::unique_lock guard(waterLock);
        for (const auto& pair : pairs.value_or(std::vector<pure::FormPair>{})) {
            const auto from = a_serialization->ResolveFormID(pair.first);
            const auto to = a_serialization->ResolveFormID(pair.second);
            auto* fromWater = from ? RE::TESForm::GetFormByID<RE::TESWaterForm>(*from) : nullptr;
            auto* toWater = to ? RE::TESForm::GetFormByID<RE::TESWaterForm>(*to) : nullptr;
            if (fromWater && toWater) waterRemaps[fromWater] = toWater;
        }
        hasWaterRemaps = !waterRemaps.empty();
        return true;
    }
    case kActionRefRecord: {
        const auto pairs = ReadArray<pure::FormPair>(a_serialization, a_version, a_length, "action ref");
        const std::scoped_lock guard(actionLock);
        for (const auto& pair : pairs.value_or(std::vector<pure::FormPair>{})) {
            const auto activated = a_serialization->ResolveFormID(pair.first);
            const auto activator = a_serialization->ResolveFormID(pair.second);
            if (activated && activator) actionRefs[*activated] = *activator;
        }
        return true;
    }
    default:
        return false;
    }
}

}

void OnGameDataReady()
{
    static bool registered = false;
    if (!std::exchange(registered, true)) {
        static HitSink hitSink;
        static ActivateSink activateSink;
        if (auto* source = RE::TESHitEvent::GetEventSource()) source->RegisterSink(&hitSink);
        else spdlog::error("Fusion:Geck: no hit event source; owner hits and GetOwnerLastTarget see nothing");
        if (auto* source = RE::TESActivateEvent::GetEventSource()) source->RegisterSink(&activateSink);
        else spdlog::error("Fusion:Geck: no activate event source; GetActionRef sees nothing");
    }
    InstallWaterHooks();
}

void Load()
{
    const auto* papyrus = F4SE::GetPapyrusInterface();
    if (!papyrus || !papyrus->Register(Register)) spdlog::error("Papyrus registration failed; Fusion:Geck gap natives unavailable");
    fusionframework::cosave::Add({ Save, LoadRecord, Revert });
}
}
