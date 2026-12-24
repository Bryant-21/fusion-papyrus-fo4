Scriptname Fusion:kNVSE Native Hidden
{kNVSE animation commands for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas.
Functions keep kNVSE's name, parameter order and return value, with the Fusion:NVSE rules:
- A reference-calling command (ref.Command) becomes a global taking the reference first.
- array_var is an Int handle in Fusion:NVSE's array store.
- A KF path names the Fallout 4 clip made from it that Fusion Framework's animation bridge knows; a path without one
  does nothing and returns 0.
- Overrides last for the session, as kNVSE's do: register them again after a load.}

Int Function SetActorAnimationPath(Actor akActor, Int aiFirstPerson, Int aiEnable, String asPath, Int aiPollCondition = 0, Var akConditionOwner = None, String asCondition = "", Int aiMatchBaseGroupId = 0) Native Global
{While enabled, the clip for asPath (a KF, or a folder of KFs) plays wherever Fallout 4 would play a clip of the same animation group on akActor (None = every actor; first person None = the player). A condition lambda arrives as asCondition, the name of a function on akConditionOwner (the calling script, or for a Global condition function the String name of its script): the override is on while it returns true, asked every 250 ms (kNVSE asks when it picks an animation, or every frame with aiPollCondition). Precedence is kNVSE's: an override for the actor beats the mod's AnimGroupOverride folders for its weapon, base, race or plugin, and those beat one for every actor; of the same scope the later registration (the script) wins. aiMatchBaseGroupId is accepted and ignored.}

Int Function SetWeaponAnimationPath(Form akWeapon, Int aiFirstPerson, Int aiEnable, String asPath) Native Global
{As SetActorAnimationPath, for any actor while it has akWeapon equipped.}

Int Function PlayAnimationPath(Actor akActor, String asPath, Int aiFirstPerson = -1) Native Global
{Plays the clip for asPath once on akActor, as a dynamic idle on its third-person graph.}

Int Function GetAnimationAttributes(String asPath) Native Global
{StringMap of the clip: sequenceName, textKeyTimes and textKeyValues (arrays of the source KF's text keys, or the last SetAnimTextKeys); 0 for a path without a clip.}

Int Function SetAnimTextKeys(String asPath, Int aiTimes, Int aiValues, Int aiPointOfView = -1) Native Global
{Replaces the clip's text keys that GetAnimationAttributes reports (the arrays must be the same size). Fallout 4 plays no FNV text keys from a clip.}

Float Function GetAnimTextKeyTime(Actor akActor, String asPath, String asTextKey) Native Global
{Time of the first text key asTextKey of the clip, as GetAnimationAttributes reports the keys; -1 when it has none. kNVSE reads the sequence playing on akActor.}

Int Function AddAnimTextKey(String asPath, Float afTime, String asTextKey) Native Global
{Adds a text key to what GetAnimationAttributes reports for the clip. Fallout 4 plays no FNV text keys.}

Int Function RemoveAnimTextKey(String asPath, Int aiIndex) Native Global
{Removes the text key at aiIndex from what GetAnimationAttributes reports for the clip.}

Int Function LoadAnimation(Actor akActor, String asPath, Int aiFirstPerson = 0) Native Global
{1 when there is a clip for asPath (loaded the first time it plays), else 0.}

Idle Function CreateIdleAnimForm(String asPath, Int aiType = 0) Native Global
{A runtime Idle that plays the clip once, as PlayAnimationPath does; None for a path without a clip. aiType (kNVSE's sequence type) is ignored.}

Int Function CopyAnimationsToForm(Form akFrom, Form akTo) Native Global
{Registers every override of akFrom (SetActorAnimationPath on a reference, SetWeaponAnimationPath, an AnimGroupOverride form folder) for akTo too; returns how many.}

Int Function ActivateAnim(Actor akActor, String asPath, Int aiFirstPerson = -1, Int aiPriority = 0, Int abStartOver = 0, Float afWeight = 1.0, Float afEaseInTime = 0.0, String asTimeSyncPath = "") Global
{Plays the clip once, as PlayAnimationPath. kNVSE layers the sequence over the running animations by priority and weight; a Fallout 4 dynamic idle takes the whole body until it ends or DeactivateAnim stops it.}
    Return PlayAnimationPath(akActor, asPath, aiFirstPerson)
EndFunction

Int Function DeactivateAnim(Actor akActor, String asPath, Float afEaseOutTime = 0.0) Global
{Ends the idle ActivateAnim started (IdleStop on the actor's graph).}
    If !akActor
        Return 0
    EndIf
    akActor.PlayAnimation("IdleStop")
    Return 1
EndFunction
