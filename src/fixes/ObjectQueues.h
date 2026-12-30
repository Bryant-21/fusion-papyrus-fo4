#pragma once
// Game-free linking of extra nodes into an engine free list, shared by src/fixes/ObjectQueues.cpp and the host tests.
#include <intrin.h>

#include <cstddef>
#include <span>
#include <type_traits>

namespace fusionpapyrus::fixes::objectqueues
{
    // Links a_extra behind the pool's own nodes. Only a pool with every one of its own nodes free and nothing else in
    // the list is touched. Returns the number of free nodes found: a_pool.elems' size when the nodes were linked.
    template <class Pool, class Node, std::size_t N>
    std::size_t Link(Pool& a_pool, std::array<Node, N>& a_extra)
    {
        auto* lock = reinterpret_cast<volatile long*>(&a_pool.lock);
        while (_InterlockedCompareExchange(lock, 1, 0) != 0)
            _mm_pause();
        constexpr std::size_t size = std::extent_v<decltype(a_pool.elems)>;
        std::size_t count = 0;
        Node* last = nullptr;
        for (Node* node = a_pool.free; node && count <= size; node = node->next, ++count)
            last = node;
        if (count == size) {
            for (std::size_t i = 0; i + 1 < a_extra.size(); ++i)
                a_extra[i].next = &a_extra[i + 1];
            a_extra.back().next = nullptr;
            last->next = a_extra.data();
        }
        _InterlockedExchange(lock, 0);
        return count;
    }

    // kGameDataReady with true: the script machine exists. It is built anew, with its own nodes only, whenever the game
    // reloads its data, and the message comes again then.
    void OnGameDataReady(bool a_enabled);
}
