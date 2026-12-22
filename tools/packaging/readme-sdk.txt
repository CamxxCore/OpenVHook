OpenVHook SDK
=============

Everything needed to build an .asi mod against OpenVHook, a standalone, fully
open source script hook for Grand Theft Auto V and Grand Theft Auto VI.

https://github.com/CamxxCore/OpenVHook


Contents
--------

GUIDE.md                how to write a mod for either game; start here
inc\natives.h           the game natives, typed
inc\enums.h             script enums
inc\types.h             the types natives.h uses
inc\nativeCaller.h      the native call helpers natives.h uses
inc\main.h              the script hook API: scripts, native calls, textures,
                        keyboard, entity pools
inc\openvhook.h         OpenVHook's additions to the Script Hook V API
inc\gameVersions.inc    the game version list main.h uses
inc\vi\Enums.h          more Grand Theft Auto VI enums
inc\vi\ModelKeys.h      Grand Theft Auto VI vehicle, ped and object model keys
lib\ScriptHookV.lib     import library for OpenVHook's ScriptHookV.dll
samples\NativeTrainer   a complete example mod for Grand Theft Auto VI


Choosing the game
-----------------

The headers cover both games. Define OPENVHOOK_GTA_VI in your project's
preprocessor definitions to get the Grand Theft Auto VI natives, enums and
types; leave it undefined to get the Grand Theft Auto V ones.

The two sets are not interchangeable: the hashes differ, many natives changed
name or arguments, and on Grand Theft Auto VI entities and vectors take two
argument slots.


Building a mod
--------------

1. Create an x64 DLL project and set its target extension to .asi.
2. Add inc to the include directories and include natives.h.
3. Define OPENVHOOK_GTA_VI if the mod is for Grand Theft Auto VI.
4. Link lib\ScriptHookV.lib.
5. Register your script from DllMain with scriptRegister and unregister it
   with scriptUnregister. See inc\main.h for the full API.

A mod built this way depends only on ScriptHookV.dll.


The sample
----------

Open samples\NativeTrainer\NativeTrainer.vcxproj in Visual Studio 2026 (v145
toolset, Windows SDK 10.0.26100.0) and build the x64 platform. The result is
samples\NativeTrainer\bin\<Configuration>\NativeTrainer.asi. Its own
README.md lists the controls and features.

The sample carries its own natives.h beside trainer.cpp and takes only main.h
from inc.


Credits and license
-------------------

The headers in inc are the Script Hook V SDK files by Alexander Blade
(http://www.dev-c.com) with OpenVHook's additions for Grand Theft Auto VI.
Grand Theft Auto VI native names and argument layouts come from ScriptHook VI
NativeDB (modpapi/scripthook-vi), used with changes under CC BY 4.0, and from
OnlyMoisties/gta6-native-db by XeMo. The enums and model keys in inc\vi, and
several native names, come from Kerosene (https://kerosene.gg) by ACDevkit and
the Kerosene contributors, under the MIT license.

OpenVHook itself is distributed under the GNU General Public License,
version 2; see LICENSE.txt.
