# OpenVHook
OpenVHook is a standalone, fully open source script hook for Grand Theft Auto V and Grand Theft Auto VI.

## Features
- Compatible with existing asi plugins
- Ability to create standalone mods/scripts
- Drop in replacement for Script Hook V
- Includes its own asi loader
- Works with Grand Theft Auto V and Grand Theft Auto VI

## Installing
A release contains `ScriptHookV.dll`, `dinput8.dll` and `xinput1_4.dll`.

`dinput8.dll` and `xinput1_4.dll` do the same job, so use only one of them. Start with `dinput8.dll`; if your mods do
not load, remove it and use `xinput1_4.dll` instead.

### Grand Theft Auto V and Grand Theft Auto VI
1. Copy `ScriptHookV.dll` and `dinput8.dll` into the game folder, next to the game's `.exe`.
2. Put your `.asi` mods in the same folder, or in a folder called `asi` or `plugins` inside it.

```
Game folder
    GTA6.exe                <- GTA5.exe for Grand Theft Auto V
    dinput8.dll
    ScriptHookV.dll
    YourMod.asi
    asi
        AnotherMod.asi
```

### If you start the game through a third-party or custom launcher
Some setups start the game through another program instead of the game's own `.exe`. In that case:

1. Put `dinput8.dll` next to the program that starts the game.
2. Put `ScriptHookV.dll` and your mods there too, following the steps above with that folder in place of the game
   folder.

If the files cannot go there, put `ScriptHookV.dll` and your mods in any folder you like, and set an environment
variable named `OPENVHOOK_ASI_DIR` to the full path of that folder before starting the game. `dinput8.dll` still
goes next to the program that starts the game.

```
Any folder                  <- OPENVHOOK_ASI_DIR points here
    ScriptHookV.dll
    YourMod.asi

Folder of the program that starts the game
    dinput8.dll
```

### If you run the game through a harness
A harness is a program that runs the game for you, with its own folder layout. The names differ from one harness to
the next (and from one fork of a harness to the next), so these steps describe what to look for, not exact paths.

1. **Find where the harness loads mods from.** Many have a folder for it, often called `mods`. If the harness's own
   notes say it loads `ScriptHookV.dll`, put `ScriptHookV.dll` in that folder and leave `dinput8.dll` and
   `xinput1_4.dll` out. If the harness has no such folder, use the launcher steps above with the program that
   actually runs the game (it is often in a sub-folder such as `bin`, not the launcher you click).
2. **Put your `.asi` mods beside `ScriptHookV.dll`**, or in a folder called `asi` or `plugins` inside that folder.
3. **Put each mod's data folder where the mod looks for it.** Most mods look beside the program that runs the game,
   which in a harness is usually not the folder `ScriptHookV.dll` is in. A mod that shows empty lists or missing
   pictures has almost always lost its data folder. The mod's own notes say where it belongs.
4. **Start the game and check that OpenVHook loaded.** It writes `OpenVHook.log` beside `ScriptHookV.dll`. No log
   means the harness did not load it: recheck step 1. In the log, a line `Loaded "YourMod.asi"` for each mod means
   the mods were found; lines beginning `[Warning]` or `[Error]` say what did not work.

```
Harness folder                  <- an example; your harness may name these differently
    launcher.exe
    bin
        game.exe                <- the program that runs the game
        YourModData             <- a mod's data folder
    mods
        ScriptHookV.dll
        OpenVHook.log           <- written when OpenVHook loads
        asi
            YourMod.asi
```

After updating a harness, start once and read `OpenVHook.log` again: a new harness version can change how the game
is run, and the log names anything OpenVHook could no longer find.

## Making mods
The Script Hook V SDK in the [SDK](SDK) folder works with OpenVHook. [examples/NativeTrainer](examples/NativeTrainer)
is a complete example, and [SDK/README.md](SDK/README.md) explains how to target Grand Theft Auto VI: its own natives or
Grand Theft Auto V's, handles, hashes, drawing, threads and what an untranslated native does.

## Building
### Requirements
- Visual Studio 2026 (v145 toolset) with the bundled vcpkg integrated (`vcpkg integrate install`)
- Windows SDK 10.0.26100.0

MinHook is restored from `vcpkg.json` on the first build.

Open `OpenVHook.sln` and build the `x64` platform. The files land in `Build\<Configuration>`.

## Bug Reporting
Report bugs under [Github Issues](https://github.com/CamxxCore/OpenVHook/issues).
Make sure to include **OpenVHook.log** and **asiloader.log**, which are written next to `ScriptHookV.dll` and
`dinput8.dll`. If you are reporting an incompatibility, please include the log file of that mod as well.

## Credits
[CamxxCore](https://github.com/CamxxCore), [E66666666](https://github.com/E66666666), [ivanmeler](https://github.com/ivanmeler), [DKingAlpha](https://github.com/DKingAlpha), [JackD111](https://github.com/JackD111), [AteshM](https://github.com/AteshM), [yulon](https://github.com/yulon), [Stricted](https://github.com/Stricted) for all of their contributions towards the project.

[NTAuthority/citizenMP](http://tohjo.eu/citidev/citizenmp) Most of the code is from them. I only changed it up here and there and added my own improvements.

[FiveM](https://fivem.net/) For their hashmap and patterns.

[Alexander Blade](http://www.dev-c.com/) For the ScriptHookV SDK files which can also be used with OpenVHook.

ScriptHook VI NativeDB (`modpapi/scripthook-vi`, commit `505c54a`) For Grand Theft Auto VI native names and argument types, used in `SDK/inc/natives.h` and `examples/NativeTrainer/natives.h` with changes under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).

[Kerosene](https://kerosene.gg) by ACDevkit and the Kerosene contributors, MIT, For the Grand Theft Auto VI research tables behind `SDK/inc/vi` and several native names and notes in `SDK/inc/natives.h`.

[OnlyMoisties/gta6-native-db](https://github.com/OnlyMoisties/gta6-native-db) by XeMo For Grand Theft Auto VI native names.

VISE by letilav0 and [ViceHook](https://github.com/0x000NULL/vicehook) by Ethan Aldrich, both MIT, For the name of `_BLIP_SET_TEXT_BY_HASH`.
