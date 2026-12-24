#include "pch.h"

#include "Actor.h"
#include "Item.h"

namespace fusionpapyrus::gameplay::actors {
namespace {
std::optional<pure::GunState> GunState(RE::Actor* a_actor)
{
    if (!a_actor) return std::nullopt;
    return static_cast<pure::GunState>(std::to_underlying(static_cast<RE::GUN_STATE>(a_actor->gunState)));
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    vm.BindNativeMethod(kScript, "GetEquippedItems", +[](Global, RE::Actor* a_actor) {
        std::vector<RE::TESForm*> items;
        auto* inventory = a_actor ? a_actor->inventoryList : nullptr;
        if (!inventory) return items;
        RE::BSAutoReadLock lock{ inventory->rwLock };
        for (const auto& entry : inventory->data) {
            for (auto* stack = entry.stackData.get(); stack; stack = stack->nextStack.get()) {
                if (stack->IsEquipped()) {
                    items.push_back(entry.object);
                    break;
                }
            }
        }
        return items;
    });
    vm.BindNativeMethod(kScript, "GetGunState", +[](Global, RE::Actor* a_actor) {
        const auto state = GunState(a_actor);
        return state ? static_cast<std::int32_t>(*state) : -1;
    });
    vm.BindNativeMethod(kScript, "IsReloading", +[](Global, RE::Actor* a_actor) { return GunState(a_actor) == pure::GunState::kReloading; });
    vm.BindNativeMethod(kScript, "IsSighted", +[](Global, RE::Actor* a_actor) {
        const auto state = GunState(a_actor);
        return state && pure::IsSighted(*state);
    });
    vm.BindNativeMethod(kScript, "IsFiring", +[](Global, RE::Actor* a_actor) {
        const auto state = GunState(a_actor);
        return state && pure::IsFiring(*state);
    });

    spdlog::info("Fusion:Actors natives bound");
    return true;
}
}
