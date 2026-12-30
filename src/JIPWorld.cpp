#include "pch.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPRefMarkers.h"
#include "JIPWorldPure.h"
#include "NVSE.h"
#include "NVSEPure.h"

#include "fusionframework/Hooks.h"
#include "fusionframework/Task.h"

#include <chrono>
#include <cmath>
#include <atomic>
#include <mutex>
#include <optional>
#include <unordered_map>

// Fusion:JIP world natives: references, raycasts, projectiles, quest objectives and engine state.
// Bound non-tasklet: they read or change game state, so they run on the main thread.
namespace fusionpapyrus::jip::world {
namespace {
using Global = std::monostate;
using S = std::string;
using nvse::pure::ArrayID;
using nvse::pure::Element;
using RE::NiPoint3;
using RE::TESObjectREFR;

constexpr float kDegrees = 0.017453292F;
constexpr float kDefaultReach = 50000.0F;

ArrayID MakeArray(const std::vector<Element>& a_values)
{
    std::scoped_lock lock(nvse::ArrayLock());
    return nvse::Arrays().FromValues(a_values);
}

// ---------------------------------------------------------------------------------------------------------
// Quests
// ---------------------------------------------------------------------------------------------------------

// The alias that is the aiIndex-th target of objective aiObjective (FO4 objective targets are aliases), or -1.
std::int32_t GetObjectiveTargetAlias(Global, RE::TESQuest* a_quest, std::int32_t a_objective, std::int32_t a_index)
{
    if (!a_quest || a_index < 0) return -1;
    for (const auto* objective : a_quest->objectives) {
        if (!objective || objective->index != a_objective) continue;
        if (static_cast<std::uint32_t>(a_index) >= objective->numTargets || !objective->targets[a_index]) return -1;
        return static_cast<std::int32_t>(objective->targets[a_index]->targetAlias);
    }
    return -1;
}

bool MarkQuestFailed(Global, RE::TESQuest* a_quest)
{
    if (!a_quest) return false;
    a_quest->data.flags |= std::to_underlying(RE::QuestFlag::kFailed);
    return true;
}

// ---------------------------------------------------------------------------------------------------------
// References
// ---------------------------------------------------------------------------------------------------------

bool SetReferenceFlag(Global, TESObjectREFR* a_ref, std::int32_t a_flag, std::int32_t a_value)
{
    if (!a_ref || a_flag == 0) return false;
    a_ref->formFlags = pure::WithBits<std::uint32_t>(a_ref->formFlags, static_cast<std::uint32_t>(a_flag), a_value != 0);
    return true;
}

bool SetRefName(Global, TESObjectREFR* a_ref, S a_name)
{
    auto* extras = a_ref ? a_ref->extraList.get() : nullptr;
    if (!extras) return false;
    if (a_name.empty()) extras->RemoveExtra<RE::ExtraTextDisplayData>();
    else extras->SetOverrideName(a_name.c_str());
    return true;
}

ArrayID GetEnableChildren(Global, TESObjectREFR* a_parent)
{
    if (!a_parent) return 0;
    using GetEnableStateParentFn = RE::ObjectRefHandle* (*)(const TESObjectREFR*, RE::ObjectRefHandle*);
    static REL::Relocation<GetEnableStateParentFn> getEnableStateParent{ ids::GetEnableStateParent };
    std::vector<Element> children;
    if (auto* tes = RE::TES::GetSingleton()) {
        tes->ForEachReference([&](TESObjectREFR* a_ref) {
            RE::ObjectRefHandle parent;
            getEnableStateParent(a_ref, &parent);
            if (a_ref != a_parent && parent.get().get() == a_parent) children.emplace_back(nvse::pure::FormRef{ a_ref->GetFormID() });
            return RE::BSContainer::ForEachResult::kContinue;
        });
    }
    return children.empty() ? 0 : MakeArray(children);
}

bool ToggleObjectCollision(Global, TESObjectREFR* a_ref, std::int32_t a_state)
{
    auto* root = a_ref ? a_ref->Get3D() : nullptr;
    if (!root) return false;
    RE::bhkWorld::EnableCollision(root, a_state != 0, true, false);
    return true;
}

// Speed, or one axis' component ("X", "Y", "Z") of the reference's linear velocity.
float GetObjectVelocity(Global, TESObjectREFR* a_ref, S a_axis)
{
    if (!a_ref) return 0.0F;
    NiPoint3 velocity;
    a_ref->GetLinearVelocity(velocity);
    if (a_axis.empty()) return std::sqrt(velocity.x * velocity.x + velocity.y * velocity.y + velocity.z * velocity.z);
    switch (std::toupper(static_cast<unsigned char>(a_axis[0]))) {
    case 'X': return velocity.x;
    case 'Y': return velocity.y;
    case 'Z': return velocity.z;
    default: return 0.0F;
    }
}

// ---------------------------------------------------------------------------------------------------------
// Raycasts
// ---------------------------------------------------------------------------------------------------------

struct Hit
{
    NiPoint3 at;
    float distance;
};

std::optional<Hit> Cast(RE::TESObjectCELL* a_cell, const NiPoint3& a_from, const NiPoint3& a_direction, float a_reach, std::int32_t a_fnvLayer)
{
    if (!a_cell || !a_cell->GetbhkWorld() || !(a_reach > 0.0F)) return std::nullopt;
    const NiPoint3 end{ a_from.x + a_direction.x * a_reach, a_from.y + a_direction.y * a_reach, a_from.z + a_direction.z * a_reach };
    RE::bhkPickData pick;
    pick.SetStartEnd(a_from, end);
    pick.allowFailedPicks = false;
    pick.customCollideLayers = pure::PickMask(a_fnvLayer);
    (void)a_cell->Pick(pick);
    // The hit fraction in Havok units over the ray's Havok length (as PlaceAtReticle).
    const float rayLength = pick.castQuery.m_ray.m_direction.w;
    if (pick.pickFailed || !pick.result.hitResult.val() || !(rayLength > 0.0F)) return std::nullopt;
    const float fraction = pick.result.fraction.val() / rayLength;
    if (!(fraction >= 0.0F && fraction <= 1.0F)) return std::nullopt;
    return Hit{ { a_from.x + (end.x - a_from.x) * fraction, a_from.y + (end.y - a_from.y) * fraction, a_from.z + (end.z - a_from.z) * fraction },
        fraction * a_reach };
}

// From the reference's (or its NIF node's) position along its forward (+Y) axis, turned a_rotZ degrees about Z. A
// reference with no 3D shoots along its heading.
bool RayOrigin(TESObjectREFR* a_ref, const S& a_node, float a_rotZ, NiPoint3& a_from, NiPoint3& a_direction)
{
    if (!a_ref || !a_ref->parentCell) return false;
    auto* root = a_ref->Get3D();
    auto* node = root && !a_node.empty() ? root->GetObjectByName(RE::BSFixedString(a_node)) : root;
    if (!a_node.empty() && !node) return false;
    NiPoint3 forward;
    if (node) {
        a_from = node->world.translate;
        // FO4 keeps a node's local axes in the rows of its rotation, so CommonLib's operator* would turn the wrong way.
        const auto& y = node->world.rotate.entry[1];
        forward = { y.x, y.y, y.z };
    } else {
        a_from = a_ref->GetPosition();
        const auto angle = a_ref->data.angle;
        forward = { std::sin(angle.z) * std::cos(angle.x), std::cos(angle.z) * std::cos(angle.x), -std::sin(angle.x) };
    }
    const float turn = a_rotZ * kDegrees;
    a_direction = { forward.x * std::cos(turn) - forward.y * std::sin(turn), forward.x * std::sin(turn) + forward.y * std::cos(turn), forward.z };
    return true;
}

// The hit position, or empty. JIP writes it into three script variables and returns whether it hit; Papyrus
// returns x, y, z (empty on a miss).
std::vector<float> GetRayCastPos(Global, TESObjectREFR* a_ref, float a_rotZ, std::int32_t a_layer, S a_node, float a_maxRange)
{
    NiPoint3 from, direction;
    if (!RayOrigin(a_ref, a_node, a_rotZ, from, direction)) return {};
    const auto hit = Cast(a_ref->parentCell, from, direction, a_maxRange > 0.0F ? a_maxRange : kDefaultReach, a_layer);
    if (!hit) return {};
    return { hit->at.x, hit->at.y, hit->at.z };
}

// 1 when the ray hits something, else 0. FO4 keeps materials on BGSMaterialType forms, not FNV's small ids.
std::int32_t GetRayCastMaterial(Global, TESObjectREFR* a_ref, std::int32_t a_layer, S a_node)
{
    NiPoint3 from, direction;
    if (!RayOrigin(a_ref, a_node, 0.0F, from, direction)) return 0;
    return Cast(a_ref->parentCell, from, direction, kDefaultReach, a_layer) ? 1 : 0;
}

std::optional<Hit> Reticle(std::int32_t a_layer, float a_maxRange)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* camera = RE::Main::WorldRootCamera();
    if (!player || !camera) return std::nullopt;
    const auto eye = camera->world.translate;
    // FO4 keeps a camera's view direction in the first row of its world rotation.
    const auto& forward = camera->world.rotate.entry[0];
    return Cast(player->parentCell, eye, { forward.x, forward.y, forward.z }, a_maxRange > 0.0F ? a_maxRange : kDefaultReach, a_layer);
}

ArrayID GetReticlePos(Global, std::int32_t a_layer, float a_maxRange)
{
    const auto hit = Reticle(a_layer, a_maxRange);
    if (!hit) return 0;
    return MakeArray({ static_cast<double>(hit->at.x), static_cast<double>(hit->at.y), static_cast<double>(hit->at.z) });
}

float GetReticleRange(Global, std::int32_t a_layer, float a_maxRange, std::int32_t)
{
    const auto hit = Reticle(a_layer, a_maxRange);
    return hit ? hit->distance : -1.0F;
}

// The height of the terrain (or any static surface the ground ray meets) at x, y in the player's loaded cells.
float GetTerrainHeight(Global, float a_x, float a_y)
{
    constexpr float kSky = 30000.0F;
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!player) return 0.0F;
    const auto hit = Cast(player->parentCell, { a_x, a_y, kSky }, { 0.0F, 0.0F, -1.0F }, 2.0F * kSky, 13);
    return hit ? hit->at.z : 0.0F;
}

// ---------------------------------------------------------------------------------------------------------
// Projectiles
// ---------------------------------------------------------------------------------------------------------

RE::Projectile* ProjectileOf(TESObjectREFR* a_ref) { return a_ref ? a_ref->IsProjectile() : nullptr; }

TESObjectREFR* GetProjectileRefSource(Global, TESObjectREFR* a_ref)
{
    const auto* projectile = ProjectileOf(a_ref);
    return projectile ? projectile->shooter.get().get() : nullptr;
}

bool SetProjectileRefSource(Global, TESObjectREFR* a_ref, TESObjectREFR* a_source)
{
    auto* projectile = ProjectileOf(a_ref);
    if (!projectile) return false;
    projectile->shooter = a_source ? a_source->GetHandle() : RE::ObjectRefHandle{};
    return true;
}

RE::TESForm* GetProjectileRefWeapon(Global, TESObjectREFR* a_ref)
{
    const auto* projectile = ProjectileOf(a_ref);
    return projectile ? projectile->weaponSource.object : nullptr;
}

bool SetProjectileRefWeapon(Global, TESObjectREFR* a_ref, RE::TESForm* a_weapon)
{
    auto* projectile = ProjectileOf(a_ref);
    auto* weapon = a_weapon ? a_weapon->As<RE::TESObjectWEAP>() : nullptr;
    if (!projectile || !weapon) return false;
    projectile->weaponSource.object = weapon;
    projectile->weaponSource.instanceData.reset();
    return true;
}

// What the projectile's first impact hit.
TESObjectREFR* GetProjectileRefImpactRef(Global, TESObjectREFR* a_ref)
{
    const auto* projectile = ProjectileOf(a_ref);
    if (!projectile || projectile->impacts.empty()) return nullptr;
    return projectile->impacts.front().collidee.get().get();
}

bool SetDetonationTimer(Global, TESObjectREFR* a_ref, float a_seconds)
{
    auto* projectile = ProjectileOf(a_ref);
    if (!projectile) return false;
    projectile->explosionTimer = pure::DetonationTimer(a_seconds);
    return true;
}

// ---------------------------------------------------------------------------------------------------------
// Engine state
// ---------------------------------------------------------------------------------------------------------

std::int32_t GetPCDetectionState(Global)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* lists = RE::ProcessLists::GetSingleton();
    if (!player || !lists) return 0;
    std::uint32_t lineOfSight = 0;
    const int level = lists->RequestHighestDetectionLevelAgainstActor(player, lineOfSight);
    return pure::DetectionState(level, lineOfSight, player->IsInCombat());
}

bool SetGameDifficulty(Global, std::int32_t a_difficulty)
{
    const auto level = pure::Difficulty(a_difficulty);
    auto* player = RE::PlayerCharacter::GetSingleton();
    if (!level || !player) return false;
    using SetDifficultyLevel_t = void (*)(RE::PlayerCharacter*, std::int32_t, bool, bool);
    static REL::Relocation<SetDifficultyLevel_t> setDifficultyLevel{ ids::PlayerSetDifficultyLevel };
    setDifficultyLevel(player, *level, false, true);
    return true;
}

float GetGlobalTimeMultiplier(Global) { return RE::BSTimer::QGlobalTimeMultiplier(); }

// The container's respawn flag: a form flag of the base CONT (a reference stands for its base), so every reference to it follows.
bool SetContainerRespawns(Global, std::int32_t a_state, RE::TESForm* a_container)
{
    if (const auto* ref = a_container ? a_container->As<TESObjectREFR>() : nullptr) a_container = ref->GetObjectReference();
    auto* container = a_container ? a_container->As<RE::TESObjectCONT>() : nullptr;
    if (!container) return false;
    container->data.contFlags = pure::WithBits<std::int8_t>(container->data.contFlags, std::to_underlying(RE::TESObjectCONT::Flags::kRespawn), a_state != 0);
    return true;
}

std::int32_t GetNoteRead(Global, RE::TESForm* a_note)
{
    const auto* note = a_note ? a_note->As<RE::BGSNote>() : nullptr;
    return note && note->hasBeenRead ? 1 : 0;
}

// Only mode 0 (god mode) has an FO4 counterpart that is readable; the other FNV debug toggles read 0.
std::int32_t GetDebugModeState(Global, std::int32_t a_mode)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    return a_mode == 0 && player && player->IsGodMode() ? 1 : 0;
}

// 1 when the player's cell differs from the one the last call saw (JIP: the player changed cell since last frame).
std::int32_t GetPCMovedCell(Global)
{
    static std::atomic<RE::TESFormID> lastCell{ 0 };
    const auto* player = RE::PlayerCharacter::GetSingleton();
    const RE::TESFormID now = player && player->parentCell ? player->parentCell->GetFormID() : 0;
    const auto before = lastCell.exchange(now);
    return before != 0 && before != now ? 1 : 0;
}

bool RefHasMapMarker(Global, TESObjectREFR* a_ref)
{
    // Some New Vegas mods remove an AddRefMapMarker vehicle marker only behind `if rRef.RefHasMapMarker`.
    return a_ref && ((a_ref->extraList && a_ref->extraList->HasType<RE::ExtraMapMarker>()) || refmarkers::Has(a_ref));
}

// A marker's name replaces its location name.
bool SetMapMarkerName(Global, TESObjectREFR* a_ref, S a_name)
{
    const auto* extra = a_ref && a_ref->extraList ? a_ref->extraList->GetByType<RE::ExtraMapMarker>() : nullptr;
    auto* data = extra ? extra->mapMarkerData : nullptr;
    if (!data) return false;
    data->fullName = std::string_view(a_name);
    data->flags.reset(RE::MapMarkerData::Flag::kUseLocationName);
    return true;
}

// ---------------------------------------------------------------------------------------------------------
// SynchronizePosition: each frame the subject (the player when None) is put at the target's NIF node.
// ---------------------------------------------------------------------------------------------------------

struct Sync
{
    RE::TESFormID target{ 0 };
    S node;
    float offset{ 0.0F };
};

std::mutex g_syncLock;
std::unordered_map<RE::TESFormID, Sync> g_syncs;  // subject -> sync

bool SynchronizePosition(Global, TESObjectREFR* a_subject, TESObjectREFR* a_target, std::int32_t, float a_offset, S a_node)
{
    auto* player = RE::PlayerCharacter::GetSingleton();
    auto* subject = a_subject ? a_subject : player;
    if (!subject) return false;
    const std::scoped_lock lock(g_syncLock);
    if (!a_target) {
        g_syncs.erase(subject->GetFormID());
        return true;
    }
    g_syncs[subject->GetFormID()] = Sync{ a_target->GetFormID(), std::move(a_node), a_offset };
    return true;
}

void TickSyncs()
{
    std::vector<std::pair<RE::TESFormID, Sync>> syncs;
    {
        const std::scoped_lock lock(g_syncLock);
        syncs.assign(g_syncs.begin(), g_syncs.end());
    }
    // Per subject: the target's 3D root the named node was found under, and that node. Both are held, so a root
    // address cannot be reused by another tree; a different root (reloaded 3D) or a changed node name re-resolves.
    struct NodeCache
    {
        RE::NiPointer<RE::NiAVObject> root;
        RE::NiPointer<RE::NiAVObject> node;
        S name;
    };
    static std::unordered_map<RE::TESFormID, NodeCache> nodes;  // main thread only
    std::erase_if(nodes, [&](const auto& entry) { return std::ranges::none_of(syncs, [&](const auto& s) { return s.first == entry.first; }); });
    for (const auto& [subjectID, sync] : syncs) {
        auto* subject = RE::TESForm::GetFormByID<TESObjectREFR>(subjectID);
        auto* target = RE::TESForm::GetFormByID<TESObjectREFR>(sync.target);
        if (!subject || !target) continue;
        auto* root = target->Get3D();
        RE::NiAVObject* node = root;
        if (root && !sync.node.empty()) {
            auto& cache = nodes[subjectID];
            if (cache.root.get() != root || cache.name != sync.node) {
                cache.root.reset(root);
                cache.name = sync.node;
                cache.node.reset(root->GetObjectByName(RE::BSFixedString(sync.node)));
            }
            node = cache.node.get();
        }
        NiPoint3 at = node ? node->world.translate : target->GetPosition();
        at.z += sync.offset;
        if (auto* actor = subject->As<RE::Actor>()) actor->SetPosition(at, true);
        else subject->SetLocationOnReference(at);
    }
}

bool HasSyncs()
{
    const std::scoped_lock lock(g_syncLock);
    return !g_syncs.empty();
}

// ---------------------------------------------------------------------------------------------------------
// Contacts and movement
// ---------------------------------------------------------------------------------------------------------

RE::bhkCharacterController* CharController(RE::Actor* a_actor)
{
    auto* process = a_actor ? a_actor->currentProcess : nullptr;
    auto* middle = process ? process->middleHigh : nullptr;
    return middle ? middle->charController.get() : nullptr;
}

// What the actor's character controller touches now (its current collisions, ground included), as JIP reads the
// controller's contact bodies. FO4 keeps no contact list on a plain rigid body, so a non-actor has none.
std::vector<TESObjectREFR*> ContactRefs(TESObjectREFR* a_ref)
{
    std::vector<TESObjectREFR*> refs;
    auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
    auto* controller = CharController(actor);
    auto* world = actor && actor->parentCell ? actor->parentCell->GetbhkWorld() : nullptr;
    const auto* worldNP = world ? world->m_worldNP.get() : nullptr;
    if (!controller || !worldNP) return refs;
    RE::BSScrapArray<const RE::hknpBody*> bodies;
    controller->GetCurrentCollisionsImpl(bodies);
    using FindBodyIdRef_t = TESObjectREFR* (*)(const RE::hknpBSWorld*, std::uint32_t);
    static REL::Relocation<FindBodyIdRef_t> findBodyIdRef{ ids::FindBodyIdRef };
    for (const auto* body : bodies) {
        auto* ref = body ? findBodyIdRef(worldNP, body->m_id.m_value) : nullptr;
        if (ref && ref != a_ref && std::ranges::find(refs, ref) == refs.end()) refs.push_back(ref);
    }
    return refs;
}

// akTarget is a reference or a form list of references.
std::int32_t GetHasContact(Global, TESObjectREFR* a_ref, RE::TESForm* a_target)
{
    if (!a_target) return 0;
    const auto* list = a_target->As<RE::BGSListForm>();
    for (const auto* ref : ContactRefs(a_ref)) {
        if (ref == a_target || (list && list->ContainsItem(ref))) return 1;
    }
    return 0;
}

ArrayID GetContactRefs(Global, TESObjectREFR* a_ref)
{
    std::vector<Element> refs;
    for (const auto* ref : ContactRefs(a_ref)) refs.emplace_back(nvse::pure::FormRef{ ref->GetFormID() });
    return refs.empty() ? 0 : MakeArray(refs);
}

std::int32_t IsAnimPlayingEx(Global, TESObjectREFR* a_ref, std::int32_t a_category, std::int32_t a_subType, std::int32_t a_flags, std::int32_t)
{
    auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
    if (!actor) return 0;
    NiPoint3 velocity;
    actor->GetLinearVelocity(velocity);
    const float heading = actor->data.angle.z;
    pure::Motion motion;
    motion.forward = velocity.x * std::sin(heading) + velocity.y * std::cos(heading);
    motion.right = velocity.x * std::cos(heading) - velocity.y * std::sin(heading);
    // ActorState moveMode: 0x80 running, 0x100 sprinting (ActorState::GetRunning / DoGetSprinting).
    motion.fast = (actor->moveMode & 0x180) != 0;
    if (const auto* controller = CharController(actor)) {
        using State = RE::hknpCharacterState::hknpCharacterStateType;
        const auto state = controller->context.m_currentState;
        motion.airborne = state == State::kInAir || state == State::kJumping;
    }
    return pure::AnimPlaying(a_category, a_subType, a_flags, motion) ? 1 : 0;
}

// ---------------------------------------------------------------------------------------------------------
// Engine toggles, packages, fast travel
// ---------------------------------------------------------------------------------------------------------

std::atomic<bool> g_cameraCollision{ true };
std::atomic<bool> g_noMovementCombat{ false };

using HandleCameraCollision_t = void (*)(void*, RE::NiAVObject*);
HandleCameraCollision_t g_handleCameraCollision{ nullptr };

void HandleCameraCollision(void* a_state, RE::NiAVObject* a_bone)
{
    if (g_cameraCollision) g_handleCameraCollision(a_state, a_bone);
}

// Returns the state before the call; aiEnable -1 only reads it.
std::int32_t ToggleCameraCollision(Global, std::int32_t a_enable)
{
    const bool before = a_enable < 0 ? g_cameraCollision.load() : g_cameraCollision.exchange(a_enable != 0);
    return before ? 1 : 0;
}

// JIP's mode makes FNV's "player movement controls disabled" test read false where combat asks it. FO4 combat never
// asks (no combat caller of BSInputEnableManager::UserEventEnabled), so the mode is FO4's behaviour already.
std::int32_t ToggleNoMovementCombat(Global, std::int32_t a_enable)
{
    const bool before = a_enable < 0 ? g_noMovementCombat.load() : g_noMovementCombat.exchange(a_enable != 0);
    return before ? 1 : 0;
}

bool SetPackageFlag(Global, RE::TESForm* a_package, std::int32_t a_flag, std::int32_t a_value)
{
    auto* package = a_package ? a_package->As<RE::TESPackage>() : nullptr;
    const auto mask = pure::Fo4PackageFlag(a_flag);
    if (!package || mask == 0) return false;
    package->data.packFlags = pure::WithBits<std::uint32_t>(package->data.packFlags, mask, a_value != 0);
    return true;
}

std::atomic<std::uint64_t> g_fastTravels{ 0 };
std::mutex g_informedLock;
pure::FastTravelInformed g_informed;

using FastTravel_t = void (*)(RE::PlayerCharacter*, TESObjectREFR*, void*);
FastTravel_t g_fastTravel{ nullptr };

void FastTravel(RE::PlayerCharacter* a_player, TESObjectREFR* a_marker, void* a_target)
{
    g_fastTravel(a_player, a_marker, a_target);
    ++g_fastTravels;
}

// akCaller is the calling quest or reference (JIP's informed object); None reads 0.
std::int32_t GetPCFastTravelled(Global, RE::TESForm* a_caller)
{
    if (!a_caller) return 0;
    const std::scoped_lock lock(g_informedLock);
    return g_informed.Query(a_caller->GetFormID(), g_fastTravels.load()) ? 1 : 0;
}

class LoadGameSink final : public RE::BSTEventSink<RE::TESLoadGameEvent>
{
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESLoadGameEvent&, RE::BSTEventSource<RE::TESLoadGameEvent>*) override
    {
        const std::scoped_lock lock(g_informedLock);
        g_informed.Clear();
        return RE::BSEventNotifyControl::kContinue;
    }
};
LoadGameSink g_loadGameSink;

void InstallHooks()
{
    if (!fusionframework::hooks::Install({ ids::ThirdPersonHandleCameraCollision, reinterpret_cast<void*>(&HandleCameraCollision),
            reinterpret_cast<void**>(&g_handleCameraCollision) }, "Fusion:JIP ToggleCameraCollision")) {
        spdlog::error("Fusion:JIP: camera collision hook unavailable; ToggleCameraCollision keeps collision on");
    }
    if (!fusionframework::hooks::Install({ ids::PlayerFastTravel, reinterpret_cast<void*>(&FastTravel), reinterpret_cast<void**>(&g_fastTravel) },
            "Fusion:JIP GetPCFastTravelled")) {
        spdlog::error("Fusion:JIP: fast-travel hook unavailable; GetPCFastTravelled reads 0");
    }
    if (auto* source = RE::TESLoadGameEvent::GetEventSource()) source->RegisterSink(&g_loadGameSink);
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "GetObjectiveTargetAlias", GetObjectiveTargetAlias, false, false);
    vm.BindNativeMethod(kScript, "MarkQuestFailed", MarkQuestFailed, false, false);
    vm.BindNativeMethod(kScript, "SetReferenceFlag", SetReferenceFlag, false, false);
    vm.BindNativeMethod(kScript, "SetRefName", SetRefName, false, false);
    vm.BindNativeMethod(kScript, "GetEnableChildren", GetEnableChildren, false, false);
    vm.BindNativeMethod(kScript, "ToggleObjectCollision", ToggleObjectCollision, false, false);
    vm.BindNativeMethod(kScript, "GetObjectVelocity", GetObjectVelocity, false, false);
    vm.BindNativeMethod(kScript, "GetRayCastPos", GetRayCastPos, false, false);
    vm.BindNativeMethod(kScript, "GetRayCastMaterial", GetRayCastMaterial, false, false);
    vm.BindNativeMethod(kScript, "GetReticlePos", GetReticlePos, false, false);
    vm.BindNativeMethod(kScript, "GetReticleRange", GetReticleRange, false, false);
    vm.BindNativeMethod(kScript, "GetTerrainHeight", GetTerrainHeight, false, false);
    vm.BindNativeMethod(kScript, "GetProjectileRefSource", GetProjectileRefSource, false, false);
    vm.BindNativeMethod(kScript, "SetProjectileRefSource", SetProjectileRefSource, false, false);
    vm.BindNativeMethod(kScript, "GetProjectileRefWeapon", GetProjectileRefWeapon, false, false);
    vm.BindNativeMethod(kScript, "SetProjectileRefWeapon", SetProjectileRefWeapon, false, false);
    vm.BindNativeMethod(kScript, "GetProjectileRefImpactRef", GetProjectileRefImpactRef, false, false);
    vm.BindNativeMethod(kScript, "SetDetonationTimer", SetDetonationTimer, false, false);
    vm.BindNativeMethod(kScript, "GetPCDetectionState", GetPCDetectionState, false, false);
    vm.BindNativeMethod(kScript, "SetGameDifficulty", SetGameDifficulty, false, false);
    vm.BindNativeMethod(kScript, "GetGlobalTimeMultiplier", GetGlobalTimeMultiplier, false, false);
    vm.BindNativeMethod(kScript, "SetContainerRespawns", SetContainerRespawns, false, false);
    vm.BindNativeMethod(kScript, "GetNoteRead", GetNoteRead, false, false);
    vm.BindNativeMethod(kScript, "GetDebugModeState", GetDebugModeState, false, false);
    vm.BindNativeMethod(kScript, "RefHasMapMarker", RefHasMapMarker, false, false);
    vm.BindNativeMethod(kScript, "SetMapMarkerName", SetMapMarkerName, false, false);
    vm.BindNativeMethod(kScript, "GetPCMovedCell", GetPCMovedCell, false, false);
    vm.BindNativeMethod(kScript, "SynchronizePosition", SynchronizePosition, false, false);
    vm.BindNativeMethod(kScript, "GetHasContact", GetHasContact, false, false);
    vm.BindNativeMethod(kScript, "GetContactRefs", GetContactRefs, false, false);
    vm.BindNativeMethod(kScript, "IsAnimPlayingEx", IsAnimPlayingEx, false, false);
    vm.BindNativeMethod(kScript, "ToggleCameraCollision", ToggleCameraCollision, false, false);
    vm.BindNativeMethod(kScript, "ToggleNoMovementCombat", ToggleNoMovementCombat, false, false);
    vm.BindNativeMethod(kScript, "SetPackageFlag", SetPackageFlag, false, false);
    vm.BindNativeMethod(kScript, "GetPCFastTravelled", GetPCFastTravelled, false, false);

    static std::once_flag ticker;
    std::call_once(ticker, [] {
        fusionframework::task::Every(std::chrono::milliseconds(16), HasSyncs, TickSyncs);
        InstallHooks();
    });
    spdlog::info("Fusion:JIP world natives bound");
    return true;
}
}
