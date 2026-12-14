# GTA V Legacy compatibility checks

Keep `SDK/inc/gameVersions.inc` beside `main.h` when packaging the SDK. The
shared list uses [ScriptHookVDotNet v3 IDs](https://github.com/scripthookvdotnet/scripthookvdotnet/blob/main/source/scripting_v3/GTA/GameVersion.cs).
The v2 enum has a one-position offset. ID 22 retains the Steam 757.4 name
documented in the v3 source. IDs 0 through 17 match Script Hook V SDK 1.0.617.1a.
An enum entry does not establish support for the executable. File versions
from 2372 to 2699.0 do not identify the storefront. They report the Steam
ID when steam_api64.dll is loaded and the other storefront's ID otherwise.
Unified file versions start with 2699.16.

The [revision thresholds](https://github.com/citizenfx/fivem/blob/master/code/components/rage-scripting-five/src/TableBuilder.cpp)
and [numeric reference](https://github.com/citizenfx/fivem/blob/master/code/components/rage-scripting-five/include/CrossMapping_Universal.h)
are separate from the SDK IDs. Column 23 starts at 2189.0 for both storefronts.
Columns 24 through 27 start at 2372, 2545, 2802 and 2944 respectively.
The last column is used for later builds in this dataset. A zero in a target
column means absent. Reusing an earlier nonzero value would give a stale hash.

To verify against a local copy of the reference, run
`python tools/GenerateNativeRevisions.py CrossMapping_Universal.h --check`.
Omitting `--check` regenerates the table. The generator reads numeric cells
only and checks for ambiguous aliases and missing SDK hashes. The table is
also used by the GTA VI native mappings. Review changes to its alias targets
before accepting a new dataset.

## Offline check

To check the Legacy thread vtable independently from an x64 Visual Studio
developer prompt, run the following at the repo root.

```bat
if not exist Build mkdir Build
cl /nologo /O2 /std:c++20 /EHsc /Fo:Build\LegacyThreadSnapshot.obj /Fe:Build\LegacyThreadSnapshot.exe tests\LegacyThreadSnapshot.cpp
Build\LegacyThreadSnapshot.exe
```

Build 3889 calls the sixth virtual method at byte offset 0x28 to collect
thread snapshots, even when no script is running. The test calls that slot
directly and checks active and empty records plus both neighboring slots.
Checking sizeof(scrThread) alone misses a missing virtual method.

From an x64 Visual Studio developer prompt at the repo root, build the
Release DLL first. Use an isolated output folder with its matching import
library. The commands below assume both are in Build\LegacyStartup.

```bat
rc /fo Build\LegacyStartup\LegacyVersion.res tests\LegacyVersion.rc
cl /O2 /std:c++20 /EHsc /Fo:Build\LegacyStartup\ tests\LegacyCompatibility.cpp OpenVHook\Scripting\NativeInvoker.cpp OpenVHook\Scripting\NativeRevisions.cpp OpenVHook\Scripting\ScriptFunctions.cpp OpenVHook\Compat\VCompat.cpp OpenVHook\Compat\MappedNatives.cpp OpenVHook\Compat\EntityCreation.cpp OpenVHook\Compat\NativeMappings.cpp OpenVHook\Utility\Game.cpp OpenVHook\Utility\PEImage.cpp OpenVHook\Utility\Log.cpp OpenVHook\Utility\General.cpp OpenVHook\Utility\Pattern.cpp OpenVHook\Utility\Hooking.cpp Build\LegacyStartup\LegacyVersion.res /Fe:Build\LegacyStartup\LegacyCompatibility.exe
cl /O2 /std:c++20 /EHsc /MD /LD /Fo:Build\LegacyStartup\ tests\LegacySmoke.cpp Build\LegacyStartup\ScriptHookV.lib /Fe:Build\LegacyStartup\LegacySmoke.asi
Build\LegacyStartup\LegacyCompatibility.exe --load-smoke
```

The host embeds a synthetic file version. It checks SDK ordinals, native
translation, and OVH's local x64 layouts. The tests cover plain and encoded
native buckets, missing hashes, invalid counts, lookups before the natives are
bound, and GTA VI handlers called directly and through a native mapping.
Inconsistent thread fields are checked at compile time in ScriptEngine_V.cpp.
Check OpenVHook.log for registration and unregistration. The host has no game
scheduler and cannot tick the ASI.

## Legacy dump checks

Use the same signatures on each executable. Count every match across the
mapped image up to SizeOfCode, including the second code section. OVH stops
at the first match. Require one match per target and verify the resolved
address independently. In 1011 the thread ID store is in the second section.
The thread array must agree with CreateThread and the loading-screen state
must agree with the value cleared by CLoadingScreens::Shutdown.

The script handler displacement read from Kill is 0x110 in 1011 and 0x118
in 3889. Update and Initialise must agree with that displacement. The
registration table uses plain entries in 1011 and encoded entries in 3889.
The registration signature follows the program's native count and list
loads into the table reference. The invoker checks the occupied bucket
heads before following links. These observations are independent of the
SDK version ID.

## Startup order

The update thread takes startup one step per pass, in this order: attach
to the game window, hook the overlay, locate the script runtime by its
signatures, wait for the script thread collection, attach the script
thread. A step that is still waiting on the game is tried again on the
next pass. An overlay that cannot be hooked does not stop startup.

The collection has to hold a nonzero count and a non-null array for five
seconds. A cleared collection starts the five seconds over. This wait
follows the initialization worker in ScriptHookV 3889.0 / 1158.13.
OVH owns its script thread and attaches it once. The stock worker also
maintains existing threads on later passes.

## Story Mode evidence

LegacySmoke.asi logs beside itself in LegacySmoke.asi.log. ENTER is written
before the first SDK call. START records the first frame and timer sample.
A fresh ENTER, START and PASS for the same process must show a stable version, advancing frame
and game timers across scriptWait, and an in-range clock hour. The version must be a known ID on
Grand Theft Auto V and VER_UNK on any other title, which the SDK's list does not cover. Zero is both
a valid hour and the SDK failure default, so it cannot prove clock lookup. Compare the ID
against the actual Legacy executable version. A previous run's log, a load
message, or a lone START is insufficient. This smoke does not establish
correctness of every signature, entity pool, vector return, or native.
