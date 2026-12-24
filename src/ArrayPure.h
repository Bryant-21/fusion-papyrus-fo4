#pragma once

// Game-free helpers behind Fusion:Array, so tests/ can check them on the host. Every function returns a new
// vector; Papyrus arrays passed in are never changed. Equality follows Papyrus: strings ignore case.
#include <algorithm>
#include <cstdint>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "StringPure.h"

namespace fusionpapyrus::array::pure {

// shortcut: Create/Insert/Concat stop at a million elements so a bad size cannot exhaust memory; raise on need.
inline constexpr std::size_t kMaxSize = 1'000'000;

template <class T>
struct Traits
{
    static bool Eq(const T& a, const T& b) { return a == b; }
    static bool Less(const T& a, const T& b) { return a < b; }
};

template <>
struct Traits<std::string>
{
    static bool Eq(const std::string& a, const std::string& b) { return strings::pure::Equals(a, b); }
    static bool Less(const std::string& a, const std::string& b) { return strings::pure::Compare(a, b) < 0; }
};

template <class T, class Less = decltype(&Traits<T>::Less)>
std::vector<T> Sort(std::vector<T> a, bool descending = false, Less less = &Traits<T>::Less)
{
    std::ranges::stable_sort(a, [&](const T& x, const T& y) { return descending ? less(y, x) : less(x, y); });
    return a;
}

// end is exclusive; a negative end counts from the back (-1 = to the end, -2 drops the last element).
// A negative start counts from the back too (-1 = the last element). Out-of-range bounds clamp.
template <class T>
std::vector<T> Slice(const std::vector<T>& a, std::int32_t start, std::int32_t end = -1)
{
    const auto n = static_cast<std::int32_t>(a.size());
    if (start < 0) start += n;
    end = end < 0 ? end + n + 1 : end;
    start = std::clamp(start, 0, n);
    end = std::clamp(end, start, n);
    return { a.begin() + start, a.begin() + end };
}

template <class T>
std::vector<T> Concat(std::vector<T> a, const std::vector<T>& b)
{
    a.insert(a.end(), b.begin(), b.begin() + static_cast<std::ptrdiff_t>(std::min(b.size(), kMaxSize - std::min(a.size(), kMaxSize))));
    return a;
}

template <class T>
std::vector<T> Reverse(std::vector<T> a)
{
    std::ranges::reverse(a);
    return a;
}

template <class T>
bool Has(const std::vector<T>& a, const T& v)
{
    return std::ranges::any_of(a, [&](const T& x) { return Traits<T>::Eq(x, v); });
}

// First occurrence wins, order kept.
template <class T>
std::vector<T> Unique(const std::vector<T>& a)
{
    std::vector<T> out;
    for (const auto& v : a) {
        if (!Has(out, v)) out.push_back(v);
    }
    return out;
}

template <class T>
std::int32_t Count(const std::vector<T>& a, const T& v)
{
    return static_cast<std::int32_t>(std::ranges::count_if(a, [&](const T& x) { return Traits<T>::Eq(x, v); }));
}

template <class T>
std::vector<T> Create(std::int32_t size, const T& v)
{
    return std::vector<T>(std::min(static_cast<std::size_t>(std::max(size, 0)), kMaxSize), v);
}

// index clamps to [0, size]; a negative index counts from the back (-1 appends).
template <class T>
std::vector<T> Insert(std::vector<T> a, std::int32_t index, const T& v)
{
    if (a.size() >= kMaxSize) return a;
    const auto n = static_cast<std::int32_t>(a.size());
    if (index < 0) index += n + 1;
    a.insert(a.begin() + std::clamp(index, 0, n), v);
    return a;
}

inline std::mt19937& Rng()
{
    thread_local std::mt19937 rng{ std::random_device{}() };
    return rng;
}

template <class T>
std::vector<T> Shuffle(std::vector<T> a)
{
    std::ranges::shuffle(a, Rng());
    return a;
}

// Set operations keep the order of a and drop duplicates.
template <class T>
std::vector<T> Intersect(const std::vector<T>& a, const std::vector<T>& b)
{
    std::vector<T> out;
    for (const auto& v : a) {
        if (Has(b, v) && !Has(out, v)) out.push_back(v);
    }
    return out;
}

template <class T>
std::vector<T> Union(const std::vector<T>& a, const std::vector<T>& b)
{
    return Unique(Concat(a, b));
}

template <class T>
std::vector<T> Except(const std::vector<T>& a, const std::vector<T>& b)
{
    std::vector<T> out;
    for (const auto& v : a) {
        if (!Has(b, v) && !Has(out, v)) out.push_back(v);
    }
    return out;
}

// Empty arrays give 0.
template <class T>
T Min(const std::vector<T>& a) { return a.empty() ? T{} : *std::ranges::min_element(a); }
template <class T>
T Max(const std::vector<T>& a) { return a.empty() ? T{} : *std::ranges::max_element(a); }

// Int sums saturate at the Int range instead of wrapping.
inline std::int32_t Sum(const std::vector<std::int32_t>& a)
{
    const auto s = std::accumulate(a.begin(), a.end(), std::int64_t{ 0 });
    return static_cast<std::int32_t>(std::clamp<std::int64_t>(s, INT32_MIN, INT32_MAX));
}
inline float Sum(const std::vector<float>& a) { return static_cast<float>(std::accumulate(a.begin(), a.end(), 0.0)); }

template <class T>
float Average(const std::vector<T>& a)
{
    return a.empty() ? 0.0f : static_cast<float>(std::accumulate(a.begin(), a.end(), 0.0) / static_cast<double>(a.size()));
}
}
