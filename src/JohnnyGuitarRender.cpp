#include "pch.h"

#include "JIPRender.h"
#include "JohnnyGuitar.h"

namespace fusionpapyrus::render {
namespace {
using Global = std::monostate;

// Every instance of the sound playing on the reference stops; a fade time fades them out over that many seconds.
void StopSoundAlt(Global, RE::BGSSoundDescriptorForm* a_sound, RE::TESObjectREFR* a_ref, float a_fadeSeconds)
{
    const auto fadeMs = static_cast<std::uint16_t>(std::clamp(a_fadeSeconds * 1000.0f, 0.0f, 65535.0f));
    for (auto& handle : PlayingSounds(a_sound, a_ref)) {
        if (fadeMs) handle.FadeOutAndRelease(fadeMs);
        else handle.Stop();
    }
}

void DisableMuzzleFlashLights(Global, std::int32_t a_disable) { SetMuzzleFlashLightsDisabled(a_disable != 0); }
}

bool RegisterJohnnyGuitar(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using johnnyguitar::kScript;
    vm.BindNativeMethod(kScript, "StopSoundAlt", StopSoundAlt);
    vm.BindNativeMethod(kScript, "DisableMuzzleFlashLights", DisableMuzzleFlashLights);
    return true;
}
}
