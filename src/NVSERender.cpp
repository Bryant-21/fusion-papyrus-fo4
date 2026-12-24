#include "pch.h"

#include "JIPRender.h"
#include "NVSE.h"

namespace fusionpapyrus::render {
namespace {
using Global = std::monostate;

// NVSE Update3D: reload the reference's 3D. Actors rebuild through Actor::Reset3D (queued, as the engine does after an
// outfit change); other references unload and load again, Disable/Enable on the main thread.
void Update3D(Global, RE::TESObjectREFR* a_ref)
{
    if (!a_ref) return;
    OnMainThread([handle = a_ref->GetHandle()] {
        const auto ref = handle.get();
        if (!ref || ref->IsDisabled()) return;
        if (auto* actor = ref->As<RE::Actor>()) {
            actor->Reset3D(false, 0, true, 0);
            return;
        }
        ref->Disable();
        ref->Enable(false);
    });
}

bool HasEffectShader(Global, RE::TESObjectREFR* a_ref, RE::TESEffectShader* a_shader)
{
    auto* lists = RE::ProcessLists::GetSingleton();
    if (!a_ref || !a_shader || !lists) return false;
    bool found = false;
    lists->ForEachShaderEffect([&](RE::ShaderReferenceEffect* a_effect) {
        if (a_effect->effectData == a_shader && !a_effect->finished && a_effect->target.get().get() == a_ref) found = true;
        return found ? RE::BSContainer::ForEachResult::kStop : RE::BSContainer::ForEachResult::kContinue;
    });
    return found;
}
}

bool RegisterNVSE(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using nvse::kScript;
    vm.BindNativeMethod(kScript, "Update3D", Update3D);
    vm.BindNativeMethod(kScript, "HasEffectShader", HasEffectShader);
    return true;
}
}
