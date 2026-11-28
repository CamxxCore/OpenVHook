# NativeTrainer

A Grand Theft Auto VI port of the ScriptHookV *NativeTrainer* sample for OpenVHook. The menu is drawn with the
loader's texture API, and every action and toggle calls game natives on the game's script thread.

![Player page](screenshots/player.png)

## Building

`NativeTrainer` is part of `OpenVHook.sln` and builds after the loader, linking the `ScriptHookV.lib` import library
from the same configuration. The output is `Build\<Configuration>\NativeTrainer.asi`.

## Installing

Copy `NativeTrainer.asi` into the `scripts` folder next to OpenVHook's `ScriptHookV.dll`. On Grand Theft Auto VI,
OpenVHook loads every `*.asi` and `*.dll` in that folder. The trainer writes `NativeTrainer.log` beside itself.

## Controls

| Key | Action |
|---|---|
| F4 | Show or hide the menu |
| Up / Down, Numpad 8 / 2 | Move the selection |
| Enter, Numpad 5 | Select an item or flip a toggle |
| Backspace, Numpad 0 | Back to the previous page |

## Features

| Page | Items |
|---|---|
| Player | Heal, clear wanted level, never wanted, invincible, police ignore player, log player info |
| Teleport | Forward 50 m, up 100 m, save position, return to saved position |
| Weapon | No reload |
| Vehicle | Fix, boost forward, invincible |
| World | Moon gravity, random cops, random trains, random boats, kill nearby peds, destroy nearby vehicles |
| Time | Hour forward, hour backward, clock paused, sync with system time |
| Weather | Wind, clear weather override |
| Misc | Next radio track |

Toggles are applied when they change and, where the game would otherwise undo them, again on every tick, as the
original sample does.

| Teleport | Weapon |
|---|---|
| ![Teleport](screenshots/teleport.png) | ![Weapon](screenshots/weapon.png) |

## Not yet available

These parts of the original sample need natives whose Grand Theft Auto VI handlers are not identified yet: the skin
changer and player model, vehicle spawning, weapon giving, armour, setting a wanted level, explosive and fire ammo,
super jump, run and swim multipliers, setting the weather, teleport to marker, and on-screen notifications.

## Native hashes

Native hashes are read from the game's own native handlers. Native names and argument layouts come from a public
Grand Theft Auto VI native database licensed under CC BY 4.0. Entities and vectors occupy two 8-byte argument slots.

`natives.h` declares all 6829 Grand Theft Auto VI natives: hand-written wrappers for the ones the trainer uses, and
prototypes generated from the native handlers for the rest. Those are named where a name is known and `_0x<hash>`
otherwise, and `void *` marks an argument slot whose meaning is not known yet.
