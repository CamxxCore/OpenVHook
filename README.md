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

### Grand Theft Auto VI
1. Copy `ScriptHookV.dll` and `dinput8.dll` into the game folder, next to the game's `.exe`.
2. Make a folder called `scripts` in the same place.
3. Put your `.asi` mods in the `scripts` folder.

```
Game folder
    GTA6.exe
    dinput8.dll
    ScriptHookV.dll
    scripts
        YourMod.asi
```

### Grand Theft Auto V
1. Copy `ScriptHookV.dll` and `dinput8.dll` into the game folder, next to `GTA5.exe`.
2. Put your `.asi` mods in the same folder.

```
Game folder
    GTA5.exe
    dinput8.dll
    ScriptHookV.dll
    YourMod.asi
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
Any folder                  <- OPENVHOOK_ASI_DIR points here (Grand Theft Auto VI shown)
    ScriptHookV.dll
    scripts
        YourMod.asi

Folder of the program that starts the game
    dinput8.dll
```

## Making mods
The Script Hook V SDK in the [SDK](SDK) folder works with OpenVHook. [examples/NativeTrainer](examples/NativeTrainer)
is a complete example.

## Building
### Requirements
- Visual Studio 2026 (v145 toolset) with the bundled vcpkg integrated (`vcpkg integrate install`)
- Windows SDK 10.0.26100.0

MinHook and DirectXTK are restored from `vcpkg.json` on the first build.

Open `OpenVHook.sln` and build the `x64` platform. The files land in `Build\<Configuration>`.

## Bug Reporting
Report bugs under [Github Issues](https://github.com/attitus3/OpenVHook/issues).
Make sure to include **OpenVHook.log** and **asiloader.log**, which are written next to `ScriptHookV.dll` and
`dinput8.dll`. If you are reporting an incompatibility, please include the log file of that mod as well.

## Credits
[CamxxCore](https://github.com/CamxxCore), [E66666666](https://github.com/E66666666), [ivanmeler](https://github.com/ivanmeler), [DKingAlpha](https://github.com/DKingAlpha), [JackD111](https://github.com/JackD111), [AteshM](https://github.com/AteshM), [yulon](https://github.com/yulon), [Stricted](https://github.com/Stricted) for all of their contributions towards the project.

[NTAuthority/citizenMP](http://tohjo.eu/citidev/citizenmp) Most of the code is from them. I only changed it up here and there and added my own improvements.

[FiveM](https://fivem.net/) For their hashmap and patterns.

[Alexander Blade](http://www.dev-c.com/) For the ScriptHookV SDK files which can also be used with OpenVHook.
