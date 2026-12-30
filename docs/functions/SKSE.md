# Fusion:SKSE

SKSE64 Papyrus functions for Fallout 4 (FusionPapyrus.dll). Only the SKSE functions Fallout 4 and F4SE lack or changed are here; the rest run unchanged. Every function keeps its SKSE name, parameter order and return value. A member function (Form.X, Actor.X, ...) becomes a global that takes the object first (akSelf); a name several SKSE scripts declare is one function on their nearest common base type, and a name that cannot be shared takes the script as a prefix (Script\_Name). Native functions need FusionPapyrus.dll; the rest are plain Papyrus. Functions not implemented yet, or that do not apply to Fallout 4, are in Fusion:SKSEMissing.

168 working functions, and 5 that only return a fixed value ([listed at the end](#placeholders)).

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
