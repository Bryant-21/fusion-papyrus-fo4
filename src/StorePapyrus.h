#pragma once
#include "fusionframework/CoSave.h"

namespace fusionpapyrus::store {
inline constexpr auto kScript = "Fusion:Store";
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// The 'STOR' record (Serialization.h): add before serialization::Register.
fusionframework::cosave::Handler CoSaveHandler();
}
