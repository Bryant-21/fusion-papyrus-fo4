#pragma once

#include <string>

namespace fusionpapyrus::edid {
// Patches the TESForm::SetFormEditorID vtable slot of every form class that inherits the discarding base
// implementation, so their EditorIDs are recorded while plugins load. Call from F4SEPlugin_Load (before data load).
void Install();

// Game EditorID store first, then the cache; empty / null when unknown.
std::string Name(const RE::TESForm* a_form);
RE::TESForm* Find(const std::string& a_editorID);
}
