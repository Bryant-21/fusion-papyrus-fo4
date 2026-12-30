#include "pch.h"

#include "GameIDs.h"
#include "NVSE.h"
#include "NVSEPure.h"
#include "JsonArraysPure.h"
#include "fusionframework/Paths.h"
#include "fusionpapyrus/Providers.h"

#include <fstream>

#include <mutex>
#include <set>
#include <unordered_map>

namespace fusionpapyrus::nvse {
namespace {
using Global = std::monostate;
using RE::BSScript::Variable;
using pure::ArrayID;
using pure::ArrayRef;
using pure::Element;
using pure::FormRef;
using pure::Key;

// Papyrus natives run on several VM threads at once.
std::recursive_mutex g_lock;
pure::ArrayStore g_arrays;
std::unordered_map<std::string, Element> g_modLocalData;  // session only, like NVSE's
bool g_debugMode = false;

// ---------------------------------------------------------------------------------------------------------
// Var <-> element
// ---------------------------------------------------------------------------------------------------------

const Variable* Inner(const Variable* a_var)
{
    if (a_var && a_var->is<Variable>()) return RE::BSScript::get<Variable>(*a_var);
    return a_var;
}

std::uint32_t FormIDOf(const Variable& a_var)
{
    const auto object = RE::BSScript::get<RE::BSScript::Object>(a_var);
    const auto* game = RE::GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!object || !vm) return 0;
    const auto handle = object->GetHandle();
    const auto id = static_cast<std::uint32_t>(handle);
    const auto* form = RE::TESForm::GetFormByID(id);
    if (!form || !vm->GetObjectHandlePolicy().HandleIsType(std::to_underlying(form->GetFormType()), handle)) return 0;
    return id;
}

Element ToElement(const Variable* a_var)
{
    const auto* v = Inner(a_var);
    if (!v || v->is<std::nullptr_t>()) return {};
    if (v->is<std::int32_t>()) return static_cast<double>(RE::BSScript::get<std::int32_t>(*v));
    if (v->is<float>()) return static_cast<double>(RE::BSScript::get<float>(*v));
    if (v->is<bool>()) return RE::BSScript::get<bool>(*v) ? 1.0 : 0.0;
    if (v->is<RE::BSFixedString>()) return std::string(RE::BSScript::get<RE::BSFixedString>(*v).c_str());
    if (v->is<RE::BSScript::Object>()) {
        if (const auto id = FormIDOf(*v)) return FormRef{ id };
    }
    return {};
}

std::optional<Key> ToKey(const Variable* a_var)
{
    const auto e = ToElement(a_var);
    if (const auto* d = std::get_if<double>(&e)) return Key{ *d };
    if (const auto* s = std::get_if<std::string>(&e)) return Key{ *s };
    if (const auto* f = std::get_if<FormRef>(&e)) return Key{ static_cast<double>(f->id) };
    return std::nullopt;
}

RE::TESForm* FormOf(const Element* a_element)
{
    const auto* f = a_element ? std::get_if<FormRef>(a_element) : nullptr;
    return f && f->id ? RE::TESForm::GetFormByID(f->id) : nullptr;
}

std::string FormName(std::uint32_t a_id)
{
    const auto* form = RE::TESForm::GetFormByID(a_id);
    return form ? std::string(RE::TESFullName::GetFullName(*form)) : std::string();
}

pure::FormatArg ToFormatArg(const Variable* a_var)
{
    const auto e = ToElement(a_var);
    switch (e.index()) {
    case 1: return std::get<double>(e);
    case 2: return std::get<std::string>(e);
    case 3: return std::get<FormRef>(e);
    default: return {};
    }
}

std::string ElementText(const Element& a_element)
{
    if (const auto* f = std::get_if<FormRef>(&a_element)) return FormName(f->id);
    if (const auto* r = std::get_if<ArrayRef>(&a_element)) return std::format("array {}", r->id);
    if (const auto* d = std::get_if<double>(&a_element)) return pure::ArgString(*d);
    if (const auto* s = std::get_if<std::string>(&a_element)) return *s;
    return {};
}

float KeyNumber(const std::optional<Key>& a_key)
{
    return a_key && std::holds_alternative<double>(*a_key) ? static_cast<float>(std::get<double>(*a_key)) : static_cast<float>(pure::kBadNumericIndex);
}

std::string KeyString(const std::optional<Key>& a_key)
{
    return a_key && std::holds_alternative<std::string>(*a_key) ? std::get<std::string>(*a_key) : std::string();
}

// ---------------------------------------------------------------------------------------------------------
// Console
// ---------------------------------------------------------------------------------------------------------

void Print(const std::string& a_text)
{
    spdlog::info("[Fusion:NVSE] {}", a_text);
    if (auto* console = RE::ConsoleLog::GetSingleton()) console->AddString((a_text + "\n").c_str());
}

void Dump(ArrayID a_id)
{
    std::scoped_lock lock(g_lock);
    const auto* a = g_arrays.Get(a_id);
    if (!a) {
        Print(std::format("** Array {} does not exist **", a_id));
        return;
    }
    static constexpr const char* kinds[]{ "Array", "Map", "StringMap" };
    Print(std::format("** Dumping {} ID {}, size {}, refs {} **", kinds[std::to_underlying(a->kind)], a_id, a->items.size(), a->refs));
    for (const auto& [k, v] : a->items) {
        const auto key = std::holds_alternative<double>(k) ? pure::ArgString(std::get<double>(k)) : std::get<std::string>(k);
        Print(std::format("[ {} ] : {}", key, ElementText(v)));
    }
}

// ---------------------------------------------------------------------------------------------------------
// Mods and forms
// ---------------------------------------------------------------------------------------------------------

std::int32_t ModIndex(const std::string& a_name)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return 255;
    for (const auto* file : data->compiledFileCollection.files) {
        if (file && pure::CompareNoCase(file->GetFilename(), a_name) == 0) return file->GetCompileIndex();
    }
    for (const auto* file : data->compiledFileCollection.smallFiles) {
        if (file && pure::CompareNoCase(file->GetFilename(), a_name) == 0) return 0xFE;
    }
    return 255;
}

std::string NthModName(std::int32_t a_index)
{
    auto* data = RE::TESDataHandler::GetSingleton();
    if (!data) return {};
    for (const auto* file : data->compiledFileCollection.files) {
        if (file && file->GetCompileIndex() == a_index) return std::string(file->GetFilename());
    }
    return {};
}

// Fallout: New Vegas kFormType codes for the record types both games have.
std::int32_t FnvFormType(const RE::TESForm* a_form)
{
    using F = RE::ENUM_FORM_ID;
    switch (a_form->GetFormType()) {
    case F::kTES4: return 1;
    case F::kGRUP: return 2;
    case F::kGMST: return 3;
    case F::kTXST: return 4;
    case F::kMICN: return 5;
    case F::kGLOB: return 6;
    case F::kCLAS: return 7;
    case F::kFACT: return 8;
    case F::kHDPT: return 9;
    case F::kEYES: return 11;
    case F::kRACE: return 12;
    case F::kSOUN: return 13;
    case F::kASPC: return 14;
    case F::kSKIL: return 15;
    case F::kMGEF: return 16;
    case F::kSCPT: return 17;
    case F::kLTEX: return 18;
    case F::kENCH: return 19;
    case F::kSPEL: return 20;
    case F::kACTI: return 21;
    case F::kTACT: return 22;
    case F::kTERM: return 23;
    case F::kARMO: return 24;
    case F::kBOOK: return 25;
    case F::kCONT: return 27;
    case F::kDOOR: return 28;
    case F::kINGR: return 29;
    case F::kLIGH: return 30;
    case F::kMISC: return 31;
    case F::kSTAT: return 32;
    case F::kSCOL: return 33;
    case F::kMSTT: return 34;
    case F::kGRAS: return 36;
    case F::kTREE: return 37;
    case F::kFLOR: return 38;
    case F::kFURN: return 39;
    case F::kWEAP: return 40;
    case F::kAMMO: return 41;
    case F::kNPC_: return 42;
    case F::kLVLN: return 45;
    case F::kKEYM: return 46;
    case F::kALCH: return 47;
    case F::kIDLM: return 48;
    case F::kNOTE: return 49;
    case F::kCOBJ: return 50;
    case F::kPROJ: return 51;
    case F::kLVLI: return 52;
    case F::kWTHR: return 53;
    case F::kCLMT: return 54;
    case F::kREGN: return 55;
    case F::kNAVI: return 56;
    case F::kCELL: return 57;
    case F::kREFR: return 58;
    case F::kACHR: return 59;
    case F::kPMIS: return 61;
    case F::kPGRE: return 62;
    case F::kPBEA: return 63;
    case F::kPFLA: return 64;
    case F::kWRLD: return 65;
    case F::kLAND: return 66;
    case F::kNAVM: return 67;
    case F::kTLOD: return 68;
    case F::kDIAL: return 69;
    case F::kINFO: return 70;
    case F::kQUST: return 71;
    case F::kIDLE: return 72;
    case F::kPACK: return 73;
    case F::kCSTY: return 74;
    case F::kLSCR: return 75;
    case F::kLVSP: return 76;
    case F::kANIO: return 77;
    case F::kWATR: return 78;
    case F::kEFSH: return 79;
    case F::kTOFT: return 80;
    case F::kEXPL: return 81;
    case F::kDEBR: return 82;
    case F::kIMGS: return 83;
    case F::kIMAD: return 84;
    case F::kFLST: return 85;
    case F::kPERK: return 86;
    case F::kBPTD: return 87;
    case F::kADDN: return 88;
    case F::kAVIF: return 89;
    case F::kCAMS: return 91;
    case F::kCPTH: return 92;
    case F::kVTYP: return 93;
    case F::kIPCT: return 94;
    case F::kIPDS: return 95;
    case F::kARMA: return 96;
    case F::kECZN: return 97;
    case F::kMESG: return 98;
    case F::kRGDL: return 99;
    case F::kDOBJ: return 100;
    case F::kLGTM: return 101;
    case F::kMUSC: return 102;
    case F::kOMOD: return 103;  // nearest analogue of FNV weapon mods (IMOD)
    default: return 1000 + std::to_underlying(a_form->GetFormType());
    }
}

// ---------------------------------------------------------------------------------------------------------
// Settings
// ---------------------------------------------------------------------------------------------------------

float SettingNumber(const RE::Setting* a_setting)
{
    if (!a_setting) return 0.0f;
    using T = RE::Setting::SETTING_TYPE;
    switch (a_setting->GetType()) {
    case T::kFloat: return a_setting->GetFloat();
    case T::kInt: return static_cast<float>(a_setting->GetInt());
    case T::kUInt: return static_cast<float>(a_setting->GetUInt());
    case T::kBinary: return a_setting->GetBinary() ? 1.0f : 0.0f;
    default: return 0.0f;
    }
}

void SetSettingNumber(RE::Setting* a_setting, float a_value)
{
    if (!a_setting) return;
    using T = RE::Setting::SETTING_TYPE;
    switch (a_setting->GetType()) {
    case T::kFloat: a_setting->SetFloat(a_value); break;
    case T::kInt: a_setting->SetInt(static_cast<std::int32_t>(a_value)); break;
    case T::kUInt: a_setting->SetUInt(static_cast<std::uint32_t>(a_value)); break;
    case T::kBinary: a_setting->SetBinary(a_value != 0.0f); break;
    default: break;
    }
}

std::string SettingString(const RE::Setting* a_setting)
{
    if (!a_setting) return {};
    if (a_setting->GetType() == RE::Setting::SETTING_TYPE::kString) return std::string(a_setting->GetString());
    return pure::ArgString(static_cast<double>(SettingNumber(a_setting)));
}

void SetSettingString(RE::Setting* a_setting, const std::string& a_value)
{
    if (!a_setting || a_setting->GetType() != RE::Setting::SETTING_TYPE::kString) return;
    // The setting keeps the pointer: values live for the session.
    static std::set<std::string> pool;
    std::scoped_lock lock(g_lock);
    a_setting->SetString(const_cast<char*>(pool.insert(a_value).first->c_str()));
}

// fBarterBuyBase / fBarterSellBase: Fallout 4 has none, so Fusion HUD's barter price scale stands in (the setting's
// value over FNV's default); false for any other name.
bool SetBarterSetting(const std::string& a_name, float a_value)
{
    const auto side = pure::BarterSettingSide(a_name);
    if (side < 0) return false;
    const auto* bridge = providers::Find<FusionPapyrus_MenuXml>(providers::kMenuXml);
    if (FUSIONPAPYRUS_PROVIDER_HAS(bridge, setBarterScale)) bridge->setBarterScale(side == 1, a_value / pure::kBarterBaseDefault[side]);
    return true;
}

std::optional<float> BarterSettingValue(const std::string& a_name)
{
    const auto side = pure::BarterSettingSide(a_name);
    if (side < 0) return std::nullopt;
    const auto* bridge = providers::Find<FusionPapyrus_MenuXml>(providers::kMenuXml);
    const float scale = FUSIONPAPYRUS_PROVIDER_HAS(bridge, getBarterScale) ? bridge->getBarterScale(side == 1) : 1.0F;
    return pure::kBarterBaseDefault[side] * scale;
}

RE::Setting* GameSetting(const std::string& a_name)
{
    auto* settings = RE::GameSettingCollection::GetSingleton();
    return settings ? settings->GetSetting(a_name) : nullptr;
}

// ---------------------------------------------------------------------------------------------------------
// Input: NVSE codes are DirectInput scan codes (0x80 bit = extended), 256+ mouse buttons.
// ---------------------------------------------------------------------------------------------------------

bool GameHasFocus()
{
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

UINT DxToVk(std::int32_t a_code)
{
    static constexpr UINT mouse[]{ VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2 };
    if (a_code >= 256) return a_code - 256 < 5 ? mouse[a_code - 256] : 0;
    if (a_code <= 0) return 0;
    const UINT scan = (a_code & 0x7F) | ((a_code & 0x80) ? 0xE000 : 0);
    return MapVirtualKeyW(scan, MAPVK_VSC_TO_VK_EX);
}

std::int32_t VkToDx(std::uint32_t a_vk)
{
    const UINT scan = MapVirtualKeyW(a_vk, MAPVK_VK_TO_VSC_EX);
    if (!scan) return 255;
    return static_cast<std::int32_t>((scan & 0x7F) | ((scan & 0xFF00) ? 0x80 : 0));
}

bool KeyDown(std::int32_t a_code)
{
    const auto vk = DxToVk(a_code);
    return vk && GameHasFocus() && (GetAsyncKeyState(static_cast<int>(vk)) & 0x8000);
}

std::vector<std::int32_t> PressedKeys(bool a_mouseOnly)
{
    std::vector<std::int32_t> out;
    if (!GameHasFocus()) return out;
    for (std::int32_t code = a_mouseOnly ? 256 : 1; code < 261; ++code) {
        if (KeyDown(code)) out.push_back(code);
    }
    return out;
}

void SendKey(std::int32_t a_code, bool a_down)
{
    INPUT input{};
    if (a_code >= 256) {
        static constexpr DWORD down[]{ MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_XDOWN, MOUSEEVENTF_XDOWN };
        static constexpr DWORD up[]{ MOUSEEVENTF_LEFTUP, MOUSEEVENTF_RIGHTUP, MOUSEEVENTF_MIDDLEUP, MOUSEEVENTF_XUP, MOUSEEVENTF_XUP };
        const auto i = a_code - 256;
        if (i >= 5) return;
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = a_down ? down[i] : up[i];
        input.mi.mouseData = i == 3 ? XBUTTON1 : (i == 4 ? XBUTTON2 : 0);
    } else if (a_code > 0) {
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = static_cast<WORD>(a_code & 0x7F);
        input.ki.dwFlags = KEYEVENTF_SCANCODE | ((a_code & 0x80) ? KEYEVENTF_EXTENDEDKEY : 0) | (a_down ? 0 : KEYEVENTF_KEYUP);
    } else {
        return;
    }
    SendInput(1, &input, sizeof(INPUT));
}

// NVSE control codes -> Fallout 4 ControlMap user events.
const char* ControlEvent(std::int32_t a_control)
{
    static constexpr const char* events[]{
        "Forward", "Back", "StrafeLeft", "StrafeRight", "PrimaryAttack", "Activate", "SecondaryAttack", "ReadyWeapon",
        "Sneak", "Run", "ToggleAlwaysRun", "AutoMove", "Jump", "TogglePOV", "Pipboy", "Wait", "VATS",
        "Hotkey1", "Hotkey2", "Hotkey3", "Hotkey4", "Hotkey5", "Hotkey6", "Hotkey7", "Hotkey8",
        "Quicksave", "Quickload", "Grab"
    };
    return a_control >= 0 && a_control < static_cast<std::int32_t>(std::size(events)) ? events[a_control] : nullptr;
}

std::int32_t ControlKey(std::int32_t a_control, RE::INPUT_DEVICE a_device)
{
    const auto* name = ControlEvent(a_control);
    const auto* map = RE::ControlMap::GetSingleton();
    if (!name || !map) return 255;
    const auto key = map->GetMappedKey(name, a_device);
    if (key == 0xFF || key == 0xFFFFFFFF) return 255;
    return a_device == RE::INPUT_DEVICE::kMouse ? static_cast<std::int32_t>(256 + key) : VkToDx(key);
}

// ---------------------------------------------------------------------------------------------------------
// Faction lists
// ---------------------------------------------------------------------------------------------------------

const RE::BSTArray<RE::FACTION_RANK>* Factions(RE::TESNPC* a_base)
{
    return a_base ? &static_cast<RE::TESActorBaseData*>(a_base)->factions : nullptr;
}

RE::TESForm* FactionForm(const RE::FACTION_RANK& a_rank)
{
    return reinterpret_cast<RE::TESForm*>(a_rank.faction);  // TESFaction is incomplete here; TESForm is its first base
}

template <class F>
ArrayID MakeArray(F&& a_fill)
{
    std::scoped_lock lock(g_lock);
    std::vector<Element> values;
    a_fill(values);
    return g_arrays.FromValues(std::move(values));
}

std::vector<float> Floats(std::initializer_list<float> a_values) { return { a_values }; }

template <std::size_t N>
std::vector<float> Floats(const std::array<float, N>& a_values) { return { a_values.begin(), a_values.end() }; }
}

void Save(const F4SE::SerializationInterface* a_intfc)
{
    std::scoped_lock lock(g_lock);
    const auto dropped = g_arrays.Collect();
    const auto data = g_arrays.Serialize();
    if (!a_intfc->WriteRecord(kArrayRecord, kArrayRecordVersion, data.data(), static_cast<std::uint32_t>(data.size()))) {
        spdlog::error("Fusion:NVSE: failed to write {} arrays to the co-save", g_arrays.Count());
    } else {
        spdlog::info("Fusion:NVSE: saved {} arrays ({} unused dropped)", g_arrays.Count(), dropped);
    }
}

bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length)
{
    if (a_type != kArrayRecord) return false;
    std::scoped_lock lock(g_lock);
    if (a_version != kArrayRecordVersion) {
        spdlog::error("Fusion:NVSE: array record v{} unknown; skipped", a_version);
        return true;
    }
    std::string data(a_length, '\0');
    a_intfc->ReadRecordData(data.data(), a_length);
    const auto resolve = [a_intfc](std::uint32_t id) { return a_intfc->ResolveFormID(id).value_or(0); };
    if (!g_arrays.Deserialize(data, resolve)) {
        spdlog::error("Fusion:NVSE: co-save arrays are corrupt; starting empty");
        g_arrays.Clear();
    }
    spdlog::info("Fusion:NVSE: loaded {} arrays", g_arrays.Count());
    return true;
}

void Revert()
{
    std::scoped_lock lock(g_lock);
    g_arrays.Clear();
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using V = const Variable*;
    using S = std::string;

    // Console
    vm.BindNativeMethod(kScript, "PrintToConsole", +[](Global, S a_text) { Print(a_text); });
    vm.BindNativeMethod(kScript, "Print", +[](Global, S a_text) { Print(a_text); });
    vm.BindNativeMethod(kScript, "DebugPrint", +[](Global, S a_text) { if (g_debugMode) Print(a_text); });
    vm.BindNativeMethod(kScript, "PrintDebug", +[](Global, S a_text) { if (g_debugMode) Print(a_text); });
    vm.BindNativeMethod(kScript, "SetDebugMode", +[](Global, bool a_on, std::int32_t) { g_debugMode = a_on; });
    vm.BindNativeMethod(kScript, "GetDebugMode", +[](Global, std::int32_t) { return g_debugMode; });

    // Strings
    vm.BindNativeMethod(kScript, "sv_Construct", +[](Global, S a_fmt, V a1, V a2, V a3, V a4, V a5, V a6, V a7, V a8, V a9, V a10, V a11, V a12, V a13, V a14, V a15, V a16, V a17, V a18, V a19, V a20) {
        const std::array<V, 20> vars{ a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15, a16, a17, a18, a19, a20 };
        std::vector<pure::FormatArg> args;
        for (const auto* v : vars) args.push_back(ToFormatArg(v));
        pure::FormatHooks hooks;
        hooks.name = FormName;
        hooks.sex = [](std::uint32_t id) -> std::int32_t {
            auto* form = RE::TESForm::GetFormByID(id);
            auto* npc = form ? form->As<RE::TESNPC>() : nullptr;
            if (auto* actor = form ? form->As<RE::Actor>() : nullptr) npc = actor->GetNPC();
            return npc ? (npc->IsFemale() ? 1 : 0) : -1;
        };
        return pure::Format(a_fmt, args, hooks);
    });
    vm.BindNativeMethod(kScript, "sv_Compare", +[](Global, S a_text, S a_var, bool a_cs) { return pure::Compare(a_text, a_var, a_cs); });
    vm.BindNativeMethod(kScript, "sv_Length", +[](Global, S a_var) { return static_cast<std::int32_t>(a_var.size()); });
    vm.BindNativeMethod(kScript, "sv_Erase", +[](Global, S a_var, std::int32_t a_start, std::int32_t a_n) { return pure::Erase(a_var, a_start, a_n); });
    vm.BindNativeMethod(kScript, "sv_SubString", +[](Global, S a_var, std::int32_t a_start, std::int32_t a_n) { return pure::SubString(a_var, a_start, a_n); });
    vm.BindNativeMethod(kScript, "sv_ToNumeric", +[](Global, S a_var, std::int32_t a_start) { return static_cast<float>(pure::ToNumeric(a_var, a_start)); });
    vm.BindNativeMethod(kScript, "sv_Insert", +[](Global, S a_text, S a_var, std::int32_t a_pos) { return pure::Insert(a_var, a_text, a_pos); });
    vm.BindNativeMethod(kScript, "sv_Count", +[](Global, S a_text, S a_var, std::int32_t a_start, std::int32_t a_n, bool a_cs) { return pure::Count(a_var, a_text, a_start, a_n, a_cs); });
    vm.BindNativeMethod(kScript, "sv_Find", +[](Global, S a_text, S a_var, std::int32_t a_start, std::int32_t a_n, bool a_cs) { return pure::Find(a_var, a_text, a_start, a_n, a_cs); });
    vm.BindNativeMethod(kScript, "sv_Replace", +[](Global, S a_spec, S a_var, std::int32_t a_start, std::int32_t a_n, bool a_cs, std::int32_t a_howMany) {
        return pure::Replace(a_var, a_spec, a_start, a_n, a_cs, a_howMany);
    });
    vm.BindNativeMethod(kScript, "sv_GetChar", +[](Global, S a_var, std::int32_t a_pos) { return pure::GetChar(a_var, a_pos); });
    vm.BindNativeMethod(kScript, "sv_Split", +[](Global, S a_text, S a_delims, bool a_single) {
        return MakeArray([&](std::vector<Element>& out) {
            for (auto& piece : pure::Split(a_text, a_delims, a_single)) out.emplace_back(std::move(piece));
        });
    });
    vm.BindNativeMethod(kScript, "sv_Percentify", +[](Global, S a_text) { return pure::Percentify(a_text); });
    vm.BindNativeMethod(kScript, "sv_ToUpper", +[](Global, S a_text) { return pure::ToUpperCopy(a_text); });
    vm.BindNativeMethod(kScript, "sv_ToLower", +[](Global, S a_text) { return pure::ToLowerCopy(a_text); });
    vm.BindNativeMethod(kScript, "sv_Trim", +[](Global, S a_var) { return pure::Trim(a_var); });
    vm.BindNativeMethod(kScript, "IsLetter", +[](Global, std::int32_t c) { return c >= 0 && c < 256 && std::isalpha(c) != 0; });
    vm.BindNativeMethod(kScript, "IsDigit", +[](Global, std::int32_t c) { return c >= 0 && c < 256 && std::isdigit(c) != 0; });
    vm.BindNativeMethod(kScript, "IsPrintable", +[](Global, std::int32_t c) { return c >= 0 && c < 256 && std::isprint(c) != 0; });
    vm.BindNativeMethod(kScript, "IsPunctuation", +[](Global, std::int32_t c) { return c >= 0 && c < 256 && std::ispunct(c) != 0; });
    vm.BindNativeMethod(kScript, "IsUpperCase", +[](Global, std::int32_t c) { return c >= 0 && c < 256 && std::isupper(c) != 0; });
    vm.BindNativeMethod(kScript, "CharToAscii", +[](Global, S a_text) { return a_text.empty() ? -1 : static_cast<std::int32_t>(static_cast<unsigned char>(a_text[0])); });
    vm.BindNativeMethod(kScript, "ToUpper", +[](Global, std::int32_t c) { return c >= 0 && c < 256 ? std::toupper(c) : c; });
    vm.BindNativeMethod(kScript, "ToLower", +[](Global, std::int32_t c) { return c >= 0 && c < 256 ? std::tolower(c) : c; });
    vm.BindNativeMethod(kScript, "AsciiToChar", +[](Global, std::int32_t c) { return c > 0 && c < 256 ? S(1, static_cast<char>(c)) : S(); });
    vm.BindNativeMethod(kScript, "NumToHex", +[](Global, std::int32_t a_num, std::int32_t a_width, bool a_prefix) { return pure::NumToHex(static_cast<std::uint32_t>(a_num), a_width, a_prefix); });
    vm.BindNativeMethod(kScript, "NumToHex_OLD", +[](Global, std::int32_t a_num, std::int32_t a_width) { return pure::NumToHex(static_cast<std::uint32_t>(a_num), a_width, false); });
    vm.BindNativeMethod(kScript, "IntToBin", +[](Global, std::int32_t a_num, std::int32_t a_width, bool a_prefix) { return pure::IntToBin(static_cast<std::uint32_t>(a_num), a_width, a_prefix); });
    vm.BindNativeMethod(kScript, "ToNumber", +[](Global, S a_text, bool a_hex, bool a_report) {
        bool error = false;
        const auto value = pure::ToNumber(a_text, a_hex, &error);
        if (error && a_report) spdlog::warn("Fusion:NVSE ToNumber: '{}' is not a number", a_text);
        return static_cast<float>(value);
    });
    vm.BindNativeMethod(kScript, "ValidateRegex", +[](Global, S a_regex) { return pure::ValidateRegex(a_regex); });
    vm.BindNativeMethod(kScript, "GetKeyName", +[](Global, std::int32_t a_code) { return pure::KeyName(a_code); });
    vm.BindNativeMethod(kScript, "GetFormIDString", +[](Global, RE::TESForm* a_form) { return pure::NumToHex(a_form ? a_form->GetFormID() : 0, 8, false); });
    vm.BindNativeMethod(kScript, "GetRawFormIDString", +[](Global, RE::TESForm* a_form) { return pure::NumToHex(a_form ? a_form->GetFormID() : 0, 8, false); });
    vm.BindNativeMethod(kScript, "GetFalloutDirectory", +[](Global) {
        wchar_t path[MAX_PATH]{};
        GetModuleFileNameW(nullptr, path, MAX_PATH);
        const auto dir = fusionframework::paths::AnsiName(std::filesystem::path(path).parent_path());
        return dir.empty() ? dir : dir + "\\";
    });

    // Math
    vm.BindNativeMethod(kScript, "Log10", +[](Global, float x) { return std::log10(x); });
    vm.BindNativeMethod(kScript, "Fmod", +[](Global, float x, float n, float o) { return static_cast<float>(pure::Fmod(x, n, o)); });
    vm.BindNativeMethod(kScript, "ClearBit", +[](Global, std::int32_t v, std::int32_t b) { return pure::SetBit(v, b, false); });
    vm.BindNativeMethod(kScript, "SetBit", +[](Global, std::int32_t v, std::int32_t b, bool s) { return pure::SetBit(v, b, s); });
    vm.BindNativeMethod(kScript, "GetBit", +[](Global, std::int32_t v, std::int32_t b) { return pure::GetBit(v, b); });
    vm.BindNativeMethod(kScript, "ATan2", +[](Global, float y, float x) { return std::atan2(y, x); });
    vm.BindNativeMethod(kScript, "Sinh", +[](Global, float x) { return std::sinh(x); });
    vm.BindNativeMethod(kScript, "Cosh", +[](Global, float x) { return std::cosh(x); });
    vm.BindNativeMethod(kScript, "Tanh", +[](Global, float x) { return std::tanh(x); });
    vm.BindNativeMethod(kScript, "dATan2", +[](Global, float y, float x) { return static_cast<float>(std::atan2(y, x) / pure::kDegToRad); });
    vm.BindNativeMethod(kScript, "dSinh", +[](Global, float x) { return static_cast<float>(std::sinh(x * pure::kDegToRad)); });
    vm.BindNativeMethod(kScript, "dCosh", +[](Global, float x) { return static_cast<float>(std::cosh(x * pure::kDegToRad)); });
    vm.BindNativeMethod(kScript, "dTanh", +[](Global, float x) { return static_cast<float>(std::tanh(x * pure::kDegToRad)); });

    // Algohol (each *Ex variant shares the plain implementation)
    vm.BindNativeMethod(kScript, "V3Length", +[](Global, float x, float y, float z) { return std::sqrt(x * x + y * y + z * z); });
    for (const auto* name : { "V3Normalize", "V3NormalizeEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float x, float y, float z) { return Floats(pure::V3Normalize({ x, y, z })); });
    }
    for (const auto* name : { "V3Crossproduct", "V3CrossproductEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float ax, float ay, float az, float bx, float by, float bz) { return Floats(pure::V3Cross({ ax, ay, az }, { bx, by, bz })); });
    }
    for (const auto* name : { "QFromEuler", "QFromEulerEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float e, float b, float h, bool actor) { return Floats(pure::QFromEuler(e, b, h, actor)); });
    }
    for (const auto* name : { "QFromAxisAngle", "QFromAxisAngleEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float x, float y, float z, float angle) { return Floats(pure::QFromAxisAngle({ x, y, z }, angle)); });
    }
    for (const auto* name : { "QNormalize", "QNormalizeEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float w, float x, float y, float z) { return Floats(pure::QNormalize({ w, x, y, z })); });
    }
    for (const auto* name : { "QMultQuatQuat", "QMultQuatQuatEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float aw, float ax, float ay, float az, float bw, float bx, float by, float bz) {
            return Floats(pure::QMul({ aw, ax, ay, az }, { bw, bx, by, bz }));
        });
    }
    for (const auto* name : { "QMultQuatVector3", "QMultQuatVector3Ex" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float w, float x, float y, float z, float vx, float vy, float vz) {
            return Floats(pure::QRotate({ w, x, y, z }, { vx, vy, vz }));
        });
    }
    vm.BindNativeMethod(kScript, "QToEuler", +[](Global, float w, float x, float y, float z, bool actor) { return Floats(pure::QToEuler({ w, x, y, z }, actor, true)); });
    vm.BindNativeMethod(kScript, "QToEulerEx", +[](Global, float w, float x, float y, float z, bool actor) { return Floats(pure::QToEuler({ w, x, y, z }, actor, false)); });
    for (const auto* name : { "QInterpolate", "QInterpolateEx" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, float aw, float ax, float ay, float az, float bw, float bx, float by, float bz, float t, bool slerp) {
            return Floats(pure::QInterpolate({ aw, ax, ay, az }, { bw, bx, by, bz }, t, slerp));
        });
    }

    // Arrays
    vm.BindNativeMethod(kScript, "ar_Construct", +[](Global, S a_type) -> ArrayID {
        const auto kind = pure::KindFromName(a_type);
        if (!kind) return 0;
        std::scoped_lock lock(g_lock);
        return g_arrays.Create(*kind);
    });
    vm.BindNativeMethod(kScript, "ar_Size", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return g_arrays.Size(a); });
    vm.BindNativeMethod(kScript, "ar_Box", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return pure::Box(g_arrays, a); });
    // JSON NVSE: the path is relative to the game folder ("data/x.json"), as JIP's file commands are.
    vm.BindNativeMethod(kScript, "ReadFromJSON", +[](Global, S a_path, S a_pointer, std::int32_t, std::int32_t) -> ArrayID {
        std::ranges::replace(a_path, '/', '\\');
        if (a_path.empty() || a_path.front() == '\\' || a_path.find(':') != S::npos || a_path.find("..") != S::npos) return 0;
        std::ifstream in(a_path, std::ios::binary);
        if (!in) {
            spdlog::warn("Fusion:NVSE ReadFromJSON: {} not found", a_path);
            return 0;
        }
        const S text{ std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>() };
        std::scoped_lock lock(g_lock);
        return pure::JsonArray(g_arrays, text, a_pointer);
    });
    vm.BindNativeMethod(kScript, "ar_Dump", +[](Global, ArrayID a) { Dump(a); });
    vm.BindNativeMethod(kScript, "ar_DumpID", +[](Global, ArrayID a) { Dump(a); });
    vm.BindNativeMethod(kScript, "ar_Erase", +[](Global, ArrayID a, V lo, V hi) {
        std::scoped_lock lock(g_lock);
        return g_arrays.Erase(a, ToKey(lo), ToKey(hi));
    });
    vm.BindNativeMethod(kScript, "ar_Sort", +[](Global, ArrayID a, bool desc) { std::scoped_lock lock(g_lock); return g_arrays.Sort(a, desc, false); });
    vm.BindNativeMethod(kScript, "ar_SortAlpha", +[](Global, ArrayID a, bool desc) { std::scoped_lock lock(g_lock); return g_arrays.Sort(a, desc, true, FormName); });
    vm.BindNativeMethod(kScript, "ar_Find", +[](Global, V value, ArrayID a, V lo, V hi) {
        std::scoped_lock lock(g_lock);
        return KeyNumber(g_arrays.Find(a, ToElement(value), ToKey(lo), ToKey(hi)));
    });
    vm.BindNativeMethod(kScript, "ar_FindS", +[](Global, V value, ArrayID a) { std::scoped_lock lock(g_lock); return KeyString(g_arrays.Find(a, ToElement(value))); });
    vm.BindNativeMethod(kScript, "ar_First", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return KeyNumber(g_arrays.First(a)); });
    vm.BindNativeMethod(kScript, "ar_Last", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return KeyNumber(g_arrays.Last(a)); });
    vm.BindNativeMethod(kScript, "ar_FirstS", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return KeyString(g_arrays.First(a)); });
    vm.BindNativeMethod(kScript, "ar_LastS", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return KeyString(g_arrays.Last(a)); });
    vm.BindNativeMethod(kScript, "ar_Next", +[](Global, ArrayID a, V k) {
        std::scoped_lock lock(g_lock);
        const auto key = ToKey(k);
        return KeyNumber(key ? g_arrays.Next(a, *key) : std::nullopt);
    });
    vm.BindNativeMethod(kScript, "ar_Prev", +[](Global, ArrayID a, V k) {
        std::scoped_lock lock(g_lock);
        const auto key = ToKey(k);
        return KeyNumber(key ? g_arrays.Prev(a, *key) : std::nullopt);
    });
    vm.BindNativeMethod(kScript, "ar_NextS", +[](Global, ArrayID a, V k) {
        std::scoped_lock lock(g_lock);
        const auto key = ToKey(k);
        return KeyString(key ? g_arrays.Next(a, *key) : std::nullopt);
    });
    vm.BindNativeMethod(kScript, "ar_PrevS", +[](Global, ArrayID a, V k) {
        std::scoped_lock lock(g_lock);
        const auto key = ToKey(k);
        return KeyString(key ? g_arrays.Prev(a, *key) : std::nullopt);
    });
    vm.BindNativeMethod(kScript, "ar_Keys", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return g_arrays.Keys(a); });
    vm.BindNativeMethod(kScript, "ar_HasKey", +[](Global, ArrayID a, V k) {
        std::scoped_lock lock(g_lock);
        const auto key = ToKey(k);
        return key && g_arrays.HasKey(a, *key);
    });
    vm.BindNativeMethod(kScript, "ar_Copy", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return g_arrays.Copy(a, false); });
    vm.BindNativeMethod(kScript, "ar_DeepCopy", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return g_arrays.Copy(a, true); });
    vm.BindNativeMethod(kScript, "ar_Resize", +[](Global, ArrayID a, std::int32_t n, V pad) { std::scoped_lock lock(g_lock); return g_arrays.Resize(a, n, ToElement(pad)); });
    vm.BindNativeMethod(kScript, "ar_Insert", +[](Global, ArrayID a, std::int32_t i, V v) { std::scoped_lock lock(g_lock); return g_arrays.Insert(a, i, ToElement(v)); });
    vm.BindNativeMethod(kScript, "ar_InsertRange", +[](Global, ArrayID a, std::int32_t i, ArrayID r) { std::scoped_lock lock(g_lock); return g_arrays.InsertRange(a, i, r); });
    vm.BindNativeMethod(kScript, "ar_Append", +[](Global, ArrayID a, V v) { std::scoped_lock lock(g_lock); return g_arrays.Append(a, ToElement(v)); });
    vm.BindNativeMethod(kScript, "ar_List", +[](Global, V e1, V e2, V e3, V e4, V e5, V e6, V e7, V e8, V e9, V e10, V e11, V e12, V e13, V e14, V e15, V e16, V e17, V e18, V e19, V e20) {
        const std::array<V, 20> vars{ e1, e2, e3, e4, e5, e6, e7, e8, e9, e10, e11, e12, e13, e14, e15, e16, e17, e18, e19, e20 };
        std::vector<Element> values;
        for (const auto* v : vars) values.push_back(ToElement(v));
        while (!values.empty() && std::holds_alternative<std::monostate>(values.back())) values.pop_back();
        std::scoped_lock lock(g_lock);
        return g_arrays.FromValues(std::move(values));
    });
    vm.BindNativeMethod(kScript, "ar_Map", +[](Global, V k1, V v1, V k2, V v2, V k3, V v3, V k4, V v4, V k5, V v5, V k6, V v6, V k7, V v7, V k8, V v8, V k9, V v9, V k10, V v10) {
        const std::array<std::pair<V, V>, 10> pairs{ { { k1, v1 }, { k2, v2 }, { k3, v3 }, { k4, v4 }, { k5, v5 }, { k6, v6 }, { k7, v7 }, { k8, v8 }, { k9, v9 }, { k10, v10 } } };
        const auto first = ToKey(k1);
        std::scoped_lock lock(g_lock);
        const auto id = g_arrays.Create(first && std::holds_alternative<std::string>(*first) ? pure::ArrayKind::kStringMap : pure::ArrayKind::kMap);
        for (const auto& [k, v] : pairs) {
            if (const auto key = ToKey(k)) g_arrays.Set(id, *key, ToElement(v));
        }
        return id;
    });
    vm.BindNativeMethod(kScript, "ar_Range", +[](Global, float a_start, float a_end, float a_step) {
        return MakeArray([&](std::vector<Element>& out) {
            if (a_step == 0 || (a_end - a_start) / a_step < 0) return;
            for (double v = a_start; a_step > 0 ? v <= a_end : v >= a_end; v += a_step) out.emplace_back(v);
        });
    });
    vm.BindNativeMethod(kScript, "ar_Packed", +[](Global, ArrayID a) {
        std::scoped_lock lock(g_lock);
        const auto* arr = g_arrays.Get(a);
        return arr && arr->kind == pure::ArrayKind::kArray;
    });
    vm.BindNativeMethod(kScript, "ar_Init", +[](Global, std::int32_t n, V v) {
        const auto value = ToElement(v);
        return MakeArray([&](std::vector<Element>& out) { out.assign(static_cast<std::size_t>(std::max(n, 0)), value); });
    });
    vm.BindNativeMethod(kScript, "ar_DeepEquals", +[](Global, ArrayID a, ArrayID b) { std::scoped_lock lock(g_lock); return g_arrays.DeepEquals(a, b); });
    vm.BindNativeMethod(kScript, "ar_Unique", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); return g_arrays.Unique(a); });
    vm.BindNativeMethod(kScript, "ar_Exists", +[](Global, ArrayID a, V v) {
        std::scoped_lock lock(g_lock);
        const auto* arr = g_arrays.Get(a);
        if (!arr) return false;
        if (arr->kind == pure::ArrayKind::kArray) return g_arrays.Find(a, ToElement(v)).has_value();
        const auto key = ToKey(v);
        return key && g_arrays.HasKey(a, *key);
    });
    vm.BindNativeMethod(kScript, "ar_Count", +[](Global, ArrayID a, V v) { std::scoped_lock lock(g_lock); return g_arrays.CountValue(a, ToElement(v)); });
    vm.BindNativeMethod(kScript, "ar_GetNth", +[](Global, ArrayID a, std::int32_t n) {
        std::scoped_lock lock(g_lock);
        const auto* arr = g_arrays.Get(a);
        if (!arr || n < 0 || n >= static_cast<std::int32_t>(arr->items.size())) return 0.0f;
        const auto& e = std::next(arr->items.begin(), n)->second;
        return static_cast<float>(pure::ArgNumber(std::holds_alternative<double>(e) ? pure::FormatArg{ std::get<double>(e) } : pure::FormatArg{}));
    });
    vm.BindNativeMethod(kScript, "ar_Cat", +[](Global, ArrayID a, ArrayID b, bool overwrite) { std::scoped_lock lock(g_lock); return g_arrays.Cat(a, b, overwrite); });

    vm.BindNativeMethod(kScript, "ar_SetAt", +[](Global, ArrayID a, V k, V v) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        return key && g_arrays.Set(a, *key, ToElement(v));
    });
    vm.BindNativeMethod(kScript, "ar_SetArrayAt", +[](Global, ArrayID a, V k, ArrayID child) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        return key && g_arrays.Get(child) && g_arrays.Set(a, *key, ArrayRef{ child });
    });
    vm.BindNativeMethod(kScript, "ar_GetFloatAt", +[](Global, ArrayID a, V k) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        const auto* e = key ? g_arrays.At(a, *key) : nullptr;
        return e && !std::holds_alternative<FormRef>(*e) && !std::holds_alternative<ArrayRef>(*e)
                   ? static_cast<float>(pure::ArgNumber(e->index() == 1 ? pure::FormatArg{ std::get<double>(*e) } : (e->index() == 2 ? pure::FormatArg{ std::get<std::string>(*e) } : pure::FormatArg{})))
                   : 0.0f;
    });
    vm.BindNativeMethod(kScript, "ar_GetIntAt", +[](Global, ArrayID a, V k) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        const auto* e = key ? g_arrays.At(a, *key) : nullptr;
        const auto* d = e ? std::get_if<double>(e) : nullptr;
        return d ? static_cast<std::int32_t>(*d) : 0;
    });
    vm.BindNativeMethod(kScript, "ar_GetStringAt", +[](Global, ArrayID a, V k) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        const auto* e = key ? g_arrays.At(a, *key) : nullptr;
        return e ? ElementText(*e) : S();
    });
    vm.BindNativeMethod(kScript, "ar_GetFormAt", +[](Global, ArrayID a, V k) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        return FormOf(key ? g_arrays.At(a, *key) : nullptr);
    });
    vm.BindNativeMethod(kScript, "ar_GetArrayAt", +[](Global, ArrayID a, V k) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        const auto* e = key ? g_arrays.At(a, *key) : nullptr;
        const auto* r = e ? std::get_if<ArrayRef>(e) : nullptr;
        return r ? r->id : 0;
    });
    vm.BindNativeMethod(kScript, "ar_TypeAt", +[](Global, ArrayID a, V k) {
        const auto key = ToKey(k);
        std::scoped_lock lock(g_lock);
        const auto* e = key ? g_arrays.At(a, *key) : nullptr;
        return S(e ? pure::TypeName(*e, g_arrays) : "");
    });
    vm.BindNativeMethod(kScript, "ar_Assign", +[](Global, ArrayID a_old, ArrayID a_new) {
        std::scoped_lock lock(g_lock);
        if (a_old != a_new) {
            g_arrays.Retain(a_new);
            g_arrays.ReleaseID(a_old);
        }
        return a_new;
    });
    vm.BindNativeMethod(kScript, "ar_Release", +[](Global, ArrayID a) { std::scoped_lock lock(g_lock); g_arrays.ReleaseID(a); });

    // Mod local data
    vm.BindNativeMethod(kScript, "SetModLocalData", +[](Global, S a_key, V a_value) {
        auto value = ToElement(a_value);
        if (std::holds_alternative<std::monostate>(value)) return false;
        std::scoped_lock lock(g_lock);
        g_modLocalData[pure::ToLowerCopy(a_key)] = std::move(value);
        return true;
    });
    vm.BindNativeMethod(kScript, "GetModLocalData", +[](Global, S a_key) {
        std::scoped_lock lock(g_lock);
        const auto it = g_modLocalData.find(pure::ToLowerCopy(a_key));
        const auto* d = it == g_modLocalData.end() ? nullptr : std::get_if<double>(&it->second);
        return d ? static_cast<float>(*d) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "ModLocalDataExists", +[](Global, S a_key) { std::scoped_lock lock(g_lock); return g_modLocalData.contains(pure::ToLowerCopy(a_key)); });
    vm.BindNativeMethod(kScript, "RemoveModLocalData", +[](Global, S a_key) { std::scoped_lock lock(g_lock); return g_modLocalData.erase(pure::ToLowerCopy(a_key)) > 0; });
    vm.BindNativeMethod(kScript, "GetAllModLocalData", +[](Global) {
        std::scoped_lock lock(g_lock);
        const auto id = g_arrays.Create(pure::ArrayKind::kStringMap);
        for (const auto& [k, v] : g_modLocalData) g_arrays.Set(id, k, v);
        return id;
    });
    vm.BindNativeMethod(kScript, "GetUserTime", +[](Global) {
        SYSTEMTIME t{};
        GetLocalTime(&t);
        std::scoped_lock lock(g_lock);
        const auto id = g_arrays.Create(pure::ArrayKind::kStringMap);
        const std::pair<const char*, WORD> fields[]{ { "Year", t.wYear }, { "Month", t.wMonth }, { "DayOfWeek", t.wDayOfWeek }, { "Day", t.wDay },
                                                      { "Hour", t.wHour }, { "Minute", t.wMinute }, { "Second", t.wSecond }, { "Millisecond", t.wMilliseconds } };
        for (const auto& [name, value] : fields) g_arrays.Set(id, S(name), static_cast<double>(value));
        return id;
    });

    // Game, mods, settings
    vm.BindNativeMethod(kScript, "GetModIndex", +[](Global, S a_name) { return ModIndex(a_name); });
    vm.BindNativeMethod(kScript, "GetNumLoadedMods", +[](Global) {
        auto* data = RE::TESDataHandler::GetSingleton();
        return data ? static_cast<std::int32_t>(data->compiledFileCollection.files.size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetNthModName", +[](Global, std::int32_t i) { return NthModName(i); });
    vm.BindNativeMethod(kScript, "GetSourceModIndex", +[](Global, RE::TESForm* a_form) { return a_form ? static_cast<std::int32_t>(a_form->GetFormID() >> 24) : -1; });
    vm.BindNativeMethod(kScript, "GetLocalRefIndex", +[](Global, RE::TESForm* a_form) {
        if (!a_form) return 0;
        const auto id = a_form->GetFormID();
        return static_cast<std::int32_t>((id >> 24) == 0xFE ? (id & 0xFFF) : (id & 0xFFFFFF));
    });
    vm.BindNativeMethod(kScript, "BuildRef", +[](Global, std::int32_t a_mod, std::int32_t a_local) {
        return RE::TESForm::GetFormByID((static_cast<std::uint32_t>(a_mod) << 24) | (static_cast<std::uint32_t>(a_local) & 0xFFFFFF));
    });
    vm.BindNativeMethod(kScript, "GetType", +[](Global, RE::TESForm* a_form) { return a_form ? FnvFormType(a_form) : 0; });
    vm.BindNativeMethod(kScript, "GetNumericGameSetting", +[](Global, S a_name) { return BarterSettingValue(a_name).value_or(SettingNumber(GameSetting(a_name))); });
    vm.BindNativeMethod(kScript, "GetStringGameSetting", +[](Global, S a_name) { return SettingString(GameSetting(a_name)); });
    vm.BindNativeMethod(kScript, "GetNumericIniSetting", +[](Global, S a_name) { return SettingNumber(RE::GetINISetting(a_name)); });
    vm.BindNativeMethod(kScript, "SetNumericIniSetting", +[](Global, S a_name, float a_value) { SetSettingNumber(RE::GetINISetting(a_name), a_value); });
    vm.BindNativeMethod(kScript, "GetStringIniSetting", +[](Global, S a_name) { return SettingString(RE::GetINISetting(a_name)); });
    vm.BindNativeMethod(kScript, "SetStringIniSetting", +[](Global, S a_name, S a_value) { SetSettingString(RE::GetINISetting(a_name), a_value); });

    // Input
    vm.BindNativeMethod(kScript, "IsKeyPressed", +[](Global, std::int32_t a_code, std::int32_t) { return KeyDown(a_code); });
    vm.BindNativeMethod(kScript, "GetNumKeysPressed", +[](Global) { return static_cast<std::int32_t>(PressedKeys(false).size()); });
    vm.BindNativeMethod(kScript, "GetKeyPress", +[](Global, std::int32_t i) {
        const auto keys = PressedKeys(false);
        return i >= 0 && i < static_cast<std::int32_t>(keys.size()) ? keys[i] : -1;
    });
    vm.BindNativeMethod(kScript, "GetNumMouseButtonsPressed", +[](Global) { return static_cast<std::int32_t>(PressedKeys(true).size()); });
    vm.BindNativeMethod(kScript, "GetMouseButtonPress", +[](Global, std::int32_t i) {
        const auto keys = PressedKeys(true);
        return i >= 0 && i < static_cast<std::int32_t>(keys.size()) ? keys[i] : -1;
    });
    vm.BindNativeMethod(kScript, "GetPressedKeys", +[](Global) {
        return MakeArray([](std::vector<Element>& out) {
            for (const auto k : PressedKeys(false)) out.emplace_back(static_cast<double>(k));
        });
    });
    for (const auto* name : { "TapKey", "MenuTapKey" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, std::int32_t k) {
            SendKey(k, true);
            SendKey(k, false);
        });
    }
    for (const auto* name : { "HoldKey", "MenuHoldKey" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, std::int32_t k) { SendKey(k, true); });
    }
    for (const auto* name : { "ReleaseKey", "MenuReleaseKey" }) {
        vm.BindNativeMethod(kScript, name, +[](Global, std::int32_t k) { SendKey(k, false); });
    }
    vm.BindNativeMethod(kScript, "GetControl", +[](Global, std::int32_t c) { return ControlKey(c, RE::INPUT_DEVICE::kKeyboard); });
    vm.BindNativeMethod(kScript, "GetAltControl", +[](Global, std::int32_t c) { return ControlKey(c, RE::INPUT_DEVICE::kMouse); });

    // Forms, inventory, equipment
    vm.BindNativeMethod(kScript, "SetNumericGameSetting", +[](Global, S a_name, float a_value) {
        if (!SetBarterSetting(a_name, a_value)) SetSettingNumber(GameSetting(a_name), a_value);
    });
    // FNV string settings label Fusion HUD's menus; Fallout 4's own strings stay untouched (a converted mod resets
    // them to New Vegas text when it is done).
    vm.BindNativeMethod(kScript, "con_SetGameSetting", +[](Global, S a_name, S a_value) {
        if (!a_name.empty() && (a_name.front() == 's' || a_name.front() == 'S')) {
            const auto* bridge = providers::Find<FusionPapyrus_MenuXml>(providers::kMenuXml);
            if (FUSIONPAPYRUS_PROVIDER_HAS(bridge, setMenuSetting)) bridge->setMenuSetting(a_name.c_str(), a_value.c_str());
            return;
        }
        const auto value = static_cast<float>(pure::ToNumber(a_value, false));
        if (!SetBarterSetting(a_name, value)) SetSettingNumber(GameSetting(a_name), value);
    });
    vm.BindNativeMethod(kScript, "CompareNames", +[](Global, RE::TESForm* a_target, RE::TESForm* a_object) {
        return a_target && a_object && RE::TESFullName::GetFullName(*a_target) == RE::TESFullName::GetFullName(*a_object);
    });
    vm.BindNativeMethod(kScript, "GetRaceName", +[](Global, RE::Actor* a_actor) {
        return a_actor && a_actor->race ? S(RE::TESFullName::GetFullName(*a_actor->race)) : S();
    });
    vm.BindNativeMethod(kScript, "GetNameOfClass", +[](Global, RE::TESNPC* a_base) {
        return a_base && a_base->cl ? S(RE::TESFullName::GetFullName(*reinterpret_cast<RE::TESForm*>(a_base->cl))) : S();
    });
    vm.BindNativeMethod(kScript, "GetPerkRank", +[](Global, RE::BGSPerk* a_perk, RE::Actor* a_actor) {
        std::int32_t rank = 0;
        for (auto* perk = a_perk; perk && a_actor && a_actor->GetPerkRank(perk) > 0 && rank < 100; perk = perk->nextPerk) ++rank;
        return rank ? rank : -1;
    });
    vm.BindNativeMethod(kScript, "GetNumItems", +[](Global, RE::TESObjectREFR* a_ref) {
        auto* inventory = a_ref ? a_ref->inventoryList : nullptr;
        if (!inventory) return 0;
        RE::BSAutoReadLock lock{ inventory->rwLock };
        return static_cast<std::int32_t>(std::ranges::count_if(inventory->data, [](const auto& item) { return item.object && item.GetCount() > 0; }));
    });
    vm.BindNativeMethod(kScript, "GetInventoryObject", +[](Global, RE::TESObjectREFR* a_ref, std::int32_t a_index) -> RE::TESForm* {
        auto* inventory = a_ref ? a_ref->inventoryList : nullptr;
        if (!inventory || a_index < 0) return nullptr;
        RE::BSAutoReadLock lock{ inventory->rwLock };
        for (const auto& item : inventory->data) {
            if (item.object && item.GetCount() > 0 && a_index-- == 0) return item.object;
        }
        return nullptr;
    });
    vm.BindNativeMethod(kScript, "GetEquippedObject", +[](Global, RE::Actor* a_actor, std::int32_t a_slot) -> RE::TESForm* {
        using B = RE::BIPED_OBJECT;
        static constexpr B slots[]{ B::kHairTop, B::kHairLong, B::kBody, B::kLeftHand, B::kRightHand, B::kWeaponHand, B::kPipboy, B::kNone,
                                    B::kNeck, B::kHeadband, B::kHairTop, B::kEyes, B::kNone, B::kNone, B::kHeadband, B::kNeck,
                                    B::kMouth, B::kUnnamed1, B::kUnnamed2, B::kUnnamed3 };
        if (!a_actor || a_slot < 0 || a_slot >= static_cast<std::int32_t>(std::size(slots)) || slots[a_slot] == B::kNone) return nullptr;
        const auto& biped = a_actor->biped;
        return biped ? biped->object[std::to_underlying(slots[a_slot])].parent.object : nullptr;
    });

    // Base factions
    vm.BindNativeMethod(kScript, "GetBaseNumFactions", +[](Global, RE::TESNPC* a_base) {
        const auto* f = Factions(a_base);
        return f ? static_cast<std::int32_t>(f->size()) : 0;
    });
    vm.BindNativeMethod(kScript, "GetBaseNthFaction", +[](Global, std::int32_t i, RE::TESNPC* a_base) -> RE::TESForm* {
        const auto* f = Factions(a_base);
        return f && i >= 0 && i < static_cast<std::int32_t>(f->size()) ? FactionForm((*f)[i]) : nullptr;
    });
    vm.BindNativeMethod(kScript, "GetBaseNthRank", +[](Global, std::int32_t i, RE::TESNPC* a_base) {
        const auto* f = Factions(a_base);
        return f && i >= 0 && i < static_cast<std::int32_t>(f->size()) ? static_cast<std::int32_t>((*f)[i].rank) : 0;
    });
    vm.BindNativeMethod(kScript, "GetBaseFactions", +[](Global, RE::TESNPC* a_base) {
        return MakeArray([&](std::vector<Element>& out) {
            if (const auto* f = Factions(a_base)) {
                for (const auto& r : *f) {
                    if (const auto* form = FactionForm(r)) out.emplace_back(FormRef{ form->GetFormID() });
                }
            }
        });
    });
    vm.BindNativeMethod(kScript, "GetBaseRanks", +[](Global, RE::TESNPC* a_base) {
        return MakeArray([&](std::vector<Element>& out) {
            if (const auto* f = Factions(a_base)) {
                for (const auto& r : *f) {
                    if (FactionForm(r)) out.emplace_back(static_cast<double>(r.rank));
                }
            }
        });
    });

    // xFOSE (Fallout 3) commands xNVSE dropped
    vm.BindNativeMethod(kScript, "GetCurrentQuest", +[](Global) -> RE::TESQuest* {
        auto* data = RE::TESDataHandler::GetSingleton();
        if (!data) return nullptr;
        constexpr auto kTracked = static_cast<std::uint16_t>(RE::QuestFlag::kActive);
        constexpr auto kRunning = static_cast<std::uint16_t>(RE::QuestFlag::kEnabled);
        for (auto* quest : data->GetFormArray<RE::TESQuest>())
            if (quest && (quest->data.flags & kTracked) && (quest->data.flags & kRunning)) return quest;
        return nullptr;
    });
    vm.BindNativeMethod(kScript, "IsOffLimits", +[](Global, RE::TESObjectREFR* a_ref, RE::Actor* a_actor) {
        if (!a_ref || !a_actor) return false;
        auto* target = a_ref;
        // FO3 keeps an exterior door's ownership on its linked (interior) door; the porting tool keeps that layout.
        const auto* cell = a_ref->GetParentCell();
        const auto* base = a_ref->GetObjectReference();
        if (cell && !cell->IsInterior() && base && base->GetFormType() == RE::ENUM_FORM_ID::kDOOR && a_ref->extraList) {
            if (const auto* teleport = a_ref->extraList->GetByType<RE::ExtraTeleport>()) {
                const auto linked = teleport->teleportData ? teleport->teleportData->linkedDoor.get() : nullptr;
                if (!linked) return false;
                target = linked.get();
            }
        }
        using IsAnOwner_t = bool (*)(RE::TESObjectREFR*, const RE::Actor*, bool, bool);
        static REL::Relocation<IsAnOwner_t> isAnOwner{ ids::TESObjectREFRIsAnOwner };
        // abRequiresOwner false: an unowned reference counts as the actor's, as xFOSE returns 0 without an owner.
        return !isAnOwner(target, a_actor, true, false);
    });
    vm.BindNativeMethod(kScript, "ModelPathIncludes", +[](Global, S a_text, RE::TESForm* a_item) {
        auto* ref = a_item ? a_item->As<RE::TESObjectREFR>() : nullptr;
        auto* base = ref ? ref->GetObjectReference() : a_item;
        auto* model = base ? RE::fallout_cast<RE::TESModel*>(base) : nullptr;
        return model && !a_text.empty() && pure::Find(model->GetModel(), a_text, 0, -1, false) >= 0;
    });

    spdlog::info("Fusion:NVSE natives bound");
    return true;
}

// --- JIP section ---
std::recursive_mutex& ArrayLock() { return g_lock; }
pure::ArrayStore& Arrays() { return g_arrays; }
// --- end JIP section ---
}

// ---- JohnnyGuitar / SUP: array_var store access for other namespaces ----
namespace fusionpapyrus::nvse {
std::int32_t FnvFormTypeOf(const RE::TESForm* a_form) { return a_form ? FnvFormType(a_form) : 0; }

void WithArrays(const std::function<void(pure::ArrayStore&)>& a_fn)
{
    std::scoped_lock lock(g_lock);
    a_fn(g_arrays);
}
}
// ---- end JohnnyGuitar / SUP ----

