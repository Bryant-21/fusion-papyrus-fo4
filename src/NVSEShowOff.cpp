#include "pch.h"

#include "NVSEShowOff.h"

#include "NVSE.h"
#include "NVSEShowOffPure.h"
#include "Titans.h"

// ShowOff NVSE commands converted FNV mods call, as Fusion:NVSE extensions.
namespace fusionpapyrus::nvse::showoff {
namespace {
using Global = std::monostate;

// ShowOff WeaponHasFlag: the FNV flag on the weapon (a reference: its base) - the Fallout 4 flag of the same meaning,
// and for flags Fallout 4 has none of (Don't Use 1st/3rd Person IS Animations, Override flags, bursts, the scope
// night-vision flags) the value the porting tool recorded or SetWeaponFlag stored.
std::int32_t WeaponHasFlag(Global, std::int32_t a_flag, RE::TESForm* a_weapon)
{
    if (auto* ref = a_weapon ? a_weapon->As<RE::TESObjectREFR>() : nullptr) a_weapon = ref->GetObjectReference();
    const auto* weapon = a_weapon ? a_weapon->As<RE::TESObjectWEAP>() : nullptr;
    if (!weapon || a_flag < 0 || a_flag >= 40) return 0;
    const int word = a_flag < 8 ? 1 : 2, bit = a_flag < 8 ? a_flag : a_flag - 8;
    return (titans::FnvWeaponFlagsWord(*weapon, word) >> bit) & 1;
}

// The INI value of "Section:Key", or nothing when the file or the key is missing. ShowOff keeps each file in memory
// until ClearFileCacheShowOff; reading the file every time gives the same values for files the game does not edit.
std::optional<std::string> IniValue(const std::string& a_sectionKey, const std::string& a_file)
{
    const auto key = jip::pure::SplitIniKey(a_sectionKey);
    const auto path = pure::IniPath(a_file);
    if (!key || !path) return std::nullopt;
    std::error_code ec;
    const auto file = std::filesystem::absolute(*path, ec);
    if (ec) return std::nullopt;
    constexpr auto kMissing = "\x01";
    std::vector<char> buf(0x4000);
    const auto n = ::GetPrivateProfileStringA(key->first.c_str(), key->second.c_str(), kMissing, buf.data(), static_cast<DWORD>(buf.size()), file.string().c_str());
    std::string value(buf.data(), n);
    return value == kMissing ? std::nullopt : std::optional{ value };
}

float GetINIFloatOrDefault(Global, std::string a_sectionKey, std::string a_file, float a_default)
{
    const auto value = IniValue(a_sectionKey, a_file);
    return value ? static_cast<float>(std::strtod(value->c_str(), nullptr)) : a_default;
}

std::string GetINIStringOrDefault(Global, std::string a_sectionKey, std::string a_file, std::string a_default)
{
    return IniValue(a_sectionKey, a_file).value_or(a_default);
}

// Nothing is cached here, so the next read already sees the file: true when the INI file (mode 0) exists, as a
// cached one would have been dropped. Mode 1 (JSON) has no cache either: false, as ShowOff answers for an uncached file.
bool ClearFileCacheShowOff(Global, std::string a_file, std::int32_t a_mode)
{
    if (a_mode != 0) return false;
    const auto path = pure::IniPath(a_file);
    std::error_code ec;
    return path && std::filesystem::exists(*path, ec);
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    a_vm->BindNativeMethod(kScript, "WeaponHasFlag", WeaponHasFlag);
    // GetINIFloat_Cached / GetINIString_Cached are ShowOff's aliases of the same commands.
    for (const auto* name : { "GetINIFloatOrDefault_Cached", "GetINIFloat_Cached" }) a_vm->BindNativeMethod(kScript, name, GetINIFloatOrDefault);
    for (const auto* name : { "GetINIStringOrDefault_Cached", "GetINIString_Cached" }) a_vm->BindNativeMethod(kScript, name, GetINIStringOrDefault);
    a_vm->BindNativeMethod(kScript, "ClearFileCacheShowOff", ClearFileCacheShowOff);
    return true;
}
}
