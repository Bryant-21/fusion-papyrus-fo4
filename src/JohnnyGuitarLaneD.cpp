#include "pch.h"

#include "GameIDs.h"
#include "JohnnyGuitar.h"
#include "LaneD.h"
#include "LaneDPure.h"

#include "fusionui/fo4/MenuRefs.h"

// JohnnyGuitar commands that need Fallout 4 systems: compass hostiles, the camera position and UnsetAV.
// Behaviour follows JohnnyGuitar NVSE's commands; the code is ours.
namespace fusionpapyrus::johnnyguitar {
namespace {
using Global = std::monostate;
namespace ld = laned::pure;

constexpr RE::TESFormID kInvisibilityAV = 0x2F3;  // Fallout4.esm AVIF Invisibility (Stealth Boy, Chameleon)

// The HUD compass shows a living, loaded actor hostile to the player within HUDMarkerUtils::GetHostileEnemyMaxDistance.
bool CompassHostile(RE::Actor& a_actor, RE::PlayerCharacter& a_player, float a_rangeSq, bool a_skipInvisible)
{
    if (&a_actor == &a_player || a_actor.IsDead(false) || a_actor.IsDisabled() || !a_actor.Get3D()) return false;
    if (a_actor.GetPosition().GetSquaredDistance(a_player.GetPosition()) >= a_rangeSq) return false;
    if (a_skipInvisible)
        if (const auto* av = RE::TESForm::GetFormByID<RE::ActorValueInfo>(kInvisibilityAV); av && a_actor.GetActorValue(*av) > 0.0f) return false;
    return a_actor.GetHostileToActor(&a_player);
}

float CompassRangeSq()
{
    static REL::Relocation<float (*)()> range{ ids::HostileEnemyMaxDistance };
    const float r = range();
    return r * r;
}
}

bool RegisterLaneD(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "IsCompassHostile", +[](Global, RE::TESObjectREFR* a_ref) {
        auto* actor = a_ref ? a_ref->As<RE::Actor>() : nullptr;
        auto* player = RE::PlayerCharacter::GetSingleton();
        return actor && player && CompassHostile(*actor, *player, CompassRangeSq(), false);
    });
    vm.BindNativeMethod(kScript, "GetNearestCompassHostileDirection", +[](Global, std::int32_t a_skipInvisible) -> std::int32_t {
        auto* player = RE::PlayerCharacter::GetSingleton();
        auto* processes = RE::ProcessLists::GetSingleton();
        if (!player || !processes) return -1;
        const float rangeSq = CompassRangeSq();
        const auto origin = player->GetPosition();
        RE::NiPointer<RE::Actor> nearest;
        float best = rangeSq;
        for (const auto& handle : processes->highActorHandles) {
            auto actor = handle.get();
            if (!actor || !CompassHostile(*actor, *player, rangeSq, a_skipInvisible != 0)) continue;
            if (const float d = actor->GetPosition().GetSquaredDistance(origin); d < best) {
                best = d;
                nearest = actor;
            }
        }
        if (!nearest) return -1;
        const auto at = nearest->GetPosition();
        return ld::CompassSector(at.x - origin.x, at.y - origin.y, player->data.angle.z);
    });
    vm.BindNativeMethod(kScript, "GetCameraTranslation", +[](Global, bool a_local) {
        std::vector<float> out;
        if (auto* camera = RE::Main::WorldRootCamera()) {
            const auto& t = a_local ? camera->local.translate : camera->world.translate;
            out = { t.x, t.y, t.z };
        }
        return out;
    });
    vm.BindNativeMethod(kScript, "GetPipBoyMode", +[](Global) -> std::int32_t {
        return fusionui::fo4::menurefs::IsOpen("PipboyMenu") ? 3 : 0;
    });
    vm.BindNativeMethod(kScript, "UnsetAV", +[](Global, RE::Actor* a_actor, RE::ActorValueInfo* a_av) {
        auto* npc = a_actor ? a_actor->GetNPC() : nullptr;
        if (!npc || !a_av) return false;
        // FNV's SetAV keeps a value on the actor over its base's; Fallout 4 keeps it as the actor's base value, so
        // unsetting puts the actor base's value back.
        a_actor->SetBaseActorValue(*a_av, npc->GetBaseActorValue(*a_av));
        return true;
    });
    return true;
}
}
