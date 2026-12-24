#include "pch.h"

#include "EditorIdCache.h"

#include "EditorIdCachePure.h"

namespace fusionpapyrus::edid {
namespace {
// TESForm::SetFormEditorID, vtable slot 0x3B (0x1D8 bytes).
constexpr std::size_t kSlot = 0x3B;

pure::Cache g_cache;

bool Thunk(RE::TESForm* a_this, const char* a_editorID)
{
    if (a_this && a_editorID) g_cache.Add(a_this->formID, a_editorID);
    return true;  // the base implementation's result
}

// MSVC x64 RTTI, all RVAs from the image base.
struct Locator
{
    std::uint32_t signature, offset, cdOffset, typeDescriptor, hierarchy, self;
};
struct Hierarchy
{
    std::uint32_t signature, attributes, count, baseArray;
};
struct BaseDescriptor
{
    std::uint32_t typeDescriptor, contained;
    std::int32_t mdisp, pdisp, vdisp;
    std::uint32_t attributes;
};

using Ranges = std::vector<std::pair<std::uintptr_t, std::uintptr_t>>;

// The committed, readable stretches of [a_begin, a_end). On OG part of .rdata is not readable at runtime: the scan
// once faulted reading a locator there and F4SE disabled the plugin, so the scan and every RVA it follows stay
// inside these.
Ranges ReadableRanges(std::uintptr_t a_begin, std::uintptr_t a_end)
{
    constexpr DWORD kReadable = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    Ranges ranges;
    for (auto at = a_begin; at < a_end;) {
        MEMORY_BASIC_INFORMATION info{};
        if (!::VirtualQuery(reinterpret_cast<const void*>(at), &info, sizeof(info))) break;
        const auto next = (std::min)(a_end, reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize);
        if (info.State == MEM_COMMIT && (info.Protect & kReadable) && !(info.Protect & PAGE_GUARD)) {
            if (!ranges.empty() && ranges.back().second == at) ranges.back().second = next;
            else ranges.emplace_back(at, next);
        }
        at = next;
    }
    return ranges;
}

bool Readable(const Ranges& a_ranges, std::uintptr_t a_address, std::size_t a_size)
{
    return std::ranges::any_of(a_ranges, [&](const auto& range) { return a_address >= range.first && a_address + a_size <= range.second; });
}

bool PrimaryBaseIs(std::uintptr_t a_base, const Ranges& a_ranges, const Locator& a_col, std::uint32_t a_typeDescriptor)
{
    if (!Readable(a_ranges, a_base + a_col.hierarchy, sizeof(Hierarchy))) return false;
    const auto& chd = *reinterpret_cast<const Hierarchy*>(a_base + a_col.hierarchy);
    const auto count = (std::min)(chd.count, 64u);
    if (!Readable(a_ranges, a_base + chd.baseArray, count * sizeof(std::uint32_t))) return false;
    const auto* bases = reinterpret_cast<const std::uint32_t*>(a_base + chd.baseArray);
    for (std::uint32_t i = 0; i < count; ++i) {
        if (!Readable(a_ranges, a_base + bases[i], sizeof(BaseDescriptor))) return false;
        const auto& bcd = *reinterpret_cast<const BaseDescriptor*>(a_base + bases[i]);
        if (bcd.typeDescriptor == a_typeDescriptor) return bcd.mdisp == 0 && bcd.pdisp == -1;
    }
    return false;
}
}

void Install()
{
    const auto base = reinterpret_cast<std::uintptr_t>(::GetModuleHandleW(nullptr));
    const REL::Relocation<std::uintptr_t*> formVtable{ RE::VTABLE::TESForm[0] };
    const auto original = formVtable.get()[kSlot];
    const auto formCol = *reinterpret_cast<const Locator*>(formVtable.get()[-1]);

    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const auto* section = IMAGE_FIRST_SECTION(nt);
    std::size_t patched = 0;
    std::size_t unreadable = 0;
    for (unsigned s = 0; s < nt->FileHeader.NumberOfSections; ++s, ++section) {
        if (std::string_view(reinterpret_cast<const char*>(section->Name), strnlen(reinterpret_cast<const char*>(section->Name), 8)) != ".rdata") continue;
        const auto begin = base + section->VirtualAddress;
        const auto ranges = ReadableRanges(begin, begin + section->Misc.VirtualSize);
        unreadable += section->Misc.VirtualSize;
        for (const auto& [rangeBegin, rangeEnd] : ranges) {
            unreadable -= rangeEnd - rangeBegin;
            for (auto p = rangeBegin; p + 2 * sizeof(void*) <= rangeEnd; p += sizeof(void*)) {
                const auto candidate = *reinterpret_cast<const std::uintptr_t*>(p);
                if ((candidate & 3) || !Readable(ranges, candidate, sizeof(Locator))) continue;
                const auto& col = *reinterpret_cast<const Locator*>(candidate);
                if (col.signature != 1 || col.offset != 0 || col.self != candidate - base) continue;
                const auto vtable = p + sizeof(void*);
                if (!Readable(ranges, vtable, (kSlot + 1) * sizeof(void*))) continue;
                auto* slot = reinterpret_cast<std::uintptr_t*>(vtable) + kSlot;
                if (*slot != original || !PrimaryBaseIs(base, ranges, col, formCol.typeDescriptor)) continue;
                if (REL::WriteSafeData(reinterpret_cast<std::uintptr_t>(slot), reinterpret_cast<std::uintptr_t>(&Thunk))) ++patched;
            }
        }
    }
    spdlog::info("Fusion EditorID cache: {} form vtables hooked (TESForm::SetFormEditorID base slot); {} bytes of .rdata unreadable, skipped",
        patched, unreadable);
}

std::string Name(const RE::TESForm* a_form)
{
    if (!a_form) return {};
    if (const char* id = a_form->GetFormEditorID(); id && *id) return id;
    return g_cache.Name(a_form->formID);
}

RE::TESForm* Find(const std::string& a_editorID)
{
    if (a_editorID.empty()) return nullptr;
    if (auto* form = RE::TESForm::GetFormByEditorID(a_editorID)) return form;
    const auto id = g_cache.Find(a_editorID);
    return id ? RE::TESForm::GetFormByID(*id) : nullptr;
}
}
