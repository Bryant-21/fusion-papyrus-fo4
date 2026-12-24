#include "pch.h"

#include "NVSEUI.h"

#include "fusionpapyrus/Providers.h"

// Fusion:NVSE UI tile commands (SetUIFloat, SetUIString, SetUIStringEx, GetUIFloat), drawn by FusionHUD's FNV menu bridge
// through the "MenuXml" provider; without it the setters do nothing and GetUIFloat is 0, as for a tile that is not loaded.
namespace fusionpapyrus::nvse::ui {
namespace {
using Global = std::monostate;
using S = std::string;
constexpr auto kScript = "Fusion:NVSE";

const FusionPapyrus_MenuXml* Bridge()
{
    return providers::Find<FusionPapyrus_MenuXml>(providers::kMenuXml);
}

void SetString(Global, S a_path, S a_value)
{
    if (const auto* bridge = Bridge(); FUSIONPAPYRUS_PROVIDER_HAS(bridge, setString)) bridge->setString(a_path.c_str(), a_value.c_str());
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    vm.BindNativeMethod(kScript, "SetUIFloat", +[](Global, S a_path, float a_value) {
        if (const auto* bridge = Bridge(); FUSIONPAPYRUS_PROVIDER_HAS(bridge, setFloat)) bridge->setFloat(a_path.c_str(), a_value);
    });
    vm.BindNativeMethod(kScript, "SetUIString", SetString);
    vm.BindNativeMethod(kScript, "SetUIStringEx", SetString);
    vm.BindNativeMethod(kScript, "GetUIFloat", +[](Global, S a_path) {
        const auto* bridge = Bridge();
        return FUSIONPAPYRUS_PROVIDER_HAS(bridge, getFloat) ? bridge->getFloat(a_path.c_str()) : 0.0F;
    });
    spdlog::info("Fusion:NVSE UI natives bound");
    return true;
}
}
