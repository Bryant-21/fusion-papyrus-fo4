# Fusion:Skyrim

Skyrim SE Papyrus functions for Fallout 4 (FusionPapyrus.dll). Only the functions Fallout 4 lacks or changed are here; the rest of Skyrim's base-script API runs unchanged. Every function keeps its Skyrim name, parameter order and return value. A Skyrim member function (Actor.X, Form.X, ...) becomes a global here that takes the object first (akSelf). Shout and WordOfPower are the Fallout 4 VM types Fusion's Shout.psc / WordOfPower.psc declare. Native functions need FusionPapyrus.dll; the rest are plain Papyrus. Functions Fallout 4 cannot express are declared so scripts compile, and return a neutral value (False, 0, None).

79 working functions, and 22 that only return a fixed value ([listed at the end](#placeholders)).

## ActiveMagicEffect

- `RegisterForLOS(ScriptObject akSelf, Actor akViewer, ObjectReference akTarget)`  
  Registers every script bound to akSelf's form, alias or effect for akViewer gaining and losing sight of akTarget, again after each change (RearmLOS) until UnregisterForLOSEvents: Fallout 4's detection LOS registrations, which fire once. Co-saved.
- `RegisterForSingleLOSGain(ScriptObject akSelf, Actor akViewer, ObjectReference akTarget)`  
  Fallout 4's one-shot detection LOS gain registration, for every script bound to akSelf's form, alias or effect (Skyrim sends the event to all of them).
- `RegisterForSingleLOSLost(ScriptObject akSelf, Actor akViewer, ObjectReference akTarget)`  
  Fallout 4's one-shot detection LOS lost registration, for every script bound to akSelf's form, alias or effect.
- `RegisterForSingleUpdate(ScriptObject akSelf, Float afInterval)`  
  One update in afInterval real seconds for every script bound to akSelf's form, alias or effect (OnTimer). Independent of RegisterForUpdate, as in Skyrim.
- `RegisterForSingleUpdateGameTime(ScriptObject akSelf, Float afInterval)`  
  One update in afInterval game hours for every script bound to akSelf's form, alias or effect (OnTimerGameTime).
- `RegisterForSleep(ScriptObject akSelf)`  
  FO4 RegisterForPlayerSleep; the events are OnPlayerSleepStart / OnPlayerSleepStop (they add the bed).
- `RegisterForUpdate(ScriptObject akSelf, Float afInterval)`  
  Registers akSelf's form, alias or effect for an update every afInterval real seconds (menu time excluded), as Skyrim: every script bound to it gets the event (OnTimer), re-armed by RearmUpdate until UnregisterForUpdate; a later call replaces the interval. Co-saved; Fallout 4 drops the timers when a quest stops, as Skyrim drops the registration.
- `RegisterForUpdateGameTime(ScriptObject akSelf, Float afInterval)`  
  RegisterForUpdate in game hours (OnTimerGameTime), re-armed by RearmUpdate. Co-saved.
- `UnregisterForSleep(ScriptObject akSelf)`  
  FO4 UnregisterForPlayerSleep.
- `UnregisterForUpdate(ScriptObject akSelf)`  
  Ends akSelf's single and repeating real-time updates on every bound script.
- `UnregisterForUpdateGameTime(ScriptObject akSelf)`  
  Ends akSelf's single and repeating game-time updates on every bound script.

## Actor

- `Bool AddShout(Actor akSelf, Shout akShout)`  
  Adds the shout to the actor's known shouts (co-saved; Fallout 4 has no shout list). True when it was not known yet. A shout plugin reads the state through the FusionPapyrus\_IsShoutKnown export.
- `DamageActorValue(Actor akSelf, String asValueName, Float afDamage)`  
  FO4 DamageValue on the actor value named asValueName.
- `DamageAV(Actor akSelf, String asValueName, Float afDamage)`  
  Skyrim's short form of DamageActorValue.
- `EquipShout(Actor akSelf, Shout akShout)`  
  Records the actor's equipped shout (co-saved).
- `ForceActorValue(Actor akSelf, String asValueName, Float afNewValue)`  
  Sets the current value to afNewValue: FO4 has no ForceValue, so the permanent modifier takes the difference (ModValue).
- `ForceAV(Actor akSelf, String asValueName, Float afNewValue)`  
  Skyrim's short form of ForceActorValue.
- `Float GetActorValue(Actor akSelf, String asValueName)`  
  FO4 GetValue on the actor value named asValueName (ActorValueByName); 0.0 for a name Fallout 4 lacks.
- `Float GetActorValueMax(Actor akSelf, String asValueName)`  
  GetValueMax on the actor value named asValueName: base plus permanent modifiers plus buffs and debuffs.
- `Float GetActorValuePercentage(Actor akSelf, String asValueName)`  
  FO4 GetValuePercentage on the actor value named asValueName.
- `Float GetAV(Actor akSelf, String asValueName)`  
  Skyrim's short form of GetActorValue.
- `Float GetAVMax(Actor akSelf, String asValueName)`  
  Skyrim's short form of GetActorValueMax.
- `Float GetAVPercentage(Actor akSelf, String asValueName)`  
  Skyrim's short form of GetActorValuePercentage.
- `Float GetBaseActorValue(Actor akSelf, String asValueName)`  
  FO4 GetBaseValue on the actor value named asValueName.
- `Float GetBaseAV(Actor akSelf, String asValueName)`  
  Skyrim's short form of GetBaseActorValue.
- `Armor GetEquippedArmorInSlot(Actor akSelf, Int aiSlot)`  
  The armor worn in biped slot aiSlot (30..61, as Skyrim and Fallout 4 number them), or None.
- `Shout GetEquippedShout(Actor akSelf)`  
  The actor's equipped shout (EquipShout), or None.
- `Weapon GetEquippedWeapon(Actor akSelf, Bool abLeftHand = false)`  
  Fallout 4 has no left-hand weapon: abLeftHand gives None, else the FO4 equipped weapon (equip index 0).
- `Float GetVoiceRecoveryTime(Actor akSelf)`  
  Seconds of shout cooldown left.
- `Bool HasLOS(Actor akSelf, ObjectReference akOther)`  
  FO4 HasDetectionLOS.
- `ModActorValue(Actor akSelf, String asValueName, Float afAmount)`  
  FO4 ModValue on the actor value named asValueName.
- `ModAV(Actor akSelf, String asValueName, Float afAmount)`  
  Skyrim's short form of ModActorValue.
- `Bool RemoveShout(Actor akSelf, Shout akShout)`  
  Removes the shout from the actor's known shouts (and unequips it). True when it was known.
- `RestoreActorValue(Actor akSelf, String asValueName, Float afAmount)`  
  FO4 RestoreValue on the actor value named asValueName.
- `RestoreAV(Actor akSelf, String asValueName, Float afAmount)`  
  Skyrim's short form of RestoreActorValue.
- `SetActorValue(Actor akSelf, String asValueName, Float afValue)`  
  FO4 SetValue (the base value, as Skyrim's SetActorValue) on the actor value named asValueName.
- `SetAllowFlyingEx(Actor akSelf, Bool abAllowed = true, Bool abAllowCrash = true, Bool abAllowSearch = false)`  
  FO4 SetAllowFlying takes the same three flags.
- `SetAV(Actor akSelf, String asValueName, Float afValue)`  
  Skyrim's short form of SetActorValue.
- `SetDontMove(Actor akSelf, Bool abDontMove = true)`  
  Uses FO4 SetRestrained, Fallout 4 having no don't-move flag (the actor stays put; unlike Skyrim's flag, a restrained actor also does not turn).
- `SetVehicle(Actor akSelf, ObjectReference akVehicle)`  
  A cart tethered to a horse (TetherToHorse) carries akSelf from its origin, where Skyrim's cart clips sit them, until SetVehicle(None) or they climb down. An actor goes to FO4 SetVehicle; any other object carries nobody.
- `SetVoiceRecoveryTime(Actor akSelf, Float afTime)`  
  Sets the actor's shout cooldown in seconds. It counts down while no menu is open and is co-saved; a shout plugin can take it over (FusionPapyrus\_SetShoutProvider export).
- `Int ShowGiftMenu(Actor akSelf, Bool abGivingGift, FormList apFilterList = None, Bool abShowStolenItems = false, Bool abUseFavorPoints = true)`  
  Fallout 4 has no gift menu: opens the actor's inventory for transfer (FO4 OpenInventory, forced) and returns 0 (Skyrim's count of gifted items is not reported).
- `UnequipShout(Actor akSelf, Shout akShout)`  
  Clears the actor's equipped shout when it is akShout.

## Debug

- `SendAnimationEvent(ObjectReference arRef, String asEventName)`  
  FO4 PlayAnimation sends the event to the reference's behavior graph.
- `ToggleAI()`  
  The console's tai, through Fusion:Geck.Run.
- `ToggleCollisions()`  
  The console's tcl, through Fusion:Geck.Run.
- `ToggleMenus()`  
  The console's tm, through Fusion:Geck.Run.

## Faction

- `Int GetReaction(Faction akSelf, Faction akOther)`  
  The faction's reaction to akOther: 0 neutral, 1 enemy, 2 ally, 3 friend (its FO4 relation list, as Skyrim's).
- `ModReaction(Faction akSelf, Faction akOther, Int aiAmount)`  
  GetReaction plus aiAmount, clamped to 0..3, through the one-way SetReaction.
- `SetReaction(Faction akSelf, Faction akOther, Int aiNewValue)`  
  Sets akSelf's reaction to akOther only (0 neutral, 1 enemy, 2 ally, 3 friend; clamped), as Skyrim: what Fallout 4's Faction.SetAlly / SetEnemy do for each direction.

## Game

- `AddAchievement(Int aiAchievementID)`  
  Adds the achievement to the player's profile: Fallout 4's own AddAchievement would award Fallout 4's achievement with that number, so Fusion keeps Skyrim's in My Games/Fallout4/F4SE/FusionPapyrus\_SkyrimAchievements.txt (account-wide, like the platform's) and logs the unlock once.
- `Int CalculateFavorCost(Int aiFavorPrice)`  
  Fallout 4 has no Speech favor discount: the price unchanged.
- `DisablePlayerControls(Bool abMovement = true, Bool abFighting = true, Bool abCamSwitch = false, Bool abLooking = false, Bool abSneaking = false, Bool abMenu = true, Bool abActivate = true, Bool abJournalTabs = false, Int aiDisablePOVType = 0)`  
  Skyrim's global control state on a Fusion input layer, mapped like Fallout 4's InputEnableLayer.DisablePlayerControls (same first eight flags); VATS goes with fighting and favorites with the menus. The camera switch is locked per aiDisablePOVType (0 script, 1 werewolf, ...) until EnablePlayerControls with that type. Co-saved.
- `EnableFastTravel(Bool abEnable = true)`  
  Fusion:Geck's co-saved fast-travel switch.
- `EnablePlayerControls(Bool abMovement = true, Bool abFighting = true, Bool abCamSwitch = true, Bool abLooking = true, Bool abSneaking = true, Bool abMenu = true, Bool abActivate = true, Bool abJournalTabs = true, Int aiDisablePOVType = 0)`  
  Re-enables the flagged controls of DisablePlayerControls; the camera switch only for aiDisablePOVType's lock, and it stays disabled while another type holds it.
- `Float GetSunPositionX()`  
  X of the sun's world position (the sky's sun node), 0.0 without a sky.
- `Float GetSunPositionY()`  
  Y of the sun's world position.
- `Float GetSunPositionZ()`  
  Z of the sun's world position.
- `IncrementSkill(String asSkillName, Int aiCount = 1)`  
  Raises the skill named asSkillName (a Fallout 4 actor value: OneHanded, Marksman, Lockpicking, ...) by aiCount whole levels through the progression rules a mod registered with Fusion Framework. With none active it is FO4 Game.IncrementSkill(av, aiCount). aiCount is a Fusion addition; Skyrim calls compile unchanged.
- `IncrementSkillBy(String asSkillName, Int aiCount)`  
  IncrementSkill with a count.
- `Bool IsWordUnlocked(WordOfPower akWord)`  
  True after UnlockWord.
- `ShowLimitedRaceMenu()`  
  Fallout 4's surgery mode of the race menu (ShowRaceMenu uiMode 3, what its surgeon and surgery chair scripts open): appearance only, no sex change; Fallout 4 has one playable race.
- `TeachWord(WordOfPower akWord)`  
  Marks the word of power learned (co-saved; Fallout 4 has no words). A shout mod reads it through FusionPapyrus\_IsWordUnlocked.
- `UnlockWord(WordOfPower akWord)`  
  Marks the word of power learned and unlocked (co-saved).

## ObjectReference

- `Int GetAllItemsCount(ObjectReference akSelf)`  
  FO4 GetItemCount(None) counts every item.
- `Bool IsContainerEmpty(ObjectReference akSelf)`  
  FO4 GetItemCount(None) counts every item.
- `MoveToInteractionLocation(ObjectReference akSelf, ObjectReference akTarget)`  
  FO4 MoveTo (Fallout 4 has no interaction-location offsets for scripts).
- `RemoveAllItems(ObjectReference akSelf, ObjectReference akTransferTo = None, Bool abKeepOwnership = false, Bool abRemoveQuestItems = false)`  
  Fusion:Geck.RemoveAllTypedItems (every type), which honours abRemoveQuestItems; FO4's own RemoveAllItems has no such flag.
- `SetMotionType(ObjectReference akSelf, Int aeMotionType, Bool abAllowActivate = true)`  
  FO4 SetMotionType, except on a cart tethered to a horse (TetherToHorse), which stays keyframed: Motion\_Keyframed parks it, Motion\_Dynamic lets the horse pull it.

## Helpers (not Skyrim functions)

- `ActorValue ActorValueByName(String asName)`  
  The actor value whose editor ID is asName (Fallout 4 registers Skyrim's names: Health, Aggression, Variable01..10, WaitingForPlayer, DragonSouls, OneHanded ...; plugin actor values keep theirs). None, logged once, for a name Fallout 4 does not have.
- `Float GetValueMax(Actor akSelf, ActorValue akValue)`  
  Skyrim's GetActorValueMax on an actor value form: base plus permanent modifiers plus buffs and debuffs (Fallout 4's temporary modifier), without damage.
- `Float GetInventoryWeight(ObjectReference akSelf)`  
  The weight of everything akSelf carries, what Fallout 4 compares with the carry weight for encumbrance: Skyrim's InventoryWeight actor value, which Fallout 4 does not register.
- `RearmUpdate(ScriptObject akSelf, Int aiTimerID)`  
  Call it first in every OnTimer / OnTimerGameTime (Skyrim's OnUpdate / OnUpdateGameTime): restarts akSelf's timer while its form, alias or effect is registered with RegisterForUpdate / RegisterForUpdateGameTime. Other timer ids (single updates, direct calls) do nothing.
- `RearmLOS(ScriptObject akSelf, ObjectReference akViewer, ObjectReference akTarget, Bool abGained)`  
  Call it first in every OnGainLOS / OnLostLOS: while RegisterForLOS(akViewer, akTarget) holds, registers akSelf for the opposite change (Fallout 4's detection LOS events fire once).
- `UnregisterForLOSEvents(ScriptObject akSelf, Actor akViewer, ObjectReference akTarget)`  
  Skyrim's UnregisterForLOS (Fallout 4's ScriptObject owns that name): ends the RegisterForLOS / RegisterForSingleLOS\* registrations of every script bound to akSelf's form, alias or effect for this viewer and target.
- `RegisterForTrackedStats(ScriptObject akSelf)`  
  Skyrim's argument-free RegisterForTrackedStatsEvent (Fallout 4's takes a stat and a threshold): every script bound to akSelf's form, alias or effect gets OnTrackedStatsEvent(stat, value) for every stat change. Co-saved.
- `UnregisterForTrackedStats(ScriptObject akSelf)`  
  Skyrim's argument-free UnregisterForTrackedStatsEvent.
- `RideCart(Actor akSelf, ObjectReference akVehicle)`  
  SetVehicle's part for a cart tethered to a horse; anything else, or None, ends the ride.
- `Bool SetTowMotion(ObjectReference akSelf, Int aeMotionType)`  
  SetMotionType's part for a cart tethered to a horse: keyframed parks it, dynamic lets the horse pull it again. False for any other object.

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `ClearKeepOffsetFromActor(Actor akSelf)`: does nothing  
  See KeepOffsetFromActor. Does nothing.
- `Float GetWarmthRating(Actor akSelf)`: returns `0.0`  
  Survival-mode warmth (Skyrim SE); Fallout 4 has none. Returns 0.0. Shared with Armor and Light, so it takes a Form.
- `KeepOffsetFromActor(Actor akSelf, Actor arTarget, Float afOffsetX, Float afOffsetY, Float afOffsetZ, Float afOffsetAngleX = 0.0, Float afOffsetAngleY = 0.0, Float afOffsetAngleZ = 0.0, Float afCatchUpRadius = 20.0, Float afFollowRadius = 5.0)`: does nothing  
  Fallout 4 Papyrus has no keep-offset AI override. Does nothing.
- `SendLycanthropyStateChanged(Actor akSelf, Bool abIsWerewolf)`: does nothing  
  Feeds Skyrim's werewolf dialogue/stat state; Fallout 4 has none. Does nothing.
- `SendVampirismStateChanged(Actor akSelf, Bool abIsVampire)`: does nothing  
  Feeds Skyrim's vampire dialogue/stat state; Fallout 4 has none. Does nothing.
- `SetExpressionOverride(Actor akSelf, Int aiMood, Int aiStrength = 100)`: does nothing  
  Skyrim's mood expressions (aiMood 0..16) have no Fallout 4 equivalent (FO4 faces are driven by ChangeAnimFaceArchetype keywords). Does nothing.
- `DebugChannelNotify(String channel, String asMessage)`: does nothing  
  Logged with FO4 Debug.Trace (Fallout 4 has no debug channels).
- `TakeScreenshot(String asFilename)`: does nothing  
  Fallout 4 Papyrus cannot write a screenshot file. Does nothing.
- `Bool AddHavokBallAndSocketConstraint(ObjectReference arRefA, String arRefANode, ObjectReference arRefB, String arRefBNode, Float afRefALocalOffsetX = 0.0, Float afRefALocalOffsetY = 0.0, Float afRefALocalOffsetZ = 0.0, Float afRefBLocalOffsetX = 0.0, Float afRefBLocalOffsetY = 0.0, Float afRefBLocalOffsetZ = 0.0)`: returns `False`  
  Fallout 4 Papyrus has no Havok constraint API. Returns False.
- `Bool IsPlayerSungazing()`: returns `False`  
  Skyrim's sun-gaze effect; Fallout 4 has none. Returns False.
- `Bool RemoveHavokConstraints(ObjectReference arFirstRef, String arFirstRefNodeName, ObjectReference arSecondRef, String arSecondRefNodeName)`: returns `False`  
  See AddHavokBallAndSocketConstraint. Returns False.
- `SendWereWolfTransformation()`: does nothing  
  Skyrim's werewolf transformation is engine code tied to its race and HUD; Fallout 4 has none. Does nothing.
- `SetAllowFlyingMountLandingRequests(Bool abAllow)`: does nothing  
  Dragon mount landing (Dragonborn); Fallout 4 has none. Does nothing.
- `SetBeastForm(Bool abEntering)`: does nothing  
  Skyrim's beast-form flag (menus, sleep and dialogue gated for werewolf / vampire lord); Fallout 4 has none. Does nothing.
- `SetHudCartMode(Bool abSetCartMode = true)`: does nothing  
  The Helgen cart HUD mode; Fallout 4 has none. Does nothing.
- `SetSunGazeImageSpaceModifier(ImageSpaceModifier apImod = NONE)`: does nothing  
  Skyrim's sun-gaze effect; Fallout 4 has none. Does nothing.
- `RemoveAllStolenItems(ObjectReference akSelf, ObjectReference akTransferTo = None)`: does nothing  
  Skyrim's stolen-item flag per inventory entry is not exposed to Fallout 4 Papyrus. Does nothing.
- `SetContainerAllowStolenItems(ObjectReference akSelf, Bool setAllowStolenItems)`: does nothing  
  Skyrim container flag; Fallout 4 has none. Does nothing.
- `Preload(Spell akSelf)`: does nothing  
  Fallout 4 loads a spell's art on demand; nothing to do.
- `Unload(Spell akSelf)`: does nothing  
  See Preload.
- `Int GetCurrentBudget(Int aiBudgetNumber)`: returns `0`  
  Fallout 4's GetCurrentBudget returns text; Skyrim's Int has no source. Returns 0.
- `Int GetCurrentMemory()`: returns `0`  
  Fallout 4's GetCurrentMemory returns text; Skyrim's Int has no source. Returns 0.
