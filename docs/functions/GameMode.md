# Fusion:GameMode

The clock behind a GECK or Oblivion GameMode block, which runs once per frame of play and not while a menu is open.

4 functions.

- `Float GetGameModeClock()`  
  Seconds of play, scaled by the time multiplier, since the game started.
- `Bool CanRunGameMode()`  
  False while a menu stops the game, the script engine is frozen or a load is running.
- `RequestNextGameMode(ScriptObject akScript, Int aiTimerID)`  
  Sends akScript one OnTimer(aiTimerID) on the next frame of play, once its previous one has finished.
- `CancelGameMode(ScriptObject akScript)`
