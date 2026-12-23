# OpenVHook changelog

## After version 1.0.2 (not yet released)

- **An install helper.** `Install.cmd` in the download finds your Grand Theft Auto V or VI folder and any LarpCity or
  LarpMoreBetter harness on the computer, puts OpenVHook's files where that setup loads them from, and shows you the
  folder your mods go in. It can also install Script Hook V .NET from a copy you have downloaded, and shows where .NET
  mods go. The first file it replaces is kept beside it with `.previous` added to its name.
- **Notifications and subtitles.** Grand Theft Auto V mods that post a notification to the feed or print a line at the
  bottom of the screen now show it on Grand Theft Auto VI: notifications stack on the left above the radar, and the
  printed line appears at the bottom centre. They stay up for their full time while the mod waits.

For Grand Theft Auto V menus on Grand Theft Auto VI:

- **Closer fonts.** Menu text uses Windows fonts nearer to Grand Theft Auto V's, and no longer depends on a font that
  a standard Windows lacks. If you have the game's own fonts installed, or put their files in a `fonts` folder beside
  `ScriptHookV.dll`, those are used instead.
- **More stand-in artwork.** The toggle lights of menu rows, the gradient of menu bars, the footer arrows, and the
  globe and moving light some menus lay over their title box are now drawn. Menu backdrops are more see-through, as
  they are in Grand Theft Auto V.

## Version 1.0.2 (22 December 2026)

This lists everything added since 28 November 2026, so it also covers versions 1.0.0 and 1.0.1.

OpenVHook now runs on **Grand Theft Auto VI** as well as Grand Theft Auto V, and many mods built for Grand Theft Auto V
can run on Grand Theft Auto VI without being rebuilt. Before 28 November the code had last changed in May 2021 and
supported Grand Theft Auto V only; that is the "Before" column below.

### At a glance

| | Before | Now |
|---|---|---|
| Games supported | Grand Theft Auto V | Grand Theft Auto V and Grand Theft Auto VI (1.0.2.1) |
| Grand Theft Auto VI natives in the SDK | 0 | 6,829 |
| Grand Theft Auto V natives that work on Grand Theft Auto VI | 0 | 1,400 |
| Grand Theft Auto VI model keys (vehicles, peds, objects) | 0 | 7,627 |
| Grand Theft Auto VI enums | 0 | 21, with 1,841 values |
| Grand Theft Auto V version IDs recognised | 18, up to build 617 | 104, up to build 3889 |
| Grand Theft Auto V native hash revisions | 24 | 28 |
| Functions a mod can call | 22 | 29 |
| Overlay | Direct3D 11 | Direct3D 11 and Direct3D 12 |
| ASI loader | Not included | Included (`dinput8.dll` or `xinput1_4.dll`) |

---

## For players

### New

- **Grand Theft Auto VI support.** Mods made for Grand Theft Auto VI, and many made for Grand Theft Auto V, load and run.
- **Built-in ASI loader.** You no longer need a separate one. Use `dinput8.dll`, or `xinput1_4.dll` if that does not work
  in your setup. Use only one of them.
- **Works with harnesses and custom launchers.** OpenVHook finds the game even when another program runs it, and copes
  with hosts that change parts of the game's code or read the mouse themselves. The README has general setup steps. If
  the files must go somewhere else, set `OPENVHOOK_ASI_DIR` to that folder.
- **The same mod folders on both games.** Put `.asi` files beside `ScriptHookV.dll`, or in an `asi` or `plugins` folder
  next to it.
- **Newer Grand Theft Auto V builds** are recognised, up to 1.0.3889.

### More stable

- A native that crashes no longer takes the game with it: the call returns zero and the fault is logged. A native that
  faults three times in a row is paused for ten seconds, then tried again.
- A second copy of OpenVHook in the same game is refused instead of clashing with the first.
- Fixed crashes caused by very long log messages and by empty `.asi` files.
- Reloading mods while the game runs now cleans up everything a mod had registered or drawn before unloading it.
- The reload feature no longer keeps a whole processor core busy, and release builds are now compiled with optimisation
  turned on.

### Easier to troubleshoot

- When a mod fails to load because a DLL is missing, `OpenVHook.log` says which DLL and what needs it.
- When a native faults, the log gives the native, the type of fault and where in the game it happened.
- Each Grand Theft Auto V native with no translation is logged once, so you can see why part of a mod does nothing.

---

## Grand Theft Auto V mods on Grand Theft Auto VI

The two games differ in ways that would normally break every existing mod: natives have new hashes, entity handles are
four times larger, model names use a longer hash, angles use a different unit, and creating a vehicle no longer returns
the vehicle. OpenVHook hides those differences, so a mod keeps using the Grand Theft Auto V interface it was built for.

### How much is covered

**1,400 Grand Theft Auto V natives now do something on Grand Theft Auto VI:**

- **1,337** are matched to a Grand Theft Auto VI native. In 1,020 of these OpenVHook also adapts the arguments or the
  result. The other 317 pass straight through.
- **63** more have no direct match, so OpenVHook does the work or supplies the answer itself.

1,356 of the 1,400 are among the 5,181 Grand Theft Auto V natives in the SDK header, which is 26% of that list. The other
44 were added to Grand Theft Auto V later. Mods built against any of the 28 known revisions of Grand Theft Auto V's
native hashes are recognised.

Coverage is much higher in the areas single-player mods use than in online features:

| Area | Working | Of | Share |
|---|---:|---:|---:|
| Time | 13 | 16 | 81% |
| Decorators | 10 | 13 | 77% |
| Entities | 114 | 161 | 71% |
| Fire and explosions | 10 | 16 | 62% |
| Interiors | 20 | 35 | 57% |
| Raycasts and shape tests | 6 | 11 | 55% |
| Vehicles | 251 | 519 | 48% |
| Controls | 21 | 46 | 46% |
| Tasks and AI | 125 | 281 | 44% |
| Streaming | 51 | 118 | 43% |
| Peds | 224 | 570 | 39% |
| Paths and roads | 20 | 55 | 36% |
| Cameras | 71 | 214 | 33% |
| Weapons | 29 | 87 | 33% |
| Player | 61 | 212 | 29% |
| Objects | 28 | 105 | 27% |
| Graphics | 68 | 323 | 21% |
| Gameplay and weather | 61 | 301 | 20% |
| Audio | 44 | 233 | 19% |
| User interface | 50 | 451 | 11% |
| Networking | 40 | 702 | 6% |
| Cutscenes, statistics, online shop, Social Club | 1 | 390 | under 1% |

The table leaves out some smaller groups, such as ropes, water, item sets and phone natives. The figures count natives
that have a translation; they have not all been tested one by one in the game.

### What is converted for you

| Your mod uses | OpenVHook converts it to |
|---|---|
| Whole-number entity handles | Grand Theft Auto VI's 16-byte references, and back (767 natives) |
| Three separate numbers for a position | One vector (143 natives) |
| 32-bit model hashes | 64-bit model keys, both ways, for 7,627 vehicles, peds and objects |
| Text names (animations, effects, weather, cameras and others) | Hashes (71 natives) |
| Degrees | Radians, both ways (35 natives) |
| Control numbers | Grand Theft Auto VI's named actions, for all 363 Grand Theft Auto V controls |
| Vehicle engine, body and fuel tank health from 0 to 1000 | Grand Theft Auto VI's 0 to 1 scale, both ways |
| Ped combat settings | The matching Grand Theft Auto VI setting: 52 of 91 combat flags and 18 of 31 combat values |

### What is rebuilt

- **Spawning.** `CREATE_PED`, `CREATE_VEHICLE`, `CREATE_OBJECT` and `CREATE_OBJECT_NO_OFFSET` wait for the game and
  return a usable handle, as they do on Grand Theft Auto V.
- **Changing the player model.** `SET_PLAYER_MODEL` keeps the player's position, heading and vehicle seat.
- **Menus and on-screen text.** 30 drawing natives, covering rectangles, sprites, text, text measurement and texture
  size. Text uses Windows fonts that stand in for the game's.
- **Armour.** The three armour natives work with Grand Theft Auto VI's six armour slots.
- **Menu keys and mouse.** Reading a control that a mod has disabled works again, through Grand Theft Auto V's default
  keyboard and mouse bindings. This includes a mouse pointer, clicks and the wheel. Locking the controls also stops the
  mouse from turning the camera.
- **Finding vehicles.** `GET_CLOSEST_VEHICLE` and `GET_RANDOM_VEHICLE_IN_SPHERE` no longer fault, and they return ordinary
  traffic.
- **Listing the world.** The functions that list all vehicles, peds and objects work. More than 4,400 objects were
  listed at once in testing.
- **Weather, waypoints, blips, ground and water height, scenarios, particle effects and gunshots** have hand-made
  translations where the two games' natives do not line up.
- **Online-only questions.** 23 natives, mostly network ownership and IDs, get the answer a single-player mod expects.

### Known limits

- **Untranslated natives return zero and do nothing.** `OpenVHook.log` lists each one the first time it is called.
- **Scaleform is not supported**, so mods that build their interface with it show nothing there.
- **Mods that read or patch Grand Theft Auto V's memory** will not work until they are updated.
- **Script globals are not available** on Grand Theft Auto VI, and pickups cannot be listed.
- **Models that only exist in Grand Theft Auto V** are replaced with a model of the same kind already in the world. The
  log says when this happens.
- **Game textures from Grand Theft Auto V are not included.** Common menu shapes have built-in stand-ins. For anything
  else, put a PNG at `textures\<dictionary>\<name>.png` beside `ScriptHookV.dll`.
- `SET_AMMO_IN_CLIP` is blocked on purpose, because the matching Grand Theft Auto VI native crashes the game.
- `SET_ENTITY_PROOFS` and the two natives that freeze and unfreeze a radio station are translated but not yet confirmed
  in the game.

---

## For mod developers

### Grand Theft Auto VI SDK

Define `OPENVHOOK_GTA_VI` before including the SDK to use Grand Theft Auto VI's own natives and types. Leave it out to
build for Grand Theft Auto V as before.

- **6,829 natives**, every one in version 1.0.2.1, in 54 groups:
  - 1,643 with the game's own name;
  - 709 with a working name (these start with an underscore);
  - 4,477 not yet identified, listed by hash.
- **21 enums with 1,841 values**: controls, vehicle, ped and weapon models, weapons, explosions, weather, vehicle mod
  slots, blip icons and styles, combat settings and others. 108 of the values are still known only by their hash.
- **7,627 model keys**: 4,760 objects, 2,540 peds and 327 vehicles (`SDK/inc/vi/ModelKeys.h`).
- **Types that match the game**: 16-byte `Entity`, `Ped`, `Vehicle` and `Object` handles, 64-bit `Hash`, 32-bit
  `Hash32`, two-slot `Vector3`, and new `Volume`, `Prompt`, `ItemSet` and `AnimScene` handles.
- **`nativeStruct`** packs arguments for natives that take a structure.

The Grand Theft Auto V side of the SDK keeps its 5,180 natives and 37 enums, and gains `IS_MODEL_A_PED`.

### New functions

| Function | What it does |
|---|---|
| `createTextureFromMemory` | Makes a texture from pixels in memory (Direct3D 12 only) |
| `updateTexture` | Replaces a texture's pixels (Direct3D 12 only) |
| `showNotification` | Shows a message through Grand Theft Auto VI's own feed |
| `OpenVHook_GetGameInfo` | Says which game and build is running and where its code is in memory |
| `OpenVHook_SetThreadWait` | Lets a mod create entities from its own threads |
| `OpenVHook_GetEntityReference` | Turns a Grand Theft Auto V handle into a Grand Theft Auto VI reference |
| `OpenVHook_GetEntityHandle` | Turns a Grand Theft Auto VI reference into a Grand Theft Auto V handle |

The four `OpenVHook_` functions are not in Script Hook V. Look them up with `GetProcAddress` if your mod must also run
there.

### Guides and examples

- `SDK/README.md` explains both ways to target Grand Theft Auto VI.
- `examples/NativeTrainer` is a complete Grand Theft Auto VI trainer with source.

---

## Before you upgrade

- **From 1.0.1 or older on Grand Theft Auto VI: the `scripts` folder is no longer read.** Move your `.asi` mods beside
  `ScriptHookV.dll`, or into an `asi` or `plugins` folder next to it.
- **Grand Theft Auto V mods now load from the folder `ScriptHookV.dll` is in**, not the folder the game's `.exe` is in.
  In a normal install these are the same folder.
- **If you build OpenVHook yourself**, you now need Visual Studio 2026 and vcpkg.
- **If your mod draws with `drawTexture`**, check its sizes: they now match Script Hook V, so images drawn with
  workaround sizes may change.
