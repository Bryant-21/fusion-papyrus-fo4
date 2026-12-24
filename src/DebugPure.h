#pragma once
// Game-free parts of Fusion:Debug (host-tested in tests/debug_tests.cpp).
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <deque>
#include <format>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace fusionpapyrus::debug::pure {
// File-system-safe log name: letters, digits, '_', '-' and '.' survive; ':' (script namespaces) and the rest become '_'.
inline std::string LogFileName(std::string_view a_mod)
{
    std::string out;
    for (const char c : a_mod.substr(0, 64)) {
        const bool keep = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
        out.push_back(keep ? c : '_');
    }
    if (out.empty() || out.find_first_not_of('.') == std::string::npos) return "Papyrus";
    return out;
}

// Default log for a script that names none: the first namespace segment ("MyMod:Quests:Foo" -> "MyMod").
inline std::string_view ModFromScript(std::string_view a_script)
{
    return a_script.substr(0, a_script.find(':'));
}

inline std::string FormatFrame(std::string_view a_script, std::string_view a_state, std::string_view a_function,
    std::string_view a_file, std::optional<std::uint32_t> a_line)
{
    const auto line = a_line ? std::to_string(*a_line) : std::string("?");
    if (a_state.empty()) return std::format("{}.{}() - \"{}\" Line {}", a_script, a_function, a_file, line);
    return std::format("{}.{}.{}() - \"{}\" Line {}", a_script, a_state, a_function, a_file, line);
}

// Errors per Papyrus stack. A TryCall registers its callback against the calling stack, so errors on the
// stack it dispatched (which carries that callback) are also charged to the caller.
class ErrorStore {
public:
    static constexpr std::size_t kCapacity = 4096;

    struct State {
        std::uint32_t count = 0;
        std::string last;
        bool suppress = false;
    };

    // Returns whether the error must be kept out of the Papyrus log.
    bool Record(std::uint32_t a_stack, const void* a_callback, std::string_view a_text)
    {
        std::scoped_lock lock(_lock);
        auto& own = Touch(a_stack);
        ++own.count;
        own.last = a_text;
        bool suppress = own.suppress;
        if (const auto it = _tries.find(a_callback); a_callback && it != _tries.end()) {
            auto& caller = Touch(it->second);
            ++caller.count;
            caller.last = a_text;
            suppress = suppress || caller.suppress;
        }
        return suppress;
    }

    void Clear(std::uint32_t a_stack)
    {
        std::scoped_lock lock(_lock);
        auto& state = Touch(a_stack);
        state.count = 0;
        state.last.clear();
    }

    void Suppress(std::uint32_t a_stack, bool a_suppress)
    {
        std::scoped_lock lock(_lock);
        Touch(a_stack).suppress = a_suppress;
    }

    State Get(std::uint32_t a_stack) const
    {
        std::scoped_lock lock(_lock);
        const auto it = _states.find(a_stack);
        return it != _states.end() ? it->second : State{};
    }

    void BeginTry(const void* a_callback, std::uint32_t a_caller)
    {
        std::scoped_lock lock(_lock);
        _tries[a_callback] = a_caller;
    }

    void EndTry(const void* a_callback)
    {
        std::scoped_lock lock(_lock);
        _tries.erase(a_callback);
    }

    std::size_t Size() const
    {
        std::scoped_lock lock(_lock);
        return _states.size();
    }

private:
    // Stack ids only grow, so the oldest-inserted state is the one least likely to be asked about again.
    State& Touch(std::uint32_t a_stack)
    {
        const auto [it, inserted] = _states.try_emplace(a_stack);
        if (inserted) {
            _order.push_back(a_stack);
            while (_states.size() > kCapacity) {
                _states.erase(_order.front());
                _order.pop_front();
            }
        }
        return _states.at(a_stack);
    }

    mutable std::mutex _lock;
    std::unordered_map<std::uint32_t, State> _states;
    std::deque<std::uint32_t> _order;
    std::unordered_map<const void*, std::uint32_t> _tries;
};

// Named timers: start times per (name, stack) so concurrent stacks never clash; statistics per name.
class TimerStore {
public:
    using Clock = std::chrono::steady_clock;

    struct Stats {
        std::uint64_t count = 0;
        std::int64_t totalUs = 0;
        std::int64_t maxUs = 0;
    };

    void Start(const std::string& a_name, std::uint32_t a_stack, Clock::time_point a_now = Clock::now())
    {
        std::scoped_lock lock(_lock);
        _running[{ a_name, a_stack }] = a_now;
    }

    // Microseconds since Start, or -1 when the timer was never started on this stack.
    std::int64_t Stop(const std::string& a_name, std::uint32_t a_stack, Clock::time_point a_now = Clock::now())
    {
        std::scoped_lock lock(_lock);
        const auto it = _running.find({ a_name, a_stack });
        if (it == _running.end()) return -1;
        const auto us = std::chrono::duration_cast<std::chrono::microseconds>(a_now - it->second).count();
        _running.erase(it);
        auto& stats = _stats[a_name];
        ++stats.count;
        stats.totalUs += us;
        stats.maxUs = std::max(stats.maxUs, us);
        return us;
    }

    std::map<std::string, Stats> Snapshot() const
    {
        std::scoped_lock lock(_lock);
        return _stats;
    }

    void Reset()
    {
        std::scoped_lock lock(_lock);
        _running.clear();
        _stats.clear();
    }

private:
    mutable std::mutex _lock;
    std::map<std::pair<std::string, std::uint32_t>, Clock::time_point> _running;
    std::map<std::string, Stats> _stats;
};

// "Name: n calls, total, avg, max" lines for LogProfiles, slowest total first.
inline std::vector<std::string> TimerReport(const std::map<std::string, TimerStore::Stats>& a_stats)
{
    std::vector<std::pair<std::string, TimerStore::Stats>> rows(a_stats.begin(), a_stats.end());
    std::ranges::stable_sort(rows, std::greater{}, [](const auto& row) { return row.second.totalUs; });
    std::vector<std::string> out;
    for (const auto& [name, s] : rows) {
        out.push_back(std::format("{}: {} calls, total {} us, avg {} us, max {} us", name, s.count, s.totalUs,
            s.count ? s.totalUs / static_cast<std::int64_t>(s.count) : 0, s.maxUs));
    }
    return out;
}
}
