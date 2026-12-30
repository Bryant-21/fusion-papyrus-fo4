#pragma once
// Fusion:Store core: typed key-value storage in the plugin's co-save. Game-free (host tests compile it), so the
// Papyrus layer (StorePapyrus.cpp) and other natives (Fusion:NVSE string_var/array_var) share one store.
#include <cstdint>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <variant>
#include <vector>

namespace fusionpapyrus::store {
using FormID = std::uint32_t;

struct FormRef {
    FormID id{};
    bool operator==(const FormRef&) const = default;
};

// Papyrus strings are case-insensitive (BSFixedString pools them), so every key and string comparison is too;
// the first spelling stored is the one enumerated.
struct ILess {
    using is_transparent = void;
    bool operator()(std::string_view a, std::string_view b) const;
};
bool IEquals(std::string_view a, std::string_view b);

using Value = std::variant<std::int32_t, double, std::string, FormRef>;
using List = std::vector<Value>;
using StringMap = std::map<std::string, Value, ILess>;
using NumMap = std::map<double, Value>;  // double keys so NVSE float-keyed maps fit; Papyrus uses ints
using Entry = std::variant<Value, List, StringMap, NumMap>;
using Bucket = std::map<std::string, Entry, ILess>;

// Kind() result; also the Papyrus GetType values.
enum class Kind : std::int32_t { kNone, kInt, kFloat, kString, kForm, kList, kStringMap, kNumMap };

struct Scope {
    std::string_view mod;  // per-mod namespace, required
    FormID owner{};        // 0 = global
    bool session{};        // true = cleared on load / new game, never saved
};

inline constexpr std::size_t kMaxNameBytes = 256;      // mod names, keys, string-map keys
inline constexpr std::size_t kMaxStringBytes = 65536;  // string values
inline constexpr std::size_t kMaxElements = 65536;     // per list or map
inline constexpr std::size_t kMaxKeys = 65536;         // per owner per mod

inline constexpr std::uint32_t kRecordType = 'STOR';
inline constexpr std::uint32_t kRecordVersion = 1;

// Thread-safe: every member locks one mutex. Typed calls enforce the limits above and return false/nullopt on
// a limit, a missing key or a key that holds another kind.
class Store {
public:
    bool Set(const Scope& s, std::string_view key, Value v);
    std::optional<Value> Get(const Scope& s, std::string_view key) const;
    Kind KindOf(const Scope& s, std::string_view key) const;
    bool Has(const Scope& s, std::string_view key) const { return KindOf(s, key) != Kind::kNone; }
    bool Remove(const Scope& s, std::string_view key);
    void ClearOwner(const Scope& s);
    void ClearMod(std::string_view mod, bool session);
    std::vector<std::string> Keys(const Scope& s) const;
    std::vector<FormID> Owners(std::string_view mod, bool session) const;  // includes 0 when global data exists

    bool ListAdd(const Scope& s, std::string_view key, Value v);
    std::optional<Value> ListGet(const Scope& s, std::string_view key, std::int32_t index) const;
    bool ListSet(const Scope& s, std::string_view key, std::int32_t index, Value v);
    bool ListRemoveAt(const Scope& s, std::string_view key, std::int32_t index);
    std::int32_t ListRemove(const Scope& s, std::string_view key, const Value& v, bool all);  // count removed
    std::int32_t ListFind(const Scope& s, std::string_view key, const Value& v) const;       // -1 when absent
    std::int32_t Count(const Scope& s, std::string_view key) const;  // list or map size, 0 otherwise
    std::optional<List> ListAll(const Scope& s, std::string_view key) const;

    bool MapSet(const Scope& s, std::string_view key, std::string_view mapKey, Value v);
    std::optional<Value> MapGet(const Scope& s, std::string_view key, std::string_view mapKey) const;
    bool MapRemove(const Scope& s, std::string_view key, std::string_view mapKey);
    std::vector<std::string> MapKeys(const Scope& s, std::string_view key) const;

    bool NumMapSet(const Scope& s, std::string_view key, double mapKey, Value v);
    std::optional<Value> NumMapGet(const Scope& s, std::string_view key, double mapKey) const;
    bool NumMapRemove(const Scope& s, std::string_view key, double mapKey);
    std::vector<double> NumMapKeys(const Scope& s, std::string_view key) const;

    // Raw access for callers that need more than the typed calls (NVSE arrays): `f(Bucket&)` / `f(const Bucket*)`
    // runs under the store lock. Do not call other Store members from inside `f` (the lock is not recursive); the
    // limits are the caller's to keep. Edit creates the bucket; empty buckets are dropped afterwards. `written` is every
    // value `f` stores: ForgetForm finds the forms among them by it.
    template <class F>
    decltype(auto) Edit(const Scope& s, std::span<const Value> written, F&& f)
    {
        const std::scoped_lock lock(mutex_);
        for (const auto& v : written) Note(s, v);
        struct Tidy {
            Store& self;
            const Scope& s;
            ~Tidy() { self.DropIfEmpty(s); }
        } tidy{*this, s};
        return f(BucketFor(s));
    }
    template <class F>
    decltype(auto) Read(const Scope& s, F&& f) const
    {
        const std::scoped_lock lock(mutex_);
        return f(Find(s));
    }

    // A created form (0xFF......) was deleted: drop it as an owner and every value that names it. Plugin forms are
    // left alone: their refs are unloaded and reloaded under the same ID.
    void ForgetForm(FormID id);
    void Revert();  // drop everything (persistent and session)

    // Persistent data only. Deserialize replaces it; `resolve` maps a saved form ID to the current one (nullopt =
    // its plugin is gone: owner dropped, form values dropped). False on a malformed record (store left empty).
    std::vector<std::uint8_t> Serialize() const;
    bool Deserialize(std::span<const std::uint8_t> bytes, const std::function<std::optional<FormID>(FormID)>& resolve);

private:
    using OwnerMap = std::map<FormID, Bucket>;
    using Mods = std::map<std::string, OwnerMap, ILess>;
    using Place = std::tuple<std::string, FormID, bool>;  // Scope with its own copy of the mod name

    Mods& Root(bool session) { return session ? session_ : persistent_; }
    const Mods& Root(bool session) const { return session ? session_ : persistent_; }
    const Bucket* Find(const Scope& s) const;
    Bucket& BucketFor(const Scope& s);
    void DropIfEmpty(const Scope& s);
    void Note(const Scope& s, const Value& v);
    const Entry* FindEntry(const Scope& s, std::string_view key) const;
    template <class T>
    T* Container(const Scope& s, std::string_view key, bool create);

    mutable std::mutex mutex_;
    Mods persistent_, session_;
    // Where each created form was ever stored as a value. A place may no longer name the form; none is missing.
    std::unordered_map<FormID, std::set<Place>> named_;
};

Store& Get();  // the plugin's store (the one the co-save writes)
}
