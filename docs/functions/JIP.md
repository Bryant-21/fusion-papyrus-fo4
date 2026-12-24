# Fusion:JIP

JIP LN NVSE script functions for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas. Functions keep their JIP LN name, parameter order and return value, with the Fusion:NVSE rules:

- A reference-calling command (ref.Command) becomes a global taking the reference first.
- Commands that use the calling reference only as a default (AuxiliaryVariable\*, RefMapArray\*) keep JIP's order; pass the calling reference as the optional form argument.
- string\_var is a plain Papyrus String; array\_var is an Int handle in Fusion:NVSE's array store (ar\_\* reads it).
- Format-string arguments take the finished String (build it with Fusion:NVSE.sv\_Construct). Functions marked Native need FusionPapyrus.dll; the rest are plain Papyrus over Fallout 4.

266 working functions, and 5 that only return a fixed value ([listed at the end](#placeholders)).

## Auxiliary variables

Named arrays of numbers, forms and strings attached to a form, saved in the co-save (Fusion:Store). "\*name" = temporary (not saved), "\_name" = public. akOwner None fails, as JIP without a calling reference. Index \< 0 reads the last value; set with index \< 0 or = size appends.

- `Int AuxiliaryVariableGetSize(String asName, Form akOwner = None)`
- `Int AuxiliaryVariableGetType(String asName, Int aiIndex = 0, Form akOwner = None)`  
  0 none, 1 number, 2 form, 4 string.
- `Float AuxiliaryVariableGetFloat(String asName, Int aiIndex = 0, Form akOwner = None)`
- `Form AuxiliaryVariableGetRef(String asName, Int aiIndex = 0, Form akOwner = None)`
- `String AuxiliaryVariableGetString(String asName, Int aiIndex = 0, Form akOwner = None)`
- `Bool AuxiliaryVariableSetFloat(String asName, Float afValue, Int aiIndex = 0, Form akOwner = None)`
- `Bool AuxiliaryVariableSetRef(String asName, Form akValue, Int aiIndex = 0, Form akOwner = None)`
- `Bool AuxiliaryVariableSetString(String asName, String asValue, Int aiIndex = 0, Form akOwner = None)`
- `Int AuxiliaryVariableGetAsArray(String asName, Form akOwner = None)`  
  Array of the variable's values, or 0 when it is empty.
- `Int AuxiliaryVariableSetFromArray(String asName, Int aiArray, Form akOwner = None)`  
  Replaces the variable with the array's values; returns their count.
- `Int AuxiliaryVariableGetAll(Int aiType, Form akOwner = None)`  
  StringMap name -\> array of values. aiType: 0 private, 1 private temporary, 2 public, 3 public temporary.
- `Int AuxiliaryVariableErase(String asName, Int aiIndex = -1, Form akOwner = None)`  
  aiIndex \>= 0 erases one value and returns the remaining size (-1 if absent); -1 erases the variable.
- `AuxiliaryVariableEraseAll(Int aiType, Form akOwner = None)`

## Ref-map arrays

One value per key form, per array name (same name rules). akKey None fails.

- `Int RefMapArrayGetSize(String asName)`
- `Int RefMapArrayGetType(String asName, Form akKey = None)`
- `Float RefMapArrayGetFloat(String asName, Form akKey = None)`
- `Form RefMapArrayGetRef(String asName, Form akKey = None)`
- `String RefMapArrayGetString(String asName, Form akKey = None)`
- `Int RefMapArrayGetValue(String asName, Form akKey = None)`  
  One-element array holding the value, or 0.
- `RefMapArraySetFloat(String asName, Float afValue, Form akKey = None)`
- `RefMapArraySetRef(String asName, Form akValue, Form akKey = None)`
- `RefMapArraySetString(String asName, String asValue, Form akKey = None)`
- `RefMapArraySetValue(String asName, Int aiArray, Form akKey = None)`  
  Stores the only element of a one-element array.
- `Int RefMapArrayErase(String asName, Form akKey = None)`
- `RefMapArrayDestroy(String asName)`
- `Int RefMapArrayValidate(String asName)`  
  Drops keys whose form no longer exists; returns the remaining size.
- `Int RefMapArrayGetKeys(String asName)`
- `Int RefMapArrayGetAll(Int aiType)`  
  StringMap name -\> array of key forms.
- `Int RefMapArrayGetFirst(String asName)`  
  \[key, value\] of the first entry (in FormID order), or 0.
- `Int RefMapArrayGetNext(String asName)`  
  \[key, value\] of the entry after the last one GetFirst/GetNext returned for this name, or 0 at the end.

## Keywords

JIP's string tags on base forms (session only; scripts assign them at load). Not FO4 keywords.

- `AssignKeyword(Form akForm, String asKeyword)`  
  A FormList tags every form in it; a reference tags its base form.
- `Bool HasKeyword(Form akForm, String asKeyword)`
- `Int GetKeywordForms(String asKeyword)`

## Files

INI files are Data\config\<asFile\> with the extension forced to .ini; JIP's default file (the calling script's plugin name) does not exist here, so pass the file. Other paths: FileExists and the folder lists under Data\, Read/WriteStringToFile under the game folder. Absolute paths and ".." are refused.

- `Float GetINIFloat(String asSectionKey, String asFile = "")`  
  asSectionKey is "Section:Key" (or Section/Key).
- `String GetINIString(String asSectionKey, String asFile = "")`
- `Bool SetINIFloat(String asSectionKey, Float afValue, String asFile = "")`
- `Bool SetINIString(String asSectionKey, String asValue, String asFile = "")`
- `Bool RemoveINIKey(String asSectionKey, String asFile = "")`
- `Bool RemoveINISection(String asSection, String asFile = "")`
- `Int GetINISection(String asSection, String asFile = "", Bool abNumeric = False)`  
  StringMap key -\> value (numbers when abNumeric).
- `Bool SetINISection(String asSection, Int aiStringMap, String asFile = "")`
- `Int GetINISectionNames(String asFile = "")`
- `Bool FileExists(String asPath, Bool abFolder = False)`
- `Int GetFilesInFolder(String asFolder, String asFilter = "*")`
- `Int GetFoldersInFolder(String asFolder, String asFilter = "*")`
- `Int GetLoadedTypeArray(Int aiFormType, Int aiModIndex = -1)`  
  JIP GetLoadedTypeArray: array of every loaded form of FNV form type aiFormType (Fusion:NVSE.GetType codes), of the plugin with load index aiModIndex (-1: any); 0 forms when Fallout 4 has no such type.
- `String ReadStringFromFile(String asPath, Int aiStartLine = 0, Int aiLineCount = -1)`  
  At most 16 KB, as JIP.
- `Bool WriteStringToFile(String asPath, Bool abAppend, String asText)`
- `String GetTimeStamp()`  
  Local time as "HH-MM-SS".

## Strings

- `Bool sv_RegexMatch(String asText, String asPattern)`  
  ECMAScript regex over the whole text; an invalid pattern matches nothing.
- `Int sv_RegexSearch(String asText, String asPattern)`  
  Array of every match.
- `String sv_RegexReplace(String asText, String asReplacementAndPattern)`  
  JIP's single argument "replacement|pattern"; returns the new string ("" on an invalid pattern).

## Forms, references, actors

- `String RefToString(Form akForm, Bool abSelf = False)`  
  "Plugin.esp:XXXXXX" (":XXXXXX" for a created form). A reference argument gives its base form, as JIP; abSelf = True for ref.RefToString without an argument (the reference itself).
- `Form StringToRef(String asText)`  
  "Plugin.esp:XXXXXX", ":XXXXXX", an editor ID, or a hex FormID.
- `Form GetFormFromMod(String asPlugin, String asHexID)`  
  Plugin-local hex ID, as JIP.
- `Int ListToArray(FormList akList)`
- `Int GetActorsByProcessingLevel(Int aiLevel)`  
  0 high, 1 middle-high, 2 middle-low, 3 low; 0 when none.
- `Bool GetIsRagdolled(Actor akSelf)`  
  True while the actor is knocked down, ragdolled or getting up.
- `Float GetDistance2D(ObjectReference akSelf, ObjectReference akRef)`  
  Horizontal distance; the largest float when the two are not in the same cell or worldspace.

## NIF blocks of a reference's loaded 3D

AsBlock "" is the root; "Parent\Block" finds Block under an ancestor named Parent (any depth). aiPCModel picks the player's model: 1 = third person, 2 = first person, 0 = the current view; other references have one model. An FNV skeleton bone name ("Bip01 L Forearm") that is not found resolves to its FO4 bone. Every successful edit is kept per reference (InsertNode/AttachModel: per reference or base form) for the session and applied again whenever the 3D or equipment reloads (FO4 reloads 3D where FNV does not). Like JIP's, edits are not saved: the mods apply them again after a load. Equipped armor and weapon blocks are found by name: they are part of the actor's 3D. Rotations are Euler degrees X, Y, Z. FNV and FO4 share only NiAVObject flag bit 0 (hidden); other bits are raw.

- `Int GetNifBlockTranslation(ObjectReference akSelf, String asBlock, Bool abWorld = False, Int aiPCModel = 0)`  
  Array \[x, y, z\], or 0 when the block is not loaded.
- `SetNifBlockTranslation(ObjectReference akSelf, String asBlock, Float afX, Float afY, Float afZ, Int aiPCModel = 0, Int aiTransform = 0)`  
  aiTransform 0 sets, 1 adds, 2 adds along the block's world rotation.
- `Int GetNifBlockRotation(ObjectReference akSelf, String asBlock, Int aiMode = 0, Int aiPCModel = 0)`  
  aiMode bit 0 = world rotation, bit 1 = inverse.
- `SetNifBlockRotation(ObjectReference akSelf, String asBlock, Float afX, Float afY, Float afZ, Int aiTransform = 0, Int aiPCModel = 0)`  
  aiTransform 0 sets, 1 rotates by, 2/3 sets the inverse; JIP's 4 (world-relative) and 5 (look-at) do nothing.
- `Float GetNifBlockScale(ObjectReference akSelf, String asBlock, Int aiPCModel = 0)`
- `SetNifBlockScale(ObjectReference akSelf, String asBlock, Float afScale, Int aiPCModel = 0)`
- `Bool GetNifBlockFlag(ObjectReference akSelf, String asBlock, Int aiFlag, Int aiPCModel = 0)`
- `SetNifBlockFlag(ObjectReference akSelf, String asBlock, Int aiFlag, Bool abSet, Int aiPCModel = 0)`
- `Int GetChildBlocks(ObjectReference akSelf, String asParent = "", Int aiPCModel = 0)`  
  Array of the names of every block under asParent (depth first), or 0 when it is not loaded.
- `Int GetNifBlockParentNodes(ObjectReference akSelf, String asBlock, Int aiPCModel = 0)`  
  Array of the block's ancestor names, its parent first and the root last, or 0.
- `Bool ModelHasBlock(Form akForm, String asBlock)`  
  A loaded reference: its 3D (both of the player's models); otherwise its base form's model file (an armor's addon models).
- `Bool RenameNifBlock(ObjectReference akSelf, String asBlock, String asNewName, Int aiPCModel = 0)`
- `Bool RemoveNifBlock(ObjectReference akSelf, String asBlock, Int aiPCModel = 0)`  
  Detaches the block and everything under it.
- `Bool InsertNode(Form akForm, Int aiMode, String asTargetAndName)`  
  "Target|NewNode" adds a NiNode under Target; "Target|^NewNode" inserts it as Target's parent. aiMode 0/1 removes/adds at the next 3D load, 2/3 also now (a reference only). A base form applies to every reference of it.
- `Bool AttachModel(Form akForm, Int aiMode, String asTargetAndFile)`  
  "Target|path.nif" or "Target|\*Suffix\*path.nif" (path under Meshes; the suffix, at most 15 characters, is appended to every attached block's name) attaches a copy of the model under Target. aiMode as InsertNode. Skinned shapes are bound to the reference's skeleton by bone name and sit under its root, as equipped armor does.
- `ReloadEquippedModels(Actor akActor, Int aiUnused = 0)`  
  Reloads the actor's equipment 3D (Actor.QueueUpdate(True)); JIP's int argument is ignored.

## Gamepad

The first connected XInput pad and actor commands. Character velocity is in FNV's physics unit: 10 = 1 m/s. Axis arguments are "X", "Y" or "Z".

- `Float GetLeftStickX()`  
  -1..1 after a dead zone.
- `Float GetLeftStickY()`  
  -1..1 after a dead zone.
- `Float GetLeftTrigger()`  
  0..1.
- `Float GetRightTrigger()`  
  0..1.
- `Int GetPressedButtons()`  
  XInput button bit mask (A 0x1000, B 0x2000, X 0x4000, Y 0x8000, ...).
- `StopIdle(Actor akSelf)`
- `Int GetDetectingActors(Actor akSelf)`  
  Array of the loaded actors that currently see or hear akSelf, or 0 when none do.
- `Int GetAllItems(ObjectReference akSelf, Int aiType = -1, Int aiFlags1 = 0, Int aiFlags2 = 0, Int aiFlags3 = 0, FormList akFilter = None)`  
  Array of the base forms akSelf holds (one per item, not per stack); akFilter keeps only its forms. The type and flag arguments are accepted and ignored.
- `CrippleLimb(Actor akSelf, Int aiLimb, ObjectReference akAttacker = None)`  
  Cripples a limb (0 head, 1 torso, 2 left arm, 3 right arm, 4 left leg, 5 right leg, 6 brain): its condition actor value drops to 0. JIP's attacker argument is ignored.
- `ForceActorDetectionValue(Actor akSelf, Int aiValue = 0, Int aiUnused = 0)`  
  Sets the engine's detection modifier on akSelf (0 clears it, -100 hides it from detection); JIP's second argument is ignored.
- `Float GetHitHealthDamage(Actor akSelf)`  
  Health damage of the last hit akSelf took, or 0.
- `SetVATSTargetable(Actor akSelf, Int aiTargetable)`  
  0 makes VATS skip akSelf as a target, nonzero restores it; hooks the VATS target check on first use.
- `SetCombatDisabled(Actor akSelf, Int aiDisabled, Actor akTarget = None)`  
  Bars akSelf from starting combat (with akTarget only, when given).
- `Bool IsInWater(Actor akSelf)`
- `Float GetWaterImmersionPerc(Actor akSelf)`  
  0..1: how much of akSelf's bound height is below the water surface.
- `Float GetActorVelocity(Actor akSelf, String asAxis = "")`  
  Character-controller velocity along the axis, or its speed without one.
- `SetActorVelocity(Actor akSelf, String asAxis, Float afValue)`
- `PushActorNoRagdoll(Actor akSelf, Float afForce, Float afHeading, ObjectReference akSource = None, Int aiFlag = 0)`  
  Adds a horizontal velocity impulse of afForce along the compass heading afHeading (degrees, 0 = +Y, clockwise); akSource and aiFlag are ignored.
- `Float GetActorTiltAngle(Actor akSelf, String asAxis)`  
  Degrees: X = pitch, Y = roll, Z = heading.
- `SetActorTiltAngle(Actor akSelf, String asAxis, Float afDegrees)`  
  X = pitch, Y = roll; Z does nothing.
- `ResetFallTime(Actor akSelf)`
- `ReloadCharController(Actor akSelf)`  
  Refreshes the character controller's simulation settings and re-seats it at the actor's position.
- `Int TogglePipBoyLight(Int aiState = -1)`  
  aiState 1 turns the Pip-Boy light on, 0 off; -1 only reads. Returns the resulting state.
- `ToggleItemUnique(Form akItem, Int aiUnique)`  
  Flags (nonzero) or unflags a base form as unique for this session; Fallout 4 has no use for the flag yet.
- `FaceObject(Actor akSelf, ObjectReference akTarget)`  
  Turns akSelf to face akTarget.
- `Turn(Actor akSelf, Float afDegrees)`  
  Rotates akSelf about Z by afDegrees.

## Utility

- `Float GetMinOf(Float af1, Float af2, Float af3 = 340282346638528859811704183484516925440.0, Float af4 = 340282346638528859811704183484516925440.0, Float af5 = 340282346638528859811704183484516925440.0)`
- `Float GetMaxOf(Float af1, Float af2, Float af3 = -340282346638528859811704183484516925440.0, Float af4 = -340282346638528859811704183484516925440.0, Float af5 = -340282346638528859811704183484516925440.0)`
- `Int GetRandomInRange(Int aiMin, Int aiMax)`  
  Random integer from aiMin up to but not including aiMax.
- `MessageExAlt(Float afSeconds, String asText)`  
  Corner notification; Fallout 4 notifications have a fixed display time, so afSeconds is ignored.

## World, references, projectiles and quests

- `Int GetObjectiveTargetAlias(Quest akQuest, Int aiObjective, Int aiIndex)`  
  The alias ID of the aiIndex-th target of objective aiObjective (Fallout 4 objective targets are aliases), or -1.
- `Bool MarkQuestFailed(Quest akQuest)`  
  Sets the quest's Failed flag, which Fusion:JohnnyGuitar.GetQuestFailed reads.
- `Bool SetObjectiveNthTarget(Quest akQuest, Int aiObjective, Int aiIndex, ObjectReference akTarget)`  
  JIP SetObjectiveNthTarget: the aiIndex-th target of the objective points at akTarget (None clears it). Fallout 4 objective targets are aliases, so this fills the target's reference alias. False when the quest has no such target.
- `Bool FailQuest(Quest akQuest)`  
  JIP FailQuest: sets the quest's Failed flag and fails its objectives.
- `Bool SetReferenceFlag(ObjectReference akRef, Int aiFlag, Int aiValue)`  
  JIP SetReferenceFlag (SetRefFlag): sets or clears the bits of aiFlag in the reference's form flags. Both games keep the form flags in one 32-bit word; a bit means what FNV's did only where Fallout 4 agrees (0x400 persistent, 0x800 initially disabled).
- `Bool SetRefName(ObjectReference akRef, String asName = "")`  
  JIP SetRefName: gives the reference its own display name (empty restores the base name). False when the reference has no extra data list yet.
- `Int GetEnableChildren(ObjectReference akRef)`  
  JIP GetEnableChildren: array of the loaded references whose enable-state parent is akRef, or 0.
- `Bool MoveToCell(ObjectReference akRef, Form akCellOrWorld, Float afX, Float afY, Float afZ)`  
  JIP MoveToCell: moves akRef into the interior cell or worldspace at the position. Goes through Fusion:Geck.SpaceAnchor.
- `ObjectReference PlaceAtCell(Form akBase, Int aiCount, Form akCellOrWorld, Float afX, Float afY, Float afZ)`  
  JIP PlaceAtCell: places aiCount of akBase in the interior cell or worldspace at the position; the last reference placed, or None.
- `Bool ToggleObjectCollision(ObjectReference akRef, Int aiState)`  
  JIP ToggleObjectCollision (TOC): collision on (1) or off (0) for the reference's loaded 3D and everything under it.
- `Float GetObjectVelocity(ObjectReference akRef, String asAxis = "")`  
  JIP GetObjectVelocity: the speed of the reference's body, or its "X", "Y" or "Z" component.
- `Bool SynchronizePosition(ObjectReference akSubject = None, ObjectReference akTarget = None, Int aiFlags = 0, Float afOffset = 0.0, String asNode = "")`  
  JIP SynchronizePosition (SyncPos): every frame akSubject (the player when None) is put at akTarget's NIF node asNode (its origin when empty) plus afOffset up; no target stops it. aiFlags is not used.
- `Float[] GetRayCastPos(ObjectReference akRef, Float afRotZ = 0.0, Int aiLayer = 6, String asNode = "", Float afMaxRange = 0.0)`  
  JIP GetRayCastPos: x, y, z where a ray from the reference (or its NIF node asNode) along its forward axis, turned afRotZ degrees about Z, first hits geometry (afMaxRange 0: 50000), or empty. JIP writes the position into three script variables and returns whether it hit; aiLayer is an FNV collision layer.
- `Int GetRayCastMaterial(ObjectReference akRef, Int aiLayer = 6, String asNode = "")`  
  JIP GetRayCastMaterial: 1 when the ray (see GetRayCastPos) hits something, else 0; Fallout 4 materials are forms, not FNV's small ids.
- `Int GetReticlePos(Int aiLayer = 0, Float afMaxRange = 0.0)`  
  JIP GetReticlePos: array of x, y, z where the crosshair ray first hits (afMaxRange 0: 50000), or 0.
- `Float GetReticleRange(Int aiLayer = 0, Float afMaxRange = 0.0, Int aiFlags = 0)`  
  JIP GetReticleRange: the distance from the camera to where the crosshair ray hits, or -1. aiFlags is not used.
- `Float GetTerrainHeight(Float afX, Float afY)`  
  JIP GetTerrainHeight: the height of the ground at x, y in the player's loaded cells, 0 where none is loaded.
- `ObjectReference GetProjectileRefSource(ObjectReference akProjectile)`  
  JIP GetProjectileRefSource: the reference that fired the projectile.
- `Bool SetProjectileRefSource(ObjectReference akProjectile, ObjectReference akSource = None)`
- `Form GetProjectileRefWeapon(ObjectReference akProjectile)`  
  JIP GetProjectileRefWeapon: the weapon the projectile was fired from.
- `Bool SetProjectileRefWeapon(ObjectReference akProjectile, Form akWeapon)`  
  The weapon's own modifications are not carried over: the projectile keeps the base weapon.
- `ObjectReference GetProjectileRefImpactRef(ObjectReference akProjectile)`  
  JIP GetProjectileRefImpactRef: what the projectile's first impact hit.
- `Bool SetDetonationTimer(ObjectReference akProjectile, Float afSeconds)`  
  JIP SetDetonationTimer: seconds until the projectile explodes; 0 or less explodes it at once. Fallout 4 reads 0 as no timer, so the timer is set to a millisecond.
- `Int GetPCDetectionState()`  
  JIP GetPCDetectionState: 0 hidden, 1 caution, 2 detected, 3 danger. Danger is the player in combat; otherwise the highest detection level against the player, detected when an actor with line of sight has any, caution when not.
- `Bool SetGameDifficulty(Int aiDifficulty)`  
  JIP SetGameDifficulty: 0 very easy to 4 very hard, Fallout 4's own levels.
- `Float GetGlobalTimeMultiplier()`  
  JIP GetGlobalTimeMultiplier (GGTM): the engine's current time multiplier.
- `Bool SetContainerRespawns(Int aiState, Form akContainer = None)`  
  JIP SetContainerRespawns: the container's Respawns flag. akContainer is the CONT or a reference to one; the flag belongs to the base, so every reference to it follows.
- `Int GetNoteRead(Form akNote)`  
  JIP GetNoteRead: 1 when the holotape or note has been read.
- `Int GetDebugModeState(Int aiMode)`  
  JIP GetDebugModeState: mode 0 is god mode; the other FNV debug toggles read 0.
- `Bool RefHasMapMarker(ObjectReference akRef)`  
  JIP RefHasMapMarker: true when the reference carries a map marker.
- `Bool SetMapMarkerName(ObjectReference akRef, String asName)`  
  JIP SetMapMarkerName: the marker's own name replaces its location name.
- `Int GetPCMovedCell()`  
  JIP GetPCMovedCell: 1 when the player is in a different cell than at the previous call (the first call reads 0).
- `Int GetHasContact(ObjectReference akSelf, Form akTarget)`  
  JIP GetHasContact: 1 when the actor's character controller touches akTarget (a reference, or a form list of references). Actors only: Fallout 4 keeps no contact list on a plain rigid body.
- `Int GetContactRefs(ObjectReference akSelf)`  
  JIP GetContactRefs: array of the references the actor's character controller touches (the ground included), or 0. Actors only.
- `Int IsAnimPlayingEx(ObjectReference akSelf, Int aiCategory, Int aiSubType = 0, Int aiFlags = 0, Int aiPOV = 0)`  
  JIP IsAnimPlayingEx: category 2 (movement) only, read from the actor's state since Fallout 4 has no FNV animation groups: sub type 1 forward, 2 back, 3 left, 4 right (dominant direction of the horizontal velocity against the heading), 5 jump (in the air); flag 1 running or sprinting. Dodge (flag 2), turn (flag 4) and the other categories read 0; aiPOV is not needed.
- `Int ToggleCameraCollision(Int aiEnable = -1)`  
  JIP ToggleCameraCollision: 0 lets the third-person camera pass through geometry, 1 restores it, -1 only reads. Returns the state before the call. Not saved, as in JIP.
- `Int ToggleNoMovementCombat(Int aiEnable = -1)`  
  JIP ToggleNoMovementCombat: JIP makes FNV's "player movement disabled" test read false for combat; Fallout 4 combat never reads the player's movement controls, so only the state is kept. Returns the state before the call; -1 only reads.
- `Bool SetPackageFlag(Form akPackage, Int aiFlag, Int aiValue)`  
  JIP SetPackageFlag: sets or clears FNV package flag bit aiFlag on the package. Bits that mean the same in Fallout 4 are set as is; the rest (26 Continue During Combat among them) have no Fallout 4 flag and fail.
- `Int GetPCFastTravelled(Form akCaller)`  
  JIP GetPCFastTravelled: 1 once after each player fast travel since akCaller (the calling quest or reference) last asked. A caller's first call registers it and reads 0; loading a game forgets every caller.

New Vegas systems in Fallout 4 (FNV-gap commands). Values Fallout 4 draws elsewhere (load screens, map markers, NPC karma) are kept in Fusion:Store mod "FNVFormData" (owner = the form, saved in the co-save) and exported to the mods that draw them.

- `Bool SetLoadScreenTexture(Form akLoadScreen, String asTexture)`  
  The texture (a path under Data\Textures, as FNV's) shown for this load screen. For a load screen without a model: Fusion HUD draws the texture as the backdrop (FusionPapyrus\_GetLoadScreenTexture).
- `Bool ToggleHardcoreTracking(Int aiEnable)`  
  FNV Hardcore is Fallout 4's Survival: 0 stops the hunger, thirst and sleep needs (Survival's HC\_Rule\_SustenanceEffects and HC\_Rule\_SleepEffects off), 1 turns them back on as they were. Saved, like JIP's flag.
- `Bool SetMapMarkerRep(ObjectReference akMarker, Form akReputation)`  
  The reputation the map shows for this marker (its ActorValue); read by the map (FusionPapyrus\_GetMapMarkerReputation).
- `Bool SetBaseKarma(Int aiKarma, ActorBase akBase = None)`  
  The NPC's FNV karma (-1000 very evil .. 1000 very good), which decides the karma for killing it (B21\_KarmaReputation reads FusionPapyrus\_GetBaseKarma).
- `Int SaveHotkeys()`  
  The player's favorites (Fallout 4's 12 quickkeys stand for FNV's 8 hotkeys): an Array of 12 \[item, health, 0\] entries (0 for an empty slot). Also kept for RestoreHotkeys() without an array.
- `Bool RestoreHotkeys(Int aiArray = 0)`  
  Favorites back as SaveHotkeys returned them (aiArray), or as the last SaveHotkeys left them (0).
- `Bool ToggleCreatureModel(String asModel, Int aiEnable, ActorBase akBase = None)`  
  Adds (1) or removes (0) a body part (an FNV NIFZ model, by file name) of the creature: each part is an armor addon of the creature's skin, so the addon goes on or off the skin and loaded creatures redraw.
- `Bool CreatureHasModel(String asModel, ActorBase akBase = None)`  
  Whether the creature currently has the body part (FNV NIFZ model, by file name).
- `Bool ToggleVanityWheel(Int aiEnable = -1)`  
  0 disables the mouse-wheel third-person zoom (Fallout 4's POV-switch user event), 1 enables it; returns whether it was enabled. -1 only reads.
- `Bool ToggleTeammateKillable(Actor akActor, Int aiSet = -1)`  
  1 lets the teammate die (its essential and protected flags off), 0 restores them; returns the previous state. -1 only reads.
- `Int ToggleNoGunWobble(Actor akActor, Int aiEnable = -1)`  
  1 makes the actor fire straight along its aim (no random fire cone), 0 restores the cone; returns the previous state. -1 only reads. Like JIP, the flag lives in the loaded game only: a loaded save starts without it.
- `Bool SetScriptDisabled(String asScript, Bool abDisable)`  
  Disables every instance of the script: its objects are unbound, so no event reaches them; False binds them again.
- `Int GetOptionalPatch(String asPatch)`  
  JIP LN's optional engine patches are New Vegas fixes; Fallout 4 needs none, so this reports what SetOptionalPatch last set.
- `SetOptionalPatch(String asPatch, Int aiEnable)`
- `Int GetSelfModIndex(String asPlugin = "")`  
  Load-order index of the calling script's plugin; Papyrus scripts are not tied to a plugin, so pass the plugin's name.
- `DisableNavMeshAlt(Form akNavMesh)`  
  Keeps actors off the navmesh: Fusion:Geck.DisableNavMesh (its portal edges cut, redone on cell loads, saved).
- `EnableNavMeshAlt(Form akNavMesh)`

Render, sound, weather, light and image space. Runtime only, as in JIP: nothing is saved. FNV trait numbers are mapped to Fallout 4 fields.

- `SetSoundTraitNumeric(Sound akSound, Int aiTrait, Float afValue)`  
  2 frequency % (-100..100) and 3 static attenuation dB set the standard descriptor and every playing instance; 12 priority. 0/1 attenuation distances, 4/5 hours, 6-11 curve/reverb: Fallout 4 takes them from shared output models and conditions, not changed.
- `Bool IsSoundPlaying(Sound akSound, ObjectReference akRef = None)`  
  Whether an instance of the sound is playing, on akRef's 3D when given. Instances are tracked from FusionPapyrus load on (every Sound.Play).
- `String GetSoundSourceFile(Sound akSound)`  
  The first sound file. Fallout 4 keeps files as hashed resource IDs: a path set by SetSoundSourceFile comes back as given, any other as a "#res:" token that SetSoundSourceFile accepts.
- `SetSoundSourceFile(Sound akSound, String asPath)`  
  Replaces the sound's files with one. An FNV path (relative to Data\Sound) resolves to the file under Data\Sound\fnv\.
- `Int GetGameVolume(Int aiIndex)`  
  Volume 0-100 of 0 master, 1 footsteps (AudioCategoryFSTplayer), 2 voice, 3 effects, 4 music, 5 radio: the Fallout 4 sound category's volume.
- `SetGameVolume(Int aiIndex, Int aiLevel = -1)`  
  Sets a GetGameVolume slot 0-100; a negative level restores the volume it had before the first change.
- `SetMusicState(Int aiState)`  
  The current music: 0 finishes it (the next queued music plays), 1 pauses, 2 resumes.
- `Sound GetWeaponSound(Weapon akWeapon, Int aiSlot)`  
  0/1 shoot 3D/distant -\> attack, 2 shoot 2D, 3 shoot 3D looping, 4 no ammo / swing -\> attack fail, 6 idle, 7 equip, 8 unequip, 12 pickup, 13 putdown; 5 block and 9-11 mod sounds have no Fallout 4 field (None).
- `SetGrassTraitNumeric(Form akGrass, Int aiTrait, Float afValue)`  
  0 density, 1/2 min/max slope, 3 units from water, 4 water type, 5 position, 6 height, 7 color range, 8 wave period, 9 flags: Fallout 4's GRAS data has the same fields. Loaded grass takes it when it reloads.
- `SetLightTraitNumeric(Light akLight, Int aiTrait, Float afValue)`  
  0 radius, 1-3 red/green/blue, 4 falloff exponent, 5 FOV, 6 fade. Lights AttachLight made from the form are rebuilt at once; placed lights take it when they load.
- `Bool AttachLight(ObjectReference akSelf, String asNode, Light akLight, Float afX = 0.0, Float afY = 0.0, Float afZ = 0.0)`  
  Lights akLight at the named node of the reference's loaded 3D, offset in the node's space. Gone when the 3D unloads.
- `RemoveLight(ObjectReference akSelf, String asNode)`  
  Removes one light AttachLight put on the node.
- `SetMoonTexture(Int aiIndex, String asPath)`  
  Masser's texture for phase 0 full, 1-3 waning, 4 new, 5-7 waxing (Fallout 4 uses the same eight). FNV paths resolve under Data\Textures\fnv\.
- `SetWeatherTransitionTimeOverride(Int aiSeconds = 0)`  
  Every weather transition takes aiSeconds of real time (fWeatherTransMin/Max at the current timescale); 0 restores them.
- `Float GetWeatherTraitNumeric(Weather akWeather, Int aiTrait)`  
  0-3 cloud layer X speed, 4 wind speed, 5 transition delta, 6-12 sun glare/damage, precipitation and thunder fades, thunder frequency, 13 classification (1/2/4/8), 14 lightning color RRRGGGBBB, 15-20 fog near/far/power.
- `SetWindDirection(Float afDegrees)`  
  Sets the sky's wind direction until the weather's own direction changes.
- `TriggerLightningFX()`  
  A full lightning flash, when the current weather is rainy.
- `RefreshCurrentClimate()`  
  Reloads the night sky, sun and moons from the current climate on the next sky update.
- `Float GetImageSpaceModTrait(ImageSpaceModifier akModifier, Int aiTrait)`  
  0 duration, 1/2 radial blur center, 45 blur, 46 double vision, 55-63 radial blur strength/ramp up/start, DoF strength/distance/range, radial blur ramp down/down start, motion blur, 64-67 flags. A keyframed value reads as its peak. FNV's HDR/cinematic pairs (3-44) and colors (47-54) are not mapped (0).
- `SetImageSpaceModTrait(ImageSpaceModifier akModifier, Int aiTrait, Float afValue)`  
  Same traits; a keyframed value is scaled to the new peak, so a value read with GetImageSpaceModTrait restores it.
- `SetMaterialPropertyValue(ObjectReference akSelf, String asBlock, Int aiTrait, Float afValue)`  
  On the named shape ("\*" = all): 0-2 specular RGB, 3-5 emissive RGB, 6 glossiness (smoothness = value / 100), 7 alpha, 8 emissive multiplier. Specular and glossiness give the shape its own material copy.
- `Bool ToggleHitEffects(Int aiEnable = -1)`  
  0 turns off the player's get-hit image space, 1 turns it on; returns whether it is on. The explosion-in-face image space and screen shake JIP also gates are not covered.
- `UpdatePlayer3D()`  
  Rebuilds the player's 3D.
- `SetNthEffectTraitNumeric(Form akMagicItem, Int aiIndex, Int aiTrait, Float afValue)`  
  Effect aiIndex of a spell, enchantment or potion: 0 magnitude, 1 area, 2 duration (3 range is read-only, as in JIP). Active effects keep the values they started with.

UI: FNV menu tiles through Fusion HUD's FNV menu bridge (Fusion:NVSE.SetUIFloat). Without Fusion HUD these return False and show nothing.

- `Bool IsComponentLoaded(String asPath)`  
  True when the tile path ("HUDMainMenu\TFSSTimer") is loaded.
- `Bool InjectUIXML(String asMenu, String asFile)`  
  Adds an XML file's tiles to a menu (Data-relative path, "data\" prefix allowed). HUDMainMenu tiles draw over the HUD.
- `Bool SetFontFile(Int aiFont, String asFile)`  
  Font aiFont draws at the size in the .fnt file's name (RobotoCondensed\_18.fnt -\> 18); FNV bitmap fonts are not loaded.
- `Bool ShowTextInputMenu(String asUdfScript, Float afWidth, Float afHeight, String asTitle = "")`  
  JIP's text-input menu (Data\NVSE\plugins\textinput\texteditmenu.xml). asUdfScript is the script to call; on OK its Call(String) runs with the text. Escape closes it without a call.
- `ShowLevelUpMenuEx(Int aiSkillPoints)`  
  Opens Fusion HUD's FNV level-up menu after granting aiSkillPoints skill points. Does nothing without a mod that provides FNV skills.
- `Bool ClickMenuTile(String asPath)`  
  Clicks a tile. FNV's vertical scroll bars (a tile including scrollbar\_vert.xml) move by their up/down arrows (scrollbar\_vert\_up / \_down) and page areas (scrollbar\_vert\_page\_up / \_down); other tiles have no click behavior.
- `Bool UnloadUIComponent(String asPath)`  
  Removes a tile ("ComputersMenu\Window\Post3") and its children.
- `Bool AddTileFromTemplate(String asArgs)`  
  JIP's "parent path|template name|new tile name": adds a copy of a \<template\> from the menu's injected XML under the parent tile, renamed when a name is given.
- `ObjectReference GetMenuTargetRef(Int aiMenuID)`  
  The reference an open menu works on: 1053 the barter vendor, 1008 the container; None otherwise.
- `RefreshItemsList()`  
  Rebuilds the open container or barter menu's item lists (after a script changed what either side holds).

More gamepad, sound and actor commands

- `Bool IsButtonPressed(Int aiButton)`  
  True while any button of the XInput mask aiButton (0x1000 A, 0x2000 B, 0x4000 X, 0x8000 Y, 0x100 LB, 0x200 RB, 0x10 Start, 0x20 Back, 1/2/4/8 d-pad) is held on the first connected pad.
- `Int StopSound(Sound akSound, ObjectReference akRef = None)`  
  Stops every playing instance of akSound (Sound.Play, PlaySound3D and engine plays alike); returns how many. akRef is not checked: Fallout 4 does not keep which reference a sound instance follows.
- `DismemberLimb(Actor akActor, Int aiLimb, Bool abExplode = False)`  
  FNV body part (0 torso, 1 head, 2 head 2, 3/4 left arm, 5/6 right arm, 7-9 left leg, 10-12 right leg, 13 brain) as Actor.Dismember on the same Fallout 4 body part; abExplode explodes it. Fallout 4 dismembers dead actors only.
- `Int GetLinkedChildren(ObjectReference akRef)`  
  array\_var of the references whose linked reference (any keyword) is akRef (ObjectReference.GetRefsLinkedToMe).
- `Int GetTeammates()`  
  array\_var of the loaded living actors that are the player's teammates.
- `Form GetEquippedEx(Actor akActor, FormList akList)`  
  The first form of akList akActor has equipped, or None.
- `Int GetEquippedItemsAsBitMask(Actor akActor)`  
  FNV biped-slot mask of what akActor has equipped: 4 upper body (Fallout 4 slot 33), 8 left hand (34), 16 right hand (35), 32 weapon. Head, hair and accessory bits stay 0.
- `PushActorAwayAlt(Actor akActor, Float afForce, Float afPosX = 0.0, Float afPosY = 0.0, Float afPosZ = 0.0, Int aiFlags = 0)`  
  Ragdolls akActor away from the point (afPosX, afPosY, afPosZ) relative to its position (a negative force pulls it toward the point), through ObjectReference.PushActorAway from a temporary marker there. aiFlags is not used.
- `ModLogPrint(Int aiIndent, String asText)`  
  Writes asText, indented by aiIndent tabs, to the user log ModLog (Logs/Script/User/ModLog.0.log); JIP writes one file per mod, Papyrus does not know the calling mod. Format the text with Fusion:NVSE.sv\_Construct.

## Reference map markers

Fusion HUD draws each reference in the set on the Pip-Boy world map at its live position (FusionPapyrus\_GetRefMapMarkers). The set is saved.

- `Bool AddRefMapMarker(ObjectReference akRef)`  
  Shows akRef on the Pip-Boy world map as a marker that follows it (Fusion HUD draws it). Saved, unlike JIP's.
- `Bool RemoveRefMapMarker(ObjectReference akRef)`  
  Removes akRef's marker added by AddRefMapMarker; False when it had none.

## Radio

A radio is an FO4 radio activator; a station is a talking activator whose receiver data (RADR) holds the channel its transmitter broadcasts on.

- `SetActivatorRadioStation(Form akStation, Form akActivator = None)`  
  Tunes radio activator akActivator (a base, or a reference for its base; pass the calling reference here) to talking activator akStation: its loaded references retune at once, later ones load tuned, and the edit is saved. Nothing happens when akActivator is not a radio or akStation holds no channel.
- `Form GetActivatorRadioStation(Form akActivator = None)`  
  The station (talking activator) radio activator akActivator is tuned to; None when it is not a radio or no station broadcasts on its channel.

## Armor models, effects, actors and forms

FNV mesh paths resolve to Meshes\fnv\<path\> first, then to the path as given. FNV record values Fallout 4 has no field for come from the catalog files Data\F4SE\Plugins\FusionPapyrus\FNVFormData\<plugin\>.json.

- `SetBipedModelPathAlt(Form akArmor, Int aiPath, String asPath)`  
  0/1 male/female biped model: the armor's own addon (the one covering most of its slots) and its \<stem\>\_1stPerson.nif first-person model when it has one; 2/3 male/female ground model. Actors wearing it rebuild their 3D. Saved (Fusion:Store FNVFormData) and redone after each load.
- `SetBipedModelList(Form akArmor, FormList akList)`  
  FNV's biped model list is the armor's extra addons: every addon but the armor's own becomes the list's addons (None: none). Saved and redone after each load.
- `Float GetSoundTraitNumeric(Sound akSound, Int aiTrait)`  
  2 frequency %, 3 static attenuation dB, 12 priority (as SetSoundTraitNumeric); 0/1 min/max attenuation distance = the output model's fade-out start/end in units. Other traits 0.
- `SetSoundFlag(Sound akSound, Int aiFlag, Int aiValue)`  
  FNV flag 4 loop / 9 envelope fast / 10 envelope slow set the looping type; 5 menu / 6 2D take SOMUIDefault (cleared: the sound's own output model). Other FNV flags (0-3, 7 360 LFE, 8, 11-13) have no per-sound Fallout 4 field (the output model, shared, decides them).
- `Float GetMaterialPropertyValue(ObjectReference akSelf, String asBlock, Int aiTrait)`  
  The value SetMaterialPropertyValue sets (same traits; glossiness = smoothness x 100) on the named shape, the first shape for "\*".
- `Float GetNthEffectTraitNumeric(Form akMagicItem, Int aiIndex, Int aiTrait)`  
  0 magnitude, 1 area, 2 duration, 3 range (0 self, 1 touch, 2 target, from the item's delivery).
- `Int GetNumEffects(Form akMagicItem)`
- `Form GetNthEffectBase(Form akMagicItem, Int aiIndex)`  
  The effect's base effect (MagicEffect).
- `SetObjectEffect(Form akItem, Form akEnchantment = None)`  
  The armor or weapon's object effect (enchantment); equipped items apply it when next equipped. Runtime only.
- `SetActorGravityMult(Actor akSelf, Float afMult)`  
  The character controller's gravity scale (1 = normal) until its controller is rebuilt.
- `Float GetFallTimeElapsed(Actor akSelf)`  
  Seconds akSelf has been falling (the character controller's fall time).
- `Bool IsIdlePlayingEx(Actor akSelf, Form akIdle)`  
  Whether akIdle is the idle akSelf is playing.
- `String GetIdleAnimPath(Form akIdle)`  
  The idle's animation file (Fallout 4 idles mostly play behavior events and have none: "").
- `RefreshAnimData(Actor akSelf)`  
  Rebuilds akSelf's animation graph state from its current equipment and stance.
- `Int GetActorProcessingLevel(Actor akSelf)`  
  0 high, 1 middle high, 2 middle low, 3 low; -1 without an AI process.
- `Int GetGroundMaterial(Actor akSelf)`  
  FNV material type of the surface akSelf stands on (0 stone, 1 cloth, 2 dirt, 3 glass, 4 grass, 5 metal, 6 organic, 7 skin, 8 water, 9 wood, 10-12 heavy stone/metal/wood, 13 chain, 14 snow, 16 hollow metal, 17 sheet metal, 18 sand, 19 broken concrete), from the Fallout 4 material type's name; -1 in the air.
- `Int GetCreatureType(Form akActor)`  
  FNV creature type (0 animal, 1 mutated animal, 2 mutated insect, 3 abomination, 4 super mutant, 5 feral ghoul, 6 robot, 7 giant), -1 for people: the catalog's CreatureType, else from the actor-type keywords of the base and its race.
- `String GetFormDescription(Form akForm)`  
  The form's description text (a set one when SetFormDescription changed it).
- `SetFormDescription(Form akForm, String asText)`  
  Every reader of the description (Message.Show included) gets asText until the game exits, as JIP: not saved.
- `SetDelayElapsed(Quest akQuest, Float afSeconds)`  
  afSeconds of the quest's script delay have passed: its timer 0 restarts with the rest of the delay (Fusion:Geck.GetQuestDelay, else the quest's own delay, else 5).
- `SetBaseForm(ObjectReference akSelf, Form akBase)`  
  Replaces the reference's base object and reloads its 3D (not actors). Saved and redone after each load.
- `SetNthPerkEntryValue1(Perk akPerk, Int aiIndex, Float afValue)`  
  Value 1 of entry aiIndex, when it is an entry point with one or two values.
- `SetArmorAudioTemplate(Form akArmor, Form akTemplate = None)`  
  FNV armor sounds play as Fallout 4 armor-addon footstep sets: the armor's addons take the template armor's footstep set (None: none).
- `SetPickupSound(Form akForm, Form akSound)`
- `SetPutdownSound(Form akForm, Form akSound)`
- `Int GetFormRefs(Form akBase, Int aiCellOnly = 0)`  
  Array of the references of akBase in memory (loaded cells and persistent references); aiCellOnly nonzero keeps those in the player's cell. 0 when none.
- `Int GetExplosionFlag(Form akExplosion, Int aiFlag)`  
  Flags 1-8 are the FNV/Fallout 4 EXPL flags (9/10 Fallout 4's own); 31 is the camera shake (1 = the explosion shakes the camera, the default).
- `SetExplosionFlag(Form akExplosion, Int aiFlag, Int aiValue)`  
  Same flags; flag 31 = 0 stops the explosion shaking the camera. Runtime only.
- `Bool ToggleBipedSlotVisibility(Int aiSlot, Int aiVisible = -1)`  
  aiVisible 0 hides what loaded actors wear in FNV biped slot aiSlot (the Fallout 4 slot that matches), 1 shows it; returns whether the slot is visible.
- `Int GetBaseItems(Form akContainer)`  
  Array of the items in the base container (NPC or container, or a reference's base); 0 when empty.
- `Int BaseGetItemCount(Form akItem, Form akContainer)`
- `BaseRemoveItem(Form akItem, Int aiCount, Form akContainer)`  
  Removes up to aiCount of the item from the base container. Runtime only, as JIP.
- `String GetWeaponModel(Form akWeapon, Int aiModFlags)`  
  The FNV world model for mod combination 0-7: SetWeaponModel's path, else the catalog's, else the weapon's model.
- `SetWeaponModel(Form akWeapon, Int aiModFlags, String asPath)`  
  Combination 0 sets the weapon's world model (a Fallout 4 weapon draws one model for every combination; others are kept for GetWeaponModel). Loaded references and wielders rebuild their 3D. Session only.

Event handlers: each runs the Global function Call() of the script asUdf; a UDF that reads its calling reference (this) receives it as its B21This parameter. aiAddRemove 1 adds, 0 removes. Session only, as in JIP.

- `Int SetOnCriticalHitEventHandler(String asUdf, Int aiAddRemove, Form akTarget = None, Form akAttacker = None, Form akWeapon = None)`  
  Critical hits: called on the target with (attacker, weapon); the filters keep hits on/by/with those forms.
- `Int SetOnDialogTopicEventHandler(String asUdf, Int aiAddRemove, Form akTopic = None)`  
  A line of akTopic (any topic when None) starts: called on the speaker with (topic).
- `Int SetOnQuestStageEventHandler(String asUdf, Int aiAddRemove, Form akQuest = None, Int aiStage = 0)`  
  A stage of akQuest (any quest when None) is set: called with (quest, stage); aiStage 0 keeps every stage.
- `Int SetOnFastTravelEventHandler(String asUdf, Int aiAddRemove)`  
  The player arrives from fast travel: called with (the destination map marker).
- `Int SetOnLocationDiscoverEventHandler(String asUdf, Int aiAddRemove)`  
  The player discovers a map marker: called with (the map marker reference).
- `Int SetOnNoteAddedEventHandler(String asUdf, Int aiAddRemove)`  
  The player gets a note (holotape): called with (the note).
- `Int SetOnProjectileImpactEventHandler(String asUdf, Int aiAddRemove, Form akProjectile = None)`  
  A projectile of akProjectile (any when None) impacts: called on the projectile reference.
- `Int SetGameMainLoopCallback(String asUdf, Int aiAddRemove, Int aiCallDelay = 1, Int aiModeFlag = 0)`  
  Calls asUdf every aiCallDelay frames while registered; aiModeFlag 0 in game mode only, 1 also in menus.
- `ObjectReference GetHitAttacker(ObjectReference akRef)`  
  The reference that last hit akRef (inside its OnHit: the current hit), None when nothing has.
- `Form GetHitWeapon(ObjectReference akRef)`  
  The weapon (or spell) of the last hit on akRef, None when nothing has.
- `Int SetOnMenuOpenEventHandler(String asUdf, Int aiAddRemove, Int aiMenuID = 0)`  
  JIP SetOnMenuOpenEventHandler: runs the UDF (argument: the menu code) when the Fallout 4 menu showing FNV menu aiMenuID opens (0: any). The Pip-Boy pages 1002, 1003 and 1023 are all PipboyMenu; codes with no Fallout 4 menu never fire.
- `Int SetOnMenuCloseEventHandler(String asUdf, Int aiAddRemove, Int aiMenuID = 0)`  
  JIP SetOnMenuCloseEventHandler: as SetOnMenuOpenEventHandler, when the menu closes.
- `Int SetOnControlDownEventHandler(String asUdf, Int aiAddRemove, Int aiControl)`  
  JIP SetOnControlDownEventHandler: runs the UDF (its control code argument) when the FNV control aiControl is pressed; the same handler as SetEventHandler "OnControlDown:\<control\>".
- `Int SetOnKeyDownEventHandler(String asUdf, Int aiAddRemove, Int aiKey)`  
  JIP SetOnKeyDownEventHandler: runs the UDF (its key code argument) when the keyboard key or mouse button aiKey (DirectInput codes; 256+ mouse, 264/265 wheel up/down) is pressed, menus open or not.
- `Int SetOnControlUpEventHandler(String asUdf, Int aiAddRemove, Int aiControl)`  
  JIP SetOnControlUpEventHandler: as SetOnControlDownEventHandler, when the FNV control aiControl is released; the same handler as SetEventHandler "OnControlUp:\<control\>".
- `Int SetOnCrippledLimbEventHandler(String asUdf, Int aiAddRemove, Form akActor = None)`  
  JIP SetOnCrippledLimbEventHandler: runs the UDF (calling reference: the actor; argument: the FNV limb 0 head .. 5 right leg, 6 brain) when a limb condition of akActor (an actor or a FormList of actors; None: the player) reaches 0.
- `Int SetOnPlayGroupEventHandler(String asUdf, Int aiAddRemove, Form akActor, String asGroup)`  
  JIP SetOnPlayGroupEventHandler: runs the UDF (calling reference: the actor) when akActor (an actor or a FormList of actors; None: any) starts FNV animation group asGroup. Equip, Unequip and the JumpStart / JumpLoop / JumpLand groups follow the Fallout 4 graph events weaponDraw, weaponSheathe, JumpUp, JumpFall and JumpDown; other groups return 0. The group argument reads 0.
- `Int SetOnAnimActionEventHandler(String asUdf, Int aiAddRemove, Form akActor, Int aiAction)`  
  JIP SetOnAnimActionEventHandler: runs the UDF (calling reference: the actor; argument: aiAction) when akActor (an actor or a FormList of actors; None: any) starts FNV anim action aiAction, read from the Fallout 4 graph events that mark it: 0 equip (weaponDraw), 1 unequip (weaponSheathe), 2 attack (weaponFire, weaponSwing), 3 attack eject (EjectShellCasing), 5 attack throw (throwStartSlave, mineThrowStartSlave), 7 block (blockWinStart), 9 reload (reloadStateEnter); 13 (special idle) when the game starts one. Other actions (4, 6, 8 recoil, 10 stagger, 11 dodge, 12, 14-17) raise no Fallout 4 graph event at their start and return 0.

## Leveled lists

- `LeveledListClear(Form akList)`  
  JIP LeveledListClear: removes every entry of the leveled item or actor list akList, its record entries and the script-added ones. Like JIP, the edit lasts until the game restarts.
- `Bool LeveledListClearBase(Form akList)`  
  Removes the record entries of a leveled item or actor list (Revert only drops script-added ones).
- `SetActorVoiceType(ActorBase akBase, VoiceType akVoice)`  
  JIP SetActorVoiceType with a base: the base's voice type, for every actor of it.
- `SetInteractionDisabled(Form akForm, Bool abDisabled)`  
  JIP SetInteractionDisabled with a form: a reference, or every reference of a base form, cannot be activated.
- `SetWorldspaceClimate(WorldSpace akWorld, Form akClimate)`  
  JIP SetWorldspaceClimate: the worldspace's climate (a CLMT), until the game quits.
- `SetWorldspaceImagespace(WorldSpace akWorld, Form akImageSpace)`  
  JIP SetWorldspaceImagespace: the worldspace's image space, until the game quits.

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Float GetLNVersion()`: returns `57.30`  
  The JIP LN version whose commands this script covers (57.30).
- `Float GetNVSEVersionFull()`: returns `6.49`  
  xNVSE version as major + minor/10 + beta/100: 6.49 for the 6.4.9 Fusion:NVSE covers.
- `MarkActivatorAshPile(Form akActivator)`: does nothing  
  JIP MarkActivatorAshPile: Fallout 4 has no ash-pile objects to mark; does nothing.
- `Int GetIsLAA()`: returns `2`  
  Fallout 4 is 64-bit: the whole address space, JIP's 2 (large-address aware with memory above 2 GB in use).
- `ResetClouds()`: does nothing  
  Fallout 4 keeps no accumulated cloud-layer translation (the sky shader scrolls clouds from the game timer), so there is nothing to reset.
