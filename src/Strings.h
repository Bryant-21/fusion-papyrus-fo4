#pragma once

namespace fusionpapyrus::strings {
// Not "Fusion:String": String is a Papyrus keyword, and a script of that name breaks every Fusion:* script
// that uses the String type (the compiler resolves the type to the script first).
inline constexpr auto kScript = "Fusion:Strings";
bool Register(RE::BSScript::IVirtualMachine* a_vm);
}
