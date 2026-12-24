# Fusion:Debug

Debugging for Papyrus (FusionPapyrus.dll): per-mod leveled logs, call stacks, asserts, error capture (a try/catch substitute), timers and inspection. Works whether or not the vanilla Papyrus log is enabled. Logs: My Games/Fallout4/F4SE/Papyrus/\<mod\>.log (5 MB, rotated on each game start, 3 kept). Each line carries a timestamp, the level and the calling Script.Function:Line. Where asMod is optional, "" logs to the calling script's first namespace segment ("MyMod:Quest" -\> MyMod.log). Levels: 0 Trace, 1 Debug, 2 Info, 3 Warning, 4 Error, 5 Critical. A new log starts at Info.

25 functions.

## Logging

- `Log(String asMod, String asMessage, Int aiLevel = 2)`  
  Writes asMessage to asMod's log when aiLevel is at or above the log's level.
- `LogTrace(String asMod, String asMessage)`
- `LogDebug(String asMod, String asMessage)`
- `LogInfo(String asMod, String asMessage)`
- `LogWarning(String asMod, String asMessage)`
- `LogError(String asMod, String asMessage)`
- `SetLogLevel(String asMod, Int aiLevel)`  
  Lowest level asMod's log writes (0-5) for the rest of this game session.
- `Int GetLogLevel(String asMod)`

## Call stack

- `Int GetStackID()`  
  The id of the Papyrus stack running the caller (matches ListStacks and the vanilla stack dumps).
- `String[] GetCallStack()`  
  The caller's frames, innermost first: "Script.Function() - "File.psc" Line N" (Line ? without debug info).
- `LogCallStack(String asMod = "", Int aiLevel = 2)`

## Assert

- `Bool Assert(Bool abCondition, String asMessage, String asMod = "")`  
  Returns abCondition. When it is False, logs asMessage with the call stack as an error and shows a HUD message (see SetAssertNotification).
- `SetAssertNotification(Bool abShow)`  
  Whether a failed Assert also shows a HUD message (default True).

## Error capture

The VM's runtime errors (None object calls, bad casts, array indexes, native errors) are recorded per stack. Typical use: ClearError(), the risky calls, then If HasError() ... GetLastError(). An error raised in another stack (a call that had to wait for a locked object) is not seen here; TryCall covers the function it calls.

- `ClearError()`  
  Forgets the errors recorded for this stack.
- `Bool HasError()`  
  True when the VM reported an error on this stack since the last ClearError.
- `String GetLastError()`  
  The last error's message without the stack trace, or "".
- `Int GetLastErrorCount()`  
  Errors on this stack since the last ClearError.
- `SuppressErrors(Bool abSuppress)`  
  Keeps this stack's errors (and those of functions it TryCalls) out of the Papyrus log; they are still recorded.
- `Var TryCall(Var akObject, String asFunction, Var[] aParams = None)`  
  Calls asFunction on the script object akObject with aParams, waits for it and returns its result (None when it returns nothing or fails). Clears this stack's errors first; afterwards HasError() tells whether the call (or a function it called on the same stack) raised an error, and GetLastError() which one. The Papyrus log still gets the errors unless SuppressErrors(True). (Papyrus structs cannot hold a Var, so the outcome is read with HasError instead of a result struct.)

## Profiling

- `StartProfile(String asName)`  
  Starts the named timer for this stack (the same name on two stacks never clashes).
- `Int StopProfile(String asName)`  
  Microseconds since StartProfile on this stack, or -1; also adds the time to the name's statistics.
- `LogProfiles(String asMod = "")`  
  Logs each timer's call count, total, average and maximum, slowest total first.
- `ResetProfiles()`

## Inspection

- `DumpObject(Var akObject, String asMod = "")`  
  Logs every script attached to akObject (or its one script instance) with each variable and property value. Values other threads change while it reads may be momentarily stale.
- `Int ListStacks(String asMod = "")`  
  Logs every Papyrus stack with its state, frame count and top frame, then a count per top frame (what a stack dump is stuck on). Stacks executing on another VM thread show \<executing\>. Returns the number of stacks.
