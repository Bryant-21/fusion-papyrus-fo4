#include "pch.h"

#include "JIPGameData.h"

#include "JIP.h"
#include "NVSE.h"
#include "NVSEPure.h"

namespace fusionpapyrus::jip::gamedata {
namespace {
using Global = std::monostate;

// JIP GetLoadedTypeArray: every loaded form of FNV form type a_type, of the plugin with load index a_modIndex
// (-1: any). Fallout 4 keeps one array per form type; the FNV code of each array's forms picks the arrays.
nvse::pure::ArrayID GetLoadedTypeArray(Global, std::int32_t a_type, std::int32_t a_modIndex)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return 0;
    std::vector<nvse::pure::Element> forms;
    for (const auto& array : data->formArrays) {
        if (array.empty() || !array[0] || nvse::FnvFormTypeOf(array[0]) != a_type) continue;
        for (const auto* form : array)
            if (form && (a_modIndex < 0 || static_cast<std::int32_t>(form->GetFormID() >> 24) == a_modIndex))
                forms.emplace_back(nvse::pure::FormRef{ form->GetFormID() });
    }
    std::scoped_lock lock(nvse::ArrayLock());
    return nvse::Arrays().FromValues(std::move(forms));
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kScript, "GetLoadedTypeArray", GetLoadedTypeArray);
    return true;
}
}
