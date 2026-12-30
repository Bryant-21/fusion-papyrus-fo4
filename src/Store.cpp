#include "Store.h"

#include <algorithm>
#include <array>
#include <bit>
#include <utility>
#include <cstring>

namespace fusionpapyrus::store {
namespace {
char Lower(char c)
{
    return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
}

bool ValidName(std::string_view name)
{
    return !name.empty() && name.size() <= kMaxNameBytes;
}

bool ValidValue(const Value& v)
{
    const auto* str = std::get_if<std::string>(&v);
    return !str || str->size() <= kMaxStringBytes;
}

bool Same(const Value& a, const Value& b)
{
    if (a.index() != b.index()) return false;
    if (const auto* str = std::get_if<std::string>(&a)) return IEquals(*str, std::get<std::string>(b));
    return a == b;
}

bool NamesForm(const Value& v, FormID id)
{
    const auto* form = std::get_if<FormRef>(&v);
    return form && form->id == id;
}

bool Created(FormID id) { return (id >> 24) == 0xFF; }

std::optional<std::size_t> Index(std::int32_t index, std::size_t size)
{
    if (index < 0 || static_cast<std::size_t>(index) >= size) return std::nullopt;
    return static_cast<std::size_t>(index);
}

// ---- co-save encoding ----
enum : std::uint8_t { kTagInt, kTagFloat, kTagString, kTagForm };
enum : std::uint8_t { kEntryValue, kEntryList, kEntryStringMap, kEntryNumMap };

struct Writer {
    std::vector<std::uint8_t> out;
    template <class T>
    void Raw(T v)
    {
        const auto bytes = std::bit_cast<std::array<std::uint8_t, sizeof(T)>>(v);
        out.insert(out.end(), bytes.begin(), bytes.end());
    }
    void Str(std::string_view s)
    {
        Raw(static_cast<std::uint32_t>(s.size()));
        out.insert(out.end(), s.begin(), s.end());
    }
    void Val(const Value& v)
    {
        Raw(static_cast<std::uint8_t>(v.index()));
        std::visit([&](const auto& x) {
            using T = std::decay_t<decltype(x)>;
            if constexpr (std::is_same_v<T, std::string>) Str(x);
            else if constexpr (std::is_same_v<T, FormRef>) Raw(x.id);
            else Raw(x);
        }, v);
    }
};

struct Reader {
    std::span<const std::uint8_t> in;
    std::size_t at{};
    template <class T>
    bool Raw(T& v)
    {
        if (in.size() - at < sizeof(T)) return false;
        std::memcpy(&v, in.data() + at, sizeof(T));
        at += sizeof(T);
        return true;
    }
    bool Str(std::string& s, std::size_t max)
    {
        std::uint32_t n{};
        if (!Raw(n) || n > max || in.size() - at < n) return false;
        s.assign(reinterpret_cast<const char*>(in.data() + at), n);
        at += n;
        return true;
    }
    // Count of a following array whose items are at least `minItem` bytes: rejects counts the record cannot hold.
    bool Count(std::uint32_t& n, std::size_t minItem)
    {
        return Raw(n) && n <= (in.size() - at) / minItem;
    }
    // `dropped` = a form whose plugin is gone (the value is skipped, the record stays readable).
    bool Val(Value& v, bool& dropped, const std::function<std::optional<FormID>(FormID)>& resolve)
    {
        std::uint8_t tag{};
        if (!Raw(tag)) return false;
        dropped = false;
        switch (tag) {
        case kTagInt: { std::int32_t x{}; if (!Raw(x)) return false; v = x; return true; }
        case kTagFloat: { double x{}; if (!Raw(x)) return false; v = x; return true; }
        case kTagString: { std::string x; if (!Str(x, kMaxStringBytes)) return false; v = std::move(x); return true; }
        case kTagForm: {
            FormID x{};
            if (!Raw(x)) return false;
            const auto resolved = x ? resolve(x) : std::optional<FormID>{0};
            dropped = !resolved;
            v = FormRef{resolved.value_or(0)};
            return true;
        }
        default: return false;
        }
    }
};
}

bool ILess::operator()(std::string_view a, std::string_view b) const
{
    return std::ranges::lexicographical_compare(a, b, {}, Lower, Lower);
}

bool IEquals(std::string_view a, std::string_view b)
{
    return std::ranges::equal(a, b, {}, Lower, Lower);
}

const Bucket* Store::Find(const Scope& s) const
{
    const auto& root = Root(s.session);
    const auto mod = root.find(s.mod);
    if (mod == root.end()) return nullptr;
    const auto owner = mod->second.find(s.owner);
    return owner == mod->second.end() ? nullptr : &owner->second;
}

Bucket& Store::BucketFor(const Scope& s)
{
    auto& root = Root(s.session);
    auto mod = root.find(s.mod);
    if (mod == root.end()) mod = root.emplace(std::string(s.mod), OwnerMap{}).first;
    return mod->second[s.owner];
}

void Store::DropIfEmpty(const Scope& s)
{
    auto& root = Root(s.session);
    const auto mod = root.find(s.mod);
    if (mod == root.end()) return;
    const auto owner = mod->second.find(s.owner);
    if (owner != mod->second.end() && owner->second.empty()) mod->second.erase(owner);
    if (mod->second.empty()) root.erase(mod);
}

void Store::Note(const Scope& s, const Value& v)
{
    if (const auto* form = std::get_if<FormRef>(&v); form && Created(form->id)) named_[form->id].emplace(s.mod, s.owner, s.session);
}

const Entry* Store::FindEntry(const Scope& s, std::string_view key) const
{
    const auto* bucket = Find(s);
    if (!bucket) return nullptr;
    const auto found = bucket->find(key);
    return found == bucket->end() ? nullptr : &found->second;
}

template <class T>
T* Store::Container(const Scope& s, std::string_view key, bool create)
{
    if (const auto* entry = FindEntry(s, key)) return std::get_if<T>(const_cast<Entry*>(entry));
    if (!create || !ValidName(s.mod) || !ValidName(key)) return nullptr;
    auto& bucket = BucketFor(s);
    if (bucket.size() >= kMaxKeys) {
        DropIfEmpty(s);
        return nullptr;
    }
    return &std::get<T>(bucket.emplace(std::string(key), Entry{std::in_place_type<T>}).first->second);
}

bool Store::Set(const Scope& s, std::string_view key, Value v)
{
    if (!ValidName(s.mod) || !ValidName(key) || !ValidValue(v)) return false;
    const std::scoped_lock lock(mutex_);
    Note(s, v);
    auto& bucket = BucketFor(s);
    const auto found = bucket.find(key);
    if (found != bucket.end()) {
        found->second = std::move(v);
        return true;
    }
    if (bucket.size() >= kMaxKeys) {
        DropIfEmpty(s);
        return false;
    }
    bucket.emplace(std::string(key), std::move(v));
    return true;
}

std::optional<Value> Store::Get(const Scope& s, std::string_view key) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    const auto* value = entry ? std::get_if<Value>(entry) : nullptr;
    return value ? std::optional{*value} : std::nullopt;
}

Kind Store::KindOf(const Scope& s, std::string_view key) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    if (!entry) return Kind::kNone;
    if (const auto* value = std::get_if<Value>(entry)) return static_cast<Kind>(value->index() + 1);
    return static_cast<Kind>(std::to_underlying(Kind::kList) + entry->index() - 1);
}

bool Store::Remove(const Scope& s, std::string_view key)
{
    const std::scoped_lock lock(mutex_);
    auto& root = Root(s.session);
    const auto mod = root.find(s.mod);
    if (mod == root.end()) return false;
    const auto owner = mod->second.find(s.owner);
    if (owner == mod->second.end()) return false;
    const bool removed = owner->second.erase(std::string(key)) > 0;
    DropIfEmpty(s);
    return removed;
}

void Store::ClearOwner(const Scope& s)
{
    const std::scoped_lock lock(mutex_);
    auto& root = Root(s.session);
    const auto mod = root.find(s.mod);
    if (mod == root.end()) return;
    mod->second.erase(s.owner);
    if (mod->second.empty()) root.erase(mod);
}

void Store::ClearMod(std::string_view mod, bool session)
{
    const std::scoped_lock lock(mutex_);
    auto& root = Root(session);
    if (const auto found = root.find(mod); found != root.end()) root.erase(found);
}

std::vector<std::string> Store::Keys(const Scope& s) const
{
    const std::scoped_lock lock(mutex_);
    std::vector<std::string> keys;
    if (const auto* bucket = Find(s))
        for (const auto& [key, entry] : *bucket) keys.push_back(key);
    return keys;
}

std::vector<FormID> Store::Owners(std::string_view mod, bool session) const
{
    const std::scoped_lock lock(mutex_);
    std::vector<FormID> owners;
    const auto& root = Root(session);
    if (const auto found = root.find(mod); found != root.end())
        for (const auto& [owner, bucket] : found->second) owners.push_back(owner);
    return owners;
}

bool Store::ListAdd(const Scope& s, std::string_view key, Value v)
{
    if (!ValidValue(v)) return false;
    const std::scoped_lock lock(mutex_);
    auto* list = Container<List>(s, key, true);
    if (!list || list->size() >= kMaxElements) return false;
    Note(s, v);
    list->push_back(std::move(v));
    return true;
}

std::optional<Value> Store::ListGet(const Scope& s, std::string_view key, std::int32_t index) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    const auto* list = entry ? std::get_if<List>(entry) : nullptr;
    const auto at = list ? Index(index, list->size()) : std::nullopt;
    return at ? std::optional{(*list)[*at]} : std::nullopt;
}

bool Store::ListSet(const Scope& s, std::string_view key, std::int32_t index, Value v)
{
    if (!ValidValue(v)) return false;
    const std::scoped_lock lock(mutex_);
    auto* list = Container<List>(s, key, false);
    const auto at = list ? Index(index, list->size()) : std::nullopt;
    if (!at) return false;
    Note(s, v);
    (*list)[*at] = std::move(v);
    return true;
}

bool Store::ListRemoveAt(const Scope& s, std::string_view key, std::int32_t index)
{
    const std::scoped_lock lock(mutex_);
    auto* list = Container<List>(s, key, false);
    const auto at = list ? Index(index, list->size()) : std::nullopt;
    if (!at) return false;
    list->erase(list->begin() + static_cast<std::ptrdiff_t>(*at));
    return true;
}

std::int32_t Store::ListRemove(const Scope& s, std::string_view key, const Value& v, bool all)
{
    const std::scoped_lock lock(mutex_);
    auto* list = Container<List>(s, key, false);
    if (!list) return 0;
    if (!all) {
        const auto found = std::ranges::find_if(*list, [&](const Value& x) { return Same(x, v); });
        if (found == list->end()) return 0;
        list->erase(found);
        return 1;
    }
    return static_cast<std::int32_t>(std::erase_if(*list, [&](const Value& x) { return Same(x, v); }));
}

std::int32_t Store::ListFind(const Scope& s, std::string_view key, const Value& v) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    const auto* list = entry ? std::get_if<List>(entry) : nullptr;
    if (!list) return -1;
    const auto found = std::ranges::find_if(*list, [&](const Value& x) { return Same(x, v); });
    return found == list->end() ? -1 : static_cast<std::int32_t>(found - list->begin());
}

std::int32_t Store::Count(const Scope& s, std::string_view key) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    if (!entry) return 0;
    return std::visit([](const auto& x) -> std::int32_t {
        if constexpr (std::is_same_v<std::decay_t<decltype(x)>, Value>) return 0;
        else return static_cast<std::int32_t>(x.size());
    }, *entry);
}

std::optional<List> Store::ListAll(const Scope& s, std::string_view key) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    const auto* list = entry ? std::get_if<List>(entry) : nullptr;
    return list ? std::optional{*list} : std::nullopt;
}

bool Store::MapSet(const Scope& s, std::string_view key, std::string_view mapKey, Value v)
{
    if (!ValidName(mapKey) || !ValidValue(v)) return false;
    const std::scoped_lock lock(mutex_);
    auto* map = Container<StringMap>(s, key, true);
    if (!map) return false;
    Note(s, v);
    if (const auto found = map->find(mapKey); found != map->end()) {
        found->second = std::move(v);
        return true;
    }
    if (map->size() >= kMaxElements) return false;
    map->emplace(std::string(mapKey), std::move(v));
    return true;
}

std::optional<Value> Store::MapGet(const Scope& s, std::string_view key, std::string_view mapKey) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    const auto* map = entry ? std::get_if<StringMap>(entry) : nullptr;
    if (!map) return std::nullopt;
    const auto found = map->find(mapKey);
    return found == map->end() ? std::nullopt : std::optional{found->second};
}

bool Store::MapRemove(const Scope& s, std::string_view key, std::string_view mapKey)
{
    const std::scoped_lock lock(mutex_);
    auto* map = Container<StringMap>(s, key, false);
    if (!map) return false;
    const auto found = map->find(mapKey);
    if (found == map->end()) return false;
    map->erase(found);
    return true;
}

std::vector<std::string> Store::MapKeys(const Scope& s, std::string_view key) const
{
    const std::scoped_lock lock(mutex_);
    std::vector<std::string> keys;
    const auto* entry = FindEntry(s, key);
    if (const auto* map = entry ? std::get_if<StringMap>(entry) : nullptr)
        for (const auto& [k, v] : *map) keys.push_back(k);
    return keys;
}

bool Store::NumMapSet(const Scope& s, std::string_view key, double mapKey, Value v)
{
    if (mapKey != mapKey || !ValidValue(v)) return false;  // NaN would break the map's ordering
    const std::scoped_lock lock(mutex_);
    auto* map = Container<NumMap>(s, key, true);
    if (!map) return false;
    Note(s, v);
    if (const auto found = map->find(mapKey); found != map->end()) {
        found->second = std::move(v);
        return true;
    }
    if (map->size() >= kMaxElements) return false;
    map->emplace(mapKey, std::move(v));
    return true;
}

std::optional<Value> Store::NumMapGet(const Scope& s, std::string_view key, double mapKey) const
{
    const std::scoped_lock lock(mutex_);
    const auto* entry = FindEntry(s, key);
    const auto* map = entry ? std::get_if<NumMap>(entry) : nullptr;
    if (!map) return std::nullopt;
    const auto found = map->find(mapKey);
    return found == map->end() ? std::nullopt : std::optional{found->second};
}

bool Store::NumMapRemove(const Scope& s, std::string_view key, double mapKey)
{
    const std::scoped_lock lock(mutex_);
    auto* map = Container<NumMap>(s, key, false);
    return map && map->erase(mapKey) > 0;
}

std::vector<double> Store::NumMapKeys(const Scope& s, std::string_view key) const
{
    const std::scoped_lock lock(mutex_);
    std::vector<double> keys;
    const auto* entry = FindEntry(s, key);
    if (const auto* map = entry ? std::get_if<NumMap>(entry) : nullptr)
        for (const auto& [k, v] : *map) keys.push_back(k);
    return keys;
}

void Store::ForgetForm(FormID id)
{
    if (!Created(id)) return;
    const std::scoped_lock lock(mutex_);
    for (auto* root : {&persistent_, &session_}) {
        std::erase_if(*root, [&](auto& mod) { return mod.second.erase(id) && mod.second.empty(); });
    }
    const auto named = named_.extract(id);
    if (!named) return;
    for (const auto& [mod, owner, session] : named.mapped()) {
        const Scope s{mod, owner, session};
        if (!Find(s)) continue;
        std::erase_if(BucketFor(s), [&](auto& pair) {
            return std::visit([&](auto& x) -> bool {
                using T = std::decay_t<decltype(x)>;
                if constexpr (std::is_same_v<T, Value>) return NamesForm(x, id);
                else if constexpr (std::is_same_v<T, List>) std::erase_if(x, [&](const Value& v) { return NamesForm(v, id); });
                else std::erase_if(x, [&](const auto& kv) { return NamesForm(kv.second, id); });
                return false;
            }, pair.second);
        });
        DropIfEmpty(s);
    }
}

void Store::Revert()
{
    const std::scoped_lock lock(mutex_);
    persistent_.clear();
    session_.clear();
    named_.clear();
}

std::vector<std::uint8_t> Store::Serialize() const
{
    const std::scoped_lock lock(mutex_);
    Writer w;
    w.Raw(static_cast<std::uint32_t>(persistent_.size()));
    for (const auto& [mod, owners] : persistent_) {
        w.Str(mod);
        w.Raw(static_cast<std::uint32_t>(owners.size()));
        for (const auto& [owner, bucket] : owners) {
            w.Raw(owner);
            w.Raw(static_cast<std::uint32_t>(bucket.size()));
            for (const auto& [key, entry] : bucket) {
                w.Str(key);
                w.Raw(static_cast<std::uint8_t>(entry.index()));
                std::visit([&](const auto& x) {
                    using T = std::decay_t<decltype(x)>;
                    if constexpr (std::is_same_v<T, Value>) {
                        w.Val(x);
                    } else if constexpr (std::is_same_v<T, List>) {
                        w.Raw(static_cast<std::uint32_t>(x.size()));
                        for (const auto& v : x) w.Val(v);
                    } else {
                        w.Raw(static_cast<std::uint32_t>(x.size()));
                        for (const auto& [k, v] : x) {
                            if constexpr (std::is_same_v<T, StringMap>) w.Str(k);
                            else w.Raw(k);
                            w.Val(v);
                        }
                    }
                }, entry);
            }
        }
    }
    return std::move(w.out);
}

bool Store::Deserialize(std::span<const std::uint8_t> bytes, const std::function<std::optional<FormID>(FormID)>& resolve)
{
    Reader r{bytes};
    Mods loaded;
    bool dropped{};
    const auto parse = [&]() -> bool {
        std::uint32_t modCount{};
        if (!r.Count(modCount, 8)) return false;
        for (std::uint32_t m = 0; m < modCount; ++m) {
            std::string mod;
            std::uint32_t ownerCount{};
            if (!r.Str(mod, kMaxNameBytes) || !r.Count(ownerCount, 8)) return false;
            auto& owners = loaded[mod];
            for (std::uint32_t o = 0; o < ownerCount; ++o) {
                FormID saved{};
                std::uint32_t entryCount{};
                if (!r.Raw(saved) || !r.Count(entryCount, 6)) return false;
                const auto owner = saved ? resolve(saved) : std::optional<FormID>{0};
                Bucket bucket;
                for (std::uint32_t e = 0; e < entryCount; ++e) {
                    std::string key;
                    std::uint8_t kind{};
                    if (!r.Str(key, kMaxNameBytes) || !r.Raw(kind)) return false;
                    Value v;
                    if (kind == kEntryValue) {
                        if (!r.Val(v, dropped, resolve)) return false;
                        if (!dropped) bucket.insert_or_assign(std::move(key), std::move(v));
                        continue;
                    }
                    std::uint32_t n{};
                    if (kind > kEntryNumMap || !r.Count(n, 5)) return false;
                    if (kind == kEntryList) {
                        List list;
                        for (std::uint32_t i = 0; i < n; ++i) {
                            if (!r.Val(v, dropped, resolve)) return false;
                            if (!dropped) list.push_back(std::move(v));
                        }
                        bucket.insert_or_assign(std::move(key), std::move(list));
                    } else if (kind == kEntryStringMap) {
                        StringMap map;
                        for (std::uint32_t i = 0; i < n; ++i) {
                            std::string k;
                            if (!r.Str(k, kMaxNameBytes) || !r.Val(v, dropped, resolve)) return false;
                            if (!dropped) map.insert_or_assign(std::move(k), std::move(v));
                        }
                        bucket.insert_or_assign(std::move(key), std::move(map));
                    } else {
                        NumMap map;
                        for (std::uint32_t i = 0; i < n; ++i) {
                            double k{};
                            if (!r.Raw(k) || !r.Val(v, dropped, resolve)) return false;
                            if (!dropped && k == k) map.insert_or_assign(k, std::move(v));
                        }
                        bucket.insert_or_assign(std::move(key), std::move(map));
                    }
                }
                if (owner && !bucket.empty()) owners[*owner] = std::move(bucket);
            }
            if (owners.empty()) loaded.erase(mod);
        }
        return r.at == bytes.size();
    };
    const bool ok = parse();
    const std::scoped_lock lock(mutex_);
    persistent_ = ok ? std::move(loaded) : Mods{};
    for (const auto& [mod, owners] : persistent_) {
        for (const auto& [owner, bucket] : owners) {
            const Scope s{mod, owner, false};
            for (const auto& [key, entry] : bucket) {
                std::visit([&](const auto& x) {
                    using T = std::decay_t<decltype(x)>;
                    if constexpr (std::is_same_v<T, Value>) Note(s, x);
                    else if constexpr (std::is_same_v<T, List>) for (const auto& v : x) Note(s, v);
                    else for (const auto& [k, v] : x) Note(s, v);
                }, entry);
            }
        }
    }
    return ok;
}

Store& Get()
{
    static Store store;
    return store;
}
}
