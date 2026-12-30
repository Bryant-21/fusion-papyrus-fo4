#include "pch.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPGunWobble.h"
#include "JIPGunWobblePure.h"

#include "fusionframework/Hooks.h"

// JIP LN ToggleNoGunWobble: the actor fires straight along its aim, without the random cone. Fallout 4 draws the cone
// in AimModel::CalculateFireVecs, called only by TESObjectWEAP::Fire; Fire tells us the shooter, CalculateFireVecs
// gets a cone multiplier of 0 for it. Both hooks wait for the first script that turns the wobble off, so no other game's
// shots pass through here. Behaviour follows JIP LN; the code is ours.
namespace fusionpapyrus::jip::gunwobble {
namespace {
using FireFn = void (*)(void*, RE::TESObjectREFR*, std::uint32_t, void*, void*);
using CalculateFireVecsFn = void (*)(void*, float, float, float, void*);
FireFn originalFire = nullptr;
CalculateFireVecsFn originalCalculateFireVecs = nullptr;

std::mutex lock;
std::unordered_set<std::uint32_t> actors;
thread_local bool firingWithoutWobble = false;

bool IsFlagged(const RE::TESObjectREFR* a_shooter)
{
    if (!a_shooter) return false;
    std::scoped_lock guard(lock);
    return actors.contains(a_shooter->GetFormID());
}

void Fire(void* a_weapon, RE::TESObjectREFR* a_shooter, std::uint32_t a_equipIndex, void* a_ammo, void* a_poison)
{
    const bool outer = firingWithoutWobble;
    firingWithoutWobble = IsFlagged(a_shooter);
    originalFire(a_weapon, a_shooter, a_equipIndex, a_ammo, a_poison);
    firingWithoutWobble = outer;
}

void CalculateFireVecs(void* a_aimModel, float a_aimX, float a_aimY, float a_coneMult, void* a_out)
{
    originalCalculateFireVecs(a_aimModel, a_aimX, a_aimY, firingWithoutWobble ? 0.0f : a_coneMult, a_out);
}

void InstallHooks()
{
    const fusionframework::hooks::Hook hooks[]{
        { RE::ID::TESObjectWEAP::Fire, reinterpret_cast<void*>(&Fire), reinterpret_cast<void**>(&originalFire) },
        { ids::AimModelCalculateFireVecs, reinterpret_cast<void*>(&CalculateFireVecs),
            reinterpret_cast<void**>(&originalCalculateFireVecs) },
    };
    if (fusionframework::hooks::Install(hooks, "Fusion:JIP ToggleNoGunWobble"))
        spdlog::info("Fusion:JIP ToggleNoGunWobble: a script uses it, weapon fire hooked");
    else
        spdlog::error("Fusion:JIP ToggleNoGunWobble only records the flag: the fire cone is unchanged");
}

std::int32_t ToggleNoGunWobble(std::monostate, RE::Actor* a_actor, std::int32_t a_enable)
{
    if (!a_actor) return 0;
    if (a_enable > 0) {
        static std::once_flag hooked;
        std::call_once(hooked, InstallHooks);
    }
    std::scoped_lock guard(lock);
    return pure::Toggle(actors, a_actor->GetFormID(), a_enable) ? 1 : 0;
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kScript, "ToggleNoGunWobble", ToggleNoGunWobble);
    return true;
}

void Revert()
{
    std::scoped_lock guard(lock);
    actors.clear();
}
}
