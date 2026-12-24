Scriptname Fusion:Store Native Hidden
{Persistent key-value storage in the FusionPapyrus co-save (FusionPapyrus.dll).
Every call names its mod (asMod: use your plugin or mod name, so mods never collide) and an owner form
(akOwner = None for global data; a reference, actor or any form for data attached to it). Keys, map keys and
string comparisons are case-insensitive. abSession = True uses a separate store that is never saved and is
cleared on every load and new game.
Data on a form disappears when the form's plugin is removed, or when a form created in game is deleted.
Limits: names and keys 256 bytes, strings 64 KiB, 65536 entries per list or map, 65536 keys per owner.
Setters return False when a limit is hit or the key holds another kind (value / list / map / int map).
Readers without an aDefault return 0, 0.0, "", None, False or an empty array when there is nothing to read.}

; GetType values: 0 none, 1 Int, 2 Float, 3 String, 4 Form, 5 list, 6 map, 7 int map.

; ---------------------------------------------------------------------------------------------------------
; Keys
; ---------------------------------------------------------------------------------------------------------

Bool Function HasKey(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
Int Function GetType(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
{TypeNone when the key is missing.}
Bool Function Remove(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
Function Clear(String asMod, Form akOwner, Bool abSession = False) Native Global
{Removes every key of this owner in this mod.}
Function ClearMod(String asMod, Bool abSession = False) Native Global
{Removes everything this mod stored, global and on every form.}
String[] Function GetKeys(String asMod, Form akOwner, Bool abSession = False) Native Global
Form[] Function GetOwners(String asMod, Bool abSession = False) Native Global
{Forms (currently loaded) that hold data for this mod; global data is not listed.}


; ---------------------------------------------------------------------------------------------------------
; Single values (Int and Float convert into each other; GetX returns aDefault for a missing key or another type)
; ---------------------------------------------------------------------------------------------------------

Bool Function SetInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abSession = False) Native Global
Int Function GetInt(String asMod, Form akOwner, String asKey, Int aDefault = 0, Bool abSession = False) Native Global
Bool Function SetFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abSession = False) Native Global
Float Function GetFloat(String asMod, Form akOwner, String asKey, Float aDefault = 0.0, Bool abSession = False) Native Global
Bool Function SetString(String asMod, Form akOwner, String asKey, String asValue, Bool abSession = False) Native Global
String Function GetString(String asMod, Form akOwner, String asKey, String aDefault = "", Bool abSession = False) Native Global
Bool Function SetForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abSession = False) Native Global
Form Function GetForm(String asMod, Form akOwner, String asKey, Form aDefault = None, Bool abSession = False) Native Global

; ---------------------------------------------------------------------------------------------------------
; Lists (one list per key; elements of any type; indices from 0)
; ---------------------------------------------------------------------------------------------------------

Int Function ListCount(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
Bool Function ListRemoveAt(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False) Native Global
Bool Function ListClear(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
{Removes the list (the key).}

Bool Function ListAddInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abSession = False) Native Global
{Appends; creates the list.}
Int Function ListGetInt(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False) Native Global
Bool Function ListSetInt(String asMod, Form akOwner, String asKey, Int aiIndex, Int aiValue, Bool abSession = False) Native Global
Int Function ListRemoveInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abAll = False, Bool abSession = False) Native Global
{Removes the first match (every match with abAll); returns how many were removed.}
Int Function ListFindInt(String asMod, Form akOwner, String asKey, Int aiValue, Bool abSession = False) Native Global
{Index of the first match, or -1.}
Int[] Function ListToArrayInt(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global

Bool Function ListAddFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abSession = False) Native Global
Float Function ListGetFloat(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False) Native Global
Bool Function ListSetFloat(String asMod, Form akOwner, String asKey, Int aiIndex, Float afValue, Bool abSession = False) Native Global
Int Function ListRemoveFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abAll = False, Bool abSession = False) Native Global
Int Function ListFindFloat(String asMod, Form akOwner, String asKey, Float afValue, Bool abSession = False) Native Global
Float[] Function ListToArrayFloat(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global

Bool Function ListAddString(String asMod, Form akOwner, String asKey, String asValue, Bool abSession = False) Native Global
String Function ListGetString(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False) Native Global
Bool Function ListSetString(String asMod, Form akOwner, String asKey, Int aiIndex, String asValue, Bool abSession = False) Native Global
Int Function ListRemoveString(String asMod, Form akOwner, String asKey, String asValue, Bool abAll = False, Bool abSession = False) Native Global
Int Function ListFindString(String asMod, Form akOwner, String asKey, String asValue, Bool abSession = False) Native Global
String[] Function ListToArrayString(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global

Bool Function ListAddForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abSession = False) Native Global
Form Function ListGetForm(String asMod, Form akOwner, String asKey, Int aiIndex, Bool abSession = False) Native Global
Bool Function ListSetForm(String asMod, Form akOwner, String asKey, Int aiIndex, Form akValue, Bool abSession = False) Native Global
Int Function ListRemoveForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abAll = False, Bool abSession = False) Native Global
Int Function ListFindForm(String asMod, Form akOwner, String asKey, Form akValue, Bool abSession = False) Native Global
Form[] Function ListToArrayForm(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global

; ---------------------------------------------------------------------------------------------------------
; String-keyed maps (one map per key)
; ---------------------------------------------------------------------------------------------------------

Bool Function MapHasKey(String asMod, Form akOwner, String asKey, String asMapKey, Bool abSession = False) Native Global
Bool Function MapRemove(String asMod, Form akOwner, String asKey, String asMapKey, Bool abSession = False) Native Global
Int Function MapCount(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
String[] Function MapKeys(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
Bool Function MapClear(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global

Bool Function MapSetInt(String asMod, Form akOwner, String asKey, String asMapKey, Int aiValue, Bool abSession = False) Native Global
Int Function MapGetInt(String asMod, Form akOwner, String asKey, String asMapKey, Int aDefault = 0, Bool abSession = False) Native Global
Bool Function MapSetFloat(String asMod, Form akOwner, String asKey, String asMapKey, Float afValue, Bool abSession = False) Native Global
Float Function MapGetFloat(String asMod, Form akOwner, String asKey, String asMapKey, Float aDefault = 0.0, Bool abSession = False) Native Global
Bool Function MapSetString(String asMod, Form akOwner, String asKey, String asMapKey, String asValue, Bool abSession = False) Native Global
String Function MapGetString(String asMod, Form akOwner, String asKey, String asMapKey, String aDefault = "", Bool abSession = False) Native Global
Bool Function MapSetForm(String asMod, Form akOwner, String asKey, String asMapKey, Form akValue, Bool abSession = False) Native Global
Form Function MapGetForm(String asMod, Form akOwner, String asKey, String asMapKey, Form aDefault = None, Bool abSession = False) Native Global

; ---------------------------------------------------------------------------------------------------------
; Int-keyed maps (one map per key; keys enumerate in ascending order)
; ---------------------------------------------------------------------------------------------------------

Bool Function IntMapHasKey(String asMod, Form akOwner, String asKey, Int aiMapKey, Bool abSession = False) Native Global
Bool Function IntMapRemove(String asMod, Form akOwner, String asKey, Int aiMapKey, Bool abSession = False) Native Global
Int Function IntMapCount(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
Int[] Function IntMapKeys(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global
Bool Function IntMapClear(String asMod, Form akOwner, String asKey, Bool abSession = False) Native Global

Bool Function IntMapSetInt(String asMod, Form akOwner, String asKey, Int aiMapKey, Int aiValue, Bool abSession = False) Native Global
Int Function IntMapGetInt(String asMod, Form akOwner, String asKey, Int aiMapKey, Int aDefault = 0, Bool abSession = False) Native Global
Bool Function IntMapSetFloat(String asMod, Form akOwner, String asKey, Int aiMapKey, Float afValue, Bool abSession = False) Native Global
Float Function IntMapGetFloat(String asMod, Form akOwner, String asKey, Int aiMapKey, Float aDefault = 0.0, Bool abSession = False) Native Global
Bool Function IntMapSetString(String asMod, Form akOwner, String asKey, Int aiMapKey, String asValue, Bool abSession = False) Native Global
String Function IntMapGetString(String asMod, Form akOwner, String asKey, Int aiMapKey, String aDefault = "", Bool abSession = False) Native Global
Bool Function IntMapSetForm(String asMod, Form akOwner, String asKey, Int aiMapKey, Form akValue, Bool abSession = False) Native Global
Form Function IntMapGetForm(String asMod, Form akOwner, String asKey, Int aiMapKey, Form aDefault = None, Bool abSession = False) Native Global
