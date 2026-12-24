Scriptname Fusion:Array Native Hidden
{Array functions Fallout 4 Papyrus lacks (FusionPapyrus.dll). One function per element type, named <Op><Type>:
Int, Float, String, Form and Ref (ObjectReference[]), because Papyrus has no overloads and an ObjectReference[]
does not cast to Form[]. Every function returns a new array and leaves its arguments unchanged; a None array
counts as empty. Equality follows Papyrus: Strings ignore case, Forms compare by identity.
Natives are not bound by the 128-element limit of new T[n] and Add/Insert: CreateX, InsertX, ConcatX and UnionX
return up to 1,000,000 elements.
Already built in: a.Find(v) / a.RFind(v) (index of), a.Find(v) >= 0 (contains), a.Remove(i, n), a.Clear().}

; ---------------------------------------------------------------------------------------------------------
; Int[]
; ---------------------------------------------------------------------------------------------------------

; Stable sort. Strings ignore case; Forms and Refs sort by FormID.
Int[] Function SortInt(Int[] a, Bool descending = False) Native Global
; Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
Int[] Function SliceInt(Int[] a, Int start, Int end = -1) Native Global
Int[] Function ConcatInt(Int[] a, Int[] b) Native Global
Int[] Function ReverseInt(Int[] a) Native Global
; Duplicates removed, first occurrence kept, order kept.
Int[] Function UniqueInt(Int[] a) Native Global
; Number of elements equal to value.
Int Function CountInt(Int[] a, Int value) Native Global
; A new array of size elements, all value. Any size up to 1,000,000.
Int[] Function CreateInt(Int size, Int value = 0) Native Global
; value inserted before index; index -1 appends, out-of-range indexes clamp.
Int[] Function InsertInt(Int[] a, Int index, Int value) Native Global
Int[] Function ShuffleInt(Int[] a) Native Global
; Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

Int[] Function IntersectInt(Int[] a, Int[] b) Native Global
Int[] Function UnionInt(Int[] a, Int[] b) Native Global
Int[] Function ExceptInt(Int[] a, Int[] b) Native Global

; Aggregates. An empty array gives 0. SumInt stops at the Int range instead of wrapping.

Int Function MinInt(Int[] a) Native Global
Int Function MaxInt(Int[] a) Native Global
Int Function SumInt(Int[] a) Native Global
Float Function AverageInt(Int[] a) Native Global

; ---------------------------------------------------------------------------------------------------------
; Float[]
; ---------------------------------------------------------------------------------------------------------

; Stable sort. Strings ignore case; Forms and Refs sort by FormID.
Float[] Function SortFloat(Float[] a, Bool descending = False) Native Global
; Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
Float[] Function SliceFloat(Float[] a, Int start, Int end = -1) Native Global
Float[] Function ConcatFloat(Float[] a, Float[] b) Native Global
Float[] Function ReverseFloat(Float[] a) Native Global
; Duplicates removed, first occurrence kept, order kept.
Float[] Function UniqueFloat(Float[] a) Native Global
; Number of elements equal to value.
Int Function CountFloat(Float[] a, Float value) Native Global
; A new array of size elements, all value. Any size up to 1,000,000.
Float[] Function CreateFloat(Int size, Float value = 0.0) Native Global
; value inserted before index; index -1 appends, out-of-range indexes clamp.
Float[] Function InsertFloat(Float[] a, Int index, Float value) Native Global
Float[] Function ShuffleFloat(Float[] a) Native Global
; Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

Float[] Function IntersectFloat(Float[] a, Float[] b) Native Global
Float[] Function UnionFloat(Float[] a, Float[] b) Native Global
Float[] Function ExceptFloat(Float[] a, Float[] b) Native Global

; Aggregates. An empty array gives 0. SumInt stops at the Int range instead of wrapping.

Float Function MinFloat(Float[] a) Native Global
Float Function MaxFloat(Float[] a) Native Global
Float Function SumFloat(Float[] a) Native Global
Float Function AverageFloat(Float[] a) Native Global

; ---------------------------------------------------------------------------------------------------------
; String[]
; ---------------------------------------------------------------------------------------------------------

; Stable sort. Strings ignore case; Forms and Refs sort by FormID.
String[] Function SortString(String[] a, Bool descending = False) Native Global
; Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
String[] Function SliceString(String[] a, Int start, Int end = -1) Native Global
String[] Function ConcatString(String[] a, String[] b) Native Global
String[] Function ReverseString(String[] a) Native Global
; Duplicates removed, first occurrence kept, order kept.
String[] Function UniqueString(String[] a) Native Global
; Number of elements equal to value.
Int Function CountString(String[] a, String value) Native Global
; A new array of size elements, all value. Any size up to 1,000,000.
String[] Function CreateString(Int size, String value = "") Native Global
; value inserted before index; index -1 appends, out-of-range indexes clamp.
String[] Function InsertString(String[] a, Int index, String value) Native Global
String[] Function ShuffleString(String[] a) Native Global
; Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

String[] Function IntersectString(String[] a, String[] b) Native Global
String[] Function UnionString(String[] a, String[] b) Native Global
String[] Function ExceptString(String[] a, String[] b) Native Global

; ---------------------------------------------------------------------------------------------------------
; Form[]
; ---------------------------------------------------------------------------------------------------------

; Stable sort. Strings ignore case; Forms and Refs sort by FormID.
Form[] Function SortForm(Form[] a, Bool descending = False) Native Global
; Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
Form[] Function SliceForm(Form[] a, Int start, Int end = -1) Native Global
Form[] Function ConcatForm(Form[] a, Form[] b) Native Global
Form[] Function ReverseForm(Form[] a) Native Global
; Duplicates removed, first occurrence kept, order kept.
Form[] Function UniqueForm(Form[] a) Native Global
; Number of elements equal to value.
Int Function CountForm(Form[] a, Form value) Native Global
; A new array of size elements, all value. Any size up to 1,000,000.
Form[] Function CreateForm(Int size, Form value = None) Native Global
; value inserted before index; index -1 appends, out-of-range indexes clamp.
Form[] Function InsertForm(Form[] a, Int index, Form value) Native Global
Form[] Function ShuffleForm(Form[] a) Native Global
; Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

Form[] Function IntersectForm(Form[] a, Form[] b) Native Global
Form[] Function UnionForm(Form[] a, Form[] b) Native Global
Form[] Function ExceptForm(Form[] a, Form[] b) Native Global

; By display name (case-insensitive, digit runs by value); equal names by FormID.
Form[] Function SortFormsByName(Form[] a, Bool descending = False) Native Global

; ---------------------------------------------------------------------------------------------------------
; ObjectReference[]
; ---------------------------------------------------------------------------------------------------------

; Stable sort. Strings ignore case; Forms and Refs sort by FormID.
ObjectReference[] Function SortRef(ObjectReference[] a, Bool descending = False) Native Global
; Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
ObjectReference[] Function SliceRef(ObjectReference[] a, Int start, Int end = -1) Native Global
ObjectReference[] Function ConcatRef(ObjectReference[] a, ObjectReference[] b) Native Global
ObjectReference[] Function ReverseRef(ObjectReference[] a) Native Global
; Duplicates removed, first occurrence kept, order kept.
ObjectReference[] Function UniqueRef(ObjectReference[] a) Native Global
; Number of elements equal to value.
Int Function CountRef(ObjectReference[] a, ObjectReference value) Native Global
; A new array of size elements, all value. Any size up to 1,000,000.
ObjectReference[] Function CreateRef(Int size, ObjectReference value = None) Native Global
; value inserted before index; index -1 appends, out-of-range indexes clamp.
ObjectReference[] Function InsertRef(ObjectReference[] a, Int index, ObjectReference value) Native Global
ObjectReference[] Function ShuffleRef(ObjectReference[] a) Native Global
; Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

ObjectReference[] Function IntersectRef(ObjectReference[] a, ObjectReference[] b) Native Global
ObjectReference[] Function UnionRef(ObjectReference[] a, ObjectReference[] b) Native Global
ObjectReference[] Function ExceptRef(ObjectReference[] a, ObjectReference[] b) Native Global

; By the reference's display name (its own name if renamed, else the base's).
ObjectReference[] Function SortRefsByName(ObjectReference[] a, Bool descending = False) Native Global
