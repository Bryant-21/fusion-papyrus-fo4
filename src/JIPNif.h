#pragma once

// Fusion:JIP NIF block natives (bound on the Fusion:JIP script). Edits are kept per form for the session and
// replayed whenever a reference's 3D or equipment (re)loads; like JIP's, they are not saved.
namespace fusionpapyrus::jip::nif {
bool Register(RE::BSScript::IVirtualMachine* a_vm);
// Hooks BipedAnim part/weapon attaches and registers the object-loaded sink.
void OnGameDataReady();
// Co-save revert (load, new game): clears the session's edits.
void Revert();
}
