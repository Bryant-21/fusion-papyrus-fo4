#include "fusionframework/Game.h"
#include "PapyrusBufferedReads.h"
#include "PatchRuntime.h"
#include "../GameIDs.h"

#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

namespace fusionpapyrus::fixes::bufferedreads
{
    namespace
    {
        // Store offsets are identical in all three verified bodies; Stream's flags layout is not.
        struct Store
        {
            std::uintptr_t* vtable;
            std::byte storage[0x18];
            std::uint64_t position;
            void* stream;
            void* name;
            bool open;
            bool good;
        };
        static_assert(offsetof(Store, position) == 0x20);
        static_assert(offsetof(Store, stream) == 0x28);
        static_assert(offsetof(Store, open) == 0x38);
        using Read = std::uint32_t (*)(Store*, std::uint64_t, std::uint8_t*);
        using Seek = std::uint32_t (*)(Store*, std::int64_t, std::uint32_t);
        using Close = void (*)(Store*);
        using Destroy = void* (*)(Store*, std::uint32_t);
        using Open = bool (*)(Store*, const char*);
        using StreamRead = std::uint32_t (*)(void*, void*, std::uint64_t, std::uint64_t&);
        using StreamSeek = std::uint32_t (*)(void*, std::int64_t, std::uint32_t, std::uint64_t&);
        std::array<std::uintptr_t, 5> g_original{};
        std::uintptr_t g_looseRead = 0;
        struct BufferState
        {
            std::mutex mutex;
            std::unordered_map<Store*, std::vector<std::uint8_t>> entries;
        };
        std::unique_ptr<BufferState> g_state;

        void Forget(Store* a_store)
        {
            std::lock_guard lock(g_state->mutex);
            g_state->entries.erase(a_store);
        }

        bool SetStreamPosition(Store* a_store)
        {
            auto* vtable = *static_cast<std::uintptr_t**>(a_store->stream);
            std::uint64_t actual = 0;
            return reinterpret_cast<StreamSeek>(vtable[9])(a_store->stream,
                static_cast<std::int64_t>(a_store->position), 0, actual) == 0 && actual == a_store->position;
        }

        std::uint32_t ReadHook(Store* a_store, std::uint64_t a_count, std::uint8_t* a_out)
        {
            if (a_store->open && a_store->good) {
                std::lock_guard lock(g_state->mutex);
                const auto found = g_state->entries.find(a_store);
                if (found != g_state->entries.end())
                    return ReadBuffer(found->second, a_store->position, { a_out, static_cast<std::size_t>(a_count) });
            }
            return reinterpret_cast<Read>(g_original[0])(a_store, a_count, a_out);
        }

        std::uint32_t SeekHook(Store* a_store, std::int64_t a_offset, std::uint32_t a_mode)
        {
            bool buffered;
            {
                std::lock_guard lock(g_state->mutex);
                buffered = g_state->entries.contains(a_store);
            }
            if (buffered && !SetStreamPosition(a_store)) {
                a_store->good = false;
                return 1;
            }
            return reinterpret_cast<Seek>(g_original[1])(a_store, a_offset, a_mode);
        }

        void CloseHook(Store* a_store)
        {
            Forget(a_store);
            reinterpret_cast<Close>(g_original[2])(a_store);
        }

        void* DestroyHook(Store* a_store, std::uint32_t a_flags)
        {
            Forget(a_store);
            return reinterpret_cast<Destroy>(g_original[3])(a_store, a_flags);
        }

        bool OpenHook(Store* a_store, const char* a_name)
        {
            const bool alreadyOpen = a_store->open;
            if (!alreadyOpen)
                Forget(a_store);
            const bool opened = reinterpret_cast<Open>(g_original[4])(a_store, a_name);
            if (!opened || alreadyOpen)
                return opened;
            auto* vtable = *static_cast<std::uintptr_t**>(a_store->stream);
            if (vtable[6] != g_looseRead)
                return true;
            const auto size = reinterpret_cast<std::uint64_t (*)(Store*)>(a_store->vtable[1])(a_store);
            // shortcut: unusually large PEX files use vanilla reads; raise the ceiling only with a real script requiring it.
            if (!size || size > kMaxBufferedSize)
                return true;
            try {
                std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
                std::uint64_t read = 0;
                const auto result = reinterpret_cast<StreamRead>(vtable[6])(a_store->stream, bytes.data(), size, read);
                if (!SetStreamPosition(a_store)) {
                    a_store->good = false;
                    return false;
                }
                if (result == 0 && read == size) {
                    std::lock_guard lock(g_state->mutex);
                    g_state->entries.emplace(a_store, std::move(bytes));
                }
            } catch (const std::bad_alloc&) {
                // Buffering is optional; the stream still has its original position.
            }
            return true;
        }
    }

    void Install(bool a_enabled)
    {
        if (!a_enabled)
            return;
        const auto runtime = REX::FModule::GetExecutingModule().GetFileVersion();
        const bool og = runtime == REL::Version(1, 10, 163, 0);
        if (!og && runtime != REL::Version(1, 10, 984, 0) && runtime != REL::Version(1, 11, 221, 0) && runtime != REL::Version(1, 11, 240, 0)) {
            spdlog::warn("Papyrus buffered reads: runtime not verified; no hooks installed");
            return;
        }
        using namespace fusionpapyrus::ids::PapyrusBufferedReads;
        const std::array targets{
            REL::Relocation<std::uintptr_t>{ ReadStore }.address(), REL::Relocation<std::uintptr_t>{ SeekStore }.address(),
            REL::Relocation<std::uintptr_t>{ CloseStore }.address(), REL::Relocation<std::uintptr_t>{ DestroyStore }.address(),
            REL::Relocation<std::uintptr_t>{ OpenStore }.address() };
        const std::array hooks{ reinterpret_cast<std::uintptr_t>(&ReadHook), reinterpret_cast<std::uintptr_t>(&SeekHook),
            reinterpret_cast<std::uintptr_t>(&CloseHook), reinterpret_cast<std::uintptr_t>(&DestroyHook), reinterpret_cast<std::uintptr_t>(&OpenHook) };
        const auto bytes = EntryBytes(og);
        for (std::size_t i = 0; i < targets.size(); ++i)
            if (!VerifySite("Papyrus buffered reads", targets[i], bytes[i]))
                return;
        g_looseRead = REL::Relocation<std::uintptr_t>{ LooseRead }.address();
        g_state = std::make_unique<BufferState>();
        if (!Detour("Papyrus buffered reads", targets, hooks, g_original))
            return;
        spdlog::info("Papyrus buffered loose-script reads installed");
    }
}
