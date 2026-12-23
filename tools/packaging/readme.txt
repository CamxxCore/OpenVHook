OpenVHook
=========

OpenVHook is a standalone, fully open source script hook for Grand Theft Auto V
and Grand Theft Auto VI. It is a drop-in replacement for Script Hook V and
includes its own asi loader.

https://github.com/CamxxCore/OpenVHook


Contents
--------

bin\ScriptHookV.dll   the script hook
bin\dinput8.dll       the asi loader
bin\xinput1_4.dll     the same asi loader under another name
Install.cmd           the install helper
CHANGELOG.md          what is new

dinput8.dll and xinput1_4.dll do the same job, so use only one of them. Start
with dinput8.dll; if your mods do not load, remove it and use xinput1_4.dll
instead.

ScriptHookV.dll needs the Microsoft Visual C++ Redistributable (x64), version
14 (2015 or later). Most systems that run the game already have it.


Installing
----------

The quick way: double-click Install.cmd. It finds your game and any harness on
this computer, puts the files in the right place for it, and then shows you
the folder your mods go in. It can install Script Hook V .NET as well if you
have its files. You can also drag a game or harness folder onto Install.cmd to
install there directly.

To install by hand, follow the steps below. They are the same for both games.

1. Copy ScriptHookV.dll and dinput8.dll into the game folder, next to the
   game's .exe.
2. Put your .asi mods in the same folder, or in a folder called asi or plugins
   inside it.

    Game folder
        GTA6.exe            (GTA5.exe for Grand Theft Auto V)
        dinput8.dll
        ScriptHookV.dll
        YourMod.asi
        asi
            AnotherMod.asi

Updating from version 1.0.1 or older on Grand Theft Auto VI: the scripts folder
is no longer read. Move your .asi mods to one of the places above.


If you start the game through a third-party or custom launcher
--------------------------------------------------------------

Some setups start the game through another program instead of the game's own
.exe. In that case:

1. Put dinput8.dll next to the program that starts the game.
2. Put ScriptHookV.dll and your mods there too, following the steps above with
   that folder in place of the game folder.

If the files cannot go there, put ScriptHookV.dll and your mods in any folder
you like, and set an environment variable named OPENVHOOK_ASI_DIR to the full
path of that folder before starting the game. dinput8.dll still goes next to
the program that starts the game.


If you run the game through a harness
-------------------------------------

A harness is a program that runs the game for you, with its own folder layout.
The names differ from one harness to the next, so these steps say what to look
for, not exact paths.

1. Find where the harness loads mods from. Many have a folder for it, often
   called mods. If the harness's own notes say it loads ScriptHookV.dll, put
   ScriptHookV.dll in that folder and leave dinput8.dll and xinput1_4.dll out.
   If it has no such folder, use the launcher steps above with the program that
   actually runs the game. It is often in a sub-folder such as bin, and is not
   always the launcher you click.
2. Put your .asi mods beside ScriptHookV.dll, or in a folder called asi or
   plugins inside that folder.
3. Put each mod's data folder where the mod looks for it. Most mods look beside
   the program that runs the game. A mod that shows empty lists or missing
   pictures has almost always lost its data folder.
4. Start the game and look for OpenVHook.log beside ScriptHookV.dll. No log
   means the harness did not load OpenVHook: recheck step 1. In the log, a line
   Loaded "YourMod.asi" means the mod was found. Lines that begin [Warning] or
   [Error] say what did not work.

    Harness folder          (an example; yours may use other names)
        launcher.exe
        bin
            game.exe        (the program that runs the game)
            YourModData     (a mod's data folder)
        mods
            ScriptHookV.dll
            asi
                YourMod.asi

After you update a harness, start the game once and read OpenVHook.log again.


Reporting bugs
--------------

https://github.com/CamxxCore/OpenVHook/issues

Include OpenVHook.log and asiloader.log, which are written next to
ScriptHookV.dll and dinput8.dll. If you are reporting an incompatibility,
include the log file of that mod as well.


License
-------

OpenVHook is distributed under the GNU General Public License, version 2. See
LICENSE.txt. The source code is at the address above.
