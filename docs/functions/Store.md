# Fusion:Store

Persistent key-value storage in the FusionPapyrus co-save (FusionPapyrus.dll). Every call names its mod (asMod: use your plugin or mod name, so mods never collide) and an owner form (akOwner = None for global data; a reference, actor or any form for data attached to it). Keys, map keys and string comparisons are case-insensitive. abSession = True uses a separate store that is never saved and is cleared on every load and new game. Data on a form disappears when the form's plugin is removed, or when a form created in game is deleted. Limits: names and keys 256 bytes, strings 64 KiB, 65536 entries per list or map, 65536 keys per owner. Setters return False when a limit is hit or the key holds another kind (value / list / map / int map). Readers without an aDefault return 0, 0.0, "", None, False or an empty array when there is nothing to read.

68 functions.

GetType values: 0 none, 1 Int, 2 Float, 3 String, 4 Form, 5 list, 6 map, 7 int map.

## Keys

- `Bool HasKey(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Int GetType(String asMod, Form akOwner, String asKey, Bool abSession = False)`  
  TypeNone when the key is missing.
- `Bool Remove(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Clear(String asMod, Form akOwner, Bool abSession = False)`  
  Removes every key of this owner in this mod.
- `ClearMod(String asMod, Bool abSession = False)`  
  Removes everything this mod stored, global and on every form.
- `String[] GetKeys(String asMod, Form akOwner, Bool abSession = False)`
- `Form[] GetOwners(String asMod, Bool abSession = False)`  
  Forms (currently loaded) that hold data for this mod; global data is not listed.

## Single values

Int and Float convert into each other; GetX returns aDefault for a missing key or another type

- `Bool SetInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abSession = False)`
- `Int GetInt(String asMod, Form akOwner, String asKey, Int aDefault = 0, Bool abSession = False)`
- `Bool SetFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abSession = False)`
- `Float GetFloat(String asMod, Form akOwner, String asKey, Float aDefault = 0.0, Bool abSession = False)`
- `Bool SetString(String asMod, Form akOwner, String asKey, String asValue, Bool abSession = False)`
- `String GetString(String asMod, Form akOwner, String asKey, String aDefault = "", Bool abSession = False)`
- `Bool SetForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abSession = False)`
- `Form GetForm(String asMod, Form akOwner, String asKey, Form aDefault = None, Bool abSession = False)`

## Lists

One list per key; elements of any type; indices from 0

- `Int ListCount(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool ListRemoveAt(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False)`
- `Bool ListClear(String asMod, Form akOwner, String asKey, Bool abSession = False)`  
  Removes the list (the key).
- `Bool ListAddInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abSession = False)`  
  Appends; creates the list.
- `Int ListGetInt(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False)`
- `Bool ListSetInt(String asMod, Form akOwner, String asKey, Int aiIndex, Int aiValue, Bool abSession = False)`
- `Int ListRemoveInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abAll = False, Bool abSession = False)`  
  Removes the first match (every match with abAll); returns how many were removed.
- `Int ListFindInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abSession = False)`  
  Index of the first match, or -1.
- `Int[] ListToArrayInt(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool ListAddFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abSession = False)`
- `Float ListGetFloat(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False)`
- `Bool ListSetFloat(String asMod, Form akOwner, String asKey, Int aiIndex, Float afValue, Bool abSession = False)`
- `Int ListRemoveFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abAll = False, Bool abSession = False)`
- `Int ListFindFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abSession = False)`
- `Float[] ListToArrayFloat(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool ListAddString(String asMod, Form akOwner, String asKey, String asValue, Bool abSession = False)`
- `String ListGetString(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False)`
- `Bool ListSetString(String asMod, Form akOwner, String asKey, Int aiIndex, String asValue, Bool abSession = False)`
- `Int ListRemoveString(String asMod, Form akOwner, String asKey, String asValue, Bool abAll = False, Bool abSession = False)`
- `Int ListFindString(String asMod, Form akOwner, String asKey, String asValue, Bool abSession = False)`
- `String[] ListToArrayString(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool ListAddForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abSession = False)`
- `Form ListGetForm(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False)`
- `Bool ListSetForm(String asMod, Form akOwner, String asKey, Int aiIndex, Form akValue, Bool abSession = False)`
- `Int ListRemoveForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abAll = False, Bool abSession = False)`
- `Int ListFindForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abSession = False)`
- `Form[] ListToArrayForm(String asMod, Form akOwner, String asKey, Bool abSession = False)`

## String-keyed maps (one map per key)

- `Bool MapHasKey(String asMod, Form akOwner, String asKey, String asMapKey, Bool abSession = False)`
- `Bool MapRemove(String asMod, Form akOwner, String asKey, String asMapKey, Bool abSession = False)`
- `Int MapCount(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `String[] MapKeys(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool MapClear(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool MapSetInt(String asMod, Form akOwner, String asKey, String asMapKey, Int aiValue, Bool abSession = False)`
- `Int MapGetInt(String asMod, Form akOwner, String asKey, String asMapKey, Int aDefault = 0, Bool abSession = False)`
- `Bool MapSetFloat(String asMod, Form akOwner, String asKey, String asMapKey, Float afValue, Bool abSession = False)`
- `Float MapGetFloat(String asMod, Form akOwner, String asKey, String asMapKey, Float aDefault = 0.0, Bool abSession = False)`
- `Bool MapSetString(String asMod, Form akOwner, String asKey, String asMapKey, String asValue, Bool abSession = False)`
- `String MapGetString(String asMod, Form akOwner, String asKey, String asMapKey, String aDefault = "", Bool abSession = False)`
- `Bool MapSetForm(String asMod, Form akOwner, String asKey, String asMapKey, Form akValue, Bool abSession = False)`
- `Form MapGetForm(String asMod, Form akOwner, String asKey, String asMapKey, Form aDefault = None, Bool abSession = False)`

## Int-keyed maps

One map per key; keys enumerate in ascending order

- `Bool IntMapHasKey(String asMod, Form akOwner, String asKey, Int aiMapKey, Bool abSession = False)`
- `Bool IntMapRemove(String asMod, Form akOwner, String asKey, Int aiMapKey, Bool abSession = False)`
- `Int IntMapCount(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Int[] IntMapKeys(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool IntMapClear(String asMod, Form akOwner, String asKey, Bool abSession = False)`
- `Bool IntMapSetInt(String asMod, Form akOwner, String asKey, Int aiMapKey, Int aiValue, Bool abSession = False)`
- `Int IntMapGetInt(String asMod, Form akOwner, String asKey, Int aiMapKey, Int aDefault = 0, Bool abSession = False)`
- `Bool IntMapSetFloat(String asMod, Form akOwner, String asKey, Int aiMapKey, Float afValue, Bool abSession = False)`
- `Float IntMapGetFloat(String asMod, Form akOwner, String asKey, Int aiMapKey, Float aDefault = 0.0, Bool abSession = False)`
- `Bool IntMapSetString(String asMod, Form akOwner, String asKey, Int aiMapKey, String asValue, Bool abSession = False)`
- `String IntMapGetString(String asMod, Form akOwner, String asKey, Int aiMapKey, String aDefault = "", Bool abSession = False)`
- `Bool IntMapSetForm(String asMod, Form akOwner, String asKey, Int aiMapKey, Form akValue, Bool abSession = False)`
- `Form IntMapGetForm(String asMod, Form akOwner, String asKey, Int aiMapKey, Form aDefault = None, Bool abSession = False)`
