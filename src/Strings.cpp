#include "pch.h"

#include "StringPure.h"
#include "Strings.h"

namespace fusionpapyrus::strings {
namespace {
using Global = std::monostate;
using Str = std::string;
using StrArray = std::optional<std::vector<std::string>>;
namespace p = pure;
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    vm.BindNativeMethod(kScript, "Split", +[](Global, Str s, Str delim, std::int32_t limit) { return p::Split(s, delim, limit); });
    vm.BindNativeMethod(kScript, "Join", +[](Global, StrArray parts, Str delim) { return parts ? p::Join(*parts, delim) : Str{}; });
    vm.BindNativeMethod(kScript, "Replace", +[](Global, Str s, Str find, Str repl, bool cs) { return p::Replace(s, find, repl, cs); });
    vm.BindNativeMethod(kScript, "Trim", +[](Global, Str s) { return p::Trim(s); });
    vm.BindNativeMethod(kScript, "TrimStart", +[](Global, Str s) { return p::TrimStart(s); });
    vm.BindNativeMethod(kScript, "TrimEnd", +[](Global, Str s) { return p::TrimEnd(s); });
    vm.BindNativeMethod(kScript, "ToUpper", +[](Global, Str s) { return p::ToUpper(std::move(s)); });
    vm.BindNativeMethod(kScript, "ToLower", +[](Global, Str s) { return p::ToLower(std::move(s)); });
    vm.BindNativeMethod(kScript, "StartsWith", +[](Global, Str s, Str prefix, bool cs) { return p::StartsWith(s, prefix, cs); });
    vm.BindNativeMethod(kScript, "EndsWith", +[](Global, Str s, Str suffix, bool cs) { return p::EndsWith(s, suffix, cs); });
    vm.BindNativeMethod(kScript, "Contains", +[](Global, Str s, Str find, bool cs) { return p::Contains(s, find, cs); });
    vm.BindNativeMethod(kScript, "IndexOf", +[](Global, Str s, Str find, std::int32_t start, bool cs) { return p::IndexOf(s, find, start, cs); });
    vm.BindNativeMethod(kScript, "LastIndexOf", +[](Global, Str s, Str find, std::int32_t start, bool cs) { return p::LastIndexOf(s, find, start, cs); });
    vm.BindNativeMethod(kScript, "Substring", +[](Global, Str s, std::int32_t start, std::int32_t len) { return p::Substring(s, start, len); });
    vm.BindNativeMethod(kScript, "Left", +[](Global, Str s, std::int32_t n) { return p::Left(s, n); });
    vm.BindNativeMethod(kScript, "Right", +[](Global, Str s, std::int32_t n) { return p::Right(s, n); });
    vm.BindNativeMethod(kScript, "GetLength", +[](Global, Str s) { return static_cast<std::int32_t>(s.size()); });
    vm.BindNativeMethod(kScript, "PadLeft", +[](Global, Str s, std::int32_t width, Str pad) { return p::PadLeft(s, width, pad); });
    vm.BindNativeMethod(kScript, "PadRight", +[](Global, Str s, std::int32_t width, Str pad) { return p::PadRight(s, width, pad); });
    vm.BindNativeMethod(kScript, "Repeat", +[](Global, Str s, std::int32_t count) { return p::Repeat(s, count); });
    vm.BindNativeMethod(kScript, "Reverse", +[](Global, Str s) { return p::Reverse(std::move(s)); });
    vm.BindNativeMethod(kScript, "IsWhitespace", +[](Global, Str s) { return p::IsWhitespace(s); });

    vm.BindNativeMethod(kScript, "IsInt", +[](Global, Str s) { std::int32_t v; return p::TryInt(s, v); });
    vm.BindNativeMethod(kScript, "IsFloat", +[](Global, Str s) { float v; return p::TryFloat(s, v); });
    vm.BindNativeMethod(kScript, "IsBool", +[](Global, Str s) { bool v; return p::TryBool(s, v); });
    vm.BindNativeMethod(kScript, "ToInt", +[](Global, Str s, std::int32_t fallback) { std::int32_t v; return p::TryInt(s, v) ? v : fallback; });
    vm.BindNativeMethod(kScript, "ToFloat", +[](Global, Str s, float fallback) { float v; return p::TryFloat(s, v) ? v : fallback; });
    vm.BindNativeMethod(kScript, "ToBool", +[](Global, Str s, bool fallback) { bool v; return p::TryBool(s, v) ? v : fallback; });
    vm.BindNativeMethod(kScript, "IntToHex", +[](Global, std::int32_t value, std::int32_t digits) { return p::IntToHex(value, digits); });
    vm.BindNativeMethod(kScript, "HexToInt", +[](Global, Str s) { return p::HexToInt(s); });

    vm.BindNativeMethod(kScript, "Format", +[](Global, Str fmt, StrArray values) { return p::Format(fmt, values.value_or(std::vector<Str>{})); });
    vm.BindNativeMethod(kScript, "CharAt", +[](Global, Str s, std::int32_t i) { return p::CharAt(s, i); });
    vm.BindNativeMethod(kScript, "GetCharCode", +[](Global, Str s, std::int32_t i) { return p::GetCharCode(s, i); });
    vm.BindNativeMethod(kScript, "FromCharCode", +[](Global, std::int32_t code) { return p::FromCharCode(code); });
    vm.BindNativeMethod(kScript, "Compare", +[](Global, Str a, Str b, bool cs, bool natural) { return p::Compare(a, b, cs, natural); });
    vm.BindNativeMethod(kScript, "Wrap", +[](Global, Str s, std::int32_t width) { return p::Wrap(s, width); });
    return true;
}
}
