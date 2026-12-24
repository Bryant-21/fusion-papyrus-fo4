# Fusion:Array

Array functions Fallout 4 Papyrus lacks (FusionPapyrus.dll). One function per element type, named \<Op\>\<Type\>: Int, Float, String, Form and Ref (ObjectReference\[\]), because Papyrus has no overloads and an ObjectReference\[\] does not cast to Form\[\]. Every function returns a new array and leaves its arguments unchanged; a None array counts as empty. Equality follows Papyrus: Strings ignore case, Forms compare by identity. Natives are not bound by the 128-element limit of new T\[n\] and Add/Insert: CreateX, InsertX, ConcatX and UnionX return up to 1,000,000 elements. Already built in: a.Find(v) / a.RFind(v) (index of), a.Find(v) \>= 0 (contains), a.Remove(i, n), a.Clear().

70 functions.

## Int\[\]

- `Int[] SortInt(Int[] a, Bool descending = False)`  
  Stable sort. Strings ignore case; Forms and Refs sort by FormID.
- `Int[] SliceInt(Int[] a, Int start, Int end = -1)`  
  Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
- `Int[] ConcatInt(Int[] a, Int[] b)`
- `Int[] ReverseInt(Int[] a)`
- `Int[] UniqueInt(Int[] a)`  
  Duplicates removed, first occurrence kept, order kept.
- `Int CountInt(Int[] a, Int value)`  
  Number of elements equal to value.
- `Int[] CreateInt(Int size, Int value = 0)`  
  A new array of size elements, all value. Any size up to 1,000,000.
- `Int[] InsertInt(Int[] a, Int index, Int value)`  
  value inserted before index; index -1 appends, out-of-range indexes clamp.
- `Int[] ShuffleInt(Int[] a)`

Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

- `Int[] IntersectInt(Int[] a, Int[] b)`
- `Int[] UnionInt(Int[] a, Int[] b)`
- `Int[] ExceptInt(Int[] a, Int[] b)`

Aggregates. An empty array gives 0. SumInt stops at the Int range instead of wrapping.

- `Int MinInt(Int[] a)`
- `Int MaxInt(Int[] a)`
- `Int SumInt(Int[] a)`
- `Float AverageInt(Int[] a)`

## Float\[\]

- `Float[] SortFloat(Float[] a, Bool descending = False)`  
  Stable sort. Strings ignore case; Forms and Refs sort by FormID.
- `Float[] SliceFloat(Float[] a, Int start, Int end = -1)`  
  Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
- `Float[] ConcatFloat(Float[] a, Float[] b)`
- `Float[] ReverseFloat(Float[] a)`
- `Float[] UniqueFloat(Float[] a)`  
  Duplicates removed, first occurrence kept, order kept.
- `Int CountFloat(Float[] a, Float value)`  
  Number of elements equal to value.
- `Float[] CreateFloat(Int size, Float value = 0.0)`  
  A new array of size elements, all value. Any size up to 1,000,000.
- `Float[] InsertFloat(Float[] a, Int index, Float value)`  
  value inserted before index; index -1 appends, out-of-range indexes clamp.
- `Float[] ShuffleFloat(Float[] a)`

Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

- `Float[] IntersectFloat(Float[] a, Float[] b)`
- `Float[] UnionFloat(Float[] a, Float[] b)`
- `Float[] ExceptFloat(Float[] a, Float[] b)`

Aggregates. An empty array gives 0. SumInt stops at the Int range instead of wrapping.

- `Float MinFloat(Float[] a)`
- `Float MaxFloat(Float[] a)`
- `Float SumFloat(Float[] a)`
- `Float AverageFloat(Float[] a)`

## String\[\]

- `String[] SortString(String[] a, Bool descending = False)`  
  Stable sort. Strings ignore case; Forms and Refs sort by FormID.
- `String[] SliceString(String[] a, Int start, Int end = -1)`  
  Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
- `String[] ConcatString(String[] a, String[] b)`
- `String[] ReverseString(String[] a)`
- `String[] UniqueString(String[] a)`  
  Duplicates removed, first occurrence kept, order kept.
- `Int CountString(String[] a, String value)`  
  Number of elements equal to value.
- `String[] CreateString(Int size, String value = "")`  
  A new array of size elements, all value. Any size up to 1,000,000.
- `String[] InsertString(String[] a, Int index, String value)`  
  value inserted before index; index -1 appends, out-of-range indexes clamp.
- `String[] ShuffleString(String[] a)`

Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

- `String[] IntersectString(String[] a, String[] b)`
- `String[] UnionString(String[] a, String[] b)`
- `String[] ExceptString(String[] a, String[] b)`

## Form\[\]

- `Form[] SortForm(Form[] a, Bool descending = False)`  
  Stable sort. Strings ignore case; Forms and Refs sort by FormID.
- `Form[] SliceForm(Form[] a, Int start, Int end = -1)`  
  Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
- `Form[] ConcatForm(Form[] a, Form[] b)`
- `Form[] ReverseForm(Form[] a)`
- `Form[] UniqueForm(Form[] a)`  
  Duplicates removed, first occurrence kept, order kept.
- `Int CountForm(Form[] a, Form value)`  
  Number of elements equal to value.
- `Form[] CreateForm(Int size, Form value = None)`  
  A new array of size elements, all value. Any size up to 1,000,000.
- `Form[] InsertForm(Form[] a, Int index, Form value)`  
  value inserted before index; index -1 appends, out-of-range indexes clamp.
- `Form[] ShuffleForm(Form[] a)`

Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

- `Form[] IntersectForm(Form[] a, Form[] b)`
- `Form[] UnionForm(Form[] a, Form[] b)`
- `Form[] ExceptForm(Form[] a, Form[] b)`
- `Form[] SortFormsByName(Form[] a, Bool descending = False)`  
  By display name (case-insensitive, digit runs by value); equal names by FormID.

## ObjectReference\[\]

- `ObjectReference[] SortRef(ObjectReference[] a, Bool descending = False)`  
  Stable sort. Strings ignore case; Forms and Refs sort by FormID.
- `ObjectReference[] SliceRef(ObjectReference[] a, Int start, Int end = -1)`  
  Elements start to end (end excluded). Negative indexes count from the back: end -1 = to the end, start -1 = the last element.
- `ObjectReference[] ConcatRef(ObjectReference[] a, ObjectReference[] b)`
- `ObjectReference[] ReverseRef(ObjectReference[] a)`
- `ObjectReference[] UniqueRef(ObjectReference[] a)`  
  Duplicates removed, first occurrence kept, order kept.
- `Int CountRef(ObjectReference[] a, ObjectReference value)`  
  Number of elements equal to value.
- `ObjectReference[] CreateRef(Int size, ObjectReference value = None)`  
  A new array of size elements, all value. Any size up to 1,000,000.
- `ObjectReference[] InsertRef(ObjectReference[] a, Int index, ObjectReference value)`  
  value inserted before index; index -1 appends, out-of-range indexes clamp.
- `ObjectReference[] ShuffleRef(ObjectReference[] a)`

Set operations: elements of a in b / of a or b / of a not in b, in a's order, without duplicates.

- `ObjectReference[] IntersectRef(ObjectReference[] a, ObjectReference[] b)`
- `ObjectReference[] UnionRef(ObjectReference[] a, ObjectReference[] b)`
- `ObjectReference[] ExceptRef(ObjectReference[] a, ObjectReference[] b)`
- `ObjectReference[] SortRefsByName(ObjectReference[] a, Bool descending = False)`  
  By the reference's display name (its own name if renamed, else the base's).
