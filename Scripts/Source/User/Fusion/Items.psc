Scriptname Fusion:Items Native Hidden
{Inventory item instance functions (FusionPapyrus.dll).
An instance is (akContainer, akItem, aiIndex): aiIndex 0..GetInstanceCount-1 is that stack of akItem (each
differently modded or named copy is its own stack), a negative index the equipped stack. A None akItem on an actor
means its equipped weapon. Functions that change the game run on the next frame (main thread) and return True when
the change was queued; an equipped instance is re-equipped so the change applies.
When the instance does not exist the functions return 0, "", None, False or an empty array.}

Int Function GetInstanceCount(ObjectReference akContainer, Form akItem) Native Global
{Number of distinct stacks (instances) of akItem in akContainer.}

Int Function GetInstanceItemCount(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{How many items the stack holds.}

Bool Function IsInstanceEquipped(ObjectReference akContainer, Form akItem, Int aiIndex) Native Global

ObjectMod[] Function GetInstanceMods(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{OMODs attached to the instance (legendary mods included).}

ObjectMod Function GetInstanceLegendaryMod(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{The instance's legendary OMOD, or None.}

String Function GetInstanceName(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{Display name of the instance: a custom (renamed) name, else the name built from its mods.}

Int Function GetInstanceValue(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{Caps value of one item of the stack, mods included.}

Float Function GetInstanceWeight(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{Weight of one item of the stack, mods included.}

Float Function GetInstanceHealth(ObjectReference akContainer, Form akItem, Int aiIndex = -1) Native Global
{Condition 0.0-1.0 stored on the instance, or -1.0 when it has none (the base game never writes item health).}

Bool Function SetInstanceHealth(ObjectReference akContainer, Form akItem, Int aiIndex, Float afHealth) Native Global
{Stores a condition 0.0-1.0 on the instance (queued). The base game keeps the value; at 0.0 it treats the item as
broken and refuses to equip it.}

Bool Function AttachModToInstance(ObjectReference akContainer, Form akItem, Int aiIndex, ObjectMod akMod) Native Global
{Attaches akMod to one instance (queued), also when the container holds several copies of akItem.}

Bool Function RemoveModFromInstance(ObjectReference akContainer, Form akItem, Int aiIndex, ObjectMod akMod) Native Global
{Removes akMod from one instance (queued).}
