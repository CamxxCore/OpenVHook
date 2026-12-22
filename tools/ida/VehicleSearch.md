# GTA VI vehicle search and component profiles

**For the V compatibility port.** VI's closest-vehicle filter accepts only the component profile that the engine installs during vehicle mission setup. Vehicles created with profile 9 are real pool vehicles. Several creation paths explicitly request 9. A V-style search that should find ordinary cars needs its own eligibility decision at the legacy command boundary. Writing 6 into an entity would leave the engine's component configuration inconsistent.

## Binary evidence

Addresses are preferred VAs in `game_scarlett_master.exe`, Xbox Series 1.0.2.1, PE timestamp 1794606036, image base `0x140000000`, input SHA-256 `e95020b2fa4a721db3df59fdecf75621730ac559d8835252f6c3b658d5a08993`. Function and field labels below describe observed behavior. The original enum spellings are unknown.

| VI address | What establishes the interpretation |
| --- | --- |
| `0x144A824C0` / `0x144AB3780` | The native handler holds the search lock and returns a two-cell entity reference. Its worker gets up to 1,024 spatial hits, compares squared distances, filters each closer hit, and creates a reference for a winner. |
| `0x144AAD3A0` | Shared predicate checks vehicle subtype (`+FA`), model, search flags, component-dependent candidacy and occupied seats. At `0x144AAD603` it loads the unsigned word at `+C0`. Its final call at `0x144AAD60A` goes to `0x143D56410`, which returns exactly `value == 6`. Two other search workers call this predicate. |
| `0x145ADAF20` | Registers profile IDs 6, 7, 8 and 9 against entity family 2. Each gets a component policy table. For instance, the row written by `0x1457D7A90` receives policy 2 in the profile-6 initializer and policy 1 in the profile-9 initializer. Adjacent registrars assign profiles 1..5 to peds and 10..15 to objects. |
| `0x14014FB70` | Synchronous change writes the request to `CEntity+0xC2`, invokes its registered callback, and calls `0x14014FC20` to reconcile the component set. The write to `+C0` at `0x14014FBE3` commits the profile. The deferred request at `0x1413C72A0` can leave active and requested different. |
| `0x140CB60A0` / `0x140CB64F0` | The script-entity extension registration callback, when its boolean is true and it has a target, calls entity vtable slot `+398`. For vehicles that leads to mission setup, which requests an immediate switch to 6 if needed. |
| `0x1413C6CD0` / `0x1413C6EB0` | The extension cleanup callback can dispatch vehicle vtable slot `+3A0`. The vehicle selects its post-mission profile at `0x1413C7040`. A request other than 6 passes through. For 6, the component tests choose selector 2, 4 or 5, which map to 9, 6 and 9 respectively. Cleanup can therefore keep 6. |
| `0x145288BB0` / `0x14674BDB0` | The selector uses eight 16-bit entries: `[9,9,9,9,6,9,9,9]`. Out-of-range unsigned selectors return 6. One factory path supplies selector 7 at `0x140791AC7` and writes the result to request `+644` at `0x140791B1C`. Entity initialization copies that word to `+C2` at `0x140F3DF31`. Another builder at `0x145287E70` selects 1 and also requests 9. |
| `0x143C2FD10` | The population native reads bits 18..21 of `CDynamicEntity+0xE8` and translates the value. The vehicle filter's earlier candidate check also uses those bits. Entity family lives at `+30` and vehicle subtype at `+FA`. These fields answer independent questions. |

The V PDB names the analogous lifecycle methods. `CScriptEntityExtension::OnRegistration` at `0x140A43098` calls `CVehicle::SetupMissionState` when registering a new object. `CScriptEntityExtension::Cleanup` at `0x140A35184` can call `CVehicle::CleanupMissionState`. In that build `vehicle_commands::CanVehicleBeGrabbedByScript` at `0x140D54004` returns true after its model, deletability and occupant checks pass. V's own `CEntity+0xC0` is a flags field. Offsets, vtable slots and enum numbers in the table above belong to VI.

## Bed evidence and compatibility behavior

The archived run counted 400 vehicles and found one within 2.9 m. All nine positions returned zero with both flags 0 and 70. All ten printed filter samples had profile 9. Four seatless samples passed the earlier candidate check, so the final equality alone explains those four rejections in the current shim. The other six samples do not establish which gate decided the result. The trace does not identify the creation path of any individual vehicle. [Queries](../../Build/Checks/20261216-212415/scripts_FaultsVI3.log) and [candidate trace](../../Build/Checks/20261216-212415/bin_OpenVHook.log).

For legacy behavior, scope the V eligibility decision to the mapped V command. Preserve the caller's radius, model, subtype/flags, distance ordering, occupancy and mission/deletion restrictions. Evaluating ordinary profile-9 cars there does not require taking script ownership. Keep component requirements specific to the consumer. A spatial match alone does not make a seatless vehicle usable by a seating operation. A change to the shared VI predicate would also affect retail random-vehicle searches.

For a discriminating bed check, use the same live car and model-specific query before mission setup, after a genuine script registration, and after release. Record its ID including generation, both profile words, population bits, seat-component presence, final-gate reach and returned handle. Account for the deferred request on release and for earlier flag/candidate failures. This sequence is a proposed verification, not a reproduced run.

## Layout header

[ViEngineTypes.h](ViEngineTypes.h) imports as C declarations in a 64-bit IDB. Build it with `VI_CHECK_LAYOUT` for compiler offset and size assertions. `ViCEntity` is 0xE0 (sized delete at `0x142742700`), and `ViCDynamicEntity` is 0x100 (sized delete at `0x14274F720`). The vehicle factory constructs its derived objects directly into 0x100-byte slots from the named Vehicles pool. The pool initializer at `0x1424DE2E0`, factory at `0x140F3E640`, and derived constructor at `0x140A8A8E0` establish a 0x100-byte vehicle layout despite the many components stored separately. Types suffixed `Prefix` describe just the mapped portion.

Public corroboration includes the transform, seat fault, and live vehicle pool walk in the [Kerosene world handbook](https://kerosene.gg/research/handbook/world-and-camera/). The script-versus-engine distinction matters here: a two-cell entity reference, packed ECS ID, pool slot, and in-memory vehicle each have a different representation.
