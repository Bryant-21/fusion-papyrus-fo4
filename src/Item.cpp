#include "pch.h"

#include "Item.h"

namespace fusionpapyrus::gameplay {
namespace {
std::uint32_t EquippedStackID(RE::TESObjectREFR* a_ref, RE::TESBoundObject* a_object)
{
    std::uint32_t found = pure::kNoStack;
    WithStack(a_ref, a_object, -1, [&](RE::BGSInventoryItem&, std::uint32_t a_stackID, RE::BGSInventoryItem::Stack&) { found = a_stackID; });
    return found;
}

void Reequip(RE::Actor* a_actor, RE::TESBoundObject* a_object)
{
    const auto stackID = EquippedStackID(a_actor, a_object);
    auto* equip = RE::ActorEquipManager::GetSingleton();
    if (stackID == pure::kNoStack || !equip) return;
    const RE::BGSObjectInstance unequip{ a_object, nullptr };
    equip->UnequipObject(a_actor, &unequip, 1, nullptr, pure::kNoStack, false, false, true, false, nullptr);
    const RE::BGSObjectInstance reequip{ a_object, nullptr };
    equip->EquipObject(a_actor, reequip, stackID, 1, nullptr, true, false, true, false, false);
}

std::vector<RE::BGSMod::Attachment::Mod*> StackMods(RE::BGSInventoryItem::Stack& a_stack)
{
    std::vector<RE::BGSMod::Attachment::Mod*> mods;
    const auto* instance = a_stack.extra ? a_stack.extra->GetByType<RE::BGSObjectInstanceExtra>() : nullptr;
    if (!instance || !instance->values) return mods;
    for (const auto& index : instance->GetIndexData()) {
        auto* form = RE::TESForm::GetFormByID(index.objectID);
        auto* mod = form ? form->As<RE::BGSMod::Attachment::Mod>() : nullptr;
        if (mod && !index.disabled) mods.push_back(mod);
    }
    return mods;
}

bool QueueModChange(RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index, RE::BGSMod::Attachment::Mod* a_mod, bool a_attach)
{
    auto* object = ResolveItem(a_ref, a_item);
    if (!a_mod || !object || !WithStack(a_ref, object, a_index, [](auto&, auto, auto&) {})) return false;
    QueueStackWrite(a_ref, object, a_index, [=](RE::TESObjectREFR& a_container, RE::BGSInventoryItem::StackDataCompareFunctor& a_compare) {
        bool success = false;
        RE::BGSInventoryItem::ModifyModDataFunctor write{ a_mod, pure::ModSlotIndex(a_attach), a_attach, &success };
        // A split-off copy of an equipped stack keeps the equip flag, so the modified item is the one re-equipped.
        write.transferEquippedToSplitStack = true;
        a_container.FindAndWriteStackDataForInventoryItem(object, a_compare, write);
    });
    return true;
}
}

void QueueStackWrite(RE::TESObjectREFR* a_ref, RE::TESBoundObject* a_object, std::int32_t a_index,
                     std::function<void(RE::TESObjectREFR&, RE::BGSInventoryItem::StackDataCompareFunctor&)> a_write)
{
    const auto handle = a_ref->GetHandle();
    F4SE::GetTaskInterface()->AddTask([handle, a_object, a_index, write = std::move(a_write)] {
        const auto ref = handle.get();
        if (!ref) return;
        bool wasEquipped = false;
        WithStack(ref.get(), a_object, a_index, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) { wasEquipped = a_stack.IsEquipped(); });
        if (a_index < 0) {
            RE::BGSInventoryItem::FindEquippedStackFunctor compare;
            write(*ref, compare);
        } else {
            RE::BGSInventoryItem::CheckStackIDFunctor compare{ static_cast<std::uint32_t>(a_index) };
            write(*ref, compare);
        }
        if (auto* actor = ref->As<RE::Actor>(); actor && wasEquipped) Reequip(actor, a_object);
    });
}

namespace items {
bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;
    using Mod = RE::BGSMod::Attachment::Mod;

    vm.BindNativeMethod(kScript, "GetInstanceCount", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item) {
        std::int32_t count = 0;
        while (WithStack(a_ref, a_item, count, [](auto&, auto, auto&) {})) ++count;
        return count;
    });
    vm.BindNativeMethod(kScript, "GetInstanceItemCount", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        std::int32_t count = 0;
        WithStack(a_ref, a_item, a_index, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) { count = static_cast<std::int32_t>(a_stack.GetCount()); });
        return count;
    });
    vm.BindNativeMethod(kScript, "IsInstanceEquipped", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        bool equipped = false;
        WithStack(a_ref, a_item, a_index, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) { equipped = a_stack.IsEquipped(); });
        return equipped;
    });
    vm.BindNativeMethod(kScript, "GetInstanceMods", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        std::vector<Mod*> mods;
        WithStack(a_ref, a_item, a_index, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) { mods = StackMods(a_stack); });
        return mods;
    });
    vm.BindNativeMethod(kScript, "GetInstanceLegendaryMod", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) -> Mod* {
        Mod* legendary = nullptr;
        WithStack(a_ref, a_item, a_index, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) {
            if (a_stack.extra) legendary = a_stack.extra->GetLegendaryMod();
        });
        return legendary;
    });
    vm.BindNativeMethod(kScript, "GetInstanceName", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        std::string name;
        WithStack(a_ref, a_item, a_index, [&](RE::BGSInventoryItem& a_entry, std::uint32_t a_stackID, auto&) {
            if (const char* full = a_entry.GetDisplayFullName(a_stackID)) name = full;
        });
        return name;
    });
    vm.BindNativeMethod(kScript, "GetInstanceValue", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        std::int32_t value = 0;
        WithStack(a_ref, a_item, a_index, [&](RE::BGSInventoryItem& a_entry, std::uint32_t a_stackID, auto&) { value = a_entry.GetInventoryValue(a_stackID, false); });
        return value;
    });
    vm.BindNativeMethod(kScript, "GetInstanceWeight", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        float weight = 0.0f;
        WithStack(a_ref, a_item, a_index, [&](RE::BGSInventoryItem& a_entry, std::uint32_t a_stackID, auto&) {
            const auto* data = a_entry.GetInstanceData(a_stackID);
            const float instanceWeight = data ? data->GetWeight() : -1.0f;
            const auto* base = a_entry.object->As<RE::TESWeightForm>();
            weight = instanceWeight >= 0.0f ? instanceWeight : base ? base->GetFormWeight() : 0.0f;
        });
        return weight;
    });
    vm.BindNativeMethod(kScript, "GetInstanceHealth", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index) {
        float health = -1.0f;
        WithStack(a_ref, a_item, a_index, [&](auto&, auto, RE::BGSInventoryItem::Stack& a_stack) {
            if (a_stack.extra && a_stack.extra->HasType(RE::EXTRA_DATA_TYPE::kHealth)) health = a_stack.extra->GetHealthPerc();
        });
        return health;
    });
    vm.BindNativeMethod(kScript, "SetInstanceHealth", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index, float a_health) {
        auto* object = ResolveItem(a_ref, a_item);
        if (!object || !WithStack(a_ref, object, a_index, [](auto&, auto, auto&) {})) return false;
        QueueStackWrite(a_ref, object, a_index, [=](RE::TESObjectREFR& a_container, RE::BGSInventoryItem::StackDataCompareFunctor& a_compare) {
            RE::BGSInventoryItem::SetHealthFunctor write{ std::clamp(a_health, 0.0f, 1.0f) };
            a_container.FindAndWriteStackDataForInventoryItem(object, a_compare, write);
        });
        return true;
    });
    vm.BindNativeMethod(kScript, "AttachModToInstance", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index, Mod* a_mod) {
        return QueueModChange(a_ref, a_item, a_index, a_mod, true);
    });
    vm.BindNativeMethod(kScript, "RemoveModFromInstance", +[](Global, RE::TESObjectREFR* a_ref, RE::TESForm* a_item, std::int32_t a_index, Mod* a_mod) {
        return QueueModChange(a_ref, a_item, a_index, a_mod, false);
    });
    spdlog::info("Fusion:Items natives bound");
    return true;
}
}
}
