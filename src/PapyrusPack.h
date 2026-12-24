#pragma once
// Safe Papyrus packing for return types the framework's PapyrusCompat.h does not cover (CommonLibF4's generic
// Form packer creates unbound objects through the wrong VM slot on OG and AE). Included from pch.h so every
// translation unit sees these explicit specializations. Add a type here before any native returns it.
namespace RE::BSScript {
template <>
void PackVariable<Actor>(Variable& value, const volatile Actor* form);

template <>
void PackVariable<BGSLocation>(Variable& value, const volatile BGSLocation* form);

template <>
void PackVariable<BGSOutfit>(Variable& value, const volatile BGSOutfit* form);

// gameplay
template <>
void PackVariable<TESAmmo>(Variable& value, const volatile TESAmmo* form);

template <>
void PackVariable<BGSMod::Attachment::Mod>(Variable& value, const volatile BGSMod::Attachment::Mod* form);
// end gameplay
// ---- Fusion:Starfield ----
template <>
void PackVariable<TESQuest>(Variable& value, const volatile TESQuest* form);
// ---- end Fusion:Starfield ----
// ---- Debug (Fusion:Debug) ----
// Var[] parameters: the generic unpacker assumes every element is a boxed Var and reads a raw element's payload
// as a pointer; this one accepts both. Pointers stay valid while the native runs (the frame holds the array).
template <>
std::vector<const Variable*> UnpackVariable<std::vector<const Variable*>>(const Variable& value);
// ---- end Debug ----
// A native's const Variable* argument. The generic unpacker assumes a boxed Var; for a parameter declared as an object
// type (BindSelfNative) the argument is the object itself, which that would read as a Variable.
template <>
const Variable* UnpackVariable<Variable>(const Variable& value);
// ---- JohnnyGuitar / SUP ----
template <>
void PackVariable<TESWorldSpace>(Variable& value, const volatile TESWorldSpace* form);
// ---- end JohnnyGuitar / SUP ----
}

namespace fusionpapyrus {
// Binds a native that takes its first parameter as const Variable* (any form, alias or effect script) and whose script
// declares it ScriptObject: the VM does not bind a native whose types differ from its script's.
template <class Fn>
void BindSelfNative(RE::BSScript::IVirtualMachine& a_vm, std::string_view a_script, std::string_view a_name, Fn a_fn)
{
    auto* native = new RE::BSScript::NativeFunction(a_script, a_name, a_fn, false);
    native->descTable.entries[0].second = RE::BSScript::GetTypeInfo<RE::BSScript::Object>().value_or(nullptr);
    if (!a_vm.BindNativeMethod(native)) spdlog::error("{}: {} not bound", a_script, a_name);
}
}
