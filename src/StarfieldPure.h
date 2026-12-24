#pragma once

// Game-free parts of Fusion:Starfield, so tests/ can check them on the host.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace fusionpapyrus::starfield::pure {

enum class AvKind : std::uint32_t
{
    kChanged = 0,
    kGreaterThan = 1,
    kLessThan = 2,
};

struct AvRegistration
{
    std::uint64_t script{};  // registrant's VM handle
    std::string scriptName;  // its script type, for the dispatch
    std::uint32_t ref{};
    std::uint32_t av{};
    AvKind kind{};
    float compare{};

    bool Same(const AvRegistration& o) const
    {
        return script == o.script && scriptName == o.scriptName && ref == o.ref && av == o.av && kind == o.kind &&
               (kind == AvKind::kChanged || compare == o.compare);
    }
    bool operator==(const AvRegistration&) const = default;
};

// Starfield's actor-value events, polled: a change is a sample that differs from the previous one for that (ref, av).
// Changed registrations stay; greater/less-than ones fire once and are dropped (Starfield: "must re-register").
struct AvBook
{
    std::vector<AvRegistration> registrations;
    std::map<std::pair<std::uint32_t, std::uint32_t>, float> last;

    void Add(AvRegistration r)
    {
        if (std::ranges::none_of(registrations, [&](const auto& x) { return x.Same(r); })) registrations.push_back(std::move(r));
    }
    void Remove(const AvRegistration& r)
    {
        std::erase_if(registrations, [&](const auto& x) { return x.Same(r); });
        Forget();
    }
    void RemoveAll(std::uint64_t script, const std::string& scriptName)
    {
        std::erase_if(registrations, [&](const auto& x) { return x.script == script && x.scriptName == scriptName; });
        Forget();
    }

    // The (ref, av) pairs to sample this tick.
    std::vector<std::pair<std::uint32_t, std::uint32_t>> Watched() const
    {
        std::vector<std::pair<std::uint32_t, std::uint32_t>> out;
        for (const auto& r : registrations) {
            if (std::ranges::find(out, std::pair{ r.ref, r.av }) == out.end()) out.emplace_back(r.ref, r.av);
        }
        return out;
    }

    // Records a sample and returns the registrations it fires. The first sample of a pair only sets the baseline.
    std::vector<AvRegistration> Observe(std::uint32_t ref, std::uint32_t av, float value)
    {
        std::vector<AvRegistration> fired;
        const auto key = std::pair{ ref, av };
        const auto it = last.find(key);
        const bool changed = it != last.end() && it->second != value;
        last[key] = value;
        if (!changed) return fired;
        std::erase_if(registrations, [&](const AvRegistration& r) {
            if (r.ref != ref || r.av != av) return false;
            const bool fire = r.kind == AvKind::kChanged || (r.kind == AvKind::kGreaterThan && value > r.compare) ||
                              (r.kind == AvKind::kLessThan && value < r.compare);
            if (fire) fired.push_back(r);
            return fire && r.kind != AvKind::kChanged;
        });
        return fired;
    }

private:
    void Forget()
    {
        std::erase_if(last, [&](const auto& entry) {
            return std::ranges::none_of(registrations, [&](const auto& r) { return std::pair{ r.ref, r.av } == entry.first; });
        });
    }
};

// Starfield quest timers, in game hours.
struct QuestTimer
{
    double end{};     // game hour the timer runs out, while running
    double left{};    // hours left, while paused
    bool paused{};
    bool operator==(const QuestTimer&) const = default;
};

struct QuestTimers
{
    std::map<std::uint32_t, QuestTimer> timers;

    void Start(std::uint32_t quest, double hours, double now) { timers[quest] = { now + hours, 0.0, false }; }
    bool Stop(std::uint32_t quest) { return timers.erase(quest) != 0; }
    bool Has(std::uint32_t quest) const { return timers.contains(quest); }
    // True when the timer changed state (Starfield: nothing happens when it already is in the requested state).
    bool Pause(std::uint32_t quest, bool pause, double now)
    {
        const auto it = timers.find(quest);
        if (it == timers.end() || it->second.paused == pause) return false;
        auto& t = it->second;
        if (pause) {
            t.left = std::max(0.0, t.end - now);
        } else {
            t.end = now + t.left;
        }
        t.paused = pause;
        return true;
    }
    bool Mod(std::uint32_t quest, double hours)
    {
        const auto it = timers.find(quest);
        if (it == timers.end() || hours == 0.0) return false;
        (it->second.paused ? it->second.left : it->second.end) += hours;
        return true;
    }
    double Remaining(std::uint32_t quest, double now) const
    {
        const auto it = timers.find(quest);
        if (it == timers.end()) return 0.0;
        return std::max(0.0, it->second.paused ? it->second.left : it->second.end - now);
    }
    bool Paused(std::uint32_t quest) const
    {
        const auto it = timers.find(quest);
        return it != timers.end() && it->second.paused;
    }
    // Running timers that ran out, removed.
    std::vector<std::uint32_t> Expire(double now)
    {
        std::vector<std::uint32_t> out;
        std::erase_if(timers, [&](const auto& entry) {
            const bool done = !entry.second.paused && entry.second.end <= now;
            if (done) out.push_back(entry.first);
            return done;
        });
        return out;
    }
};

// ---- co-save byte layout (little-endian, one record per store) ----
template <class T>
void Put(std::string& out, const T& value)
{
    out.append(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <class T>
bool Take(std::string_view& in, T& value)
{
    if (in.size() < sizeof(T)) return false;
    std::memcpy(&value, in.data(), sizeof(T));
    in.remove_prefix(sizeof(T));
    return true;
}

inline std::string SaveAv(const AvBook& book)
{
    std::string out;
    for (const auto& r : book.registrations) {
        Put(out, r.script);
        Put(out, r.ref);
        Put(out, r.av);
        Put(out, r.kind);
        Put(out, r.compare);
        Put(out, static_cast<std::uint16_t>(r.scriptName.size()));
        out += r.scriptName;
    }
    return out;
}

// a_handle / a_form map saved IDs to this session's (0 = gone, the row is dropped). False on a truncated record.
template <class H, class F>
bool LoadAv(std::string_view in, H&& a_handle, F&& a_form, AvBook& book)
{
    while (!in.empty()) {
        AvRegistration r;
        std::uint16_t length{};
        if (!Take(in, r.script) || !Take(in, r.ref) || !Take(in, r.av) || !Take(in, r.kind) || !Take(in, r.compare) ||
            !Take(in, length) || in.size() < length)
            return false;
        r.scriptName.assign(in.substr(0, length));
        in.remove_prefix(length);
        r.script = a_handle(r.script);
        r.ref = a_form(r.ref);
        r.av = a_form(r.av);
        if (r.script && r.ref && r.av) book.Add(std::move(r));
    }
    return true;
}

inline std::string SaveTimers(const QuestTimers& timers)
{
    std::string out;
    for (const auto& [quest, t] : timers.timers) {
        Put(out, quest);
        Put(out, t.end);
        Put(out, t.left);
        Put(out, static_cast<std::uint8_t>(t.paused));
    }
    return out;
}

template <class F>
bool LoadTimers(std::string_view in, F&& a_form, QuestTimers& timers)
{
    while (!in.empty()) {
        std::uint32_t quest{};
        QuestTimer t;
        std::uint8_t paused{};
        if (!Take(in, quest) || !Take(in, t.end) || !Take(in, t.left) || !Take(in, paused)) return false;
        t.paused = paused != 0;
        if (const auto id = a_form(quest)) timers.timers[id] = t;
    }
    return true;
}

// Starfield's GetCameraHeadingAngle: the target's direction minus the camera's, both as Fallout 4 headings
// (0 = +Y, clockwise), in degrees within [-180, 180).
inline float HeadingDelta(float fromX, float fromY, float forwardX, float forwardY, float toX, float toY)
{
    constexpr float kDegrees = 57.29577951308232f;
    const float camera = std::atan2(forwardX, forwardY) * kDegrees;
    const float target = std::atan2(toX - fromX, toY - fromY) * kDegrees;
    float delta = std::fmod(target - camera + 540.0f, 360.0f) - 180.0f;
    if (delta < -180.0f) delta += 360.0f;
    return delta;
}

// Starfield's ActorBase.GetPronoun from a Fallout 4 sex (TESNPC::GetSex: 0 male, 1 female, else none):
// 0 Unselected, 1 He_Him, 2 She_Her (3 They_Them has no Fallout 4 source).
inline std::int32_t PronounFromSex(std::int32_t sex)
{
    return sex == 0 ? 1 : sex == 1 ? 2 : 0;
}

// Seconds until a ScriptTimer fires (VM milliseconds, wrapping), 0 when it is due.
inline float TimerSecondsLeft(std::uint32_t fireTime, std::uint32_t now)
{
    return static_cast<float>(std::max<std::int32_t>(0, static_cast<std::int32_t>(fireTime - now))) / 1000.0f;
}

// Starfield ScriptObject.PauseTimer: a paused timer is cancelled in the engine and its seconds left kept here until
// it is resumed. Key: the script instance (VM handle + script type) and timer id.
struct PausedTimers
{
    using Key = std::tuple<std::uint64_t, std::string, std::uint32_t>;
    std::map<Key, float> seconds;

    bool Has(const Key& key) const { return seconds.contains(key); }
    void Pause(Key key, float left) { seconds[std::move(key)] = left; }
    // Seconds left of a paused timer, removed; -1 when it is not paused.
    float Resume(const Key& key)
    {
        const auto it = seconds.find(key);
        if (it == seconds.end()) return -1.0f;
        const float left = it->second;
        seconds.erase(it);
        return left;
    }
};

inline std::string SavePaused(const PausedTimers& timers)
{
    std::string out;
    for (const auto& [key, left] : timers.seconds) {
        const auto& [script, scriptName, id] = key;
        Put(out, script);
        Put(out, id);
        Put(out, left);
        Put(out, static_cast<std::uint16_t>(scriptName.size()));
        out += scriptName;
    }
    return out;
}

template <class H>
bool LoadPaused(std::string_view in, H&& a_handle, PausedTimers& timers)
{
    while (!in.empty()) {
        std::uint64_t script{};
        std::uint32_t id{};
        float left{};
        std::uint16_t length{};
        if (!Take(in, script) || !Take(in, id) || !Take(in, left) || !Take(in, length) || in.size() < length) return false;
        std::string scriptName{ in.substr(0, length) };
        in.remove_prefix(length);
        if (const auto handle = a_handle(script)) timers.Pause({ handle, std::move(scriptName), id }, left);
    }
    return true;
}

}
