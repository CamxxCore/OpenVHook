# Reading vehicle types across the V and VI script boundary

`IS_VEHICLE_ATTACHED_TO_TOW_TRUCK` (VI ID `0xCF8C9C9D77880E7A`) exercises three different function signatures. A script supplies two 16-byte references. The native wrapper receives one frame. Each successful reference lookup returns one engine pointer. Preserving these distinctions lets Hex-Rays show which vehicle owns an ECS ID and where an actual class check takes place.

| VI preferred VA | Evidence and type |
| --- | --- |
| `0x144A89D30` | Native wrapper. Reads two 16-byte values beginning at frame argument offsets 0 and 16, copies them into separate local objects and passes their addresses to the command. The boolean result occupies a script result cell. |
| `0x140D34FC0` | Semantic command `vehicle_commands::CommandIsVehicleAttachedToTowTruck`. Takes pointers to the two references. It resolves the tow truck at `0x140D34FE4` and the towed vehicle at `0x140D35007`. On success it reads the towed vehicle's ECS ID at `+0x9C`, checks a component state byte, then compares the associated entity pointer against the tow truck. |
| `0x140D35050` | `rage::fwScriptGuid::FromGuid<CVehicle>`. Resolves the base object, calls its virtual class check with `0xF820AAA9`, then returns either the **original object pointer** or null. The matching result type is `CVehicle *`. |
| `0x145C30C50` | Calls the same base resolver and tests the same class ID. This function returns the class test result. Giving it the pointer-returning specialization's prototype would mislead its callers. |
| `0x144DC3FE0` | Looks up a component from the 32-bit entity ID in ECX using the family's component index and storage tables. The sample's two helpers forward ECX. |
| `0x14526C780`, `0x144E72CF0` | The first helper reads the component byte at `+0x190` into AL. The second returns its pointer at `+0x40`. Another caller, `0x140549630`, also reads that returned entity's ECS ID. A comparison to a tow truck at one call site establishes no vehicle-only contract for the common helper. |

## Why the class ID is a symbol in both listings

V's PDB gives the exact static member `?ms_ClassId_CVehicle@CVehicle@@0VatHashValue@rage@@A`, of type `rage::atHashValue`. The V resolver at `0x140A2E72C` loads its 32-bit value from `0x141EFE038` at instruction `0x140A2E748`. The stored value is `0xF820AAA9`. V passes a pointer to a local hash value to the virtual check.

The VI resolver encodes the same value in the instruction at `0x140D35065`. The target class-check implementation receives the hash in EDX. The vehicle's vtable at `0x1461F7650` also supplies an independent witness: the class-ID getter at `0x1424DE560` writes `0xF820AAA9` into the output object. Display the qualified class constant at the immediate in VI. The instruction has no data xref to a static vehicle variable.

The V mangled specialization explicitly takes a single integer script GUID. The imported V decompiler prototype can nevertheless display an unrelated pointer class for that argument. A transferred mangled name can identify the function family while its parameter encoding belongs to the other build.

## How to use the result

The VI IDB has 706 incoming code-reference sites to the pointer-returning resolver and one to the predicate variant. Typing the shared producer makes its return type available to all those sites without rewriting each parent function. The count measures code references; more than one can belong to the same caller.

Decompile the command again after changing the resolver. Check the receiver/parameter registers, return register, use of AL versus RAX, indirect or by-value arguments, class constant, and exact function boundary before applying a target prototype. For identical-code folding, retain every supported source role and apply only the common target ABI. A class-looking name on a caller, or a common numeric hash anywhere in the image, is insufficient to assign a class pointer type.

All VI addresses above use the input identified in the [IDA guide](README.md). The [instruction and vtable evidence](vehicle-class-evidence.json) includes the paired class getters and saved-pointer versus predicate bodies. The [reference dictionary](reference-class-ids.md) explains how the class-ID names and stored values were recovered independently from the V executable and PDB. [Vehicle layouts and profile investigation](VehicleSearch.md)
