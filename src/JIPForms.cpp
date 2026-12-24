#include "pch.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPForms.h"

#include "fusionframework/Hooks.h"

#include <atomic>
#include <unordered_set>

// JIP LN SetActorVoiceType (base form), SetInteractionDisabled, SetWorldspaceClimate and SetWorldspaceImagespace.
// Behaviour follows JIP LN; the code is ours. Bound non-tasklet: they run on the main thread.
namespace fusionpapyrus::jip::forms {
namespace {
using Global = std::monostate;

// Actors read the voice type from their base when they speak; an actor's own override (SetOverrideVoiceType) still wins.
void SetActorVoiceType(Global, RE::TESNPC* a_base, RE::BGSVoiceType* a_voice)
{
    if (a_base && a_voice) a_base->voiceType = a_voice;
}

// ---- SetInteractionDisabled ----------------------------------------------------------------------------------------

using IsActivationBlocked_t = bool (*)(RE::TESObjectREFR*);
IsActivationBlocked_t originalIsActivationBlocked = nullptr;

// IsActivationBlocked is also asked by workshop jobs, off the main thread.
std::mutex interactionLock;
std::unordered_set<RE::TESFormID> interactionDisabled;
std::atomic_bool anyInteractionDisabled{ false };

// Fallout 4's blocked activation (BlockActivation): the reference does nothing when activated.
bool IsActivationBlocked(RE::TESObjectREFR* a_ref)
{
    if (originalIsActivationBlocked(a_ref)) return true;
    if (!anyInteractionDisabled.load(std::memory_order_relaxed)) return false;
    const auto* base = a_ref->GetObjectReference();
    const std::scoped_lock guard(interactionLock);
    return interactionDisabled.contains(a_ref->GetFormID()) || (base && interactionDisabled.contains(base->GetFormID()));
}

void SetInteractionDisabled(Global, RE::TESForm* a_form, bool a_disabled)
{
    if (!a_form) return;
    const std::scoped_lock guard(interactionLock);
    if (a_disabled) interactionDisabled.insert(a_form->GetFormID());
    else interactionDisabled.erase(a_form->GetFormID());
    anyInteractionDisabled = !interactionDisabled.empty();
}

// ---- Worldspaces ---------------------------------------------------------------------------------------------------

RE::TESWorldSpace* PlayerWorld()
{
    const auto* player = RE::PlayerCharacter::GetSingleton();
    const auto* cell = player ? player->parentCell : nullptr;
    return cell && cell->IsExterior() ? cell->worldSpace : nullptr;
}

// A child world that uses its parent's climate takes the parent's.
RE::TESWorldSpace* ClimateWorld(RE::TESWorldSpace* a_world)
{
    while (a_world && a_world->parentWorld && a_world->parentUseFlags.all(RE::TESWorldSpace::PARENT_USE_FLAG::kClimate)) a_world = a_world->parentWorld;
    return a_world;
}

// PlayerCharacter::SetParentCell hands the sky the world's climate on the next worldspace change; the player's current
// world gets it now, as JIP refreshes the sky.
void SetWorldspaceClimate(Global, RE::TESWorldSpace* a_world, RE::TESForm* a_climate)
{
    auto* climate = a_climate ? a_climate->As<RE::TESClimate>() : nullptr;
    if (!a_world || !climate) return;
    a_world->climate = climate;
    if (ClimateWorld(PlayerWorld()) != a_world) return;
    using SetCurrentClimate_t = void (*)(RE::Sky*, RE::TESClimate*, bool);
    static REL::Relocation<SetCurrentClimate_t> setCurrentClimate{ ids::SkySetCurrentClimate };
    if (auto* sky = RE::Sky::GetSingleton()) setCurrentClimate(sky, climate, false);
}

using SkyUpdate_t = void (*)(RE::Sky*, float);
SkyUpdate_t originalSkyUpdate = nullptr;

std::mutex imageSpaceLock;
std::unordered_map<RE::TESWorldSpace*, RE::TESImageSpace*> worldImageSpaces;

// Fallout 4 worldspaces have no image space (FNV's WRLD INAM): Sky::Update sets the weather's as the base every frame.
// Outdoors in a world given one, that image space replaces it.
void SkyUpdate(RE::Sky* a_sky, float a_delta)
{
    originalSkyUpdate(a_sky, a_delta);
    const std::scoped_lock guard(imageSpaceLock);
    if (worldImageSpaces.empty()) return;
    const auto found = worldImageSpaces.find(PlayerWorld());
    auto* manager = found != worldImageSpaces.end() ? RE::ImageSpaceManager::GetSingleton() : nullptr;
    if (manager) manager->baseData = &found->second->data;
}

// None gives the world back the weather's image space.
void SetWorldspaceImagespace(Global, RE::TESWorldSpace* a_world, RE::TESForm* a_imageSpace)
{
    auto* imageSpace = a_imageSpace ? a_imageSpace->As<RE::TESImageSpace>() : nullptr;
    if (!a_world || (a_imageSpace && !imageSpace)) return;
    const std::scoped_lock guard(imageSpaceLock);
    if (imageSpace) worldImageSpaces[a_world] = imageSpace;
    else worldImageSpaces.erase(a_world);
}
}

void Install()
{
    if (!fusionframework::hooks::Install({ ids::TESObjectREFRIsActivationBlocked, reinterpret_cast<void*>(&IsActivationBlocked),
                                             reinterpret_cast<void**>(&originalIsActivationBlocked) },
            "Fusion:JIP SetInteractionDisabled"))
        spdlog::error("Fusion:JIP SetInteractionDisabled only records the forms: activation is unchanged");
    if (!fusionframework::hooks::Install({ RE::ID::Sky::Update, reinterpret_cast<void*>(&SkyUpdate), reinterpret_cast<void**>(&originalSkyUpdate) },
            "Fusion:JIP SetWorldspaceImagespace"))
        spdlog::error("Fusion:JIP SetWorldspaceImagespace only records the image spaces: the weather's stay");
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "SetActorVoiceType", SetActorVoiceType, false, false);
    vm.BindNativeMethod(kScript, "SetInteractionDisabled", SetInteractionDisabled, false, false);
    vm.BindNativeMethod(kScript, "SetWorldspaceClimate", SetWorldspaceClimate, false, false);
    vm.BindNativeMethod(kScript, "SetWorldspaceImagespace", SetWorldspaceImagespace, false, false);
    return true;
}
}
