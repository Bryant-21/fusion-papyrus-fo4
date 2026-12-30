# Fusion:Starfield

Starfield Papyrus functions for Fallout 4 (FusionPapyrus.dll). Only the functions Fallout 4 lacks or changed are here, minus Starfield-only systems (ships, planets, outposts, resources ...) and functions another Fusion namespace already has. Every function keeps its Starfield name, parameter order and return value. A Starfield member function (ObjectReference.X, Quest.X, ...) becomes a global here that takes the object first (akSelf). Native functions need FusionPapyrus.dll; the rest are plain Papyrus. Functions Fallout 4 cannot express are declared so scripts compile, and return a neutral value (False, 0, None).

174 working functions, and 45 that only return a fixed value ([listed at the end](#placeholders)).

## ActiveMagicEffect

- `ActorValue GetResistanceValue(ActiveMagicEffect akSelf)`  
  The actor value that resists this effect (EffectSetting resistVariable), None when it has none.

## Actor

- `AddPassiveAffinity(Actor akSelf, Float afAmountToAdd)`  
  Adds afAmountToAdd (positive only) to the actor's affinity. Needs a mod that provides this system; does nothing without one.
- `Actor[] GetAllActorsInCombatWithMe(Actor akSelf)`  
  Loaded actors whose current combat target is this actor.
- `ObjectReference GetCrewAssignment(Actor akSelf)`  
  The ship or outpost the crew member is assigned to, from a mod that adds ships; None without one.
- `Int IsBleedingOut(Actor akSelf)`  
  Fallout 4 IsBleedingOut as Starfield's number: 0 not bleeding out, 1 bleeding out and recovers, 2 bleeding out without recovery (GetNoBleedoutRecovery).
- `Bool MoveToFurniture(Actor akSelf, ObjectReference akTargetFurniture)`  
  Moves the actor to the furniture, then snaps it into use.
- `OpenInventory(Actor akSelf, Bool abForceOpen = false, Form akFilter = None, Bool abIncludeOnlyFromFilter = true)`  
  Fallout 4 OpenInventory; Starfield's item filter is ignored (the whole inventory opens).
- `Int PathToReference(Actor akSelf, ObjectReference aTarget, Float afNormalizedSpeed, Float afNormalizedRotationSpeed, Float afTargetRadius = -1.0, Bool abHardRadius = false)`  
  Fallout 4 PathToReference with afNormalizedSpeed as the walk/run percent; returns 0 for success and 1 for failure, like Starfield's (rotation speed, radius and hard radius are ignored).
- `Voicetype SetOverrideVoiceTypeRandom(Actor akSelf, Formlist akVoiceList)`  
  Overrides the actor's voice type with a random one of the list that matches the actor's sex (Fusion:Starfield.GetSex on the voice type).
- `SheatheWeapon(Actor akSelf)`  
  Sheathes the drawn weapon.
- `Bool SnapIntoInteraction(Actor akSelf, ObjectReference akTarget)`  
  Fallout 4 SnapIntoInteraction. The player changes to third person first: Fallout 4 waits for the furniture animations of the body in view, and the first-person body has none for most furniture.
- `Bool StartCombat(Actor akSelf, ObjectReference akTarget, Bool abPreferredTarget = false)`  
  Fallout 4 StartCombat, which takes an Actor: returns False (and does nothing) when akTarget is not an actor.
- `Bool WornCoversBipedSlot(Actor akSelf, Int aiSlot)`  
  True when a worn item fills biped slot aiSlot, numbered as in the Creation Kit (30..61).

## ActorBase

- `Int GetPronoun(ActorBase akSelf)`  
  Starfield's pronoun from the base's sex: 1 He\_Him (male), 2 She\_Her (female); 0 Unselected for None. Fallout 4 stores no pronoun, so 3 They\_Them never comes back.

## AffinityEvent

- `Send(Form akSelf, ObjectReference akTarget = None)`  
  Sends the affinity event (its stand-in form). Needs a mod that provides affinity; does nothing without one.

## Alias

- `Bool CopyIntoAlias(Alias akSelf, Alias TargetAlias, Bool SkipIfEmpty = true, Bool CopyOver = true)`  
  Copies what this alias holds into TargetAlias, for two reference, collection or location aliases. False when the kinds differ, when SkipIfEmpty finds this alias empty, or when CopyOver is off and the target is filled.
- `Bool IsFilled(Alias akSelf)`  
  True when the alias holds a reference, at least one reference (collection) or a location.
- `Bool IsSameType(Alias akSelf, Alias AliasToCheck)`  
  True when both aliases are of the same kind: reference, reference collection or location.

## Cell

- `SetOffLimits(Cell akSelf, Bool abOffLimits = true)`  
  Fallout 4 Cell.SetPublic(!abOffLimits): an off-limits cell is a private one (trespassing).

## ConditionForm

- `Bool IsTrue(Form akSelf, ObjectReference akRefObject = None, ObjectReference akTargetObject = None)`  
  Evaluates the condition form (its stand-in form) with akRefObject as subject and akTargetObject as target. Needs a mod that provides this system; False without one.

## Debug

- `ExecuteConsole(String aCommand)`  
  Runs a console command, as if typed with nothing selected.
- `Bool TraceLog(ScriptObject CallingObject, String asTextToPrint, String logName, String SubLogName = "", Int aiSeverity = 0, Bool bShowNormalTrace = false, Bool bShowWarning = false, Bool bPrefixTraceWithLogNames = false, Bool bPrefixTracesWithCallingObject = true)`  
  Writes to user log logName (and logName\_SubLogName), optionally to the main log; a warning becomes a severity-1 trace.

## Faction

- `SendPlayerToJailEx(Faction akSelf, Bool abRemoveInventory = true, Bool abRealJail = false, Bool abSilent = false)`  
  Fallout 4 SendPlayerToJail; Starfield's abSilent is ignored.

## Form

- `String GetFormEditorID(Form akSelf)`  
  The form's EditorID where Fallout 4 keeps it at runtime (quests, globals, keywords, actor values, worldspaces ...), "" otherwise.

## Game

- `Bool AddToAvailableCrew(Actor akActor)`  
  Adds the actor to the crew the player can assign. Needs a mod that provides this system; False without one.
- `Bool AreHostileActorsNear()`  
  Fallout 4's own sleep/wait check.
- `Actor FindClosestLivingActor(Float afX, Float afY, Float afZ, Float afRadius)`  
  Closest loaded living actor (player included) within afRadius of the point.
- `Actor FindClosestLivingActorFromRef(ObjectReference arCenter, Float afRadius)`  
  FindClosestLivingActor around arCenter.
- `Actor FindRandomLivingActor(Float afX, Float afY, Float afZ, Float afRadius)`  
  A random loaded living actor (player included) within afRadius of the point.
- `Actor FindRandomLivingActorFromRef(ObjectReference arCenter, Float afRadius)`  
  FindRandomLivingActor around arCenter.
- `Float GetCameraHeadingAngle(ObjectReference akTarget)`  
  Degrees from the camera's heading to the target, -180..180 (positive: target to the right).
- `MiscObject GetCredits()`  
  Form 0x0000000F, which in Fallout 4 is the bottle cap (Caps001).
- `Int GetDieRoll(Int MinResult = 1, Int NumberOfSides = 100, Int DebugDieRoll = -1)`  
  A random roll from MinResult to NumberOfSides, or DebugDieRoll when it is not -1, with a severity-1 trace.
- `Bool GetDieRollSuccess(Int Chance, Int MinResult = 1, Int NumberOfSides = 100, Int DebugDieRoll = -1, Int ForcedDieRoll = -1)`  
  True when the roll is Chance or lower. ForcedDieRoll (0 or more) is the roll unless DebugDieRoll is set.
- `Float GetLocalTime()`  
  The hour of day (GameHour).
- `Location GetMatchingLocation(Location ParentLocation = none, Keyword[] WantedKeywords = none, Keyword[] UnwantedKeywords = none, LocationRefType[] WantedRefTypes = none, LocationRefType[] UnwantedRefTypes = none, Bool MustFindAllWantedKeywords = true, Bool MustNotFindAnyUnwantedKeywords = true, Bool MustFindAllWantedRefTypes = true, Bool MustNotFindAnyUnwantedRefTypes = true)`  
  The first location Fusion:FO76.GetMatchingLocations finds, None when there is none.
- `Quest[] GetPlayerActiveQuests()`  
  Running quests, neither completed nor failed, with at least one displayed open objective (the quest log's active quests).
- `Bool IsPlayerInDialogue()`  
  True while the dialogue menu is open (MenuTopicManager).
- `Bool IsPlayerInMessageBox()`  
  True while a message box is open (MessageBoxMenu).
- `PlayBinkNoWait(String asFileName, Bool abInterruptible = false, Bool abMuteAudio = true, Bool abMuteMusic = true, Bool abLetterbox = true, Bool abIsNewGameBink = false, Bool aPlayDuringLoadingScreen = false)`  
  Fallout 4 PlayBink through CallGlobalFunctionNoWait; Starfield's aPlayDuringLoadingScreen is ignored.
- `Bool PopPlayerTo(ObjectReference akTarget, Float afXOffset = 0.0, Float afYOffset = 0.0, Float afZOffset = 0.0, Bool abMatchRotation = true, Bool abCheckForCollision = false)`  
  Fallout 4 MoveTo of the player; abCheckForCollision is ignored. Returns False without a target.
- `RemoveFromAvailableCrew(Actor akActor)`  
  Removes the actor from the crew the player can assign. Needs a mod that provides this system; does nothing without one.
- `RequestSaveByName(String asSaveName)`  
  The console's Save command (ExecuteConsole), which saves under that name.
- `SetLocalTime(Float afLocalTime)`  
  Sets the hour of day (GameHour, Fallout4.esm 0x38); see GetLocalTime.
- `ShowMissionBoardMenu(Keyword akFilterByKeyword = None, Int iFaction = -1)`  
  Opens the mission board on the running mission quests at a ready stage (with akFilterByKeyword when given); accepting one sends OnMissionAccepted to the quest. iFaction (Starfield's board theme) is not shown. Needs a mod that provides a mission board; does nothing without one.

## Keyword

- `Quest[] SendStoryEventAndWait(Keyword akSelf, Location akLoc = None, ObjectReference akRef1 = None, ObjectReference akRef2 = None, Int aiValue1 = 0, Int aiValue2 = 0)`  
  Fallout 4 SendStoryEventAndWait, which only reports success: returns None either way (Fallout 4 does not say which quests started).

## Location

- `Form GetCurrentPlanet(Form akSelf)`  
  The planet (a Form) the location or reference is on, from a mod that adds ships; None without one. One global for Location and ObjectReference: akSelf is a Form.
- `Float GetValue(Location akSelf, ActorValue akActorValue)`  
  Actor value stored on the location by SetValue (co-saved); 0.0 when never set (Fallout 4 locations have no actor values).
- `ModValue(Location akSelf, ActorValue akActorValue, Float afAmount)`  
  Adds afAmount to the location's actor value.
- `SetValue(Location akSelf, ActorValue akActorValue, Float afValue)`  
  Stores an actor value on the location (co-saved).

## MagicEffect

- `ActorValue GetAssociatedSkill(MagicEffect akSelf)`  
  The effect's skill as an ActorValue (Fallout 4 returns its name as a string).

## Math

- `Float Clamp(Float ValueToClamp, Float afValueMin, Float afValueMax)`  
  ValueToClamp, kept between afValueMin and afValueMax.
- `Float DaysAsHours(Float afDays)`  
  Days converted to hours.
- `Float DaysAsMinutes(Float afDays)`  
  Days converted to minutes.
- `Float DaysAsSeconds(Float afDays)`  
  Days converted to seconds.
- `Int ExtractDigit(Int number, Int position, Int NonExistentDigit = -1)`  
  The decimal digit at position (0 = ones); NonExistentDigit past the number's first digit, and for 0 and negative numbers.
- `Float HoursAsDays(Float afHours)`  
  Hours converted to days.
- `Float MinutesAsDays(Float afMinutes)`  
  Minutes converted to days.
- `Float Normalize(Float afValue, Float afMin, Float afMax)`  
  Where afValue lies between afMin (0.0) and afMax (1.0).
- `Int Round(Float afValueToRound)`  
  The nearest whole number; halves go away from zero.
- `Float SecondsAsDays(Float afSeconds)`  
  Seconds converted to days.

## Message

- `ShowAsHelpMessage(Message akSelf, String asEvent, Float afDuration, Float afInterval, Int aiMaxTimes, String asContext = "", Int aiPriority = 0, Message GamepadMsg = None)`  
  Fallout 4 ShowAsHelpMessage; Starfield's gamepad message is ignored.

## ObjectReference

- `AddAliasedItem(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Int aiCount = 1, Bool abSilent = true)`  
  AddAliasedItemWithKeywords without keywords.
- `ObjectReference AddAliasedItemSingle(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Bool abSilent = true)`  
  One item placed in the alias and moved into this container.
- `AddAliasedItemWithKeywords(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Int aiCount = 1, Bool abSilent = true, Keyword[] keywords = NONE)`  
  aiCount separate items, each in the alias (a collection alias takes them all) with the keywords.
- `ObjectReference AddAliasedItemWithKeywordsSingle(ObjectReference akSelf, Form akItemToAdd, Alias akAlias, Bool abSilent = true, Keyword[] keywords = NONE)`  
  Creates one item, puts it in the alias, adds the keywords and moves it into this container. None when it cannot be created.
- `Bool AddSpell(ObjectReference akSelf, Spell akSpell, Bool abVerbose = true)`  
  Fallout 4 Actor.AddSpell; False when the reference is not an actor.
- `AddToMapScanned(ObjectReference akSelf, Bool abAllowFastTravel = false)`  
  Fallout 4 AddToMap; Starfield's scanned flag has no counterpart.
- `Bool AreAllInTrigger(ObjectReference akSelf, ObjectReference[] refsToCheck)`  
  True when every reference of the array is inside this trigger (False for an empty array).
- `Bool AreAnyInTrigger(ObjectReference akSelf, ObjectReference[] refsToCheck)`  
  True when any reference of the array is inside this trigger.
- `AssignCrew(ObjectReference akSelf, Actor aCrewMember)`  
  Assigns the crew member to this ship or outpost. Needs a mod that provides this system; does nothing without one.
- `Bool DispelSpell(ObjectReference akSelf, Spell akSpell)`  
  Fallout 4 Actor.DispelSpell; False when the reference is not an actor.
- `Bool Enable(ObjectReference akSelf, Bool abFadeIn = false)`  
  Fallout 4 Enable; returns whether the reference is enabled afterwards.
- `Bool EnableNoWait(ObjectReference akSelf, Bool abFadeIn = false)`  
  Fallout 4 EnableNoWait; returns True (the enable is queued).
- `ObjectReference[] GetAllRefsInTrigger(ObjectReference akSelf)`  
  Every reference currently inside this trigger volume.
- `Actor GetCurrentShipRef(ObjectReference akSelf)`  
  The ship (an Actor) the reference is on, from a mod that adds ships; None without one.
- `Float GetGravityScale(ObjectReference akSelf)`  
  The gravity scale where the reference is; 1.0 unless a mod provides another.
- `ObjectReference[] GetSingleRefArray(ObjectReference akSelf)`  
  A one-element array holding this reference.
- `GlobalVariable GetValueEnumGlobal(ObjectReference akSelf, ActorValue akAV, GlobalVariable[] akEnumGlobals)`  
  The first global whose value equals this reference's actor value, None when no global matches.
- `Int GetValueInt(ObjectReference akSelf, ActorValue akAV)`  
  The actor value as an Int, without its fraction.
- `Float GetWeightInContainer(ObjectReference akSelf)`  
  Total weight of the items in this container.
- `Bool HasMagicEffect(ObjectReference akSelf, MagicEffect akMagicEffect)`  
  Fallout 4 Actor.HasMagicEffect; False when the reference is not an actor.
- `Int IncrementLoopingValue(ObjectReference akSelf, ActorValue akAV, Int aiMaxValue, Int aiIncrementAmount = 1)`  
  Adds aiIncrementAmount to the actor value and wraps past aiMaxValue to 0. Returns the new value.
- `Bool IsInTrigger(ObjectReference akSelf, ObjectReference refToCheck)`  
  True while refToCheck is inside this trigger volume (the engine's active-trigger list).
- `Lock(ScriptObject akSelf, Bool abLock = true, Bool abAsOwner = false, Bool abTraverseLinkedLockables = true)`  
  Fallout 4 Lock (which already locks linked lockables); with a RefCollectionAlias, every reference in it. abTraverseLinkedLockables is ignored.
- `ObjectReference MakeAliasedRefFromInventory(ObjectReference akSelf, Form akObject, Alias akAlias)`  
  Drops one akObject from this inventory as a reference, fills the alias with it and puts it back (it stays a persistent reference in the container).
- `ModValueTo(ObjectReference akSelf, ActorValue akAV, Float afValue)`  
  Brings the actor value to afValue with ModValue.
- `MoveNear(ObjectReference akSelf, ObjectReference akTarget, Int positionVal = 0, Int distanceVal = 0, Int facingVal = 0)`  
  Moves the reference next to akTarget, by Starfield's distance, position and facing codes and both objects' Fallout 4 GetWidth/Height/Length; facing is relative to looking at akTarget.
- `MoveTo(ObjectReference akSelf, ObjectReference akTarget, Float afXOffset = 0.0, Float afYOffset = 0.0, Float afZOffset = 0.0, Bool abMatchRotation = true, Bool abRotateOffset = false)`  
  Fallout 4 MoveTo; with abRotateOffset the offsets turn with akTarget's heading (x right, y forward).
- `Actor PlaceActorAtMe(ObjectReference akSelf, ActorBase akActorToPlace, Int aiLevelMod = 4, Location akEncLoc = None, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true, Float[] akOffsetValues = none, Bool abSnapOffsetToNavmesh = true)`  
  Fusion:FO76.PlaceActorAtMe (persist / disabled / delete-when-able), then Starfield's offset array; akEncLoc and navmesh snapping are ignored.
- `ObjectReference PlaceAtMe(ObjectReference akSelf, Form akFormToPlace, Int aiCount = 1, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true, Float[] akOffsetValues = none, Alias akAliasToFill = None, Bool abSnapOffsetToNavmesh = true)`  
  Fallout 4 PlaceAtMe, then Starfield's offset array \[x right, y forward, z up, angles\] and the alias fill; navmesh snapping is ignored.
- `Actor PlaceDuplicateActorAtMe(ObjectReference akSelf, Actor akActorToDuplicate, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true, Float[] akOffsetValues = none, Alias akAliasToFill = None, Bool abSnapOffsetToNavmesh = true)`  
  Places a new actor of the source's leveled base (Fallout 4 cannot copy a live actor's state), then the offset array and alias fill.
- `ObjectReference PlaceLockedRefKeyAtMe(ObjectReference akSelf, ObjectReference aLockedRef, Int aiCount = 1, Bool abForcePersist = false, Bool abInitiallyDisabled = false, Bool abDeleteWhenAble = true)`  
  Places the key of aLockedRef's lock (InternalLockKey) here; None when the lock has no key.
- `Bool PlayAnimation(ObjectReference akSelf, String asAnimation)`  
  Fallout 4 PlayAnimation reaches behavior graphs only. A converted model has none and carries its graph's clips as NIF controller sequences named by event.
- `Bool PlayAnimationAndWait(ObjectReference akSelf, String asAnimation, String asEventName)`  
  See PlayAnimation. A NIF controller sequence plays without the wait: it sends no event when it ends.
- `RemoveAllItems(ObjectReference akSelf, ObjectReference akTransferTo = None, Bool abKeepOwnership = false, Bool abRespectTargetCapacity = false)`  
  Fallout 4 RemoveAllItems; Starfield's abRespectTargetCapacity is ignored.
- `RemoveAllItemsEx(ObjectReference akSelf, ObjectReference akTransferTo = None, Bool abKeepOwnership = false, Bool abRespectTargetCapacity = false, Bool abSilent = false)`  
  Fallout 4 RemoveAllItems (already silent); capacity and silent flags are ignored.
- `SetLinkedRef(ObjectReference akSelf, ObjectReference akLinkedRef, Keyword apKeyword = NONE, Bool abPromoteParentRefr = true)`  
  Fallout 4 SetLinkedRef; abPromoteParentRefr is ignored.
- `SetMarkerDiscovered(ObjectReference akSelf)`  
  Fallout 4 AddToMap (shows the marker, no fast travel).
- `StartSequence(ObjectReference akSelf, String aSequenceName, Bool aAttach, Float afWeight = 1.0)`  
  Fallout 4 PlayGamebryoAnimation (NIF controller sequences); aAttach and afWeight are ignored.
- `StartSequenceOnReferences(String aSequenceName, ObjectReference[] aRefs, Bool aAttach)`  
  StartSequence on each reference.
- `Bool TryToAddToFaction(ObjectReference akSelf, Faction akFaction)`  
  Adds the actor to the faction. False when this is not an actor.
- `Bool TryToEvaluatePackage(ObjectReference akSelf)`  
  Makes the actor evaluate its packages. False when this is not an actor.
- `Bool TryToKill(ScriptObject akSelf, ObjectReference akKiller = NONE)`  
  Kills the actor, or the actor in a ReferenceAlias. False when there is none.
- `Bool TryToRemoveFromAllFactions(ObjectReference akSelf)`  
  Removes the actor from all factions. False when this is not an actor.
- `Bool TryToRemoveFromFaction(ObjectReference akSelf, Faction akFaction)`  
  Removes the actor from the faction. False when this is not an actor.
- `Bool TryToSetEssential(ObjectReference akSelf, Bool bSetEssential = True)`  
  Sets or clears essential on the actor. False when this is not an actor.
- `Bool TryToSetGhost(ObjectReference akSelf, Bool bSetGhost = True)`  
  Sets or clears ghost on the actor. False when this is not an actor.
- `Bool TryToSetProtected(ObjectReference akSelf, Bool bSetProtected = True)`  
  Sets or clears protected on the actor. False when this is not an actor.
- `Bool TryToStartCombat(ObjectReference akSelf, ObjectReference akTarget, Bool abPreferredTarget = false)`  
  Makes the actor start combat with akTarget. False when either is not an actor.
- `Bool TryToStopCombat(ObjectReference akSelf)`  
  Stops the actor's combat. False when this is not an actor.
- `Bool TryToStopCombatAlarm(ObjectReference akSelf)`  
  Stops the combat alarm on the actor. False when this is not an actor.
- `UnassignCrew(ObjectReference akSelf, Actor aCrewMember)`  
  Removes the crew member from this ship or outpost. Needs a mod that provides this system; does nothing without one.

## Quest

- `Float GetQuestTimeRemaining(Quest akSelf)`  
  Game hours left on the timer, 0.0 without one.
- `Bool IsQuestTimerPaused(Quest akSelf)`  
  True while the timer is paused.
- `ModQuestTimer(Quest akSelf, Float afModValue)`  
  Adds afModValue game hours (negative shortens) and calls OnQuestTimerMod(2).
- `PauseQuestTimer(Quest akSelf, Bool abPause = true)`  
  Pauses (abPause) or resumes the timer; calls OnQuestTimerPause(2) / OnQuestTimerResume(2) when the state changes.
- `SetObjectiveActive(Quest akSelf, Int aiObjective, Bool abForceRedisplay = true)`  
  Displays the objective again, no longer failed or completed.
- `SetObjectiveFailedIfNotCompleted(Quest akSelf, Int aiObjective)`  
  Fails the objective unless it is completed.
- `SetStageNoWait(Quest akSelf, Int aiStage)`  
  SetStage through CallFunctionNoWait (returns at once; the stage runs on its own stack).
- `Bool StartNoWait(Quest akSelf)`  
  Start through CallFunctionNoWait; True when the quest exists (not whether it started).
- `StartQuestTimer(Quest akSelf, Float afTimeInHours = -1.0)`  
  Starts (or restarts) the quest timer for afTimeInHours game hours and calls OnQuestTimerStart(2) on the quest's scripts; -1 (Starfield's time stored on the quest) does nothing, Fallout 4 quests store none. Co-saved.
- `StopQuestTimer(Quest akSelf)`  
  Stops the timer and calls OnQuestTimerEnd(2). At expiry the poller calls OnQuestTimerEnd(0).

## RefCollectionAlias

- `Actor[] GetActorArray(RefCollectionAlias akSelf)`  
  Every actor in the collection (non-actors skipped).
- `ObjectReference[] GetArray(RefCollectionAlias akSelf)`  
  Every reference in the collection (GetAt over GetCount; Papyrus arrays hold at most 128).
- `Int GetCountAliveAnd3DLoaded(RefCollectionAlias akSelf)`  
  How many references are loaded and not dead actors.
- `Int GetCountDead(RefCollectionAlias akSelf)`  
  How many of the collection's actors are dead.
- `Int GetCountDeadOr3DUnloaded(RefCollectionAlias akSelf)`  
  How many references are unloaded or dead actors.
- `Int GetCountDisabled(RefCollectionAlias akSelf)`  
  How many references of the collection are disabled.
- `ObjectReference GetRandom(RefCollectionAlias akSelf)`  
  A random reference of the collection, None when it is empty.
- `ObjectReference[] GetRandomObjects(RefCollectionAlias akSelf, Int aiNumberToGet = 0)`  
  aiNumberToGet distinct random references (fewer when the collection is smaller).
- `Bool HasDetectionLOS(RefCollectionAlias akSelf, Actor actorTarget)`  
  True when any actor in the collection has detection line of sight to actorTarget.
- `Bool IsDetectedBy(RefCollectionAlias akSelf, Actor detectionTarget)`  
  True when any actor in the collection detects detectionTarget.
- `KillAll(RefCollectionAlias akSelf, ObjectReference akKiller = NONE)`  
  TryToKill on each reference; the killer may be any reference.
- `MoveAllToPackageLocation(RefCollectionAlias akSelf)`  
  Moves every actor of the collection to its package location.
- `Int RemoveDisabled(RefCollectionAlias akSelf)`  
  Takes the disabled references out of the collection and returns how many there were.
- `RemoveRefCollection(RefCollectionAlias akSelf, RefCollectionAlias refCollectionAliasToRemove)`  
  Removes the other collection's references from this one.
- `SetGhost(RefCollectionAlias akSelf, Bool bSetGhost = True)`  
  TryToSetGhost on each reference.
- `SetOpen(RefCollectionAlias akSelf, Bool abOpen = true)`  
  Opens or closes every reference of the collection.
- `SetUnconscious(RefCollectionAlias akSelf, Bool abUnconscious = true)`  
  Sets or clears unconscious on every actor of the collection.
- `StartCombatAll(RefCollectionAlias akSelf, ObjectReference akCombatTarget)`  
  TryToStartCombat on each reference; the target may be any reference.
- `StopCombat(RefCollectionAlias akSelf)`  
  TryToStopCombat on each reference.
- `StopCombatAlarm(RefCollectionAlias akSelf)`  
  TryToStopCombatAlarm on each reference.

## ReferenceAlias

- `Bool TryIsLocked(ReferenceAlias akSelf)`  
  True when the alias's reference is locked. False when the alias is empty.
- `Bool TryToDelete(ReferenceAlias akSelf)`  
  Deletes the alias's reference. False when the alias is empty.
- `Faction TryToGetCrimeFaction(ReferenceAlias akSelf)`  
  The crime faction of the alias's actor, None when there is no actor.
- `Location TryToGetCurrentLocation(ReferenceAlias akSelf)`  
  The location the alias's reference is in, None when the alias is empty.
- `Bool TryToMoveNear(ReferenceAlias akSelf, ObjectReference akTarget, Int positionVal = 0, Int distanceVal = 0, Int facingVal = 0)`  
  MoveNear for the alias's reference. False when the alias is empty or akTarget is None.
- `TryToPlayerPayFine(ReferenceAlias akSelf, Bool abRemoveStolenItems = true, Bool abGoToJail = true)`  
  The player pays the fine of the alias's crime faction. Does nothing when there is none.
- `TryToSendPlayerToJail(ReferenceAlias akSelf, Bool abRemoveInventory = true, Bool abRealJail = false)`  
  Sends the player to jail for the alias's crime faction. Does nothing when there is none.
- `TryToSetPlayerResistingArrest(ReferenceAlias akSelf)`  
  The alias's actor treats the player as resisting arrest. Does nothing when there is no actor.

## ScriptObject

- `PauseTimer(ScriptObject akSelf, Int aiTimerID, Bool abPause = true)`  
  Pauses (cancels, keeping its seconds left) or resumes (restarts with them) the script's real-time timer; nothing happens without one, or when it already is in that state. Paused timers are co-saved.
- `RegisterForActorValueChangedEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue)`  
  Calls akSelf's Function OnActorValueChanged(ObjectReference akObjRef, ActorValue akActorValue) whenever the value changes (polled 4x a second; kept across saves).
- `RegisterForActorValueGreaterThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue)`  
  Calls akSelf's Function OnActorValueGreaterThan(ObjectReference akObjRef, ActorValue akActorValue) once, when the value changes to above afCompareValue (re-register to keep receiving it).
- `RegisterForActorValueLessThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue)`  
  Calls akSelf's Function OnActorValueLessThan(ObjectReference akObjRef, ActorValue akActorValue) once, when the value changes to below afCompareValue (re-register to keep receiving it).
- `RegisterForHitEventAggressorFactionArray(ScriptObject akSelf, ScriptObject akTarget, Faction[] akAggressorFilterFactionArray, Form akSourceFilter = None, Form akProjectileFilter = None, Int aiPowerFilter = -1, Int aiSneakFilter = -1, Int aiBashFilter = -1, Int aiBlockFilter = -1, Bool abMatch = true)`  
  One FO4 RegisterForHitEvent per faction.
- `RegisterForHitEventAggressorRefAliasArray(ScriptObject akSelf, ScriptObject akTarget, ReferenceAlias[] akAggressorFilterRefAliasArray, Form akSourceFilter = None, Form akProjectileFilter = None, Int aiPowerFilter = -1, Int aiSneakFilter = -1, Int aiBashFilter = -1, Int aiBlockFilter = -1, Bool abMatch = true)`  
  One FO4 RegisterForHitEvent per alias.
- `RegisterForHitEventAggressorRefArray(ScriptObject akSelf, ScriptObject akTarget, ObjectReference[] akAggressorFilterRefArray, Form akSourceFilter = None, Form akProjectileFilter = None, Int aiPowerFilter = -1, Int aiSneakFilter = -1, Int aiBashFilter = -1, Int aiBlockFilter = -1, Bool abMatch = true)`  
  One FO4 RegisterForHitEvent per reference.
- `UnregisterForActorValueChangedEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue)`  
  Removes that registration.
- `UnregisterForActorValueGreaterThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue)`  
  Removes that registration (same compare value).
- `UnregisterForActorValueLessThanEvent(ScriptObject akSelf, ObjectReference akObjRef, ActorValue akActorValue, Float afCompareValue)`  
  Removes that registration (same compare value).
- `UnregisterForAllActorValueEvents(ScriptObject akSelf)`  
  Removes every actor-value registration of akSelf.
- `UnregisterForTrackedStatsEventThreshold(ScriptObject akSelf, String asStat, Int aiThreshold)`  
  Fallout 4 UnregisterForTrackedStatsEvent, which drops every threshold of the stat (Fallout 4 cannot drop one).

## Utility

- `Float ExpiryDay(Float DaysFromNow, Form LocalPlanet = none, Float MaxUniversalDays = -1.0, Float FutureStartDay = -1.0)`  
  The day as a number, with 24-hour days (LocalPlanet is ignored).
- `ObjectReference GetFirstNonPlayer(ObjectReference refToCheck01, ObjectReference refToCheck02, ObjectReference refToCheck03 = NONE, ObjectReference refTocheck04 = NONE)`  
  The first argument that is not the player (None arguments count as not the player).
- `ObjectReference GetFirstPlayer(ObjectReference refToCheck01, ObjectReference refToCheck02, ObjectReference refToCheck03 = NONE, ObjectReference refTocheck04 = NONE)`  
  The player when one of the arguments is the player, else None.
- `Float GetHoursUntilLocalHour(Float afTargetHourLocal)`  
  The day as a number, with 24-hour days: game hours until the next afTargetHourLocal o'clock.
- `Bool HasExpiryDayPassed(Float afExpiryDay)`  
  True when the game time in days has reached afExpiryDay.

## VoiceType

- `Int GetSex(VoiceType akSelf)`  
  0 male, 1 female (the voice type's female flag); -1 for None.

## Internal helpers (not Starfield functions)

- `InternalActorValueEvent(Var akScript, ObjectReference akObjRef, ActorValue akActorValue, Int aiKind, Float afCompareValue, Int aiMode)`  
  Actor-value event registrations of akScript (a ScriptObject as Var). aiKind 0 changed, 1 greater than, 2 less than; aiMode 1 add, 0 remove, 2 remove all of akScript.
- `Float InternalPauseTimer(Var akScript, Int aiTimerID, Bool abPause)`  
  PauseTimer's native half. abPause: seconds left on akScript's running timer aiTimerID, kept until resumed; else the kept seconds, dropped. -1.0 when there is nothing to pause or resume.
- `Form InternalLockKey(ObjectReference akRef)`  
  The key that opens akRef's lock, or None.
- `InternalMoveToOffset(ObjectReference akRef, ObjectReference akTarget, Float[] akOffsetValues, Bool abRotateOffset = True)`  
  Moves akRef next to akTarget by Starfield's offset array \[x right, y forward, z up, x angle, y angle, z angle\]: the position offset turns with akTarget's heading when abRotateOffset, the angles add to akTarget's.
- `InternalFillAlias(ObjectReference akRef, Alias akAlias)`  
  Forces akRef into akAlias (ReferenceAlias) or adds it (RefCollectionAlias).

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `CopyAppearance(Actor akSelf, Actor akSourceToCopyFrom)`: does nothing  
  Copying a live actor's face and body needs a runtime face regeneration Fallout 4 has no entry point for. Does nothing.
- `Faction GetGroupFaction(Actor akSelf)`: returns `None`  
  Starfield's group-behaviour faction has no Fallout 4 counterpart. Returns None.
- `SetGroupFaction(Actor akSelf, Faction akFaction)`: does nothing  
  Starfield's group-behaviour faction has no Fallout 4 counterpart. Does nothing.
- `RefillAlias(Alias akSelf)`: does nothing  
  Re-running one alias's fill conditions on a running quest is not possible from a script (Fallout 4 only fills every alias at quest start). Does nothing.
- `RefillDependentAliases(Alias akSelf)`: does nothing  
  See RefillAlias. Does nothing.
- `ObjectReference GetParentRef(Cell akSelf)`: returns `None`  
  Starfield's cell parent reference is the ship a cell belongs to; Fallout 4 cells have none. Returns None.
- `ActorValue GetInvulnerableAV()`: returns `None`  
  Fallout 4 has no Invulnerable actor value. Returns None.
- `Int[] GetPlayerActiveDialogueUnsaidInfo()`: returns `None`  
  Starfield's unsaid-info list of the dialogue menu has no Fallout 4 counterpart. Returns None.
- `HideHudMenus()`: does nothing  
  Starfield hides its HUD and ship HUD until the next menu; Fallout 4 has no such call. Does nothing.
- `Bool IsGuardPursuingPlayer()`: returns `False`  
  Needs the crime pursuit state of guards. Returns False.
- `Bool IsPlayerLoitering()`: returns `False`  
  Starfield's loitering detection has no Fallout 4 counterpart. Returns False.
- `EnableInventoryMenuAccess(InputEnableLayer akSelf, Bool aEnable = true)`: does nothing  
  Fallout 4 layers only block every menu at once (EnableMenu). Does nothing.
- `EnableLocationDiscovery(InputEnableLayer akSelf, Bool abEnable = true)`: does nothing  
  Fallout 4 has no input layer for location discovery. Does nothing.
- `Bool IsInventoryMenuAccessEnabled(InputEnableLayer akSelf)`: returns `False`  
  See EnableInventoryMenuAccess. Returns False.
- `Bool IsLocationDiscoveryEnabled(InputEnableLayer akSelf)`: returns `False`  
  See EnableLocationDiscovery. Returns False.
- `Bool HasEverBeenExplored(Location akSelf)`: returns `False`  
  Fallout 4 locations track cleared, not explored (see Location.HasEverBeenCleared). Returns False.
- `Bool IsExplored(Location akSelf)`: returns `False`  
  See HasEverBeenExplored. Returns False.
- `SetExplored(Location akSelf, Bool abExplored = true)`: does nothing  
  See HasEverBeenExplored. Does nothing.
- `SetFactionOwner(Location akSelf, Faction akFaction)`: does nothing  
  Fallout 4 locations have no owner (cells and references do). Does nothing.
- `SetMaxLevel(Location akSelf, Int aiMaxLevel)`: does nothing  
  Fallout 4 keeps level ranges on encounter zones, not locations. Does nothing.
- `SetMinLevel(Location akSelf, Int aiMinLevel)`: does nothing  
  See SetMaxLevel. Does nothing.
- `SetNeverResets(Location akSelf, Bool abFlag = true)`: does nothing  
  Fallout 4 has no runtime never-resets flag on locations. Does nothing.
- `ClearAndRefillAlias(Alias akSelf)`: does nothing  
  Clear then RefillAlias; RefillAlias is not implemented, so this would only clear. Does nothing.
- `AttachLoadDoors(Message akSelf, ObjectReference[] aDoorRefsToAdd)`: does nothing  
  Starfield attaches load doors to a message's map-marker text; Fallout 4 has no counterpart. Does nothing.
- `Int[] GetDebugTextColor(ObjectReference akSelf)`: returns `None`  
  Starfield's debug text billboards have no Fallout 4 counterpart. Returns None.
- `Int GetDebugTextSize(ObjectReference akSelf)`: returns `0`  
  See GetDebugTextColor. Returns 0.
- `String GetDebugTextString(ObjectReference akSelf)`: returns `""`  
  See GetDebugTextColor. Returns "".
- `Cell GetLinkedCell(ObjectReference akSelf, Keyword akKeyword)`: returns `None`  
  Starfield links cells (ship interiors) by keyword; Fallout 4 has no linked cells. Returns None.
- `Bool IsDebugTextBillboard(ObjectReference akSelf)`: returns `False`  
  See GetDebugTextColor. Returns False.
- `Bool IsDoorInaccessible(ObjectReference akSelf)`: returns `False`  
  Fallout 4 keeps inaccessibility on the door base form, not per reference. Returns False.
- `OpenOneWayTransferMenu(ObjectReference akSelf, Bool aIsGiveOnly, FormList aFilterList = None)`: does nothing  
  Starfield's give-only / take-only container menu has no Fallout 4 counterpart. Does nothing.
- `SetDebugTextBillboard(ObjectReference akSelf, Bool abBillboard = true)`: does nothing  
  See GetDebugTextColor. Does nothing.
- `SetDebugTextColor(ObjectReference akSelf, Int aiRed, Int aiGreen, Int aiBlue, Int aiAlpha = 255)`: does nothing  
  See GetDebugTextColor. Does nothing.
- `SetDebugTextSize(ObjectReference akSelf, Int aiFontSize)`: does nothing  
  See GetDebugTextColor. Does nothing.
- `SetDebugTextString(ObjectReference akSelf, String asText)`: does nothing  
  See GetDebugTextColor. Does nothing.
- `SetDoorInaccessible(ObjectReference akSelf, Bool abInaccessible)`: does nothing  
  See IsDoorInaccessible. Does nothing.
- `SetMapMarkerCategory(ObjectReference akSelf, Int iCategory = 0)`: does nothing  
  Starfield map-marker categories have no Fallout 4 counterpart. Does nothing.
- `SetMapMarkerType(ObjectReference akSelf, Int iType = 0)`: does nothing  
  Starfield's marker type numbers do not match Fallout 4's icon list. Does nothing.
- `SetMapMarkerUnexploredName(ObjectReference akSelf, Message aName)`: does nothing  
  Fallout 4 markers have one name. Does nothing.
- `SetMarkerUndiscoveredVisibility(ObjectReference akSelf, Int iVisibilityEnum = 0)`: does nothing  
  Fallout 4 has no undiscovered-visibility setting. Does nothing.
- `StopAllSequences(ObjectReference akSelf)`: does nothing  
  See StopSequence. Does nothing.
- `StopAllSequencesOnReferences(ObjectReference[] aRefs)`: does nothing  
  See StopSequence. Does nothing.
- `StopSequence(ObjectReference akSelf, String aSequenceName)`: does nothing  
  Fallout 4 Papyrus cannot stop a Gamebryo sequence. Does nothing.
- `ObjectReference[] GetCurrentStageTargets(Quest akSelf)`: returns `None`  
  Needs the quest-target list of the displayed objectives. Returns None.
- `SetObjectiveDisplayedAtTop(Quest akSelf, Int aiObjective)`: does nothing  
  Fallout 4 orders objectives itself. Does nothing.
