#include "pch.h"

#include "JIP.h"
#include "JIPActor2.h"
#include "LaneF.h"
#include "LaneFPure.h"
#include "NVSE.h"
#include "NVSEPure.h"

#include <MinHook.h>
#include <xinput.h>

#include <mutex>
#include <unordered_map>

// JIP LN commands of New Vegas mods with no Fallout 4 Papyrus: gamepad buttons, StopSound, GetTeammates.
namespace fusionpapyrus::jip {
namespace {
using Global = std::monostate;
namespace lf = lanef::pure;

// ---- StopSound ----------------------------------------------------------------------------------------------------
// FNV stops every playing instance of a sound; Fallout 4 only stops by instance id. BSAudioManager::GetSoundHandle
// (every play: Papyrus Sound.Play, PlaySound3D, engine sounds) records the ids it hands out per descriptor.
using GetSoundHandle_t = bool (*)(RE::BSAudioManager*, RE::BSSoundHandle&, const RE::BSISoundDescriptor*, float, std::uint32_t, void*);
GetSoundHandle_t g_getSoundHandle = nullptr;
std::mutex g_soundLock;
std::unordered_map<const RE::BSISoundDescriptor*, std::vector<std::uint32_t>> g_soundIDs;
constexpr std::size_t kPruneAt = 32;

bool StillPlaying(std::uint32_t a_id)
{
    RE::BSSoundHandle handle;
    handle.soundID = a_id;
    return handle.IsPlaying();
}

bool GetSoundHandleHook(RE::BSAudioManager* a_manager, RE::BSSoundHandle& a_handle, const RE::BSISoundDescriptor* a_descriptor, float a_distance,
                        std::uint32_t a_flags, void* a_data)
{
    const bool result = g_getSoundHandle(a_manager, a_handle, a_descriptor, a_distance, a_flags, a_data);
    if (result && a_descriptor && a_handle.soundID != static_cast<std::uint32_t>(-1)) {
        std::scoped_lock lock(g_soundLock);
        auto& ids = g_soundIDs[a_descriptor];
        if (ids.size() >= kPruneAt) std::erase_if(ids, [](std::uint32_t a_id) { return !StillPlaying(a_id); });
        ids.push_back(a_handle.soundID);
    }
    return result;
}

void InstallSoundHook()
{
    const auto initialized = MH_Initialize();
    if (initialized != MH_OK && initialized != MH_ERROR_ALREADY_INITIALIZED) {
        spdlog::error("Fusion:JIP StopSound: MinHook initialize failed ({})", MH_StatusToString(initialized));
        return;
    }
    auto* target = reinterpret_cast<void*>(REL::Relocation<std::uintptr_t>{ RE::ID::BSAudioManager::GetSoundHandle }.address());
    auto status = MH_CreateHook(target, reinterpret_cast<void*>(&GetSoundHandleHook), reinterpret_cast<void**>(&g_getSoundHandle));
    if (status == MH_OK) status = MH_EnableHook(target);
    if (status != MH_OK) spdlog::error("Fusion:JIP StopSound: GetSoundHandle hook failed ({})", MH_StatusToString(status));
}

std::int32_t StopSound(RE::BGSSoundDescriptorForm* a_sound)
{
    if (!a_sound || !g_getSoundHandle) return 0;
    std::vector<std::uint32_t> ids;
    {
        std::scoped_lock lock(g_soundLock);
        const auto it = g_soundIDs.find(static_cast<const RE::BSISoundDescriptor*>(a_sound));
        if (it == g_soundIDs.end()) return 0;
        ids = std::move(it->second);
        g_soundIDs.erase(it);
    }
    std::int32_t stopped = 0;
    for (const auto id : ids) {
        RE::BSSoundHandle handle;
        handle.soundID = id;
        if (handle.IsPlaying() && handle.Stop()) ++stopped;
    }
    return stopped;
}

// Actor::IsPlayerTeammate is inlined in Fallout 4 (Actor::niFlags bit 26).
bool IsPlayerTeammate(const RE::Actor& a_actor) { return (a_actor.niFlags.flags >> 26) & 1; }
}

bool RegisterLaneF(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    static std::once_flag hooked;
    std::call_once(hooked, InstallSoundHook);

    vm.BindNativeMethod(kScript, "IsButtonPressed", +[](Global, std::int32_t a_button) {
        XINPUT_STATE s{};
        return ReadPad(s) && lf::ButtonPressed(s.Gamepad.wButtons, a_button);
    });
    vm.BindNativeMethod(kScript, "StopSound", +[](Global, RE::BGSSoundDescriptorForm* a_sound, RE::TESObjectREFR*) { return StopSound(a_sound); });
    vm.BindNativeMethod(kScript, "GetTeammates", +[](Global) -> std::int32_t {
        std::vector<nvse::pure::Element> mates;
        if (auto* lists = RE::ProcessLists::GetSingleton()) {
            for (const auto& handle : lists->highActorHandles)
                if (const auto actor = handle.get(); actor && !actor->IsDead(false) && IsPlayerTeammate(*actor))
                    mates.emplace_back(nvse::pure::FormRef{ actor->GetFormID() });
        }
        std::scoped_lock lock(nvse::ArrayLock());
        return nvse::Arrays().FromValues(mates);
    });
    return true;
}
}
