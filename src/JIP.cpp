#include "pch.h"

#include "JIP.h"
#include "EditorIdCache.h"
#include "JIPActor2.h"
#include "JIPPure.h"
#include "kNVSE.h"
#include "NVSE.h"
#include "NVSEPure.h"
#include "ScriptPath.h"
#include "Store.h"
#include "fusionframework/Paths.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <mutex>
#include <set>
#include <unordered_map>

namespace fusionpapyrus::jip {
namespace {
using Global = std::monostate;
using RE::TESForm;
using S = std::string;
using nvse::pure::ArrayID;
using nvse::pure::ArrayKind;
using nvse::pure::Element;

std::uint32_t IDOf(const TESForm* a_form) { return a_form ? a_form->GetFormID() : 0; }

TESForm* FormOf(const std::optional<store::Value>& a_value)
{
    const auto* f = a_value ? std::get_if<store::FormRef>(&*a_value) : nullptr;
    return f && f->id ? TESForm::GetFormByID(f->id) : nullptr;
}

float FloatOf(const std::optional<store::Value>& a_value)
{
    if (!a_value) return 0.0f;
    if (const auto* d = std::get_if<double>(&*a_value)) return static_cast<float>(*d);
    if (const auto* i = std::get_if<std::int32_t>(&*a_value)) return static_cast<float>(*i);
    return 0.0f;
}

S StringOf(const std::optional<store::Value>& a_value)
{
    const auto* s = a_value ? std::get_if<std::string>(&*a_value) : nullptr;
    return s ? *s : S();
}

std::int32_t TypeOf(const std::optional<store::Value>& a_value) { return a_value ? pure::TypeOf(*a_value) : pure::kTypeNone; }

// ---------------------------------------------------------------------------------------------------------
// array_var results (Fusion:NVSE's store)
// ---------------------------------------------------------------------------------------------------------

Element ToElement(const store::Value& a_value)
{
    if (const auto* d = std::get_if<double>(&a_value)) return *d;
    if (const auto* i = std::get_if<std::int32_t>(&a_value)) return static_cast<double>(*i);
    if (const auto* s = std::get_if<std::string>(&a_value)) return *s;
    return nvse::pure::FormRef{ std::get<store::FormRef>(a_value).id };
}

std::optional<store::Value> ToValue(const Element& a_element)
{
    if (const auto* d = std::get_if<double>(&a_element)) return store::Value{ *d };
    if (const auto* s = std::get_if<std::string>(&a_element)) return store::Value{ *s };
    if (const auto* f = std::get_if<nvse::pure::FormRef>(&a_element)) return store::Value{ store::FormRef{ f->id } };
    return std::nullopt;
}

ArrayID MakeArray(const std::vector<Element>& a_values)
{
    std::scoped_lock lock(nvse::ArrayLock());
    return nvse::Arrays().FromValues(a_values);
}

ArrayID MakeArray(const store::List& a_values)
{
    std::vector<Element> out;
    for (const auto& v : a_values) out.push_back(ToElement(v));
    return MakeArray(out);
}

ArrayID MakeForms(const std::vector<std::uint32_t>& a_ids)
{
    std::vector<Element> out;
    for (const auto id : a_ids) out.emplace_back(nvse::pure::FormRef{ id });
    return MakeArray(out);
}

// Values of an array_var in key order (nested arrays and empty elements are skipped).
store::List ReadArray(ArrayID a_id)
{
    store::List out;
    std::scoped_lock lock(nvse::ArrayLock());
    if (const auto* a = nvse::Arrays().Get(a_id)) {
        for (const auto& [key, element] : a->items) {
            if (auto v = ToValue(element)) out.push_back(std::move(*v));
        }
    }
    return out;
}

ArrayID MakeStringMap(const std::vector<std::pair<S, Element>>& a_items)
{
    std::scoped_lock lock(nvse::ArrayLock());
    auto& arrays = nvse::Arrays();
    const auto id = arrays.Create(ArrayKind::kStringMap);
    for (const auto& [key, value] : a_items) arrays.Set(id, nvse::pure::Key{ key }, value);
    return id;
}

// ---------------------------------------------------------------------------------------------------------
// Keywords (AssignKeyword): session-only string tags on base forms, as in JIP.
// ---------------------------------------------------------------------------------------------------------

std::mutex g_keywordLock;
std::unordered_map<S, std::set<std::uint32_t>> g_keywords;  // lower-case keyword -> base form IDs

S Lower(S a_text)
{
    std::ranges::transform(a_text, a_text.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return a_text;
}

TESForm* BaseOf(TESForm* a_form)
{
    auto* ref = a_form ? a_form->As<RE::TESObjectREFR>() : nullptr;
    return ref ? ref->GetObjectReference() : a_form;
}

void AssignKeyword(std::set<std::uint32_t>& a_set, TESForm* a_form, int a_depth)
{
    if (!a_form || a_depth > 8) return;
    if (const auto* list = a_form->As<RE::BGSListForm>()) {
        list->ForEachForm([&](TESForm* f) {
            AssignKeyword(a_set, f, a_depth + 1);
            return RE::BSContainer::ForEachResult::kContinue;
        });
        return;
    }
    if (auto* base = BaseOf(a_form)) a_set.insert(base->GetFormID());
}

// ---------------------------------------------------------------------------------------------------------
// Ref-map iteration cursor (RefMapArrayGetFirst / GetNext), one per array name.
// ---------------------------------------------------------------------------------------------------------

std::mutex g_cursorLock;
std::map<S, std::uint32_t, store::ILess> g_cursors;

ArrayID RefMapStep(const S& a_name, bool a_first)
{
    const auto name = pure::ParseVarName(a_name);
    if (!name) return 0;
    std::optional<std::uint32_t> after;
    std::scoped_lock lock(g_cursorLock);
    if (!a_first) {
        const auto it = g_cursors.find(a_name);
        if (it == g_cursors.end()) return 0;
        after = it->second;
    }
    const auto next = pure::RefMapNext(store::Get(), *name, after);
    if (!next) {
        g_cursors.erase(a_name);
        return 0;
    }
    g_cursors[a_name] = next->first;
    return MakeArray(std::vector<Element>{ nvse::pure::FormRef{ next->first }, ToElement(next->second) });
}

// ---------------------------------------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------------------------------------

// Stays relative: the INI functions take narrow names, and the game's own folder may not fit the code page.
std::optional<std::filesystem::path> GamePath(const std::optional<S>& a_relative) { return a_relative ? ScriptPath(*a_relative) : std::nullopt; }

std::optional<std::filesystem::path> IniFile(const S& a_file) { return a_file.empty() ? std::nullopt : GamePath(pure::IniPath(a_file)); }

std::optional<std::filesystem::path> DataPath(const S& a_path)
{
    const auto p = pure::SafeRelativePath(a_path);
    return p ? GamePath("Data\\" + *p) : std::nullopt;
}

void MakeParentDirs(const std::filesystem::path& a_file)
{
    std::error_code ec;
    std::filesystem::create_directories(a_file.parent_path(), ec);
}

S IniRead(const S& a_section, const S& a_key, const std::filesystem::path& a_file)
{
    std::vector<char> buf(0x4000);
    const auto n = ::GetPrivateProfileStringA(a_section.c_str(), a_key.c_str(), "", buf.data(), static_cast<DWORD>(buf.size()), fusionframework::paths::AnsiName(a_file).c_str());
    return S(buf.data(), n);
}

bool IniWrite(const S& a_section, const char* a_key, const char* a_value, const std::filesystem::path& a_file)
{
    MakeParentDirs(a_file);
    return ::WritePrivateProfileStringA(a_section.c_str(), a_key, a_value, fusionframework::paths::AnsiName(a_file).c_str()) != 0;
}

// Double-NUL-separated list from the profile API (section names, "key=value" lines).
std::vector<S> SplitNulList(const std::vector<char>& a_buf, DWORD a_length)
{
    std::vector<S> out;
    for (DWORD i = 0; i < a_length;) {
        S item(a_buf.data() + i);
        if (item.empty()) break;
        i += static_cast<DWORD>(item.size()) + 1;
        out.push_back(std::move(item));
    }
    return out;
}

ArrayID ListFolder(const S& a_folder, const S& a_filter, bool a_folders)
{
    const auto dir = pure::SafeRelativePath(a_folder);
    const auto filter = pure::SafeRelativePath(a_filter.empty() ? S("*") : a_filter);
    if (!dir || !filter) return 0;
    const auto pattern = GamePath("Data\\" + *dir + "\\" + *filter);
    std::vector<Element> names;
    WIN32_FIND_DATAA data{};
    if (const auto find = pattern ? ::FindFirstFileA(fusionframework::paths::AnsiName(*pattern).c_str(), &data) : INVALID_HANDLE_VALUE; find != INVALID_HANDLE_VALUE) {
        do {
            const S name = data.cFileName;
            const bool isFolder = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
            if (name != "." && name != ".." && isFolder == a_folders) names.emplace_back(name);
        } while (::FindNextFileA(find, &data));
        ::FindClose(find);
    }
    return MakeArray(names);
}
}

std::int32_t MakeFormsArray(const std::vector<std::uint32_t>& a_ids) { return MakeForms(a_ids); }

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using pure::ParseVarName;

    // Auxiliary variables
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetSize", +[](Global, S a_name, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n ? pure::AuxSize(store::Get(), *n, IDOf(a_owner)) : 0;
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetType", +[](Global, S a_name, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n ? TypeOf(pure::AuxGet(store::Get(), *n, IDOf(a_owner), a_index)) : 0;
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetFloat", +[](Global, S a_name, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n ? FloatOf(pure::AuxGet(store::Get(), *n, IDOf(a_owner), a_index)) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetRef", +[](Global, S a_name, std::int32_t a_index, TESForm* a_owner) -> TESForm* {
        const auto n = ParseVarName(a_name);
        return n ? FormOf(pure::AuxGet(store::Get(), *n, IDOf(a_owner), a_index)) : nullptr;
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetString", +[](Global, S a_name, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n ? StringOf(pure::AuxGet(store::Get(), *n, IDOf(a_owner), a_index)) : S();
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableSetFloat", +[](Global, S a_name, float a_value, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n && pure::AuxSet(store::Get(), *n, IDOf(a_owner), a_index, static_cast<double>(a_value));
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableSetRef", +[](Global, S a_name, TESForm* a_value, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n && pure::AuxSet(store::Get(), *n, IDOf(a_owner), a_index, store::FormRef{ IDOf(a_value) });
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableSetString", +[](Global, S a_name, S a_value, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n && pure::AuxSet(store::Get(), *n, IDOf(a_owner), a_index, std::move(a_value));
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetAsArray", +[](Global, S a_name, TESForm* a_owner) -> ArrayID {
        const auto n = ParseVarName(a_name);
        const auto values = n ? pure::AuxValues(store::Get(), *n, IDOf(a_owner)) : store::List{};
        return values.empty() ? 0 : MakeArray(values);
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableSetFromArray", +[](Global, S a_name, ArrayID a_array, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n ? pure::AuxAssign(store::Get(), *n, IDOf(a_owner), ReadArray(a_array)) : 0;
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableGetAll", +[](Global, std::int32_t a_type, TESForm* a_owner) -> ArrayID {
        const auto vars = pure::AuxAll(store::Get(), a_type, IDOf(a_owner));
        if (vars.empty()) return 0;
        std::vector<std::pair<S, Element>> items;
        for (const auto& [name, values] : vars) items.emplace_back(name, nvse::pure::ArrayRef{ MakeArray(values) });
        return MakeStringMap(items);
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableErase", +[](Global, S a_name, std::int32_t a_index, TESForm* a_owner) {
        const auto n = ParseVarName(a_name);
        return n ? pure::AuxErase(store::Get(), *n, IDOf(a_owner), a_index) : -1;
    });
    vm.BindNativeMethod(kScript, "AuxiliaryVariableEraseAll", +[](Global, std::int32_t a_type, TESForm* a_owner) {
        pure::AuxEraseAll(store::Get(), a_type, IDOf(a_owner));
    });

    // Ref-map arrays
    vm.BindNativeMethod(kScript, "RefMapArrayGetSize", +[](Global, S a_name) {
        const auto n = ParseVarName(a_name);
        return n ? static_cast<std::int32_t>(pure::RefMapKeys(store::Get(), *n).size()) : 0;
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetType", +[](Global, S a_name, TESForm* a_key) {
        const auto n = ParseVarName(a_name);
        return n ? TypeOf(pure::RefMapGet(store::Get(), *n, IDOf(a_key))) : 0;
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetFloat", +[](Global, S a_name, TESForm* a_key) {
        const auto n = ParseVarName(a_name);
        return n ? FloatOf(pure::RefMapGet(store::Get(), *n, IDOf(a_key))) : 0.0f;
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetRef", +[](Global, S a_name, TESForm* a_key) -> TESForm* {
        const auto n = ParseVarName(a_name);
        return n ? FormOf(pure::RefMapGet(store::Get(), *n, IDOf(a_key))) : nullptr;
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetString", +[](Global, S a_name, TESForm* a_key) {
        const auto n = ParseVarName(a_name);
        return n ? StringOf(pure::RefMapGet(store::Get(), *n, IDOf(a_key))) : S();
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetValue", +[](Global, S a_name, TESForm* a_key) -> ArrayID {
        const auto n = ParseVarName(a_name);
        const auto v = n ? pure::RefMapGet(store::Get(), *n, IDOf(a_key)) : std::nullopt;
        return v ? MakeArray(std::vector<Element>{ ToElement(*v) }) : 0;
    });
    vm.BindNativeMethod(kScript, "RefMapArraySetFloat", +[](Global, S a_name, float a_value, TESForm* a_key) {
        if (const auto n = ParseVarName(a_name)) pure::RefMapSet(store::Get(), *n, IDOf(a_key), static_cast<double>(a_value));
    });
    vm.BindNativeMethod(kScript, "RefMapArraySetRef", +[](Global, S a_name, TESForm* a_value, TESForm* a_key) {
        if (const auto n = ParseVarName(a_name)) pure::RefMapSet(store::Get(), *n, IDOf(a_key), store::FormRef{ IDOf(a_value) });
    });
    vm.BindNativeMethod(kScript, "RefMapArraySetString", +[](Global, S a_name, S a_value, TESForm* a_key) {
        if (const auto n = ParseVarName(a_name)) pure::RefMapSet(store::Get(), *n, IDOf(a_key), std::move(a_value));
    });
    vm.BindNativeMethod(kScript, "RefMapArraySetValue", +[](Global, S a_name, ArrayID a_array, TESForm* a_key) {
        const auto n = ParseVarName(a_name);
        auto values = ReadArray(a_array);
        if (n && values.size() == 1) pure::RefMapSet(store::Get(), *n, IDOf(a_key), std::move(values.front()));
    });
    vm.BindNativeMethod(kScript, "RefMapArrayErase", +[](Global, S a_name, TESForm* a_key) {
        const auto n = ParseVarName(a_name);
        return n ? pure::RefMapErase(store::Get(), *n, IDOf(a_key)) : 0;
    });
    vm.BindNativeMethod(kScript, "RefMapArrayDestroy", +[](Global, S a_name) {
        if (const auto n = ParseVarName(a_name)) pure::RefMapDestroy(store::Get(), *n);
    });
    vm.BindNativeMethod(kScript, "RefMapArrayValidate", +[](Global, S a_name) {
        const auto n = ParseVarName(a_name);
        return n ? pure::RefMapValidate(store::Get(), *n, [](std::uint32_t id) { return TESForm::GetFormByID(id) != nullptr; }) : 0;
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetKeys", +[](Global, S a_name) -> ArrayID {
        const auto n = ParseVarName(a_name);
        const auto keys = n ? pure::RefMapKeys(store::Get(), *n) : std::vector<std::uint32_t>{};
        return keys.empty() ? 0 : MakeForms(keys);
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetAll", +[](Global, std::int32_t a_type) -> ArrayID {
        const auto all = pure::RefMapAll(store::Get(), a_type);
        if (all.empty()) return 0;
        std::vector<std::pair<S, Element>> items;
        for (const auto& [name, keys] : all) items.emplace_back(name, nvse::pure::ArrayRef{ MakeForms(keys) });
        return MakeStringMap(items);
    });
    vm.BindNativeMethod(kScript, "RefMapArrayGetFirst", +[](Global, S a_name) { return RefMapStep(a_name, true); });
    vm.BindNativeMethod(kScript, "RefMapArrayGetNext", +[](Global, S a_name) { return RefMapStep(a_name, false); });

    // Keywords
    vm.BindNativeMethod(kScript, "AssignKeyword", +[](Global, TESForm* a_form, S a_keyword) {
        if (!a_form || a_keyword.empty()) return;
        std::scoped_lock lock(g_keywordLock);
        AssignKeyword(g_keywords[Lower(a_keyword)], a_form, 0);
    });
    vm.BindNativeMethod(kScript, "HasKeyword", +[](Global, TESForm* a_form, S a_keyword) {
        const auto* base = BaseOf(a_form);
        std::scoped_lock lock(g_keywordLock);
        const auto it = g_keywords.find(Lower(a_keyword));
        return base && it != g_keywords.end() && it->second.contains(base->GetFormID());
    });
    vm.BindNativeMethod(kScript, "GetKeywordForms", +[](Global, S a_keyword) {
        std::vector<std::uint32_t> ids;
        {
            std::scoped_lock lock(g_keywordLock);
            if (const auto it = g_keywords.find(Lower(a_keyword)); it != g_keywords.end()) ids.assign(it->second.begin(), it->second.end());
        }
        return MakeForms(ids);
    });

    // INI files under Data\config
    vm.BindNativeMethod(kScript, "GetINIFloat", +[](Global, S a_name, S a_file) {
        const auto key = pure::SplitIniKey(a_name);
        const auto file = IniFile(a_file);
        if (!key || !file) return 0.0f;
        const auto text = IniRead(key->first, key->second, *file);
        return text.empty() ? 0.0f : static_cast<float>(std::strtod(text.c_str(), nullptr));
    });
    vm.BindNativeMethod(kScript, "GetINIString", +[](Global, S a_name, S a_file) {
        const auto key = pure::SplitIniKey(a_name);
        const auto file = IniFile(a_file);
        return key && file ? IniRead(key->first, key->second, *file) : S();
    });
    vm.BindNativeMethod(kScript, "SetINIFloat", +[](Global, S a_name, float a_value, S a_file) {
        const auto key = pure::SplitIniKey(a_name);
        const auto file = IniFile(a_file);
        return key && file && IniWrite(key->first, key->second.c_str(), std::format("{}", a_value).c_str(), *file);
    });
    vm.BindNativeMethod(kScript, "SetINIString", +[](Global, S a_name, S a_value, S a_file) {
        const auto key = pure::SplitIniKey(a_name);
        const auto file = IniFile(a_file);
        return key && file && IniWrite(key->first, key->second.c_str(), a_value.c_str(), *file);
    });
    vm.BindNativeMethod(kScript, "RemoveINIKey", +[](Global, S a_name, S a_file) {
        const auto key = pure::SplitIniKey(a_name);
        const auto file = IniFile(a_file);
        return key && file && std::filesystem::exists(*file) && IniWrite(key->first, key->second.c_str(), nullptr, *file);
    });
    vm.BindNativeMethod(kScript, "RemoveINISection", +[](Global, S a_section, S a_file) {
        const auto file = IniFile(a_file);
        return !a_section.empty() && file && std::filesystem::exists(*file) && IniWrite(a_section, nullptr, nullptr, *file);
    });
    vm.BindNativeMethod(kScript, "GetINISection", +[](Global, S a_section, S a_file, bool a_numeric) -> ArrayID {
        const auto file = IniFile(a_file);
        if (a_section.empty() || !file) return 0;
        std::vector<char> buf(0x10000);
        const auto n = ::GetPrivateProfileSectionA(a_section.c_str(), buf.data(), static_cast<DWORD>(buf.size()), fusionframework::paths::AnsiName(*file).c_str());
        std::vector<std::pair<S, Element>> items;
        for (const auto& line : SplitNulList(buf, n)) {
            const auto eq = line.find('=');
            if (eq == S::npos || eq + 1 == line.size()) continue;
            auto value = line.substr(eq + 1);
            items.emplace_back(line.substr(0, eq), a_numeric ? Element{ std::strtod(value.c_str(), nullptr) } : Element{ std::move(value) });
        }
        return MakeStringMap(items);
    });
    vm.BindNativeMethod(kScript, "SetINISection", +[](Global, S a_section, ArrayID a_map, S a_file) {
        const auto file = IniFile(a_file);
        if (a_section.empty() || !file) return false;
        S lines;
        {
            std::scoped_lock lock(nvse::ArrayLock());
            const auto* a = nvse::Arrays().Get(a_map);
            if (!a || a->kind != ArrayKind::kStringMap || a->items.empty()) return false;
            for (const auto& [key, value] : a->items) {
                lines += std::get<std::string>(key) + "=";
                if (const auto* s = std::get_if<std::string>(&value)) lines += *s;
                else if (const auto* d = std::get_if<double>(&value)) lines += std::format("{}", *d);
                lines.push_back('\0');
            }
        }
        lines.push_back('\0');
        MakeParentDirs(*file);
        return ::WritePrivateProfileSectionA(a_section.c_str(), lines.data(), fusionframework::paths::AnsiName(*file).c_str()) != 0;
    });
    vm.BindNativeMethod(kScript, "GetINISectionNames", +[](Global, S a_file) -> ArrayID {
        const auto file = IniFile(a_file);
        if (!file) return 0;
        std::vector<char> buf(0x4000);
        const auto n = ::GetPrivateProfileSectionNamesA(buf.data(), static_cast<DWORD>(buf.size()), fusionframework::paths::AnsiName(*file).c_str());
        std::vector<Element> names;
        for (auto& s : SplitNulList(buf, n)) names.emplace_back(std::move(s));
        return MakeArray(names);
    });

    // Files and folders
    vm.BindNativeMethod(kScript, "FileExists", +[](Global, S a_path, bool a_folder) {
        const auto p = DataPath(a_path);
        std::error_code ec;
        return p && (a_folder ? std::filesystem::is_directory(*p, ec) : std::filesystem::is_regular_file(*p, ec));
    });
    vm.BindNativeMethod(kScript, "GetFilesInFolder", +[](Global, S a_folder, S a_filter) {
        if (const auto kfs = knvse::KfFilesInFolder(a_folder, a_filter); !kfs.empty()) return MakeArray(std::vector<Element>(kfs.begin(), kfs.end()));
        return ListFolder(a_folder, a_filter, false);
    });
    vm.BindNativeMethod(kScript, "GetFoldersInFolder", +[](Global, S a_folder, S a_filter) { return ListFolder(a_folder, a_filter, true); });
    vm.BindNativeMethod(kScript, "ReadStringFromFile", +[](Global, S a_path, std::int32_t a_startAt, std::int32_t a_lineCount) {
        const auto p = GamePath(pure::SafeRelativePath(a_path));
        std::ifstream in(p ? *p : std::filesystem::path(), std::ios::binary);
        if (!p || !in) return S();
        S text(0x4000, '\0');  // JIP reads at most one script string's worth
        in.read(text.data(), static_cast<std::streamsize>(text.size()));
        text.resize(static_cast<std::size_t>(in.gcount()));
        return pure::SliceLines(text, a_startAt, a_lineCount);
    });
    vm.BindNativeMethod(kScript, "WriteStringToFile", +[](Global, S a_path, bool a_append, S a_text) {
        const auto p = GamePath(pure::SafeRelativePath(a_path));
        if (!p) return false;
        MakeParentDirs(*p);
        std::ofstream out(*p, std::ios::binary | (a_append ? std::ios::app : std::ios::trunc));
        out << a_text;
        return static_cast<bool>(out);
    });
    vm.BindNativeMethod(kScript, "GetTimeStamp", +[](Global) {
        const auto now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        return pure::TimeStamp(local);
    });

    // Strings
    vm.BindNativeMethod(kScript, "sv_RegexMatch", +[](Global, S a_text, S a_pattern) { return pure::RegexMatch(a_text, a_pattern); });
    vm.BindNativeMethod(kScript, "sv_RegexSearch", +[](Global, S a_text, S a_pattern) {
        std::vector<Element> out;
        for (auto& m : pure::RegexSearch(a_text, a_pattern)) out.emplace_back(std::move(m));
        return MakeArray(out);
    });
    vm.BindNativeMethod(kScript, "sv_RegexReplace", +[](Global, S a_text, S a_replaceAndPattern) { return pure::RegexReplace(a_text, a_replaceAndPattern); });

    // Forms and references
    vm.BindNativeMethod(kScript, "RefToString", +[](Global, TESForm* a_form, bool a_self) {
        auto* form = a_self ? a_form : BaseOf(a_form);
        if (!form) return S();
        if (form->IsCreated()) return pure::RefString("", form->GetFormID() & 0xFFFFFF);
        const auto* file = form->GetFile(0);
        return file ? pure::RefString(file->GetFilename(), form->GetLocalFormID()) : S();
    });
    vm.BindNativeMethod(kScript, "StringToRef", +[](Global, S a_text) -> TESForm* {
        const auto r = pure::ParseRefString(a_text);
        if (r.plugin) {
            if (!r.id) return nullptr;
            if (r.plugin->empty()) return TESForm::GetFormByID(0xFF000000 | (*r.id & 0xFFFFFF));
            auto* data = RE::TESDataHandler::GetSingleton();
            const auto* file = data ? data->LookupModByName(*r.plugin) : nullptr;
            if (!file || file->GetCompileIndex() == 0xFF) return nullptr;
            const auto id = file->GetCompileIndex() == 0xFE ? 0xFE000000 | (std::uint32_t(file->GetSmallFileCompileIndex()) << 12) | (*r.id & 0xFFF)
                                                            : (std::uint32_t(file->GetCompileIndex()) << 24) | (*r.id & 0xFFFFFF);
            return TESForm::GetFormByID(id);
        }
        if (auto* form = fusionpapyrus::edid::Find(a_text)) return form;
        return r.id ? TESForm::GetFormByID(*r.id) : nullptr;
    });
    vm.BindNativeMethod(kScript, "ListToArray", +[](Global, RE::BGSListForm* a_list) -> ArrayID {
        if (!a_list) return 0;
        std::vector<std::uint32_t> ids;
        a_list->ForEachForm([&](TESForm* f) {
            ids.push_back(f->GetFormID());
            return RE::BSContainer::ForEachResult::kContinue;
        });
        return MakeForms(ids);
    });
    vm.BindNativeMethod(kScript, "GetActorsByProcessingLevel", +[](Global, std::int32_t a_level) -> ArrayID {
        auto* lists = RE::ProcessLists::GetSingleton();
        if (!lists || a_level < 0 || a_level > 3) return 0;
        const RE::BSTArray<RE::ActorHandle>* levels[]{ &lists->highActorHandles, &lists->middleHighActorHandles, &lists->middleLowActorHandles, &lists->lowActorHandles };
        std::vector<std::uint32_t> ids;
        for (const auto& handle : *levels[a_level]) {
            if (const auto actor = handle.get()) ids.push_back(actor->GetFormID());
        }
        return ids.empty() ? 0 : MakeForms(ids);
    });

    vm.BindNativeMethod(kScript, "GetIsRagdolled", +[](Global, RE::Actor* a_actor) {
        return a_actor && a_actor->knockState != std::to_underlying(RE::KNOCK_STATE_ENUM::kNormal);
    });

    RegisterActor2(vm);

    spdlog::info("Fusion:JIP natives bound");
    return world::Register(a_vm);
}
}
