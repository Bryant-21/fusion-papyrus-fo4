# Fusion:Actors

Actor state functions (FusionPapyrus.dll). With None they return False or an empty array.

5 functions.

- `Form[] GetEquippedItems(Actor akActor)`  
  Base forms of every equipped item (weapons, armor, ...). Read each instance with Fusion:Items, index -1.
- `Int GetGunState(Actor akActor)`  
  Weapon state: 0 drawn, 1 relaxed, 2 blocked, 3 alert, 4 reloading, 5 throwing, 6 sighted, 7 firing, 8 firing while sighted; -1 for None.
- `Bool IsReloading(Actor akActor)`
- `Bool IsSighted(Actor akActor)`  
  Aiming down sights / scope (also while firing sighted).
- `Bool IsFiring(Actor akActor)`
