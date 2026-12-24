#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>

namespace fusionpapyrus::gamemode
{
    struct GameModeRequestState
    {
        bool requested{};
        std::uint64_t activeTicket{};

        bool Begin(std::uint64_t ticket)
        {
            if (!requested || activeTicket != 0) {
                return false;
            }
            requested = false;
            activeTicket = ticket;
            return true;
        }

        bool Complete(std::uint64_t ticket)
        {
            if (activeTicket != ticket) {
                return false;
            }
            activeTicket = 0;
            return !requested;
        }

        bool Cancel()
        {
            requested = false;
            return activeTicket == 0;
        }
    };

    class GameModeClockState
    {
    public:
        void Advance(float scaledSeconds, bool gameplay)
        {
            if (gameplay && std::isfinite(scaledSeconds) && scaledSeconds > 0.0F) {
                elapsed.fetch_add(static_cast<double>(scaledSeconds), std::memory_order_relaxed);
            }
        }

        float Read() const
        {
            return static_cast<float>(elapsed.load(std::memory_order_relaxed));
        }

    private:
        std::atomic<double> elapsed{};
    };
}
