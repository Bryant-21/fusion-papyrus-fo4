# Fusion:Form

General-purpose form and reference functions (FusionPapyrus.dll). They return None, "" or an empty array when nothing is found.

4 functions.

- `Form FindQuest(String asPlugin, String asEditorID)`  
  The quest with this EditorID from asPlugin (case-insensitive). When several share it the one with the most stages, objectives and aliases wins. None if absent.
- `ObjectReference FindLoadDoor(String asPlugin, String asWorldSpace, Float afX, Float afY, Float afZ)`  
  The persistent load door (teleport reference) of asWorldSpace (EditorID) from asPlugin standing within 64 units of the position: placed references keep no EditorID at runtime, so a load door is found by its position.
- `String GetName(Form akForm)`  
  The form's full name; "" for None or a form without one.
- `Form[] GetInventoryItems(ObjectReference akContainer)`  
  The distinct base forms in the container's inventory with a positive count, in inventory order.
