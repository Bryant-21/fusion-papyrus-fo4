#include "pch.h"

#include "Array.h"
#include "ArrayPure.h"

namespace fusionpapyrus::array {
namespace {
using Global = std::monostate;
namespace p = pure;

// Forms sort by FormID (None first): pointer order would differ from run to run.
template <class T>
bool Less(const T& a, const T& b)
{
    if constexpr (std::is_pointer_v<T>) {
        return (a ? a->GetFormID() : 0) < (b ? b->GetFormID() : 0);
    } else {
        return p::Traits<T>::Less(a, b);
    }
}

std::string NameOf(RE::TESForm* a_form)
{
    if (!a_form) return {};
    if (auto* ref = a_form->As<RE::TESObjectREFR>()) {
        const char* name = ref->GetDisplayFullName();
        return name ? name : "";
    }
    return std::string(RE::TESFullName::GetFullName(*a_form));
}

// Case-insensitive natural name order; equal names keep FormID order.
template <class T>
std::vector<T> SortByName(std::vector<T> a, bool descending)
{
    std::vector<std::pair<std::string, T>> keyed;
    for (auto* form : a) keyed.emplace_back(NameOf(form), form);
    const auto before = [](const auto& x, const auto& y) {
        const auto c = strings::pure::Compare(x.first, y.first, false, true);
        return c != 0 ? c < 0 : Less(x.second, y.second);
    };
    std::ranges::stable_sort(keyed, [&](const auto& x, const auto& y) { return descending ? before(y, x) : before(x, y); });
    for (std::size_t i = 0; i < a.size(); ++i) a[i] = keyed[i].second;
    return a;
}

// Every typed function is bound once per element type as <Op><Suffix>: SortInt, SliceForm, ...
// None arrays arrive as empty optionals and behave like empty arrays.
template <class T>
void BindTyped(RE::BSScript::IVirtualMachine& vm, std::string_view suffix)
{
    using A = std::optional<std::vector<T>>;
    using V = std::vector<T>;
    const auto name = [&](std::string_view op) { return std::string(op).append(suffix); };

    vm.BindNativeMethod(kScript, name("Sort"), +[](Global, A a, bool descending) { return p::Sort(a.value_or(V{}), descending, &Less<T>); });
    vm.BindNativeMethod(kScript, name("Slice"), +[](Global, A a, std::int32_t start, std::int32_t end) { return p::Slice(a.value_or(V{}), start, end); });
    vm.BindNativeMethod(kScript, name("Concat"), +[](Global, A a, A b) { return p::Concat(a.value_or(V{}), b.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Reverse"), +[](Global, A a) { return p::Reverse(a.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Unique"), +[](Global, A a) { return p::Unique(a.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Count"), +[](Global, A a, T v) { return p::Count(a.value_or(V{}), v); });
    vm.BindNativeMethod(kScript, name("Create"), +[](Global, std::int32_t size, T v) { return p::Create(size, v); });
    vm.BindNativeMethod(kScript, name("Insert"), +[](Global, A a, std::int32_t index, T v) { return p::Insert(a.value_or(V{}), index, v); });
    vm.BindNativeMethod(kScript, name("Shuffle"), +[](Global, A a) { return p::Shuffle(a.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Intersect"), +[](Global, A a, A b) { return p::Intersect(a.value_or(V{}), b.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Union"), +[](Global, A a, A b) { return p::Union(a.value_or(V{}), b.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Except"), +[](Global, A a, A b) { return p::Except(a.value_or(V{}), b.value_or(V{})); });
}

template <class T>
void BindNumeric(RE::BSScript::IVirtualMachine& vm, std::string_view suffix)
{
    using A = std::optional<std::vector<T>>;
    using V = std::vector<T>;
    const auto name = [&](std::string_view op) { return std::string(op).append(suffix); };

    vm.BindNativeMethod(kScript, name("Min"), +[](Global, A a) { return p::Min(a.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Max"), +[](Global, A a) { return p::Max(a.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Sum"), +[](Global, A a) { return p::Sum(a.value_or(V{})); });
    vm.BindNativeMethod(kScript, name("Average"), +[](Global, A a) { return p::Average(a.value_or(V{})); });
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    BindTyped<std::int32_t>(vm, "Int");
    BindTyped<float>(vm, "Float");
    BindTyped<std::string>(vm, "String");
    BindTyped<RE::TESForm*>(vm, "Form");
    BindTyped<RE::TESObjectREFR*>(vm, "Ref");
    BindNumeric<std::int32_t>(vm, "Int");
    BindNumeric<float>(vm, "Float");

    using Forms = std::optional<std::vector<RE::TESForm*>>;
    using Refs = std::optional<std::vector<RE::TESObjectREFR*>>;
    vm.BindNativeMethod(kScript, "SortFormsByName", +[](Global, Forms a, bool descending) { return SortByName(a.value_or(std::vector<RE::TESForm*>{}), descending); });
    vm.BindNativeMethod(kScript, "SortRefsByName", +[](Global, Refs a, bool descending) { return SortByName(a.value_or(std::vector<RE::TESObjectREFR*>{}), descending); });
    return true;
}
}
