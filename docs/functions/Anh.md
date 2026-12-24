# Fusion:Anh

AnhNVSE plugin script functions for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas. Functions keep their AnhNVSE name, parameter order and return value, with the Fusion:NVSE rules:

- string\_var is a plain Papyrus String; array\_var is an Int handle into the Fusion:NVSE array store.
- Item arguments (ObjectID item?) take a base form or a reference (its base); pass the calling reference when the New Vegas script omits it. For the weapon commands an actor means its equipped weapon.
- Sinh, Cosh and Tanh are Fusion:NVSE's (xNVSE has the same commands). Functions marked Native need FusionPapyrus.dll; the rest are plain Papyrus over Fusion:NVSE.

40 functions.

## Math

- `Float DegToRad(Float afDegrees)`  
  afDegrees in radians.
- `Float RadToDeg(Float afRadians)`  
  afRadians in degrees.
- `Int GetAngleQuadrant(Float afAngle)`  
  Quadrant 1-4 of the angle: it is rounded up to a whole number and taken modulo 360 as degrees (AnhNVSE's description says radians, its code does not convert).

Vectors are Fusion:NVSE arrays of 3 numbers (any other size reads as 0, 0, 0). Quaternions are read from arrays \[x, y, z, w\] and returned as arrays \[w, x, y, z\]: AnhNVSE's own (asymmetric) layout.

- `Int V3NormalizeAlt(Int aiVector)`  
  New array: the vector at norm 1 (0, 0, 0 for a zero vector).
- `Int V3CrossproductAlt(Int aiA, Int aiB)`  
  New array: AnhNVSE's cross product, whose sign is that of b x a.
- `Float V3Dotproduct(Int aiA, Int aiB)`  
  Dot product of the two vectors.
- `Int V3Lerp(Int aiA, Int aiB, Float afT)`  
  New array: aiA \* (1 - afT) + aiB \* afT.
- `Int GenerateBezierPoint(Int aiA, Int aiB, Int aiC, Float afT)`  
  New array: the point at afT of the quadratic Bezier curve through the three control points.
- `Int V3Mult(Int aiA, Int aiB)`  
  New array: the component-wise product.
- `Int V3MultByScalar(Int aiVector, Float afScalar)`  
  New array: the vector times afScalar.
- `Int QNormalizeAlt(Int aiQuat)`  
  New array \[w, x, y, z\]: the quaternion at norm 1 (zeros for a zero quaternion).
- `Int QMultQuatQuatAlt(Int aiA, Int aiB)`  
  New array \[w, x, y, z\]: the Hamilton product a \* b.
- `Int QMultQuatVector3Alt(Int aiQuat, Int aiVector)`  
  New array \[x, y, z\]: the vector rotated by the quaternion.
- `Int QFromAxisAngleAlt(Int aiAxis, Float afAngle)`  
  New array \[w, x, y, z\]: the rotation of afAngle degrees around the axis.
- `Int QInterpolateAlt(Int aiA, Int aiB, Float afT, Int aiSlerp)`  
  New array \[w, x, y, z\] between the quaternions: spherical when aiSlerp is non-zero, else normalized linear.

## Arrays

Numeric elements only (strings, forms and nested arrays are skipped); 0 for an array with none

- `Float Ar_Min(Int aiArray)`  
  Smallest numeric element (the first 128 elements are read; Papyrus arrays hold 128).
- `Float Ar_Max(Int aiArray)`  
  Largest numeric element (the first 128 elements are read).
- `Float Ar_RangeMath(Int aiArray)`  
  Largest minus smallest numeric element.

## Strings

- `String Sv_PadStart(String asText, Int aiLength, String asPad)`  
  asText with asPad repeated in front, cut to fill it up to aiLength characters; unchanged when already that long.
- `String Sv_PadEnd(String asText, Int aiLength, String asPad)`  
  asText with asPad repeated behind it, cut to fill it up to aiLength characters; unchanged when already that long.
- `String Sv_Capitalize(String asText)`  
  asText with its first character upper-case.
- `String ArrayToString(Int aiArray)`  
  The array's numbers as text (six decimals, "65.000000") and the first character of each string element, joined in elementKey order; forms and nested arrays add nothing.
- `String ScancodeToChar(Int aiScancode)`  
  Key name of a DirectInput scancode or mouse button code (256-265) as AnhNVSE spells it ("Left Control", "F1", "Spacebar"); "" for a code it does not name.

## Meshes

- `UpdateTubeMesh(ObjectReference akRef, String asBone, Int aiPoints, Int aiA, Int aiB, Int aiC)`  
  ref.UpdateTubeMesh: places the nodes asBone1 .. asBone\<aiPoints\> of the reference's 3D (local translation) along the quadratic Bezier curve through the three control points (arrays of 3 numbers), the last node on the third point.

## Quests

- `Int GetQuestCompletedAlt(Quest akQuest)`  
  Whether the quest is completed (1) or not (0); also a condition function (CTDA 9732).

## Armor, weapons, zones, camera

- `Int GetArmorARAlt(Form akItem = None)`  
  Armor rating of the armor (a reference: its base), 0 for anything else. AnhNVSE divides FNV's stored rating (AR x 100) by 100; a Fallout 4 armor rating (ARMO DNAM) is already that number.
- `SetArmorARAlt(Int aiRating, Form akItem = None)`  
  Sets the armor's rating (see GetArmorARAlt), 0-65535. Runtime only, as AnhNVSE.
- `SetWeaponAnimShotsPerSec(Float afShotsPerSec, Form akItem = None)`  
  Shots per second of the weapon (GetWeaponAnimShotsPerSec reads it back): sets the fire seconds when the weapon has them, else the attack delay. Zero and below are ignored. Runtime only.
- `SetWeaponAnimReloadTime(Float afSeconds, Form akItem = None)`  
  Reload seconds (the weapon's ranged data). Ignored for a weapon without ranged data. Runtime only.
- `SetWeaponRumbleDuration(Float afSeconds, Form akItem = None)`  
  Firing rumble duration (the weapon's ranged data). Runtime only.
- `SetWeaponRumbleRightMotor(Float afStrength, Form akItem = None)`  
  Firing rumble strength of the right motor. Runtime only.
- `SetWeaponRumbleLeftMotor(Float afStrength, Form akItem = None)`  
  Firing rumble strength of the left motor. Runtime only.
- `SetWeaponRumbleWavelength(Float afSeconds, Form akItem = None)`  
  Rumble wavelength in seconds, stored as Fallout 4's rumble period in milliseconds. Runtime only.
- `Int GetZoneMinLevel(Form akZone)`  
  Minimum level of an encounter zone, -1 for anything else.
- `Int GetZoneMatchLevel(Form akZone)`  
  1 when the zone matches the player's level below its minimum (FNV's strict minimum level flag), else 0; -1 for anything else.
- `Form GetZoneOwner(Form akZone)`  
  Owner (faction or actor base) of an encounter zone, None when it has none.
- `Int GetZoneLevel(Form akZone)`  
  The level the zone is currently scaled to (what the game computed when it was last entered), 0 for anything else.
- `SetZoneMinLevel(Form akZone, Int aiLevel)`  
  Minimum level of an encounter zone, 0-127. Runtime only.
- `SetZoneOwner(Form akZone, Form akOwner = None)`  
  Owner of an encounter zone; None or the player (reference 0x14) means the player's base actor. Runtime only.
- `Float GetCameraFOV(Int aiFirstPerson)`  
  Current field of view in degrees of the player camera: first-person (non-zero) or world.
