#pragma once

namespace fusionpapyrus::fo76 {
inline constexpr auto kScript = "Fusion:FO76";
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// Engine hooks behind the natives; call once from F4SEPlugin_Load.
void Install();
}
