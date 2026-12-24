#pragma once

namespace fusionpapyrus::knvse {
inline constexpr auto kScript = "Fusion:kNVSE";
// kNVSE's animation overrides last for the session, as kNVSE's do (converted scripts register them again on load).
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// The FNV KF names a folder listing for a KF filter finds in a conversion (the converted KFs are not on disk).
std::vector<std::string> KfFilesInFolder(const std::string& a_folder, const std::string& a_filter);
}
