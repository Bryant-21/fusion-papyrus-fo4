# Fusion:Json

JSON files (read/write) and TOML files (read-only) under the game's Data folder (FusionPapyrus.dll). asFile is relative to Data and ends in .json or .toml, e.g. "F4SE/Plugins/MyMod/settings.json"; absolute paths, drive letters, ':' and '..' are refused. A file is loaded on first use and kept in memory until Unload; changes reach the disk only on Save. asPath addresses a value: object keys split by '.', array indices in brackets ("a.b\[2\].c"); "" is the root. Set creates missing objects and arrays on the way (an index may append, not skip). Forms are stored as "Plugin.esp|0x123" (the form ID inside its plugin); a form created in game cannot be stored. TOML files and JSON files that failed to parse are read-only. Limits: 16 MiB per file, 256 open files. Setters and Save return False when the write is refused; readers without an aDefault return 0, "", False or an empty array.

28 functions.

GetType values: 0 missing, 1 null, 2 Bool, 3 Int, 4 Float, 5 String, 6 array, 7 object.

## Files

- `Bool Load(String asFile)`  
  (Re)reads the file, dropping unsaved changes. True when it exists and parsed.
- `Bool Save(String asFile)`  
  Writes the file (JSON only), creating its folders.
- `Unload(String asFile, Bool abSave = False)`
- `String GetErrors(String asFile)`  
  The parse or save error of a loaded file, or "".
- `Bool FileExists(String asFile)`

## Paths

- `Bool HasPath(String asFile, String asPath)`
- `Int GetType(String asFile, String asPath)`
- `Bool RemovePath(String asFile, String asPath)`
- `Int Count(String asFile, String asPath)`  
  Elements of an array or keys of an object; 0 otherwise.
- `String[] GetKeys(String asFile, String asPath)`

## Values

GetX returns aDefault for a missing path or another type; numbers and Bools convert

- `Int GetInt(String asFile, String asPath, Int aDefault = 0)`
- `Bool SetInt(String asFile, String asPath, Int aiValue)`
- `Float GetFloat(String asFile, String asPath, Float aDefault = 0.0)`
- `Bool SetFloat(String asFile, String asPath, Float afValue)`
- `String GetString(String asFile, String asPath, String aDefault = "")`
- `Bool SetString(String asFile, String asPath, String asValue)`
- `Form GetForm(String asFile, String asPath, Form aDefault = None)`
- `Bool SetForm(String asFile, String asPath, Form akValue)`
- `Bool GetBool(String asFile, String asPath, Bool aDefault = False)`
- `Bool SetBool(String asFile, String asPath, Bool abValue)`

## Arrays

- `Int[] GetIntArray(String asFile, String asPath)`
- `Bool SetIntArray(String asFile, String asPath, Int[] akValues)`
- `Float[] GetFloatArray(String asFile, String asPath)`
- `Bool SetFloatArray(String asFile, String asPath, Float[] akValues)`
- `String[] GetStringArray(String asFile, String asPath)`
- `Bool SetStringArray(String asFile, String asPath, String[] akValues)`
- `Form[] GetFormArray(String asFile, String asPath)`
- `Bool SetFormArray(String asFile, String asPath, Form[] akValues)`
