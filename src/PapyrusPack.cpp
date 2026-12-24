#include "pch.h"

namespace RE::BSScript {
namespace {
template <class T>
void Pack(Variable& value, const volatile T* form, const char* what)
{
    value = nullptr;
    if (!form) return;
    const auto* game = GameVM::GetSingleton();
    const auto vm = game ? game->GetVM() : nullptr;
    if (!vm || !fusionframework::papyrus::PackForm(*vm, GetVMTypeID<T>(), const_cast<const T*>(form), value)) {
        spdlog::error("Papyrus: failed to pack {} result", what);
    }
}
}

template <>
void PackVariable<Actor>(Variable& value, const volatile Actor* form)
{
    Pack(value, form, "Actor");
}

template <>
void PackVariable<BGSLocation>(Variable& value, const volatile BGSLocation* form)
{
    Pack(value, form, "Location");
}

template <>
void PackVariable<BGSOutfit>(Variable& value, const volatile BGSOutfit* form)
{
    Pack(value, form, "Outfit");
}
// gameplay
template <>
void PackVariable<TESAmmo>(Variable& value, const volatile TESAmmo* form)
{
    Pack(value, form, "Ammo");
}

template <>
void PackVariable<BGSMod::Attachment::Mod>(Variable& value, const volatile BGSMod::Attachment::Mod* form)
{
    Pack(value, form, "ObjectMod");
}
// end gameplay

// ---- Fusion:Starfield ----
template <>
void PackVariable<TESQuest>(Variable& value, const volatile TESQuest* form)
{
    Pack(value, form, "Quest");
}
// ---- end Fusion:Starfield ----

// ---- Debug (Fusion:Debug) ----
template <>
std::vector<const Variable*> UnpackVariable<std::vector<const Variable*>>(const Variable& value)
{
    std::vector<const Variable*> out;
    const auto array = value.is<Array>() ? get<Array>(value) : nullptr;
    if (!array) return out;
    for (const auto& element : array->elements) out.push_back(element.is<Variable>() ? get<Variable>(element) : &element);
    return out;
}
// ---- end Debug ----
template <>
const Variable* UnpackVariable<Variable>(const Variable& value)
{
    return value.is<Variable>() ? get<Variable>(value) : &value;
}
// ---- JohnnyGuitar / SUP ----
template <>
void PackVariable<TESWorldSpace>(Variable& value, const volatile TESWorldSpace* form)
{
    Pack(value, form, "WorldSpace");
}
// ---- end JohnnyGuitar / SUP ----
}
