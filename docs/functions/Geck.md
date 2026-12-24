# Fusion:Geck

Fallout 3 / New Vegas GECK functions for Fallout 4 (FusionPapyrus.dll). Every function keeps its GECK name, parameter order and return value. A reference function (Ref.X) becomes a global here that takes the calling reference first. Most run Fallout 4's own implementation of the same script command, which Fallout 4 keeps with the GECK parameters: Eval calls its condition function, Run compiles the line as the console does. Functions marked Native need FusionPapyrus.dll; the rest are plain Papyrus.

316 working functions, and 3 that only return a fixed value ([listed at the end](#placeholders)).

## Fallout 4's own script commands

- `Float Eval(ObjectReference akSubject, String asFunction, Form akParam1 = None, Form akParam2 = None)`  
  Fallout 4's condition function for a script command (GetCurrentAIPackage, IsInCriticalStage ...) on akSubject, with form parameters; 0 when Fallout 4 has no such condition function.
- `Float EvalInt(ObjectReference akSubject, String asFunction, Int aiParam1 = 0, Int aiParam2 = 0)`  
  Eval with integer parameters.
- `Run(ObjectReference akSelf, String asLine)`  
  Runs one line through Fallout 4's script compiler, as the console does, with akSelf as the calling reference (None for a command that takes none). Forms go in by Arg.
- `String Arg(Form akForm)`  
  A form's ID as the script compiler reads it ("0001A4D7"); "0" for None.
- `EssentialDeathReload(String asMessage)`  
  Run with the message quoted.

## Challenges and chargen

State Fallout 4 does not keep; co-save

- `IncrementScriptedChallenge(String asChallenge, Int aiAmount = 1)`  
  Challenges are kept by the source CHAL EditorID (Fallout 4 has none).
- `UnlockChallenge(String asChallenge)`
- `Bool GetChallengeCompleted(String asChallenge)`
- `RemoveRecurringFromChallenge(String asChallenge)`
- `Bool ChallengeLocked(String asChallenge)`
- `RecordInChargen(Bool abInChargen)`  
  The flag GetInCharGen reads; SetInCharGen sets it.
- `Bool GetInCharGen()`
- `SetInCharGen(Bool abInChargen)`  
  SetInCharGen 1 blocks waiting until SetInCharGen 0. Saving stays allowed: Fallout 3's chargen quests autosave.

## Engine reads and commands

- `Bool IsImageSpaceActive(ImageSpaceModifier akModifier)`
- `Bool GetForceSneak(Actor akActor)`
- `Bool GetForceRun(Actor akActor)`
- `ObjectReference GetParentRef(ObjectReference akRef)`  
  The reference's enable-state parent.
- `Float ScriptEffectElapsedSeconds(Actor akTarget, MagicEffect akEffect)`  
  Seconds since the target's active effect of akEffect started (the effect script passes its own target and effect).
- `SetMerchantContainer(Actor akActor, ObjectReference akContainer)`  
  Fallout 4 keeps the merchant container on the actor's vendor faction, shared by its members.
- `RemoveMerchantContainer(Actor akActor)`
- `ShowSleepWaitMenu()`  
  Fallout 4 picks sleep (from a bed) or wait itself.
- `SwapTextureOnRef(ObjectReference akRef, String asBlock, String asTexture)`  
  asBlock is "Shape:Slot" ("##Shape" matches every shape containing the name), asTexture a path under textures\ with or without .dds.
- `Bool IsPlayerTagSkill(ActorValue akSkill)`  
  Tag skills belong to the mod that runs FNV/FO3 skills; false without one.
- `SetPlayerTagSkill(ActorValue akSkill, Bool abTagged)`
- `DisablePlayerControls(Bool abMovement = true, Bool abPipboy = true, Bool abFighting = true, Bool abPOV = true, Bool abLooking = false, Bool abRollover = false, Bool abSneaking = false)`  
  One Fusion:Geck input layer, kept in the co-save.
- `EnablePlayerControls(Bool abMovement = true, Bool abPipboy = true, Bool abFighting = true, Bool abPOV = true, Bool abLooking = false, Bool abRollover = false, Bool abSneaking = false)`
- `EnableFastTravel(Bool abEnable)`
- `EvaluatePackage(Actor akActor)`  
  GECK EvaluatePackage: the actor picks its package once the calling script has finished.
- `AddScriptPackage(Actor akActor, Package akPackage)`  
  The package runs once the calling script has finished and stays until it completes.
- `RemoveScriptPackage(Actor akActor, Package akPackage = None)`
- `StartConversation(Actor akSpeaker, Actor akTarget, Topic akTopic = None)`  
  Between two NPCs with a topic: the speaker says the topic to the target (SayReply carries it on). With the player: the talk opens once the player can talk (no menu, combat, sneaking or other conversation, the speaker within 512 units), on akTopic's lines when global B21\_Conv\_\<akTopic's EditorID\> gates greetings of them (converted plugins), else on a greeting. Until then it stays owed, also to a talk the player starts.
- `SayReply(TopicInfo akSaid, Actor akSpeaker, TopicInfo akReply, Bool abKeepSpeaker = false, TopicInfo akFallback = None)`  
  GECK conversation choices (TCLT), from the end fragment of akSaid: the conversation partner (abKeepSpeaker: the speaker) says akReply's topic back, or the other one when it has no line there. A reply nobody can voice still runs a result script: the matched INFO's when its actor is dead or disabled, else akFallback's. akSpeaker is None for a line said by a talking activator.
- `SayToActor(ObjectReference akSpeaker, Topic akTopic, ObjectReference akTarget)`  
  GECK SayTo with an actor target. Fallout 4's Say judges a loaded speaker's INFO conditions against its dialogue item target and ignores its target argument, so akTarget becomes that target first. A talking activator speaks, and is spoken to, as the actor it was given (SetTalkingActivatorActor); an actor that talks to one starts a conversation, which SayReply carries on. Any other target that is no actor is ignored.
- `Bool IsAnimPlaying(ObjectReference akRef, String asGroup = "")`
- `Bool GetTalkedToPC(Actor akActor)`
- `SetTalkingActivatorActor(ObjectReference akActivator, Actor akVoice)`  
  The actor the talking activator speaks for; None: itself.
- `UseWeapon(Actor akActor, Weapon akWeapon, ObjectReference akLocation, ObjectReference akTarget, Int aiShots, Bool abCrouch = true, Bool abHoldFire = true, Bool abAlwaysHit = false, Bool abDoNoDamage = false, ObjectReference akTargetLocation = None)`
- `SetIgnoreCrime(Actor akActor, Bool abIgnore)`  
  The GECK IgnoreCrime: the actor ignores every crime it witnesses (co-save).
- `Bool GetIgnoreCrime(Actor akActor)`
- `SetQuestDelay(Quest akQuest, Float afDelay)`  
  Keeps a delay for the quest, which GetQuestDelay returns (saved). Fallout 4 itself runs no quest script on a delay.
- `Float GetQuestDelay(Quest akQuest, Float afDefault)`  
  The quest's SetQuestDelay, else afDefault.
- `StopQuest(Quest akQuest)`  
  GECK StopQuest. A quest stopped while the player is in a conversation stops once it is over: FO3/FNV keep the conversation's choices of a quest a result script stops, Fallout 4 would drop them at once.
- `Bool DeferQuestStop(Quest akQuest)`  
  True while the player is in a conversation: akQuest stops once the conversation is over, and its GetQuestDelay is an hour until then, as FO3/FNV run no GameMode in a conversation.
- `RemoveAllTypedItems(ObjectReference akFrom, ObjectReference akTo, Bool abKeepOwnership = false, Bool abRemoveQuestItems = false, Int aiGeckFormType = 0, FormList akExcept = None)`  
  aiGeckFormType is a GECK form type code (40 weapon, 41 ammo ...); 0 is every type.
- `Bool IsSpellTarget(Actor akActor, Form akSpell)`
- `Bool IsCombatTarget(Actor akActor, Actor akTarget)`
- `Bool IsCurrentFurnitureRef(Actor akActor, ObjectReference akFurniture)`
- `Bool GetInCell(ObjectReference akRef, Cell akCell)`  
  GECK GetInCell: true in akCell and in every cell whose EditorID starts with akCell's.

## New Vegas systems Fallout 4 does not have

State in the co-save

- `RegisterForSayToDone(ObjectReference akSpeaker, String asScript)`  
  GECK Begin SayToDone with no topic: after every line akSpeaker says, its script asScript runs B21\_SayToDone().
- `Int GetStoredDisposition(Actor akActor, Actor akTarget)`  
  The disposition SetDisposition stored for the pair, -1 when none was.
- `StoreDisposition(Actor akActor, Actor akTarget, Int aiDisposition)`
- `Int DispositionRank(Int aiDisposition)`  
  The Fallout 4 relationship rank a disposition (0 to 100, 50 neutral) corresponds to.
- `Int GetDisposition(Actor akActor, Actor akTarget)`  
  The stored disposition, else the one the relationship rank stands for.
- `SetDisposition(Actor akActor, Actor akTarget, Int aiDisposition)`  
  Also sets the relationship rank, which conditions can read.
- `ModDisposition(Actor akActor, Actor akTarget, Int aiAmount)`
- `SetQuestObject(Form akItem, Bool abQuestObject)`  
  Every item of this base is a quest item (cannot be dropped, sold or stored) while set.
- `Float GetFatigue(Actor akActor)`  
  New Vegas fatigue (Fallout 4's Fatigue is Survival tiredness): 90 + 20 x Endurance + 10 x level plus ModFatigue, regenerating one point a second. At 0 or below the actor is knocked out until it regenerates above 0.
- `Float GetBaseFatigue(Actor akActor)`
- `DamageFatigue(Actor akActor, Float afAmount)`
- `RestoreFatigue(Actor akActor, Float afAmount)`
- `ModFatigue(Actor akActor, Float afAmount)`  
  GECK ModAV: changes the base.
- `SetBaseFatigue(Actor akActor, Float afValue)`  
  GECK SetAV.
- `ForceFatigue(Actor akActor, Float afValue)`  
  GECK ForceAV: sets the current value.
- `DisableNavMesh(Form akNavMesh)`  
  Cuts every portal of the NAVM, so actors path neither onto nor off it.
- `EnableNavMesh(Form akNavMesh)`
- `SetNoActivationSound(Form akSound)`  
  The sound played when something cannot be activated.
- `ClearNoActivationSound()`
- `PlayMusic(MusicType akType)`  
  GECK PlayMusic: one selection of the type (music made to loop loops), replacing the music the last PlayMusic started. Calling it again while it plays keeps it.
- `SetSecuritronExpression(ObjectReference akSecuritron, String asFace, String asExpression)`  
  New Vegas face screens: textures\creatures\securitron\<face\>\_\<expression\>.dds (Police, Infantry, Jane, Marilyn, MrHouse, Victor, YesMan; Neutral, Alert) on the screen shape Screen01:0.

## Plain Papyrus

- `Int GetAnimAction(Actor akActor)`  
  2 while the actor attacks (Fallout 4's IsAttacking), else -1: the GECK values scripts compare against.
- `Float GetGameSetting(String asSetting)`  
  Float and integer settings alike; Fallout 4's float getter returns 0 for an integer one.
- `Float Sin(Float afValue, Bool abRadians = false)`  
  Degrees; abRadians takes radians.
- `Float Cos(Float afValue, Bool abRadians = false)`
- `Float Tan(Float afValue, Bool abRadians = false)`
- `Float Log(Float afValue, Float afBase = 0.0)`  
  Natural log without a base. Papyrus has no log, so ln comes from a series on the mantissa.
- `Int AxisCode(String asAxis)`  
  The condition parameter value of a GECK axis ('X' 88, 'Y' 89, 'Z' 90).
- `Float GetStartingPos(ObjectReference akSelf, String asAxis)`
- `Float GetStartingAngle(ObjectReference akSelf, String asAxis)`
- `SetCellOwnership(Cell akCell, Form akOwner = None)`  
  No owner is the player.
- `SetOwnership(ObjectReference akRef, Form akOwner = None)`
- `Int GetWeaponAnimType(Actor akActor)`  
  GECK numbers: 0 hand to hand, 1 one-hand melee, 2 two-hand melee, 3+ guns. Fallout 4 numbers its weapon types 0 hand to hand, 1-4 one-hand melee, 5, 6, 8 two-hand melee, 9 gun, 10 grenade, 11 mine.
- `Int GetPCMiscStat(String asStat)`  
  GECK GetPCMiscStat for an FNV stat Fallout 4 does not track ("Caravan Games Won"): Fusion's own counter, 0 until something counts it.
- `ModPCMiscStat(String asStat, Int aiAmount)`  
  FO3 "Bobbleheads Found" is Fallout 4's "Bobbleheads Collected".
- `SetAngle(ObjectReference akRef, String asAxis, Float afDegrees)`
- `SetPos(ObjectReference akRef, String asAxis, Float afValue)`
- `Rotate(ObjectReference akSelf, String asAxis, String asDegreesPerSecond)`

## Condition functions

Eval and console commands (Run). Numbers a command line takes are passed as text, as the console reads them; an optional argument left blank (None, "") is left out of the line.

- `Bool IsPlayerInRegion(Form akArg0)`
- `Int GetMapMarkerVisible(ObjectReference akSelf)`
- `Int GetCurrentAIProcedure(ObjectReference akSelf)`  
  FO3 / FNV codes: a converted package answers its source type, a scripted conversation Dialogue (package 6, procedure 4).
- `Int GetCurrentAIPackage(ObjectReference akSelf)`
- `Bool IsOwner(ObjectReference akSelf, Form akArg0 = None)`
- `Int GetDayOfWeek()`
- `Bool GetInZone(ObjectReference akSelf, Form akArg0)`
- `Bool IsIdlePlaying(ObjectReference akSelf)`
- `Bool IsInCriticalStage(ObjectReference akSelf, Int aiArg0)`
- `Bool IsGoreDisabled()`
- `Bool GetIsCreatureType(ObjectReference akSelf, Int aiArg0)`  
  FO3/FNV GetIsCreatureType: whether akSelf is creature type aiArg0 (0 animal ... 7 giant), from the catalog's source type, else from its actor-type keywords.
- `Bool GetRestrained(ObjectReference akSelf)`
- `Bool GetShouldAttack(ObjectReference akSelf, Form akArg0)`
- `Bool HasBeenEaten(ObjectReference akSelf)`
- `Bool IsPlayerMovingIntoNewSpace()`
- `Int GetKnockedState(ObjectReference akSelf)`
- `Bool IsPC1stPerson()`
- `Int GetKillingBlowLimb(ObjectReference akSelf)`
- `Bool IsPCSleeping()`
- `Bool IsPlayerActionActive(Int aiArg0)`
- `Int GetFriendHit(ObjectReference akSelf)`
- `Int GetVATSMode()`
- `Int GetCauseofDeath(ObjectReference akSelf)`
- `Int GetHitLocation(ObjectReference akSelf)`
- `Bool GetIsCreature(ObjectReference akSelf)`
- `Int GetLastPlayerAction()`
- `Bool IsCurrentFurnitureObj(ObjectReference akSelf, Form akArg0)`
- `SetActorFullName(ObjectReference akSelf, Form akArg0)`
- `ClearOwnership(ObjectReference akSelf)`
- `ResetInventory(ObjectReference akSelf)`
- `SetCellImageSpace(Form akArg0, Form akArg1)`
- `SetVATSTarget(ObjectReference akSelf, String asArg0)`
- `SexChange(ObjectReference akSelf, String asArg0 = "", String asArg1 = "")`
- `ForceFlee(ObjectReference akSelf, Form akArg0 = None, Form akArg1 = None)`
- `Reset3DState(ObjectReference akSelf)`
- `SetPackDuration(ObjectReference akSelf, String asArg0)`
- `SetItemValue(ObjectReference akSelf, String asArg0)`
- `MatchRace(ObjectReference akSelf, Form akArg0)`
- `MatchFaceGeometry(ObjectReference akSelf, Form akArg0, String asArg1 = "")`
- `SetCellFullName(Form akArg0, Form akArg1)`
- `SetGlobalTimeMultiplier(String asArg0)`
- `TriggerHitShader(String asArg0 = "")`
- `SetLevel(ObjectReference akSelf, String asArg0)`
- `SetAllVisible(String asArg0)`
- `SetAllReachable(String asArg0)`
- `SetLastExtDoorActivated(Form akArg0)`
- `SetPCSleepHours(String asArg0)`
- `FadeSFX(String asArg0)`
- `SetFactionReaction(Form akArg0, Form akArg1, String asArg2)`
- `SetZoneRespawns(Form akArg0, String asArg1)`
- `SetMinimalUse(ObjectReference akSelf, String asArg0)`
- `SetNoAvoidance(String asArg0)`
- `WakeUpPC(String asArg0 = "")`
- `ClearActorsFactionsPlayerEnemyFlag(ObjectReference akSelf)`
- `PickIdle(ObjectReference akSelf)`
- `SetSceneIsComplex(String asArg0)`
- `StartMisterSandMan(ObjectReference akSelf, Form akArg0)`
- `StopWaiting(ObjectReference akSelf, Form akArg0)`
- `Wait(ObjectReference akSelf, Form akArg0)`
- `EnterTrigger(ObjectReference akSelf, Form akArg0)`
- `AddTopic(Form akArg0)`
- `SendAssaultAlarm(ObjectReference akSelf, Form akVictim = None, Form akFaction = None)`  
  Fallout 4's handler needs the calling actor (it does nothing without one).
- `Int GetActorAggroRadiusViolated(ObjectReference akSelf)`
- `Int GetActorCrimePlayerEnemy(ObjectReference akSelf)`
- `Int GetActorsInHigh(ObjectReference akSelf)`
- `Int GetAttacked(ObjectReference akSelf)`
- `Int GetCannibal(ObjectReference akSelf)`
- `Int GetDefaultOpen(ObjectReference akSelf)`
- `Int GetGroupMemberCount(ObjectReference akSelf)`
- `Int GetGroupTargetCount(ObjectReference akSelf)`
- `Int GetIdleDoneOnce(ObjectReference akSelf)`
- `Int GetIsPlayableRace(ObjectReference akSelf)`
- `Int GetLastHitCritical(ObjectReference akSelf)`
- `Int GetOffersServicesNow(ObjectReference akSelf)`
- `Int GetPlantedExplosive(ObjectReference akSelf)`
- `Int GetPlayerTeammateCount(ObjectReference akSelf)`
- `Int GetTrespassWarningLevel(ObjectReference akSelf)`
- `Int IsActorAVictim(ObjectReference akSelf)`
- `Int IsCloudy(ObjectReference akSelf)`
- `Int IsContinuingPackagePCNear(ObjectReference akSelf)`
- `Int IsInDangerousWater(ObjectReference akSelf)`
- `Int IsInMyOwnedCell(ObjectReference akSelf)`
- `Int IsMoving(ObjectReference akSelf)`
- `Int IsPCAMurderer(ObjectReference akSelf)`
- `Int IsPleasant(ObjectReference akSelf)`
- `Int IsRunning(ObjectReference akSelf)`
- `Int IsSnowing(ObjectReference akSelf)`
- `Int IsSwimming(ObjectReference akSelf)`
- `Int IsTimePassing(ObjectReference akSelf)`
- `Int IsTrespassing(ObjectReference akSelf)`
- `Int IsTurning(ObjectReference akSelf)`
- `Int IsWaiting(ObjectReference akSelf)`
- `Int IsWaterObject(ObjectReference akSelf)`
- `Int SameFactionAsPC(ObjectReference akSelf)`
- `Int SameRaceAsPC(ObjectReference akSelf)`
- `Int SameSexAsPC(ObjectReference akSelf)`
- `Float GetTimeDead(ObjectReference akSelf)`
- `Float GetClothingValue(ObjectReference akSelf)`
- `Float GetCurrentWeatherPercent(ObjectReference akSelf)`
- `Float GetWindSpeed(ObjectReference akSelf)`
- `Int Exists(ObjectReference akSelf, Form akArg0)`
- `Int GetFactionCombatReaction(ObjectReference akSelf, Form akArg0, Form akArg1)`
- `Int GetFactionRankDifference(ObjectReference akSelf, Form akArg0, Form akArg1)`
- `Int GetIsClass(ObjectReference akSelf, Form akArg0)`
- `Int GetIsUsedItem(ObjectReference akSelf, Form akArg0)`
- `Int GetIsUsedItemEquipType(ObjectReference akSelf, Form akArg0)`
- `Int GetIsVoiceType(ObjectReference akSelf, Form akArg0)`
- `Int GetPCExpelled(ObjectReference akSelf, Form akArg0)`
- `Int GetPCFactionAttack(ObjectReference akSelf, Form akArg0)`
- `Int GetPCFactionMurder(ObjectReference akSelf, Form akArg0)`
- `Int GetSpellUsageNum(ObjectReference akSelf, Form akArg0)`
- `Int GetTalkedToPCParam(ObjectReference akSelf, Form akArg0)`
- `Int IsCellOwner(ObjectReference akSelf, Form akArg0, Form akArg1 = None)`
- `Int IsLastIdlePlayed(ObjectReference akSelf, Form akArg0)`
- `Int IsTalkingActivatorActor(ObjectReference akSelf, Form akArg0)`
- `Int IsWeaponSkillType(ObjectReference akSelf, Form akArg0)`
- `Int SameFaction(ObjectReference akSelf, Form akArg0)`
- `Int SameRace(ObjectReference akSelf, Form akArg0)`
- `Int SameSex(ObjectReference akSelf, Form akArg0)`
- `Float GetThreatRatio(ObjectReference akSelf, Form akArg0)`
- `Int GetPCIsClass(Form akArg0)`
- `Int PlayerInRegion(Form akArg0)`
- `Int GetIsObjectType(ObjectReference akSelf, Int aiArg0)`
- `Int GetIsUsedItemType(ObjectReference akSelf, Int aiArg0)`
- `AdvancePCLevel()`
- `DisableAllActors()`
- `DuplicateAllItems(ObjectReference akSelf, Form akArg0 = None, String asArg1 = "")`
- `DuplicateNPCStats(ObjectReference akSelf, Form akArg0 = None)`
- `EvaluateSpellConditions(ObjectReference akSelf)`
- `KillAllActors(Form akArg0 = None)`
- `ModAmountSoldStolen(ObjectReference akSelf, String asArg0)`
- `ModFactionReaction(Form akArg0, Form akArg1, String asArg2)`
- `PlayMagicEffectVisuals(ObjectReference akSelf, Form akArg0, String asArg1 = "")`
- `ResetFallDamageTimer(ObjectReference akSelf)`
- `SelectPlayerSpell(Form akArg0)`
- `SetActorRefraction(ObjectReference akSelf, String asArg0)`
- `SetAudioMultithreading(String asArg0)`
- `SetClass(ObjectReference akSelf, Form akArg0)`
- `SetDefaultOpen(ObjectReference akSelf, String asArg0)`
- `SetForceRun(ObjectReference akSelf, String asArg0)`
- `SetImageSpace(ObjectReference akSelf, Form akArg0 = None)`
- `SetPCExpelled(Form akArg0, String asArg1)`
- `SetPCFactionAttack(Form akArg0, String asArg1)`
- `SetPCFactionMurder(Form akArg0, String asArg1)`
- `SetRigidBodyMass(ObjectReference akSelf, String asArg0)`
- `SetShowQuestItems(String asArg0)`
- `SetSize(ObjectReference akSelf, String asArg0)`
- `ShowQuestStages(Form akArg0)`
- `StopMagicEffectVisuals(ObjectReference akSelf, Form akArg0)`
- `ToggleActorsAI()`
- `ToggleMotionBlur()`
- `ShowLockpickMenu(ObjectReference akSelf, String asArg0 = "")`
- `ShowLockpickMenuDebug(ObjectReference akSelf, String asArg0 = "")`
- `SetCameraFOV(String asArg0 = "", String asArg1 = "")`
- `Int GetVATSBackAreaFree(ObjectReference akSelf, Form akArg0 = None)`
- `Int GetVATSBackTargetVisible(ObjectReference akSelf, Form akArg0)`
- `Int GetVATSFrontAreaFree(ObjectReference akSelf, Form akArg0 = None)`
- `Int GetVATSFrontTargetVisible(ObjectReference akSelf, Form akArg0)`
- `Int GetVATSLeftAreaFree(ObjectReference akSelf, Form akArg0 = None)`
- `Int GetVATSLeftTargetVisible(ObjectReference akSelf, Form akArg0)`
- `Int GetVATSRightAreaFree(ObjectReference akSelf, Form akArg0 = None)`
- `Int GetVATSRightTargetVisible(ObjectReference akSelf, Form akArg0)`

## Oblivion

TES4 Construction Set functions under their CS names. Same conventions as above: the calling reference first, then the CS arguments.

---- Crime: TES4 keeps one bounty every guard knows; these keep it on every FO4 crime faction (Track Crime) ----

- `Int GetCrimeGold(Actor akActor)`  
  The largest crime gold the actor has with any crime faction.
- `ModCrimeGold(Actor akActor, Int aiAmount)`  
  Changes the actor's (non-violent) crime gold with every crime faction.
- `SetCrimeGold(Actor akActor, Int aiAmount)`
- `PayFine(Bool abRemoveStolenItems = true)`  
  The player pays every crime faction's bounty; TES4 PayFine takes the stolen items, PayFineThief does not.
- `PayFineThief()`
- `GoToJail()`  
  To the jail of the crime faction with the largest bounty.
- `Bool IsPlayerInJail()`
- `Bool GetCrimeKnown(Actor akKnower, Int aiCrimeType, Actor akCriminal, Actor akVictim)`  
  Fallout 4's own GetCrimeKnown: 0 steal, 1 pickpocket, 2 trespass, 3 attack, 4 murder.
- `Int GetAmountSoldStolen()`  
  The value of stolen goods the player sold, as Fallout 4's ModAmountSoldStolen keeps it.
- `Bool GetPCFactionSteal(Faction akFaction)`  
  Fallout 4 keeps no PC steal flag per faction: scripts set it with SetPCFactionSteal (co-save).
- `SetPCFactionSteal(Faction akFaction, Bool abStole)`
- `Bool IsGuard(ObjectReference akSelf)`
- `SetNoRumors(ObjectReference akSelf, String asFlag)`

---- Actors -------------------------------------------------------------------------------------------------

- `Int GetGold(ObjectReference akSelf)`
- `Bool IsActorUsingATorch(ObjectReference akSelf)`
- `Bool IsPlayersLastRiddenHorse(ObjectReference akSelf)`  
  Fallout 4's mount state (IsPlayersLastRiddenMount); nothing in Fallout 4 is a ridden horse.
- `Bool IsRidingHorse(ObjectReference akSelf)`
- `Bool HasVampireFed(Actor akActor)`  
  Reads and clears the fed flag Fallout 4's vampire feed package sets.
- `VampireFeed(Actor akVampire, Actor akTarget)`  
  Fallout 4's vampire feed package on a target asleep in a bed.
- `Yield(Actor akActor)`  
  The actor leaves combat.
- `Actor CreateFullActorCopy(Actor akActor)`  
  A new actor of the actor's base at the actor, with a copy of its inventory.
- `DeleteFullActorCopy(Actor akCopy)`
- `Float Say(ObjectReference akSelf, Topic akTopic, Bool abForceSubtitle = false, Actor akSpeakAs = None)`  
  TES4 Say returns the seconds the speaker takes to finish the line, which Fallout 4's Say does not report.
- `Float SayTo(ObjectReference akSelf, ObjectReference akTarget, Topic akTopic, Bool abForceSubtitle = false)`
- `Float SpokenLineSeconds(ObjectReference akSpeaker, Topic akTopic)`  
  Seconds until akSpeaker finishes the line of akTopic it is saying, timed from the voice files as the engine times them; 0 when it is not saying akTopic.

---- Doors, positions, presentation --------------------------------------------------------------------------

- `SetDoorDefaultOpen(ObjectReference akSelf, String asFlag)`
- `Int GetDoorDefaultOpen(ObjectReference akSelf)`
- `ObjectReference SpaceAnchor(Form akCellOrWorldSpace)`  
  A reference in the interior cell or the worldspace's persistent cell, to MoveTo before SetPosition.
- `PositionCell(ObjectReference akSelf, Float afX, Float afY, Float afZ, Float afZRotRadians, Form akCell)`
- `PositionWorld(ObjectReference akSelf, Float afX, Float afY, Float afZ, Float afZRotRadians, Form akWorldSpace)`
- `ShowDialogSubtitles(Bool abShow)`  
  Fallout 4's bDialogueSubtitles setting.

---- Oblivion gates -----------------------------------------------------------------------------------------

- `ObjectReference GetOblivionGateEntryDoor()`  
  The last door the player took from one worldspace's exterior into another's (the gate into an Oblivion plane).
- `Float[] GetOblivionGateEntryPosition()`  
  Where the player stood at that door: x, y, z, heading in degrees; empty when none.
- `ClearOblivionGateEntry()`
- `CloseOblivionGate(ObjectReference akGate, Bool abNoReset = false)`  
  The gate is marked destroyed (GetDestroyed) and can no longer be used. Fallout 4 cannot reset a worldspace, so abNoReset changes nothing.
- `ForceCloseOblivionGate(ObjectReference akGate)`
- `CloseCurrentOblivionGate(Bool abNoReset = false)`  
  The player returns to where he entered the gate, facing it, and the gate closes.

---- FO3/FNV systems Fallout 4 lacks ------------------------------------------

- `Float GetLegacyActorValue(Actor akActor, String asName)`  
  FO3/FNV AI actor values Fallout 4 has none of (Responsibility, Mood): the value kept for akActor. Mood 0 and Responsibility 50 until set.
- `SetLegacyActorValue(Actor akActor, String asName, Float afValue)`  
  Sets a kept legacy actor value. Mood (0 neutral, 1 afraid, 2 annoyed, 3 cocky, 4 drugged, 5 pleasant, 6 angry, 7 sad) also changes akActor's face archetype.
- `ModLegacyActorValue(Actor akActor, String asName, Float afAmount)`
- `RegisterForOwnerHits(ObjectReference akItem, Actor akOwner)`  
  FNV weapon OnHit: while registered, every hit akOwner lands with akItem's weapon sends akItem's scripts OnHit, akTarget being what was hit and akAggressor akOwner.
- `UnregisterForOwnerHits(ObjectReference akItem)`
- `ObjectReference GetOwnerLastTarget(ObjectReference akSelf)`  
  FNV GetOwnerLastTarget: the last target hit by akSelf's owner (the actor akSelf registered with RegisterForOwnerHits, or akSelf itself when it is an actor); before any hit, the owner's combat target.
- `ObjectReference PlaceAtReticle(Form akForm, Int aiCount = 1, Float afMinDistance = 0.0, Float afMaxDistance = 0.0)`  
  FNV PlaceAtReticle: places aiCount of akForm where the player's crosshair ray hits, when that point is between afMinDistance and afMaxDistance (0: no limit) from the camera. The placed reference, or None.
- `DetonatePlacedExplosives(Actor akOwner)`  
  FNV DetonatePlacedExplosives: explodes every live explosive akOwner placed (placed or thrown C4-style explosives and mines).
- `Int GetArmorRating(Actor akActor)`  
  FO3/FNV GetArmorRating: the physical damage resistance of the armor akActor has equipped.
- `SetHardcore(Bool abHardcore)`  
  FNV SetHardcore: Hardcore is Fallout 4's Survival difficulty. True sets Survival; false leaves Survival for Normal.
- `DisableAllMines()`  
  FO3 DisableAllMines: disables every mine placed in the player's cell.
- `RemapWaterType(Form akFrom, Form akTo)`  
  FO3 RemapWaterType: water of type akFrom is akTo from now on, in loaded cells and in cells that load later (saved).
- `CastImmediateOnSelf(ObjectReference akSelf, Form akMagicItem)`  
  GECK CIOS with any magic item (FO3/FNV cast enchantments and ingestibles too): akSelf casts it on itself, instantly.
- `Dispel(Actor akActor, Form akMagicItem)`  
  GECK Dispel with any magic item: removes akActor's active effects of it, an enchantment's too.
- `ObjectReference GetActionRef(ObjectReference akSelf)`  
  GECK ActionRef of a reference: what last activated akSelf, or None. A bare Ref.Activate in a quest or result script activates Ref with it.
- `AgeRace(Actor akActor, Int aiSteps)`  
  FO3/FNV AgeRace for Fallout 4's HumanRace and HumanChildRace, one age step apart.
- `ResetXP()`  
  FNV ResetXP: the player's experience back to 0, the base value of Fallout 4's Experience actor value.

---- More GECK commands -----------------

- `Bool HasFlames(ObjectReference akRef)`  
  GECK HasFlames: whether the reference's loaded 3D has flame nodes attached.
- `ForceTerminalBack()`  
  GECK ForceTerminalBack, from a terminal menu item's fragment: the terminal goes back one level (its back button), or closes at the top level.
- `ShowRepairMenu(Actor akRepairer)`  
  GECK ShowRepairMenu: the player repairs gear, paying akRepairer (None: with own means). Needs a condition mod's provider (B21\_CND); Fallout 4's own command does nothing, as its gear has no condition.
- `AlwaysShowActorSubtitles(Actor akActor, Bool abAlways)`  
  FNV AlwaysShowActorSubtitles: akActor's lines are subtitled whatever the player's subtitle settings. Cleared on every load, as in FNV.
- `ObjectReference GetPackageTarget(Actor akActor)`  
  GECK GetPackageTarget: the target of akActor's running AI package, or None (Fallout 4's own GetPackageTarget).
- `ToggleDemigodMode()`  
  FNV tdm: the player takes damage but cannot die. Fallout 4's ToggleImmortalMode (tim) is that mode.
- `PurgeCellBuffers()`  
  GECK pcb: Fallout 4's own PurgeCellBuffers.
- `Float GetWalkSpeed(Actor akActor)`  
  GECK GetWalkSpeed: akActor's current walk speed in units per second.
- `Float GetRadiationLevel(Actor akActor)`  
  GECK GetRadiationLevel: rads per second akActor takes from radiation around it (rad zones, water, storms), after its radiation resistance; 0 outside radiation.
- `Bool GetIsFormType(ObjectReference akSelf, String asFormType)`  
  GECK GetIsFormType: akSelf's base object is of the record type asFormType ("TERM", "NPC\_", "WEAP" ...). Fallout 4 types only; FNV-only types (CREA ...) never match.
- `ObjectReference ObjectUnderReticle(Int aiUnused, Float afMaxDistance)`  
  FNV ObjectUnderReticle: the reference under the crosshair within afMaxDistance units (0: no limit), actors and items included; None for land, sky or nothing. The first argument (0 at every known call) is not used.

xNVSE console commands called as script commands (con\_\<Command\>): Fallout 4's console command of the same job.

- `con_ToggleMenus()`  
  tm: hides or shows every menu and the HUD.
- `con_CloseAllMenus()`  
  CloseAllMenus: closes every open menu but the HUD.
- `con_Save(String asName)`  
  Save \<name\>: saves the game under asName (names without spaces).

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Bool GetVampire(Actor akActor)`: returns `False`  
  Fallout 4 has no vampirism, as the GetVampire condition reads: 0.
- `ForceRadioStationUpdate(ObjectReference akSelf)`: does nothing  
  GECK ForceRadioStationUpdate: nothing to do. Fallout 4 updates radio broadcasts every frame (its own ForceRadioStationUpdate command is empty).
- `AddAchievement(Int aiAchievement)`: does nothing  
  GECK AddAchievement: Fallout New Vegas / Fallout 3 achievements do not exist in Fallout 4 and Fallout 4's own ids mean other achievements, so nothing is unlocked; the call is logged.
