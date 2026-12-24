# Fusion:Items

Inventory item instance functions (FusionPapyrus.dll). An instance is (akContainer, akItem, aiIndex): aiIndex 0..GetInstanceCount-1 is that stack of akItem (each differently modded or named copy is its own stack), a negative index the equipped stack. A None akItem on an actor means its equipped weapon. Functions that change the game run on the next frame (main thread) and return True when the change was queued; an equipped instance is re-equipped so the change applies. When the instance does not exist the functions return 0, "", None, False or an empty array.

12 functions.

- `Int GetInstanceCount(ObjectReference akContainer, Form akItem)`  
  Number of distinct stacks (instances) of akItem in akContainer.
- `Int GetInstanceItemCount(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  How many items the stack holds.
- `Bool IsInstanceEquipped(ObjectReference akContainer, Form akItem, Int aiIndex)`
- `ObjectMod[] GetInstanceMods(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  OMODs attached to the instance (legendary mods included).
- `ObjectMod GetInstanceLegendaryMod(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  The instance's legendary OMOD, or None.
- `String GetInstanceName(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  Display name of the instance: a custom (renamed) name, else the name built from its mods.
- `Int GetInstanceValue(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  Caps value of one item of the stack, mods included.
- `Float GetInstanceWeight(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  Weight of one item of the stack, mods included.
- `Float GetInstanceHealth(ObjectReference akContainer, Form akItem, Int aiIndex = -1)`  
  Condition 0.0-1.0 stored on the instance, or -1.0 when it has none (the base game never writes item health).
- `Bool SetInstanceHealth(ObjectReference akContainer, Form akItem, Int aiIndex, Float afHealth)`  
  Stores a condition 0.0-1.0 on the instance (queued). The base game keeps the value; at 0.0 it treats the item as broken and refuses to equip it.
- `Bool AttachModToInstance(ObjectReference akContainer, Form akItem, Int aiIndex, ObjectMod akMod)`  
  Attaches akMod to one instance (queued), also when the container holds several copies of akItem.
- `Bool RemoveModFromInstance(ObjectReference akContainer, Form akItem, Int aiIndex, ObjectMod akMod)`  
  Removes akMod from one instance (queued).
