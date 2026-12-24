Scriptname Fusion:Json Native Hidden
{JSON files (read/write) and TOML files (read-only) under the game's Data folder (FusionPapyrus.dll). asFile is relative to Data and ends in .json or .toml, e.g.
"F4SE/Plugins/MyMod/settings.json"; absolute paths, drive letters, ':' and '..' are refused. A file is
loaded on first use and kept in memory until Unload; changes reach the disk only on Save.
asPath addresses a value: object keys split by '.', array indices in brackets ("a.b[2].c"); "" is the root.
Set creates missing objects and arrays on the way (an index may append, not skip). Forms are stored as
"Plugin.esp|0x123" (the form ID inside its plugin); a form created in game cannot be stored.
TOML files and JSON files that failed to parse are read-only. Limits: 16 MiB per file, 256 open files.
Setters and Save return False when the write is refused; readers without an aDefault return 0, "", False or an empty array.}

; GetType values: 0 missing, 1 null, 2 Bool, 3 Int, 4 Float, 5 String, 6 array, 7 object.

; ---------------------------------------------------------------------------------------------------------
; Files
; ---------------------------------------------------------------------------------------------------------

Bool Function Load(String asFile) Native Global
{(Re)reads the file, dropping unsaved changes. True when it exists and parsed.}
Bool Function Save(String asFile) Native Global
{Writes the file (JSON only), creating its folders.}
Function Unload(String asFile, Bool abSave = False) Native Global
String Function GetErrors(String asFile) Native Global
{The parse or save error of a loaded file, or "".}
Bool Function FileExists(String asFile) Native Global

; ---------------------------------------------------------------------------------------------------------
; Paths
; ---------------------------------------------------------------------------------------------------------

Bool Function HasPath(String asFile, String asPath) Native Global
Int Function GetType(String asFile, String asPath) Native Global
Bool Function RemovePath(String asFile, String asPath) Native Global
Int Function Count(String asFile, String asPath) Native Global
{Elements of an array or keys of an object; 0 otherwise.}
String[] Function GetKeys(String asFile, String asPath) Native Global

; ---------------------------------------------------------------------------------------------------------
; Values (GetX returns aDefault for a missing path or another type; numbers and Bools convert)
; ---------------------------------------------------------------------------------------------------------

Int Function GetInt(String asFile, String asPath, Int aDefault = 0) Native Global
Bool Function SetInt(String asFile, String asPath, Int aiValue) Native Global
Float Function GetFloat(String asFile, String asPath, Float aDefault = 0.0) Native Global
Bool Function SetFloat(String asFile, String asPath, Float afValue) Native Global
String Function GetString(String asFile, String asPath, String aDefault = "") Native Global
Bool Function SetString(String asFile, String asPath, String asValue) Native Global
Form Function GetForm(String asFile, String asPath, Form aDefault = None) Native Global
Bool Function SetForm(String asFile, String asPath, Form akValue) Native Global
Bool Function GetBool(String asFile, String asPath, Bool aDefault = False) Native Global
Bool Function SetBool(String asFile, String asPath, Bool abValue) Native Global

; ---------------------------------------------------------------------------------------------------------
; Arrays
; ---------------------------------------------------------------------------------------------------------

Int[] Function GetIntArray(String asFile, String asPath) Native Global
Bool Function SetIntArray(String asFile, String asPath, Int[] akValues) Native Global
Float[] Function GetFloatArray(String asFile, String asPath) Native Global
Bool Function SetFloatArray(String asFile, String asPath, Float[] akValues) Native Global
String[] Function GetStringArray(String asFile, String asPath) Native Global
Bool Function SetStringArray(String asFile, String asPath, String[] akValues) Native Global
Form[] Function GetFormArray(String asFile, String asPath) Native Global
Bool Function SetFormArray(String asFile, String asPath, Form[] akValues) Native Global
