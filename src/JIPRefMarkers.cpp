#include "pch.h"

#include "JIPRefMarkers.h"
#include "Store.h"

namespace fusionpapyrus::jip::refmarkers {
namespace {
using Global = std::monostate;
constexpr auto kScript = "Fusion:JIP";
constexpr store::Scope kSet{ "FNVFormData", 0 };
constexpr auto kKey = "RefMapMarkers";

store::Value Entry(const RE::TESObjectREFR* a_ref)
{
    return store::FormRef{ a_ref->GetFormID() };
}
}

bool Has(const RE::TESObjectREFR* a_ref)
{
    return a_ref && store::Get().ListFind(kSet, kKey, Entry(a_ref)) >= 0;
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "AddRefMapMarker", +[](Global, RE::TESObjectREFR* a_ref) {
        return a_ref && (Has(a_ref) || store::Get().ListAdd(kSet, kKey, Entry(a_ref)));
    });
    vm.BindNativeMethod(kScript, "RemoveRefMapMarker", +[](Global, RE::TESObjectREFR* a_ref) {
        return a_ref && store::Get().ListRemove(kSet, kKey, Entry(a_ref), true) > 0;
    });
    return true;
}
}

extern "C" __declspec(dllexport) std::uint32_t FusionPapyrus_GetRefMapMarkers(std::uint32_t* a_out, std::uint32_t a_capacity)
{
    using namespace fusionpapyrus;
    const auto list = store::Get().ListAll(jip::refmarkers::kSet, jip::refmarkers::kKey);
    if (!list) return 0;
    std::uint32_t count = 0;
    for (const auto& value : *list) {
        const auto* form = std::get_if<store::FormRef>(&value);
        if (!form || !form->id) continue;
        if (a_out && count < a_capacity) a_out[count] = form->id;
        ++count;
    }
    return count;
}
