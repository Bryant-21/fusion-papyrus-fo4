Scriptname Fusion:Form Native Hidden
{General-purpose form and reference functions (FusionPapyrus.dll). They return None, "" or an empty array when nothing is found.}

; The quest with this EditorID from asPlugin (case-insensitive). When several share it the one with the most stages, objectives and aliases wins. None if absent.
Form Function FindQuest(String asPlugin, String asEditorID) Native Global

; The persistent load door (teleport reference) of asWorldSpace (EditorID) from asPlugin standing within 64 units of
; the position: placed references keep no EditorID at runtime, so a load door is found by its position.
ObjectReference Function FindLoadDoor(String asPlugin, String asWorldSpace, Float afX, Float afY, Float afZ) Native Global

; The form's full name; "" for None or a form without one.
String Function GetName(Form akForm) Native Global

; The distinct base forms in the container's inventory with a positive count, in inventory order.
Form[] Function GetInventoryItems(ObjectReference akContainer) Native Global
