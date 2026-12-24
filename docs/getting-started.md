# Getting started

For people who write Papyrus scripts for Fallout 4. You need the Creation Kit and its script sources
(`Data/Scripts/Source/Base`).

## 1. Install Fusion Papyrus

Install the release with your mod manager. Besides the F4SE plugin it has:

- `Data/Scripts/Fusion/*.pex`: the compiled scripts the game runs.
- `Data/Scripts/Source/User/Fusion/*.psc`: the sources your compiler reads.

If you use a mod manager with a virtual Data folder, start the Creation Kit or the compiler through it. Otherwise the
compiler doesn't see the sources.

## 2. Write a script

Save this as `Data/Scripts/Source/User/MyMod/VisitCounter.psc`. It counts how often an object has loaded, and remembers the
count in the save.

```papyrus
Scriptname MyMod:VisitCounter extends ObjectReference

Event OnLoad()
    If !HasFusionPapyrus()
        Debug.Notification("My Mod needs Fusion Papyrus.")
        Return
    EndIf

    ; Remembered in the save, on this object.
    Int visits = Fusion:Store.GetInt("MyMod", Self, "Visits") + 1
    Fusion:Store.SetInt("MyMod", Self, "Visits", visits)

    ; Data/F4SE/Plugins/MyMod/settings.json, or the default when there is no such file.
    String greeting = Fusion:Json.GetString("F4SE/Plugins/MyMod/settings.json", "greeting", "Visit {0}")

    String[] values = new String[1]
    values[0] = visits
    Debug.Notification(Fusion:Strings.Format(greeting, values))

    ; My Games/Fallout4/F4SE/Papyrus/MyMod.log
    Fusion:Debug.LogInfo("MyMod", "Loaded " + visits + " times")
EndEvent

; A function of a missing plugin returns False, so the write fails without Fusion Papyrus.
; True as the last argument: kept in memory only, never in the save.
Bool Function HasFusionPapyrus() Global
    Return Fusion:Store.SetInt("MyMod", None, "Check", 1, True)
EndFunction
```

The functions are global, so you call them by the script's name: `Fusion:Store.GetInt(...)`. You don't extend or attach
anything.

Give `Fusion:Store` and `Fusion:Debug` your own mod's name. It keeps your data and your log apart from other mods'.

## 3. Compile it

**In the Creation Kit:** compile as usual, from the Papyrus script manager or the script's editor. It reads
`Data/Scripts/Source/User`, where the Fusion sources are.

**From a command prompt**, in the Fallout 4 folder:

```
"Papyrus Compiler\PapyrusCompiler.exe" "MyMod\VisitCounter.psc" -i="Data\Scripts\Source\User;Data\Scripts\Source\Base" -o="Data\Scripts" -f="Institute_Papyrus_Flags.flg"
```

**With [ModKit21](https://github.com/Bryant-21/modkit21):** put the script in `mods/MyMod/Scripts/Source/User/MyMod/` and run
`modkit mod compile MyMod`. It finds the Fusion sources in the game's `Data/Scripts/Source/User`. If they're somewhere
else, name the folder in `mods/MyMod/.papyrus-imports.json`, relative to your mod's folder:

```json
["../FusionPapyrus/Scripts/Source/User"]
```

You need only the sources to compile. The game needs the plugin to run the functions.

## 4. Try it

Attach `MyMod:VisitCounter` to an object in the Creation Kit, go there in game and look at the message. The line is also in
`My Games/Fallout4/F4SE/Papyrus/MyMod.log`.

To change the message, make `Data/F4SE/Plugins/MyMod/settings.json`:

```json
{ "greeting": "You came by {0} times" }
```

The file is read once and stays in memory. After you edit it, restart the game, or call `Fusion:Json.Load(...)` to
read it again.

## Check that the plugin is there

When Fusion Papyrus is missing, the game doesn't stop your script. Every call writes an error to the Papyrus log and returns
`False`, `0`, `""` or `None`. That looks the same as "nothing found", so check once before you rely on it. The example
does that with `HasFusionPapyrus()`.

If you have F4SE's script sources you can ask for the version instead:

```papyrus
If F4SE.GetPluginVersion("FusionPapyrus") < 50331648 ; 3.0.0
    Debug.Notification("My Mod needs Fusion Papyrus 3.0.0 or later.")
EndIf
```

F4SE returns -1 for a plugin that isn't loaded. The number is `major * 16777216 + minor * 65536 + patch * 16`.

## When a player removes it

- The save still loads. Calls to its functions fail as described above.
- What you kept with `Fusion:Store` goes with the next save made without the plugin. Installing it again doesn't bring the
  data back.
- Your script's own variables and properties are not affected. Keep what your mod can't lose there.
- JSON files stay on disk.

## Good to know

- **Functions that change a weapon or an item** run on the next frame. `True` means the change is queued. Wait a moment
  before you read the result.
- **Strings ignore case.** The game keeps one copy of each string, so `"ABC"` can come back as `"abc"`. See
  [Fusion:Strings](functions/Strings.md).
- **Long arrays:** `Fusion:Array.CreateInt(500)` returns an array longer than 128. `new Int[500]` doesn't compile.
- **Keys in JSON** can't contain `.` or `[`, because paths use them.
- **Placeholders:** some functions in the scripts named after other games only return a fixed value. Look at the end of
  the script's page in the [reference](functions/README.md) before you use one.

## Find what went wrong

`Fusion:Debug` can catch the errors of a call, which Papyrus can't do by itself:

```papyrus
Fusion:Debug.ClearError()
akTarget.MoveTo(akMarker)
If Fusion:Debug.HasError()
    Fusion:Debug.LogError("MyMod", Fusion:Debug.GetLastError())
EndIf
```

More in [Fusion:Debug](functions/Debug.md).
