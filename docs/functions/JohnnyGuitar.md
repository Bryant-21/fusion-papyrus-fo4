# Fusion:JohnnyGuitar

JohnnyGuitar NVSE script functions for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas. Functions keep their JohnnyGuitar name, parameter order and return value, with the Fusion:NVSE rules:

- A reference-calling command (ref.Command) becomes a global taking the reference first.
- string\_var is a plain Papyrus String; array\_var is an Int handle into the Fusion:NVSE array store.
- Output script variables (RGBtoHSV h s v, GetPixelFromBMP r g b) become a returned array, in parameter order.
- File names are relative to the game folder (where Fallout4.exe is); drives, roots and ".." are refused. Functions marked Native need FusionPapyrus.dll; the rest are plain Papyrus over Fallout 4.

62 functions.

## Forms and files

- `Int GetAllGameRadios()`  
  Array of the radio references in the loaded cells (an activator with a radio receiver), or 0 when there are none. Radios in unloaded cells are not listed.
- `String GetEditorID(Form akForm)`  
  Editor ID of the form. Fallout 4 keeps editor IDs at run time only for some form types (quests, globals, keywords, ...); others return "".
- `Form EditorIDToFormID(String asEditorID)`  
  The form with that editor ID (same Fallout 4 limit as GetEditorID), else None.
- `Int GetFormOverrideIndex(Form akForm)`  
  Load-order index of the last plugin that overrides the form (0xFF when none).
- `String MD5File(String asPath)`  
  Lower-case MD5 hex digest of a file under the game folder, "" when it can't be read.
- `String SHA1File(String asPath)`  
  Lower-case SHA-1 hex digest of a file under the game folder, "" when it can't be read.
- `Int[] GetPixelFromBMP(String asPath, Int aiX, Int aiY)`  
  \[R, G, B\] of pixel (x, y) (y from the top) of an uncompressed 24-bit BMP under the game folder; empty on failure.
- `Int GetTextureWidth(String asPath, Bool abUseDataTextures = False)`  
  Width of a DDS texture (path with or without "textures\"). Loose files under Data only; 0 when not found.
- `Int GetTextureHeight(String asPath)`  
  Height of a DDS texture (loose files under Data), 0 when not found.
- `Int GetTextureFormat(String asPath)`  
  Last digit of the DDS FourCC (DXT1 = 1, DXT3 = 3, DXT5 = 5, DX10 = 0), 0 when not found.
- `Int GetTextureMipMapCount(String asPath)`  
  Mipmap count from the DDS header (loose files under Data), 0 when not found.

## Utility

- `Bool IsDLLLoaded(String asName, Bool abOutsideGameFolder = False)`  
  Whether asName.dll is loaded; unless abOutsideGameFolder, only a DLL inside the game folder counts.
- `Float GetTimePlayed(Int aiUnit = 0)`  
  Real time since the game started (since FusionPapyrus loaded): aiUnit 0 = milliseconds, 1 = seconds, 2 = minutes.
- `Float Clamp(Float afValue, Float afMin, Float afMax)`  
  afValue limited to afMin..afMax.
- `Float Remap(Float afValue, Float afMinA, Float afMaxA, Float afMinB, Float afMaxB)`  
  afValue mapped linearly from afMinA..afMaxA to afMinB..afMaxB.
- `Float Lerp(Float afStart, Float afEnd, Float afT)`  
  Linear interpolation: (1 - t) \* start + t \* end.
- `Float Sign(Float afValue)`  
  1, -1 or 0.
- `Float GetVector3DDistance(Float afX1, Float afY1, Float afZ1, Float afX2, Float afY2, Float afZ2)`  
  Distance between two points.
- `Int GetRGBColor(Int aiR, Int aiG, Int aiB)`  
  0xRRGGBB from three 0-255 components; 0 when one is out of range.
- `Float[] RGBtoHSV(Float afR, Float afG, Float afB)`  
  \[H 0-360, S 0-1, V 0-1\] from R, G, B 0-255 (the out variables of the original, in order).
- `Float[] HSVtoRGB(Float afH, Float afS, Float afV)`  
  \[R, G, B\] 0-255 (rounded) from H 0-360, S 0-1, V 0-1.

## array\_var (Fusion:NVSE array store)

- `Int ar_Shuffle(Int aiArray)`  
  A new Array with the elements of an Array in random order (empty for maps or a missing array).
- `Int ar_SortEditor(Int aiArray, Bool abReverse = False)`  
  A new Array of the array's forms sorted by editor ID; empty when any element is not a form.
- `Bool ar_IsFormInList(Int aiArray, FormList akList, Bool abFullMatch = False)`  
  Whether any form of the array is in akList; with abFullMatch, whether every element is a form in akList.

## Gameplay

- `Bool TogglePipBoy(Int aiMenu = 0)`  
  Opens the Pip-Boy, or closes it when open. The FNV start tab (aiMenu) is ignored.
- `Int GetLifeState(Actor akActor)`  
  Fallout 4 ACTOR\_LIFE\_STATE: 0 alive, 1 dying, 2 dead, 3 unconscious, 4 reanimate, 5 recycle, 6 restrained, 7 essential down, 8 bleedout; -1 for None. FNV numbers the first four the same.
- `Bool GetQuestFailed(Quest akQuest)`  
  Whether the quest is flagged failed.
- `WorldSpace GetPCRootWorldspace()`  
  Top parent of the player's current worldspace; None in interiors (JohnnyGuitar used the last exterior door's).
- `Bool GetPCInRootWorldspace(WorldSpace akWorld)`  
  Whether akWorld is GetPCRootWorldspace().
- `Float Get3DDistanceToNiNode(ObjectReference akRef, String asNode, Float afX, Float afY, Float afZ)`  
  World distance from the named node of akRef's loaded 3D to (x, y, z); 0 without 3D or node.
- `Float Get3DDistanceBetweenNiNodes(ObjectReference akRefA, ObjectReference akRefB, String asNodeA, String asNodeB)`  
  World distance between a node of akRefA's 3D and a node of akRefB's 3D; 0 when either is missing.

## Form data

- `ActorValue GetBaseEffectAV(MagicEffect akEffect)`  
  Primary actor value of the base effect (an ActorValue form; JohnnyGuitar returned the FNV code).
- `Int GetBaseEffectArchetype(MagicEffect akEffect)`  
  Archetype of the base effect in Fallout 4's numbering (ValueModifier = 0, Script = 1, ...; differs from FNV's), -1 for None.
- `Int GetActorEffectType(Spell akSpell)`  
  Spell type in Fallout 4's SPIT numbering (spell, disease, power, ..., ability; differs from FNV), -1 for None.
- `Int GetFactionFlags(Faction akFaction)`  
  Faction DATA flags in Fallout 4 bit layout (differs from FNV).
- `SetFactionFlags(Faction akFaction, Int aiFlags)`  
  Replaces the faction DATA flags (Fallout 4 bit layout).
- `Int GetFactionMembers(Faction akFaction, Int aiRank = -1)`  
  Array of the actor bases whose faction list holds akFaction (at aiRank when 0 or more).
- `Int GetNoteType(Holotape akNote)`  
  Fallout 4 holotape type: 0 voice, 1 scene, 2 program, 3 terminal; -1 for None. FNV numbered its note types differently.

## Terminals

- `Int GetTerminalMenuItemCount(Terminal akTerminal)`  
  Number of menu items.
- `String GetTerminalMenuItemText(Terminal akTerminal, Int aiTextType, Int aiIndex)`  
  Text of menu item aiIndex: aiTextType 1 = the item's text, 2 = its response text; "" otherwise.
- `Int GetTerminalMenuItemFlags(Terminal akTerminal, Int aiIndex)`  
  Fallout 4 menu item type: 0 back to top, 1 redraw, 2 submenu, 3 text, 4 image, 5 holotape.
- `Form GetTerminalMenuItemSubmenu(Terminal akTerminal, Int aiIndex)`  
  The terminal a submenu item opens, else None.
- `Form GetTerminalMenuItemNote(Terminal akTerminal, Int aiIndex)`  
  The holotape a holotape item gives, else None.

## New Vegas systems in Fallout 4

- `Bool IsCompassHostile(ObjectReference akRef)`  
  Whether the reference is a hostile the HUD compass shows: a living, loaded actor hostile to the player within Fallout 4's compass enemy range.
- `Int GetNearestCompassHostileDirection(Int aiSkipInvisible = 0)`  
  Sector of the nearest compass hostile around the player's heading: 0 ahead, 1 front-right, 2 right ... 7 front-left; -1 when none. Non-zero aiSkipInvisible skips actors with Invisibility (Stealth Boy).
- `Float[] GetCameraTranslation(Bool abLocal = False)`  
  \[X, Y, Z\] of the game camera (the out variables of the original, in order); abLocal: its local translation.
- `Bool UnsetAV(Actor akActor, ActorValue akValue)`  
  Drops the actor's own value of the actor value (SetAV), back to its actor base's.
- `Int GetPipBoyMode()`  
  FNV InterfaceManager Pip-Boy mode: 3 while the Pip-Boy is open, 0 otherwise.
- `Bool SetCustomMapMarkerIcon(ObjectReference akMarker, String asIcon)`  
  The icon texture (path under Data\Textures) the map draws for this marker; read by the map (FusionPapyrus\_GetMapMarkerIcon).
- `Bool SetDisablePlayerControlsHUDVisibilityFlags(Int aiFlags = -1)`  
  The HUD elements that stay visible while player controls are disabled (FNV HUD visibility bits); -1 restores the default. Read by FusionHUD (FusionPapyrus\_GetDisabledControlsHUDFlags).

Sound and muzzle flash lights

- `StopSoundAlt(Sound akSound, ObjectReference akRef, Float afFadeSeconds = 0.0)`  
  Stops every instance of the sound playing on the reference, fading out over afFadeSeconds when given.
- `DisableMuzzleFlashLights(Int aiDisable = 1)`  
  1: muzzle flashes light nothing; 0: they light again.

## Armor, weapon, actor and race data

- `ClearArmorAltTexture(Form akArmor, Int aiFemale, Int aiIndex)`  
  Removes the material swaps of the armor's male (0) or female (1) world, worn and first-person models. A Fallout 4 model has one swap, so aiIndex is ignored.
- `SetWeapon1stPersonModel(Form akWeapon, Int aiModFlags, Form akStatic = None)`  
  Combination 0 sets the weapon's first-person model to akStatic's model, or with None to the weapon's world model (FNV draws a weapon without a 1st-person static with its world model). Session only.
- `Float GetRunSpeed(Actor akSelf)`  
  akSelf's run speed in units per second.
- `Bool GetRaceFlag(Form akRace, Int aiFlag)`  
  FNV RACE flag mask: 1 playable, 2 child (Fallout 4's 0x4).
- `RemoveScopeModelPath(Form akWeapon)`  
  Clears the weapon's FNV scope model (GetScopeModelPath reads ""). Session only.
- `Int SetJohnnyOnStartQuestEventHandler(String asUdf, Int aiAddRemove, Form akQuest)`  
  JohnnyGuitar SetJohnnyOnStartQuestEventHandler (here the UDF comes first): runs the UDF (argument: the quest) when akQuest starts.
- `Int SetJohnnyOnStopQuestEventHandler(String asUdf, Int aiAddRemove, Form akQuest)`  
  JohnnyGuitar SetJohnnyOnStopQuestEventHandler: runs the UDF (argument: the quest) when akQuest stops.
- `Int SetJohnnyOnCompleteQuestEventHandler(String asUdf, Int aiAddRemove, Form akQuest)`  
  JohnnyGuitar SetJohnnyOnCompleteQuestEventHandler: runs the UDF (argument: the quest) when akQuest is completed.
- `Int SetJohnnyOnFailQuestEventHandler(String asUdf, Int aiAddRemove, Form akQuest)`  
  JohnnyGuitar SetJohnnyOnFailQuestEventHandler: runs the UDF (argument: the quest) when akQuest fails.
- `Int SetJohnnyOnRenderUpdateEventHandler(String asUdf, Int aiAddRemove, Int aiMode = 0)`  
  JohnnyGuitar SetJohnnyOnRenderUpdateEventHandler: runs the UDF every frame, in game mode and in menus (the Pip-Boy included). aiMode is JohnnyGuitar's optional flags (its fourth argument): 1 skips menus, 2 skips game mode; 4 (the pre-render variant) runs as game mode.
