# Fusion:NVSE

xNVSE script functions for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas. Functions keep their xNVSE name, parameter order and return value, with these Papyrus rules:

- A reference-calling command (ref.Command) becomes a global taking the reference first.
- string\_var is a plain Papyrus String. Commands that edit a string\_var in place (sv\_Erase, sv\_Insert, sv\_Replace, sv\_Trim) return the edited string: s = Fusion:NVSE.sv\_Erase(s, 0, 3).
- Format strings ("%g %n", var1..var20) are formatted by sv\_Construct only; every other command that takes a format string takes the finished String (MessageEx(sv\_Construct("%g caps", x))).
- array\_var is an Int handle (0 = no array) into a store saved in the F4SE co-save. Element access (arr\[key\]) uses the Fusion extensions ar\_SetAt / ar\_Get\*At; persistent variables hold arrays through ar\_Assign.
- Commands returning an array key return Float; the \*S variants return String keys of StringMaps. Functions marked Native need FusionPapyrus.dll; the rest are plain Papyrus over Fallout 4 and F4SE.

284 working functions, and 10 that only return a fixed value ([listed at the end](#placeholders)).

## NVSE version

- `Quest GetCurrentQuest()`  
  xFOSE: the player's active quest. Fallout 4 tracks several: the first tracked quest that is running, None without one.
- `Bool IsOffLimits(ObjectReference akSelf, Actor akActor)`  
  xFOSE IsOffLimits (IsIllegal): activating the reference is a crime for akActor. Fallout 4's ownership test (owner actor, owner faction and rank, then the cell's owner; it also excuses cheap items and key holders). An exterior door reads its linked door's ownership.
- `Bool ModelPathIncludes(String asText, Form akItem = None)`  
  xFOSE: the item's world model path (a reference: its base's) contains asText, case-insensitively.
- `Bool IsPluginInstalled(String asPluginName)`  
  True for the NVSE plugins GetPluginVersion reports; every other plugin name is absent.
- `Int GetPluginVersion(String asPluginName)`  
  Version of an NVSE plugin, -1 when absent. NVSE plugins do not run in Fallout 4: the plugins whose commands this library covers are reported present with version 9999, above every release, so ported "requires the latest version of X" gates pass. Names are the ones xNVSE reports plus common aliases (Papyrus compares strings case-insensitively): "NVSE" (6, as GetNVSEVersion); "JIP NVSE Plugin", "JIP LN NVSE", "JIP LN", "JIP" (JIP LN 57.x); "JohnnyGuitarNVSE", "JohnnyGuitar NVSE", "JohnnyGuitar", "JG" (5xx); "kNVSE", "kNVSE Animation Plugin"; "SUPNVSE", "SUP NVSE", "SUP"; "ShowOffNVSE Plugin", "ShowOffNVSE", "ShowOff xNVSE", "ShowOff" (1xx; its commands are NOT emulated, only its presence gates pass); "AnhNVSE" (131, version 1.31; its commands are Fusion:Anh); "UI Organizer Plugin", "UIO" (2xx; a menu-file patcher with no script commands). Plugins whose presence changes what a script does (PipBoyTweaks, ...) stay absent.

## Console and messages

- `PrintToConsole(String asText)`  
  Prints asText to the console (and FusionPapyrus.log).
- `Print(String asText)`  
  Prints asText to the console.
- `DebugPrint(String asText)`  
  Prints asText to the console while debug mode is on (SetDebugMode).
- `PrintDebug(String asText)`  
  Prints asText to the console while debug mode is on (SetDebugMode).
- `SetDebugMode(Bool abOn, Int aiModIndex = -1)`  
  Turns DebugPrint output on or off. Papyrus has no calling-mod index, so the mode is global; aiModIndex is ignored.
- `Bool GetDebugMode(Int aiModIndex = -1)`  
  True while debug mode is on.
- `MessageEx(String asText)`  
  Corner notification with the finished text.
- `MessageBoxEx(String asText)`  
  Message box with the finished text. "text|button|button": Fallout 4 has no scripted button list without a Message form, so only the text before the first | is shown, with an OK button.

## Strings (string\_var = String)

- `String sv_Construct(String asFormat, Var akVar1 = None, Var akVar2 = None, Var akVar3 = None, Var akVar4 = None, Var akVar5 = None, Var akVar6 = None, Var akVar7 = None, Var akVar8 = None, Var akVar9 = None, Var akVar10 = None, Var akVar11 = None, Var akVar12 = None, Var akVar13 = None, Var akVar14 = None, Var akVar15 = None, Var akVar16 = None, Var akVar17 = None, Var akVar18 = None, Var akVar19 = None, Var akVar20 = None)`  
  NVSE format string: %g %.2f %d (numbers), %z (string), %n (name), %i (FormID), %k (key name), %v (actor value), %p\[o|s|p\] (pronoun), %a (char code), %x\[width\] (hex), %r (newline), %q ("), %e (empty), %(open-brace) ... %(close-brace) (text kept only when the flag argument is non-zero), %% (percent).
- `Int sv_Compare(String asText, String asStringVar, Bool abCaseSensitive = False)`  
  Compares asText with asStringVar: -1, 0 or 1.
- `Int sv_Length(String asStringVar)`
- `String sv_Erase(String asStringVar, Int aiStartPos = 0, Int aiHowMany = -1)`  
  asStringVar with aiHowMany characters (-1 = rest) removed from aiStartPos.
- `String sv_SubString(String asStringVar, Int aiStartPos = 0, Int aiHowMany = -1)`
- `Float sv_ToNumeric(String asStringVar, Int aiStartPos = 0)`  
  Number at the start of the text from aiStartPos (0 when none).
- `String sv_Insert(String asText, String asStringVar, Int aiInsertionPos = 0)`  
  asStringVar with asText inserted at aiInsertionPos.
- `Int sv_Count(String asText, String asStringVar, Int aiStartPos = 0, Int aiEndPos = -1, Bool abCaseSensitive = False)`  
  Occurrences of asText inside the given character span of asStringVar (aiEndPos is a character count, -1 = rest).
- `Int sv_Find(String asText, String asStringVar, Int aiStartPos = 0, Int aiEndPos = -1, Bool abCaseSensitive = False)`  
  Position of asText in asStringVar, or -1.
- `String sv_Replace(String asFindAndReplace, String asStringVar, Int aiStartPos = 0, Int aiEndPos = -1, Bool abCaseSensitive = False, Int aiHowMany = -1)`  
  asStringVar with "toFind|replaceWith" applied (aiHowMany -1 = all). NVSE returns the count instead; use sv\_Count first when it is needed.
- `Int sv_GetChar(String asStringVar, Int aiPos)`  
  Character code at aiPos, or -1.
- `Int sv_Split(String asText, String asDelimiters, Bool abSingleDelimiter = False)`  
  Array of the pieces of asText split at any character of asDelimiters (empty pieces dropped), or at the whole asDelimiters string when abSingleDelimiter.
- `String sv_Percentify(String asText)`  
  asText with every % doubled.
- `String sv_ToUpper(String asText)`  
  Upper-case copy. Papyrus strings share one case-insensitive pool: if a differently-cased copy of the result already exists in the game, that copy is what scripts see.
- `String sv_ToLower(String asText)`  
  Lower-case copy (same string-pool caveat as sv\_ToUpper).
- `String sv_Trim(String asStringVar)`  
  asStringVar without leading and trailing white space.
- `Bool IsLetter(Int aiChar)`
- `Bool IsDigit(Int aiChar)`
- `Bool IsPrintable(Int aiChar)`
- `Bool IsPunctuation(Int aiChar)`
- `Bool IsUpperCase(Int aiChar)`
- `Int CharToAscii(String asChar)`  
  Code of the first character, or -1.
- `Int ToUpper(Int aiChar)`
- `Int ToLower(Int aiChar)`
- `String AsciiToChar(Int aiChar)`
- `String NumToHex(Int aiNum, Int aiWidth = 8, Bool abAddPrefix = False)`  
  aiNum in upper-case hex, zero-padded to aiWidth (max 8), with 0x when abAddPrefix.
- `String NumToHex_OLD(Int aiNum, Int aiWidth = 8)`
- `String IntToBin(Int aiNum, Int aiWidth = 32, Bool abAddPrefix = False)`
- `Float ToNumber(String asText, Bool abHex = False, Bool abReportError = False)`  
  Number in asText (hex when abHex or prefixed 0x); 0 when it is not a number (logged when abReportError).
- `Bool ValidateRegex(String asRegex)`  
  True when asRegex is a valid (ECMAScript) regular expression. NVSE's optional error-message output variable is dropped.
- `String GetKeyName(Int aiKeyCode)`  
  Name of a DirectInput scan code (256+ = mouse buttons).
- `String GetFormIDString(Form akForm)`  
  FormID as eight hex digits.
- `String GetRawFormIDString(Form akForm)`
- `String GetFalloutDirectory()`  
  Game folder, with a trailing backslash.

## Math

Exp, LeftShift, RightShift, LogicalAnd/Or/Xor/Not: F4SE Math; Floor, Ceil, Pow, dSin..dATan: Math

- `Float Log10(Float afValue)`
- `Float Fmod(Float afX, Float afN, Float afOffset = 0.0)`  
  x modulo n with a floored result in \[offset, offset + n).
- `Float Rand(Float afMin, Float afMax)`
- `Int ClearBit(Int aiValue, Int aiBit)`
- `Int SetBit(Int aiValue, Int aiBit, Bool abSet = True)`
- `Int GetBit(Int aiValue, Int aiBit)`
- `Float ATan2(Float afY, Float afX)`  
  Radians.
- `Float Sinh(Float afValue)`
- `Float Cosh(Float afValue)`
- `Float Tanh(Float afValue)`
- `Float dATan2(Float afY, Float afX)`  
  Degrees.
- `Float dSinh(Float afDegrees)`
- `Float dCosh(Float afDegrees)`
- `Float dTanh(Float afDegrees)`

Algohol vectors/quaternions. NVSE writes the results into script variables named by the leading parameters; Papyrus cannot, so those parameters are dropped and the result comes back as an array (x,y,z / w,x,y,z / elevation,bank,heading). The \*Ex variants take the same arguments.

- `Float V3Length(Float afX, Float afY, Float afZ)`
- `Float[] V3Normalize(Float afX, Float afY, Float afZ)`
- `Float[] V3Crossproduct(Float afAX, Float afAY, Float afAZ, Float afBX, Float afBY, Float afBZ)`
- `Float[] QFromEuler(Float afElevation, Float afBank, Float afHeading, Bool abActor = False)`
- `Float[] QFromAxisAngle(Float afAxisX, Float afAxisY, Float afAxisZ, Float afAngle)`
- `Float[] QNormalize(Float afW, Float afX, Float afY, Float afZ)`
- `Float[] QMultQuatQuat(Float afAW, Float afAX, Float afAY, Float afAZ, Float afBW, Float afBX, Float afBY, Float afBZ)`
- `Float[] QMultQuatVector3(Float afW, Float afX, Float afY, Float afZ, Float afVX, Float afVY, Float afVZ)`
- `Float[] QToEuler(Float afW, Float afX, Float afY, Float afZ, Bool abActor = False)`
- `Float[] QInterpolate(Float afAW, Float afAX, Float afAY, Float afAZ, Float afBW, Float afBX, Float afBY, Float afBZ, Float afRatio, Bool abSlerp = False)`
- `Float[] V3NormalizeEx(Float afX, Float afY, Float afZ)`
- `Float[] V3CrossproductEx(Float afAX, Float afAY, Float afAZ, Float afBX, Float afBY, Float afBZ)`
- `Float[] QFromEulerEx(Float afElevation, Float afBank, Float afHeading, Bool abActor = False)`
- `Float[] QFromAxisAngleEx(Float afAxisX, Float afAxisY, Float afAxisZ, Float afAngle)`
- `Float[] QNormalizeEx(Float afW, Float afX, Float afY, Float afZ)`
- `Float[] QMultQuatQuatEx(Float afAW, Float afAX, Float afAY, Float afAZ, Float afBW, Float afBX, Float afBY, Float afBZ)`
- `Float[] QMultQuatVector3Ex(Float afW, Float afX, Float afY, Float afZ, Float afVX, Float afVY, Float afVZ)`
- `Float[] QToEulerEx(Float afW, Float afX, Float afY, Float afZ, Bool abActor = False)`
- `Float[] QInterpolateEx(Float afAW, Float afAX, Float afAY, Float afAZ, Float afBW, Float afBX, Float afBY, Float afBZ, Float afRatio, Bool abSlerp = False)`

## Arrays (array\_var = Int handle)

- `Int ar_Construct(String asType)`  
  New empty "array" (keys 0..n-1), "map" (numeric keys) or "stringmap" (string keys).
- `Int ar_Size(Int aiArray)`  
  Element count, or -1 when aiArray is not an array.
- `Int ar_Box(Int aiArray)`  
  xNVSE's box operator `&array`: a new StringMap whose "value" is aiArray (`*boxed` reads it back).
- `ar_Dump(Int aiArray)`  
  Prints the array to the console and FusionPapyrus.log.
- `ar_DumpID(Int aiArray)`
- `Int ar_Erase(Int aiArray, Var akKey = None, Var akHighKey = None)`  
  Erases everything (no key), one key, or the inclusive key range \[akKey, akHighKey\] (NVSE slice arr\[a:b\]). Returns the number erased, -1 on error.
- `Int ar_Sort(Int aiArray, Bool abDescending = False)`  
  New array of the values sorted; values must all be numbers, all strings or all forms, else empty.
- `Int ar_SortAlpha(Int aiArray, Bool abDescending = False)`  
  New array of the values sorted by their text (forms by name).
- `Float ar_Find(Var akValue, Int aiArray, Var akLowKey = None, Var akHighKey = None)`  
  Key of the first element equal to akValue, or ar\_BadNumericIndex.
- `String ar_FindS(Var akValue, Int aiArray)`  
  ar\_Find for StringMaps: key, or "".
- `Float ar_First(Int aiArray)`
- `Float ar_Last(Int aiArray)`
- `Float ar_Next(Int aiArray, Var akKey)`
- `Float ar_Prev(Int aiArray, Var akKey)`
- `String ar_FirstS(Int aiArray)`
- `String ar_LastS(Int aiArray)`
- `String ar_NextS(Int aiArray, Var akKey)`
- `String ar_PrevS(Int aiArray, Var akKey)`
- `Int ar_Keys(Int aiArray)`  
  New array of the keys.
- `Bool ar_HasKey(Int aiArray, Var akKey)`
- `Int ar_Copy(Int aiArray)`
- `Int ar_DeepCopy(Int aiArray)`
- `Bool ar_Resize(Int aiArray, Int aiNewSize, Var akPadding = None)`
- `Bool ar_Insert(Int aiArray, Int aiIndex, Var akValue)`
- `Bool ar_InsertRange(Int aiArray, Int aiIndex, Int aiRange)`
- `Bool ar_Append(Int aiArray, Var akValue)`
- `Int ar_List(Var akE1 = None, Var akE2 = None, Var akE3 = None, Var akE4 = None, Var akE5 = None, Var akE6 = None, Var akE7 = None, Var akE8 = None, Var akE9 = None, Var akE10 = None, Var akE11 = None, Var akE12 = None, Var akE13 = None, Var akE14 = None, Var akE15 = None, Var akE16 = None, Var akE17 = None, Var akE18 = None, Var akE19 = None, Var akE20 = None)`  
  New array of the given values (up to the last one that is not None).
- `Int ar_Map(Var akKey1, Var akValue1, Var akKey2 = None, Var akValue2 = None, Var akKey3 = None, Var akValue3 = None, Var akKey4 = None, Var akValue4 = None, Var akKey5 = None, Var akValue5 = None, Var akKey6 = None, Var akValue6 = None, Var akKey7 = None, Var akValue7 = None, Var akKey8 = None, Var akValue8 = None, Var akKey9 = None, Var akValue9 = None, Var akKey10 = None, Var akValue10 = None)`  
  New Map (numeric keys) or StringMap (string first key) from key/value pairs (NVSE "key"::value pairs; first 10).
- `Int ar_Range(Float afStart, Float afEnd, Float afStep = 1.0)`
- `Bool ar_Packed(Int aiArray)`
- `Int ar_Init(Int aiSize, Var akValue)`
- `Bool ar_DeepEquals(Int aiArray, Int aiOther)`
- `Int ar_Unique(Int aiArray)`
- `Bool ar_Exists(Int aiArray, Var akToFind)`  
  Packed arrays: the value exists; maps: the key exists.
- `Int ar_Count(Int aiArray, Var akValue)`
- `Float ar_GetNth(Int aiArray, Int aiIndex)`  
  Numeric value of the nth element (in key order); other types through ar\_Get\*At(ar\_Keys).
- `Bool ar_Cat(Int aiArray, Int aiOther, Bool abOverwrite = False)`  
  Appends aiOther to aiArray (packed) or merges its keys (maps; existing keys kept unless abOverwrite).

Fusion extensions for NVSE array syntax (arr\[key\], let, foreach).

- `Bool ar_SetAt(Int aiArray, Var akKey, Var akValue)`  
  arr\[key\] := value for numbers, strings and forms. Packed arrays take keys 0..size (size appends).
- `Bool ar_SetArrayAt(Int aiArray, Var akKey, Int aiChild)`  
  arr\[key\] := another array.
- `Float ar_GetFloatAt(Int aiArray, Var akKey)`
- `Int ar_GetIntAt(Int aiArray, Var akKey)`
- `String ar_GetStringAt(Int aiArray, Var akKey)`
- `Form ar_GetFormAt(Int aiArray, Var akKey)`
- `Int ar_GetArrayAt(Int aiArray, Var akKey)`
- `String ar_TypeAt(Int aiArray, Var akKey)`  
  NVSE TypeOf of the element: "Number", "String", "Form", "Array", "Map", "StringMap", or "" when missing.
- `Int ar_Assign(Int aiOld, Int aiNew)`  
  Assignment to a persistent array variable: var = ar\_Assign(var, newArray). Keeps aiNew alive in the co-save and lets aiOld be collected once nothing else holds it.
- `ar_Release(Int aiArray)`  
  A persistent array variable stops holding aiArray.

## Mod local data

Session only, as in NVSE. Keys are global: prefix them with the mod name.

- `Bool SetModLocalData(String asKey, Var akValue)`
- `Float GetModLocalData(String asKey)`  
  Numeric value; strings and forms through ar\_GetStringAt/ar\_GetFormAt(GetAllModLocalData(), key).
- `Bool ModLocalDataExists(String asKey)`
- `Bool RemoveModLocalData(String asKey)`
- `Int GetAllModLocalData()`  
  StringMap copy of all mod local data.
- `Int GetUserTime()`  
  StringMap of the local real-world time: Year, Month, DayOfWeek, Day, Hour, Minute, Second, Millisecond.

## Game, mods, settings

- `Int GetModIndex(String asModName)`  
  Load-order index of a plugin (254 for light plugins), or 255 when not loaded.
- `Int GetNumLoadedMods()`  
  Number of full (non-light) plugins loaded.
- `String GetNthModName(Int aiModIndex)`
- `Int GetSourceModIndex(Form akForm)`  
  Mod index of the plugin akForm comes from (254 for light plugins, 255 for created forms); -1 for None.
- `Int GetLocalRefIndex(Form akForm)`  
  FormID without its mod index (light plugins: the low 12 bits).
- `Form BuildRef(Int aiModIndex, Int aiLocalID)`  
  The form with that mod index and local ID, or None.
- `Float GetNumericGameSetting(String asName)`
- `SetNumericGameSetting(String asName, Float afValue)`  
  Integer, unsigned and bool settings take the value converted.
- `String GetStringGameSetting(String asName)`
- `Float GetNumericIniSetting(String asName)`  
  asName is "fSetting:Section".
- `SetNumericIniSetting(String asName, Float afValue)`
- `String GetStringIniSetting(String asName)`
- `SetStringIniSetting(String asName, String asValue)`
- `Int GetGridsToLoad()`

## Input

Key codes are DirectInput scan codes (256 left mouse, 257 right, 258 middle, 259-263 extra buttons).

- `Bool IsKeyPressed(Int aiKeyCode, Int aiFlags = 0)`  
  True while the key or mouse button is held and the game window has focus.
- `Int GetNumKeysPressed()`
- `Int GetKeyPress(Int aiIndex)`  
  Code of the nth key held, or -1.
- `Int GetNumMouseButtonsPressed()`
- `Int GetMouseButtonPress(Int aiIndex)`  
  Code of the nth mouse button held, or -1.
- `Int GetPressedKeys()`  
  Array of the codes of every key held.
- `TapKey(Int aiKeyCode)`  
  Sends a key (or mouse button) press and release to the game.
- `HoldKey(Int aiKeyCode)`
- `ReleaseKey(Int aiKeyCode)`
- `MenuTapKey(Int aiKeyCode)`
- `MenuHoldKey(Int aiKeyCode)`
- `MenuReleaseKey(Int aiKeyCode)`
- `Int GetControl(Int aiControl)`  
  Key bound to an NVSE control code (0 Forward ... 27 Grab, mapped to the Fallout 4 control), or 255.
- `Int GetAltControl(Int aiControl)`  
  Mouse button bound to the control (256+), or 255.
- `Bool IsControlPressed(Int aiControl, Int aiFlags = 0)`
- `TapControl(Int aiControl)`

## Forms and references

- `Int GetType(Form akForm)`  
  Fallout: New Vegas form type code of the matching record type (40 = weapon, 24 = armor, 42 = NPC ...). Fallout 4-only types return 1000 + the Fallout 4 form type.
- `Bool IsFormValid(Form akForm)`
- `Bool IsReference(Form akForm)`
- `Bool CompareNames(Form akTarget, Form akObject)`
- `Form GetOwner(ObjectReference akRef)`  
  Owning actor base or faction of the reference.
- `Form GetParentCellOwner(ObjectReference akRef)`
- `String GetRaceName(Actor akActor)`
- `String GetNameOfClass(ActorBase akBase)`
- `Int GetPerkRank(Perk akPerk, Actor akActor)`  
  Fallout 4 ranks are a chain of Perk forms (next-rank links): the number of ranks the actor has, or -1.
- `Int GetAltPerkRank(Perk akPerk, Actor akActor)`  
  Fallout 4 has no separate companion (alt) perk list: same as GetPerkRank.
- `Int GetBaseNumFactions(ActorBase akBase)`
- `Form GetBaseNthFaction(Int aiIndex, ActorBase akBase)`
- `Int GetBaseNthRank(Int aiIndex, ActorBase akBase)`
- `Int GetBaseFactions(ActorBase akBase)`  
  Array of the base's factions.
- `Int GetBaseRanks(ActorBase akBase)`  
  Array of the base's faction ranks (same order as GetBaseFactions).

## Lists

- `Int GetListForms(FormList akList)`  
  Array of the list's forms.
- `ListAddReference(FormList akList, ObjectReference akRef, Int aiIndex = -1, Bool abCheckForDuplicates = False)`  
  Adds the calling reference. Fallout 4 appends; aiIndex is ignored.
- `Form ListRemoveNthForm(FormList akList, Int aiIndex = -1)`  
  Removes the nth form (-1 = last). Fallout 4 can only remove forms that scripts added (RemoveAddedForm).

## Inventory and equipment

- `Int GetNumItems(ObjectReference akContainer)`  
  Number of distinct item types held.
- `Form GetInventoryObject(ObjectReference akContainer, Int aiIndex)`
- `Form GetEquippedObject(Actor akActor, Int aiSlot)`  
  Item in a Fallout: New Vegas equip slot, read from the nearest Fallout 4 biped slot: 0 head/10 hat -\> 30, 1 hair -\> 31, 2 upper body -\> 33, 3/4 hands -\> 34/35, 5 weapon -\> weapon, 6 Pip-Boy -\> Pip-Boy, 8 necklace/ 15 choker -\> 50, 9 headband/14 mask -\> 46, 11 eyeglasses -\> 47, 16 mouth -\> 49, 17-19 body addons -\> 54-56. Backpack, nose ring and earrings have no Fallout 4 slot: None.
- `Ammo GetPlayerCurrentAmmo()`
- `Bool GetWeaponCanUseAmmo(Ammo akAmmo, Weapon akWeapon)`  
  Fallout 4 weapons fire one ammo type.
- `Bool HasAmmoEquipped(Actor akActor, Ammo akAmmo)`
- `Bool GetEquippedWeaponCanUseAmmo(Actor akActor, Ammo akAmmo)`
- `Bool IsEquippedAmmoInList(Actor akActor, FormList akList)`
- `Bool GetEquippedWeaponUsesAmmoList(Actor akActor, FormList akList)`
- `Form PickOneOf(ObjectReference akContainer, FormList akList)`  
  A random form from akList that akContainer holds, or None.

## New Vegas systems in Fallout 4

An item argument takes a base form or a reference (its base); for weapon commands an actor means its equipped weapon.

- `Bool IsPlayable(Form akItem = None)`  
  Whether the item is playable (armor / weapon / ... not flagged Non-Playable).
- `Bool IsEquipped(ObjectReference akItem)`  
  Whether the item reference is worn by the actor whose inventory holds it.
- `Int GetWeaponType(Form akItem = None)`  
  FNV weapon type 0-13 (0-2 melee, 3/4 pistol / energy pistol, 5 rifle, 6 automatic, 7 energy rifle, 8 heavy, 9 launcher, 10 grenade, 11 mine), from Fallout 4's weapon type, WeaponType\* keywords and automatic flag.
- `Int GetWeaponAmmoUse(Form akItem = None)`  
  Rounds each shot uses (1 unless SetWeaponAmmoUse changed it).
- `Bool SetWeaponAmmoUse(Int aiUse, Form akItem = None)`  
  Rounds each shot of the weapon uses (0 = none), applied where Fallout 4 spends ammo. Saved.
- `Float GetWeaponAnimShotsPerSec(Form akItem = None)`  
  Shots per second of the weapon: attack speed over its fire seconds (else its attack delay).
- `Bool SetCurrentHealth(ObjectReference akItem, Float afHealth)`  
  Item condition: FNV's absolute health over the armor's full health (weapons: a percentage) as Fallout 4's item health (ObjectReference.GetItemHealthPercent).
- `Bool SetEquippedCurrentHealth(Actor akActor, Float afHealth, Int aiSlot)`  
  Condition of the item the actor wears in an FNV equipment slot (2 upper body, 0 head, 5 weapon, ...), as SetCurrentHealth.
- `Int GetPlayerCurrentAmmoRounds()`  
  Rounds in the player's magazine.
- `Bool SetPlayerCurrentAmmoRounds(Int aiRounds)`  
  Rounds in the player's magazine (inventory ammo unchanged).
- `Bool SetOpenKey(ObjectReference akLock, Key akKey)`  
  The key that opens the locked reference. Saved (co-save), redone after each load.
- `Bool SetRefCount(ObjectReference akRef, Int aiCount)`  
  Count of a stacked reference (1-32767).
- `Bool SetFlagsLow(Int aiFlags, Form akForm = None)`  
  Low 16 form flags of the form or reference.
- `Int GetActorBaseFlagsHigh(ActorBase akBase = None)`  
  FNV's high ACBS flags (0x400 No Knockdowns, 0x800 Not Pushable, ...). Fallout 4's ACBS has none of them, so they are what SetActorBaseFlagsHigh set (saved).
- `Bool SetActorBaseFlagsHigh(Int aiFlags, ActorBase akBase = None)`
- `ObjectReference GetCrosshairRef()`  
  The reference under the crosshair that the player would activate, None when there is none.
- `Int RemoveAllPackages(Form akActor = None)`  
  Clears the AI package list of the actor's base (or the ActorBase); returns how many were removed. Saved (co-save), redone after each load.
- `Bool IsScripted(Form akForm = None)`  
  Whether a Papyrus script is attached to the form or reference.
- `String GetScript(Form akForm = None)`  
  Name of the (first) Papyrus script attached to the form or reference, "" when none (FNV returns the SCPT form; Fallout 4 scripts are named types, not forms).
- `String RemoveScript(Form akForm = None)`  
  Detaches every Papyrus script from the form or reference (no further events); returns the first one's name.
- `Bool SetScript(String asScript, Form akForm = None)`  
  Replaces the scripts attached to the form or reference by a new instance of asScript (properties unset).
- `Bool SetWeaponLimbDamageMult(Float afMult, Form akItem = None)`  
  Multiplies the limb (crippling) damage the weapon's hits do, where Fallout 4 computes it for the hit. Saved.

3D and effect shaders

- `Update3D(ObjectReference akRef)`  
  Reloads the reference's 3D: a rebuild for actors, Disable then Enable for other references.
- `Bool HasEffectShader(ObjectReference akRef, EffectShader akShader)`  
  Whether the effect shader is playing on the reference.

UI: FNV menu tiles. Paths are FNV's ("HUDMainMenu\TFSSTimer\visible", '/' or '\'). Fusion HUD loads the menu XML a mod ships (InjectUIXML, UIO prefabs) and draws it; without Fusion HUD the setters do nothing and GetUIFloat is 0.

- `SetUIFloat(String asPath, Float afValue)`  
  Sets a tile trait (FusionHUD's FNV menu bridge). A path to a tile that is not loaded keeps the value for GetUIFloat.
- `SetUIString(String asPath, String asValue)`  
  Sets a string tile trait (FusionHUD's FNV menu bridge).
- `SetUIStringEx(String asPath, String asText)`  
  SetUIString with a format string: pass sv\_Construct(format, vars...).
- `Float GetUIFloat(String asPath)`  
  A tile trait's current value (operators evaluated); 0 for an unknown path or without Fusion HUD.
- `SetUIFloatAlt(String asPath, Float afValue)`  
  xNVSE SetUIFloatAlt: SetUIFloat without tile re-evaluation, which the bridge does not do either. A tile of another mod's HUD (EFOV's "HUDMainMenu\EFOVScope\EFOVIcon\alpha") that no loaded menu XML defines keeps only the value.
- `con_SetGameSetting(String asSetting, String asValue)`  
  The console's SetGameSetting. FNV string settings (sInventoryCaps, sNotEnoughCaps, sMerchantNoGold) relabel Fusion HUD's barter window instead: Fallout 4 has no such settings. Numeric settings are set as SetNumericGameSetting does (fBarterBuyBase / fBarterSellBase scale this barter's prices).
- `Int ReadFromJSON(String asPath, String asPointer = "", Int aiCache = 0, Int aiFlags = 0)`  
  JSON NVSE's ReadFromJSON: the JSON file (game-folder relative, "data/x.json") as array\_vars, from the JSON pointer asPointer ("" the root, "/a/0" deeper): objects are StringMaps, lists Arrays; strings and numbers are elements, true and false 1 and 0. 0 when the file or pointer is missing or the value there is not an object or list. The cache flags change nothing.

Reference walks: aiFormType 0 any, 200 any actor, 201 inventory item, else the FNV form type of the base (GetType: 24 armor, 40 weapon, 46 key, 51 projectile, ...). aiCellDepth 0 the cell, n the loaded cells within n grid steps, -1 every loaded cell (interiors: the cell). Deleted (taken) references count only with abIncludeTaken. afMaxDistance and afMaxAngle (degrees off the player's heading) \> 0 limit to what is near / in front of the player.

- `Int GetRefs(Int aiFormType = 0, Int aiCellDepth = 0, Bool abIncludeTaken = False, Float afMaxDistance = 0.0, Float afMaxAngle = 0.0, Form akBase = None)`  
  array\_var of the references around the player's cell that pass the filters.
- `Int GetRefsInCell(Cell akCell, Int aiFormType = 0, Int aiCellDepth = 0, Bool abIncludeTaken = False, Float afMaxDistance = 0.0, Float afMaxAngle = 0.0, Form akBase = None)`  
  GetRefs around akCell.
- `ObjectReference GetFirstRef(Int aiFormType = 0, Int aiCellDepth = 0, Bool abIncludeTaken = False)`  
  Starts a walk over the references around the player's cell (one walk at a time, as xNVSE) and returns the first.
- `ObjectReference GetNextRef()`  
  The next reference of the walk GetFirstRef started, None at the end.
- `Bool GetInGrid(ObjectReference akRef, Int aiCellDepth = 0, Bool abIncludeTaken = False)`  
  True when akRef is in the player's cell or a loaded cell within aiCellDepth of it.
- `Bool IsPlayerSwimming()`
- `Float GetHealth(Form akForm)`  
  Item condition: Fallout 4 keeps a fraction (ObjectReference.GetItemHealthPercent); FNV's absolute health is that fraction times the item's full health: armor its own, weapons (no Fallout 4 health) 100, so a percentage. Full health of an item (or a reference's base): armor its health, weapons 100. Actors and NPC bases: base Health.
- `Bool SetHealth(Int aiHealth, Form akForm)`  
  Sets an armor's full health, or an actor's (an NPC base's) base Health. Fallout 4 weapons have no health: False.
- `Float GetCurrentHealth(ObjectReference akRef)`  
  Condition of an item reference in absolute health (see GetHealth); an actor's current Health.
- `Float GetEquippedCurrentHealth(Actor akActor, Int aiSlot)`  
  Condition of the item worn in an FNV equipment slot (2 upper body, 0 head, 5 weapon, ...), as GetCurrentHealth; 0 when the slot is empty.
- `Int GetEquippedWeaponModFlags(Actor akActor)`  
  Weapon mods: for a weapon whose first three attach points hold one OMOD each, with the mod item as its loose mod. Flag bit N-1 = slot N's OMOD attached to the equipped weapon.
- `Bool SetEquippedWeaponModFlags(Actor akActor, Int aiFlags)`  
  Attaches / removes the slot OMODs to match aiFlags and re-equips the weapon (queued, next frame). A removed slot stays empty: the stock part comes back at a weapon workbench.
- `Bool SetWeaponCritDamage(Int aiDamage, Form akItem)`  
  FNV adds aiDamage on a critical hit; Fallout 4 adds (critical damage mult - 1) x the hit's damage. Sets the weapon's critical damage mult to 1 + aiDamage / its attack damage (1 when that is 0), the same total for a hit of the weapon's damage; set the attack damage first. akItem: a weapon, a reference (its base) or an actor (its weapon).
- `Int GetWeaponSkill(Form akItem)`  
  FNV skill actor value of the weapon (34 Energy Weapons, 38 Melee Weapons, 41 Guns, 45 Unarmed, ...), from the weapon's catalog entry; Fallout 4 weapons: Unarmed / Melee Weapons / Explosives / Energy Weapons / Guns by weapon type and keywords.

## Armor and weapon data

FNV values Fallout 4 records lack come from the catalog files Data\F4SE\Plugins\FusionPapyrus\FNVFormData\<plugin\>.json.

- `String GetBipedModelPath(Int aiPath, Form akItem = None)`  
  0/1 male/female biped model of the armor's own addon, 2/3 male/female ground model, without the fnv\ folder.
- `Form GetObjectEffect(Form akItem = None)`  
  xNVSE GetObjectEffect: the object effect (enchantment) of an armor or weapon (a reference: its base), None when it has none.
- `Float GetArmorDT(Form akItem = None)`  
  FNV damage threshold = the armor's Fallout 4 physical damage resistance (dtPhysical), point for point.
- `SetArmorDT(Float afDT, Form akItem = None)`  
  Sets that physical damage resistance to round(afDT). Runtime only, as xNVSE.
- `Int GetEquipType(Form akItem = None)`  
  xNVSE GetEquipType: the FNV equipment type code of an armor or weapon (0 big guns, 1 energy, 2 small guns, 3 melee, 4 unarmed, 5 thrown, 6 mine, 7 body wear, 8 head wear, 9 hand wear, 10 chems, 11 stimpack, 12 food, 13 alcohol), from the catalog; -1 (none) without one.
- `Int GetEquipmentSlotsMask(Form akItem = None)`  
  xNVSE GetEquipmentSlotsMask (GetESM): the FNV biped slot bitmask of an armor or armor addon (bit 2 upper body, 3 / 4 hands, 17-19 body add-ons, ...), from the catalog or SetEquipmentSlotsMask; 0 without one. Fallout 4's slots are numbered differently and are not touched.
- `SetEquipmentSlotsMask(Int aiMask, Form akItem = None)`  
  xNVSE SetEquipmentSlotsMask (SetESM): keeps the FNV slot bitmask GetEquipmentSlotsMask returns (saved in the co-save). Does not change which Fallout 4 slots the armor covers.
- `Int GetEquipmentBipedMask(Form akItem = None)`  
  xNVSE GetEquipmentBipedMask (GetEBM): the FNV armor general flags (4 has backpack, 8 medium, 32 power armor, 64 non-playable, 128 heavy), from the catalog or SetEquipmentBipedMask; 0 without one.
- `SetEquipmentBipedMask(Int aiMask, Form akItem = None)`  
  xNVSE SetEquipmentBipedMask (SetEBM): keeps the FNV general flags GetEquipmentBipedMask returns (saved in the co-save).
- `Int GetArmorAR(Form akItem = None)`  
  xNVSE GetArmorAR (GetArmorArmorRating): the FNV armor rating in hundredths (scripts multiply by 0.01), from the catalog or SetArmorAR; 0 without one. Fallout 4 armor has no armor rating: damage resistance is GetArmorDT.
- `SetArmorAR(Int aiRating, Form akItem = None)`  
  xNVSE SetArmorAR (SetArmorArmorRating): keeps the FNV armor rating GetArmorAR returns (saved in the co-save).
- `Int GetWeaponFlags1(Form akItem = None)`  
  xNVSE GetWeaponFlags1: the FNV DNAM Flags1 byte (1 ignores normal weapon resistance, 2 automatic, 4 has scope, 8 can't drop, 16 hide backpack, 32 embedded, 64 don't use 1st person IS anims, 128 non-playable) - the Fallout 4 flag where Fallout 4 has one, else the catalog's value or what SetWeaponFlags1 / SetWeaponFlag kept. An actor means its weapon.
- `Int GetWeaponFlags2(Form akItem = None)`  
  xNVSE GetWeaponFlags2: the FNV DNAM Flags2 word (bits as FNV: 0 player only .. 12 scope has night vision, 13 scope from mod), read as GetWeaponFlags1.
- `SetWeaponFlags1(Int aiFlags, Form akItem = None)`  
  Keeps aiFlags as the weapon's FNV Flags1 and writes the bits Fallout 4 has a weapon flag for to the Fallout 4 weapon. Session and co-save; instances made earlier keep their own flags.
- `SetWeaponFlags2(Int aiFlags, Form akItem = None)`  
  As SetWeaponFlags1, for Flags2.
- `SetWeaponFlag(Int aiFlag, Int aiValue, Form akItem)`  
  ShowOff SetWeaponFlag: sets (non-zero) or clears one FNV weapon flag - 0-7 Flags1 bits, 8+ Flags2 bits (as WeaponHasFlag), through SetWeaponFlags1 / 2.
- `Float GetExplosionHitDamage()`  
  ShowOff GetExplosionHitDamage: the damage of the latest explosion hit, for a SetEventHandler "ShowOff:OnExplosionHit" handler (hit actor, source).
- `SetExplosionHitDamage(Float afDamage)`  
  ShowOff SetExplosionHitDamage: changes that hit's damage. Fallout 4 reports the hit after applying it, so the difference is restored to (or taken from) the target's health when the handler runs. Without a living target it only changes what GetExplosionHitDamage returns.
- `Int GetWeaponReloadAnim(Form akItem = None)`  
  FNV reload animation 0-22 (A-S, W, X, Y, Z) from the catalog; 0 without one. An actor means its weapon.
- `Int GetWeaponAttackAnimation(Form akItem = None)`  
  xNVSE's attack animation index (0 default, 1-6 Attack3-8, 7 left, 8 loop, 9 right, ...) of the catalog's FNV value; 0 without one.
- `Float GetWeaponSightFOV(Form akItem = None)`  
  FNV sight FOV in degrees: the catalog's, or the weapon zoom's FOV multiplier x fDefaultWorldFOV once set.
- `SetWeaponSightFOV(Float afFOV, Form akItem = None)`  
  Gives the weapon its own zoom data with FOV multiplier afFOV / fDefaultWorldFOV. Session only; weapon instances made earlier keep theirs.
- `String GetScopeModelPath(Form akItem = None)`  
  The weapon's FNV scope model: the set one, else the catalog's. Fallout 4 scopes are zoom overlays (ScopeMenu), so the path is data for scripts and HUD code.
- `SetScopeModelPath(String asPath, Form akItem = None)`  
  Session only.
- `String CompileScript(String asPath)`  
  The UDF script ported from a script file under Data\nvse\plugins\scripts\ ("EFOV\EFOV\_SC2.txt" -\> "FNVUDF:EFOV\_EFOV\_SC2"); "" when there is none. Call on it runs that script's Call.

Game load state and event handlers

- `Int GetGameLoaded(String asScript)`  
  1 the first time asScript (a script name) asks after each game load or new game, else 0.
- `Int GetGameRestarted(String asScript)`  
  1 the first time asScript (a script name) asks in this game session, else 0.
- `Bool SetEventHandler(String asEvent, String asUdf, Form akFirst = None, Form akSecond = None)`  
  Runs the Global function Call() of the script asUdf on each asEvent: OnHit (target, attacker), OnDeath (killed, killer), OnActorUnequip (actor, item), LoadGame (save name), OnCellEnter (cell), OnControlDown:\<code\> / OnControlUp:\<code\> (FNV control code). akFirst/akSecond keep only events whose first/second argument is that form. Session only, as in xNVSE.
- `Bool RemoveEventHandler(String asEvent, String asUdf, Form akFirst = None, Form akSecond = None)`  
  Removes asUdf's asEvent handlers; with filters, only the handlers registered with those filters.
- `Float GetInventoryItemHealth(ObjectReference akContainer, Form akItem)`  
  FNV current health of akItem in akContainer: the worn stack, else the first, as its health fraction times the armor's full health (100 for other items).
- `Bool SetInventoryItemHealth(ObjectReference akContainer, Form akItem, Float afHealth)`  
  Sets the worn stacks of akItem in akContainer (else its first stack) to FNV health afHealth, as GetInventoryItemHealth reads it.
- `Float GetVariable(Form akForm, String asName)`  
  xNVSE GetVariable: the numeric variable asName of a script on akForm (a reference or quest), 0 when it has none.
- `Bool SetVariable(Form akForm, String asName, Float afValue)`  
  xNVSE SetVariable: sets the numeric variable asName of a script on akForm; False when it has none.
- `Bool HasVariable(Form akForm, String asName)`  
  xNVSE HasVariable: whether a script on akForm declares a variable asName.
- `Form GetVariableForm(Form akForm, String asName)`  
  xNVSE GetRefVariable: the reference/form variable asName of a script on akForm, None when it has none or it is unset.
- `Bool SetVariableForm(Form akForm, String asName, Form akValue)`  
  Sets the reference/form variable asName of a script on akForm; False when it has none or akValue is not of the variable's declared type. None clears it.
- `DispatchEventAlt(String asEvent)`  
  xNVSE DispatchEventAlt: runs the handlers SetEventHandler registered for the mod-defined event asEvent, without arguments.
- `Int WeaponHasFlag(Int aiFlag, Form akWeapon)`  
  ShowOff NVSE WeaponHasFlag: whether akWeapon (a reference: its base) has FNV weapon flag aiFlag (0-7 DNAM Flags1, 8+ Flags2), read from the Fallout 4 flag of the same meaning. Flags Fallout 4 lacks (Don't Use 1st/3rd Person IS Animations, Override - Action Points / Damage to Weapon Mult, Short/Long Burst, Rumble Alternate, Scope has NightVision, Scope from Mod) return 0.
- `Float GetINIFloatOrDefault_Cached(String asSectionKey, String asFile = "", Float afDefault = 0.0)`  
  ShowOff NVSE: the number at asSectionKey ("Section:Key") in Data\config\<asFile\> (".ini" added when it has no extension), afDefault when the file or key is missing. Files are read when called, not cached.
- `Float GetINIFloat_Cached(String asSectionKey, String asFile = "", Float afDefault = 0.0)`  
  ShowOff's alias of GetINIFloatOrDefault\_Cached.
- `String GetINIStringOrDefault_Cached(String asSectionKey, String asFile = "", String asDefault = "")`  
  ShowOff NVSE: the text at asSectionKey in Data\config\<asFile\>, asDefault when the file or key is missing.
- `String GetINIString_Cached(String asSectionKey, String asFile = "", String asDefault = "")`  
  ShowOff's alias of GetINIStringOrDefault\_Cached.
- `Bool ClearFileCacheShowOff(String asFile, Int aiMode)`  
  ShowOff NVSE: drops a cached INI (aiMode 0) or JSON (1) file. Fusion caches neither, so the next read already sees the file; returns whether the INI file exists.

## Weapon and list commands

Repair lists and weapon skills are Fusion:Store values (mod "FNVFormData", owner = the base item) that other plugins read.

- `Bool SetRepairList(FormList akList, Form akItem)`  
  xNVSE SetRepairList: akItem (a reference: its base; an actor: its weapon) is repaired with the forms of akList. B21 CND reads it through the FusionPapyrus\_GetRepairList export.
- `Bool SetWeaponSkill(Int aiSkill, Form akItem)`  
  xNVSE SetWeaponSkill: the FNV skill actor value (32 Barter .. 45 Unarmed) of akItem (a reference: its base; an actor: its weapon). GetWeaponSkill returns it; a skill mod reads it through the FusionPapyrus\_GetWeaponSkill export.
- `Bool SetWeaponRequiredSkill(Int aiSkill, Form akItem)`  
  xNVSE SetWeaponRequiredSkill: the skill requirement of akItem (a reference: its base; an actor: its weapon). A skill mod reads it through the FusionPapyrus\_GetWeaponRequiredSkill export.
- `Int ListRemoveForm(FormList akList, Form akForm)`  
  xNVSE ListRemoveForm: removes akForm from akList, a record entry or a script-added one; the index it had, -1 when absent.
- `Bool ListRemoveBaseForm(FormList akList, Form akForm)`  
  Removes akForm from akList's record entries (FormList.RemoveAddedForm only drops script-added forms).

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Int GetNVSEVersion()`: returns `6`  
  The xNVSE version whose commands this script covers (6.4.9).
- `Int GetNVSERevision()`: returns `4`
- `Int GetNVSEBeta()`: returns `9`
- `Int GetFOSEVersion()`: returns `1`  
  xFOSE (Fallout 3) commands xNVSE dropped, for scripts ported from Fallout 3; the rest of xFOSE is xNVSE's under the same names. The xFOSE version whose commands this script covers (1.3.2).
- `Int GetFOSERevision()`: returns `3`
- `Int GetFOSEBeta()`: returns `2`
- `String ar_BadStringIndex()`: returns `""`
- `Float ar_BadNumericIndex()`: returns `-99999.0`
- `Int ar_Null()`: returns `0`
- `Float StewieGetValue(String asKey)`: returns `0.0`  
  Stewie's Tweaks StewieGetValue("Key:Section"): the setting's value. Stewie's Tweaks is a Fallout New Vegas plugin with no Fallout 4 counterpart, so every setting reads 0 (off), as when the plugin is not installed.
