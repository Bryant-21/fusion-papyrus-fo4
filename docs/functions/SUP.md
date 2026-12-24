# Fusion:SUP

SUP NVSE plugin script functions for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas. Functions keep their SUP name, parameter order and return value, with the Fusion:NVSE rules:

- A reference-calling command (ref.Command) becomes a global taking the reference first.
- string\_var is a plain Papyrus String; array\_var is an Int handle into the Fusion:NVSE array store.
- Output script variables (GetMousePosition x y, GetCalculatedPos x y, ...) become a returned Float array, in parameter order, and leave the parameter list.
- File names are relative to the game folder (where Fallout4.exe is); drives, roots and ".." are refused. Functions marked Native need FusionPapyrus.dll; the rest are plain Papyrus over Fallout 4.

31 working functions, and 1 that only return a fixed value ([listed at the end](#placeholders)).

## Math

- `Float Round(Float afValue)`  
  Nearest whole number, halves away from zero.
- `Float RoundAlt(Float afValue, Int aiPrecision = 0, Int aiRound = 0)`  
  afValue cut to aiPrecision decimals: truncated, or rounded half up when aiRound is 1.
- `Bool IsNumberNAN(Float afValue)`  
  Whether afValue is NaN. (SUP returned NaN when called without an argument; Papyrus has no such call.)
- `Float GetDistanceBetweenPoints(Float afX1, Float afY1, Float afZ1, Float afX2, Float afY2, Float afZ2)`  
  Distance between two points.
- `Float GetHeadingAngleBetweenPoints(Float afX, Float afY, Float afHeading, Float afTargetX, Float afTargetY)`  
  Angle (-180..180) from heading afHeading at (x, y) to the target point.
- `Float GetHeadingAngleAlt(Float afX, Float afY, Float afHeading, ObjectReference akTarget)`  
  GetHeadingAngleBetweenPoints to akTarget's position.
- `Float[] GetCalculatedPos(ObjectReference akRef, Float afAngle, Float afDistance)`  
  \[X, Y\] afDistance from akRef along game angle afAngle (degrees, 0 = north).
- `Float[] GetCalculatedPosAlt(Float afAngle, Float afDistance, Float afX, Float afY)`  
  \[X, Y\] afDistance from (afX, afY) along game angle afAngle (degrees).
- `Float[] GetCalculatedPosFrame(Float afX, Float afY, Float afZ, Float afEndX, Float afEndY, Float afEndZ, Float afFrames)`  
  \[X, Y, Z\] one step of afFrames from the start point toward the end point.

## Files and INI

- `Int GetFileSize(String asPath)`  
  Size in bytes of a file under the game folder, -1 when missing or refused.
- `Float ReadINIFloatFromFile(String asPath, String asSection, String asKey)`  
  Number at \[asSection\] asKey of an INI file under the game folder, 0 when missing.
- `Float ReadINIFloatFromFileAlt(String asPath, String asSection, String asKey)`  
  ReadINIFloatFromFile, but NaN when the file, key or number is missing (test with IsNumberNAN).
- `String ReadINIStringFromFile(String asPath, String asSection, String asKey)`  
  Text at \[asSection\] asKey of an INI file under the game folder, "" when missing.
- `Int ReadINISectionsFromFile(String asPath)`  
  Array of the INI file's section names, in file order.
- `Int ReadINISectionKeysFromFile(String asPath, String asSection)`  
  Array of the key names in \[asSection\], in file order.
- `Int GetFileTime(String asPath, Int aiWhich)`  
  StringMap Year, Month, Day, Hour, Minute (zero-padded strings, local time) of the file's creation (0), last access (1) or last write (other); empty when missing.
- `String GetFileTimeSTR(String asPath, Int aiWhich, Int aiFormat = 0)`  
  The same time as text: aiFormat 1 = "MM/DD/YYYY hh:mm", else "DD/MM/YYYY hh:mm".

## System

- `StringToClipboard(String asText)`  
  Puts the text on the Windows clipboard.
- `String ClipboardToString()`  
  Text on the Windows clipboard, "" when none.
- `Bool IsProgramRunning(String asExeName)`  
  Whether a process with that executable name ("notepad.exe") is running.
- `Float[] GetMousePosition()`  
  \[X, Y\] of the Windows cursor in screen pixels.
- `DumpLoadOrder()`  
  Writes the load order to the FusionPapyrus log.
- `String GetModTraitSTR(Int aiModIndex, Int aiTrait)`  
  Author (aiTrait 0) or description (1) from the header of the plugin at that load-order index.

## Actors

- `Actor FindClosestActor(Float afX, Float afY, Float afZ, Bool abIncludeDead = False, Bool abIncludeTeammates = False, Float afMaxDistance = 0.0)`  
  Closest high-process actor to the point (not the player); dead actors and player teammates only when asked; afMaxDistance 0 = no limit.
- `Actor FindClosestActorFromRef(ObjectReference akRef, Bool abIncludeDead = False, Bool abIncludeTeammates = False, Float afMaxDistance = 0.0)`  
  FindClosestActor around akRef, excluding akRef.
- `Actor FindRandomActor(Float afX, Float afY, Float afZ, Bool abIncludeDead = False, Bool abIncludeTeammates = False, Float afMaxDistance = 0.0)`  
  A random actor among those FindClosestActor would consider.
- `Actor FindRandomActorFromRef(ObjectReference akRef, Bool abIncludeDead = False, Bool abIncludeTeammates = False, Float afMaxDistance = 0.0)`  
  FindRandomActor around akRef, excluding akRef.

## array\_var (Fusion:NVSE array store)

- `Int Ar_GetRandomKey(Int aiArray)`  
  Random index 0..size-1 of the array, 0 when empty.
- `String Ar_GetRandomKeyMap(Int aiArray)`  
  A random key of a map as text (numeric keys as "%f"), "" when empty.
- `Bool Ar_HasInvalidRefs(Int aiArray, Int aiNestedIndex = -1)`  
  Whether a form element no longer resolves; with aiNestedIndex, checks the array stored at that index instead.
- `Float[] Ar_SetFloatsFrom(Int aiArray)`  
  The array's first 10 elements as numbers (non-numbers 0): the values SUP copied into its 10 output variables.

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Int GetSUPVersion()`: returns `320`  
  SUP version these functions follow (3.20). SUP 3.20 printed it and returned -1; scripts compare it as a version.
