# VI script host checks

## Offline

Run `tests/RunScriptHostsVI.ps1` from the repository root in x64 Developer PowerShell
with the project dependencies installed. The test uses Windows fibers and the
production registry with simulated game callbacks. It checks callback identity,
waits, cancellation, stock tick forwarding, ID reuse, pool exhaustion and separate
creation results. Its timings include the simulated loop and yielding callbacks.
They cannot predict frame rate in the game.

## In-game smoke test

Build the release DLL first. From the same shell, build the test ASI with the
matching import library.

```powershell
cl.exe /nologo /O2 /EHsc /MD /LD /std:c++20 tests\LegacyCreationVI.cpp Build\Release\ScriptHookV.lib /Fo:Build\Release\LegacyCreationVI.obj /link /OUT:Build\Release\LegacyCreationVI.asi
```

Use an isolated offline session with the ASI as the only plugin. It creates and
deletes a copy of the player's ped and a copy of a loaded vehicle. Choose a
location with a vehicle within 150 game units. The log is next to the ASI as
`LegacyCreationVI.asi.log`. Use lines from the current process only.

A pass requires both the `ped` and `vehicle` records to show `ok=1`. Each new
handle must differ from the source, exist and have the requested type and model.
A missing source is inconclusive. The final `end` alone is insufficient evidence.
Remove the ASI from the test directory before normal play.

## Frame time

Use the same save, camera, resolution and settings. Compare the unmodified host,
the hook with the smoke script after it returns, and the hook with a continuously
yielding plugin. Exclude startup, menus and cutscenes. Keep frame samples from
comparable draw counts and report the observation length. A GPU removal or
unconfirmed plugin unload invalidates a comparison across the transition.
