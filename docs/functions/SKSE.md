# Fusion:SKSE

SKSE64 Papyrus functions for Fallout 4 (FusionPapyrus.dll). Only the SKSE functions Fallout 4 and F4SE lack or changed are here; the rest run unchanged. Every function keeps its SKSE name, parameter order and return value. A member function (Form.X, Actor.X, ...) becomes a global that takes the object first (akSelf); a name several SKSE scripts declare is one function on their nearest common base type, and a name that cannot be shared takes the script as a prefix (Script\_Name). Native functions need FusionPapyrus.dll; the rest are plain Papyrus. Functions not implemented yet, or that do not apply to Fallout 4, are declared so scripts compile, and return a neutral value (False, 0, None).

168 working functions, and 472 that only return a fixed value ([listed at the end](#placeholders)).

## ActiveMagicEffect

- `RegisterForModEvent(ScriptObject akSelf, String eventName, String callbackName)`  
  Registers akSelf's form, alias or effect for the mod event eventName: SendModEvent and ModEvent.Send call callbackName on every script bound to it. Co-saved. (ActiveMagicEffect, Alias, Form)
- `SendModEvent(ScriptObject akSelf, String eventName, String strArg = "", Float numArg = 0.0)`  
  Calls each registered callback with (eventName, strArg, numArg, sender), the sender being akSelf's form (None for an alias or effect). (ActiveMagicEffect, Alias, Form)
- `UnregisterForAllModEvents(ScriptObject akSelf)`  
  Ends every mod event registration of akSelf. (ActiveMagicEffect, Alias, Form)
- `UnregisterForModEvent(ScriptObject akSelf, String eventName)`  
  Ends akSelf's registration for eventName. (ActiveMagicEffect, Alias, Form)

## Actor

- `EquipItemEx(Actor akSelf, Form item, Int equipSlot = 0, Bool preventUnequip = false, Bool equipSound = true)`  
  Fallout 4's EquipItem (equipSlot is Skyrim's hand slot, unused); equipSound False equips silently.
- `Bool IsSwimming(Actor akSelf)`  
  Whether the actor swims.
- `SheatheWeapon(Actor akSelf)`  
  Holsters the actor's weapon.
- `UnequipItemEx(Actor akSelf, Form item, Int equipSlot = 0, Bool preventEquip = false)`  
  Fallout 4's UnequipItem (equipSlot unused).

## ActorValueInfo

- `ActorValue GetActorValueInfoByName(String avName)`  
  The actor value with that editor ID.
- `ActorValue GetAVIByName(String avName)`  
  SKSE's alias of GetActorValueInfoByName.
- `Float GetBaseValue(ActorValue akSelf, Actor akActor)`  
  Fallout 4's GetBaseValue.
- `Float GetCurrentValue(ActorValue akSelf, Actor akActor)`  
  Fallout 4's GetValue.
- `Float GetMaximumValue(ActorValue akSelf, Actor akActor)`  
  Base plus permanent modifiers plus buffs.

## Alias

- `Int GetID(Alias akSelf)`  
  The alias's ID within its quest, or -1 for None.
- `String GetName(ScriptObject akSelf)`  
  The alias's name, or (for a form) its full name as F4SE's Form.GetName. (Alias, Form)

## Cell

- `ObjectReference GetNthRef(Cell akSelf, Int n, Int formTypeFilter = 0)`  
  The cell's nth reference counted the same way.
- `Int GetNumRefs(Cell akSelf, Int formTypeFilter = 0)`  
  How many references the cell holds, of Skyrim form type formTypeFilter when it is not 0 (codes as GetType).

## ColorComponent

- `Int GetAlpha(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int GetBlue(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int GetGreen(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Float GetHue(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int GetRed(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Float GetSaturation(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Float GetValue(Int argb)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetAlpha(Int argb, Int a)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetBlue(Int argb, Int b)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetGreen(Int argb, Int g)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetHue(Int argb, Float h)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetRed(Int argb, Int r)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetSaturation(Int argb, Float s)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.
- `Int SetValue(Int argb, Float v)`  
  Pure arithmetic on a 0xAARRGGBB color; hue in degrees, saturation and value 0-1.

## Enchantment

- `Int GetCostliestEffectIndex(Form akSelf)`  
  The index of the effect that costs the most (Fallout 4's costliest-effect rule), -1 without effects. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `Int GetNthEffectArea(Form akSelf, Int index)`  
  The area of effect index. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `Int GetNthEffectDuration(Form akSelf, Int index)`  
  The duration of effect index, in seconds. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `MagicEffect GetNthEffectMagicEffect(Form akSelf, Int index)`  
  The magic effect of effect index. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `Float GetNthEffectMagnitude(Form akSelf, Int index)`  
  The magnitude of effect index. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `Int GetNumEffects(Form akSelf)`  
  How many effects the spell, potion, ingredient, enchantment or scroll has. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `SetNthEffectArea(Form akSelf, Int index, Int value)`  
  Sets the area of effect index on the base form. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `SetNthEffectDuration(Form akSelf, Int index, Int value)`  
  Sets the duration of effect index on the base form. (Enchantment, Ingredient, Potion, Scroll, Spell)
- `SetNthEffectMagnitude(Form akSelf, Int index, Float value)`  
  Sets the magnitude of effect index on the base form. (Enchantment, Ingredient, Potion, Scroll, Spell)

## Form

- `Int GetType(Form akSelf)`  
  Skyrim's form type code of akSelf (Fallout 4 forms are mapped by record type, e.g. WEAP 41, ARMO 26, NPC\_ 43), so Skyrim scripts' comparisons hold; a HeadPart returns its part type as F4SE's HeadPart.GetType does. (Form, HeadPart)
- `Bool IsPlayable(Form akSelf)`  
  Whether the form (item or race) is playable. (Form, Race)

## FormList

- `AddForms(FormList akSelf, Form[] forms)`  
  Adds every form of forms.
- `Form[] ToArray(FormList akSelf)`  
  The list's forms in order.

## Game

- `ObjectReference GetCurrentCrosshairRef()`  
  The reference under the crosshair.
- `Form GetFormEx(Int formId)`  
  Fallout 4's Game.GetForm reads every loaded form id, light plugins included.
- `String GetLightModAuthor(Int idx)`  
  The author field of the light plugin at idx.
- `Int GetLightModByName(String name)`  
  The light load index of the plugin named name, 0xFFFF when it is not loaded.
- `Int GetLightModCount()`  
  How many light plugins are loaded.
- `Int GetLightModDependencyCount(Int idx)`  
  How many masters the light plugin at idx has.
- `String GetLightModDescription(Int idx)`  
  The description field of the light plugin at idx.
- `String GetLightModName(Int idx)`  
  The file name of the light plugin at idx.
- `String GetModAuthor(Int modIndex)`  
  The author field of the full plugin at modIndex.
- `Int GetModByName(String name)`  
  The load index of the full plugin named name (ignoring case), 255 when it is not loaded.
- `Int GetModCount()`  
  How many full (non-light) plugins are loaded.
- `Int GetModDependencyCount(Int modIndex)`  
  How many masters the full plugin at modIndex has.
- `String GetModDescription(Int modIndex)`  
  The description field of the full plugin at modIndex.
- `String GetModName(Int modIndex)`  
  The file name of the loaded full plugin at modIndex, "" out of range.
- `Int GetNthLightModDependency(Int modIdx, Int idx)`  
  The load index of the idx-th master of the light plugin at modIdx (a full master's index, or 0x100 + its light index), 255 when there is none.
- `Int GetPerkPoints()`  
  The player's unspent perk points.
- `ModPerkPoints(Int perkPoints)`  
  Adds perkPoints (may be negative) to the player's unspent perk points, kept within 0-255.
- `SetMiscStat(String name, Int value)`  
  Sets the misc stat by moving Fallout 4's counter to value (IncrementStat by the difference).
- `SetPerkPoints(Int perkPoints)`  
  Sets the player's unspent perk points (0-255).

## HeadPart

- `HeadPart GetHeadPart(String name)`  
  The head part whose editor ID is name.

## Ingredient

- `Int[] GetEffectAreas(Form akSelf)`  
  Every effect's area. (Ingredient, Potion, Scroll, Spell)
- `Int[] GetEffectDurations(Form akSelf)`  
  Every effect's duration. (Ingredient, Potion, Scroll, Spell)
- `Float[] GetEffectMagnitudes(Form akSelf)`  
  Every effect's magnitude. (Ingredient, Potion, Scroll, Spell)
- `MagicEffect[] GetMagicEffects(Form akSelf)`  
  Every effect's magic effect. (Ingredient, Potion, Scroll, Spell)

## Input

- `Int GetNthKeyPressed(Int n)`  
  The nth held key's DirectInput code.
- `Int GetNumKeysPressed()`  
  How many keys are held.
- `HoldKey(Int dxKeycode)`  
  Holds the key down until ReleaseKey.
- `Bool IsKeyPressed(Int dxKeycode)`  
  Whether the DirectInput key is held.
- `ReleaseKey(Int dxKeycode)`  
  Releases a key HoldKey held.
- `TapKey(Int dxKeycode)`  
  Presses and releases the key.

## Keyword

- `Keyword GetKeyword(String aKey)`  
  The keyword whose editor ID is key.

## LeveledActor

- `Int GetNthCount(Form akSelf, Int n)`  
  The count of the leveled list's nth entry. (LeveledActor, LeveledItem)
- `Form GetNthForm(Form akSelf, Int n)`  
  The nth entry of a leveled list, or the nth item of a container (Fusion:Form.GetInventoryItems). (LeveledActor, LeveledItem, LeveledSpell, ObjectReference)
- `Int GetNthLevel(Form akSelf, Int n)`  
  The level of the leveled list's nth entry. (LeveledActor, LeveledItem, LeveledSpell)
- `Int GetNumForms(Form akSelf)`  
  How many entries the leveled list has. (LeveledActor, LeveledItem, LeveledSpell)
- `SetNthCount(Form akSelf, Int n, Int count)`  
  Sets the count of the leveled list's nth entry. (LeveledActor, LeveledItem)
- `SetNthLevel(Form akSelf, Int n, Int level)`  
  Sets the level of the leveled list's nth entry. (LeveledActor, LeveledItem, LeveledSpell)

## LeveledItem

- `GlobalVariable GetChanceGlobal(LeveledItem akSelf)`  
  The global the leveled list reads its chance of none from.
- `Int GetChanceNone(Form akSelf)`  
  The leveled list's chance of none (0-100). (LeveledItem, LeveledSpell)
- `SetChanceGlobal(LeveledItem akSelf, GlobalVariable glob)`  
  Sets the global the leveled list reads its chance of none from.
- `SetChanceNone(Form akSelf, Int chance)`  
  Sets the leveled list's chance of none (0-100). (LeveledItem, LeveledSpell)

## ModEvent

- `Int Create(String eventName)`  
  A new mod event named eventName, 0 when eventName is empty: push its arguments, then Send or Release it.
- `PushBool(Int handle, Bool value)`  
  Adds an argument to the event.
- `PushFloat(Int handle, Float value)`  
  Adds an argument to the event.
- `PushForm(Int handle, Form value)`  
  Adds an argument to the event.
- `PushInt(Int handle, Int value)`  
  Adds an argument to the event.
- `PushString(Int handle, String value)`  
  Adds an argument to the event.
- `Release(Int handle)`  
  Frees the handle without sending.
- `Bool Send(Int handle)`  
  Calls each callback registered for the event with the pushed arguments and frees the handle; False for an unknown handle.

## NetImmerse

- `Bool GetNodeLocalPosition(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Writes the node's position relative to its parent into in\[0..2\].
- `Float GetNodeLocalPositionX(ObjectReference ref, String node, Bool firstPerson)`  
  The node's local X.
- `Float GetNodeLocalPositionY(ObjectReference ref, String node, Bool firstPerson)`  
  The node's local Y.
- `Float GetNodeLocalPositionZ(ObjectReference ref, String node, Bool firstPerson)`  
  The node's local Z.
- `Bool GetNodeLocalRotationEuler(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Writes the node's local rotation as Euler angles in degrees into in\[0..2\].
- `Bool GetNodeLocalRotationMatrix(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Writes the node's local rotation matrix, row by row, into in\[0..8\].
- `Float GetNodePositionX(ObjectReference ref, String node, Bool firstPerson)`  
  SKSE's alias of GetNodeWorldPositionX.
- `Float GetNodePositionY(ObjectReference ref, String node, Bool firstPerson)`  
  SKSE's alias of GetNodeWorldPositionY.
- `Float GetNodePositionZ(ObjectReference ref, String node, Bool firstPerson)`  
  SKSE's alias of GetNodeWorldPositionZ.
- `Float GetNodeScale(ObjectReference ref, String node, Bool firstPerson)`  
  The node's local scale (0.0 without the node).
- `Bool GetNodeWorldPosition(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Writes the node's world position into in\[0..2\].
- `Float GetNodeWorldPositionX(ObjectReference ref, String node, Bool firstPerson)`  
  The node's world X.
- `Float GetNodeWorldPositionY(ObjectReference ref, String node, Bool firstPerson)`  
  The node's world Y.
- `Float GetNodeWorldPositionZ(ObjectReference ref, String node, Bool firstPerson)`  
  The node's world Z.
- `Bool GetNodeWorldRotationEuler(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Writes the node's world rotation as Euler angles in degrees (heading, attitude, bank) into in\[0..2\].
- `Bool GetNodeWorldRotationMatrix(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Writes the node's world rotation matrix, row by row, into in\[0..8\].
- `Bool GetRelativeNodePosition(ObjectReference ref, String nodeA, String nodeB, Float[] in, Bool firstPerson)`  
  Writes nodeB's world position minus nodeA's into in\[0..2\].
- `Float GetRelativeNodePositionX(ObjectReference ref, String nodeA, String nodeB, Bool firstPerson)`  
  X of GetRelativeNodePosition.
- `Float GetRelativeNodePositionY(ObjectReference ref, String nodeA, String nodeB, Bool firstPerson)`  
  Y of GetRelativeNodePosition.
- `Float GetRelativeNodePositionZ(ObjectReference ref, String nodeA, String nodeB, Bool firstPerson)`  
  Z of GetRelativeNodePosition.
- `Bool HasNode(ObjectReference ref, String node, Bool firstPerson)`  
  Whether the reference's 3D has a node named node.
- `Bool SetNodeLocalPosition(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Moves the node to in\[0..2\] relative to its parent.
- `SetNodeLocalPositionX(ObjectReference ref, String node, Float x, Bool firstPerson)`  
  Sets the node's local X.
- `SetNodeLocalPositionY(ObjectReference ref, String node, Float y, Bool firstPerson)`  
  Sets the node's local Y.
- `SetNodeLocalPositionZ(ObjectReference ref, String node, Float z, Bool firstPerson)`  
  Sets the node's local Z.
- `Bool SetNodeLocalRotationEuler(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Sets the node's local rotation from Euler angles in degrees in\[0..2\].
- `Bool SetNodeLocalRotationMatrix(ObjectReference ref, String node, Float[] in, Bool firstPerson)`  
  Sets the node's local rotation matrix from in\[0..8\], row by row.
- `SetNodePositionX(ObjectReference ref, String node, Float x, Bool firstPerson)`  
  SKSE's alias of SetNodeLocalPositionX.
- `SetNodePositionY(ObjectReference ref, String node, Float y, Bool firstPerson)`  
  SKSE's alias of SetNodeLocalPositionY.
- `SetNodePositionZ(ObjectReference ref, String node, Float z, Bool firstPerson)`  
  SKSE's alias of SetNodeLocalPositionZ.
- `SetNodeScale(ObjectReference ref, String node, Float scale, Bool firstPerson)`  
  Sets the node's local scale (the 3D's update applies it on the next frame).

## ObjectReference

- `GetAllForms(ObjectReference akSelf, FormList toFill)`  
  Adds the container's distinct items to toFill.
- `Form[] GetContainerForms(ObjectReference akSelf)`  
  The container's distinct items.
- `Int GetNumItems(ObjectReference akSelf)`  
  How many distinct items the container holds.

## Quest

- `Alias GetAliasById(Quest akSelf, Int aliasId)`  
  Fallout 4's Quest.GetAlias.
- `Alias GetAliasByName(Quest akSelf, String name)`  
  Through the quest's alias list.
- `Alias[] GetAliases(Quest akSelf)`  
  Through the quest's alias list.
- `Alias GetNthAlias(Quest akSelf, Int index)`  
  Through the quest's alias list.
- `Int GetNumAliases(Quest akSelf)`  
  Through the quest's alias list.
- `Int GetPriority(Quest akSelf)`  
  The quest's priority.
- `Quest GetQuest(String editorId)`  
  The quest whose editor ID is editorId.

## Race

- `Race GetRace(String editorId)`  
  The race whose editor ID is editorId.

## StringUtil

- `String AsChar(Int c)`  
  The one-character string for code c; "" past 255.
- `Int AsOrd(String c)`  
  The character code of the first character of c (0 for "").
- `Int Find(String s, String toFind, Int startIndex = 0)`  
  Index of toFind in s from startIndex, ignoring case; -1 when absent or startIndex is past the end.
- `Int GetLength(String s)`  
  Length of s.
- `String GetNthChar(String s, Int index)`  
  The character at index, "" out of range.
- `Bool IsDigit(String c)`  
  Whether the first character of c is a digit.
- `Bool IsLetter(String c)`  
  Whether the first character of c is a letter.
- `Bool IsPrintable(String c)`  
  Whether the first character of c is printable.
- `Bool IsPunctuation(String c)`  
  Whether the first character of c is punctuation.
- `String[] Split(String s, String delim)`  
  The tokens of s between any of the characters in delim (matched ignoring case); empty tokens are dropped.
- `String Substring(String s, Int startIndex, Int len = 0)`  
  len characters of s from startIndex (len 0: to the end); "" when startIndex is outside s.

## Utility

- `Alias[] CreateAliasArray(Int size, Alias fill = None)`  
  A new Alias array of size elements set to fill (Fallout 4 creates up to 128).
- `Bool[] CreateBoolArray(Int size, Bool fill = false)`  
  A new Bool array of size elements set to fill (Fallout 4 creates up to 128).
- `Float[] CreateFloatArray(Int size, Float fill = 0.0)`  
  A new Float array of size elements set to fill.
- `Form[] CreateFormArray(Int size, Form fill = None)`  
  A new Form array of size elements set to fill.
- `Int[] CreateIntArray(Int size, Int fill = 0)`  
  A new Int array of size elements set to fill.
- `String[] CreateStringArray(Int size, String fill = "")`  
  A new String array of size elements set to fill.
- `Bool GetINIBool(String ini)`  
  The game INI setting ini ("bName:Section").
- `Float GetINIFloat(String ini)`  
  The game INI setting ini ("fName:Section").
- `Int GetINIInt(String ini)`  
  The game INI setting ini ("iName:Section").
- `String GetINIString(String ini)`  
  The game INI setting ini ("sName:Section").
- `Alias[] ResizeAliasArray(Alias[] source, Int size, Alias fill = None)`  
  A copy of source with size elements: cut, or padded with fill (Fallout 4 creates up to 128).
- `Bool[] ResizeBoolArray(Bool[] source, Int size, Bool fill = false)`  
  A copy of source with size elements: cut, or padded with fill (Fallout 4 creates up to 128).
- `Float[] ResizeFloatArray(Float[] source, Int size, Float fill = 0.0)`  
  A copy of source with size elements: cut, or padded with fill.
- `Form[] ResizeFormArray(Form[] source, Int size, Form fill = None)`  
  A copy of source with size elements: cut, or padded with fill.
- `Int[] ResizeIntArray(Int[] source, Int size, Int fill = 0)`  
  A copy of source with size elements: cut, or padded with fill.
- `String[] ResizeStringArray(String[] source, Int size, String fill = "")`  
  A copy of source with size elements: cut, or padded with fill.

## Helpers (not SKSE functions)

- `Float[] NodeVector(ObjectReference ref, String node, Bool firstPerson, Int aiKind)`  
  The named node of ref's loaded 3D (first-person skeleton with firstPerson): aiKind 0 world position, 1 local position, 2 world Euler angles, 3 local Euler angles (degrees), 4 world rotation matrix, 5 local rotation matrix (9 floats, row by row). An empty array without the node.
- `Bool SetNodeVector(ObjectReference ref, String node, Bool firstPerson, Int aiKind, Float[] afValues)`  
  Writes NodeVector's local kinds (1 position, 3 Euler angles, 5 rotation matrix) back to the node. False without the node or with too few values.
- `Float[] RelativeNodePosition(ObjectReference ref, String nodeA, String nodeB, Bool firstPerson)`  
  nodeB's world position minus nodeA's; empty without either node.
- `Form LeveledEntryForm(Form akSelf, Int n)`  
  The form of a leveled list's nth entry, None out of range.
- `Bool CopyFloats(Float[] afFrom, Float[] afTo)`  
  Copies afFrom into the start of afTo (Papyrus arrays are references, so the caller sees it). False when afFrom is empty.
- `Float FloatAt(Float[] afValues, Int aiIndex)`  
  afValues\[aiIndex\], 0.0 out of range.

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Float GetDuration(ActiveMagicEffect akSelf)`: returns `0.0`
- `Float GetMagnitude(ActiveMagicEffect akSelf)`: returns `0.0`
- `Float GetTimeElapsed(ActiveMagicEffect akSelf)`: returns `0.0`
- `RegisterForActorAction(ScriptObject akSelf, Int actionType)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `RegisterForCrosshairRef(ScriptObject akSelf)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `RegisterForNiNodeUpdate(ScriptObject akSelf)`: does nothing  
  Fallout 4 sends no event after a 3D (NiNode) rebuild. (ActiveMagicEffect, Alias, Form)
- `UnregisterForActorAction(ScriptObject akSelf, Int actionType)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `UnregisterForAllControls(ScriptObject akSelf)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `UnregisterForCrosshairRef(ScriptObject akSelf)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `UnregisterForNiNodeUpdate(ScriptObject akSelf)`: does nothing  
  See RegisterForNiNodeUpdate. (ActiveMagicEffect, Alias, Form)
- `EquipItemById(Actor akSelf, Form item, Int itemId, Int equipSlot = 0, Bool preventUnequip = false, Bool equipSound = true)`: does nothing
- `Int GetEquippedItemId(Actor akSelf, Int aLocation)`: returns `0`
- `Form GetEquippedObject(Actor akSelf, Int aLocation)`: returns `None`
- `Faction[] GetFactions(Actor akSelf, Int minRank, Int maxRank)`: returns `None`
- `Spell GetNthSpell(Form akSelf, Int n)`: returns `None`  
  (Actor, ActorBase, Race, Shout)
- `Int GetSpellCount(Form akSelf)`: returns `0`  
  (Actor, ActorBase, Race)
- `Int GetWornItemId(Actor akSelf, Int slotMask)`: returns `0`
- `RegenerateHead(Actor akSelf)`: does nothing  
  Skyrim's body weight slider and head regeneration; Fallout 4 builds bodies and faces through its own morphs.
- `ReplaceHeadPart(Actor akSelf, HeadPart oPart, HeadPart newPart)`: does nothing
- `ResetAI(Actor akSelf)`: does nothing
- `ResetExpressionOverrides(Actor akSelf)`: does nothing
- `SetExpressionModifier(Actor akSelf, Int index, Float value)`: does nothing
- `SetExpressionPhoneme(Actor akSelf, Int index, Float value)`: does nothing
- `UpdateWeight(Actor akSelf, Float neckDelta)`: does nothing  
  Skyrim's body weight slider and head regeneration; Fallout 4 builds bodies and faces through its own morphs.
- `CombatStyle GetCombatStyle(ActorBase akSelf)`: returns `None`
- `Float GetFaceMorph(ActorBase akSelf, Int index)`: returns `0.0`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `Int GetFacePreset(ActorBase akSelf, Int index)`: returns `0`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `TextureSet GetFaceTextureSet(ActorBase akSelf)`: returns `None`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `Form GetHairColor(ActorBase akSelf)`: returns `None`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `Float GetHeight(ActorBase akSelf)`: returns `0.0`
- `Int GetIndexOfHeadPartByType(ActorBase akSelf, Int type)`: returns `0`
- `Int GetIndexOfOverlayHeadPartByType(ActorBase akSelf, Int type)`: returns `0`
- `HeadPart GetNthHeadPart(ActorBase akSelf, Int slotPart)`: returns `None`
- `HeadPart GetNthOverlayHeadPart(ActorBase akSelf, Int slotPart)`: returns `None`
- `Int GetNumHeadParts(ActorBase akSelf)`: returns `0`
- `Int GetNumOverlayHeadParts(ActorBase akSelf)`: returns `0`
- `Armor GetSkin(Form akSelf)`: returns `None`  
  (ActorBase, Race)
- `Armor GetSkinFar(ActorBase akSelf)`: returns `None`
- `VoiceType GetVoiceType(ActorBase akSelf)`: returns `None`
- `SetClass(ActorBase akSelf, Class c)`: does nothing
- `SetCombatStyle(ActorBase akSelf, CombatStyle cs)`: does nothing
- `SetFaceMorph(ActorBase akSelf, Float value, Int index)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetFacePreset(ActorBase akSelf, Int value, Int index)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetFaceTextureSet(ActorBase akSelf, TextureSet textures)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetHairColor(ActorBase akSelf, Form color)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetHeight(ActorBase akSelf, Float height)`: does nothing
- `SetNthHeadPart(ActorBase akSelf, HeadPart aHeadPart, Int slotPart)`: does nothing
- `SetSkin(Form akSelf, Armor skin)`: does nothing  
  (ActorBase, Race)
- `SetSkinFar(ActorBase akSelf, Armor skin)`: does nothing
- `SetVoiceType(ActorBase akSelf, VoiceType nVoice)`: does nothing
- `Float ActorValueInfo_GetExperienceForLevel(ActorValue akSelf, Int currentLevel)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Int ActorValueInfo_GetSkillLegendaryLevel(ActorValue akSelf)`: returns `0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `ActorValueInfo_SetSkillLegendaryLevel(ActorValue akSelf, Int level)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `AddSkillExperience(ActorValue akSelf, Float exp)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `ActorValue GetActorValueInfoByID(Int id)`: returns `None`
- `ActorValue GetAVIByID(Int id)`: returns `None`
- `Perk[] GetPerks(ActorValue akSelf, Actor akActor = None, Bool unowned = true, Bool allRanks = false)`: returns `None`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `GetPerkTree(ActorValue akSelf, FormList list, Actor akActor = None, Bool unowned = true, Bool allRanks = false)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillExperience(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillImproveMult(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillImproveOffset(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillOffsetMult(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillUseMult(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Bool IsSkill(ActorValue akSelf)`: returns `False`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillExperience(ActorValue akSelf, Float exp)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillImproveMult(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillImproveOffset(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillOffsetMult(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillUseMult(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetDamage(Ammo akSelf)`: returns `0.0`
- `Projectile GetProjectile(Form akSelf)`: returns `None`  
  (Ammo, MagicEffect)
- `Bool IsBolt(Ammo akSelf)`: returns `False`  
  Fallout 4 has no crossbow bolts.
- `Int GetQuality(Form akSelf)`: returns `0`  
  Fallout 4 has no alchemy apparatus forms.
- `SetQuality(Form akSelf, Int quality)`: does nothing  
  Fallout 4 has no alchemy apparatus forms.
- `String GetIconPath(Armor akSelf, Bool bFemalePath)`: returns `""`
- `String GetMessageIconPath(Armor akSelf, Bool bFemalePath)`: returns `""`
- `String GetModelPath(Form akSelf, Bool firstPerson = False, Bool female = False)`: returns `""`  
  (Armor, ArmorAddon, Art, Weapon)
- `Form GetNthArmorAddon(Armor akSelf, Int n)`: returns `None`
- `Int GetNumArmorAddons(Armor akSelf)`: returns `0`
- `Int GetWeightClass(Armor akSelf)`: returns `0`
- `Bool IsBoots(Armor akSelf)`: returns `False`
- `Bool IsClothing(Armor akSelf)`: returns `False`
- `Bool IsClothingBody(Armor akSelf)`: returns `False`
- `Bool IsClothingFeet(Armor akSelf)`: returns `False`
- `Bool IsClothingHands(Armor akSelf)`: returns `False`
- `Bool IsClothingHead(Armor akSelf)`: returns `False`
- `Bool IsClothingPoor(Armor akSelf)`: returns `False`
- `Bool IsClothingRich(Armor akSelf)`: returns `False`
- `Bool IsClothingRing(Armor akSelf)`: returns `False`
- `Bool IsCuirass(Armor akSelf)`: returns `False`
- `Bool IsGauntlets(Armor akSelf)`: returns `False`
- `Bool IsHeavyArmor(Armor akSelf)`: returns `False`
- `Bool IsHelmet(Armor akSelf)`: returns `False`
- `Bool IsJewelry(Armor akSelf)`: returns `False`
- `Bool IsLightArmor(Armor akSelf)`: returns `False`
- `Bool IsShield(Armor akSelf)`: returns `False`
- `SetIconPath(Armor akSelf, String path, Bool bFemalePath)`: does nothing
- `SetMessageIconPath(Armor akSelf, String path, Bool bFemalePath)`: does nothing
- `SetModelPath(Form akSelf, String path, Bool firstPerson = False, Bool female = False)`: does nothing  
  (Armor, ArmorAddon, Art, Weapon)
- `SetWeightClass(Armor akSelf, Int weightClass)`: does nothing
- `TextureSet GetModelNthTextureSet(Form akSelf, Int n, Bool first, Bool female)`: returns `None`
- `Int GetModelNumTextureSets(Form akSelf, Bool first, Bool female)`: returns `0`
- `Race GetNthAdditionalRace(Form akSelf, Int n)`: returns `None`
- `Int GetNumAdditionalRaces(Form akSelf)`: returns `0`
- `SetModelNthTextureSet(Form akSelf, TextureSet texture, Int n, Bool first, Bool female)`: does nothing
- `Int Book_GetSkill(Book akSelf)`: returns `0`  
  Skyrim's skill books and spell tomes; Fallout 4 books teach neither.
- `Spell GetSpell(Book akSelf)`: returns `None`  
  Skyrim's skill books and spell tomes; Fallout 4 books teach neither.
- `Bool IsRead(Book akSelf)`: returns `False`
- `Bool IsTakeable(Book akSelf)`: returns `False`
- `Float GetFirstPersonFieldOfView()`: returns `0.0`
- `Float GetFirstPersonFOV()`: returns `0.0`
- `Float GetWorldFieldOfView()`: returns `0.0`
- `Float GetWorldFOV()`: returns `0.0`
- `SetFirstPersonFieldOfView(Float fov)`: does nothing
- `SetFirstPersonFOV(Float fov)`: does nothing
- `SetWorldFieldOfView(Float fov)`: does nothing
- `SetWorldFOV(Float fov)`: does nothing
- `Float GetActualWaterLevel(Cell akSelf)`: returns `0.0`
- `Float GetWaterLevel(Cell akSelf)`: returns `0.0`
- `Int ColorForm_GetBlue(Form akSelf)`: returns `0`
- `Int ColorForm_GetGreen(Form akSelf)`: returns `0`
- `Float ColorForm_GetHue(Form akSelf)`: returns `0.0`
- `Int ColorForm_GetRed(Form akSelf)`: returns `0`
- `Float ColorForm_GetSaturation(Form akSelf)`: returns `0.0`
- `Float ColorForm_GetValue(Form akSelf)`: returns `0.0`
- `Int GetColor(Form akSelf)`: returns `0`
- `SetColor(Form akSelf, Int color)`: does nothing
- `Bool GetAllowDualWielding(CombatStyle akSelf)`: returns `False`
- `Float GetAvoidThreatChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeDuelingCircleMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeDuelingFallbackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeFlankingFlankDistance(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeFlankingStalkTime(CombatStyle akSelf)`: returns `0.0`
- `Float GetDefensiveMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetFlightDiveBombChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetFlightFlyingAttackChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetFlightHoverChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetGroupOffensiveMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetLongRangeStrafeMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMagicMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeAttackStaggeredMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashAttackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashPowerAttackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashRecoiledMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleePowerAttackBlockingMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleePowerAttackStaggeredMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeSpecialAttackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetOffensiveMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetRangedMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetShoutMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetStaffMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetUnarmedMult(CombatStyle akSelf)`: returns `0.0`
- `SetAllowDualWielding(CombatStyle akSelf, Bool allow)`: does nothing
- `SetAvoidThreatChance(CombatStyle akSelf, Float chance)`: does nothing
- `SetCloseRangeDuelingCircleMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetCloseRangeDuelingFallbackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetCloseRangeFlankingFlankDistance(CombatStyle akSelf, Float mult)`: does nothing
- `SetCloseRangeFlankingStalkTime(CombatStyle akSelf, Float mult)`: does nothing
- `SetDefensiveMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetFlightDiveBombChance(CombatStyle akSelf, Float chance)`: does nothing
- `SetFlightFlyingAttackChance(CombatStyle akSelf, Float mult)`: does nothing
- `SetFlightHoverChance(CombatStyle akSelf, Float chance)`: does nothing
- `SetGroupOffensiveMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetLongRangeStrafeMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMagicMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeAttackStaggeredMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashAttackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashPowerAttackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashRecoiledMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleePowerAttackBlockingMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleePowerAttackStaggeredMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeSpecialAttackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetOffensiveMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetRangedMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetShoutMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetStaffMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetUnarmedMult(CombatStyle akSelf, Float mult)`: does nothing
- `Form GetForm(Form akSelf, String aKey)`: returns `None`
- `SetForm(Form akSelf, String aKey, Form newForm)`: does nothing
- `Enchantment GetBaseEnchantment(Enchantment akSelf)`: returns `None`
- `FormList GetKeywordRestrictions(Enchantment akSelf)`: returns `None`
- `SetKeywordRestrictions(Enchantment akSelf, FormList newKeywordList)`: does nothing
- `Form GetNthParent(Form akSelf, Int n)`: returns `None`
- `Int GetNumParents(Form akSelf)`: returns `0`
- `ClearFactionFlag(Faction akSelf, Int flag)`: does nothing
- `ClearVendor(Faction akSelf)`: does nothing
- `FormList GetBuySellList(Faction akSelf)`: returns `None`
- `ObjectReference GetMerchantContainer(Faction akSelf)`: returns `None`
- `Int GetVendorEndHour(Faction akSelf)`: returns `0`
- `Int GetVendorRadius(Faction akSelf)`: returns `0`
- `Int GetVendorStartHour(Faction akSelf)`: returns `0`
- `Bool IsFactionFlagSet(Faction akSelf, Int flag)`: returns `False`
- `Bool IsNotSellBuy(Faction akSelf)`: returns `False`
- `Bool IsVendor(Faction akSelf)`: returns `False`
- `MakeVendor(Faction akSelf)`: does nothing
- `Bool OnlyBuysStolenItems(Faction akSelf)`: returns `False`
- `SetBuySellList(Faction akSelf, FormList akList)`: does nothing
- `SetFactionFlag(Faction akSelf, Int flag)`: does nothing
- `SetMerchantContainer(Faction akSelf, ObjectReference akContainer)`: does nothing
- `SetNotSellBuy(Faction akSelf, Bool notSellBuy)`: does nothing
- `SetOnlyBuysStolenItems(Faction akSelf, Bool onlyStolen)`: does nothing
- `SetVendorEndHour(Faction akSelf, Int hour)`: does nothing
- `SetVendorRadius(Faction akSelf, Int radius)`: does nothing
- `SetVendorStartHour(Faction akSelf, Int hour)`: does nothing
- `Sound GetHarvestSound(Form akSelf)`: returns `None`  
  (Flora, TreeObject)
- `Form GetIngredient(Form akSelf)`: returns `None`  
  (Flora, TreeObject)
- `SetHarvestSound(Form akSelf, Sound akSoundDescriptor)`: does nothing  
  (Flora, TreeObject)
- `SetIngredient(Form akSelf, Form akIngredient)`: does nothing  
  (Flora, TreeObject)
- `TextureSet GetWorldModelNthTextureSet(Form akSelf, Int n)`: returns `None`
- `Int GetWorldModelNumTextureSets(Form akSelf)`: returns `0`
- `SetPlayerKnows(Form akSelf, Bool knows)`: does nothing
- `SetWorldModelNthTextureSet(Form akSelf, TextureSet nSet, Int n)`: does nothing
- `Form TempClone(Form akSelf)`: returns `None`
- `ObjectReference GetDialogueTarget()`: returns `None`
- `Float GetExperienceForLevel(Int currentLevel)`: returns `0.0`
- `Form GetHotkeyBoundObject(Int hotkey)`: returns `None`
- `Int GetNthTintMaskColor(Int n)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `String GetNthTintMaskTexturePath(Int n)`: returns `""`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Int GetNthTintMaskType(Int n)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Int GetNumTintMasks()`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Int GetNumTintsByType(Int type)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Float GetPlayerExperience()`: returns `0.0`
- `Bool GetPlayerMovementMode()`: returns `False`
- `Int GetSkillLegendaryLevel(String aActorValue)`: returns `0`  
  Skyrim's legendary skill resets; Fallout 4 has no skill levels to reset.
- `Int GetTintMaskColor(Int type, Int index)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `String GetTintMaskTexturePath(Int type, Int index)`: returns `""`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Bool IsObjectFavorited(Form aForm)`: returns `False`
- `LoadGame(String name)`: does nothing
- `SaveGame(String name)`: does nothing
- `SetNthTintMaskColor(Int n, Int color)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `SetNthTintMaskTexturePath(String path, Int n)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `SetPlayerExperience(Float exp)`: does nothing
- `SetPlayerLevel(Int level)`: does nothing
- `SetPlayersLastRiddenHorse(Actor horse)`: does nothing  
  Fallout 4 has no horses.
- `SetSkillLegendaryLevel(String aActorValue, Int level)`: does nothing  
  Skyrim's legendary skill resets; Fallout 4 has no skill levels to reset.
- `SetTintMaskColor(Int color, Int type, Int index)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `SetTintMaskTexturePath(String path, Int type, Int index)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `UnbindObjectHotkey(Int hotkey)`: does nothing
- `UpdateHairColor()`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `UpdateTintMaskColors()`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Form[] GetAllAmmo(String modName, Keyword[] keywords = None, Bool playable = true)`: returns `None`
- `Form[] GetAllArmor(String modName, Keyword[] keywords = None, Bool playable = true, Bool ignoreTemplates = true, Bool ignoreEnchantments = true, Bool onlyEnchanted = false, Bool ignoreSkin = true)`: returns `None`
- `Form[] GetAllBooks(String modName, Keyword[] keywords = None, Bool regular = true, Bool aSpell = false, Bool skill = false)`: returns `None`
- `Form[] GetAllIngredients(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllKeys(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllMiscItems(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllPotions(String modName, Keyword[] keywords = None, Bool potions = true, Bool food = false, Bool poison = false)`: returns `None`
- `Form[] GetAllScrolls(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllWeapons(String modName, Keyword[] keywords = None, Bool playable = true, Bool ignoreTemplates = true, Bool ignoreEnchantments = true, Bool onlyEnchanted = false, Int weaponTypes = -1)`: returns `None`
- `Int GetIndexOfExtraPart(HeadPart akSelf, HeadPart p)`: returns `0`
- `HeadPart GetNthExtraPart(HeadPart akSelf, Int n)`: returns `None`
- `Int GetNumExtraParts(HeadPart akSelf)`: returns `0`
- `Bool GetIsNthEffectKnown(Ingredient akSelf, Int index)`: returns `False`  
  Fallout 4 ingredients have no known-effect flags.
- `ClearEffectFlag(MagicEffect akSelf, Int flag)`: does nothing
- `Int GetArea(MagicEffect akSelf)`: returns `0`
- `Float GetBaseCost(MagicEffect akSelf)`: returns `0.0`
- `Form GetCastingArt(MagicEffect akSelf)`: returns `None`
- `Int GetCastingType(MagicEffect akSelf)`: returns `0`
- `Float GetCastTime(Form akSelf)`: returns `0.0`  
  (MagicEffect, Scroll, Spell)
- `Int GetDeliveryType(MagicEffect akSelf)`: returns `0`
- `Form GetEnchantArt(MagicEffect akSelf)`: returns `None`
- `EffectShader GetEnchantShader(MagicEffect akSelf)`: returns `None`
- `Spell GetEquipAbility(MagicEffect akSelf)`: returns `None`
- `Explosion GetExplosion(MagicEffect akSelf)`: returns `None`
- `Form GetHitEffectArt(MagicEffect akSelf)`: returns `None`
- `EffectShader GetHitShader(MagicEffect akSelf)`: returns `None`
- `ImageSpaceModifier GetImageSpaceMod(MagicEffect akSelf)`: returns `None`
- `ImpactDataSet GetImpactDataSet(MagicEffect akSelf)`: returns `None`
- `Light GetLight(MagicEffect akSelf)`: returns `None`
- `Perk GetPerk(Form akSelf)`: returns `None`  
  (MagicEffect, Scroll, Spell)
- `String GetResistance(MagicEffect akSelf)`: returns `""`
- `Int GetSkillLevel(MagicEffect akSelf)`: returns `0`
- `Float GetSkillUsageMult(MagicEffect akSelf)`: returns `0.0`
- `Sound[] GetSounds(MagicEffect akSelf)`: returns `None`
- `Bool IsEffectFlagSet(MagicEffect akSelf, Int flag)`: returns `False`
- `SetArea(MagicEffect akSelf, Int area)`: does nothing
- `SetAssociatedSkill(MagicEffect akSelf, String skill)`: does nothing
- `SetBaseCost(MagicEffect akSelf, Float cost)`: does nothing
- `SetCastingArt(MagicEffect akSelf, Form obj)`: does nothing
- `SetCastTime(MagicEffect akSelf, Float castTime)`: does nothing
- `SetEffectFlag(MagicEffect akSelf, Int flag)`: does nothing
- `SetEnchantArt(MagicEffect akSelf, Form obj)`: does nothing
- `SetEnchantShader(MagicEffect akSelf, EffectShader obj)`: does nothing
- `SetEquipAbility(MagicEffect akSelf, Spell obj)`: does nothing
- `SetExplosion(MagicEffect akSelf, Explosion obj)`: does nothing
- `SetHitEffectArt(MagicEffect akSelf, Form obj)`: does nothing
- `SetHitShader(MagicEffect akSelf, EffectShader obj)`: does nothing
- `SetImageSpaceMod(MagicEffect akSelf, ImageSpaceModifier obj)`: does nothing
- `SetImpactDataSet(MagicEffect akSelf, ImpactDataSet obj)`: does nothing
- `SetLight(MagicEffect akSelf, Light obj)`: does nothing
- `SetPerk(MagicEffect akSelf, Perk obj)`: does nothing
- `SetProjectile(MagicEffect akSelf, Projectile obj)`: does nothing
- `SetResistance(MagicEffect akSelf, String skill)`: does nothing
- `SetSkillLevel(MagicEffect akSelf, Int level)`: does nothing
- `SetSkillUsageMult(MagicEffect akSelf, Float usageMult)`: does nothing
- `SetNodeTextureSet(ObjectReference ref, String node, TextureSet tSet, Bool firstPerson)`: does nothing
- `CreateEnchantment(ObjectReference akSelf, Float maxCharge, MagicEffect[] effects, Float[] magnitudes, Int[] areas, Int[] durations)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `ObjectReference GetEnableParent(ObjectReference akSelf)`: returns `None`
- `Float GetItemCharge(ObjectReference akSelf)`: returns `0.0`  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `Float GetItemMaxCharge(ObjectReference akSelf)`: returns `0.0`  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `ReferenceAlias GetNthReferenceAlias(ObjectReference akSelf, Int n)`: returns `None`
- `Int GetNumReferenceAliases(ObjectReference akSelf)`: returns `0`
- `Potion GetPoison(ObjectReference akSelf)`: returns `None`  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `ReferenceAlias[] GetReferenceAliases(ObjectReference akSelf)`: returns `None`
- `Float GetTotalArmorWeight(ObjectReference akSelf)`: returns `0.0`
- `Bool IsHarvested(ObjectReference akSelf)`: returns `False`
- `Bool IsOffLimits(ObjectReference akSelf)`: returns `False`
- `ResetInventory(ObjectReference akSelf)`: does nothing
- `Bool SetDisplayName(ObjectReference akSelf, String name, Bool force = false)`: returns `False`
- `SetEnchantment(ObjectReference akSelf, Enchantment source, Float maxCharge)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `SetItemCharge(ObjectReference akSelf, Float charge)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `SetItemHealthPercent(ObjectReference akSelf, Float health)`: does nothing
- `SetItemMaxCharge(ObjectReference akSelf, Float maxCharge)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `Form GetNthPart(Outfit akSelf, Int n)`: returns `None`
- `Int GetNumParts(Outfit akSelf)`: returns `0`
- `LeveledItem GetNthEntryLeveledList(Perk akSelf, Int n)`: returns `None`
- `Int GetNthEntryPriority(Perk akSelf, Int n)`: returns `0`
- `Quest GetNthEntryQuest(Perk akSelf, Int n)`: returns `None`
- `Int GetNthEntryRank(Perk akSelf, Int n)`: returns `0`
- `Spell GetNthEntrySpell(Perk akSelf, Int n)`: returns `None`
- `Int GetNthEntryStage(Perk akSelf, Int n)`: returns `0`
- `String GetNthEntryText(Perk akSelf, Int n)`: returns `""`
- `Float GetNthEntryValue(Perk akSelf, Int n, Int i)`: returns `0.0`
- `Int GetNumEntries(Perk akSelf)`: returns `0`
- `Bool SetNthEntryLeveledList(Perk akSelf, Int n, LeveledItem lList)`: returns `False`
- `Bool SetNthEntryPriority(Perk akSelf, Int n, Int priority)`: returns `False`
- `Bool SetNthEntryQuest(Perk akSelf, Int n, Quest newQuest)`: returns `False`
- `Bool SetNthEntryRank(Perk akSelf, Int n, Int rank)`: returns `False`
- `Bool SetNthEntrySpell(Perk akSelf, Int n, Spell newSpell)`: returns `False`
- `Bool SetNthEntryStage(Perk akSelf, Int n, Int stage)`: returns `False`
- `Bool SetNthEntryText(Perk akSelf, Int n, String newText)`: returns `False`
- `Bool SetNthEntryValue(Perk akSelf, Int n, Int i, Float value)`: returns `False`
- `Sound GetUseSound(Potion akSelf)`: returns `None`
- `Bool IsFood(Potion akSelf)`: returns `False`
- `Bool IsPoison(Potion akSelf)`: returns `False`
- `Bool AllowPCDialogue(Race akSelf)`: returns `False`
- `Bool AllowPickpocket(Race akSelf)`: returns `False`
- `Bool AvoidsRoads(Race akSelf)`: returns `False`
- `Bool CanFly(Race akSelf)`: returns `False`
- `Bool CanSwim(Race akSelf)`: returns `False`
- `Bool CantOpenDoors(Race akSelf)`: returns `False`
- `Bool CanWalk(Race akSelf)`: returns `False`
- `ClearAllowPCDialogue(Race akSelf)`: does nothing
- `ClearAllowPickpocket(Race akSelf)`: does nothing
- `ClearAvoidsRoads(Race akSelf)`: does nothing
- `ClearCantOpenDoors(Race akSelf)`: does nothing
- `ClearNoCombatInWater(Race akSelf)`: does nothing
- `ClearNoKNockdowns(Race akSelf)`: does nothing
- `ClearNoShadow(Race akSelf)`: does nothing
- `ClearRaceFlag(Race akSelf, Int n)`: does nothing
- `VoiceType GetDefaultVoiceType(Race akSelf, Bool female)`: returns `None`
- `Race GetNthPlayableRace(Int n)`: returns `None`
- `Int GetNumPlayableRaces()`: returns `0`
- `Bool IsChildRace(Race akSelf)`: returns `False`
- `Bool IsImmobile(Race akSelf)`: returns `False`
- `Bool IsNotPushable(Race akSelf)`: returns `False`
- `Bool IsRaceFlagSet(Race akSelf, Int n)`: returns `False`
- `MakeCanFly(Race akSelf)`: does nothing
- `MakeCanSwim(Race akSelf)`: does nothing
- `MakeCanWalk(Race akSelf)`: does nothing
- `MakeChildRace(Race akSelf)`: does nothing
- `MakeImmobile(Race akSelf)`: does nothing
- `MakeMobile(Race akSelf)`: does nothing
- `MakeNoKnockdowns(Race akSelf)`: does nothing
- `MakeNonChildRace(Race akSelf)`: does nothing
- `MakeNonFlying(Race akSelf)`: does nothing
- `MakeNonSwimming(Race akSelf)`: does nothing
- `MakeNonWalking(Race akSelf)`: does nothing
- `MakeNotPushable(Race akSelf)`: does nothing
- `MakePlayable(Race akSelf)`: does nothing
- `MakePushable(Race akSelf)`: does nothing
- `MakeUnplayable(Race akSelf)`: does nothing
- `Bool NoCombatInWater(Race akSelf)`: returns `False`
- `Bool NoKnockdowns(Race akSelf)`: returns `False`
- `Bool NoShadow(Race akSelf)`: returns `False`
- `SetAllowPCDialogue(Race akSelf)`: does nothing
- `SetAllowPickpocket(Race akSelf)`: does nothing
- `SetAvoidsRoads(Race akSelf)`: does nothing
- `SetCantOpenDoors(Race akSelf)`: does nothing
- `SetDefaultVoiceType(Race akSelf, Bool female, VoiceType voice)`: does nothing
- `SetNoCombatInWater(Race akSelf)`: does nothing
- `SetNoShadow(Race akSelf)`: does nothing
- `SetRaceFlag(Race akSelf, Int n)`: does nothing
- `Float GetNthRecoveryTime(Shout akSelf, Int n)`: returns `0.0`
- `WordOfPower GetNthWordOfPower(Shout akSelf, Int n)`: returns `None`
- `SetNthRecoveryTime(Shout akSelf, Int n, Float time)`: does nothing
- `SetNthSpell(Shout akSelf, Int n, Spell aSpell)`: does nothing
- `SetNthWordOfPower(Shout akSelf, Int n, WordOfPower aWoop)`: does nothing
- `Int GetScriptVersionRelease()`: returns `74`  
  The script release index of SKSE64 2.3.1.
- `Int GetVersion()`: returns `2`  
  2: the SKSE64 major version whose script API Fusion:SKSE carries (2.3.1), so version gates in SKSE mods pass.
- `Int GetVersionBeta()`: returns `1`  
  1 (SKSE64 2.3.1).
- `Int GetVersionMinor()`: returns `3`  
  3 (SKSE64 2.3.1).
- `Int GetVersionRelease()`: returns `75`  
  75, SKSE64 2.3.1's release index (one past GetScriptVersionRelease, as SKSE64 reports it).
- `Int GetGemSize(SoulGem akSelf)`: returns `0`  
  Fallout 4 has no soul gems.
- `Int GetSoulSize(SoulGem akSelf)`: returns `0`  
  Fallout 4 has no soul gems.
- `Sound GetDescriptor(Sound akSelf)`: returns `None`
- `Float GetDecibelAttenuation(Sound akSelf)`: returns `0.0`
- `Int GetDecibelVariance(Sound akSelf)`: returns `0`
- `Int GetFrequencyShift(Sound akSelf)`: returns `0`
- `Int GetFrequencyVariance(Sound akSelf)`: returns `0`
- `SetDecibelAttenuation(Sound akSelf, Float dbAttenuation)`: does nothing
- `SetDecibelVariance(Sound akSelf, Int dbVariance)`: does nothing
- `SetFrequencyShift(Sound akSelf, Int frequencyShift)`: does nothing
- `SetFrequencyVariance(Sound akSelf, Int frequencyVariance)`: does nothing
- `AddSpawn(Int handle, Form formToPlace, ObjectReference target, Float[] positionOffset, Float[] rotation, Int count = 1, Bool bForcePersist = false, Bool bInitiallyDisabled = false)`: does nothing
- `Cancel(Int handle)`: does nothing
- `ObjectReference[] Run(Int handle)`: returns `None`
- `Int SpawnerTask_Create()`: returns `0`
- `Int GetEffectiveMagickaCost(Spell akSelf, Actor caster)`: returns `0`
- `Int GetMagickaCost(Spell akSelf)`: returns `0`
- `String GetNthTexturePath(TextureSet akSelf, Int n)`: returns `""`
- `Int GetNumTexturePaths(TextureSet akSelf)`: returns `0`
- `SetNthTexturePath(TextureSet akSelf, Int n, String texturePath)`: does nothing
- `Bool IsTextInputEnabled()`: returns `False`
- `PushBoolA(Int handle, Bool[] args)`: does nothing
- `PushFloatA(Int handle, Float[] args)`: does nothing
- `PushIntA(Int handle, Int[] args)`: does nothing
- `PushStringA(Int handle, String[] args)`: does nothing
- `Int UICallback_Create(String menuName, String target)`: returns `0`
- `UICallback_PushBool(Int handle, Bool value)`: does nothing
- `UICallback_PushFloat(Int handle, Float value)`: does nothing
- `UICallback_PushInt(Int handle, Int value)`: does nothing
- `UICallback_PushString(Int handle, String value)`: does nothing
- `UICallback_Release(Int handle)`: does nothing
- `Bool UICallback_Send(Int handle)`: returns `False`
- `Int GetCritDamage(Weapon akSelf)`: returns `0`
- `Spell GetCritEffect(Weapon akSelf)`: returns `None`
- `Bool GetCritEffectOnDeath(Weapon akSelf)`: returns `False`
- `Static GetEquippedModel(Weapon akSelf)`: returns `None`
- `String GetResist(Weapon akSelf)`: returns `""`
- `String GetSkill(Weapon akSelf)`: returns `""`
- `Int GetWeaponType(Weapon akSelf)`: returns `0`
- `Bool IsBattleaxe(Weapon akSelf)`: returns `False`
- `Bool IsBow(Weapon akSelf)`: returns `False`
- `Bool IsDagger(Weapon akSelf)`: returns `False`
- `Bool IsGreatsword(Weapon akSelf)`: returns `False`
- `Bool IsMace(Weapon akSelf)`: returns `False`
- `Bool IsStaff(Weapon akSelf)`: returns `False`
- `Bool IsSword(Weapon akSelf)`: returns `False`
- `Bool IsWarAxe(Weapon akSelf)`: returns `False`
- `Bool IsWarhammer(Weapon akSelf)`: returns `False`
- `SetCritDamage(Weapon akSelf, Int damage)`: does nothing
- `SetCritEffect(Weapon akSelf, Spell ce)`: does nothing
- `SetCritEffectOnDeath(Weapon akSelf, Bool ceod)`: does nothing
- `SetEquippedModel(Weapon akSelf, Static model)`: does nothing
- `SetResist(Weapon akSelf, String resist)`: does nothing
- `SetSkill(Weapon akSelf, String skill)`: does nothing
- `SetWeaponType(Weapon akSelf, Int type)`: does nothing
- `Weapon Weapon_GetTemplate(Weapon akSelf)`: returns `None`
- `Float GetFogDistance(Weather akSelf, Bool day, Int type)`: returns `0.0`
- `Float GetSunDamage(Weather akSelf)`: returns `0.0`
- `Float GetSunGlare(Weather akSelf)`: returns `0.0`
- `Float GetWindDirection(Weather akSelf)`: returns `0.0`
- `Float GetWindDirectionRange(Weather akSelf)`: returns `0.0`
- `String GetDisplayName(Actor akActor, Int handSlot, Int slotMask)`: returns `""`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Enchantment GetEnchantment(Actor akActor, Int handSlot, Int slotMask)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Float GetItemHealthPercent(Actor akActor, Int handSlot, Int slotMask)`: returns `0.0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_CreateEnchantment(Actor akActor, Int handSlot, Int slotMask, Float maxCharge, MagicEffect[] effects, Float[] magnitudes, Int[] areas, Int[] durations)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Float WornObject_GetItemCharge(Actor akActor, Int handSlot, Int slotMask)`: returns `0.0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Float WornObject_GetItemMaxCharge(Actor akActor, Int handSlot, Int slotMask)`: returns `0.0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `ReferenceAlias WornObject_GetNthReferenceAlias(Actor akActor, Int handSlot, Int slotMask, Int n)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Int WornObject_GetNumReferenceAliases(Actor akActor, Int handSlot, Int slotMask)`: returns `0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Potion WornObject_GetPoison(Actor akActor, Int handSlot, Int slotMask)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `ReferenceAlias[] WornObject_GetReferenceAliases(Actor akActor, Int handSlot, Int slotMask)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Bool WornObject_SetDisplayName(Actor akActor, Int handSlot, Int slotMask, String name, Bool force = false)`: returns `False`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_SetEnchantment(Actor akActor, Int handSlot, Int slotMask, Enchantment source, Float maxCharge)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_SetItemHealthPercent(Actor akActor, Int handSlot, Int slotMask, Float health)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_SetItemMaxCharge(Actor akActor, Int handSlot, Int slotMask, Float maxCharge)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
