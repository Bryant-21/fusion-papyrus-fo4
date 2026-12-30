#include "pch.h"
#include "ObjectQueues.h"

namespace fusionpapyrus::fixes::objectqueues
{
    namespace
    {
        using Functor = RE::BSTSmartPointer<RE::GameScript::DelayFunctor>;
        using Node = RE::BSTFreeListElem<Functor>;
        constexpr std::size_t kExtra = 7680;  // 8192 with the game's own 512

        // Static: a node may still be queued while the game shuts down.
        std::array<std::array<Node, kExtra>, 4> g_nodes;
    }

    void OnGameDataReady(bool a_enabled)
    {
        auto* game = RE::GameVM::GetSingleton();
        if (!a_enabled || !game)
            return;
        auto& vm = game->GetRuntimeData();
        const std::array pools{ &vm.renderSafeFunctorPool1, &vm.renderSafeFunctorPool2, &vm.postRenderFunctorPool1, &vm.postRenderFunctorPool2 };
        const std::array queues{ &vm.renderSafeFunctorQueue1, &vm.renderSafeFunctorQueue2, &vm.postRenderFunctorQueue1, &vm.postRenderFunctorQueue2 };
        for (std::size_t i = 0; i < pools.size(); ++i)
            if (queues[i]->freeList != pools[i]) {
                spdlog::warn("Object change queues unchanged: queue {} does not use its own pool", i);
                return;
            }
        for (std::size_t i = 0; i < pools.size(); ++i) {
            const auto found = Link(*pools[i], g_nodes[i]);
            if (found == std::size(pools[i]->elems))
                spdlog::info("Object change queue {}: room for {} entries", i, found + kExtra);
            else
                spdlog::warn("Object change queue {} unchanged: {} free entries, expected {}", i, found, std::size(pools[i]->elems));
        }
    }
}
