#include "pch.h"

#include "GameIDs.h"
#include "Settings.h"
#include "Skyrim.h"
#include "SkyrimCartPure.h"
#include "fusionframework/PlayerUpdate.h"

#include <RE/N/NiUpdateData.h>

#include <array>
#include <atomic>
#include <utility>
#include <vector>

// ObjectReference.TetherToHorse and Skyrim's Actor.SetVehicle on a cart (the Helgen ride). Fallout 4 still declares the
// first and runs nothing for it, and its SetVehicle only records a horse on the actor. Skyrim joins cart and horse with a
// Havok constraint; here the cart is keyframed and driven by its horse, so it cannot tip, jam or fall behind.
namespace fusionpapyrus::skyrim::cart {
namespace {
using Global = std::monostate;

constexpr std::uint32_t kMotionKeyframed = 2;  // ObjectReference.Motion_Keyframed, hknpMotionPropertiesId's preset
// CameraCaster::GetCollisionGroup(). Bodies of one group ignore each other: cart, horse, riders and the camera's casts.
constexpr std::uint32_t kGroup = 9;
constexpr std::uint32_t kNoGroup = 0xFFFF'FFFF;
// The sitting clips place the body from the cart's origin, so a rider stands there; first person shows no such clip,
// and the player is placed where CartPrisonerCIdle has the head instead. FO4's standing eye is about 120 up.
constexpr Vec kPlayerView{ -15.0F, -108.0F, 60.0F };
// The seat faces across the cart; MQ101's SetSittingRotation(-55) turns the view from there to Ralof. FO4 has no seat here.
constexpr float kPlayerFacing = (90.0F - 55.0F) * 3.14159265F / 180.0F;
constexpr Vec kBehind{ 0.0F, -330.0F, 20.0F };  // where the prisoners' exit clips end
constexpr float kLeft = 280.0F;                 // a rider this far from a parked cart's origin is clear of its body

struct Tow
{
    RE::ObjectRefHandle cart;
    RE::ObjectRefHandle horse;
    float hitch{};
    float rearZ{};
    float turned{};  // this frame's change of heading
    float pitch{};
    bool placed{};
    bool parked{};              // a script keyframed it: the horse no longer pulls
    const void* grouped{};      // the 3D whose bodies are in kGroup
    std::array<int, 2> grid{};  // the exterior cell it was last filed in
    float frontRolled{}, backRolled{};  // the wheels' turn, radians
};

struct Rider
{
    RE::ObjectRefHandle actor;
    RE::ObjectRefHandle cart;
    std::uint32_t savedGroup{ kNoGroup };
    bool leaves{};
    bool faced{};  // the player's view was turned to the other riders once
};

std::mutex lock;
std::vector<Tow> tows;
std::vector<Rider> riders;
std::atomic<bool> any{ false };
std::atomic<bool> playerClimbedDown{ false };

using GraphProcess = RE::BSEventNotifyControl (*)(RE::BSAnimationGraphManager*, const RE::BSAnimationGraphEvent&, RE::BSTEventSource<RE::BSAnimationGraphEvent>*);
GraphProcess graphProcess{};

RE::NiPoint3 ToNi(Vec a_v) { return { a_v.x, a_v.y, a_v.z }; }
Vec FromNi(const RE::NiPoint3& a_v) { return { a_v.x, a_v.y, a_v.z }; }

// FO4 applies NiMatrix3 transposed against CommonLib's operator*: each row is one of the object's axes in the world.
RE::NiMatrix3 Rows(Vec a_right, Vec a_ahead, Vec a_up)
{
    RE::NiMatrix3 m;
    m[0] = { a_right.x, a_right.y, a_right.z, 0.0F };
    m[1] = { a_ahead.x, a_ahead.y, a_ahead.z, 0.0F };
    m[2] = { a_up.x, a_up.y, a_up.z, 0.0F };
    return m;
}

RE::NiMatrix3 Facing(float a_heading, float a_pitch)
{
    const auto axis = [&](Vec a_local) { return ToWorld({}, a_heading, a_pitch, a_local); };
    return Rows(axis({ 1, 0, 0 }), axis({ 0, 1, 0 }), axis({ 0, 0, 1 }));
}

// The angles the engine builds a reference's 3D from (TESObjectREFR::GetOrientation's inverse).
RE::NiPoint3 AnglesOf(const RE::NiMatrix3& a_m)
{
    return { std::atan2(a_m[2].y, a_m[2].z), -std::asin(std::clamp(a_m[2].x, -1.0F, 1.0F)), std::atan2(a_m[1].x, a_m[0].x) };
}

void UpdateNode(RE::NiAVObject& a_node)
{
    RE::NiUpdateData data{};
    a_node.Update(data);
}

RE::bhkCharacterController* ControllerOf(const RE::Actor& a_actor)
{
    return a_actor.currentProcess && a_actor.currentProcess->middleHigh ? a_actor.currentProcess->middleHigh->charController.get() : nullptr;
}

std::uint32_t GroupOf(RE::Actor& a_actor)
{
    return ControllerOf(a_actor) ? a_actor.GetCollisionFilter().filter >> 16 : kNoGroup;
}

void SetGroup(RE::Actor& a_actor, std::uint32_t a_group)
{
    auto* controller = ControllerOf(a_actor);
    if (!controller || a_group == kNoGroup) return;
    static REL::Relocation<void (*)(RE::bhkCharacterController*, std::uint32_t)> set{ ids::CharacterControllerSetCollisionGroup };
    set(controller, a_group);
    for (const bool firstPerson : { false, true })
        if (auto* body = a_actor.Get3D(firstPerson)) RE::bhkWorld::SetCollisionGroup(body, a_group, true, true);
}

// A rider stands on nothing: without support the controller would gather a fall and sink under the cart.
void Hold(RE::Actor& a_actor)
{
    auto* controller = ControllerOf(a_actor);
    if (!controller) return;
    RE::hkVector4f at;
    controller->GetPositionImpl(at, true);
    controller->fakeSupport = true;
    controller->fakeSupportStart = at;
    controller->fallTime = 0.0F;
    controller->fallStartHeight = at.z * 69.99125F;
    controller->outVelocity = RE::hkVector4f::ZERO;
    controller->SetLinearVelocityImpl(RE::hkVector4f::ZERO);
    using State = RE::hknpCharacterState::hknpCharacterStateType;
    if (controller->context.m_currentState != State::kOnGround) controller->wantState = State::kOnGround;
}

// The height of the ground or a static under a point near the cart's own height.
std::optional<float> GroundAt(RE::TESObjectCELL* a_cell, Vec a_at)
{
    constexpr float kAbove = 120.0F, kReachDown = 320.0F;
    constexpr auto layer = [](RE::COL_LAYER a_layer) { return 1ULL << std::to_underlying(a_layer); };
    if (!a_cell || !a_cell->GetbhkWorld()) return std::nullopt;
    RE::bhkPickData pick;
    pick.SetStartEnd({ a_at.x, a_at.y, a_at.z + kAbove }, { a_at.x, a_at.y, a_at.z + kAbove - kReachDown });
    pick.allowFailedPicks = false;
    pick.customCollideLayers = layer(RE::COL_LAYER::kStatic) | layer(RE::COL_LAYER::kTerrain) | layer(RE::COL_LAYER::kGround);
    (void)a_cell->Pick(pick);
    const float length = pick.castQuery.m_ray.m_direction.w;
    if (pick.pickFailed || !pick.result.hitResult.val() || !(length > 0.0F)) return std::nullopt;
    const float fraction = pick.result.fraction.val() / length;
    if (!(fraction >= 0.0F && fraction <= 1.0F)) return std::nullopt;
    return a_at.z + kAbove - kReachDown * fraction;
}

void Roll(RE::NiAVObject& a_root, std::array<const char*, 2> a_wheels, float a_radius, float& a_rolled, float a_travel)
{
    a_rolled = std::remainder(a_rolled + a_travel / a_radius, 2.0F * 3.14159265F);
    const float s = std::sin(a_rolled), c = std::cos(a_rolled);
    for (const auto* name : a_wheels)
        if (auto* wheel = a_root.GetObjectByName(RE::BSFixedString(name))) wheel->local.rotate = Rows({ 1, 0, 0 }, { 0, c, -s }, { 0, s, c });
}

void Draw(Tow& a_tow, RE::TESObjectREFR& a_cart, RE::NiAVObject& a_root, const Pulled& a_to, float a_delta)
{
    auto* cell = a_cart.GetParentCell();
    const Vec from = FromNi(a_cart.data.location);
    const Vec before = ToWorld(from, a_to.heading, a_tow.pitch, { 0.0F, -kWheelbase, 0.0F });
    if (!a_tow.placed) a_tow.rearZ = before.z;
    const float ease = 1.0F - std::exp(-12.0F * a_delta);  // the ground's steps, drawn as a sprung cart takes them
    Vec at{ a_to.front.x, a_to.front.y, from.z };
    if (const auto ground = GroundAt(cell, at)) at.z += (*ground - at.z) * ease;
    if (const auto ground = GroundAt(cell, { a_to.rear.x, a_to.rear.y, a_tow.rearZ })) a_tow.rearZ += (*ground - a_tow.rearZ) * ease;
    // shortcut: both wheels of an axle stand at its middle's height (no roll); cast under each if a cart rides a slope.
    a_tow.pitch = Pitch(at.z, a_tow.rearZ);
    a_tow.placed = true;

    const float s = std::sin(a_to.steer), c = std::cos(a_to.steer);
    if (auto* bar = a_root.GetObjectByName(RE::BSFixedString("FrontBar"))) bar->local.rotate = Rows({ c, -s, 0 }, { s, c, 0 }, { 0, 0, 1 });
    Roll(a_root, { "WheelFrontLeft", "WheelFrontRight" }, 48.4F, a_tow.frontRolled, a_to.travel);
    Roll(a_root, { "WheelBackLeft", "WheelBackRight" }, 58.8F, a_tow.backRolled, a_to.travel);

    // The keyframed bodies go where their nodes are put; the reference only records the place (saves, cell, AI).
    a_root.local.translate = ToNi(at);
    a_root.local.rotate = Facing(a_to.heading, a_tow.pitch);
    UpdateNode(a_root);
    a_cart.SetLocationOnReference(ToNi(at));
    a_cart.SetAngleOnReference(AnglesOf(a_root.local.rotate));
    if (cell && cell->IsExterior()) {
        const std::array grid{ static_cast<int>(std::floor(at.x / 4096.0F)), static_cast<int>(std::floor(at.y / 4096.0F)) };
        if (std::exchange(a_tow.grid, grid) != grid) {
            static REL::Relocation<void (*)(RE::TESObjectREFR*)> updateParentCell{ ids::TESObjectREFRUpdateParentCell };
            updateParentCell(&a_cart);
        }
    }
}

float HeadingOf(const RE::NiAVObject& a_root) { return std::atan2(a_root.local.rotate[1].x, a_root.local.rotate[1].y); }

void Pull(Tow& a_tow, RE::TESObjectREFR& a_cart, RE::TESObjectREFR& a_horse, float a_delta)
{
    auto* root = a_cart.Get3D();
    if (!root || !a_horse.Get3D() || a_cart.IsDisabled()) {
        a_tow.placed = false;
        return;
    }
    if (std::exchange(a_tow.grouped, root) != root) RE::bhkWorld::SetCollisionGroup(root, kGroup, true, true);
    if (auto* horse = a_horse.As<RE::Actor>(); horse && GroupOf(*horse) != kGroup) SetGroup(*horse, kGroup);
    // Every frame: a reload or a MoveTo builds the bodies anew, dynamic. One already keyframed is left alone.
    RE::bhkWorld::SetMotion(root, kMotionKeyframed, true, true, false);
    if (a_tow.parked) return;
    const float heading = HeadingOf(*root);
    const auto to = Pull(FromNi(a_cart.data.location), heading, FromNi(a_horse.data.location), a_tow.hitch, a_delta);
    if (!to) {
        a_tow.placed = false;
        return;
    }
    a_tow.turned = std::remainder(to->heading - heading, 2.0F * 3.14159265F);
    Draw(a_tow, a_cart, *root, *to, a_delta);
}

void Release(Rider& a_rider, RE::Actor& a_actor)
{
    SetGroup(a_actor, a_rider.savedGroup);
    if (auto* controller = ControllerOf(a_actor)) controller->fakeSupport = false;
}

bool FirstPerson()
{
    const auto* camera = RE::PlayerCamera::GetSingleton();
    return camera && camera->QCameraEquals(RE::CameraState::kFirstPerson);
}

// False once the rider has left.
bool Carry(Rider& a_rider, RE::PlayerCharacter& a_player)
{
    const auto ref = a_rider.actor.get();
    auto* actor = ref ? ref->As<RE::Actor>() : nullptr;
    if (!actor) return false;
    const auto cart = a_rider.cart.get();
    const auto tow = std::ranges::find(tows, a_rider.cart, &Tow::cart);
    auto* root = cart ? cart->Get3D() : nullptr;
    if (a_rider.leaves || tow == tows.end() || actor->IsDead(false)) {
        Release(a_rider, *actor);
        return false;
    }
    auto* body = actor->Get3D();
    if (!root || !body) return true;
    if (const auto group = GroupOf(*actor); group != kGroup) {
        if (a_rider.savedGroup == kNoGroup) a_rider.savedGroup = group;
        SetGroup(*actor, kGroup);
    }
    const Vec origin = FromNi(cart->data.location);
    const float heading = HeadingOf(*root);
    const bool isPlayer = actor == &a_player;
    if (isPlayer && playerClimbedDown.exchange(false)) {
        Release(a_rider, *actor);
        if (const Vec at = FromNi(actor->data.location); std::hypot(at.x - origin.x, at.y - origin.y) < -kBehind.y)
            actor->SetPosition(ToNi(ToWorld(origin, heading, 0.0F, kBehind)), true);
        return false;
    }
    if (isPlayer && FirstPerson()) {
        actor->SetPosition(ToNi(ToWorld(origin, heading, tow->pitch, kPlayerView)), true);
        Hold(*actor);
        actor->SetHeading(std::exchange(a_rider.faced, true) ? actor->data.angle.z + tow->turned : heading + kPlayerFacing);
        if (auto* view = actor->Get3D(true)) UpdateNode(*view);
        return true;
    }
    if (tow->parked) {
        // The exit clips carry the body off the cart; nothing may hold it.
        const Vec at = FromNi(actor->data.location);
        if (auto* controller = ControllerOf(*actor)) controller->fakeSupport = false;
        if (std::hypot(at.x - origin.x, at.y - origin.y) < kLeft) return true;
        Release(a_rider, *actor);
        return false;
    }
    actor->SetPosition(ToNi(origin), true);
    Hold(*actor);
    actor->SetHeading(heading);
    // SetPosition moves only the root's local, and an actor's own 3D stays level: the seat is 100 behind the origin.
    body->local.rotate = root->local.rotate;
    UpdateNode(*body);
    return true;
}

// holderID is the owning actor for an actor's graph.
RE::BSEventNotifyControl OnGraphEvent(RE::BSAnimationGraphManager* a_manager, const RE::BSAnimationGraphEvent& a_event,
    RE::BSTEventSource<RE::BSAnimationGraphEvent>* a_source)
{
    if (any && a_event.holderID == reinterpret_cast<std::uint64_t>(RE::PlayerCharacter::GetSingleton()) && _stricmp(a_event.tag.c_str(), "ExitCartEnd") == 0)
        playerClimbedDown = true;
    return graphProcess(a_manager, a_event, a_source);
}

void HookGraphEvents(RE::PlayerCharacter& a_player)
{
    if (graphProcess) return;
    RE::BSTSmartPointer<RE::BSAnimationGraphManager> manager;
    if (!a_player.GetAnimationGraphManagerImpl(manager) || !manager) return;
    auto* table = *reinterpret_cast<std::uintptr_t**>(manager.get());
    graphProcess = reinterpret_cast<GraphProcess>(table[1]);
    REL::WriteSafeData(reinterpret_cast<std::uintptr_t>(&table[1]), reinterpret_cast<std::uintptr_t>(&OnGraphEvent));
}

void Update(RE::PlayerCharacter* a_player, float a_delta)
{
    if (!any || !a_player || !(a_delta > 0.0F)) return;
    const std::scoped_lock guard(lock);
    HookGraphEvents(*a_player);
    std::erase_if(tows, [&](Tow& tow) {
        const auto cart = tow.cart.get();
        const auto horse = tow.horse.get();
        tow.turned = 0.0F;
        if (!cart || !horse) return true;
        Pull(tow, *cart, *horse, a_delta);
        return false;
    });
    std::erase_if(riders, [&](Rider& rider) { return !Carry(rider, *a_player); });
    any = !tows.empty() || !riders.empty();
}

void TetherToHorse(RE::TESObjectREFR& a_cart, RE::TESObjectREFR* a_horse)
{
    const std::scoped_lock guard(lock);
    const auto handle = a_cart.GetHandle();
    std::erase_if(tows, [&](const Tow& tow) { return tow.cart == handle; });
    if (a_horse) tows.push_back({ .cart = handle, .horse = a_horse->GetHandle() });
    any = !tows.empty() || !riders.empty();
    spdlog::info("Fusion:Skyrim: cart {:08X} tethered to {:08X}", a_cart.GetFormID(), a_horse ? a_horse->GetFormID() : 0);
}

// Skyrim parks a cart by keyframing it and lets the horse pull again by making it dynamic.
bool SetTowMotion(Global, RE::TESObjectREFR* a_cart, std::int32_t a_motion)
{
    if (!a_cart) return false;
    const std::scoped_lock guard(lock);
    const auto tow = std::ranges::find(tows, a_cart->GetHandle(), &Tow::cart);
    if (tow == tows.end()) return false;
    tow->parked = a_motion == static_cast<std::int32_t>(kMotionKeyframed);
    return true;
}

void RideCart(Global, RE::Actor* a_rider, RE::TESObjectREFR* a_vehicle)
{
    if (!a_rider) return;
    const std::scoped_lock guard(lock);
    const auto handle = static_cast<RE::TESObjectREFR*>(a_rider)->GetHandle();
    const auto riding = std::ranges::find(riders, handle, &Rider::actor);
    const bool towed = a_vehicle && std::ranges::contains(tows, a_vehicle->GetHandle(), &Tow::cart);
    if (a_rider == RE::PlayerCharacter::GetSingleton()) playerClimbedDown = false;
    if (riding != riders.end()) {
        riding->leaves = !towed;
        if (towed) riding->cart = a_vehicle->GetHandle();
    } else if (towed) {
        riders.push_back({ .actor = handle, .cart = a_vehicle->GetHandle() });
    }
}
}

void Register(RE::BSScript::IVirtualMachine& vm)
{
    vm.BindNativeMethod("ObjectReference", "TetherToHorse", TetherToHorse);
    vm.BindNativeMethod(kScript, "SetTowMotion", SetTowMotion);
    vm.BindNativeMethod(kScript, "RideCart", RideCart);
}

void Connect()
{
    if (settingspage::FrameworkLoaded()) fusionframework::player::OnUpdate(100, &Update);
    else spdlog::warn("FusionFramework.dll not loaded; Skyrim's carts do not follow their horses");
}

// shortcut: a save made during a ride loads with the cart loose; Skyrim's ride forbids saving (MQ101, SetInChargen).
void Revert()
{
    const std::scoped_lock guard(lock);
    tows.clear();
    riders.clear();
    any = false;
    playerClimbedDown = false;
}
}
