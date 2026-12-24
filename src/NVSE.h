#pragma once
#include <mutex>  // JIP section: ArrayLock()

namespace fusionpapyrus::nvse {
inline constexpr auto kScript = "Fusion:NVSE";
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// The Fallout: New Vegas kFormType code of a_form's type (0 when FNV has none).
std::int32_t FnvFormTypeOf(const RE::TESForm* a_form);

// fusionframework::cosave handler: NVSE arrays are one co-save record.
inline constexpr std::uint32_t kArrayRecord = 'NVAR';
inline constexpr std::uint32_t kArrayRecordVersion = 1;
void Save(const F4SE::SerializationInterface* a_intfc);
bool LoadRecord(const F4SE::SerializationInterface* a_intfc, std::uint32_t a_type, std::uint32_t a_version, std::uint32_t a_length);
void Revert();

// --- JIP section: Fusion:JIP returns array_vars from the same store (lock ArrayLock() around Arrays()) ---
namespace pure { class ArrayStore; }
std::recursive_mutex& ArrayLock();
pure::ArrayStore& Arrays();
// --- end JIP section ---
}

// ---- JohnnyGuitar / SUP: array_var store access for other namespaces ----
#include "NVSEPure.h"

namespace fusionpapyrus::nvse {
// Runs a_fn on the array_var store under its lock; other namespaces create and read array_vars through this.
void WithArrays(const std::function<void(pure::ArrayStore&)>& a_fn);
}
// ---- end JohnnyGuitar / SUP ----

