#pragma once

#include "ItemPure.h"

#include <functional>

// Inventory-instance plumbing shared by Fusion:Items and Fusion:Weapons.
// An instance is (container, base item, index): index 0..n-1 is that stack of the item, a negative index the
// equipped stack; a None item on an actor means its equipped weapon (equip index 0).
namespace fusionpapyrus::gameplay {
using Global = std::monostate;

namespace items {
inline constexpr auto kScript = "Fusion:Items";
bool Register(RE::BSScript::IVirtualMachine* a_vm);
}

inline RE::TESObjectWEAP* EquippedWeapon(RE::Actor* a_actor)
{
    if (!a_actor) return nullptr;
    RE::BGSObjectInstance equipped{ nullptr, nullptr };
    a_actor->GetEquippedItem(&equipped, RE::BGSEquipIndex{ 0 });
    return equipped.object ? equipped.object->As<RE::TESObjectWEAP>() : nullptr;
}

inline RE::TESBoundObject* ResolveItem(RE::TESObjectREFR* a_ref, RE::TESForm* a_item)
{
    if (a_item) return a_item->As<RE::TESBoundObject>();
    return EquippedWeapon(a_ref ? a_ref->As<RE::Actor>() : nullptr);
}

// Calls a_visit(item, stackID, stack) under the inventory read lock; false when the instance does not exist.
template <class F>
bool WithStack(RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index, F&& a_visit)
{
    auto* object = ResolveItem(a_ref, a_item);
    auto* inventory = a_ref ? a_ref->inventoryList : nullptr;
    if (!object || !inventory) return false;
    RE::BSAutoReadLock lock{ inventory->rwLock };
    for (auto& entry : inventory->data) {
        if (entry.object != object) continue;
        std::vector<bool> equipped;
        for (auto* stack = entry.stackData.get(); stack; stack = stack->nextStack.get()) equipped.push_back(stack->IsEquipped());
        const auto stackID = pure::SelectStack(equipped, a_index);
        if (stackID == pure::kNoStack) return false;
        a_visit(entry, stackID, *entry.GetStackByID(stackID));
        return true;
    }
    return false;
}

// Rewrites one stack on the main thread (inventory writes and re-equips are not VM-thread safe). When the
// stack was equipped by an actor it is unequipped and equipped again so the new instance applies, as the
// engine's own AttachModToInventoryItem does.
void QueueStackWrite(RE::TESObjectREFR* a_ref, RE::TESBoundObject* a_object, std::int32_t a_index,
                     std::function<void(RE::TESObjectREFR&, RE::BGSInventoryItem::StackDataCompareFunctor&)> a_write);
}
