#pragma once

// Address Library IDs (and OG fixes) missing from upstream commonlibf4; the submodule stays on its upstream commit.
// Every ID FusionPapyrus uses lives here: { OG 1.10.163, NG 1.10.984, AE 1.11.x }.
namespace fusionpapyrus::ids {
// Fusion:FO76
namespace ActiveEffect {
inline constexpr REL::VariantID Dispel{ 178839, 2226002 };  // void (ActiveEffect*, bool abForceNow)
}
namespace Actor {
inline constexpr REL::VariantID GetBloodImpactMaterial{ 1088881, 2229599 };  // BGSMaterialType* (Actor*, LIMB_ENUM)
// Every caller of GetBloodImpactMaterial; the call is found by scanning each for E8 rel32 to it.
inline const REL::VariantID GetBloodImpactMaterialCallers[]{
    REL::VariantID{ 455473, 2196648 },   // BGSDismembermentManager::SpawnGoreEffects
    REL::VariantID{ 13544, 2228492 },    // BGSImpactManager::ProcessEvent
    REL::VariantID{ 225357, 2229597 },   // Actor::GetBloodDecalTexture
    REL::VariantID{ 1009286, 2229598 },  // Actor::GetBloodSprayModel
    REL::VariantID{ 1007554, 2230117 },  // Actor::CreateBlood
    REL::VariantID{ 204903, 2230438 },   // Actor::OnCrippleLimb
    REL::VariantID{ 1176004, 2237041 },  // Projectile::GetMaterialAtImpact
};
}
    // ---- Fusion:NVSE events (src/NVSEEvents.cpp) ----
    // AIProcess::SetupSpecialIdle(Actor&, DEFAULT_OBJECT, TESIdleForm*, bool, TESObjectREFR*): 1.10.163 0xE35510, AE 1.11.240 0xCFB0D0.
    inline constexpr REL::ID AIProcessSetupSpecialIdle{ 1446774, 2231704, 2231704 };
    // ---- Fusion:NVSE xFOSE commands (src/NVSE.cpp) ----
    // TESObjectREFR::IsAnOwner(const Actor*, bool abUseFaction, bool abRequiresOwner): 1.10.163 0x47F770, AE 1.11.240 0x562C90.
    inline constexpr REL::ID TESObjectREFRIsAnOwner{ 933798, 2202635, 2202635 };
    // ---- Fusion:Geck (src/Geck.cpp) ----
    // Script::CompilePartialScript(ScriptCompiler*, COMPILER_NAME, TESObjectREFR*): 1.10.163 0x4E2A60, AE 1.11.240 0x5B2770.
    inline constexpr REL::ID ScriptCompilePartialScript{ 606137, 2204288, 2204288 };
    // Script::Run(TESObjectREFR* owner, ScriptLocals*, TESObjectREFR* container, bool): 1.10.163 0x4E25E0, AE 1.11.240 0x5B22D0.
    inline constexpr REL::ID ScriptRun{ 661326, 2204283, 2204283 };
    // Actor::GetCurrentPackage: 1.10.163 0xDA8E60, AE 1.11.240 0xC95990.
    inline constexpr REL::ID ActorGetCurrentPackage{ 1578278, 2230164, 2230164 };
    // Actor::GetIgnoreCrime: 1.10.163 0xD75700, AE 1.11.240 0xC5EBE0.
    inline constexpr REL::ID ActorGetIgnoreCrime{ 1448516, 2229699, 2229699 };
    // TESPackage::CreatePackage(type): 1.10.163 0x717660, AE 1.11.240 0x757DB0.
    inline constexpr REL::ID TESPackageCreatePackage{ 884776, 2211661, 2211661 };
    // BGSPackageDataList::Copy(const BGSPackageDataList&): 1.10.163 0x6A6F80, AE 1.11.240 0x701100.
    inline constexpr REL::ID BGSPackageDataListCopy{ 727639, 2209793, 2209793 };
    // Actor::EvaluatePackage(immediate, resetAI): 1.10.163 0xD7F980, AE 1.11.240 0xC695D0.
    inline constexpr REL::ID ActorEvaluatePackage{ 1395257, 2229805, 2229805 };
    // TESPackage::QualifyAsCurrentPackage(Actor*): 1.10.163 0x71DCA0, AE 1.11.240 0x75E770.
    inline constexpr REL::ID TESPackageQualifyAsCurrentPackage{ 337771, 2211747, 2211747 };
    // AIProcess::CheckforNewPackage(Actor*, bool): 1.10.163 0xE28F80, AE 1.11.240 0xCEFE60. Every package pick goes through it.
    inline constexpr REL::ID AIProcessCheckforNewPackage{ 609985, 2231539, 2231539 };
    // TaskQueueInterface::QueueActorGreetPlayer(Actor&, TESTopicInfo*): 1.10.163 0xD59B70, AE 1.11.240 0xC46AA0. Its
    // only caller is BGSProcedureDialogueExecState::ProcessHigh (1.10.163 0x6C86C0, AE 0x7183E0) as a force greet's
    // node completes.
    inline constexpr REL::ID TaskQueueInterfaceQueueActorGreetPlayer{ 1509889, 2229206, 2229206 };
    // TESObjectREFR::GetTopicInfoForPlayerGreeting(): 1.10.163 0x3EE9F0, AE 1.11.240 0x4F4F60.
    inline constexpr REL::ID TESObjectREFRGetTopicInfoForPlayerGreeting{ 788539, 2200743, 2200743 };
    // Actor::StartGreetingPlayer(TESTopicInfo*, bool activated): 1.10.163 0xD7E0E0, AE 1.11.240 0xC67F20.
    inline constexpr REL::ID ActorStartGreetingPlayer{ 993108, 2229774, 2229774 };
    // PlayerCharacter::ResetPlayerGreetFlag / GetCanForceGreet: 1.10.163 0xEA6970 / 0xEA6A00, AE 1.11.240 0xD62C10 /
    // 0xD62CA0.
    inline constexpr REL::ID PlayerCharacterResetPlayerGreetFlag{ 1439129, 2233012, 2233012 };
    inline constexpr REL::ID PlayerCharacterGetCanForceGreet{ 641467, 2233013, 2233013 };
    // Script::*ConditionFunction(ConditionCheckParams&, param1, param2, float&): 1.10.163 / AE 1.11.240.
    inline constexpr REL::ID IsSpellTargetCondition{ 1181254, 2203873, 2203873 };
    inline constexpr REL::ID IsCombatTargetCondition{ 842064, 2203965, 2203965 };
    inline constexpr REL::ID IsCurrentFurnitureRefCondition{ 1370270, 2203774, 2203774 };
    // TESObjectREFR::GetEnableStateParent(ObjectRefHandle* out), read by Script::GetParentRefFunction: 1.10.163 0x481B10, AE 1.11.240 0x565490.
    inline constexpr REL::ID GetEnableStateParent{ 1025526, 2202691, 2202691 };
    // AIProcess::UpdateKnockState(Actor&): 1.10.163 0xE73F80, AE 1.11.240 0xD359D0 (AL 2232385, unnamed:
    // the only caller of Actor::IsRagdollAtRest and called from Actor::UpdateAnimation and PlayerCharacter::Update, as
    // on OG). Knock states 1 (explode) and 3 (out) queue the get-up there.
    inline constexpr REL::ID AIProcessUpdateKnockState{ 706171, 2232385, 2232385 };
    // BSNavmesh::DisablePortal / ReenablePortal(ushort triangle, int edge): 1.10.163 0x24B89B0 / 0x24B89E0, AE 1.11.240 0x1E1C1B0 / 0x1E1C1E0. The obstacle cutter cuts portals with them.
    inline constexpr REL::ID BSNavmeshDisablePortal{ 394201, 2301100, 2301100 };
    inline constexpr REL::ID BSNavmeshReenablePortal{ 128258, 2301101, 2301101 };
    // TESAudio::SetNoActivationSound(BGSSoundDescriptorForm*): 1.10.163 0xC8E8C0, AE 1.11.240 0xBA48E0. None makes GetNoActivationSound reload the default object.
    inline constexpr REL::ID TESAudioSetNoActivationSound{ 906805, 2226961, 2226961 };
    // BSMusicEvent::ProcessEvent(const BSMusicEvent&), what MusicType.Add/Remove post through: 1.10.163 0x2486D40, AE 1.11.240 0x1DEECD0.
    inline constexpr REL::ID BSMusicEventProcessEvent{ 1077896, 2300610, 2300610 };
    // BGSMusicType::DoUpdate (its BSIMusicType vfunc 0), run on the current music type every music update: 1.10.163
    // 0x4BB220, AE 1.11.240 0x590C60.
    inline constexpr REL::ID BGSMusicTypeDoUpdate{ 424846, 2203476, 2203476 };
    // GameScript::SayTopic(self, topic, info, speakAs, target, inPlayersHead), the body of Papyrus Say: 1.10.163
    // 0x140DFB0, AE 1.11.240 0x1183550.
    inline constexpr REL::ID GameScriptSayTopic{ 500225, 2254291, 2254291 };
    // TESTopic::GetMatchingInfo(speaker, target): 1.10.163 0x61A7A0, AE 1.11.240 0x698DB0.
    inline constexpr REL::ID TESTopicGetMatchingInfo{ 433331, 2208361, 2208361 };
    // TESTopicInfo::RunResult(phase, ObjectRefHandle, skipSceneStart): 1.10.163 0x623250, AE 1.11.240
    // 0x69F5A0. Raises TESTopicInfoEvent, so the INFO's fragment runs.
    inline constexpr REL::ID TESTopicInfoRunResult{ 935523, 2208465, 2208465 };
    // ---- end Fusion:Geck ----
// ---- Fusion:Starfield (src/Starfield.cpp) ----
// ActiveTriggers::ActiveTriggersA, the BSTArray read by ActiveTriggers::GetNumRefsInTrigger (OG 0x640DB0, AL 1100844;
// AE 1.11.240 0x6B1550, AL 2208742): OG 1.10.163 0x59DB860 (AL 316136), AE 1.11.240 0x31F19E0 (AL 4799562, also
// 1.11.137-1.11.221).
inline constexpr REL::ID ActiveTriggers{ 316136, 2692270, 4799562 };
// GameScript::TimerEventHandler* (the global ScriptObject.StartTimer passes to TimerEventHandler::StartTimer): OG
// 1.10.163 0x59DA230 (AL 1202884), AE 1.11.240 0x31F0B68 (AL 4799303, also 1.11.137-1.11.221).
// Layout read by PauseTimer, the same on OG (StartTimer 0x146DB90) and AE (0x119D150): +0x10 GameVM*, +0x70
// BSSpinLock, +0x78 BSTBinaryHeap of ScriptTimer* (data +0x78, size +0x88); ScriptTimer {refCount, fire time in VM
// ms @4, timer id @8, BSScript::Object* @0x10}.
inline constexpr REL::ID TimerEventHandler{ 1202884, 2692010, 4799303 };
// GameVM::GetCurrentVMTime (VM ms): OG 0x1374E60, AE 1.11.240 0x10ED4F0 (StartTimer's callee).
inline constexpr REL::ID GetCurrentVMTime{ 647969, 2251341, 2251341 };
// ---- end Fusion:Starfield ----
// ---- Debug (Fusion:Debug) ----
// BSScript::FormatError(Stack*, const char* text, ErrorLogger::Severity, char* out, size): every VM error that
// carries a stack formats its "stack:" trace through it (OG RVA 0x270AC20, AE 1.11.240 RVA 0x20FF9C0).
inline constexpr REL::VariantID FormatError{ 986321, 2314742, 2314742 };
// ---- end Debug ----
    // ---- Fusion:Geck Oblivion (src/GeckOblivion.cpp) ----
    // ProcessLists::IsCrimeinGlobalCrimeList(victim, criminal, knower, CRIME_TYPE, item, uint), called by
    // Script::GetCrimeKnownFunction: 1.10.163 0xF0A9B0, AE 1.11.240 0xDB0F00 (the AE
    // GetCrimeKnownFunction 0x5CBCD0's callee).
    inline constexpr REL::ID IsCrimeInGlobalCrimeList{ 1212647, 2234061, 2234061 };
    // ExtraDataList::GetExtraSayToTopicDialogueItem: the DialogueItem of a non-actor speaker's ExtraSayToTopicInfo (0x71),
    // read by TESObjectREFR::UpdateSoundCallBack: 1.10.163 0x94080, AE 1.11.240 0x28A050.
    inline constexpr REL::ID GetExtraSayToTopicDialogueItem{ 577524, 2190437, 2190437 };
    // ---- end Fusion:Geck Oblivion ----
    // ---- Fusion:Geck gaps (src/GeckGaps.cpp) ----
    // Actor::ChangeFaceArchetypeExpression(BGSKeyword*), the body of Papyrus ChangeAnimFaceArchetype: 1.10.163 0xDB93B0, AE 1.11.240 0xCA7470 (the AE native's callee).
    inline constexpr REL::ID ActorChangeFaceArchetypeExpression{ 580944, 2230434, 2230434 };
    // GameScript::PlaceAtMeHelper(pos, angle, cell, world, form, count, level, persist, disabled, transient, attachParent),
    // what Papyrus PlaceAtMe calls: 1.10.163 0x140A820, AE 1.11.240 0x1181600.
    inline constexpr REL::ID PlaceAtMeHelper{ 1267617, 2254270, 2254270 };
    // Projectile::Manager* (the singleton pointer its constructor stores): 1.10.163 0x58D32F0, AE 1.11.240 0x30EB2F8 (both
    // written by Projectile::Manager::Manager).
    inline constexpr REL::ID ProjectileManager{ 338227, 2689132, 4796418 };
    // PlayerCharacter::SetDifficultyLevel(int, bool forceUpdate, bool expectGameDataLoaded): 1.10.163 0xEB06E0, AE 1.11.240 0xD6D630.
    inline constexpr REL::ID PlayerSetDifficultyLevel{ 657344, 2233057, 2233057 };
    // TESObjectCELL::GetWaterType (cell extra water, else the worldspace's, else the default): 1.10.163 0x3B53D0, AE
    // 1.11.240 0x4CB4C0.
    inline constexpr REL::ID CellGetWaterType{ 58866, 2200278, 2200278 };
    // TESObjectREFR::AddWaterRefToWaterSystem / RemoveWaterRefFromWaterSystem: 1.10.163 0x4109B0 / 0x410AF0, AE 1.11.240
    // 0x5189D0 / 0x518B10. Add reads the base's GetWaterType (TESObject vtable 0x4B).
    inline constexpr REL::ID AddWaterRefToWaterSystem{ 1524174, 2201187, 2201187 };
    inline constexpr REL::ID RemoveWaterRefFromWaterSystem{ 805657, 2201188, 2201188 };
    // MagicCaster::InterruptCast(bool refund), called by Script::CastImmediateOnSelfFunction before the cast: 1.10.163
    // 0xC63910, AE 1.11.240 0xB829F0 (the AE CIOS function's callee).
    inline constexpr REL::ID MagicCasterInterruptCast{ 788485, 2226294, 2226294 };
    // MagicTarget::Dispel(const MagicItem*, ActorHandle caster, ActiveEffect* except), called by Script::DispelFunction:
    // 1.10.163 0xC6B4C0, AE 1.11.240 0xB89E90 (the AE DispelFunction's callee).
    inline constexpr REL::ID MagicTargetDispel{ 418532, 2226382, 2226382 };
    // ---- end Fusion:Geck gaps ----
    // ---- Fusion:Geck world (src/GeckWorld.cpp) ----
    // TESObjectREFR::Set3D(NiAVObject*, bool queue3DTasks): 1.10.163 0x404B30, AE 1.11.240 0x50C8D0.
    inline constexpr REL::ID TESObjectREFRSet3D{ 1216262, 2201055, 2201055 };
    // ---- end Fusion:Geck world ----
    // ---- Fusion:Geck more (src/GeckFnvx.cpp) ----
    // ObjectRefHandle* Actor::GetCurrentPackageTarget(ObjectRefHandle* out), what Script::GetPackageTargetFunction reads:
    // 1.10.163 0xD7F750, AE 1.11.240 0xC693A0.
    inline constexpr REL::ID ActorGetCurrentPackageTarget{ 279452, 2229800, 2229800 };
    // void UI::CloseAllMenus(UI*) (every open menu but the HUD, Pip-Boy HUD, cursor, button bar and debug text): 1.10.163
    // 0x2043F30, AE 1.11.240 0x1A82840 (the UI::CloseAllMenus call in TESObjectDOOR::AutoDoorCallback).
    inline constexpr REL::ID UICloseAllMenus{ 1492152, 2284769, 2284769 };
    // bool MiscStatManager::QueryStat(const BSFixedString& id, int& value), what Game.QueryStat reads (false: no such stat):
    // 1.10.163 0x1E1440, AE 1.11.240 0x373D10.
    inline constexpr REL::ID MiscStatQueryStat{ 1315743, 2194723, 2194723 };
    // ---- end Fusion:Geck more ----
// ---- Engine fixes (src/fixes) ----
namespace PapyrusBufferedReads {
    // GameScript::Store methods.
    inline constexpr REL::VariantID OpenStore{ 396965, 2251008, 2251008 };
    inline constexpr REL::VariantID CloseStore{ 1167546, 2251009, 2251009 };
    inline constexpr REL::VariantID SeekStore{ 89810, 2251013, 2251013 };
    inline constexpr REL::VariantID ReadStore{ 1312688, 2251014, 2251014 };
    inline constexpr REL::VariantID DestroyStore{ 100530, 2251017, 2251017 };
    // LooseFileStream::DoRead, used only to identify loose stores; never patched.
    inline constexpr REL::VariantID LooseRead{ 1151291, 2269640, 2269640 };
}
namespace PapyrusArrayLimit {
    // BSScript::Internal::CodeTasklet handlers of new T[n], Add and Insert.
    inline constexpr REL::VariantID Create{ 1337567, 2315689, 2315689 };
    inline constexpr REL::VariantID Add{ 1553607, 2315695, 2315695 };
    inline constexpr REL::VariantID Insert{ 1311834, 2315696, 2315696 };
}
namespace PapyrusStackDumpLimit {
    inline constexpr REL::VariantID Dump{ 700818, 2315217, 2315217 };      // VirtualMachine::DumpRunningStacksToLog
    inline constexpr REL::VariantID Stack{ 225054, 2314689, 2314689 };     // Stack::DumpDebugInfo(ErrorLogger&)
    inline constexpr REL::VariantID Pending{ 131608, 2314690, 2314690 };   // Stack::DumpDebugInfo(IFuncCallQuery&, ErrorLogger&)
}
// ---- end Engine fixes ----
// ---- Fusion:Skyrim ----
// PlayerCharacter::IncrementSkill(const ActorValueInfo*, uint), what Game.IncrementSkill calls for a skill AV: an empty
// body on OG 1.10.163 0xEA18A0 and AE 1.11.240 0xD5DB80 (the call in AE
// st_Game_IncrementSkill).
inline constexpr REL::VariantID PlayerIncrementSkill{ 581507, 2718485, 2718485 };
// GameScript::TimerEventHandler (singleton: ids::TimerEventHandler above), what ScriptObject.StartTimer / CancelTimer /
// StartTimerGameTime / CancelTimerGameTime call for their own object: StartTimer(this, float seconds, uint id,
// const BSTSmartPointer<Object>&) OG 0x146DB90, AE 1.11.240 0x119D150 (the AE native's callee);
// CancelTimer(this, uint id, const BSTSmartPointer<Object>&) OG 0x146DE50, AE 0x119D460; StartGameTimeTimer (game
// hours) OG 0x146DFC0, AE 0x119D690; CancelGameTimeTimer OG 0x146E290, AE 0x119D980. AE callees read from the
// AE BindScriptObjectToScript natives. A started (object, id) timer replaces a running one.
inline constexpr REL::ID TimerStart{ 1285247, 2254896, 2254896 };
inline constexpr REL::ID TimerCancel{ 20523, 2254897, 2254897 };
inline constexpr REL::ID TimerStartGameTime{ 618829, 2254899, 2254899 };
inline constexpr REL::ID TimerCancelGameTime{ 1375222, 2254900, 2254900 };
// GameScript::LOSEventHandler* singleton, read by ScriptObject.RegisterForDetectionLOSGain: OG 1.10.163 0x59DA228
// (AL 983179), AE 1.11.240 0x31F0B70 (AL 4799304, also 1.11.137-1.11.221).
inline constexpr REL::ID LOSEventHandler{ 983179, 2692011, 4799304 };
// LOSEventHandler::RegisterForDetectGainLOSEvent / RegisterForDetectLostLOSEvent / UnregisterForLOSEvents(this,
// const BSTSmartPointer<Object>&, viewer handle, target handle), per script object: OG 0x1330690 / 0x1330750 /
// 0x13309D0, AE 1.11.240 0x10C52A0 / 0x10C53A0 / 0x10C56E0 (callees of the AE ScriptObject natives).
inline constexpr REL::ID LOSRegisterGain{ 948242, 2250657, 2250657 };
inline constexpr REL::ID LOSRegisterLost{ 1466630, 2250658, 2250658 };
inline constexpr REL::ID LOSUnregister{ 29115, 2250661, 2250661 };
// MiscStatManager::AddStat(MISC_STAT_TYPE, const BSFixedString& id, const char* display name, int initial, bool show
// if zero), what TESTrackedEvents::InstallStats calls for every Fallout 4 stat: OG 0x1E14A0, AE 1.11.240 0x373D70.
inline constexpr REL::ID MiscStatAddStat{ 784054, 2194724, 2194724 };
// TESObjectREFR_Events::RegisterForTrackedStatsEvent(BSTEventSink<TESTrackedStatsEvent>*), the source every
// IncrementStat notifies: OG 0x437910, AE 1.11.240 0x52E830 (both called by PipboyLogData::Populate and
// GameScript::TrackedStatsEventHandler::RegisterForAllGameEvents).
inline constexpr REL::ID TrackedStatsRegisterSink{ 1110264, 2201723, 2201723 };
// TESFaction::SetFactionFightReaction(TESFaction* other, int reaction) (one direction; flags the faction's change
// for the save) and ProcessLists::ClearCachedFactionFightReactions(), what the Faction.SetAlly native calls for each
// direction: OG 0x5A59B0 / 0xF0F410, AE 1.11.240 0x6478C0 / 0xDB69A0 (callees of the AE SetAlly native, 0x11419F0).
inline constexpr REL::ID SetFactionFightReaction{ 1408390, 2207190, 2207190 };
inline constexpr REL::ID ClearCachedFactionFightReactions{ 1182099, 2234112, 2234112 };
// ---- Fusion:JIP actor commands (src/JIPActor2.cpp) ----
// AIProcess::StopCurrentIdle(Actor&, bool, bool): OG 0xE358C0, AE 1.11.240 0xCFB470.
inline constexpr REL::ID AIProcessStopCurrentIdle{ 434460, 2231705, 2231705 };
// AIProcess::SetDetectionModifier(float): writes HighProcessData detectionModifier (+0x488) and its timer (+0x48C):
// OG 0xE3CE00, AE 1.11.240 0xD02B70 (same body at +1160 / +1164).
inline constexpr REL::ID AIProcessSetDetectionModifier{ 759482, 2231893, 2231893 };
// Actor::RequestDetectionLevels(DetectionLevels& out, Actor* target, DETECTION_PRIORITY): out = {visual, sound} int16
// that `this` has of target (what GetDetected reads): OG 0xDAA6B0, AE 1.11.240 0xC97190 (same
// shape: process at +768, out written as one dword).
inline constexpr REL::ID ActorRequestDetectionLevels{ 1368522, 2230193, 2230193 };
// Actor::StartCombat(Actor* target, ...): OG 0xDFED60, AE 1.11.240 0xCCFD30.
inline constexpr REL::ID ActorStartCombat{ 765218, 2231078, 2231078 };
// VATSMenuPrivate::IsValidVATSTarget(const ActorHandle&, bool): the per-actor gate of the VATS target scan (dead, ghost,
// fading, hostile-only when the bool is set, ...); the TESObjectREFR overload delegates to it for actors. OG 0xBD4740, AE 1.11.240 0xB16220 (same body; reached from the AE UpdateTargets 0xB1B910 through the REFR overload 0xB16380).
inline constexpr REL::ID VATSIsValidTargetActor{ 391948, 2224729, 2224729 };
// ---- Fusion:JIP world (src/JIPWorld.cpp) ----
// PlayerCharacter::FastTravel(TESObjectREFR* marker, PLAYER_TARGET_LOC&): 1.10.163 0xE9CA70, AE 1.11.240
// 0xD58330.
inline constexpr REL::ID PlayerFastTravel{ 746423, 2232917, 2232917 };
// ThirdPersonState::HandleCameraCollision(NiAVObject* targetBone): 1.10.163 0x1253A80, AE 1.11.240
// 0x102F6A0 (the call at the same spot of the AE UpdateTranslation 0x102E8A0; same body: 40/60 power-armor casts,
// the 30-unit clamp, uiID 7).
inline constexpr REL::ID ThirdPersonHandleCameraCollision{ 1324230, 2248477, 2248477 };
// TESHavokUtilities::FindBodyIdRef(const hknpBSWorld*, hknpBodyId) -> TESObjectREFR*: 1.10.163 0x63BAF0, AE 1.11.240
// 0x6AD2F0.
inline constexpr REL::ID FindBodyIdRef{ 881781, 2208693, 2208693 };
// ---- Fusion:JIP / NVSE / JohnnyGuitar systems (src/*LaneD.cpp) ----
// The ViewCaster instance and ViewCasterBase::QActivatePickRef(this, ObjectRefHandle* out), the pick that
// ActivateHandler::HandleEvent reads first.
inline constexpr REL::ID ViewCasterSingleton{ 1261078, 2690449, 4797738 };
inline constexpr REL::ID QActivatePickRef{ 345895, 2219544, 2219544 };
// HUDMarkerUtils::GetHostileEnemyMaxDistance(): the range the HUD compass shows enemies within (FusionHUD GameIDs.h).
inline constexpr REL::ID HostileEnemyMaxDistance{ 1475119, 2220612, 2220612 };
// HitData::SetTargetedLimb(HitData*, Projectile*): picks the hit limb and stores CombatFormulas::CalcTargetedLimbDamage
// in HitData::targetedLimbDamage; that calc's only caller on both runtimes. OG 1.10.163 0xFC0980 (call to
// CalcTargetedLimbDamage AL 1530751 at 0xFC116F), AE 1.11.240 0xE393C0.
inline constexpr REL::ID HitDataSetTargetedLimb{ 1035766, 2236863, 2236863 };
// ---- end more ----
// ---- Fusion:JIP / NVSE / JohnnyGuitar render, sound, weather (src/JIPRender.cpp) ----
// MuzzleFlash::AttachLight(this): OG 0xFC7950, AE 0xE3FC60.
inline constexpr REL::ID MuzzleFlashAttachLight{ 1163239, 2236920, 2236920 };
// BSSoundCategoryHandle::SetVolume(handle{BSISoundCategory*}, float), what SoundCategory.SetVolume calls: OG 0x1AEE320, AE 0x1643F00.
inline constexpr REL::ID SoundCategoryHandleSetVolume{ 826593, 2267420, 2267420 };
// BSShaderManager::fWindAngle (float, radians), written by Sky::UpdateWind after Sky::fWindAngle: OG 0x6721AD4 (the
// store in OG UpdateWind 0x650190), AE 0x3E5DE3C (the store in AE UpdateWind 0x6BE170).
inline constexpr REL::ID ShaderWindAngle{ 1004883, 2712459, 2712459 };
// BSMusicManager's current BSIMusicType* (anonymous pCurrent): OG 0x6593C70 (BSMusicManager::QCurrentMusic),
// AE 0x3DD99F0 (zeroed by AE BSMusicManager::KillSDM 0x1DEED80, as on OG).
inline constexpr REL::ID MusicCurrent{ 412364, 2710694, 2710694 };
// TESImageSpaceModifier::bAllowGetHit (bool) read by GetGetHit, the player get-hit IMOD: OG 0x36E95E9 (OG GetGetHit
// 0x516CC0), AE 0x2EE3F71 (AE GetGetHit 0xCDAE80).
inline constexpr REL::ID AllowGetHitImod{ 434554, 2661741, 2661741 };
// ---- end render ----
// ---- Fusion:JIP NIF edits (src/JIPNif.cpp) ----
// BipedAnim::LoadBipedParts(void): (re)loads and attaches every equipped part of one biped (the player has a first-
// and a third-person one); called by TESObjectREFR::LoadObjectArray (3D load, equip/unequip) and
// TESNPC::ReplaceRefModel. OG 1.10.163 0x1BECB0, AE 1.11.240 0x359BA0.
inline constexpr REL::ID BipedAnimLoadBipedParts{ 1115125, 2194348, 2194348 };
// BipedAnim::AttachBipedWeapon(const BGSObjectInstanceT<TESObjectWEAP>&, BGSEquipIndex): attaches a weapon model,
// called twice (both bipeds) by TESObjectREFR::AttachWeapon. OG 0x1C0040, AE 1.11.240 0x35AE40.
inline constexpr REL::ID BipedAnimAttachBipedWeapon{ 788361, 2194353, 2194353 };
// NiNode::NiNode(uint numChildren): OG 0x1B98920, AE 1.11.240 0x16BE500. CommonLib's inline constructor needs
// NiNode::ChildrenVTable, which it has for OG only.
inline constexpr REL::ID NiNodeCtor{ 20633, 2269948, 2269948 };
// BSDismember::AttachSkinPart(BSGeometry*, NiNode* skeleton): clones the shape's BSSkin::Instance, binds every bone
// by name in the skeleton (BSFlattenedBoneTree::GetBoneByName), sets the skeleton as the skin root and attaches the
// shape to it, as an equipped armor part is bound. OG 1.10.163 0x2B1C20. AE 1.11.240
// 0x409F10: identified as the only AE function of that shape among BSGeometry::SetSkinInstance's
// callers (reads the shape's skin at +0x140, BSSkin::Instance clone, SetSkinInstance, bone-lambda walk, skin root
// at +0x48, skeleton vfunc 0x3A AttachChild(shape, true)), beside AL 2196673 = the NiNode overload (OG 0x2B1EF0).
inline constexpr REL::ID BSDismemberAttachSkinPart{ 275531, 2196672, 2196672 };
// ---- Fusion:JIP radio (src/JIPRadio.cpp) ----
// The RADR table BSTHashMap<form id, TESObjectACTIDefs::RadioReceiverData*> that TESObjectACTI::LoadActivatorData fills
// (ACTI and TACT) and TESObjectACTI::QReceiverData reads; these ids are its +8, the address LoadActivatorData passes to
// SetAt. OG 0x36E3E10 (table 0x36E3E08: capacity +0C 0x36E3E14, sentinel +18, entries +28 0x36E3E30, OG QReceiverData
// 0x3293B0), AE 0x2EE12F8 (capacity 0x2EE12FC, entries 0x2EE1318 in AE QReceiverData 0x45BD30).
inline constexpr REL::ID ActivatorReceiverDataPlus8{ 624555, 2661661, 2661661 };
// TESObjectREFR::SetReceiverFrequency(float), what ObjectReference.SetRadioFrequency calls; retunes through
// RadioManager::SetReceiverFrequency only when the frequency differs from the ref's current one. OG 0x47D9F0, AE 0x5609B0 (the QReceiverData caller between SetReceiverActive and SetReceiverVolume, same body).
inline constexpr REL::ID TESObjectREFRSetReceiverFrequency{ 1118615, 2202593, 2202593 };
// ---- end radio ----
// ---- Armor, weapon and actor natives (src/*Titans.cpp) ----
// Actor::GetRunSpeed() const -> float: OG 1.10.163 0xD97AD0, AE 1.11.240 0xC82C80.
inline constexpr REL::ID ActorGetRunSpeed{ 640308, 2230018, 2230018 };
// Actor::GetWalkSpeed() const -> float: OG 1.10.163 0xD97B30, AE 1.11.240 0xC82CF0 (AL 2230019,
// the id after GetRunSpeed's as in OG). Fusion:Geck.GetWalkSpeed.
inline constexpr REL::ID ActorGetWalkSpeed{ 108143, 2230019, 2230019 };
// ShakeCamera(float strength, NiPoint3* pos, float, float): OG 0x82DBE0, AE 0x827370 (called
// by the AE CheckInit3D, CameraShakeFunction and CameraShakeHandler as on OG).
inline constexpr REL::ID ShakeCamera{ 758209, 2214730, 2214730 };
// ---- end more ----
// ---- JIP ToggleNoGunWobble (src/JIPGunWobble.cpp) ----
// AimModel::CalculateFireVecs(float aimX, float aimY, float coneMult, BSScrapArray<NiPoint2>&): draws the random fire
// cone; radius = lerp(GetFireConeRadiusExtents) * coneMult. OG 0x8424E0, AE 1.11.240 0x836540 (its only caller is Fire's call at +0x64B; same 10-try sampler, pi/4 constant and AimModel+0x90 read).
// Not inlined on AE: checked on 1.11.221 (0x836230) and 1.11.240.
inline constexpr REL::ID AimModelCalculateFireVecs{ 251609, 2214971, 2214971 };
// ---- end more ----
// ---- Fusion:JIP forms (src/JIPForms.cpp) ----
// bool TESObjectREFR::IsActivationBlocked(): ExtraFlags bit 1 (BlockActivation) or the ActivationBlocked keyword; read by
// TESObjectREFR::ActivateRef, PlayerCharacter::ActivateReference and PlayerCharacter::Update. 1.10.163 0x40C6D0, AE 1.11.240 0x514430.
inline constexpr REL::ID TESObjectREFRIsActivationBlocked{ 407609, 2201146, 2201146 };
// void Sky::SetCurrentClimate(TESClimate*, bool force), what PlayerCharacter::SetParentCell calls on a worldspace change
// (a new climate resets the weather): 1.10.163 0x6514A0, AE 1.11.240 0x6BF580.
inline constexpr REL::ID SkySetCurrentClimate{ 434824, 2208856, 2208856 };
// ---- end Fusion:JIP forms ----
// ---- Fusion:Skyrim carts (src/SkyrimCart.cpp) ----
// bhkCharacterController::SetCollisionGroup(uint), what Actor::InitHavok calls: 1.10.163 0x1D98E10, AE
// 1.11.240 0x18955E0 (same body).
inline constexpr REL::ID CharacterControllerSetCollisionGroup{ 801609, 2278192, 2278192 };
// TESObjectREFR::UpdateParentCell(), files a reference in the cell its location is in: 1.10.163 0x40F470,
// AE 1.11.240 0x5174B0 (same body).
inline constexpr REL::ID TESObjectREFRUpdateParentCell{ 1080481, 2201170, 2201170 };
// ---- end Fusion:Skyrim carts ----
// ---- Fusion:GameMode (src/GameModeClock.cpp) ----
// GameVM::UpdateTime, run once per frame.
inline constexpr REL::ID UpdateVMTime{ 1304916, 2251301, 2251301 };
// ---- end Fusion:GameMode ----
}
