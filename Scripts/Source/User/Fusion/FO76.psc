Scriptname Fusion:FO76 Native Hidden
{Fallout 76 Papyrus functions for Fallout 4 (FusionPapyrus.dll).
Every function keeps its Fallout 76 name, parameter order and return value. A Fallout 76 member function
(Actor.X, ObjectReference.X, ...) becomes a global here that takes the object first (akSelf). Fallout 76
types Fallout 4 lacks: Player -> Actor, QuestInstance -> Quest, SceneInstance -> Scene; Region, Challenge,
PerkCard, CurveTable, QuickPlayContext, WaveEncounterType and Material -> Form.
Native functions need FusionPapyrus.dll; the rest are plain Papyrus. Functions Fallout 4 cannot express
are declared so scripts compile, and return a neutral value (False, 0, None).}

; ---------------------------------------------------------------------------------------------------------
; ActiveMagicEffect
; ---------------------------------------------------------------------------------------------------------

Float Function GetDuration(Var akSelf) Native Global
{Duration in seconds of an ActiveMagicEffect or an ImageSpaceModifier.}

Float Function GetElapsedTime(ActiveMagicEffect akSelf) Native Global
{Seconds this effect has been running.}

Float Function GetMagnitude(ActiveMagicEffect akSelf) Native Global
{Current magnitude of this effect.}

Form Function GetSpell(ActiveMagicEffect akSelf) Native Global
{The spell, potion, enchantment or ingredient that applied this effect.}

; ---------------------------------------------------------------------------------------------------------
; Actor
; ---------------------------------------------------------------------------------------------------------

Function CollectPowerArmor(Actor akSelf, ObjectReference akPowerArmor) Native Global
{Picks a placed power armor frame up as a carried chassis item; needs B21 Power Armor, player only. Does nothing without it.}

Function Dismember(Actor akSelf, String asBodyPart, Bool abForceExplode, Bool abForceDismember, Bool abForceBloodyMess, Explosion akBloodyMessOverrideExplosion) Global
{FO4 Dismember; the bloody-mess override explosion is ignored.}
    akSelf.Dismember(asBodyPart, abForceExplode, abForceDismember, abForceBloodyMess)
EndFunction

Bool Function DispelPotion(Actor akSelf, Potion akPotion) Native Global
{Dispels every active effect this potion applied; True when one was dispelled.}

Function EquipDisguise(Actor akSelf, Form akItem) Global
{Equips the disguise item (FO4 has no separate disguise slot logic).}
    akSelf.EquipItem(akItem, False, True)
EndFunction

Function ExitPowerArmor(Actor akSelf) Global
{Makes the actor leave its power armor (FO4: SwitchToPowerArmor(None)).}
    akSelf.SwitchToPowerArmor(None)
EndFunction

Actor Function FindRandomCombatTarget(Actor akSelf, Float afRange) Native Global
{A random living loaded actor within afRange (same cell or worldspace) that is hostile to the actor, or None.}

Bool Function GetCanBeResuscitated(Actor akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

ObjectReference Function GetCurrentUsedFurniture(Actor akSelf) Native Global
{The furniture reference this actor occupies, or None.}

Form Function GetEWSCurveTable(Actor akSelf) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Int Function GetSex(Actor akSelf) Global
{Sex of the actor's leveled base: 0 male, 1 female, -1 none.}
    ActorBase base = akSelf.GetLeveledActorBase()
    If base
        Return base.GetSex()
    EndIf
    Return -1
EndFunction

Bool Function HasActiveMagicEffect(Actor akSelf, Magiceffect akEffect) Global
{True when an active effect of this MagicEffect is on the actor (FO4 HasMagicEffect).}
    Return akSelf.HasMagicEffect(akEffect)
EndFunction

Bool Function IsEngagedInPvPWithAnyPlayer(Actor akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsEngagedInPvPWithPlayer(Actor akSelf, Actor akTargetPlayer) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsInAir(Actor akSelf) Native Global
{True while the actor's character controller is jumping or in the air.}

Bool Function IsInvulnerable(Actor akSelf) Global
{Per-reference invulnerability, emulated with FO4's ghost flag (ghosts take no damage).}
    Return akSelf.IsGhost()
EndFunction

Bool Function IsPlayersLastRiddenHorse(Actor akSelf, Actor akPlayer) Global
{FO4 IsPlayersLastRiddenHorse; the player parameter is ignored (one player).}
    Return akSelf.IsPlayersLastRiddenHorse()
EndFunction

Bool Function RepairEquippedArmorCondition(Actor akSelf, Int aiBipedObject, Float afPercent) Native Global
{Repairs the equipped armor covering biped slot aiBipedObject by afPercent (fraction of maximum); needs B21 CND, False without it.}

Bool Function RepairEquippedWeaponCondition(Actor akSelf, Int aiEquipIndex, Float afPercent) Native Global
{Repairs the equipped weapon by afPercent (fraction of maximum); needs B21 CND, False without it.}

Function RestoreDefaultOutfit(Actor akSelf, Bool abSleepOutfit) Global
{Puts the base actor's default (or sleep) outfit back on with FO4 SetOutfit.}
    Outfit restored = GetOutfit(akSelf)
    If abSleepOutfit
        restored = InternalGetSleepOutfit(akSelf)
    EndIf
    If restored
        akSelf.SetOutfit(restored, abSleepOutfit)
    EndIf
EndFunction

Function SetBloodImpactMaterial(Actor akSelf, Form akMaterial) Native Global
{Per-actor blood/impact material override (None clears it). Not saved: scripts set it again after a load.}

Function SetGhostedToTeammates(Form akSelf, Bool abIsGhostedToTeammates) Global
{Not available in Fallout 4. Does nothing. Takes an Actor or an ActorBase.}
EndFunction

Function SetInvulnerable(Actor akSelf, Bool abInvulnerable) Global
{Per-reference invulnerability, emulated with FO4's ghost flag (ghosts take no damage).}
    akSelf.SetGhost(abInvulnerable)
EndFunction

Function SetPlayerTeammate(Actor akSelf, Actor akPlayer, Bool abCanDoFavor, Bool abGivePlayerXP) Global
{Makes the actor the player's teammate when akPlayer is set; None ends it.}
    akSelf.SetPlayerTeammate(akPlayer != None, abCanDoFavor, abGivePlayerXP)
EndFunction

Bool Function SetWantSprinting(Actor akSelf, Bool abWantSprint) Global
{Sets the actor's WantSprint animation variable; returns True.}
    akSelf.SetAnimationVariableBool("WantSprint", abWantSprint)
    Return True
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ActorValue
; ---------------------------------------------------------------------------------------------------------

Keyword Function GetPairedKeyword(ActorValue akSelf) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Cell
; ---------------------------------------------------------------------------------------------------------

Int[] Function GetWorldXY(Cell akSelf) Native Global
{Exterior grid coordinates [X, Y] of the cell; None for interiors.}

Bool Function IsExpedition(Cell akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsExpeditionMission(Cell akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsInstanceable(Cell akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsInstanced(Cell akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsInstancedDerived(Cell akSelf, Cell aTargetCell) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsInterior(Cell akSelf, Bool abIncludeVisualExteriors) Global
{FO4 IsInterior; abIncludeVisualExteriors is ignored.}
    Return akSelf.IsInterior()
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ConstructibleObject
; ---------------------------------------------------------------------------------------------------------

Form Function GetCreatedObject(ConstructibleObject akSelf) Native Global
{The object a recipe creates.}

; ---------------------------------------------------------------------------------------------------------
; CurveTable
; ---------------------------------------------------------------------------------------------------------

Float Function GetValueAt(Form akSelf, Float afInput) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Bool Function HasValueAt(Form akSelf, Float afInput) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Debug
; ---------------------------------------------------------------------------------------------------------

Function AutoTestComplete(Bool abSuccess) Global
{Logs the result with Debug.Trace.}
    Debug.Trace("[AutoTest] complete, success=" + abSuccess)
EndFunction

Function AutoTestDebugLog(String asMessage) Global
{Logs with Debug.Trace.}
    Debug.Trace("[AutoTest] " + asMessage)
EndFunction

Function AutoTestExpectEqBool(Bool expected, Bool actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected != actual.}
    If expected != actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": expected " + expected + ", got " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectEqFloat(Float expected, Float actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected != actual.}
    If expected != actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": expected " + expected + ", got " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectEqInt(Int expected, Int actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected != actual.}
    If expected != actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": expected " + expected + ", got " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectEqObject(ScriptObject expected, ScriptObject actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected != actual.}
    If expected != actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": expected " + expected + ", got " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectEqString(String expected, String actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected != actual.}
    If expected != actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": expected " + expected + ", got " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectFalse(Bool condition, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when condition is True.}
    If condition
        Debug.Trace("[AutoTest] FAILED " + asMessage, 2)
    EndIf
EndFunction

Function AutoTestExpectGreaterEqFloat(Float expected, Float actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual >= expected.}
    If !(actual >= expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not >= " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectGreaterEqInt(Int expected, Int actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual >= expected.}
    If !(actual >= expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not >= " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectGreaterFloat(Float expected, Float actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual > expected.}
    If !(actual > expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not > " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectGreaterInt(Int expected, Int actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual > expected.}
    If !(actual > expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not > " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectLessEqFloat(Float expected, Float actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual <= expected.}
    If !(actual <= expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not <= " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectLessEqInt(Int expected, Int actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual <= expected.}
    If !(actual <= expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not <= " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectLessFloat(Float expected, Float actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual < expected.}
    If !(actual < expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not < " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectLessInt(Int expected, Int actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) unless actual < expected.}
    If !(actual < expected)
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": " + actual + " not < " + expected, 2)
    EndIf
EndFunction

Function AutoTestExpectNotEqBool(Bool expected, Bool actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected == actual.}
    If expected == actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": both " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectNotEqFloat(Float expected, Float actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected == actual.}
    If expected == actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": both " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectNotEqInt(Int expected, Int actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected == actual.}
    If expected == actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": both " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectNotEqObject(ScriptObject expected, ScriptObject actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected == actual.}
    If expected == actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": both " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectNotEqString(String expected, String actual, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when expected == actual.}
    If expected == actual
        Debug.Trace("[AutoTest] FAILED " + asMessage + ": both " + actual, 2)
    EndIf
EndFunction

Function AutoTestExpectTrue(Bool condition, String asMessage) Global
{Automated-test assertion: traces a failure (severity 2) when condition is False.}
    If !condition
        Debug.Trace("[AutoTest] FAILED " + asMessage, 2)
    EndIf
EndFunction

Function AutoTestFaceTarget(Actor target) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function AutoTestFire() Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function AutoTestFireOnTarget(Actor target) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function AutoTestFireWeapon() Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Int Function AutoTestGetCurrentWeaponLevel() Native Global
{Level of the player's equipped weapon; needs B21 Item Levels, 0 without it.}

Int Function AutoTestGetExecutionDuration() Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int Function AutoTestGetExecutionIndex() Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Float Function AutoTestGetNormalizedHealth(Actor target) Global
{Current health as a fraction of maximum (GetValuePercentage(Health)).}
    Return target.GetValuePercentage(Game.GetHealthAV())
EndFunction

Float Function AutoTestGetNormalizedHealthMax(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Int Function AutoTestGetNormalizedLevel(Actor target) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Objectreference Function AutoTestGetSelectedRefr() Native Global
{The console-selected reference, or None.}

Function AutoTestLog(String asMessage) Global
{Logs with Debug.Trace.}
    Debug.Trace("[AutoTest] " + asMessage)
EndFunction

Function AutoTestLogToCSV(String asMessage) Global
{Logs with Debug.Trace (no CSV file).}
    Debug.Trace("[AutoTest] " + asMessage)
EndFunction

Function AutoTestLootContainer(Objectreference container) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Float Function AutoTestRandRangeFloat(Float min, Float max) Global
{Random Float in [min, max] (Utility.RandomFloat).}
    Return Utility.RandomFloat(min, max)
EndFunction

Int Function AutoTestRandRangeInt(Int min, Int max) Global
{Random Int in [min, max] (Utility.RandomInt).}
    Return Utility.RandomInt(min, max)
EndFunction

String[] Function AutoTestReadFile(String filename) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Bool Function BabylonBotShouldLoot() Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function BabylonBotShouldMove() Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function BabylonBotShouldShoot() Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Float Function CenterOnWorldAndWait(String worldName, Int x, Int y) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Function DumpAliasData(Quest akQuest) Global
{FO4 DumpAliasData on the quest.}
    Debug.DumpAliasData(akQuest)
EndFunction

Function ExecuteBatchedServerConsoleCommands() Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function ExecuteLocalConsole(String asCommand) Native Global
{Runs a console command line the way the console does (temporary SCPT, CompileAndRun) on the console-selected reference.}

Function ExecuteServerConsole(String asCommand) Global
{Single player: the same as ExecuteLocalConsole.}
    ExecuteLocalConsole(asCommand)
EndFunction

Int[] Function GetInstanceLevelOfPlayerWeapons(Actor target) Native Global
{Level of each weapon instance in the target's inventory; needs B21 Item Levels, empty without it.}

Objectreference Function GetMapMarkerByIndex(Int index) Native Global
{The map marker at this index of the player's current worldspace list (see GetNumMapMarkers), or None.}

Float Function GetNormalizedCryoResistance(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float Function GetNormalizedDamageResistance(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float Function GetNormalizedEnergyResistance(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float Function GetNormalizedFireResistance(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float Function GetNormalizedPoisonResistance(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float Function GetNormalizedRadiationResistance(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float Function GetNormalizedUnarmedDamage(Actor target) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float[] Function GetNormalizedWeaponsDamageForActor(Actor target) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Int Function GetNumMapMarkers() Native Global
{Number of map markers in the player's current worldspace.}

Weapon[] Function GetWeaponsInActorInventory(Actor target) Global
{One entry per weapon base form in the target's inventory (at most 128); None when it has none.}
    Form[] forms = InternalWeaponForms(target)
    If forms.Length == 0
        Return None
    EndIf
    Weapon[] weapons = new Weapon[forms.Length]
    Int i = 0
    While i < forms.Length
        weapons[i] = forms[i] as Weapon
        i += 1
    EndWhile
    Return weapons
EndFunction

Function PlayerGoTo(String asStrKey) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Bool Function QuestGetCompleted(Int instanceId) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function QuestGetFailed(Int instanceId) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Int[] Function QuestGetInstanceIDs(String questName) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Int Function QuestGetStage(Int instanceId) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int Function QuestRequestAlias(Int instanceId, String aliasName, Int colIndex) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Function QueueBatchedServerConsoleCommand(String command) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function TestAllCells(Int aiCmdID, Int aiMode, Int aiCurrentSet, Int aiTotalSets, String asCellFileName) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function Trace(String asTextToPrint, Int aiSeverity, String asDejaChannel) Global
{FO4 Debug.Trace; the Deja channel is dropped.}
    Debug.Trace(asTextToPrint, aiSeverity)
EndFunction

Function TraceFunction(String asTextToPrint, Int aiSeverity, String asDejaChannel) Global
{FO4 Debug.TraceFunction; the Deja channel is dropped.}
    Debug.TraceFunction(asTextToPrint, aiSeverity)
EndFunction

Function TraceStack(String asTextToPrint, Int aiSeverity, String asDejaChannel) Global
{FO4 Debug.TraceStack; the Deja channel is dropped.}
    Debug.TraceStack(asTextToPrint, aiSeverity)
EndFunction

Function TraceTransaction(String asTextToPrint, Int aiSeverity, String asDejaChannel) Global
{Logs with Debug.Trace; the channel is ignored.}
    Debug.Trace(asTextToPrint, aiSeverity)
EndFunction

Bool Function TraceUser(String asUserLog, String asTextToPrint, Int aiSeverity, String asDejaChannel) Global
{FO4 Debug.TraceUser; the Deja channel is dropped.}
    Return Debug.TraceUser(asUserLog, asTextToPrint, aiSeverity)
EndFunction

Function WorkshopBuildBlueprintRef(Int aiIndex) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function WorkshopExit() Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function WorkshopPlaceBlueprintRef(Int aiIndex) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Faction
; ---------------------------------------------------------------------------------------------------------

Quest Function GetOwningQuestInstance(Faction akSelf) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Bool Function IsInstancedFaction(Faction akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Form
; ---------------------------------------------------------------------------------------------------------

Float Function GetFormWeight(Form akSelf) Native Global
{The form's weight (TESWeightForm), 0.0 for forms without one.}

Quest[] Function GetReservingQuests(Form akSelf) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Bool Function IsReserved(Form akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

; ---------------------------------------------------------------------------------------------------------
; FormList
; ---------------------------------------------------------------------------------------------------------

Form[] Function GetArray(FormList akSelf) Global
{Every entry of the list, in order (GetAt over GetSize; Papyrus arrays hold at most 128).}
    Int count = akSelf.GetSize()
    If count > 128
        count = 128
    EndIf
    Form[] result = new Form[count]
    Int i = 0
    While i < count
        result[i] = akSelf.GetAt(i)
        i += 1
    EndWhile
    Return result
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Furniture
; ---------------------------------------------------------------------------------------------------------

Int Function GetMarkerCount(Furniture akSelf) Native Global
{Number of furniture markers on the base form.}

Bool Function IsMarkerEnabled(Furniture akSelf, Int aMarker) Native Global
{True when the furniture enables marker aMarker (FURN marker flags, bits 0-23).}

; ---------------------------------------------------------------------------------------------------------
; Game
; ---------------------------------------------------------------------------------------------------------

Function AddNuclearWeatherNukeTransition(String aNukeRampTexture) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function AddNuclearWinterWeatherTransition(Float aStormLevel, Weather aWeather, String aStormRampTexture) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function FinalizeSettingStormFXData() Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Actor Function FindClosestActor(Float afX, Float afY, Float afZ, Float afRadius, Actor aExclude, Objectreference aRefrSpace) Native Global
{Closest loaded actor to the point within the radius, skipping aExclude; with aRefrSpace only actors in the same interior cell or worldspace as it.}

Actor Function FindRandomActor(Float afX, Float afY, Float afZ, Float afRadius, Actor aExclude, Objectreference aRefrSpace) Native Global
{Random loaded actor within the radius of the point, skipping aExclude; with aRefrSpace only actors in the same interior cell or worldspace as it.}

Function ForceDisableSSRDirLight(Bool abDisableSSR, Bool abDisableDirLight) Global
{FO4 ForceDisableSSRGodraysDirLight with god rays left on.}
    Game.ForceDisableSSRGodraysDirLight(abDisableSSR, False, abDisableDirLight)
EndFunction

Location[] Function GetAllLocations() Native Global
{Every Location form loaded (TESDataHandler). Papyrus arrays above 128 entries are allowed for native returns.}

Float Function GetDataFloat(String asFilename, String asKey, Int aIndex) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Float[] Function GetDataFloats(String asFilename, String asKey) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Int Function GetDataInt(String asFilename, String asKey, Int aIndex) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int[] Function GetDataInts(String asFilename, String asKey) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

String Function GetDataString(String asFilename, String asKey, Int aIndex) Global
{Not available in Fallout 4. Returns "".}
    Return ""
EndFunction

String[] Function GetDataStrings(String asFilename, String asKey) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Form Function GetFormByEditorID(String editorId) Native Global
{The form with this editor ID. FO4 keeps editor IDs at runtime only for some form types (quests, globals, keywords, ...); others return None.}

Bool Function GetGameSettingBool(String asGameSetting) Native Global
{Value of a bool game setting (b-prefixed), False when absent.}

Int Function GetGameSettingUInt(String asGameSetting) Native Global
{Value of an unsigned game setting (u-prefixed), 0 when absent.}

Int Function GetGameWorldType() Global
{Always 0 in Fallout 4: the main world.}
    Return 0
EndFunction

Actor Function GetLocalPlayer() Global
{The player (Game.GetPlayer).}
    Return Game.GetPlayer()
EndFunction

Location[] Function GetMatchingLocations(Location ParentLocation, Keyword[] WantedKeywords, Keyword[] UnwantedKeywords, Locationreftype[] WantedRefTypes, Locationreftype[] UnwantedRefTypes, Bool MustFindAllWantedKeywords, Bool MustNotFindAnyUnwantedKeywords, Bool MustFindAllWantedRefTypes, Bool MustNotFindAnyUnwantedRefTypes, Int LimitOfLocationsToReturn) Global
{Locations under ParentLocation (or all when None) filtered by keywords and location ref types, at most LimitOfLocationsToReturn (0 = no limit, max 128). A ref type matches when the location has any alive or dead ref of it.}
    Location[] all = GetAllLocations()
    Location[] result = new Location[0]
    Int i = 0
    While i < all.Length && result.Length < 128 && (LimitOfLocationsToReturn <= 0 || result.Length < LimitOfLocationsToReturn)
        Location loc = all[i]
        If (ParentLocation == None || loc.IsChild(ParentLocation)) && InternalMatchesKeywords(loc, WantedKeywords, MustFindAllWantedKeywords, True) && InternalMatchesKeywords(loc, UnwantedKeywords, MustNotFindAnyUnwantedKeywords, False) && InternalMatchesRefTypes(loc, WantedRefTypes, MustFindAllWantedRefTypes, True) && InternalMatchesRefTypes(loc, UnwantedRefTypes, MustNotFindAnyUnwantedRefTypes, False)
            result.Add(loc)
        EndIf
        i += 1
    EndWhile
    Return result
EndFunction

Function LoadNuclearWinterTextureMaps(String[] aPaths) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function RegisterQPMap(String asMapTexturePath, Objectreference akRootObject) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetInChargen(Bool abInChargen) Global
{FO4 SetInChargen: in chargen saving and waiting are disabled.}
    Game.SetInChargen(abInChargen, abInChargen, False)
EndFunction

Function SetMapSpecificStormWallData(Float aStormWallHeight, Float aStormWallUVWidthMultiplier) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetNumStormFXData(Int aiNumEffects) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataDistancesAndPlacementModes(Float[] aMinDistancesA, Float[] aMaxDistancesA, Int[] aSpawningPlacementModesA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataEvenPlacementOffsets(Float[] aEvenOrbitOffsetsA, Float[] aEvenRandomOffsetsA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataFadeInOutDistances(Float[] aFadeInDistancesA, Float[] aFadeOutDistancesA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataFireVertexAnim(Bool[] abVertexAnim, Float[] aWaveFreq, Float[] aWaveAmp, Float[] aShimmerFreq, Float[] aShimmerAmp, Float[] aGustFreq, Float[] aGustAmp, Float[] aOffsetScaleMin, Float[] aOffsetScaleMax, Float[] aOffsetTranslateMin, Float[] aOffsetTranslateMax) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataHeightOffsetsAndAppModes(Float[] aMinHeightOffsetsA, Float[] aMaxHeightOffsetsA, Int[] aHeightOffsetApplicationModesA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataPreStormWallAlpha(Bool[] abPreStormWallAlpha) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataRotationAnglesAndAppModes(Float[] aMinRotationAnglesA, Float[] aMaxRotationAnglesA, Float[] aFixedHeadings, Int[] aRotationApplicationModesA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataScalesAndAppModes(Float[] aMinScalesA, Float[] aMaxScalesA, Int[] aScalingApplicationModesA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataSkyEffect(Bool[] abSkyEffect) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataSpawnMultipliers(Float[] aSpawnMultipliersA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXDataVisualEffects(Visualeffect[] aParticleEffectsA, Bool[] aInitiallyCulledA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormFXNumInstancesAndModes(Int[] aNumInstancesA, Int[] aInstanceModesA) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; InputEnableLayer
; ---------------------------------------------------------------------------------------------------------

InputEnableLayer Function Create(Actor player) Global
{FO4 InputEnableLayer.Create; the player parameter is ignored (one player).}
    Return InputEnableLayer.Create()
EndFunction

; ---------------------------------------------------------------------------------------------------------
; LeveledItem
; ---------------------------------------------------------------------------------------------------------

Bool Function HasForm(LeveledItem akSelf, Form apForm) Native Global
{True when the form is a direct entry of the leveled list (base or script-added entries; nested lists are not searched).}

; ---------------------------------------------------------------------------------------------------------
; Location
; ---------------------------------------------------------------------------------------------------------

Function AddKeyword(Location akSelf, Keyword akKeyword) Native Global
{Adds a keyword to the Location form (BGSKeywordForm). Runtime only: not written to the save.}

Int Function CountActors(Location akSelf, Keyword apRequiredLinkedRefKeyword, Keyword apExcludeLinkedRefKeyword) Native Global
{Number of loaded actors in this location or its children, filtered by having / not having a linked ref with the keywords.}

Actor[] Function GetActors(Location akSelf, Keyword apRequiredLinkedRefKeyword, Keyword apExcludeLinkedRefKeyword) Native Global
{Loaded actors in this location or its children, filtered by having / not having a linked ref with the keywords.}

Actor[] Function GetActorsInInstancedLocation(Location akSelf, Quest akQuestInstance, Keyword apRequiredLinkedRefKeyword, Keyword apExcludeLinkedRefKeyword) Global
{FO4 locations are not instanced, so this is GetActors (the quest instance is ignored).}
    Return GetActors(akSelf, apRequiredLinkedRefKeyword, apExcludeLinkedRefKeyword)
EndFunction

Actor[] Function GetAllPlayersInInstancedLocation(Location akSelf, Quest akQuestInstance) Global
{The player when inside this location (FO4 locations are not instanced).}
    Actor[] result = new Actor[0]
    Actor player = Game.GetPlayer()
    If player.IsInLocation(akSelf)
        result.Add(player)
    EndIf
    Return result
EndFunction

Location[] Function GetParentLocations(Location akSelf, Keyword akKeyword) Native Global
{This location's ancestors, nearest first, keeping those with akKeyword (all when None).}

Function RemoveKeyword(Location akSelf, Keyword akKeyword) Native Global
{Removes a keyword from the Location form (BGSKeywordForm). Runtime only: not written to the save.}

; ---------------------------------------------------------------------------------------------------------
; Message
; ---------------------------------------------------------------------------------------------------------

Function ClearHelpMessages(Actor[] akReceivingPlayers) Global
{FO4 ClearHelpMessages; receiving players are ignored.}
    Message.ClearHelpMessages()
EndFunction

Function ResetHelpMessage(Actor[] akReceivingPlayers, String asEvent) Global
{FO4 ResetHelpMessage; receiving players are ignored.}
    Message.ResetHelpMessage(asEvent)
EndFunction

Function Show(Message akSelf, Actor[] receivingPlayers, Quest aQuestInstance, Float afArg1, Float afArg2, Float afArg3, Float afArg4, Float afArg5, Float afArg6, Float afArg7, Float afArg8, Float afArg9, Form[] akReplacementForms) Global
{FO4 Message.Show with the nine arguments; waits for a message box button. Receiving players, quest instance and replacement forms are ignored.}
    akSelf.Show(afArg1, afArg2, afArg3, afArg4, afArg5, afArg6, afArg7, afArg8, afArg9)
EndFunction

Function ShowAsAnnounceMessage(Message akSelf, Actor[] akReceivingPlayers) Global
{Shows the message as Message.Show does; receiving players are ignored.}
    akSelf.Show()
EndFunction

Function ShowAsHelpMessage(Message akSelf, Actor[] akReceivingPlayers, String asEvent, Int aiDurationSecs, Int aiIntervalSecs, Int aiMaxTimes, String asContext, Int aiPriority) Global
{FO4 ShowAsHelpMessage with the Int durations as seconds; receiving players are ignored.}
    akSelf.ShowAsHelpMessage(asEvent, aiDurationSecs as Float, aiIntervalSecs as Float, aiMaxTimes, asContext, aiPriority)
EndFunction

Function UnshowAsHelpMessage(Message akSelf, Actor[] akReceivingPlayers) Global
{FO4 UnshowAsHelpMessage; receiving players are ignored.}
    akSelf.UnshowAsHelpMessage()
EndFunction

; ---------------------------------------------------------------------------------------------------------
; MusicType
; ---------------------------------------------------------------------------------------------------------

Function RemoveImmediately(MusicType akSelf) Global
{FO4 MusicType.Remove (FO4 has no separate immediate removal).}
    akSelf.Remove()
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ObjectReference
; ---------------------------------------------------------------------------------------------------------

Function AddItem(ObjectReference akSelf, Form akItemToAdd, Int aiCount, Bool abSilent, Bool abInstancedForAll, Actor akPlayer, Int aiType) Global
{FO4 AddItem; the instanced, receiving-player and add-type arguments are ignored.}
    akSelf.AddItem(akItemToAdd, aiCount, abSilent)
EndFunction

Function AddMultipleTerminalTextReplacementDataForPlayer(ObjectReference akSelf, String[] asTokenLabels, Form[] akForms, Actor akPlayer) Global
{AddTextReplacementData for each label/form pair (one player, so the player parameter is ignored).}
    Int i = 0
    While i < asTokenLabels.Length && i < akForms.Length
        akSelf.AddTextReplacementData(asTokenLabels[i], akForms[i])
        i += 1
    EndWhile
EndFunction

Function AddMultipleTerminalTextReplacementValueForPlayer(ObjectReference akSelf, String[] asTokenLabels, Float[] aValue, Actor akPlayer) Global
{Single player: AddMultipleTextReplacementValue (akPlayer is ignored).}
    AddMultipleTextReplacementValue(akSelf, asTokenLabels, aValue)
EndFunction

Function AddMultipleTextReplacementData(ObjectReference akSelf, String[] asTokenLabels, Form[] akForms) Global
{AddTextReplacementData for each label/form pair.}
    Int i = 0
    While i < asTokenLabels.Length && i < akForms.Length
        akSelf.AddTextReplacementData(asTokenLabels[i], akForms[i])
        i += 1
    EndWhile
EndFunction

Function AddMultipleTextReplacementValue(ObjectReference akSelf, String[] asTokenLabels, Float[] aValues) Global
{AddTextReplacementValue for each label/value pair.}
    Int i = 0
    While i < asTokenLabels.Length && i < aValues.Length
        AddTextReplacementValue(akSelf, asTokenLabels[i], aValues[i])
        i += 1
    EndWhile
EndFunction

Function AddTerminalTextReplacementDataForPlayer(ObjectReference akSelf, String asTokenLabel, Form akForm, Actor akPlayer) Global
{AddTextReplacementData (one player, so the player parameter is ignored).}
    akSelf.AddTextReplacementData(asTokenLabel, akForm)
EndFunction

Function AddTerminalTextReplacementValueForPlayer(ObjectReference akSelf, String asTokenLabel, Float aValue, Actor akPlayer) Global
{Single player: AddTextReplacementValue (akPlayer is ignored).}
    AddTextReplacementValue(akSelf, asTokenLabel, aValue)
EndFunction

Function AddTextReplacementValue(ObjectReference akSelf, String asTokenLabel, Float aValue) Global
{Numeric text replacement: the label maps to a runtime GlobalVariable holding aValue, which <Token.Value=Label> (two decimals) and <Token.ValueInt=Label> print. Runtime globals are not saved, so the token is empty after a load until the script sets it again.}
    ; AddTextReplacementData creates the label's pair; the native then points it at the value's global.
    akSelf.AddTextReplacementData(asTokenLabel, Game.GetPlayer().GetActorBase())
    InternalSetTextReplacementValue(akSelf, asTokenLabel, aValue)
EndFunction

Int Function CountActorsLinkedToMe(ObjectReference akSelf, Keyword apLinkKeyword, Keyword apExcludeKeyword, Bool aIncludeDisabledRefs) Global
{FO4 CountActorsLinkedToMe; the include-disabled flag is ignored.}
    Return akSelf.CountActorsLinkedToMe(apLinkKeyword, apExcludeKeyword)
EndFunction

Int Function CountRefsLinkedToMe(ObjectReference akSelf, Keyword apLinkKeyword, Keyword apExcludeKeyword, Bool aIncludeDisabledRefs) Global
{FO4 CountRefsLinkedToMe; the include-disabled flag is ignored.}
    Return akSelf.CountRefsLinkedToMe(apLinkKeyword, apExcludeKeyword)
EndFunction

Function Equip(ObjectReference akSelf, Bool abPreventRemoval, Bool abSilent) Global
{Equips this inventory item on the actor holding it (FO4 GetContainer + EquipItem of its base form, which may pick another instance of the same base).}
    Actor owner = akSelf.GetContainer() as Actor
    If owner
        owner.EquipItem(akSelf.GetBaseObject(), abPreventRemoval, abSilent)
    EndIf
EndFunction

Objectreference[] Function FindAllReferencesWithKeyword(ObjectReference akSelf, Form akKeywordOrList, Float afRadius, Bool aMustHaveAll) Global
{FO4 FindAllReferencesWithKeyword; with aMustHaveAll and a FormList of keywords, keeps only references having every keyword.}
    ObjectReference[] refs = akSelf.FindAllReferencesWithKeyword(akKeywordOrList, afRadius)
    FormList keywords = akKeywordOrList as FormList
    If !aMustHaveAll || keywords == None
        Return refs
    EndIf
    ObjectReference[] result = new ObjectReference[0]
    Int i = 0
    While i < refs.Length
        If InternalHasAllKeywords(refs[i], keywords)
            result.Add(refs[i])
        EndIf
        i += 1
    EndWhile
    Return result
EndFunction

ObjectReference Function FindClosestReferenceOfAnyTypeInList(ObjectReference akSelf, Formlist arBaseObjects, Float afRadius) Global
{FO4 Game.FindClosestReferenceOfAnyTypeInListFromRef around this reference.}
    Return Game.FindClosestReferenceOfAnyTypeInListFromRef(arBaseObjects, akSelf, afRadius)
EndFunction

ObjectReference Function FindClosestReferenceOfType(ObjectReference akSelf, Form arBaseObject, Float afRadius) Global
{FO4 Game.FindClosestReferenceOfTypeFromRef around this reference.}
    Return Game.FindClosestReferenceOfTypeFromRef(arBaseObject, akSelf, afRadius)
EndFunction

ObjectReference Function FindClosestValidReferenceOfType(ObjectReference akSelf, Form arBaseObject, Float afRadius) Global
{Closest enabled, undeleted reference of the type around this reference (FO4 Game.FindAllReferencesOfType plus filtering).}
    ObjectReference[] refs = akSelf.FindAllReferencesOfType(arBaseObject, afRadius)
    ObjectReference best = None
    Float bestDistance = 0.0
    Int i = 0
    While i < refs.Length
        ObjectReference candidate = refs[i]
        If candidate != akSelf && candidate.IsEnabled() && !candidate.IsDeleted()
            Float distance = akSelf.GetDistance(candidate)
            If best == None || distance < bestDistance
                best = candidate
                bestDistance = distance
            EndIf
        EndIf
        i += 1
    EndWhile
    Return best
EndFunction

ObjectReference Function FindRandomReferenceOfAnyTypeInList(ObjectReference akSelf, Formlist arBaseObjects, Float afRadius) Global
{FO4 Game.FindRandomReferenceOfAnyTypeInListFromRef around this reference.}
    Return Game.FindRandomReferenceOfAnyTypeInListFromRef(arBaseObjects, akSelf, afRadius)
EndFunction

ObjectReference Function FindRandomReferenceOfType(ObjectReference akSelf, Form arBaseObject, Float afRadius) Global
{FO4 Game.FindRandomReferenceOfTypeFromRef around this reference.}
    Return Game.FindRandomReferenceOfTypeFromRef(arBaseObject, akSelf, afRadius)
EndFunction

ObjectReference Function FindRandomReferenceWithKeyword(ObjectReference akSelf, Form akKeywordOrList, Float afRadius, Bool aMustHaveAll) Global
{Random reference from FindAllReferencesWithKeyword; aMustHaveAll: a keyword list must match in full.}
    ObjectReference[] refs = FindAllReferencesWithKeyword(akSelf, akKeywordOrList, afRadius, aMustHaveAll)
    If refs.Length == 0
        Return None
    EndIf
    Return refs[Utility.RandomInt(0, refs.Length - 1)]
EndFunction

Function ForceActorDecay(ObjectReference akSelf) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function ForceSwapModelOnClient(ObjectReference akSelf, ObjectReference akRefrWithNewModel) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Objectreference[] Function GetActivateParents(ObjectReference akSelf) Native Global
{The references that activate this one (ExtraActivateRef parent list).}

Actor Function GetActorCause(ObjectReference akSelf) Native Global
{The actor recorded as the cause of this reference (a placed explosion, hazard or projectile), or None.}

Actor[] Function GetActorsLinkedToMe(ObjectReference akSelf, Keyword apLinkKeyword, Keyword apExcludeKeyword, Bool aIncludeDeletedRefs, Bool aIncludeDisabledRefs, Bool aIncludeDeadActors) Global
{FO4 GetActorsLinkedToMe, without dead actors unless aIncludeDeadActors; the deleted and disabled flags are ignored.}
    Actor[] actors = akSelf.GetActorsLinkedToMe(apLinkKeyword, apExcludeKeyword)
    If aIncludeDeadActors
        Return actors
    EndIf
    Actor[] result = new Actor[0]
    Int i = 0
    While i < actors.Length
        If !actors[i].IsDead()
            result.Add(actors[i])
        EndIf
        i += 1
    EndWhile
    Return result
EndFunction

Actor[] Function GetArrayOfDamagingActors(ObjectReference akSelf, Float afMinDamage, Bool abAsPercent) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Actor Function GetBuiltBy(ObjectReference akSelf) Global
{Single player: the player for references created in a workshop (created at run time and linked to a workshop), else None.}
    If akSelf.IsCreated() && GetWorkshop(akSelf)
        Return Game.GetPlayer()
    EndIf
    Return None
EndFunction

Int Function GetComponentCount(ObjectReference akSelf, Form akItem, Bool abIncludeStash) Global
{FO4 GetComponentCount; with abIncludeStash on the player, plus the stash box (B21 Stash).}
    Int count = akSelf.GetComponentCount(akItem)
    ObjectReference stash = InternalStash(akSelf, abIncludeStash)
    If stash
        count += stash.GetComponentCount(akItem)
    EndIf
    Return count
EndFunction

Scene Function GetCurrentScene(ObjectReference akSelf) Global
{FO4 GetCurrentScene.}
    Return akSelf.GetCurrentScene()
EndFunction

Float Function GetDestructibleHealthPercent(ObjectReference akSelf) Native Global
{Current destructible health over its maximum (0.0-1.0; ExtraObjectHealth / BGSDestructibleObjectForm health): 1.0 until first damaged, 0.0 for references without destruction data.}

Location Function GetEncounterZone(ObjectReference akSelf) Global
{The reference's current location.}
    Return akSelf.GetCurrentLocation()
EndFunction

Int Function GetFactionRank(ObjectReference akSelf, Faction akFaction) Global
{Faction rank when the reference is an actor, otherwise -2 (FO4's not-in-faction value).}
    Actor actorRef = akSelf as Actor
    If actorRef
        Return actorRef.GetFactionRank(akFaction)
    EndIf
    Return -2
EndFunction

Actor Function GetFurnitureMarkerUser(ObjectReference akSelf, Int aiMarker, Bool abIgnoreReserved) Native Global
{The loaded actor using this furniture marker (see GetFurnitureUsers), or None.}

Actor[] Function GetFurnitureUsers(ObjectReference akSelf, Bool abIgnoreReserved) Native Global
{Loaded actors sitting in this furniture (AIProcess occupied furniture); with abIgnoreReserved False also those on their way to it.}

Int Function GetHighestItemCountKeywords(ObjectReference akSelf, Formlist akKeywords, Bool abMustMatchAll) Native Global
{Largest single-item count among inventory items whose base has all (abMustMatchAll) or any of the keywords.}

Bool Function GetIgnorePlayerDamage(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Int Function GetItemCount(ObjectReference akSelf, Form akItem, Bool abIncludeStash) Global
{FO4 GetItemCount; with abIncludeStash on the player, plus the stash box (B21 Stash).}
    Int count = akSelf.GetItemCount(akItem)
    ObjectReference stash = InternalStash(akSelf, abIncludeStash)
    If stash
        count += stash.GetItemCount(akItem)
    EndIf
    Return count
EndFunction

Int Function GetItemCountKeywords(ObjectReference akSelf, Formlist akKeywords, Bool abMustMatchAll) Native Global
{Total count of inventory items whose base has all (abMustMatchAll) or any of the keywords.}

Form[] Function GetItemFormsWithKeywords(ObjectReference akSelf, Formlist akKeywords, Bool abMustMatchAll, Actor akPlayer) Native Global
{Base forms of inventory items with all (abMustMatchAll) or any of the keywords; the player parameter is ignored.}

Int Function GetKeypadCodeLength(ObjectReference akSelf) Native Global
{Digits the keypad's code takes; 0 unless a mod supplies it.}

Actor[] Function GetNearbyPlayers(ObjectReference akSelf, Float findRange) Global
{The player when within findRange of this reference (one player).}
    Actor[] result = new Actor[0]
    Actor player = Game.GetPlayer()
    If akSelf.GetDistance(player) <= findRange
        result.Add(player)
    EndIf
    Return result
EndFunction

Outfit Function GetOutfit(ObjectReference akSelf) Native Global
{For an actor, its base's default outfit; None for other references.}

Form Function GetParentRegion(ObjectReference akSelf, Bool aOnlyStatic) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Objectreference[] Function GetRefsLinkedToMe(ObjectReference akSelf, Keyword apLinkKeyword, Keyword apExcludeKeyword, Bool aIncludeDisabledRefs) Global
{FO4 GetRefsLinkedToMe; the include-disabled flag is ignored.}
    Return akSelf.GetRefsLinkedToMe(apLinkKeyword, apExcludeKeyword)
EndFunction

Int Function GetSimpleNetworkState(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Float Function GetSyncAnimationProgress(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

ObjectReference Function GetWorkshop(ObjectReference akSelf) Global
{The workshop this reference is linked to with WorkshopItemKeyword (Fallout4.esm 0x054BA6), or None.}
    Return akSelf.GetLinkedRef(Game.GetFormFromFile(0x054BA6, "Fallout4.esm") as Keyword)
EndFunction

Actor Function GetWorkshopClaimant(ObjectReference akSelf) Global
{Single player: the player when this workshop's WorkshopScript says OwnedByPlayer, else None (claimant and owner are the same player).}
    Return GetWorkshopOwner(akSelf)
EndFunction

Actor Function GetWorkshopOwner(ObjectReference akSelf) Global
{Single player: the player when this workshop's WorkshopScript says OwnedByPlayer, else None.}
    ScriptObject workshop = akSelf.CastAs("WorkshopScript")
    If workshop && workshop.GetPropertyValue("OwnedByPlayer") as Bool
        Return Game.GetPlayer()
    EndIf
    Return None
EndFunction

Bool Function HasActivateParents(ObjectReference akSelf) Global
{True when another reference activates this one (see GetActivateParents).}
    ObjectReference[] parents = GetActivateParents(akSelf)
    Return parents != None && parents.Length > 0
EndFunction

Bool Function InstanceHasKeyword(ObjectReference akSelf, Keyword apKeyword) Global
{FO4 HasKeyword, which already checks the reference's own and instance keywords.}
    Return akSelf.HasKeyword(apKeyword)
EndFunction

Bool Function IsAPlayer(ObjectReference akSelf) Global
{True for the player.}
    Return akSelf == Game.GetPlayer()
EndFunction

Bool Function IsDetachedCamp(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function IsDispenserItem(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function IsInFaction(ObjectReference akSelf, Faction akFaction) Global
{Faction membership when the reference is an actor, otherwise False.}
    Actor actorRef = akSelf as Actor
    Return actorRef && actorRef.IsInFaction(akFaction)
EndFunction

Bool Function IsInNukeZone(ObjectReference akSelf) Native Global
{True inside a live nuke blast zone; False unless a mod supplies it.}

Bool Function IsInShelter(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function IsLocalPlayer(ObjectReference akSelf) Global
{True for the player.}
    Return akSelf == Game.GetPlayer()
EndFunction

Bool Function IsLockBroken(ObjectReference akSelf, Actor akActor) Global
{FO4 IsLockBroken; the actor parameter is ignored (FO4 locks break for everyone).}
    Return akSelf.IsLockBroken()
EndFunction

Bool Function IsMapMarkerVisible(ObjectReference akSelf, Actor akPlayer) Global
{FO4 IsMapMarkerVisible; the player parameter is ignored.}
    Return akSelf.IsMapMarkerVisible()
EndFunction

Bool Function IsProducer(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function IsSpellTarget(ObjectReference akSelf, Form akMagicItemForm) Native Global
{True when an active (not dispelled or inactive) effect on the actor comes from the spell, potion, enchantment or ingredient.}

Function MarkQPClientDataInitializationComplete(ObjectReference akSelf) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function MoveNukeTo(ObjectReference akSelf, Float afX, Float afY, Float afZ) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Actor Function PlaceActorAtMe(ObjectReference akSelf, Actorbase akActorToPlace, Int aiLevelMod, Location akZone, Bool abForcePersist, Bool abInitiallyDisabled, Bool abDeleteWhenAble) Global
{FO4 PlaceActorAtMe with no encounter zone. With persist, disabled or delete flags it uses PlaceAtMe, which keeps the flags but not the level modifier.}
    If abForcePersist || abInitiallyDisabled || abDeleteWhenAble
        Return akSelf.PlaceAtMe(akActorToPlace, 1, abForcePersist, abInitiallyDisabled, abDeleteWhenAble) as Actor
    EndIf
    Return akSelf.PlaceActorAtMe(akActorToPlace, aiLevelMod, None)
EndFunction

ObjectReference Function PlaceAtMe(ObjectReference akSelf, Form akFormToPlace, Int aiCount, Bool abForcePersist, Bool abInitiallyDisabled, Bool abDeleteWhenAble, Bool abDisableHavokInitially, Alias akAliasToFill) Global
{FO4 PlaceAtMe; when akAliasToFill is a ReferenceAlias it is forced to the new reference. abDisableHavokInitially is ignored.}
    ObjectReference placed = akSelf.PlaceAtMe(akFormToPlace, aiCount, abForcePersist, abInitiallyDisabled, abDeleteWhenAble)
    ReferenceAlias refAlias = akAliasToFill as ReferenceAlias
    If refAlias && placed
        refAlias.ForceRefTo(placed)
    EndIf
    Return placed
EndFunction

Function ProcessTrapHit(ObjectReference akSelf, ObjectReference akTrap, Float afDamage, Float afPushback, Float afXVel, Float afYVel, Float afZVel, Float afXPos, Float afYPos, Float afZPos, Int aeMaterial, Int aiStagger) Global
{FO4 ProcessTrapHit.}
    akSelf.ProcessTrapHit(akTrap, afDamage, afPushback, afXVel, afYVel, afZVel, afXPos, afYPos, afZPos, aeMaterial, aiStagger as Float)
EndFunction

Bool Function ReleaseToHavok(ObjectReference akSelf, Bool aHasGravity, Bool aAllowActivate) Global
{Gives the reference dynamic physics (FO4 SetMotionType(Motion_Dynamic)); aHasGravity is ignored.}
    akSelf.SetMotionType(akSelf.Motion_Dynamic, aAllowActivate)
    Return True
EndFunction

Int Function RemoveComponents(ObjectReference akSelf, Component akComponent, Int aiCount, Bool abSilent) Global
{FO4 RemoveComponents, returning how many were removed.}
    Int before = akSelf.GetComponentCount(akComponent)
    akSelf.RemoveComponents(akComponent, aiCount, abSilent)
    Return before - akSelf.GetComponentCount(akComponent)
EndFunction

Int Function RemoveItem(ObjectReference akSelf, Form akItemToRemove, Int aiCount, Bool abSilent, ObjectReference akOtherContainer, Bool abIncludeStash) Global
{FO4 RemoveItem, returning how many were removed. With abIncludeStash on the player, what the inventory lacks comes from the stash box (B21 Stash).}
    Int before = akSelf.GetItemCount(akItemToRemove)
    akSelf.RemoveItem(akItemToRemove, aiCount, abSilent, akOtherContainer)
    Int removed = before - akSelf.GetItemCount(akItemToRemove)
    ObjectReference stash = InternalStash(akSelf, abIncludeStash)
    If stash && removed < aiCount
        Int stashBefore = stash.GetItemCount(akItemToRemove)
        stash.RemoveItem(akItemToRemove, aiCount - removed, abSilent, akOtherContainer)
        removed += stashBefore - stash.GetItemCount(akItemToRemove)
    EndIf
    Return removed
EndFunction

Int Function RemoveItemByComponent(ObjectReference akSelf, Form akComponentToRemove, Int aiCount, Bool abSilent, ObjectReference akOtherContainer) Global
{FO4 RemoveItemByComponent, returning how many components were removed.}
    Int before = akSelf.GetComponentCount(akComponentToRemove)
    akSelf.RemoveItemByComponent(akComponentToRemove, aiCount, abSilent, akOtherContainer)
    Return before - akSelf.GetComponentCount(akComponentToRemove)
EndFunction

Function Repair(ObjectReference akSelf, Float aPercentage) Global
{FO4 Repair: restores full health; the percentage is ignored.}
    akSelf.Repair()
EndFunction

Bool Function Say(ObjectReference akSelf, Topic akTopicToSay, Quest akQuestInstance, Actor akActorToSpeakAs, ObjectReference akTarget, Actor[] akValidListeners) Global
{FO4 Say; the quest instance and listener list are ignored. Returns True.}
    akSelf.Say(akTopicToSay, akActorToSpeakAs, False, akTarget)
    Return True
EndFunction

Bool Function SayAndWait(ObjectReference akSelf, Topic akTopicToSay, Quest akQuestInstance, Actor akActorToSpeakAs, ObjectReference akTarget, Actor[] akValidListeners) Global
{FO4 Say, then waits until the speaker stops talking. The quest instance and listener list are ignored. Returns True.}
    akSelf.Say(akTopicToSay, akActorToSpeakAs, False, akTarget)
    InternalWaitForSpeech(akSelf, akActorToSpeakAs)
    Return True
EndFunction

Bool Function SayCustom(ObjectReference akSelf, Keyword akKeywordToSay, Actor akActorToSpeakAs, ObjectReference akTarget, Actor[] akValidListeners) Global
{FO4 SayCustom; the listener list is ignored. Returns True.}
    akSelf.SayCustom(akKeywordToSay, akActorToSpeakAs, False, akTarget)
    Return True
EndFunction

Bool Function SayCustomAndWait(ObjectReference akSelf, Keyword akKeywordToSay, Actor akActorToSpeakAs, ObjectReference akTarget, Actor[] akValidListeners) Global
{FO4 SayCustom, then waits until the speaker stops talking. The listener list is ignored. Returns True.}
    akSelf.SayCustom(akKeywordToSay, akActorToSpeakAs, False, akTarget)
    InternalWaitForSpeech(akSelf, akActorToSpeakAs)
    Return True
EndFunction

Function SetIsWorkshopItem(ObjectReference akSelf, ObjectReference akWorkshop, Bool abValue) Global
{Links (abValue True) or unlinks this reference to the workshop with WorkshopItemKeyword, as FO4 workshop items are.}
    Keyword workshopItem = Game.GetFormFromFile(0x054BA6, "Fallout4.esm") as Keyword
    If abValue
        akSelf.SetLinkedRef(akWorkshop, workshopItem)
    Else
        akSelf.SetLinkedRef(None, workshopItem)
    EndIf
EndFunction

Function SetOpenState(ObjectReference akSelf, Bool abOpen, Bool abSnap) Global
{FO4 SetOpen; the snap flag is ignored, so the animation always plays.}
    akSelf.SetOpen(abOpen)
EndFunction

Function SetOverrideName(ObjectReference akSelf, Message aName) Native Global
{Shows the message's title as this reference's name; None restores the base name.}

Function UpdateAlphaGroupBounds(ObjectReference akSelf) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Bool Function UsesCellBasedNetworkingOptimization(ObjectReference akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Perk
; ---------------------------------------------------------------------------------------------------------

Function DoFanFare(Perk akSelf, Actor akPlayer) Global
{Shows the perk's Vault Boy animation on the HUD (FO4 Game.ShowPerkVaultBoyOnHUD with the perk's SWF); akPlayer is ignored.}
    String swf = InternalPerkSwf(akSelf)
    If swf != ""
        Game.ShowPerkVaultBoyOnHUD(swf)
    EndIf
EndFunction

; ---------------------------------------------------------------------------------------------------------
; PerkCard
; ---------------------------------------------------------------------------------------------------------

Int Function GetLevelRequirement(Form akSelf) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int Function GetNumRanks(Form akSelf) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Perk Function GetPerk(Form akSelf, Int aSex, Int aRank) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Int Function GetPerkPointCost(Form akSelf, Int aRank) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int Function GetScrapValue(Form akSelf, Int aRank) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int Function GetSpecialCategory(Form akSelf) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Player
; ---------------------------------------------------------------------------------------------------------

Function AdvanceSkill(Actor akSelf, String asSkillName, Float afMagnitude) Global
{FO4 Game.AdvanceSkill.}
    Game.AdvanceSkill(asSkillName, afMagnitude)
EndFunction

Bool Function FastTravel(Actor akSelf, Objectreference akDestination, Bool abMakeSoloInstance) Global
{FO4 Game.FastTravel; the solo-instance flag is ignored. Returns True.}
    Game.FastTravel(akDestination)
    Return True
EndFunction

Function ForceFirstPerson(Actor akSelf) Global
{FO4 Game.ForceFirstPerson.}
    Game.ForceFirstPerson()
EndFunction

Function ForceThirdPerson(Actor akSelf) Global
{FO4 Game.ForceThirdPerson.}
    Game.ForceThirdPerson()
EndFunction

Int Function GetBountyState(Actor akSelf) Global
{Always 0 in Fallout 4.}
    Return 0
EndFunction

Int Function GetCapsAmount(Actor akSelf) Global
{Caps the player carries (GetItemCount of Game.GetCaps()).}
    Return akSelf.GetItemCount(Game.GetCaps())
EndFunction

Actor[] Function GetFollowers(Actor akSelf) Global
{FO4 Game.GetPlayerFollowers.}
    Return Game.GetPlayerFollowers()
EndFunction

Float Function GetHeadingToStormZoneCenter(Actor akSelf) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Int Function GetHighestLevelAchieved(Actor akSelf) Global
{FO4 levels never drop, so the current level.}
    Return akSelf.GetLevel()
EndFunction

Actor Function GetLastRiddenHorse(Actor akSelf) Global
{FO4 Game.GetPlayersLastRiddenHorse.}
    Return Game.GetPlayersLastRiddenHorse()
EndFunction

Float Function GetRadioFrequency(Actor akSelf) Global
{FO4 Game.GetPlayerRadioFrequency.}
    Return Game.GetPlayerRadioFrequency()
EndFunction

Bool Function HasSeenBabylonTutorial(Actor akSelf, Int aiIndex) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function HasSpawnedIntoBabylonGame(Actor akSelf) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Function IncrementSkill(Actor akSelf, Actorvalue akActorValue, Int aiCount) Global
{FO4 Game.IncrementSkill.}
    Game.IncrementSkill(akActorValue, aiCount)
EndFunction

Function IncrementStat(Actor akSelf, String asStatName, Int aiModAmount) Global
{FO4 Game.IncrementStat.}
    Game.IncrementStat(asStatName, aiModAmount)
EndFunction

Bool Function IsActivateControlsEnabled(Actor akSelf) Global
{FO4 Game.IsActivateControlsEnabled.}
    Return Game.IsActivateControlsEnabled()
EndFunction

Bool Function IsCamSwitchControlsEnabled(Actor akSelf) Global
{FO4 Game.IsCamSwitchControlsEnabled.}
    Return Game.IsCamSwitchControlsEnabled()
EndFunction

Bool Function IsConnected(Actor akSelf) Global
{Always True in Fallout 4.}
    Return True
EndFunction

Bool Function IsFactionEnemy(Actor akSelf, Faction arFaction) Global
{FO4 Faction.IsPlayerEnemy.}
    Return arFaction.IsPlayerEnemy()
EndFunction

Bool Function IsFastTravelControlsEnabled(Actor akSelf) Global
{FO4 Game.IsFastTravelControlsEnabled.}
    Return Game.IsFastTravelControlsEnabled()
EndFunction

Bool Function IsFavoritesControlsEnabled(Actor akSelf) Global
{FO4 Game.IsFavoritesControlsEnabled.}
    Return Game.IsFavoritesControlsEnabled()
EndFunction

Bool Function IsFightingControlsEnabled(Actor akSelf) Global
{FO4 Game.IsFightingControlsEnabled.}
    Return Game.IsFightingControlsEnabled()
EndFunction

Bool Function IsInRadioRange(Actor akSelf, Float afFrequency, Quest akQuestInstance) Global
{FO4 Game.IsPlayerInRadioRange; the quest instance is ignored.}
    Return Game.IsPlayerInRadioRange(afFrequency)
EndFunction

Bool Function IsInsideStormZone(Actor akSelf, Float extraRadius) Global
{Not available in Fallout 4. Returns False.}
    Return False
EndFunction

Bool Function IsInVATS(Actor akSelf) Native Global
{True while the VATS menu is open.}

Bool Function IsInventoryWeightBelowAbsoluteLimit(Actor akSelf) Global
{Always True in Fallout 4.}
    Return True
EndFunction

Bool Function IsJournalControlsEnabled(Actor akSelf) Global
{FO4 Game.IsJournalControlsEnabled.}
    Return Game.IsJournalControlsEnabled()
EndFunction

Bool Function IsJumpingControlsEnabled(Actor akSelf) Global
{FO4 Game.IsJumpingControlsEnabled.}
    Return Game.IsJumpingControlsEnabled()
EndFunction

Bool Function IsListeningToRadioFrequency(Actor akSelf, Float afFrequency, Quest akQuestInstance) Global
{FO4 Game.IsPlayerListening; the quest instance is ignored.}
    Return Game.IsPlayerListening(afFrequency)
EndFunction

Bool Function IsLookingControlsEnabled(Actor akSelf) Global
{FO4 Game.IsLookingControlsEnabled.}
    Return Game.IsLookingControlsEnabled()
EndFunction

Bool Function IsMenuControlsEnabled(Actor akSelf) Global
{FO4 Game.IsMenuControlsEnabled.}
    Return Game.IsMenuControlsEnabled()
EndFunction

Bool Function IsMovementControlsEnabled(Actor akSelf) Global
{FO4 Game.IsMovementControlsEnabled.}
    Return Game.IsMovementControlsEnabled()
EndFunction

Bool Function IsNewCharacter() Global
{True while the player is still level 1 (FO4 keeps no first-spawn flag).}
    Return Game.GetPlayer().GetLevel() <= 1
EndFunction

Bool Function IsPacifist(Actor akSelf) Global
{Always True in Fallout 4.}
    Return True
EndFunction

Bool Function IsPVPFlagged(Actor akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Bool Function IsRadioOn(Actor akSelf) Global
{FO4 Game.IsPlayerRadioOn.}
    Return Game.IsPlayerRadioOn()
EndFunction

Bool Function IsSneakingControlsEnabled(Actor akSelf) Global
{FO4 Game.IsSneakingControlsEnabled.}
    Return Game.IsSneakingControlsEnabled()
EndFunction

Bool Function IsVATSControlsEnabled(Actor akSelf) Global
{FO4 Game.IsVATSControlsEnabled.}
    Return Game.IsVATSControlsEnabled()
EndFunction

Bool Function IsVisitor(Actor akSelf) Global
{Always False in Fallout 4.}
    Return False
EndFunction

Int Function QueryStat(Actor akSelf, String asStat) Global
{FO4 Game.QueryStat.}
    Return Game.QueryStat(asStat)
EndFunction

Function Revive(Actor akSelf, Actor arTarget, Bool abUseAltHealitem) Global
{Resurrects the actor when it is dead.}
    If arTarget && arTarget.IsDead()
        arTarget.Resurrect()
    EndIf
EndFunction

Function SetAIDriven(Actor akSelf, Bool abAIDriven) Global
{FO4 Game.SetPlayerAIDriven.}
    Game.SetPlayerAIDriven(abAIDriven)
EndFunction

Function SetCameraTarget(Actor akSelf, Actor arTarget) Global
{FO4 Game.SetCameraTarget.}
    Game.SetCameraTarget(arTarget)
EndFunction

Function SetFactionEnemy(Actor akSelf, Faction arFaction, Bool abIsEnemy) Global
{FO4 Faction.SetPlayerEnemy.}
    arFaction.SetPlayerEnemy(abIsEnemy)
EndFunction

Function SetOnElevator(Actor akSelf, Bool abOnElevator) Global
{FO4 Game.SetPlayerOnElevator.}
    Game.SetPlayerOnElevator(abOnElevator)
EndFunction

Function SetReportCrime(Actor akSelf, Bool abReportCrime) Global
{FO4 Game.SetPlayerReportCrime.}
    Game.SetPlayerReportCrime(abReportCrime)
EndFunction

Function SetSeenBabylonTutorial(Actor akSelf, Int aiIndex, Bool abSeen) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetSittingRotation(Actor akSelf, Float afValue) Global
{FO4 Game.SetSittingRotation.}
    Game.SetSittingRotation(afValue)
EndFunction

Function ShakeCamera(Objectreference akSource, Float afStrength, Float afDuration) Global
{FO4 Game.ShakeCamera.}
    Game.ShakeCamera(akSource, afStrength, afDuration)
EndFunction

Function ShakeController(Float afSmallMotorStrength, Float afBigMotorStreangth, Float afDuration) Global
{FO4 Game.ShakeController.}
    Game.ShakeController(afSmallMotorStrength, afBigMotorStreangth, afDuration)
EndFunction

Function ShowAtomicShopMenu(String akBiEvent, Keyword akCategory) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function ShowCompanionNameMenu(Actor aCompanion) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function ShowInsufficientOverseerRankMessage(Actor akSelf, Float requiredOSRank, Float currentOSRank) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function ShowPerksMenu() Native Global
{Opens the perk chart (LevelUpMenu).}

Function ShowRaceMenu(Actor akSelf, Int uiMode, Objectreference akMenuSpouseFemale, Objectreference akMenuSpouseMale, Objectreference akVendor) Global
{FO4 Game.ShowRaceMenu with this player as the menu target.}
    Game.ShowRaceMenu(akSelf, uiMode, akMenuSpouseFemale, akMenuSpouseMale, akVendor)
EndFunction

Function ShowSelfieMenu() Native Global
{Opens photo mode; does nothing unless a mod supplies it.}

Function ShowSpecialBuildsMenu(Objectreference akSource) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function ShowSPECIALMenu(Actor akSelf) Global
{FO4 Game.ShowSPECIALMenu.}
    Game.ShowSPECIALMenu()
EndFunction

Function ShowTrainingMenu(Actor akSelf, Actor aTrainer) Global
{FO4 Game.ShowTrainingMenu.}
    Game.ShowTrainingMenu(aTrainer)
EndFunction

Function SpawnPickRandomPoint() Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function TravelToExpeditionLocation(Actor akSelf, Location akLocation) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function TriggerScreenBlood(Actor akSelf, Int aiValue) Global
{FO4 Game.TriggerScreenBlood.}
    Game.TriggerScreenBlood(aiValue)
EndFunction

Function TurnRadioOn(Actor akSelf, Bool abRadioOn) Global
{FO4 Game.TurnPlayerRadioOn.}
    Game.TurnPlayerRadioOn(abRadioOn)
EndFunction

Bool Function UsingGamepad(Actor akSelf) Global
{FO4 Game.UsingGamepad.}
    Return Game.UsingGamepad()
EndFunction

; ---------------------------------------------------------------------------------------------------------
; QuickPlayContext
; ---------------------------------------------------------------------------------------------------------

Float Function GetPlayerScore(Form akSelf, Actor akActor, Keyword akScore) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

Actor[] Function GetPlayersOnTeam(Form akSelf, Int aTeamIndex) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Int Function GetTeam(Form akSelf, Actor akActor) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Int Function GetTeamCount(Form akSelf) Global
{Not available in Fallout 4. Returns 0.}
    Return 0
EndFunction

Float Function GetTeamScore(Form akSelf, Int aTeamIndex, Keyword akScore) Global
{Not available in Fallout 4. Returns 0.0.}
    Return 0.0
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ScriptObject
; ---------------------------------------------------------------------------------------------------------

Function LockAcquire(ScriptObject akSelf, Int aiLockid) Global
{Blocks until this script object holds lock aiLockid (one holder per object and id; polled every 0.05 s).}
    While !InternalTryLock(akSelf, aiLockid)
        Utility.Wait(0.05)
    EndWhile
EndFunction

Function LockRelease(ScriptObject akSelf, Int aiLockid) Global
{Releases lock aiLockid held by this script object (see LockAcquire).}
    InternalUnlock(akSelf, aiLockid)
EndFunction

Function RegisterAllPlayersForDistanceGreaterThanEvent(ScriptObject akSelf, ScriptObject akObj1, Float afDistance) Global
{FO4 RegisterForDistanceGreaterThanEvent between the player and akObj1; akSelf receives OnDistanceGreaterThan.}
    akSelf.RegisterForDistanceGreaterThanEvent(Game.GetPlayer(), akObj1, afDistance)
EndFunction

Function RegisterAllPlayersForDistanceLessThanEvent(ScriptObject akSelf, ScriptObject akObj1, Float afDistance) Global
{FO4 RegisterForDistanceLessThanEvent between the player and akObj1; akSelf receives OnDistanceLessThan.}
    akSelf.RegisterForDistanceLessThanEvent(Game.GetPlayer(), akObj1, afDistance)
EndFunction

Function RegisterForChallengeCompleteEvent(ScriptObject akSelf, Form akChallenge, Actor akPlayer) Global
{Calls OnChallengeComplete(Form akChallenge, Actor akPlayer) on this script when the player completes the challenge (None: any); needs B21 Challenges. Registrations last for the game session, not the save.}
    InternalChallengeEvent(akSelf, akChallenge, 1)
EndFunction

Function RegisterForHitEventFromAllPlayers(ScriptObject akSelf, ScriptObject akTarget, Form akSourceFilter, Form akProjectileFilter, Int aiPowerFilter, Int aiSneakFilter, Int aiBashFilter, Int aiBlockFilter, Int aiCritFilter, Bool abMatch) Global
{FO4 RegisterForHitEvent with the player as aggressor; the crit filter is ignored.}
    akSelf.RegisterForHitEvent(akTarget, Game.GetPlayer(), akSourceFilter, akProjectileFilter, aiPowerFilter, aiSneakFilter, aiBashFilter, aiBlockFilter, abMatch)
EndFunction

Function RegisterForMessageBoxPressEvent(ScriptObject akSelf, Message akMessage) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function RegisterForPlayerConnectionEvent(ScriptObject akSelf, Actor[] akPlayerFilter) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function RegisterForSyncAnimProgress(ScriptObject akSelf, Objectreference akAnimatingObject, String asProgressVariableName, Float afTargetValue, Int aiEventID, Bool abIsIncreasing) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SendRMIToServer(ScriptObject akSelf, String asFuncName, Var[] aParams) Global
{Calls the function on akSelf (CallFunctionNoWait).}
    akSelf.CallFunctionNoWait(asFuncName, aParams)
EndFunction

Function UnregisterAllPlayersForDistanceEvents(ScriptObject akSelf, ScriptObject akObj1) Global
{FO4 UnregisterForDistanceEvents between the player and akObj1.}
    akSelf.UnregisterForDistanceEvents(Game.GetPlayer(), akObj1)
EndFunction

Function UnregisterForAllChallengeCompleteEvents(ScriptObject akSelf) Global
{Removes every RegisterForChallengeCompleteEvent registration of this script.}
    InternalChallengeEvent(akSelf, None, 2)
EndFunction

Function UnregisterForAllMessageBoxPressEvents(ScriptObject akSelf) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function UnregisterForAllSyncAnimProgress(ScriptObject akSelf) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function UnregisterForChallengeCompleteEvent(ScriptObject akSelf, Form akChallenge, Actor akPlayer) Global
{Removes one RegisterForChallengeCompleteEvent registration.}
    InternalChallengeEvent(akSelf, akChallenge, 0)
EndFunction

Function UnregisterForHitEventFromAllPlayers(ScriptObject akSelf, ScriptObject akTarget, Form akSourceFilter, Form akProjectileFilter, Int aiPowerFilter, Int aiSneakFilter, Int aiBashFilter, Int aiBlockFilter, Int aiCritFilter, Bool abMatch) Global
{FO4 UnregisterForHitEvent with the player as aggressor; the crit filter is ignored.}
    akSelf.UnregisterForHitEvent(akTarget, Game.GetPlayer(), akSourceFilter, akProjectileFilter, aiPowerFilter, aiSneakFilter, aiBashFilter, aiBlockFilter, abMatch)
EndFunction

Function UnregisterForMessageBoxPressEvent(ScriptObject akSelf, Message akMessage) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function UnregisterForPlayerConnectionEvent(ScriptObject akSelf, Actor[] akPlayerFilter) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function UnregisterForSyncAnimProgress(ScriptObject akSelf, Objectreference akAnimatingObject, Int aiEventID) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Sound
; ---------------------------------------------------------------------------------------------------------

Int Function Play(Sound akSelf, Objectreference akSource, String asFollowNodeName) Global
{FO4 Sound.Play; the node name is ignored.}
    Return akSelf.Play(akSource)
EndFunction

Bool Function PlayAndWait(Sound akSelf, Objectreference akSource, String asFollowNodeName) Global
{FO4 Sound.PlayAndWait; the node name is ignored.}
    Return akSelf.PlayAndWait(akSource)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; SoundCategory
; ---------------------------------------------------------------------------------------------------------

Function Mute(SoundCategory akSelf, Float afFadeSeconds) Global
{FO4 SoundCategory.Mute; the fade time is ignored.}
    akSelf.Mute()
EndFunction

Function UnMute(SoundCategory akSelf, Float afFadeSeconds) Global
{FO4 SoundCategory.UnMute; the fade time is ignored.}
    akSelf.UnMute()
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Spell
; ---------------------------------------------------------------------------------------------------------

Function RequestReconMarkOnServer(Spell akSelf) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Utility
; ---------------------------------------------------------------------------------------------------------

String Function IntToHex(Int IntID) Native Global
{IntID as eight upper-case hex digits ("0001F2A3").}

Bool Function IsGameMenuPaused() Global
{FO4 Utility.IsInMenuMode.}
    Return Utility.IsInMenuMode()
EndFunction

Float Function Now() Native Global
{Real-world time in seconds since 1970-01-01 (UTC). Float precision is about two minutes at today's values.}

Int Function NowDay() Native Global
{Local real-world day of the month, 1-31.}

Int Function NowDayOfWeek() Native Global
{Local real-world day of the week, 0 = Sunday.}

Int Function NowDayOfYear() Native Global
{Local real-world day of the year, 1-366.}

Int Function NowHour() Native Global
{Local real-world hour, 0-23.}

Int Function NowMinute() Native Global
{Local real-world minute, 0-59.}

Int Function NowMonth() Native Global
{Local real-world month, 1-12.}

Int Function NowSecond() Native Global
{Local real-world second, 0-59.}

Int Function NowYear() Native Global
{Local real-world year.}

Float[] Function RandomFloatsFromSeed(Int aiSeed, Int aiCount, Float afMin, Float afMax) Native Global
{aiCount Floats in [afMin, afMax) from aiSeed; the same seed always gives the same list. The numbers differ from Fallout 76's.}

Int[] Function RandomIntsFromSeed(Int aiSeed, Int aiCount, Int aiMin, Int aiMax) Native Global
{aiCount Ints in [aiMin, aiMax] from aiSeed; the same seed always gives the same list. The numbers differ from Fallout 76's.}

Int[] Function SplitStringChars(String aString) Native Global
{One Int character code per character of aString.}

Function WaitMenuPause(Float afSeconds) Global
{FO4 Utility.WaitMenuMode.}
    Utility.WaitMenuMode(afSeconds)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; VisualEffect
; ---------------------------------------------------------------------------------------------------------

Function SetAltitudeFollowsStatics(VisualEffect akSelf, Objectreference akObject, Float afRayCastOffsetZ, Float afRayCastDistance, Float afMaxParticleVelocity, Float afAlphaFadeoutPerSecond) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function SetStormLevelFadeRange(VisualEffect akSelf, Objectreference akObject, Float stormLevelFadeInStart, Float stormLevelFadeInEnd, Float stormLevelFadeOutStart, Float stormLevelFadeOutEnd) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

Function UseOcclusionMap(VisualEffect akSelf, Objectreference akObject) Global
{Not available in Fallout 4. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; WaveEncounterType
; ---------------------------------------------------------------------------------------------------------

Form Function GetSpawnGroupCurveTable(Form akSelf) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Weapon
; ---------------------------------------------------------------------------------------------------------

Function Fire(Weapon akSelf, Objectreference akSource, Ammo akAmmo, Bool abVisualEffectsOnly) Global
{FO4 Weapon.Fire; the visual-effects-only flag is ignored.}
    akSelf.Fire(akSource, akAmmo)
EndFunction

Bool Function IsMelee(Weapon akSelf) Native Global
{True for melee weapon types.}

Bool Function IsRanged(Weapon akSelf) Native Global
{True for ranged weapon types (gun, grenade, mine, bow, staff).}

; ---------------------------------------------------------------------------------------------------------
; Weather
; ---------------------------------------------------------------------------------------------------------

Weather Function FindWeather(Keyword aKeyword) Global
{Not available in Fallout 4. Returns None.}
    Return None
EndFunction

Function ForceActive(Weather akSelf, Form aOnRegion, Bool abOverride) Global
{FO4 Weather.ForceActive; the region is ignored.}
    akSelf.ForceActive(abOverride)
EndFunction

Keyword[] Function GetClassification(Weather akSelf) Global
{Not available under this name (call Weather.GetClassification, which returns an Int). Returns None.}
    Return None
EndFunction

Weather Function GetCurrentWeather(Form aInRegion) Global
{FO4 Weather.GetCurrentWeather; the region is ignored.}
    Return Weather.GetCurrentWeather()
EndFunction

Float Function GetCurrentWeatherTransition(Form aInRegion) Global
{FO4 Weather.GetCurrentWeatherTransition; the region is ignored.}
    Return Weather.GetCurrentWeatherTransition()
EndFunction

Weather Function GetOutgoingWeather(Form aInRegion) Global
{FO4 Weather.GetOutgoingWeather; the region is ignored.}
    Return Weather.GetOutgoingWeather()
EndFunction

Function ReleaseOverride(Form aOnRegion) Global
{FO4 Weather.ReleaseOverride; the region is ignored.}
    Weather.ReleaseOverride()
EndFunction

Function SetActive(Weather akSelf, Form aOnRegion, Bool abOverride, Bool abAccelerate) Global
{FO4 Weather.SetActive; the region is ignored.}
    akSelf.SetActive(abOverride, abAccelerate)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Internal helpers (not Fallout 76 functions)
; ---------------------------------------------------------------------------------------------------------

; The B21 Stash box when akRef is the player and abIncludeStash is set, else None.
ObjectReference Function InternalStash(ObjectReference akRef, Bool abIncludeStash) Native Global

; Challenge-complete registrations of akScript (a ScriptObject as Var): aiMode 1 add, 0 remove, 2 remove all.
Function InternalChallengeEvent(Var akScript, Form akChallenge, Int aiMode) Native Global

; Natives behind the Papyrus emulations above (FusionPapyrus.dll).
Outfit Function InternalGetSleepOutfit(Actor akActor) Native Global
Function InternalSetTextReplacementValue(ObjectReference akRef, String asTokenLabel, Float aValue) Native Global
Form[] Function InternalWeaponForms(Actor akActor) Native Global
String Function InternalPerkSwf(Perk akPerk) Native Global
Bool Function InternalTryLock(Var akSelf, Int aiLockid) Native Global
Function InternalUnlock(Var akSelf, Int aiLockid) Native Global

Bool Function InternalHasAllKeywords(ObjectReference akRef, FormList akKeywords) Global
    Int i = 0
    While i < akKeywords.GetSize()
        Keyword kw = akKeywords.GetAt(i) as Keyword
        If kw && !akRef.HasKeyword(kw)
            Return False
        EndIf
        i += 1
    EndWhile
    Return True
EndFunction

; abWanted: the location must match (all or any of) akKeywords; otherwise it must not.
Bool Function InternalMatchesKeywords(Location akLoc, Keyword[] akKeywords, Bool abAll, Bool abWanted) Global
    If akKeywords == None || akKeywords.Length == 0
        Return True
    EndIf
    Int hits = 0
    Int i = 0
    While i < akKeywords.Length
        If akKeywords[i] && akLoc.HasKeyword(akKeywords[i])
            hits += 1
        EndIf
        i += 1
    EndWhile
    Bool matched = hits > 0
    If abAll
        matched = hits == akKeywords.Length
    EndIf
    Return matched == abWanted
EndFunction

Bool Function InternalMatchesRefTypes(Location akLoc, LocationRefType[] akTypes, Bool abAll, Bool abWanted) Global
    If akTypes == None || akTypes.Length == 0
        Return True
    EndIf
    Int hits = 0
    Int i = 0
    While i < akTypes.Length
        If akTypes[i] && akLoc.GetRefTypeAliveCount(akTypes[i]) + akLoc.GetRefTypeDeadCount(akTypes[i]) > 0
            hits += 1
        EndIf
        i += 1
    EndWhile
    Bool matched = hits > 0
    If abAll
        matched = hits == akTypes.Length
    EndIf
    Return matched == abWanted
EndFunction

; Say is not latent in Fallout 4: poll until the speaker stops (at most 60 s).
Function InternalWaitForSpeech(ObjectReference akRef, Actor akSpeaker) Global
    Actor speaker = akSpeaker
    If speaker == None
        speaker = akRef as Actor
    EndIf
    If speaker == None
        Return
    EndIf
    Int ticks = 0
    Utility.Wait(0.25)
    While speaker.IsTalking() && ticks < 240
        Utility.Wait(0.25)
        ticks += 1
    EndWhile
EndFunction
