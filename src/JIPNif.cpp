#include "pch.h"

#include "JIPNif.h"

#include "GameIDs.h"
#include "JIP.h"
#include "JIPNifPure.h"
#include "JIPPure.h"
#include "NVSE.h"
#include "NVSEPure.h"

#include "fusionframework/Hooks.h"

#include <RE/B/BSModelDB.h>
#include <RE/N/NiCloningProcess.h>
#include <RE/N/NiUpdateData.h>

#include <atomic>

namespace fusionpapyrus::jip::nif {
namespace {
using Global = std::monostate;
using S = std::string;
using nvse::pure::ArrayID;
using nvse::pure::Element;
using pure::Edit;
using pure::Model;
using pure::Op;
using Mat3 = jip::pure::Mat3;

std::mutex storeLock;
pure::EditStore store;
// Lets the hooks skip the lock while nothing has been edited.
std::atomic<bool> anyEdits{ false };

// ---------------------------------------------------------------------------------------------------------
// Scene graph
// ---------------------------------------------------------------------------------------------------------

bool IsPlayer(const RE::TESObjectREFR* a_ref) { return a_ref && a_ref == RE::PlayerCharacter::GetSingleton(); }

Model ResolveModel(const RE::TESObjectREFR* a_ref, std::int32_t a_pcModel)
{
    if (const auto m = pure::PCModel(a_pcModel)) return *m;
    const auto* camera = IsPlayer(a_ref) ? RE::PlayerCamera::GetSingleton() : nullptr;
    return camera && camera->QCameraEquals(RE::CameraStates::kFirstPerson) ? Model::kFirst : Model::kThird;
}

RE::NiAVObject* Root(RE::TESObjectREFR* a_ref, Model a_model) { return a_ref ? a_ref->Get3D(a_model == Model::kFirst) : nullptr; }

// The roots an edit touches: kBoth means the player's two models; any other reference has one.
std::vector<RE::NiAVObject*> Roots(RE::TESObjectREFR* a_ref, Model a_model)
{
    std::vector<RE::NiAVObject*> out;
    for (const auto m : { Model::kThird, Model::kFirst }) {
        if (a_model != Model::kBoth && a_model != m) continue;
        if (m == Model::kFirst && a_model == Model::kBoth && !IsPlayer(a_ref)) continue;
        if (auto* root = Root(a_ref, m); root && std::ranges::find(out, root) == out.end()) out.push_back(root);
    }
    return out;
}

template <class F>
bool Visit(RE::NiAVObject* a_object, F& a_fn)
{
    if (!a_object) return false;
    if (a_fn(a_object)) return true;
    if (auto* node = a_object->IsNode()) {
        for (decltype(node->children.size()) i = 0; i < node->children.size(); ++i) {
            if (Visit(node->children[i].get(), a_fn)) return true;
        }
    }
    return false;
}

// "" is the root; "A\B" finds B under an ancestor named A (JIP PP's sparse paths).
RE::NiAVObject* FindExact(RE::NiAVObject* a_root, std::string_view a_path)
{
    if (!a_root || a_path.empty()) return a_root;
    const auto path = pure::ParsePath(a_path);
    if (path.name.empty()) return nullptr;
    if (path.ancestors.empty()) return a_root->GetObjectByName(RE::BSFixedString(path.name));
    RE::NiAVObject* found = nullptr;
    auto match = [&](RE::NiAVObject* a_object) {
        if (!pure::IEquals(a_object->name.c_str(), path.name)) return false;
        std::vector<std::string_view> chain;
        for (auto* up = a_object->parent; up; up = up == a_root ? nullptr : up->parent) chain.emplace_back(up->name.c_str());
        if (!pure::MatchesAncestors(path, chain)) return false;
        found = a_object;
        return true;
    };
    Visit(a_root, match);
    return found;
}

// Converted scripts keep FNV bone names ("Bip01 L Forearm"); a path that is not found retries with them as FO4 bones:
// the humanoid map first, then the creature or robot map that fits the skeleton.
RE::NiAVObject* Find(RE::NiAVObject* a_root, std::string_view a_path)
{
    if (auto* found = FindExact(a_root, a_path)) return found;
    if (!a_root || a_path.empty()) return nullptr;
    if (const auto fo4 = pure::Fo4Path(a_path)) {
        if (auto* found = FindExact(a_root, *fo4)) return found;
    }
    std::vector<std::string_view> names;
    auto collect = [&](RE::NiAVObject* a_object) {
        names.emplace_back(a_object->name.c_str());
        return false;
    };
    Visit(a_root, collect);
    const auto* table = pure::ChooseCreatureTable(names);
    const auto fo4 = table ? pure::Fo4Path(a_path, table->bones) : std::nullopt;
    return fo4 ? FindExact(a_root, *fo4) : nullptr;
}

void Refresh(RE::NiAVObject* a_object)
{
    RE::NiUpdateData data{};
    a_object->UpdateDownwardPass(data, 0);
}

// FO4 keeps a node's axes in the rows of its rotation, New Vegas in the columns.
Mat3 ToMat(const RE::NiMatrix3& m)
{
    return { { { m.entry[0].x, m.entry[1].x, m.entry[2].x }, { m.entry[0].y, m.entry[1].y, m.entry[2].y }, { m.entry[0].z, m.entry[1].z, m.entry[2].z } } };
}

RE::NiMatrix3 FromMat(const Mat3& m)
{
    RE::NiMatrix3 r = RE::NiMatrix3::IDENTITY;
    for (int i = 0; i < 3; ++i) {
        r.entry[i].x = m[0][i];
        r.entry[i].y = m[1][i];
        r.entry[i].z = m[2][i];
    }
    return r;
}

RE::NiNode* NewNode(const S& a_name)
{
    using Ctor = RE::NiNode*(RE::NiNode*, std::uint32_t);
    static REL::Relocation<Ctor*> ctor{ ids::NiNodeCtor };
    auto* node = ctor(static_cast<RE::NiNode*>(RE::aligned_alloc(alignof(RE::NiNode), sizeof(RE::NiNode))), 0);
    node->name = RE::BSFixedString(a_name);
    return node;
}

RE::NiAVObject* ChildNamed(RE::NiNode* a_parent, std::string_view a_name)
{
    for (decltype(a_parent->children.size()) i = 0; i < a_parent->children.size(); ++i) {
        auto* child = a_parent->children[i].get();
        if (child && pure::IEquals(child->name.c_str(), a_name)) return child;
    }
    return nullptr;
}

RE::NiPointer<RE::NiNode> LoadModel(const S& a_path)
{
    RE::BSModelDB::DBTraits::ArgsType args{};
    args.prepareAfterLoad = true;
    args.performProcess = true;
    args.loadTextures = true;
    RE::NiPointer<RE::NiNode> model;
    if (RE::BSModelDB::Demand(a_path.c_str(), &model, args) != RE::BSResource::ErrorCode::kNone) return nullptr;
    return model;
}

// shortcut: an attachment is recognised by its root's (suffixed) name under the target, so two models whose roots
// share a name need different suffixes there; give clones a marker if a mod ever trips on it.
S AttachedName(const RE::NiNode& a_model, const S& a_suffix) { return S(a_model.name.c_str()) + a_suffix; }

bool Insert(RE::NiAVObject* a_root, const Edit& e)
{
    if (Find(a_root, e.arg)) return true;  // already there (a replay, or a repeated call)
    auto* target = Find(a_root, e.block);
    RE::NiNode* parent = !target ? nullptr : e.on ? target->parent : target->IsNode();
    if (!parent) return false;
    auto* node = NewNode(e.arg);
    if (e.on) {
        // The new node starts at identity, so the target keeps its world transform under it.
        const RE::NiPointer<RE::NiAVObject> keep{ target };
        parent->DetachChild(target);
        parent->AttachChild(node, true);
        node->AttachChild(target, true);
    } else {
        parent->AttachChild(node, true);
    }
    Refresh(node);
    return true;
}

bool Uninsert(RE::NiAVObject* a_root, const Edit& e)
{
    auto* node = Find(a_root, e.arg);
    auto* parent = node && node != a_root ? node->parent : nullptr;
    if (!parent) return false;
    const RE::NiPointer<RE::NiAVObject> keep{ node };
    parent->DetachChild(node);
    if (auto* inserted = e.on ? node->IsNode() : nullptr) {
        // An inserted parent gives its children back.
        while (inserted->children.size()) {
            const RE::NiPointer<RE::NiAVObject> child{ inserted->children[inserted->children.size() - 1] };
            inserted->DetachChildAt(inserted->children.size() - 1);
            if (child) parent->AttachChild(child.get(), true);
        }
    }
    Refresh(parent);
    return true;
}

std::vector<RE::BSGeometry*> SkinnedShapes(RE::NiAVObject* a_model)
{
    std::vector<RE::BSGeometry*> out;
    auto collect = [&](RE::NiAVObject* a_object) {
        if (auto* shape = a_object->IsGeometry(); shape && shape->skinInstance) out.push_back(shape);
        return false;
    };
    Visit(a_model, collect);
    return out;
}

// Skinned shapes are bound to the reference's skeleton by bone name and move under its root, as equipped armor is.
void BindSkins(RE::NiAVObject* a_model, RE::NiNode* a_skeleton)
{
    using Bind = void(RE::BSGeometry*, RE::NiNode*);
    static REL::Relocation<Bind*> bind{ ids::BSDismemberAttachSkinPart };
    for (auto* shape : SkinnedShapes(a_model)) bind(shape, a_skeleton);
}

bool Attach(RE::NiAVObject* a_root, const Edit& e)
{
    auto* target = Find(a_root, e.block);
    auto* parent = target ? target->IsNode() : nullptr;
    const auto source = parent ? LoadModel(e.arg) : nullptr;
    if (!source) return false;
    if (ChildNamed(parent, AttachedName(*source, e.arg2))) return true;
    RE::NiCloningProcess cloning{};
    cloning.copyType = RE::NiCloningProcess::CopyType::kCopyExact;
    cloning.scale = { 1.0f, 1.0f, 1.0f };
    const RE::NiPointer<RE::NiObject> copy{ source->CreateClone(cloning) };
    source->ProcessClone(cloning);  // what NiObject::Clone does after the virtual CreateClone
    auto* model = copy ? copy->IsNode() : nullptr;
    if (!model) return false;
    if (!e.arg2.empty()) {
        auto rename = [&](RE::NiAVObject* a_object) {
            a_object->name = RE::BSFixedString(S(a_object->name.c_str()) + e.arg2);
            return false;
        };
        Visit(model, rename);
    }
    parent->AttachChild(model, true);
    if (auto* skeleton = a_root->IsNode()) BindSkins(model, skeleton);
    Refresh(model);
    return true;
}

bool Detach(RE::NiAVObject* a_root, const Edit& e)
{
    auto* target = Find(a_root, e.block);
    auto* parent = target ? target->IsNode() : nullptr;
    const auto source = parent ? LoadModel(e.arg) : nullptr;
    if (!source) return false;
    bool done = false;
    if (auto* model = ChildNamed(parent, AttachedName(*source, e.arg2))) {
        parent->DetachChild(model);
        done = true;
    }
    // Bound skinned shapes sit under the skeleton root.
    if (auto* skeleton = a_root->IsNode()) {
        for (auto* shape : SkinnedShapes(source.get())) {
            if (auto* bound = ChildNamed(skeleton, S(shape->name.c_str()) + e.arg2)) {
                skeleton->DetachChild(bound);
                done = true;
            }
        }
    }
    return done;
}

bool Apply(RE::NiAVObject* a_root, const Edit& e)
{
    switch (e.op) {
    case Op::kInsert: return Insert(a_root, e);
    case Op::kAttach: return Attach(a_root, e);
    case Op::kRename:
        if (auto* b = e.block.empty() ? nullptr : Find(a_root, e.block)) {
            b->name = RE::BSFixedString(e.arg);
            return true;
        }
        return false;
    case Op::kRemove:
        if (auto* b = Find(a_root, e.block); b && b != a_root && b->parent) {
            b->parent->DetachChild(b);
            return true;
        }
        return false;
    default: break;
    }
    auto* b = e.block.empty() ? nullptr : Find(a_root, e.block);
    if (!b) return false;
    switch (e.op) {
    case Op::kTranslate: b->local.translate = { e.v[0], e.v[1], e.v[2] }; break;
    case Op::kRotate: b->local.rotate = FromMat({ { { e.v[0], e.v[1], e.v[2] }, { e.v[3], e.v[4], e.v[5] }, { e.v[6], e.v[7], e.v[8] } } }); break;
    case Op::kScale: b->local.scale = e.v[0]; break;
    case Op::kFlag:
        if (e.on) b->flags.flags |= std::uint64_t{ 1 } << e.i;
        else b->flags.flags &= ~(std::uint64_t{ 1 } << e.i);
        return true;
    default: return false;
    }
    Refresh(b);
    return true;
}

// ---------------------------------------------------------------------------------------------------------
// Edit store: record, replay
// ---------------------------------------------------------------------------------------------------------

void Record(std::uint32_t a_form, Edit a_edit)
{
    const std::scoped_lock guard(storeLock);
    store.Record(a_form, std::move(a_edit));
    anyEdits = true;
}

bool Forget(std::uint32_t a_form, const Edit& a_edit)
{
    const std::scoped_lock guard(storeLock);
    return store.Forget(a_form, a_edit);
}

void Replay(RE::TESObjectREFR& a_ref)
{
    std::vector<Edit> edits;
    {
        const std::scoped_lock guard(storeLock);
        const auto* base = a_ref.GetObjectReference();
        edits = store.Replay(base ? base->GetFormID() : 0, a_ref.GetFormID());
    }
    for (const auto& e : edits) {
        for (auto* root : Roots(&a_ref, e.model)) Apply(root, e);
    }
}

std::mutex pendingLock;
std::set<std::uint32_t> pending;

// Hooks fire on loader threads too; the replay runs as a main-thread task, once per reference however many fire.
void QueueReplay(const RE::ObjectRefHandle& a_handle)
{
    if (!anyEdits.load()) return;
    const auto ref = a_handle.get();
    if (!ref) return;
    {
        const std::scoped_lock guard(storeLock);
        const auto* base = ref->GetObjectReference();
        if (!store.Has(ref->GetFormID()) && !(base && store.Has(base->GetFormID()))) return;
    }
    {
        const std::scoped_lock guard(pendingLock);
        if (!pending.insert(ref->GetFormID()).second) return;
    }
    F4SE::GetTaskInterface()->AddTask([handle = a_handle, id = ref->GetFormID()] {
        {
            const std::scoped_lock guard(pendingLock);
            pending.erase(id);
        }
        if (const auto r = handle.get()) Replay(*r);
    });
}

void (*originalLoadBipedParts)(RE::BipedAnim*){};
void LoadBipedParts(RE::BipedAnim* a_biped)
{
    originalLoadBipedParts(a_biped);
    if (a_biped) QueueReplay(a_biped->actorRef);
}

// BGSEquipIndex is a 4-byte value class, passed in a register.
void (*originalAttachBipedWeapon)(RE::BipedAnim*, const void*, std::uint32_t){};
void AttachBipedWeapon(RE::BipedAnim* a_biped, const void* a_weapon, std::uint32_t a_equipIndex)
{
    originalAttachBipedWeapon(a_biped, a_weapon, a_equipIndex);
    if (a_biped) QueueReplay(a_biped->actorRef);
}

class LoadedSink final : public RE::BSTEventSink<RE::TESObjectLoadedEvent> {
public:
    RE::BSEventNotifyControl ProcessEvent(const RE::TESObjectLoadedEvent& a_event, RE::BSTEventSource<RE::TESObjectLoadedEvent>*) override
    {
        if (a_event.loaded && anyEdits.load()) {
            if (auto* ref = RE::TESForm::GetFormByID<RE::TESObjectREFR>(a_event.formID)) QueueReplay(ref->GetHandle());
        }
        return RE::BSEventNotifyControl::kContinue;
    }
};
LoadedSink loadedSink;

// ---------------------------------------------------------------------------------------------------------
// Natives
// ---------------------------------------------------------------------------------------------------------

ArrayID MakeArray(std::vector<Element> a_values)
{
    std::scoped_lock lock(nvse::ArrayLock());
    return nvse::Arrays().FromValues(std::move(a_values));
}

ArrayID Floats(float a_x, float a_y, float a_z) { return MakeArray({ double(a_x), double(a_y), double(a_z) }); }

RE::NiAVObject* Block(RE::TESObjectREFR* a_ref, const S& a_block, std::int32_t a_pcModel)
{
    return Find(Root(a_ref, ResolveModel(a_ref, a_pcModel)), a_block);
}

// Applies a recorded-to-be edit to the resolved model and records it when it took.
bool Edit1(RE::TESObjectREFR* a_ref, std::int32_t a_pcModel, Edit a_edit)
{
    if (!a_ref) return false;
    a_edit.model = ResolveModel(a_ref, a_pcModel);
    if (!Apply(Root(a_ref, a_edit.model), a_edit)) return false;
    Record(a_ref->GetFormID(), std::move(a_edit));
    return true;
}

// InsertNode / AttachModel: modes 0/1 remove/add on the next 3D load, 2/3 also now.
bool Structural(RE::TESForm* a_form, std::int32_t a_mode, Edit a_edit, bool (*a_add)(RE::NiAVObject*, const Edit&), bool (*a_remove)(RE::NiAVObject*, const Edit&))
{
    if (!a_form || a_mode < 0 || a_mode > 3) return false;
    const bool add = a_mode & 1;
    const bool now = a_mode & 2;
    auto* ref = a_form->As<RE::TESObjectREFR>();
    bool done = false;
    if (add) {
        Record(a_form->GetFormID(), a_edit);
        done = !now || !ref;
    } else {
        done = Forget(a_form->GetFormID(), a_edit);
    }
    // shortcut: a base form's edit reaches each reference at its next 3D load; modes 2/3 do not touch references
    // already loaded (JIP's own note: instant changes need a reference). Walk loaded references if a mod needs it.
    if (now && ref) {
        for (auto* root : Roots(ref, Model::kBoth)) done |= (add ? a_add : a_remove)(root, a_edit);
    }
    return done;
}

bool HasBlock(RE::NiAVObject* a_root, const S& a_block) { return a_root && Find(a_root, a_block); }

bool ModelFileHasBlock(const char* a_path, const S& a_block)
{
    if (!a_path || !*a_path) return false;
    const auto model = LoadModel(a_path);
    return model && Find(model.get(), a_block);
}
}

bool Register(RE::BSScript::IVirtualMachine* a_vm)
{
    if (!a_vm) return false;
    auto& vm = *a_vm;

    // Transforms and flags ("" = the root node; aiPCModel 1 = third person, 2 = first person, 0 = the current view)
    vm.BindNativeMethod(kScript, "GetNifBlockTranslation", +[](Global, RE::TESObjectREFR* a_ref, S a_block, bool a_world, std::int32_t a_pcModel) -> ArrayID {
        const auto* b = Block(a_ref, a_block, a_pcModel);
        if (!b) return 0;
        const auto& t = a_world ? b->world.translate : b->local.translate;
        return Floats(t.x, t.y, t.z);
    });
    vm.BindNativeMethod(kScript, "SetNifBlockTranslation", +[](Global, RE::TESObjectREFR* a_ref, S a_block, float a_x, float a_y, float a_z, std::int32_t a_pcModel, std::int32_t a_transform) {
        const auto* b = a_block.empty() ? nullptr : Block(a_ref, a_block, a_pcModel);
        if (!b) return;
        RE::NiPoint3 t{ a_x, a_y, a_z };
        if (a_transform == 2) {
            const auto r = ToMat(b->world.rotate);
            t = { r[0][0] * a_x + r[0][1] * a_y + r[0][2] * a_z, r[1][0] * a_x + r[1][1] * a_y + r[1][2] * a_z, r[2][0] * a_x + r[2][1] * a_y + r[2][2] * a_z };
        }
        if (a_transform != 0) t += b->local.translate;
        Edit1(a_ref, a_pcModel, Edit{ Op::kTranslate, {}, a_block, {}, {}, 0, false, { t.x, t.y, t.z } });
    });
    vm.BindNativeMethod(kScript, "GetNifBlockRotation", +[](Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_mode, std::int32_t a_pcModel) -> ArrayID {
        const auto* b = Block(a_ref, a_block, a_pcModel);
        if (!b) return 0;
        auto m = ToMat((a_mode & 1) ? b->world.rotate : b->local.rotate);
        if (a_mode & 2) m = jip::pure::Transpose(m);
        const auto e = jip::pure::ToEuler(m);
        return Floats(e[0], e[1], e[2]);
    });
    vm.BindNativeMethod(kScript, "SetNifBlockRotation", +[](Global, RE::TESObjectREFR* a_ref, S a_block, float a_x, float a_y, float a_z, std::int32_t a_transform, std::int32_t a_pcModel) {
        const auto* b = a_block.empty() ? nullptr : Block(a_ref, a_block, a_pcModel);
        if (!b || a_transform < 0 || a_transform > 3) return;  // modes 4/5 (world-relative, look-at) are not supported
        const auto r = jip::pure::FromEuler(a_x, a_y, a_z);
        const auto m = a_transform == 1 ? jip::pure::Mul(ToMat(b->local.rotate), jip::pure::Transpose(r)) : a_transform == 0 ? r : jip::pure::Transpose(r);
        Edit e{ Op::kRotate, {}, a_block };
        for (int i = 0; i < 9; ++i) e.v[i] = m[i / 3][i % 3];
        Edit1(a_ref, a_pcModel, std::move(e));
    });
    vm.BindNativeMethod(kScript, "GetNifBlockScale", +[](Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_pcModel) {
        const auto* b = Block(a_ref, a_block, a_pcModel);
        return b ? b->local.scale : 0.0f;
    });
    vm.BindNativeMethod(kScript, "SetNifBlockScale", +[](Global, RE::TESObjectREFR* a_ref, S a_block, float a_scale, std::int32_t a_pcModel) {
        if (!a_block.empty()) Edit1(a_ref, a_pcModel, Edit{ Op::kScale, {}, a_block, {}, {}, 0, false, { a_scale } });
    });
    vm.BindNativeMethod(kScript, "GetNifBlockFlag", +[](Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_flag, std::int32_t a_pcModel) {
        const auto* b = a_flag >= 0 && a_flag <= 31 ? Block(a_ref, a_block, a_pcModel) : nullptr;
        return b && (b->GetFlags() & (std::uint64_t{ 1 } << a_flag)) != 0;
    });
    vm.BindNativeMethod(kScript, "SetNifBlockFlag", +[](Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_flag, bool a_set, std::int32_t a_pcModel) {
        if (a_flag >= 0 && a_flag <= 26) Edit1(a_ref, a_pcModel, Edit{ Op::kFlag, {}, a_block, {}, {}, a_flag, a_set });
    });

    // Tree queries
    vm.BindNativeMethod(kScript, "GetChildBlocks", +[](Global, RE::TESObjectREFR* a_ref, S a_parent, std::int32_t a_pcModel) -> ArrayID {
        auto* parent = Block(a_ref, a_parent, a_pcModel);
        if (!parent) return 0;
        std::vector<Element> names;
        auto collect = [&](RE::NiAVObject* a_object) {
            if (a_object != parent && a_object->name.c_str()) names.emplace_back(S(a_object->name.c_str()));
            return false;
        };
        Visit(parent, collect);
        return MakeArray(std::move(names));
    });
    vm.BindNativeMethod(kScript, "GetNifBlockParentNodes", +[](Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_pcModel) -> ArrayID {
        auto* root = Root(a_ref, ResolveModel(a_ref, a_pcModel));
        auto* b = Find(root, a_block);
        if (!b || b == root) return 0;
        std::vector<Element> names;
        for (auto* up = b->parent; up; up = up == root ? nullptr : up->parent) names.emplace_back(S(up->name.c_str()));
        return MakeArray(std::move(names));
    });
    vm.BindNativeMethod(kScript, "ModelHasBlock", +[](Global, RE::TESForm* a_form, S a_block) {
        if (!a_form || a_block.empty()) return false;
        if (auto* ref = a_form->As<RE::TESObjectREFR>()) {
            const auto roots = Roots(ref, Model::kBoth);
            if (!roots.empty()) return std::ranges::any_of(roots, [&](RE::NiAVObject* r) { return HasBlock(r, a_block); });
            a_form = ref->GetObjectReference();
            if (!a_form) return false;
        }
        if (auto* armor = a_form->As<RE::TESObjectARMO>()) {
            for (const auto& addon : armor->modelArray) {
                if (!addon.armorAddon) continue;
                for (const auto& model : addon.armorAddon->bipedModel) {
                    if (ModelFileHasBlock(model.GetModel(), a_block)) return true;
                }
            }
            return false;
        }
        const auto* model = a_form->As<RE::TESModel>();
        return model && ModelFileHasBlock(model->GetModel(), a_block);
    });

    // Tree edits
    vm.BindNativeMethod(kScript, "RenameNifBlock", +[](Global, RE::TESObjectREFR* a_ref, S a_block, S a_newName, std::int32_t a_pcModel) {
        return !a_newName.empty() && Edit1(a_ref, a_pcModel, Edit{ Op::kRename, {}, a_block, a_newName });
    });
    vm.BindNativeMethod(kScript, "RemoveNifBlock", +[](Global, RE::TESObjectREFR* a_ref, S a_block, std::int32_t a_pcModel) {
        return !a_block.empty() && Edit1(a_ref, a_pcModel, Edit{ Op::kRemove, {}, a_block });
    });
    vm.BindNativeMethod(kScript, "InsertNode", +[](Global, RE::TESForm* a_form, std::int32_t a_mode, S a_targetAndName) {
        const auto spec = pure::ParseInsert(a_targetAndName);
        return spec && Structural(a_form, a_mode, Edit{ Op::kInsert, Model::kBoth, spec->target, spec->name, {}, 0, spec->asParent }, &Insert, &Uninsert);
    });
    vm.BindNativeMethod(kScript, "AttachModel", +[](Global, RE::TESForm* a_form, std::int32_t a_mode, S a_targetAndFile) {
        const auto spec = pure::ParseAttach(a_targetAndFile);
        return spec && Structural(a_form, a_mode, Edit{ Op::kAttach, Model::kBoth, spec->target, spec->path, spec->suffix }, &Attach, &Detach);
    });
    vm.BindNativeMethod(kScript, "ReloadEquippedModels", +[](Global, RE::Actor* a_actor, std::int32_t) {
        // Actor::Reset3D(reloadAll = also equipment, queued): what F4SE's Actor.QueueUpdate(True) calls.
        if (a_actor) a_actor->Reset3D(true, 0, true, 0);
    });

    spdlog::info("Fusion:JIP NIF natives bound");
    return true;
}

void OnGameDataReady()
{
    const fusionframework::hooks::Hook hooks[]{
        { ids::BipedAnimLoadBipedParts, reinterpret_cast<void*>(&LoadBipedParts), reinterpret_cast<void**>(&originalLoadBipedParts) },
        { ids::BipedAnimAttachBipedWeapon, reinterpret_cast<void*>(&AttachBipedWeapon), reinterpret_cast<void**>(&originalAttachBipedWeapon) },
    };
    if (!fusionframework::hooks::Install(hooks, "Fusion:JIP NIF edits")) {
        spdlog::error("Fusion:JIP NIF hooks unavailable; NIF edits on actors are not replayed after equipment loads");
    }
    if (auto* source = RE::TESObjectLoadedEvent::GetEventSource()) source->RegisterSink(&loadedSink);
}

void Revert()
{
    const std::scoped_lock guard(storeLock);
    store.forms.clear();
    anyEdits = false;
}
}
