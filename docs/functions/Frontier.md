# Fusion:Frontier

Commands of The Frontier's own NVSE plugin (TheFrontier.dll), for scripts ported from that mod. Plain Papyrus: they only concern Steam achievements, which Fallout 4 does not have for it.

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Bool GetIsFrontierSteamVersion()`: returns `False`  
  Always False.
- `AddFrontierAchievement(String asAchievement)`: does nothing  
  No Steam achievement to unlock under Fallout 4; the call is logged.
