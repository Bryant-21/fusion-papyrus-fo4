Scriptname Fusion:Strings Native Hidden
{String functions Fallout 4 Papyrus lacks (FusionPapyrus.dll). Named Strings because String is a keyword.
Strings are byte strings: indexes count bytes, and case folding and whitespace are ASCII only.
Case: the game keeps one copy of each string and matches it ignoring case, so a result that differs from
an existing string only in case comes back with that string's case (ToUpper("abc") is "abc" while "abc"
is in use anywhere). Comparisons with == ignore case anyway; caseSensitive flags compare the bytes received.
Search functions ignore case by default, like ==.}

; Pieces between delimiters, empty pieces kept. An empty delimiter splits into single characters.
; limit > 0 caps the piece count; the last piece holds the rest.
String[] Function Split(String s, String delimiter, Int limit = 0) Native Global

String Function Join(String[] parts, String delimiter = "") Native Global

; Replaces every match. An empty find returns s unchanged.
String Function Replace(String s, String find, String replacement, Bool caseSensitive = False) Native Global

String Function Trim(String s) Native Global
String Function TrimStart(String s) Native Global
String Function TrimEnd(String s) Native Global

; See the note on case at the top.
String Function ToUpper(String s) Native Global
String Function ToLower(String s) Native Global

Bool Function StartsWith(String s, String prefix, Bool caseSensitive = False) Native Global
Bool Function EndsWith(String s, String suffix, Bool caseSensitive = False) Native Global
Bool Function Contains(String s, String find, Bool caseSensitive = False) Native Global

; First index of find at or after start, or -1.
Int Function IndexOf(String s, String find, Int start = 0, Bool caseSensitive = False) Native Global

; Last index of find beginning at or before start (-1 = anywhere), or -1.
Int Function LastIndexOf(String s, String find, Int start = -1, Bool caseSensitive = False) Native Global

; count < 0 takes the rest. Out-of-range parts are clipped.
String Function Substring(String s, Int start, Int count = -1) Native Global
String Function Left(String s, Int count) Native Global
String Function Right(String s, Int count) Native Global
Int Function GetLength(String s) Native Global

; Pads with the first character of pad (a space when empty) up to width.
String Function PadLeft(String s, Int width, String pad = " ") Native Global
String Function PadRight(String s, Int width, String pad = " ") Native Global

; Result capped at 65536 bytes.
String Function Repeat(String s, Int count) Native Global
String Function Reverse(String s) Native Global

Bool Function IsEmpty(String s) Global
	Return s == ""
EndFunction

; True for "" and for strings of only spaces, tabs and line breaks.
Bool Function IsWhitespace(String s) Native Global

; Parsing. Papyrus has no out parameters, so test with IsX first or pass the value you want on failure:
;   If Fusion:Strings.IsInt(s) ... n = Fusion:Strings.ToInt(s)    or    n = Fusion:Strings.ToInt(s, -1)
; Ints: optional sign, decimal or 0x hex (0xFFFFFFFF = -1); surrounding whitespace allowed, nothing else.
; Bools: true/false, yes/no, on/off (any case) or an Int (non-zero = True).

Bool Function IsInt(String s) Native Global
Bool Function IsFloat(String s) Native Global
Bool Function IsBool(String s) Native Global
Int Function ToInt(String s, Int fallback = 0) Native Global
Float Function ToFloat(String s, Float fallback = 0.0) Native Global
Bool Function ToBool(String s, Bool fallback = False) Native Global

; Upper-case hex, zero-padded to digits (1-8).
String Function IntToHex(Int value, Int digits = 8) Native Global

; Optional 0x prefix; invalid text gives 0 (check with IsInt("0x" + s) when 0 is a valid value).
Int Function HexToInt(String s) Native Global

; {0}, {1}, ... take values[0], values[1], ...; {{ and }} are literal braces; unknown placeholders stay as written.
; Any value becomes a String when stored in a String[]: values[0] = 5, values[1] = akActor.
String Function Format(String formatString, String[] values) Native Global

; Character at index, or "" out of range.
String Function CharAt(String s, Int index) Native Global

; Byte value (0-255) at index, or -1 out of range.
Int Function GetCharCode(String s, Int index) Native Global

; One-character string for a byte value 1-255, else "".
String Function FromCharCode(Int code) Native Global

; -1, 0 or 1. natural compares digit runs by value, so "item9" < "item10".
Int Function Compare(String a, String b, Bool caseSensitive = False, Bool natural = False) Native Global

; Word-wraps to lines of at most width characters; longer words are split, existing line breaks kept.
String[] Function Wrap(String s, Int width) Native Global
