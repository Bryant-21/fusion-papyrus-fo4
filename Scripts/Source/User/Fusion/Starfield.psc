Scriptname Fusion:Starfield Native Hidden
{Starfield Papyrus functions for Fallout 4 (FusionPapyrus.dll).
Only the functions Fallout 4 lacks or changed are here, minus Starfield-only systems (ships, planets, outposts,
resources ...) and functions another Fusion namespace already has.
Every function keeps its Starfield name, parameter order and return value. A Starfield member function
(ObjectReference.X, Quest.X, ...) becomes a global here that takes the object first (akSelf).
Native functions need FusionPapyrus.dll; the rest are plain Papyrus. Functions Fallout 4 cannot express are
declared so scripts compile, and return a neutral value (False, 0, None).}

; ---------------------------------------------------------------------------------------------------------
; ActiveMagicEffect
; ---------------------------------------------------------------------------------------------------------

ActorValue Function GetResistanceValue(ActiveMagicEffect akSelf) Native Global
{The actor value that resists this effect (EffectSetting resistVariable), None when it has none.}

; ---------------------------------------------------------------------------------------------------------
; Actor
; ---------------------------------------------------------------------------------------------------------

Function AddPassiveAffinity(Actor akSelf, Float afAmountToAdd) Native Global
{Adds afAmountToAdd (positive only) to the actor's affinity. Needs a mod that provides this system; does nothing without one.}

Function CopyAppearance(Actor akSelf, Actor akSourceToCopyFrom) Global
{Copying a live actor's face and body needs a runtime face regeneration Fallout 4 has no entry point for. Does nothing.}
EndFunction

Actor[] Function GetAllActorsInCombatWithMe(Actor akSelf) Native Global
{Loaded actors whose current combat target is this actor.}

ObjectReference Function GetCrewAssignment(Actor akSelf) Native Global
{The ship or outpost the crew member is assigned to, from a mod that adds ships; None without one.}

Faction Function GetGroupFaction(Actor akSelf) Global
{Starfield's group-behaviour faction has no Fallout 4 counterpart. Returns None.}
    Return None
EndFunction

Int Function IsBleedingOut(Actor akSelf) Global
{Fallout 4 IsBleedingOut as Starfield's number: 0 not bleeding out, 1 bleeding out and recovers, 2 bleeding out without recovery (GetNoBleedoutRecovery).}
    If !akSelf.IsBleedingOut()
        Return 0
    ElseIf akSelf.GetNoBleedoutRecovery()
        Return 2
    EndIf
    Return 1
EndFunction

Bool Function MoveToFurniture(Actor akSelf, ObjectReference akTargetFurniture) Global
{Moves the actor to the furniture, then snaps it into use.}
    akSelf.MoveTo(akTargetFurniture)
    Return SnapIntoInteraction(akSelf, akTargetFurniture)
EndFunction

Function OpenInventory(Actor akSelf, Bool abForceOpen = false, Form akFilter = None, Bool abIncludeOnlyFromFilter = true) Global
{Fallout 4 OpenInventory; Starfield's item filter is ignored (the whole inventory opens).}
    akSelf.OpenInventory(abForceOpen)
EndFunction

Int Function PathToReference(Actor akSelf, ObjectReference aTarget, Float afNormalizedSpeed, Float afNormalizedRotationSpeed, Float afTargetRadius = -1.0, Bool abHardRadius = false) Global
{Fallout 4 PathToReference with afNormalizedSpeed as the walk/run percent; returns 0 for success and 1 for failure, like Starfield's (rotation speed, radius and hard radius are ignored).}
    If akSelf.PathToReference(aTarget, afNormalizedSpeed)
        Return 0
    EndIf
    Return 1
EndFunction

Function SetGroupFaction(Actor akSelf, Faction akFaction) Global
{Starfield's group-behaviour faction has no Fallout 4 counterpart. Does nothing.}
EndFunction

Voicetype Function SetOverrideVoiceTypeRandom(Actor akSelf, Formlist akVoiceList) Global
{Overrides the actor's voice type with a random one of the list that matches the actor's sex (Fusion:Starfield.GetSex on the voice type).}
    ActorBase baseActor = akSelf.GetLeveledActorBase()
    VoiceType[] voices = new VoiceType[0]
    Int sex = baseActor.GetSex()
    Int i = 0
    While akVoiceList && i < akVoiceList.GetSize()
        VoiceType current = akVoiceList.GetAt(i) as VoiceType
        If current && GetSex(current) == sex
            voices.Add(current)
        EndIf
        i += 1
    EndWhile
    If voices.Length == 0
        Debug.Trace("Fusion:Starfield.SetOverrideVoiceTypeRandom: no voice type of the actor's sex in " + akVoiceList, 1)
        Return None
    EndIf
    VoiceType chosen = voices[Utility.RandomInt(0, voices.Length - 1)]
    akSelf.SetOverrideVoiceType(chosen)
    Return chosen
EndFunction

Function SheatheWeapon(Actor akSelf) Native Global
{Sheathes the drawn weapon.}

Bool Function SnapIntoInteraction(Actor akSelf, ObjectReference akTarget) Global
{Fallout 4 SnapIntoInteraction. The player changes to third person first: Fallout 4 waits for the furniture animations of the body in view, and the first-person body has none for most furniture.}
    If akSelf == Game.GetPlayer()
        Game.ForceThirdPerson()
    EndIf
    Return akSelf.SnapIntoInteraction(akTarget)
EndFunction

Bool Function StartCombat(Actor akSelf, ObjectReference akTarget, Bool abPreferredTarget = false) Global
{Fallout 4 StartCombat, which takes an Actor: returns False (and does nothing) when akTarget is not an actor.}
    Actor target = akTarget as Actor
    If !target
        Return False
    EndIf
    akSelf.StartCombat(target, abPreferredTarget)
    Return True
EndFunction

Bool Function WornCoversBipedSlot(Actor akSelf, Int aiSlot) Native Global
{True when a worn item fills biped slot aiSlot, numbered as in the Creation Kit (30..61).}

; ---------------------------------------------------------------------------------------------------------
; ActorBase
; ---------------------------------------------------------------------------------------------------------

Int Function GetPronoun(ActorBase akSelf) Native Global
{Starfield's pronoun from the base's sex: 1 He_Him (male), 2 She_Her (female); 0 Unselected for None. Fallout 4 stores no pronoun, so 3 They_Them never comes back.}

; ---------------------------------------------------------------------------------------------------------
; AffinityEvent
; ---------------------------------------------------------------------------------------------------------

Function Send(Form akSelf, ObjectReference akTarget = None) Native Global
{Sends the affinity event (its stand-in form). Needs a mod that provides affinity; does nothing without one.}

; ---------------------------------------------------------------------------------------------------------
; Alias
; ---------------------------------------------------------------------------------------------------------

Bool Function CopyIntoAlias(Alias akSelf, Alias TargetAlias, Bool SkipIfEmpty = true, Bool CopyOver = true) Global
{Copies what this alias holds into TargetAlias, for two reference, collection or location aliases. False when the kinds differ, when SkipIfEmpty finds this alias empty, or when CopyOver is off and the target is filled.}
    If !IsSameType(akSelf, TargetAlias) || (SkipIfEmpty && !IsFilled(akSelf)) || (!CopyOver && IsFilled(TargetAlias))
        Return False
    EndIf
    ReferenceAlias targetRef = TargetAlias as ReferenceAlias
    If targetRef
        targetRef.ForceRefTo((akSelf as ReferenceAlias).GetReference())
        Return True
    EndIf
    RefCollectionAlias targetCollection = TargetAlias as RefCollectionAlias
    If targetCollection
        targetCollection.RemoveAll()
        targetCollection.AddRefCollection(akSelf as RefCollectionAlias)
        Return True
    EndIf
    LocationAlias targetLocation = TargetAlias as LocationAlias
    If targetLocation
        targetLocation.ForceLocationTo((akSelf as LocationAlias).GetLocation())
        Return True
    EndIf
    Return False
EndFunction

Bool Function IsFilled(Alias akSelf) Global
{True when the alias holds a reference, at least one reference (collection) or a location.}
    If akSelf is ReferenceAlias
        Return (akSelf as ReferenceAlias).GetReference() != None
    ElseIf akSelf is RefCollectionAlias
        Return (akSelf as RefCollectionAlias).GetCount() > 0
    ElseIf akSelf is LocationAlias
        Return (akSelf as LocationAlias).GetLocation() != None
    EndIf
    Return False
EndFunction

Bool Function IsSameType(Alias akSelf, Alias AliasToCheck) Global
{True when both aliases are of the same kind: reference, reference collection or location.}
    If akSelf is ReferenceAlias
        Return AliasToCheck is ReferenceAlias
    ElseIf akSelf is RefCollectionAlias
        Return AliasToCheck is RefCollectionAlias
    EndIf
    Return akSelf is LocationAlias && AliasToCheck is LocationAlias
EndFunction

Function RefillAlias(Alias akSelf) Global
{Re-running one alias's fill conditions on a running quest is not possible from a script (Fallout 4 only fills every alias at quest start). Does nothing.}
EndFunction

Function RefillDependentAliases(Alias akSelf) Global
{See RefillAlias. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Cell
; ---------------------------------------------------------------------------------------------------------

ObjectReference Function GetParentRef(Cell akSelf) Global
{Starfield's cell parent reference is the ship a cell belongs to; Fallout 4 cells have none. Returns None.}
    Return None
EndFunction

Function SetOffLimits(Cell akSelf, Bool abOffLimits = true) Global
{Fallout 4 Cell.SetPublic(!abOffLimits): an off-limits cell is a private one (trespassing).}
    akSelf.SetPublic(!abOffLimits)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ConditionForm
; ---------------------------------------------------------------------------------------------------------

Bool Function IsTrue(Form akSelf, ObjectReference akRefObject = None, ObjectReference akTargetObject = None) Native Global
{Evaluates the condition form (its stand-in form) with akRefObject as subject and akTargetObject as target. Needs a mod that provides this system; False without one.}

; ---------------------------------------------------------------------------------------------------------
; Debug
; ---------------------------------------------------------------------------------------------------------

Function ExecuteConsole(String aCommand) Native Global
{Runs a console command, as if typed with nothing selected.}

Bool Function TraceLog(ScriptObject CallingObject, String asTextToPrint, String logName, String SubLogName = "", Int aiSeverity = 0, Bool bShowNormalTrace = false, Bool bShowWarning = false, Bool bPrefixTraceWithLogNames = false, Bool bPrefixTracesWithCallingObject = true) Global
{Writes to user log logName (and logName_SubLogName), optionally to the main log; a warning becomes a severity-1 trace.}
    String prefix = ""
    If bPrefixTraceWithLogNames
        prefix = logName + ": "
    EndIf
    If bPrefixTracesWithCallingObject
        prefix += CallingObject + ": "
    EndIf
    String text = prefix + asTextToPrint
    If bShowWarning
        text = "WARNING!!! " + CallingObject + ": " + asTextToPrint
        Debug.Trace(text, 1)
    EndIf
    If bShowNormalTrace
        Debug.Trace(text, aiSeverity)
    EndIf
    Debug.OpenUserLog(logName)
    Bool result = Debug.TraceUser(logName, text, aiSeverity)
    If SubLogName != ""
        String subLog = logName + "_" + SubLogName
        Debug.OpenUserLog(subLog)
        result = Debug.TraceUser(subLog, text, aiSeverity) && result
    EndIf
    Return result
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Faction
; ---------------------------------------------------------------------------------------------------------

Function SendPlayerToJailEx(Faction akSelf, Bool abRemoveInventory = true, Bool abRealJail = false, Bool abSilent = false) Global
{Fallout 4 SendPlayerToJail; Starfield's abSilent is ignored.}
    akSelf.SendPlayerToJail(abRemoveInventory, abRealJail)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Form
; ---------------------------------------------------------------------------------------------------------

String Function GetFormEditorID(Form akSelf) Native Global
{The form's EditorID where Fallout 4 keeps it at runtime (quests, globals, keywords, actor values, worldspaces ...), "" otherwise.}

; ---------------------------------------------------------------------------------------------------------
; Game
; ---------------------------------------------------------------------------------------------------------

Bool Function AddToAvailableCrew(Actor akActor) Native Global
{Adds the actor to the crew the player can assign. Needs a mod that provides this system; False without one.}

Bool Function AreHostileActorsNear() Native Global
{Fallout 4's own sleep/wait check.}

Actor Function FindClosestLivingActor(Float afX, Float afY, Float afZ, Float afRadius) Native Global
{Closest loaded living actor (player included) within afRadius of the point.}

Actor Function FindClosestLivingActorFromRef(ObjectReference arCenter, Float afRadius) Global
{FindClosestLivingActor around arCenter.}
    Return FindClosestLivingActor(arCenter.X, arCenter.Y, arCenter.Z, afRadius)
EndFunction

Actor Function FindRandomLivingActor(Float afX, Float afY, Float afZ, Float afRadius) Native Global
{A random loaded living actor (player included) within afRadius of the point.}

Actor Function FindRandomLivingActorFromRef(ObjectReference arCenter, Float afRadius) Global
{FindRandomLivingActor around arCenter.}
    Return FindRandomLivingActor(arCenter.X, arCenter.Y, arCenter.Z, afRadius)
EndFunction

Float Function GetCameraHeadingAngle(ObjectReference akTarget) Native Global
{Degrees from the camera's heading to the target, -180..180 (positive: target to the right).}

MiscObject Function GetCredits() Global
{Form 0x0000000F, which in Fallout 4 is the bottle cap (Caps001).}
    Return Game.GetForm(0x0000000F) as MiscObject
EndFunction

Int Function GetDieRoll(Int MinResult = 1, Int NumberOfSides = 100, Int DebugDieRoll = -1) Global
{A random roll from MinResult to NumberOfSides, or DebugDieRoll when it is not -1, with a severity-1 trace.}
    If DebugDieRoll != -1
        Debug.Trace("Fusion:Starfield.GetDieRoll: DebugDieRoll is not -1", 1)
        Return DebugDieRoll
    EndIf
    Return Utility.RandomInt(MinResult, NumberOfSides)
EndFunction

Bool Function GetDieRollSuccess(Int Chance, Int MinResult = 1, Int NumberOfSides = 100, Int DebugDieRoll = -1, Int ForcedDieRoll = -1) Global
{True when the roll is Chance or lower. ForcedDieRoll (0 or more) is the roll unless DebugDieRoll is set.}
    Int roll = ForcedDieRoll
    If DebugDieRoll != -1 || ForcedDieRoll < 0
        roll = GetDieRoll(MinResult, NumberOfSides, DebugDieRoll)
    EndIf
    Return roll <= Chance
EndFunction

ActorValue Function GetInvulnerableAV() Global
{Fallout 4 has no Invulnerable actor value. Returns None.}
    Return None
EndFunction

Float Function GetLocalTime() Global
{The hour of day (GameHour).}
    Return (Game.GetFormFromFile(0x00000038, "Fallout4.esm") as GlobalVariable).GetValue()
EndFunction

Location Function GetMatchingLocation(Location ParentLocation = none, Keyword[] WantedKeywords = none, Keyword[] UnwantedKeywords = none, LocationRefType[] WantedRefTypes = none, LocationRefType[] UnwantedRefTypes = none, Bool MustFindAllWantedKeywords = true, Bool MustNotFindAnyUnwantedKeywords = true, Bool MustFindAllWantedRefTypes = true, Bool MustNotFindAnyUnwantedRefTypes = true) Global
{The first location Fusion:FO76.GetMatchingLocations finds, None when there is none.}
    Location[] found = Fusion:FO76.GetMatchingLocations(ParentLocation, WantedKeywords, UnwantedKeywords, WantedRefTypes, UnwantedRefTypes, MustFindAllWantedKeywords, MustNotFindAnyUnwantedKeywords, MustFindAllWantedRefTypes, MustNotFindAnyUnwantedRefTypes, 1)
    If found && found.Length > 0
        Return found[0]
    EndIf
    Return None
EndFunction

Int[] Function GetPlayerActiveDialogueUnsaidInfo() Global
{Starfield's unsaid-info list of the dialogue menu has no Fallout 4 counterpart. Returns None.}
    Return None
EndFunction

Quest[] Function GetPlayerActiveQuests() Native Global
{Running quests, neither completed nor failed, with at least one displayed open objective (the quest log's active quests).}

Function HideHudMenus() Global
{Starfield hides its HUD and ship HUD until the next menu; Fallout 4 has no such call. Does nothing.}
EndFunction

Bool Function IsGuardPursuingPlayer() Global
{Needs the crime pursuit state of guards. Returns False.}
    Return False
EndFunction

Bool Function IsPlayerInDialogue() Native Global
{True while the dialogue menu is open (MenuTopicManager).}

Bool Function IsPlayerInMessageBox() Native Global
{True while a message box is open (MessageBoxMenu).}

Bool Function IsPlayerLoitering() Global
{Starfield's loitering detection has no Fallout 4 counterpart. Returns False.}
    Return False
EndFunction

Function PlayBinkNoWait(String asFileName, Bool abInterruptible = false, Bool abMuteAudio = true, Bool abMuteMusic = true, Bool abLetterbox = true, Bool abIsNewGameBink = false, Bool aPlayDuringLoadingScreen = false) Global
{Fallout 4 PlayBink through CallGlobalFunctionNoWait; Starfield's aPlayDuringLoadingScreen is ignored.}
    Var[] args = new Var[6]
    args[0] = asFileName
    args[1] = abInterruptible
    args[2] = abMuteAudio
    args[3] = abMuteMusic
    args[4] = abLetterbox
    args[5] = abIsNewGameBink
    Utility.CallGlobalFunctionNoWait("Game", "PlayBink", args)
EndFunction

Bool Function PopPlayerTo(ObjectReference akTarget, Float afXOffset = 0.0, Float afYOffset = 0.0, Float afZOffset = 0.0, Bool abMatchRotation = true, Bool abCheckForCollision = false) Global
{Fallout 4 MoveTo of the player; abCheckForCollision is ignored. Returns False without a target.}
    If !akTarget
        Return False
    EndIf
    Game.GetPlayer().MoveTo(akTarget, afXOffset, afYOffset, afZOffset, abMatchRotation)
    Return True
EndFunction

Function RemoveFromAvailableCrew(Actor akActor) Native Global
{Removes the actor from the crew the player can assign. Needs a mod that provides this system; does nothing without one.}

Function RequestSaveByName(String asSaveName) Global
{The console's Save command (ExecuteConsole), which saves under that name.}
    ExecuteConsole("Save \"" + asSaveName + "\"")
EndFunction

Function SetLocalTime(Float afLocalTime) Global
{Sets the hour of day (GameHour, Fallout4.esm 0x38); see GetLocalTime.}
    (Game.GetFormFromFile(0x00000038, "Fallout4.esm") as GlobalVariable).SetValue(afLocalTime)
EndFunction

Function ShowMissionBoardMenu(Keyword akFilterByKeyword = None, Int iFaction = -1) Native Global
{Opens the mission board on the running mission quests at a ready stage (with akFilterByKeyword when given); accepting one sends OnMissionAccepted to the quest. iFaction (Starfield's board theme) is not shown. Needs a mod that provides a mission board; does nothing without one.}

; ---------------------------------------------------------------------------------------------------------
; InputEnableLayer
; ---------------------------------------------------------------------------------------------------------

Function EnableInventoryMenuAccess(InputEnableLayer akSelf, Bool aEnable = true) Global
{Fallout 4 layers only block every menu at once (EnableMenu). Does nothing.}
EndFunction

Function EnableLocationDiscovery(InputEnableLayer akSelf, Bool abEnable = true) Global
{Fallout 4 has no input layer for location discovery. Does nothing.}
EndFunction

Bool Function IsInventoryMenuAccessEnabled(InputEnableLayer akSelf) Global
{See EnableInventoryMenuAccess. Returns False.}
    Return False
EndFunction

Bool Function IsLocationDiscoveryEnabled(InputEnableLayer akSelf) Global
{See EnableLocationDiscovery. Returns False.}
    Return False
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Keyword
; ---------------------------------------------------------------------------------------------------------

Quest[] Function SendStoryEventAndWait(Keyword akSelf, Location akLoc = None, ObjectReference akRef1 = None, ObjectReference akRef2 = None, Int aiValue1 = 0, Int aiValue2 = 0) Global
{Fallout 4 SendStoryEventAndWait, which only reports success: returns None either way (Fallout 4 does not say which quests started).}
    akSelf.SendStoryEventAndWait(akLoc, akRef1, akRef2, aiValue1, aiValue2)
    Return None
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Location
; ---------------------------------------------------------------------------------------------------------

Form Function GetCurrentPlanet(Form akSelf) Native Global
{The planet (a Form) the location or reference is on, from a mod that adds ships; None without one. One global for Location and ObjectReference: akSelf is a Form.}

Float Function GetValue(Location akSelf, ActorValue akActorValue) Native Global
{Actor value stored on the location by SetValue (co-saved); 0.0 when never set (Fallout 4 locations have no actor values).}

Bool Function HasEverBeenExplored(Location akSelf) Global
{Fallout 4 locations track cleared, not explored (see Location.HasEverBeenCleared). Returns False.}
    Return False
EndFunction

Bool Function IsExplored(Location akSelf) Global
{See HasEverBeenExplored. Returns False.}
    Return False
EndFunction

Function ModValue(Location akSelf, ActorValue akActorValue, Float afAmount) Global
{Adds afAmount to the location's actor value.}
    SetValue(akSelf, akActorValue, GetValue(akSelf, akActorValue) + afAmount)
EndFunction

Function SetExplored(Location akSelf, Bool abExplored = true) Global
{See HasEverBeenExplored. Does nothing.}
EndFunction

Function SetFactionOwner(Location akSelf, Faction akFaction) Global
{Fallout 4 locations have no owner (cells and references do). Does nothing.}
EndFunction

Function SetMaxLevel(Location akSelf, Int aiMaxLevel) Global
{Fallout 4 keeps level ranges on encounter zones, not locations. Does nothing.}
EndFunction

Function SetMinLevel(Location akSelf, Int aiMinLevel) Global
{See SetMaxLevel. Does nothing.}
EndFunction

Function SetNeverResets(Location akSelf, Bool abFlag = true) Global
{Fallout 4 has no runtime never-resets flag on locations. Does nothing.}
EndFunction

Function SetValue(Location akSelf, ActorValue akActorValue, Float afValue) Native Global
{Stores an actor value on the location (co-saved).}

; ---------------------------------------------------------------------------------------------------------
; LocationAlias
; ---------------------------------------------------------------------------------------------------------

Function ClearAndRefillAlias(Alias akSelf) Global
{Clear then RefillAlias; RefillAlias is not implemented, so this would only clear. Does nothing.}
EndFunction

; ---------------------------------------------------------------------------------------------------------
; MagicEffect
; ---------------------------------------------------------------------------------------------------------

ActorValue Function GetAssociatedSkill(MagicEffect akSelf) Native Global
{The effect's skill as an ActorValue (Fallout 4 returns its name as a string).}

; ---------------------------------------------------------------------------------------------------------
; Math
; ---------------------------------------------------------------------------------------------------------

Float Function Clamp(Float ValueToClamp, Float afValueMin, Float afValueMax) Global
{ValueToClamp, kept between afValueMin and afValueMax.}
    Return Math.Max(Math.Min(ValueToClamp, afValueMax), afValueMin)
EndFunction

Float Function DaysAsHours(Float afDays) Global
{Days converted to hours.}
    Return afDays * 24.0
EndFunction

Float Function DaysAsMinutes(Float afDays) Global
{Days converted to minutes.}
    Return afDays * 24.0 * 60.0
EndFunction

Float Function DaysAsSeconds(Float afDays) Global
{Days converted to seconds.}
    Return afDays * 24.0 * 60.0 * 60.0
EndFunction

Int Function ExtractDigit(Int number, Int position, Int NonExistentDigit = -1) Global
{The decimal digit at position (0 = ones); NonExistentDigit past the number's first digit, and for 0 and negative numbers.}
    While position > 0 && number > 0
        number /= 10
        position -= 1
    EndWhile
    If position < 0 || number <= 0
        Return NonExistentDigit
    EndIf
    Return number % 10
EndFunction

Float Function HoursAsDays(Float afHours) Global
{Hours converted to days.}
    Return afHours / 24.0
EndFunction

Float Function MinutesAsDays(Float afMinutes) Global
{Minutes converted to days.}
    Return afMinutes / 24.0 / 60.0
EndFunction

Float Function Normalize(Float afValue, Float afMin, Float afMax) Global
{Where afValue lies between afMin (0.0) and afMax (1.0).}
    Return (afValue - afMin) / (afMax - afMin)
EndFunction

Int Function Round(Float afValueToRound) Global
{The nearest whole number; halves go away from zero.}
    ; Adding 0.5 first would itself round, turning 0.49999997 into 1 and shifting large whole numbers.
    Int whole = afValueToRound as Int
    Float fraction = afValueToRound - (whole as Float)
    If fraction >= 0.5
        whole += 1
    ElseIf fraction <= -0.5
        whole -= 1
    EndIf
    Return whole
EndFunction

Float Function SecondsAsDays(Float afSeconds) Global
{Seconds converted to days.}
    Return afSeconds / 24.0 / 60.0 / 60.0
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Message
; ---------------------------------------------------------------------------------------------------------

Function AttachLoadDoors(Message akSelf, ObjectReference[] aDoorRefsToAdd) Global
{Starfield attaches load doors to a message's map-marker text; Fallout 4 has no counterpart. Does nothing.}
EndFunction

Function ShowAsHelpMessage(Message akSelf, String asEvent, Float afDuration, Float afInterval, Int aiMaxTimes, String asContext = "", Int aiPriority = 0, Message GamepadMsg = None) Global
{Fallout 4 ShowAsHelpMessage; Starfield's gamepad message is ignored.}
    akSelf.ShowAsHelpMessage(asEvent, afDuration, afInterval, aiMaxTimes, asContext, aiPriority)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ObjectReference
; ---------------------------------------------------------------------------------------------------------

Function AddAliasedItem(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Int aiCount = 1, Bool abSilent = true) Global
{AddAliasedItemWithKeywords without keywords.}
    AddAliasedItemWithKeywords(akSelf, akItemToAdd, akAlias, aiCount, abSilent, None)
EndFunction

ObjectReference Function AddAliasedItemSingle(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Bool abSilent = true) Global
{One item placed in the alias and moved into this container.}
    Return AddAliasedItemWithKeywordsSingle(akSelf, akItemToAdd, akAlias, abSilent, None)
EndFunction

Function AddAliasedItemWithKeywords(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Int aiCount = 1, Bool abSilent = true, Keyword[] keywords = NONE) Global
{aiCount separate items, each in the alias (a collection alias takes them all) with the keywords.}
    While aiCount > 0
        AddAliasedItemWithKeywordsSingle(akSelf, akItemToAdd, akAlias, abSilent, keywords)
        aiCount -= 1
    EndWhile
EndFunction

ObjectReference Function AddAliasedItemWithKeywordsSingle(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Bool abSilent = true, Keyword[] keywords = NONE) Global
{Creates one item, puts it in the alias, adds the keywords and moves it into this container. None when it cannot be created.}
    ObjectReference itemRef = akSelf.PlaceAtMe(akItemToAdd, 1, False, True)
    If !itemRef
        Debug.Trace("Fusion:Starfield: failed to place " + akItemToAdd + " at " + akSelf)
        Return None
    EndIf
    InternalFillAlias(itemRef, akAlias)
    Int i = 0
    While keywords && i < keywords.Length
        itemRef.AddKeyword(keywords[i])
        i += 1
    EndWhile
    akSelf.AddItem(itemRef, 1, abSilent)
    Return itemRef
EndFunction

Bool Function AddSpell(ObjectReference akSelf, Spell akSpell, Bool abVerbose = true) Global
{Fallout 4 Actor.AddSpell; False when the reference is not an actor.}
    Actor target = akSelf as Actor
    Return target && target.AddSpell(akSpell, abVerbose)
EndFunction

Function AddToMapScanned(ObjectReference akSelf, Bool abAllowFastTravel = false) Global
{Fallout 4 AddToMap; Starfield's scanned flag has no counterpart.}
    akSelf.AddToMap(abAllowFastTravel)
EndFunction

Bool Function AreAllInTrigger(ObjectReference akSelf, ObjectReference[] refsToCheck) Native Global
{True when every reference of the array is inside this trigger (False for an empty array).}

Bool Function AreAnyInTrigger(ObjectReference akSelf, ObjectReference[] refsToCheck) Native Global
{True when any reference of the array is inside this trigger.}

Function AssignCrew(ObjectReference akSelf, Actor aCrewMember) Native Global
{Assigns the crew member to this ship or outpost. Needs a mod that provides this system; does nothing without one.}

Bool Function DispelSpell(ObjectReference akSelf, Spell akSpell) Global
{Fallout 4 Actor.DispelSpell; False when the reference is not an actor.}
    Actor target = akSelf as Actor
    Return target && target.DispelSpell(akSpell)
EndFunction

Bool Function Enable(ObjectReference akSelf, Bool abFadeIn = false) Global
{Fallout 4 Enable; returns whether the reference is enabled afterwards.}
    akSelf.Enable(abFadeIn)
    Return !akSelf.IsDisabled()
EndFunction

Bool Function EnableNoWait(ObjectReference akSelf, Bool abFadeIn = false) Global
{Fallout 4 EnableNoWait; returns True (the enable is queued).}
    akSelf.EnableNoWait(abFadeIn)
    Return True
EndFunction

ObjectReference[] Function GetAllRefsInTrigger(ObjectReference akSelf) Native Global
{Every reference currently inside this trigger volume.}

Actor Function GetCurrentShipRef(ObjectReference akSelf) Native Global
{The ship (an Actor) the reference is on, from a mod that adds ships; None without one.}

Int[] Function GetDebugTextColor(ObjectReference akSelf) Global
{Starfield's debug text billboards have no Fallout 4 counterpart. Returns None.}
    Return None
EndFunction

Int Function GetDebugTextSize(ObjectReference akSelf) Global
{See GetDebugTextColor. Returns 0.}
    Return 0
EndFunction

String Function GetDebugTextString(ObjectReference akSelf) Global
{See GetDebugTextColor. Returns "".}
    Return ""
EndFunction

Float Function GetGravityScale(ObjectReference akSelf) Native Global
{The gravity scale where the reference is; 1.0 unless a mod provides another.}

Cell Function GetLinkedCell(ObjectReference akSelf, Keyword akKeyword) Global
{Starfield links cells (ship interiors) by keyword; Fallout 4 has no linked cells. Returns None.}
    Return None
EndFunction

ObjectReference[] Function GetSingleRefArray(ObjectReference akSelf) Global
{A one-element array holding this reference.}
    ObjectReference[] refs = new ObjectReference[1]
    refs[0] = akSelf
    Return refs
EndFunction

GlobalVariable Function GetValueEnumGlobal(ObjectReference akSelf, ActorValue akAV, GlobalVariable[] akEnumGlobals) Global
{The first global whose value equals this reference's actor value, None when no global matches.}
    Float value = akSelf.GetValue(akAV)
    Int i = 0
    While akEnumGlobals && i < akEnumGlobals.Length
        If akEnumGlobals[i] && akEnumGlobals[i].GetValue() == value
            Return akEnumGlobals[i]
        EndIf
        i += 1
    EndWhile
    Return None
EndFunction

Int Function GetValueInt(ObjectReference akSelf, ActorValue akAV) Global
{The actor value as an Int, without its fraction.}
    Return akSelf.GetValue(akAV) as Int
EndFunction

Float Function GetWeightInContainer(ObjectReference akSelf) Native Global
{Total weight of the items in this container.}

Bool Function HasMagicEffect(ObjectReference akSelf, MagicEffect akMagicEffect) Global
{Fallout 4 Actor.HasMagicEffect; False when the reference is not an actor.}
    Actor target = akSelf as Actor
    Return target && target.HasMagicEffect(akMagicEffect)
EndFunction

Int Function IncrementLoopingValue(ObjectReference akSelf, ActorValue akAV, Int aiMaxValue, Int aiIncrementAmount = 1) Global
{Adds aiIncrementAmount to the actor value and wraps past aiMaxValue to 0. Returns the new value.}
    Int looped = (GetValueInt(akSelf, akAV) + aiIncrementAmount) % (aiMaxValue + 1)
    akSelf.SetValue(akAV, looped)
    Return looped
EndFunction

Bool Function IsDebugTextBillboard(ObjectReference akSelf) Global
{See GetDebugTextColor. Returns False.}
    Return False
EndFunction

Bool Function IsDoorInaccessible(ObjectReference akSelf) Global
{Fallout 4 keeps inaccessibility on the door base form, not per reference. Returns False.}
    Return False
EndFunction

Bool Function IsInTrigger(ObjectReference akSelf, ObjectReference refToCheck) Native Global
{True while refToCheck is inside this trigger volume (the engine's active-trigger list).}

Function Lock(ScriptObject akSelf, Bool abLock = true, Bool abAsOwner = false, Bool abTraverseLinkedLockables = true) Global
{Fallout 4 Lock (which already locks linked lockables); with a RefCollectionAlias, every reference in it. abTraverseLinkedLockables is ignored.}
    ObjectReference ref = akSelf as ObjectReference
    If ref
        ref.Lock(abLock, abAsOwner)
        Return
    EndIf
    RefCollectionAlias collection = akSelf as RefCollectionAlias
    Int i = 0
    While collection && i < collection.GetCount()
        collection.GetAt(i).Lock(abLock, abAsOwner)
        i += 1
    EndWhile
EndFunction

ObjectReference Function MakeAliasedRefFromInventory(ObjectReference akSelf, Form akObject, Alias akAlias) Global
{Drops one akObject from this inventory as a reference, fills the alias with it and puts it back (it stays a persistent reference in the container).}
    ObjectReference itemRef = akSelf.DropObject(akObject, 1)
    If !itemRef
        Return None
    EndIf
    InternalFillAlias(itemRef, akAlias)
    akSelf.AddItem(itemRef, 1, True)
    Return itemRef
EndFunction

Function ModValueTo(ObjectReference akSelf, ActorValue akAV, Float afValue) Global
{Brings the actor value to afValue with ModValue.}
    akSelf.ModValue(akAV, afValue - akSelf.GetValue(akAV))
EndFunction

Function MoveNear(ObjectReference akSelf, ObjectReference akTarget, Int positionVal = 0, Int distanceVal = 0, Int facingVal = 0) Global
{Moves the reference next to akTarget, by Starfield's distance, position and facing codes and both objects' Fallout 4 GetWidth/Height/Length; facing is relative to looking at akTarget.}
    Float distance = Math.Max(akSelf.GetWidth(), Math.Max(akSelf.GetHeight(), akSelf.GetLength())) + Math.Max(akTarget.GetWidth(), Math.Max(akTarget.GetHeight(), akTarget.GetLength()))
    If distanceVal == -2
        distanceVal = Utility.RandomInt(0, 4)
    ElseIf distanceVal == -3
        distanceVal = Utility.RandomInt(2, 3)
    EndIf
    If distanceVal == 0
        distance += Utility.RandomFloat(200, 400)
    ElseIf distanceVal == 1
        distance += Utility.RandomFloat(600, 1000)
    ElseIf distanceVal == 2
        distance += Utility.RandomFloat(1200, 2000)
    ElseIf distanceVal == 3
        distance += Utility.RandomFloat(2500, 5000)
    ElseIf distanceVal == 4
        distance += Utility.RandomFloat(6000, 10000)
    EndIf
    If positionVal == -2
        positionVal = Utility.RandomInt(0, 6)
    EndIf
    Float[] offsets = new Float[3]
    Float a = Utility.RandomFloat(-1, 1)
    Float b = Utility.RandomFloat(-1, 1)
    If positionVal == -1
        offsets[1] = distance
    ElseIf positionVal == 0
        offsets[0] = distance * 0.1 * a
        offsets[1] = distance
        offsets[2] = distance * 0.1 * b
    ElseIf positionVal == 1
        offsets[0] = distance * 0.2 * a
        offsets[1] = distance
        offsets[2] = distance * 0.2 * b
    ElseIf positionVal == 2
        offsets[0] = distance * 0.2 * a
        offsets[1] = -distance
        offsets[2] = distance * 0.2 * b
    ElseIf positionVal == 3
        offsets[0] = distance * 0.2 * a
        offsets[1] = distance * 0.2 * b
        offsets[2] = distance
    ElseIf positionVal == 4
        offsets[0] = distance * 0.2 * a
        offsets[1] = distance * 0.2 * b
        offsets[2] = -distance
    ElseIf positionVal == 5
        offsets[0] = -distance
        offsets[1] = distance * 0.2 * a
        offsets[2] = distance * 0.2 * b
    ElseIf positionVal == 6
        offsets[0] = distance
        offsets[1] = distance * 0.2 * a
        offsets[2] = distance * 0.2 * b
    EndIf
    InternalMoveToOffset(akSelf, akTarget, offsets)
    If facingVal == -2
        facingVal = Utility.RandomInt(0, 7)
    EndIf
    If facingVal == -3
        akSelf.SetAngle(Utility.RandomFloat(0, 360), Utility.RandomFloat(0, 360), Utility.RandomFloat(0, 360))
        Return
    EndIf
    Float toward = akSelf.GetAngleZ() + akSelf.GetHeadingAngle(akTarget)
    Float spread = Utility.RandomFloat(-1, 1)
    Float ax = 0.0
    If facingVal == 0
        toward += 15.0 * spread
    ElseIf facingVal == 1
        toward += 30.0 * spread
    ElseIf facingVal == 2
        toward += 180.0 + 15.0 * spread
    ElseIf facingVal == 3
        toward += 180.0 + 30.0 * spread
    ElseIf facingVal == 4
        toward += 90.0 + 30.0 * spread
    ElseIf facingVal == 5
        toward += -90.0 + 30.0 * spread
    ElseIf facingVal == 6
        ax = -90.0 + 30.0 * spread
    ElseIf facingVal == 7
        ax = 90.0 + 30.0 * spread
    EndIf
    akSelf.SetAngle(ax, 0.0, toward)
EndFunction

Function MoveTo(ObjectReference akSelf, ObjectReference akTarget, Float afXOffset = 0.0, Float afYOffset = 0.0, Float afZOffset = 0.0, Bool abMatchRotation = true, Bool abRotateOffset = false) Global
{Fallout 4 MoveTo; with abRotateOffset the offsets turn with akTarget's heading (x right, y forward).}
    If !abRotateOffset
        akSelf.MoveTo(akTarget, afXOffset, afYOffset, afZOffset, abMatchRotation)
        Return
    EndIf
    Float heading = akTarget.GetAngleZ()
    akSelf.MoveTo(akTarget, afXOffset * Math.Cos(heading) + afYOffset * Math.Sin(heading), afYOffset * Math.Cos(heading) - afXOffset * Math.Sin(heading), afZOffset, abMatchRotation)
EndFunction

Function OpenOneWayTransferMenu(ObjectReference akSelf, Bool aIsGiveOnly, FormList aFilterList = None) Global
{Starfield's give-only / take-only container menu has no Fallout 4 counterpart. Does nothing.}
EndFunction

Actor Function PlaceActorAtMe(ObjectReference akSelf, ActorBase akActorToPlace, Int aiLevelMod = 4, Location akEncLoc = None, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true, Float[] akOffsetValues = none, Bool abSnapOffsetToNavmesh = true) Global
{Fusion:FO76.PlaceActorAtMe (persist / disabled / delete-when-able), then Starfield's offset array; akEncLoc and navmesh snapping are ignored.}
    Actor placed = Fusion:FO76.PlaceActorAtMe(akSelf, akActorToPlace, aiLevelMod, akEncLoc, abForcePersist, abInitiallyDisabled, abDeleteWhenAble)
    If placed && akOffsetValues
        InternalMoveToOffset(placed, akSelf, akOffsetValues)
    EndIf
    Return placed
EndFunction

ObjectReference Function PlaceAtMe(ObjectReference akSelf, Form akFormToPlace, Int aiCount = 1, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true, Float[] akOffsetValues = none, Alias akAliasToFill = None, Bool abSnapOffsetToNavmesh = true) Global
{Fallout 4 PlaceAtMe, then Starfield's offset array [x right, y forward, z up, angles] and the alias fill; navmesh snapping is ignored.}
    ObjectReference placed = akSelf.PlaceAtMe(akFormToPlace, aiCount, abForcePersist, abInitiallyDisabled, abDeleteWhenAble)
    If placed && akOffsetValues
        InternalMoveToOffset(placed, akSelf, akOffsetValues)
    EndIf
    If placed && akAliasToFill
        InternalFillAlias(placed, akAliasToFill)
    EndIf
    Return placed
EndFunction

Actor Function PlaceDuplicateActorAtMe(ObjectReference akSelf, Actor akActorToDuplicate, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true, Float[] akOffsetValues = none, Alias akAliasToFill = None, Bool abSnapOffsetToNavmesh = true) Global
{Places a new actor of the source's leveled base (Fallout 4 cannot copy a live actor's state), then the offset array and alias fill.}
    If !akActorToDuplicate
        Return None
    EndIf
    Actor placed = Fusion:FO76.PlaceActorAtMe(akSelf, akActorToDuplicate.GetLeveledActorBase(), 4, None, abForcePersist, abInitiallyDisabled, abDeleteWhenAble)
    If placed && akOffsetValues
        InternalMoveToOffset(placed, akSelf, akOffsetValues)
    EndIf
    If placed && akAliasToFill
        InternalFillAlias(placed, akAliasToFill)
    EndIf
    Return placed
EndFunction

ObjectReference Function PlaceLockedRefKeyAtMe(ObjectReference akSelf, ObjectReference aLockedRef, Int aiCount = 1, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true) Global
{Places the key of aLockedRef's lock (InternalLockKey) here; None when the lock has no key.}
    Form lockKey = InternalLockKey(aLockedRef)
    If !lockKey
        Return None
    EndIf
    Return akSelf.PlaceAtMe(lockKey, aiCount, abForcePersist, abInitiallyDisabled, abDeleteWhenAble)
EndFunction

Bool Function PlayAnimation(ObjectReference akSelf, String asAnimation) Global
{Fallout 4 PlayAnimation reaches behavior graphs only. A converted model has none and carries its graph's clips as NIF controller sequences named by event.}
    Return akSelf.PlayAnimation(asAnimation) || akSelf.PlayGamebryoAnimation(asAnimation, True)
EndFunction

Bool Function PlayAnimationAndWait(ObjectReference akSelf, String asAnimation, String asEventName) Global
{See PlayAnimation. A NIF controller sequence plays without the wait: it sends no event when it ends.}
    Return akSelf.PlayAnimationAndWait(asAnimation, asEventName) || akSelf.PlayGamebryoAnimation(asAnimation, True)
EndFunction

Function RemoveAllItems(ObjectReference akSelf, ObjectReference akTransferTo = None, Bool abKeepOwnership = false, Bool abRespectTargetCapacity = false) Global
{Fallout 4 RemoveAllItems; Starfield's abRespectTargetCapacity is ignored.}
    akSelf.RemoveAllItems(akTransferTo, abKeepOwnership)
EndFunction

Function RemoveAllItemsEx(ObjectReference akSelf, ObjectReference akTransferTo = None, Bool abKeepOwnership = false, Bool abRespectTargetCapacity = false, Bool abSilent = false) Global
{Fallout 4 RemoveAllItems (already silent); capacity and silent flags are ignored.}
    akSelf.RemoveAllItems(akTransferTo, abKeepOwnership)
EndFunction

Function SetDebugTextBillboard(ObjectReference akSelf, Bool abBillboard = true) Global
{See GetDebugTextColor. Does nothing.}
EndFunction

Function SetDebugTextColor(ObjectReference akSelf, Int aiRed, Int aiGreen, Int aiBlue, Int aiAlpha = 255) Global
{See GetDebugTextColor. Does nothing.}
EndFunction

Function SetDebugTextSize(ObjectReference akSelf, Int aiFontSize) Global
{See GetDebugTextColor. Does nothing.}
EndFunction

Function SetDebugTextString(ObjectReference akSelf, String asText) Global
{See GetDebugTextColor. Does nothing.}
EndFunction

Function SetDoorInaccessible(ObjectReference akSelf, Bool abInaccessible) Global
{See IsDoorInaccessible. Does nothing.}
EndFunction

Function SetLinkedRef(ObjectReference akSelf, ObjectReference akLinkedRef, Keyword apKeyword = NONE, Bool abPromoteParentRefr = true) Global
{Fallout 4 SetLinkedRef; abPromoteParentRefr is ignored.}
    akSelf.SetLinkedRef(akLinkedRef, apKeyword)
EndFunction

Function SetMapMarkerCategory(ObjectReference akSelf, Int iCategory = 0) Global
{Starfield map-marker categories have no Fallout 4 counterpart. Does nothing.}
EndFunction

Function SetMapMarkerType(ObjectReference akSelf, Int iType = 0) Global
{Starfield's marker type numbers do not match Fallout 4's icon list. Does nothing.}
EndFunction

Function SetMapMarkerUnexploredName(ObjectReference akSelf, Message aName) Global
{Fallout 4 markers have one name. Does nothing.}
EndFunction

Function SetMarkerDiscovered(ObjectReference akSelf) Global
{Fallout 4 AddToMap (shows the marker, no fast travel).}
    akSelf.AddToMap(False)
EndFunction

Function SetMarkerUndiscoveredVisibility(ObjectReference akSelf, Int iVisibilityEnum = 0) Global
{Fallout 4 has no undiscovered-visibility setting. Does nothing.}
EndFunction

Function StartSequence(ObjectReference akSelf, String aSequenceName, Bool aAttach, Float afWeight = 1.0) Global
{Fallout 4 PlayGamebryoAnimation (NIF controller sequences); aAttach and afWeight are ignored.}
    akSelf.PlayGamebryoAnimation(aSequenceName, True)
EndFunction

Function StartSequenceOnReferences(String aSequenceName, ObjectReference[] aRefs, Bool aAttach) Global
{StartSequence on each reference.}
    Int i = 0
    While aRefs && i < aRefs.Length
        If aRefs[i]
            aRefs[i].PlayGamebryoAnimation(aSequenceName, True)
        EndIf
        i += 1
    EndWhile
EndFunction

Function StopAllSequences(ObjectReference akSelf) Global
{See StopSequence. Does nothing.}
EndFunction

Function StopAllSequencesOnReferences(ObjectReference[] aRefs) Global
{See StopSequence. Does nothing.}
EndFunction

Function StopSequence(ObjectReference akSelf, String aSequenceName) Global
{Fallout 4 Papyrus cannot stop a Gamebryo sequence. Does nothing.}
EndFunction

Bool Function TryToAddToFaction(ObjectReference akSelf, Faction akFaction) Global
{Adds the actor to the faction. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.AddToFaction(akFaction)
    EndIf
    Return target != None
EndFunction

Bool Function TryToEvaluatePackage(ObjectReference akSelf) Global
{Makes the actor evaluate its packages. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.EvaluatePackage()
    EndIf
    Return target != None
EndFunction

Bool Function TryToKill(ScriptObject akSelf, ObjectReference akKiller = NONE) Global
{Kills the actor, or the actor in a ReferenceAlias. False when there is none.}
    ObjectReference ref = akSelf as ObjectReference
    ReferenceAlias refAlias = akSelf as ReferenceAlias
    If !ref && refAlias
        ref = refAlias.GetReference()
    EndIf
    Actor target = ref as Actor
    If target
        target.Kill(akKiller as Actor)
    EndIf
    Return target != None
EndFunction

Bool Function TryToRemoveFromAllFactions(ObjectReference akSelf) Global
{Removes the actor from all factions. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.RemoveFromAllFactions()
    EndIf
    Return target != None
EndFunction

Bool Function TryToRemoveFromFaction(ObjectReference akSelf, Faction akFaction) Global
{Removes the actor from the faction. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.RemoveFromFaction(akFaction)
    EndIf
    Return target != None
EndFunction

Bool Function TryToSetEssential(ObjectReference akSelf, Bool bSetEssential = True) Global
{Sets or clears essential on the actor. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.SetEssential(bSetEssential)
    EndIf
    Return target != None
EndFunction

Bool Function TryToSetGhost(ObjectReference akSelf, Bool bSetGhost = True) Global
{Sets or clears ghost on the actor. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.SetGhost(bSetGhost)
    EndIf
    Return target != None
EndFunction

Bool Function TryToSetProtected(ObjectReference akSelf, Bool bSetProtected = True) Global
{Sets or clears protected on the actor. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.SetProtected(bSetProtected)
    EndIf
    Return target != None
EndFunction

Bool Function TryToStartCombat(ObjectReference akSelf, ObjectReference akTarget, Bool abPreferredTarget = false) Global
{Makes the actor start combat with akTarget. False when either is not an actor.}
    Actor target = akTarget as Actor
    Actor attacker = akSelf as Actor
    If !target || !attacker
        Return False
    EndIf
    attacker.StartCombat(target, abPreferredTarget)
    Return True
EndFunction

Bool Function TryToStopCombat(ObjectReference akSelf) Global
{Stops the actor's combat. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.StopCombat()
    EndIf
    Return target != None
EndFunction

Bool Function TryToStopCombatAlarm(ObjectReference akSelf) Global
{Stops the combat alarm on the actor. False when this is not an actor.}
    Actor target = akSelf as Actor
    If target
        target.StopCombatAlarm()
    EndIf
    Return target != None
EndFunction

Function UnassignCrew(ObjectReference akSelf, Actor aCrewMember) Native Global
{Removes the crew member from this ship or outpost. Needs a mod that provides this system; does nothing without one.}

; ---------------------------------------------------------------------------------------------------------
; Quest
; ---------------------------------------------------------------------------------------------------------

ObjectReference[] Function GetCurrentStageTargets(Quest akSelf) Global
{Needs the quest-target list of the displayed objectives. Returns None.}
    Return None
EndFunction

Float Function GetQuestTimeRemaining(Quest akSelf) Native Global
{Game hours left on the timer, 0.0 without one.}

Bool Function IsQuestTimerPaused(Quest akSelf) Native Global
{True while the timer is paused.}

Function ModQuestTimer(Quest akSelf, Float afModValue) Native Global
{Adds afModValue game hours (negative shortens) and calls OnQuestTimerMod(2).}

Function PauseQuestTimer(Quest akSelf, Bool abPause = true) Native Global
{Pauses (abPause) or resumes the timer; calls OnQuestTimerPause(2) / OnQuestTimerResume(2) when the state changes.}

Function SetObjectiveActive(Quest akSelf, Int aiObjective, Bool abForceRedisplay = true) Global
{Displays the objective again, no longer failed or completed.}
    If akSelf.IsObjectiveCompleted(aiObjective)
        akSelf.SetObjectiveCompleted(aiObjective, False)
    EndIf
    If akSelf.IsObjectiveFailed(aiObjective)
        akSelf.SetObjectiveFailed(aiObjective, False)
    EndIf
    akSelf.SetObjectiveDisplayed(aiObjective, True, abForceRedisplay)
EndFunction

Function SetObjectiveDisplayedAtTop(Quest akSelf, Int aiObjective) Global
{Fallout 4 orders objectives itself. Does nothing.}
EndFunction

Function SetObjectiveFailedIfNotCompleted(Quest akSelf, Int aiObjective) Global
{Fails the objective unless it is completed.}
    If !akSelf.IsObjectiveCompleted(aiObjective)
        akSelf.SetObjectiveFailed(aiObjective)
    EndIf
EndFunction

Function SetStageNoWait(Quest akSelf, Int aiStage) Global
{SetStage through CallFunctionNoWait (returns at once; the stage runs on its own stack).}
    Var[] args = new Var[1]
    args[0] = aiStage
    akSelf.CallFunctionNoWait("SetStage", args)
EndFunction

Bool Function StartNoWait(Quest akSelf) Global
{Start through CallFunctionNoWait; True when the quest exists (not whether it started).}
    If !akSelf
        Return False
    EndIf
    akSelf.CallFunctionNoWait("Start", new Var[0])
    Return True
EndFunction

Function StartQuestTimer(Quest akSelf, Float afTimeInHours = -1.0) Native Global
{Starts (or restarts) the quest timer for afTimeInHours game hours and calls OnQuestTimerStart(2) on the quest's scripts; -1 (Starfield's time stored on the quest) does nothing, Fallout 4 quests store none. Co-saved.}

Function StopQuestTimer(Quest akSelf) Native Global
{Stops the timer and calls OnQuestTimerEnd(2). At expiry the poller calls OnQuestTimerEnd(0).}

; ---------------------------------------------------------------------------------------------------------
; RefCollectionAlias
; ---------------------------------------------------------------------------------------------------------

Actor[] Function GetActorArray(RefCollectionAlias akSelf) Global
{Every actor in the collection (non-actors skipped).}
    Actor[] out = new Actor[0]
    Int i = 0
    While i < akSelf.GetCount()
        Actor current = akSelf.GetAt(i) as Actor
        If current
            out.Add(current)
        EndIf
        i += 1
    EndWhile
    Return out
EndFunction

ObjectReference[] Function GetArray(RefCollectionAlias akSelf) Global
{Every reference in the collection (GetAt over GetCount; Papyrus arrays hold at most 128).}
    ObjectReference[] out = new ObjectReference[0]
    Int i = 0
    While i < akSelf.GetCount()
        out.Add(akSelf.GetAt(i))
        i += 1
    EndWhile
    Return out
EndFunction

Int Function GetCountAliveAnd3DLoaded(RefCollectionAlias akSelf) Global
{How many references are loaded and not dead actors.}
    Int count = 0
    Int i = 0
    While i < akSelf.GetCount()
        ObjectReference current = akSelf.GetAt(i)
        Actor currentActor = current as Actor
        If current && current.Is3DLoaded() && (!currentActor || !currentActor.IsDead())
            count += 1
        EndIf
        i += 1
    EndWhile
    Return count
EndFunction

Int Function GetCountDead(RefCollectionAlias akSelf) Global
{How many of the collection's actors are dead.}
    Int count = 0
    Int i = 0
    While i < akSelf.GetCount()
        Actor current = akSelf.GetActorAt(i)
        If current && current.IsDead()
            count += 1
        EndIf
        i += 1
    EndWhile
    Return count
EndFunction

Int Function GetCountDeadOr3DUnloaded(RefCollectionAlias akSelf) Global
{How many references are unloaded or dead actors.}
    Int count = 0
    Int i = 0
    While i < akSelf.GetCount()
        ObjectReference current = akSelf.GetAt(i)
        Actor currentActor = current as Actor
        If current && (!current.Is3DLoaded() || (currentActor && currentActor.IsDead()))
            count += 1
        EndIf
        i += 1
    EndWhile
    Return count
EndFunction

Int Function GetCountDisabled(RefCollectionAlias akSelf) Global
{How many references of the collection are disabled.}
    Int disabledCount = 0
    Int remaining = akSelf.GetCount()
    While remaining > 0
        remaining -= 1
        If akSelf.GetAt(remaining).IsDisabled()
            disabledCount += 1
        EndIf
    EndWhile
    Return disabledCount
EndFunction

ObjectReference Function GetRandom(RefCollectionAlias akSelf) Global
{A random reference of the collection, None when it is empty.}
    If akSelf.GetCount() == 0
        Return None
    EndIf
    Return akSelf.GetAt(Utility.RandomInt(0, akSelf.GetCount() - 1))
EndFunction

ObjectReference[] Function GetRandomObjects(RefCollectionAlias akSelf, Int aiNumberToGet = 0) Global
{aiNumberToGet distinct random references (fewer when the collection is smaller).}
    ObjectReference[] pool = GetArray(akSelf)
    ObjectReference[] out = new ObjectReference[0]
    While out.Length < aiNumberToGet && pool.Length > 0
        Int pick = Utility.RandomInt(0, pool.Length - 1)
        out.Add(pool[pick])
        pool.Remove(pick)
    EndWhile
    Return out
EndFunction

Bool Function HasDetectionLOS(RefCollectionAlias akSelf, Actor actorTarget) Global
{True when any actor in the collection has detection line of sight to actorTarget.}
    Int i = 0
    While i < akSelf.GetCount()
        Actor current = akSelf.GetAt(i) as Actor
        If current && current.HasDetectionLOS(actorTarget)
            Return True
        EndIf
        i += 1
    EndWhile
    Return False
EndFunction

Bool Function IsDetectedBy(RefCollectionAlias akSelf, Actor detectionTarget) Global
{True when any actor in the collection detects detectionTarget.}
    Int i = 0
    While i < akSelf.GetCount()
        Actor current = akSelf.GetAt(i) as Actor
        If current && detectionTarget.IsDetectedBy(current)
            Return True
        EndIf
        i += 1
    EndWhile
    Return False
EndFunction

Function KillAll(RefCollectionAlias akSelf, ObjectReference akKiller = NONE) Global
{TryToKill on each reference; the killer may be any reference.}
    Int i = 0
    While i < akSelf.GetCount()
        TryToKill(akSelf.GetAt(i), akKiller)
        i += 1
    EndWhile
EndFunction

Function MoveAllToPackageLocation(RefCollectionAlias akSelf) Global
{Moves every actor of the collection to its package location.}
    Int i = 0
    While i < akSelf.GetCount()
        Actor current = akSelf.GetAt(i) as Actor
        If current
            current.MoveToPackageLocation()
        EndIf
        i += 1
    EndWhile
EndFunction

Int Function RemoveDisabled(RefCollectionAlias akSelf) Global
{Takes the disabled references out of the collection and returns how many there were.}
    Int removedCount = 0
    ; Last to first: a removal only shifts references already checked.
    Int index = akSelf.GetCount() - 1
    While index >= 0
        ObjectReference member = akSelf.GetAt(index)
        If member.IsDisabled()
            akSelf.RemoveRef(member)
            removedCount += 1
        EndIf
        index -= 1
    EndWhile
    Return removedCount
EndFunction

Function RemoveRefCollection(RefCollectionAlias akSelf, RefCollectionAlias refCollectionAliasToRemove) Global
{Removes the other collection's references from this one.}
    Int i = 0
    Int count = refCollectionAliasToRemove.GetCount()
    While i < count
        akSelf.RemoveRef(refCollectionAliasToRemove.GetAt(i))
        i += 1
    EndWhile
EndFunction

Function SetGhost(RefCollectionAlias akSelf, Bool bSetGhost = True) Global
{TryToSetGhost on each reference.}
    Int i = 0
    While i < akSelf.GetCount()
        TryToSetGhost(akSelf.GetAt(i), bSetGhost)
        i += 1
    EndWhile
EndFunction

Function SetOpen(RefCollectionAlias akSelf, Bool abOpen = true) Global
{Opens or closes every reference of the collection.}
    Int index = 0
    Int refCount = akSelf.GetCount()
    While index < refCount
        akSelf.GetAt(index).SetOpen(abOpen)
        index += 1
    EndWhile
EndFunction

Function SetUnconscious(RefCollectionAlias akSelf, Bool abUnconscious = true) Global
{Sets or clears unconscious on every actor of the collection.}
    Int i = 0
    While i < akSelf.GetCount()
        Actor current = akSelf.GetActorAt(i)
        If current
            current.SetUnconscious(abUnconscious)
        EndIf
        i += 1
    EndWhile
EndFunction

Function StartCombatAll(RefCollectionAlias akSelf, ObjectReference akCombatTarget) Global
{TryToStartCombat on each reference; the target may be any reference.}
    Int i = 0
    While i < akSelf.GetCount()
        TryToStartCombat(akSelf.GetAt(i), akCombatTarget)
        i += 1
    EndWhile
EndFunction

Function StopCombat(RefCollectionAlias akSelf) Global
{TryToStopCombat on each reference.}
    Int i = 0
    While i < akSelf.GetCount()
        TryToStopCombat(akSelf.GetAt(i))
        i += 1
    EndWhile
EndFunction

Function StopCombatAlarm(RefCollectionAlias akSelf) Global
{TryToStopCombatAlarm on each reference.}
    Int i = 0
    While i < akSelf.GetCount()
        TryToStopCombatAlarm(akSelf.GetAt(i))
        i += 1
    EndWhile
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ReferenceAlias
; ---------------------------------------------------------------------------------------------------------

Bool Function TryIsLocked(ReferenceAlias akSelf) Global
{True when the alias's reference is locked. False when the alias is empty.}
    ObjectReference ref = akSelf.GetReference()
    Return ref && ref.IsLocked()
EndFunction

Bool Function TryToDelete(ReferenceAlias akSelf) Global
{Deletes the alias's reference. False when the alias is empty.}
    ObjectReference heldRef = akSelf.GetReference()
    If !heldRef
        Return False
    EndIf
    heldRef.Delete()
    Return True
EndFunction

Faction Function TryToGetCrimeFaction(ReferenceAlias akSelf) Global
{The crime faction of the alias's actor, None when there is no actor.}
    Actor current = akSelf.GetActorRef()
    If current
        Return current.GetCrimeFaction()
    EndIf
    Return None
EndFunction

Location Function TryToGetCurrentLocation(ReferenceAlias akSelf) Global
{The location the alias's reference is in, None when the alias is empty.}
    ObjectReference heldRef = akSelf.GetReference()
    If !heldRef
        Return None
    EndIf
    Return heldRef.GetCurrentLocation()
EndFunction

Bool Function TryToMoveNear(ReferenceAlias akSelf, ObjectReference akTarget, Int positionVal = 0, Int distanceVal = 0, Int facingVal = 0) Global
{MoveNear for the alias's reference. False when the alias is empty or akTarget is None.}
    ObjectReference ref = akSelf.GetReference()
    If !ref || !akTarget
        Return False
    EndIf
    MoveNear(ref, akTarget, positionVal, distanceVal, facingVal)
    Return True
EndFunction

Function TryToPlayerPayFine(ReferenceAlias akSelf, Bool abRemoveStolenItems = true, Bool abGoToJail = true) Global
{The player pays the fine of the alias's crime faction. Does nothing when there is none.}
    Faction crimeFaction = TryToGetCrimeFaction(akSelf)
    If crimeFaction
        crimeFaction.PlayerPayCrimeGold(abRemoveStolenItems, abGoToJail)
    EndIf
EndFunction

Function TryToSendPlayerToJail(ReferenceAlias akSelf, Bool abRemoveInventory = true, Bool abRealJail = false) Global
{Sends the player to jail for the alias's crime faction. Does nothing when there is none.}
    Faction crimeFaction = TryToGetCrimeFaction(akSelf)
    If crimeFaction
        crimeFaction.SendPlayerToJail(abRemoveInventory, abRealJail)
    EndIf
EndFunction

Function TryToSetPlayerResistingArrest(ReferenceAlias akSelf) Global
{The alias's actor treats the player as resisting arrest. Does nothing when there is no actor.}
    Actor guard = akSelf.GetActorRef()
    If guard
        guard.SetPlayerResistingArrest()
    EndIf
EndFunction

; ---------------------------------------------------------------------------------------------------------
; ScriptObject
; ---------------------------------------------------------------------------------------------------------

Function PauseTimer(ScriptObject akSelf, Int aiTimerID, Bool abPause = true) Global
{Pauses (cancels, keeping its seconds left) or resumes (restarts with them) the script's real-time timer; nothing happens without one, or when it already is in that state. Paused timers are co-saved.}
    Float secondsLeft = InternalPauseTimer(akSelf, aiTimerID, abPause)
    If secondsLeft < 0.0
        Return
    EndIf
    If abPause
        akSelf.CancelTimer(aiTimerID)
    Else
        akSelf.StartTimer(secondsLeft, aiTimerID)
    EndIf
EndFunction

Function RegisterForActorValueChangedEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue) Global
{Calls akSelf's Function OnActorValueChanged(ObjectReference akObjRef, ActorValue akActorValue) whenever the value changes (polled 4x a second; kept across saves).}
    InternalActorValueEvent(akSelf, akObjRef, akActorValue, 0, 0.0, 1)
EndFunction

Function RegisterForActorValueGreaterThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue) Global
{Calls akSelf's Function OnActorValueGreaterThan(ObjectReference akObjRef, ActorValue akActorValue) once, when the value changes to above afCompareValue (re-register to keep receiving it).}
    InternalActorValueEvent(akSelf, akObjRef, akActorValue, 1, afCompareValue, 1)
EndFunction

Function RegisterForActorValueLessThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue) Global
{Calls akSelf's Function OnActorValueLessThan(ObjectReference akObjRef, ActorValue akActorValue) once, when the value changes to below afCompareValue (re-register to keep receiving it).}
    InternalActorValueEvent(akSelf, akObjRef, akActorValue, 2, afCompareValue, 1)
EndFunction

Function RegisterForHitEventAggressorFactionArray(ScriptObject akSelf, ScriptObject akTarget, Faction[] akAggressorFilterFactionArray, Form akSourceFilter = None, Form akProjectileFilter = None, Int aiPowerFilter = -1, Int aiSneakFilter = -1, Int aiBashFilter = -1, Int aiBlockFilter = -1, Bool abMatch = true) Global
{One FO4 RegisterForHitEvent per faction.}
    If !akAggressorFilterFactionArray
        Return
    EndIf
    Int index = 0
    While index < akAggressorFilterFactionArray.Length
        akSelf.RegisterForHitEvent(akTarget, akAggressorFilterFactionArray[index], akSourceFilter, akProjectileFilter, aiPowerFilter, aiSneakFilter, aiBashFilter, aiBlockFilter, abMatch)
        index += 1
    EndWhile
EndFunction

Function RegisterForHitEventAggressorRefAliasArray(ScriptObject akSelf, ScriptObject akTarget, ReferenceAlias[] akAggressorFilterRefAliasArray, Form akSourceFilter = None, Form akProjectileFilter = None, Int aiPowerFilter = -1, Int aiSneakFilter = -1, Int aiBashFilter = -1, Int aiBlockFilter = -1, Bool abMatch = true) Global
{One FO4 RegisterForHitEvent per alias.}
    If !akAggressorFilterRefAliasArray
        Return
    EndIf
    Int index = 0
    While index < akAggressorFilterRefAliasArray.Length
        akSelf.RegisterForHitEvent(akTarget, akAggressorFilterRefAliasArray[index], akSourceFilter, akProjectileFilter, aiPowerFilter, aiSneakFilter, aiBashFilter, aiBlockFilter, abMatch)
        index += 1
    EndWhile
EndFunction

Function RegisterForHitEventAggressorRefArray(ScriptObject akSelf, ScriptObject akTarget, ObjectReference[] akAggressorFilterRefArray, Form akSourceFilter = None, Form akProjectileFilter = None, Int aiPowerFilter = -1, Int aiSneakFilter = -1, Int aiBashFilter = -1, Int aiBlockFilter = -1, Bool abMatch = true) Global
{One FO4 RegisterForHitEvent per reference.}
    Int i = 0
    While akAggressorFilterRefArray && i < akAggressorFilterRefArray.Length
        akSelf.RegisterForHitEvent(akTarget, akAggressorFilterRefArray[i], akSourceFilter, akProjectileFilter, aiPowerFilter, aiSneakFilter, aiBashFilter, aiBlockFilter, abMatch)
        i += 1
    EndWhile
EndFunction

Function UnregisterForActorValueChangedEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue) Global
{Removes that registration.}
    InternalActorValueEvent(akSelf, akObjRef, akActorValue, 0, 0.0, 0)
EndFunction

Function UnregisterForActorValueGreaterThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue) Global
{Removes that registration (same compare value).}
    InternalActorValueEvent(akSelf, akObjRef, akActorValue, 1, afCompareValue, 0)
EndFunction

Function UnregisterForActorValueLessThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue) Global
{Removes that registration (same compare value).}
    InternalActorValueEvent(akSelf, akObjRef, akActorValue, 2, afCompareValue, 0)
EndFunction

Function UnregisterForAllActorValueEvents(ScriptObject akSelf) Global
{Removes every actor-value registration of akSelf.}
    InternalActorValueEvent(akSelf, None, None, 0, 0.0, 2)
EndFunction

Function UnregisterForTrackedStatsEventThreshold(ScriptObject akSelf, String asStat, Int aiThreshold) Global
{Fallout 4 UnregisterForTrackedStatsEvent, which drops every threshold of the stat (Fallout 4 cannot drop one).}
    akSelf.UnregisterForTrackedStatsEvent(asStat)
EndFunction

; ---------------------------------------------------------------------------------------------------------
; Utility
; ---------------------------------------------------------------------------------------------------------

Float Function ExpiryDay(Float DaysFromNow, Form LocalPlanet = none, Float MaxUniversalDays = -1.0, Float FutureStartDay = -1.0) Global
{The day as a number, with 24-hour days (LocalPlanet is ignored).}
    Float startDay = Math.Max(FutureStartDay, Utility.GetCurrentGameTime())
    Float daysToAdd = DaysFromNow
    If MaxUniversalDays > 0
        daysToAdd = Math.Min(daysToAdd, MaxUniversalDays)
    EndIf
    Return startDay + daysToAdd
EndFunction

ObjectReference Function GetFirstNonPlayer(ObjectReference refToCheck01, ObjectReference refToCheck02, ObjectReference refToCheck03 = NONE, ObjectReference refTocheck04 = NONE) Global
{The first argument that is not the player (None arguments count as not the player).}
    ObjectReference player = Game.GetPlayer()
    If refToCheck01 != player
        Return refToCheck01
    ElseIf refToCheck02 != player
        Return refToCheck02
    ElseIf refToCheck03 != player
        Return refToCheck03
    EndIf
    Return refTocheck04
EndFunction

ObjectReference Function GetFirstPlayer(ObjectReference refToCheck01, ObjectReference refToCheck02, ObjectReference refToCheck03 = NONE, ObjectReference refTocheck04 = NONE) Global
{The player when one of the arguments is the player, else None.}
    ObjectReference player = Game.GetPlayer()
    If refToCheck01 == player || refToCheck02 == player || refToCheck03 == player || refTocheck04 == player
        Return player
    EndIf
    Return None
EndFunction

Float Function GetHoursUntilLocalHour(Float afTargetHourLocal) Global
{The day as a number, with 24-hour days: game hours until the next afTargetHourLocal o'clock.}
    Float now = Utility.GetCurrentGameTime()
    Float currentTime = (now - Math.Floor(now)) * 24.0
    If afTargetHourLocal > currentTime
        Return afTargetHourLocal - currentTime
    EndIf
    Return 24.0 - currentTime + afTargetHourLocal
EndFunction

Bool Function HasExpiryDayPassed(Float afExpiryDay) Global
{True when the game time in days has reached afExpiryDay.}
    Return Utility.GetCurrentGameTime() >= afExpiryDay
EndFunction

; ---------------------------------------------------------------------------------------------------------
; VoiceType
; ---------------------------------------------------------------------------------------------------------

Int Function GetSex(VoiceType akSelf) Native Global
{0 male, 1 female (the voice type's female flag); -1 for None.}

; ---------------------------------------------------------------------------------------------------------
; Internal helpers (not Starfield functions)
; ---------------------------------------------------------------------------------------------------------

; Actor-value event registrations of akScript (a ScriptObject as Var). aiKind 0 changed, 1 greater than, 2 less than;
; aiMode 1 add, 0 remove, 2 remove all of akScript.
Function InternalActorValueEvent(Var akScript, ObjectReference akObjRef, ActorValue akActorValue, Int aiKind, Float afCompareValue, Int aiMode) Native Global

; PauseTimer's native half. abPause: seconds left on akScript's running timer aiTimerID, kept until resumed; else the
; kept seconds, dropped. -1.0 when there is nothing to pause or resume.
Float Function InternalPauseTimer(Var akScript, Int aiTimerID, Bool abPause) Native Global

; The key that opens akRef's lock, or None.
Form Function InternalLockKey(ObjectReference akRef) Native Global

; Moves akRef next to akTarget by Starfield's offset array [x right, y forward, z up, x angle, y angle, z angle]: the
; position offset turns with akTarget's heading when abRotateOffset, the angles add to akTarget's.
Function InternalMoveToOffset(ObjectReference akRef, ObjectReference akTarget, Float[] akOffsetValues, Bool abRotateOffset = True) Global
    If !akRef || !akTarget
        Return
    EndIf
    If !akOffsetValues || akOffsetValues.Length < 3
        akRef.MoveTo(akTarget)
        Return
    EndIf
    Float x = akOffsetValues[0]
    Float y = akOffsetValues[1]
    If abRotateOffset
        Float heading = akTarget.GetAngleZ()
        x = akOffsetValues[0] * Math.Cos(heading) + akOffsetValues[1] * Math.Sin(heading)
        y = akOffsetValues[1] * Math.Cos(heading) - akOffsetValues[0] * Math.Sin(heading)
    EndIf
    akRef.MoveTo(akTarget, x, y, akOffsetValues[2], True)
    If akOffsetValues.Length >= 6
        akRef.SetAngle(akTarget.GetAngleX() + akOffsetValues[3], akTarget.GetAngleY() + akOffsetValues[4], akTarget.GetAngleZ() + akOffsetValues[5])
    EndIf
EndFunction

; Forces akRef into akAlias (ReferenceAlias) or adds it (RefCollectionAlias).
Function InternalFillAlias(ObjectReference akRef, Alias akAlias) Global
    ReferenceAlias single = akAlias as ReferenceAlias
    If single
        single.ForceRefTo(akRef)
        Return
    EndIf
    RefCollectionAlias collection = akAlias as RefCollectionAlias
    If collection
        collection.AddRef(akRef)
    EndIf
EndFunction
