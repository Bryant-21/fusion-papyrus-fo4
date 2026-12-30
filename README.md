# Fusion Papyrus

More functions for Papyrus, Fallout 4's script language. They save data, read and write JSON, work on strings and arrays,
write logs, and read or change the mods on a weapon.

Players need it when another mod asks for it. On its own it changes nothing in the game, apart from a few fixes you can
turn on.

It also has functions from Skyrim, Starfield, Fallout 76, the GECK and several script extender plugins, under their own
names, for people who port scripts.

Version 4.1.0.

## Requirements

- Fallout 4 Old Gen 1.10.163, Next Gen 1.10.984 or the latest Anniversary Edition (1.11.x). 1.10.980 is not supported.
- F4SE and Address Library, for your version of the game.
- [Fusion Framework](https://github.com/Bryant-21/fusion-framework-fo4) 4.1.0 or later.

Fusion Papyrus still loads without Fusion Framework, and every script in the first table below works. You lose the
settings page, and some of the functions for ported scripts do nothing.

Optional: [Fusion HUD](https://github.com/Bryant-21/fusion-hud-fo4). A few functions draw through it, such as the book
reader of `Fusion:UI`. Without it they return `False` or do nothing.

## Install

Install the archive with a mod manager. There is no plugin (`.esp`), so it takes no load order slot.

## What is in it

| Script | What for |
| --- | --- |
| `Fusion:Store` | Values, lists and maps kept in the save, on any form or for the whole mod |
| `Fusion:Json` | Read and write JSON files, read TOML files |
| `Fusion:Strings` | Split, join, replace, trim, format, convert |
| `Fusion:Array` | Sort, slice, join and compare arrays, and make arrays longer than 128 |
| `Fusion:Debug` | A log file per mod, call stacks, asserts, error capture, timers |
| `Fusion:Weapons` | Stats of a weapon with its mods, ammo in the magazine, reload |
| `Fusion:Items` | Mods, name, value, weight and condition of one item in an inventory |
| `Fusion:Actors` | Equipped items, aiming, firing, reloading |
| `Fusion:Form`, `Fusion:UI` | Names, inventories, quest lookup, closing menus |

[Getting started](docs/getting-started.md) shows a first script. The [function reference](docs/functions/README.md) has
every function.

### For ported scripts

| Script | Functions from |
| --- | --- |
| `Fusion:Skyrim`, `Fusion:SKSE`, `Fusion:SKSEMissing` | Skyrim Special Edition, SKSE64 |
| `Fusion:Starfield` | Starfield |
| `Fusion:FO76` | Fallout 76 |
| `Fusion:Geck` | Fallout 3, New Vegas and Oblivion |
| `Fusion:GameMode` | The per-frame GameMode block of Fallout 3, New Vegas and Oblivion scripts |
| `Fusion:NVSE`, `Fusion:JIP`, `Fusion:JohnnyGuitar`, `Fusion:SUP`, `Fusion:Anh`, `Fusion:kNVSE`, `Fusion:hNVSE` | xNVSE and the New Vegas plugins of those names |
| `Fusion:Frontier` | Fallout: The Frontier |

They keep their name, the order of their parameters and what they return. A function you call on an object takes that
object first: `akActor.IsInAir()` becomes `Fusion:FO76.IsInAir(akActor)`.

Not all of them work. A function Fallout 4 can't do, or that isn't written yet, is a placeholder: your script compiles, and
the call returns `False`, `0` or `None`. That is all of `Fusion:SKSEMissing` and about a third of `Fusion:FO76`. The
reference lists the placeholders of each script apart.

Some functions of `Fusion:FO76` need another of our mods, such as Fusion Condition or B21 Item Levels. The reference says which.

## Settings

In game: pause menu, MOD SETTINGS, Fusion, Papyrus. The file is `Data/F4SE/Plugins/FusionPapyrus.toml`. Every
setting but "Keep every object change" is off by default, and all take effect the next time you start the game.

* Buffered script reads (`[Fixes] bPapyrusBufferedReads = false`) - Reads each loose script file into memory once instead of
  in many small reads. Files over 64 MiB are read as before.
* Keep every object change (`[Fixes] bRaiseObjectChangeLimit = true`) - Up to 8192 objects can wait for a script to switch them
  on or off, move or delete them. The game forgets every one past 512, and quests and mods then miss objects.
* Longer script arrays (`[Fixes] bRaiseArrayLimit = true`) - Scripts of every mod can make arrays of up to 4096 entries. The
  game stops at 128.
* Limit overflow stack dumps (`[Fixes] bPapyrusStackDumpLimit = false`) - When too many scripts wait, the game writes all of
  them to the Papyrus log. This writes 32 at most.
* Seconds between overflow dumps (`[Fixes] iPapyrusStackDumpIntervalSeconds = 60`) - With the limit on, how long until it
  writes the next list. 1 to 3600.
* Lock profiler (`[VM] bLockProfiler = false`) - Experimental, for mod authors. Logs where scripts wait for each other.
* Seconds between profiler tables (`[VM] iLockProfilerIntervalSeconds = 10`) - 1 to 3600.
* Spin with pause before sleeping (`[VM] bSpinLockPauseFirst = false`) - Experimental. Changes how the game waits for a busy
  lock. No gain is proven yet.

The log is `My Games/Fallout4/F4SE/FusionPapyrus.log`.

## Compatibility

Fusion Papyrus changes no record and replaces no script of the game or of F4SE. If another plugin already changed the
same place in the game, a fix stays off and the log says so.

## Uninstalling

First remove the mods that need it. What scripts kept with `Fusion:Store` is in your save, and it's gone once you save
without Fusion Papyrus.

## Languages

The settings page comes in English, French, German, Italian, Spanish, Latin American Spanish, Polish, Brazilian Portuguese,
Russian, Japanese, Korean, Traditional Chinese and Simplified Chinese. It follows Fusion Framework's language.

## For mod authors

The script sources are in `Scripts/Source/User`, here and in the release. Make Fusion Papyrus a requirement of your mod and
don't put its files in your own archive.

F4SE plugins can answer some functions themselves: see `include/fusionpapyrus/Providers.h`.

## Building from source

Needs Visual Studio with C++23 and [xmake](https://xmake.io). Clone with submodules, then:

```
xmake f -p windows -a x64 -m releasedbg -y
xmake build FusionPapyrus
```

The DLL, its settings file and the translation tables are staged in `F4SE/Plugins`. Compile the scripts in
`Scripts/Source/User` with the Creation Kit's compiler.

Projects whose functions it follows, and credits: [THIRD_PARTY.md](THIRD_PARTY.md). How AI tools were used:
[AI_CONTRIBUTIONS.md](AI_CONTRIBUTIONS.md).

## License

Copyright (C) 2026 Bryant21

Fusion Papyrus is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version
(`GPL-3.0-or-later`). See [LICENSE](LICENSE).
