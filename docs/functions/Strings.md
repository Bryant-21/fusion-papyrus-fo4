# Fusion:Strings

String functions Fallout 4 Papyrus lacks (FusionPapyrus.dll). Named Strings because String is a keyword. Strings are byte strings: indexes count bytes, and case folding and whitespace are ASCII only. Case: the game keeps one copy of each string and matches it ignoring case, so a result that differs from an existing string only in case comes back with that string's case (ToUpper("abc") is "abc" while "abc" is in use anywhere). Comparisons with == ignore case anyway; caseSensitive flags compare the bytes received. Search functions ignore case by default, like ==.

37 functions.

- `String[] Split(String s, String delimiter, Int limit = 0)`  
  Pieces between delimiters, empty pieces kept. An empty delimiter splits into single characters. limit \> 0 caps the piece count; the last piece holds the rest.
- `String Join(String[] parts, String delimiter = "")`
- `String Replace(String s, String find, String replacement, Bool caseSensitive = False)`  
  Replaces every match. An empty find returns s unchanged.
- `String Trim(String s)`
- `String TrimStart(String s)`
- `String TrimEnd(String s)`
- `String ToUpper(String s)`  
  See the note on case at the top.
- `String ToLower(String s)`
- `Bool StartsWith(String s, String prefix, Bool caseSensitive = False)`
- `Bool EndsWith(String s, String suffix, Bool caseSensitive = False)`
- `Bool Contains(String s, String find, Bool caseSensitive = False)`
- `Int IndexOf(String s, String find, Int start = 0, Bool caseSensitive = False)`  
  First index of find at or after start, or -1.
- `Int LastIndexOf(String s, String find, Int start = -1, Bool caseSensitive = False)`  
  Last index of find beginning at or before start (-1 = anywhere), or -1.
- `String Substring(String s, Int start, Int count = -1)`  
  count \< 0 takes the rest. Out-of-range parts are clipped.
- `String Left(String s, Int count)`
- `String Right(String s, Int count)`
- `Int GetLength(String s)`
- `String PadLeft(String s, Int width, String pad = " ")`  
  Pads with the first character of pad (a space when empty) up to width.
- `String PadRight(String s, Int width, String pad = " ")`
- `String Repeat(String s, Int count)`  
  Result capped at 65536 bytes.
- `String Reverse(String s)`
- `Bool IsEmpty(String s)`
- `Bool IsWhitespace(String s)`  
  True for "" and for strings of only spaces, tabs and line breaks.

Parsing. Papyrus has no out parameters, so test with IsX first or pass the value you want on failure: If Fusion:Strings.IsInt(s) ... n = Fusion:Strings.ToInt(s) or n = Fusion:Strings.ToInt(s, -1) Ints: optional sign, decimal or 0x hex (0xFFFFFFFF = -1); surrounding whitespace allowed, nothing else. Bools: true/false, yes/no, on/off (any case) or an Int (non-zero = True).

- `Bool IsInt(String s)`
- `Bool IsFloat(String s)`
- `Bool IsBool(String s)`
- `Int ToInt(String s, Int fallback = 0)`
- `Float ToFloat(String s, Float fallback = 0.0)`
- `Bool ToBool(String s, Bool fallback = False)`
- `String IntToHex(Int value, Int digits = 8)`  
  Upper-case hex, zero-padded to digits (1-8).
- `Int HexToInt(String s)`  
  Optional 0x prefix; invalid text gives 0 (check with IsInt("0x" + s) when 0 is a valid value).
- `String Format(String formatString, String[] values)`  
  {0}, {1}, ... take values\[0\], values\[1\], ...; {{ and }} are literal braces; unknown placeholders stay as written. Any value becomes a String when stored in a String\[\]: values\[0\] = 5, values\[1\] = akActor.
- `String CharAt(String s, Int index)`  
  Character at index, or "" out of range.
- `Int GetCharCode(String s, Int index)`  
  Byte value (0-255) at index, or -1 out of range.
- `String FromCharCode(Int code)`  
  One-character string for a byte value 1-255, else "".
- `Int Compare(String a, String b, Bool caseSensitive = False, Bool natural = False)`  
  -1, 0 or 1. natural compares digit runs by value, so "item9" \< "item10".
- `String[] Wrap(String s, Int width)`  
  Word-wraps to lines of at most width characters; longer words are split, existing line breaks kept.
