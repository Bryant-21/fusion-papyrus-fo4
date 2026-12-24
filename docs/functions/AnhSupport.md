# Fusion:AnhSupport

Helpers of Fusion:Anh (vector, quaternion, array and key-name routines). Not AnhNVSE commands.

10 functions.

- `Float[] AnhReadVector3(Int aiArray)`  
  \[x, y, z\] of a 3-element array, zeros otherwise.
- `Float[] AnhReadQuat(Int aiArray)`  
  \[w, x, y, z\] of a 4-element array stored \[x, y, z, w\], zeros otherwise.
- `Float[] AnhNormalized3(Float[] akVector)`  
  akVector scaled to norm 1 (zeros when its norm is 0).
- `Float[] AnhNormalized4(Float[] akQuat)`  
  akQuat \[w, x, y, z\] scaled to norm 1 (zeros when its norm is 0).
- `Float[] AnhLerp3(Float[] akA, Float[] akB, Float afT)`  
  akA \* (1 - afT) + akB \* afT.
- `Int AnhVector3Array(Float[] akVector)`  
  New array \[x, y, z\].
- `Int AnhQuatArray(Float[] akQuat)`  
  New array \[w, x, y, z\].
- `Float[] AnhNumbers(Int aiArray)`  
  The numeric elements of the array, in elementKey order (maps: by elementKey).
- `String AnhFixed6(Float afValue)`  
  afValue with six decimals.
- `String ScancodeToCharHigh(Int aiScancode)`  
  The codes ScancodeToChar's table holds above 127 (the keys 156-211 and mouse 256-265).
