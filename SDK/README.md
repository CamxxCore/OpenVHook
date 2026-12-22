# Writing mods with the OpenVHook SDK

A mod is a DLL renamed to `.asi`. It links `SDK/lib/ScriptHookV.lib`, includes the headers in `SDK/inc` and registers
a script function that OpenVHook runs on the game's script thread.

```cpp
#include "natives.h"

static void ScriptMain() {

	for ( ;; ) {
		// call natives here
		scriptWait( 0 );
	}
}

BOOL APIENTRY DllMain( HMODULE module, DWORD reason, LPVOID ) {

	if ( reason == DLL_PROCESS_ATTACH ) scriptRegister( module, ScriptMain );
	if ( reason == DLL_PROCESS_DETACH ) scriptUnregister( module );
	return TRUE;
}
```

[examples/NativeTrainer](../examples/NativeTrainer) is a complete Grand Theft Auto VI mod with a menu.

## Two ways to target Grand Theft Auto VI

### 1. Build against Grand Theft Auto VI's own natives

Define `OPENVHOOK_GTA_VI` for the whole project before including any SDK header. `natives.h` then declares the 6,829
natives of Grand Theft Auto VI 1.0.2.1 with their own hashes, and `types.h` switches to the game's argument layout:

- **Handles are 16 bytes.** `Entity`, `Ped`, `Vehicle` and `Object` are `ScrGuid` (two 8-byte slots). Compare them
  with `==`; there is no integer handle and `0` is not a handle.
- **Vectors are two slots.** `Vector3` is `x, y, z` and four bytes of padding.
- **`Hash` is 64 bits, `Hash32` is 32 bits.** Model names hash with `GetModelHash( name )` (64-bit); weapons,
  animations, clothing and other data names hash with `GetHashKey32( name )` (32-bit joaat). Both are in `natives.h`.
- **Angles are radians.**
- **Creating an entity is asynchronous.** `CREATE_PED`, `CREATE_VEHICLE` and the `_ASYNC` creation natives return a
  task, not the entity.
- **A struct argument** is packed with `nativeStruct( field, ... )` from `nativeCaller.h`.

Names in `natives.h` come in three grades: a plain name is the game's own name for the native; a name with a leading
underscore is a working name for a native whose behaviour was read from its handler; `_0x<hash>` is a native nobody
has named yet. Parameters called `p0`, `any1`, `b3` and so on are positional: their meaning is not known. The comment
after a declaration carries what is known about it.

### 2. Build against Grand Theft Auto V's natives

Without `OPENVHOOK_GTA_VI` the SDK is the Script Hook V SDK, and a mod built with it, including an existing Grand Theft
Auto V mod with no changes, runs on Grand Theft Auto VI: OpenVHook translates each Grand Theft Auto V native it knows to
the Grand Theft Auto VI native that does the same job. The mod keeps integer handles, degrees and synchronous
`CREATE_PED`, `CREATE_VEHICLE` and `CREATE_OBJECT`.

About 1,400 of Grand Theft Auto V's natives are translated. **A native that is not translated returns zero and does
nothing.** OpenVHook writes one line per such native to `OpenVHook.log` the first time it is called:

```
[Warning] Native 3A618A217E5154F0 is not in this build and maps to no native of it; calls return zero
```

Read that log first when a ported mod misbehaves. Grand Theft Auto V's 2D drawing natives (`DRAW_RECT`, the text
natives, `DRAW_SPRITE`) are drawn by OpenVHook: text uses Windows fonts, and a sprite's texture comes from
`textures\<dictionary>\<name>.png` beside `ScriptHookV.dll`, or for common menu shapes from a built-in stand-in. Its
Scaleform natives are not translated: a mod that draws with them shows nothing there.

A native called by its Grand Theft Auto VI hash is not translated: it takes and returns Grand Theft Auto VI's types.
The Grand Theft Auto V headers have no 16-byte handle type, so a mod that needs both builds its Grand Theft Auto VI
calls in a source file compiled with `OPENVHOOK_GTA_VI`, and never passes a Grand Theft Auto V integer handle to them.

## Knowing which game is running

`openvhook.h` declares OpenVHook's additions to the Script Hook V interface. Script Hook V does not export them, so a
mod that must also load under Script Hook V looks them up with `GetProcAddress` on `ScriptHookV.dll`.

```cpp
OpenVHookGameInfo info = {};
info.size = sizeof( info );
if ( OpenVHook_GetGameInfo( &info ) && info.game == OPENVHOOK_GAME_GTAVI ) {
	// info.imageBase, info.imageSize: the game's image, which is not always the process's main module
}
```

Do not scan `GetModuleHandle( NULL )` for patterns: use `imageBase` and `imageSize`. A byte pattern written for Grand
Theft Auto V does not match Grand Theft Auto VI; guard such code with the game check.

## Drawing and input

- `createTexture( path )` and `drawTexture` draw 2D images over the game on both games (Direct3D 11 and 12).
  `createTexture` needs an absolute path. `createTextureFromMemory( rgba, width, height )` and `updateTexture` need
  Direct3D 12.
- `showNotification( text, seconds )` asks the game to show a message; it returns false when the game refuses it.
- `keyboardHandlerRegister` delivers key events; `WndProcHandlerRegister` delivers every window message.
- `worldGetAllPeds`, `worldGetAllVehicles` and `worldGetAllObjects` list the live entities. `worldGetAllPickups` lists
  pickups on Grand Theft Auto V and nothing on Grand Theft Auto VI.

## Threads

Natives run on the script function OpenVHook calls. `scriptWait( ms )` yields to the game; a script function that never
yields freezes the game. A mod that calls natives from a thread of its own while its script function is blocked
registers a wait function with `OpenVHook_SetThreadWait`, so that natives that need the game to advance (entity
creation) can wait on that thread.

## When a native faults

OpenVHook catches a fault inside a native and the call returns zero. A native that faults three times in a row returns
zero for ten seconds, then is tried again. Each fault is logged in `OpenVHook.log` with the native's hash and the
faulting address.

## Logs

`OpenVHook.log` is written next to `ScriptHookV.dll` and `asiloader.log` next to the loader DLL. Attach both to a bug
report, with the mod's own log.
