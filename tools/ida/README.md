# GTA VI Scarlett IDA labels and local types

These scripts target the 1.0.2.1 Xbox executable with input SHA-256
`e95020b2fa4a721db3df59fdecf75621730ac559d8835252f6c3b658d5a08993`.
All code locations are RVAs. The running IDB supplies the image base.

The existing [GTA VI labeller](<C:/Game Dumps/IDC/GTA6/labels/apply_all_labels.py>)
runs `apply_vi_engine_labels.py` on Xbox after native handler naming and
before cross-game transfers. This pass uses the launcher's normal undo
journal for names and repeatable comments. Set `OPENVHOOK_IDA_DIR` to
the checkout's `tools/ida` directory when using another checkout location.

To apply just these labels and the types directly to an open Scarlett IDB,
run the following from the IDAPython console. Running the label script
directly bypasses the outer launcher's journal. Neither script saves the IDB.

```python
from pathlib import Path
import runpy
folder = Path(r"C:\Users\sanja\source\repos\OpenVHook\tools\ida")
runpy.run_path(str(folder / "apply_vi_engine_labels.py"), run_name="__main__")
runpy.run_path(str(folder / "import_vi_engine_types.py"), run_name="__main__")
```

The type importer compares [ViEngineTypes.h](ViEngineTypes.h) and
[ViResearchTypes.h](ViResearchTypes.h) against
the active local types, checks the header's size and offset assertions,
and imports [the SDK's VI enums](../../SDK/inc/vi/Enums.h). An enum may
grow if every existing symbol and value survives with a compatible underlying
type. Conflicting declarations and user-applied function types are reported.
These optional type changes are outside the label journal.

The importer also reads [ModelKeys.h](../../SDK/inc/vi/ModelKeys.h) into
three unsigned, 8-byte IDA enums: 327 vehicle keys, 2,540 ped keys, and
4,760 object keys. All 7,627 member names and full values are checked on
installation and on a repeat run. For example, the vehicle member
`ViVehicleModelKey_216cstreamer` is `0xA10BB1F7EDA7D841`.

To look up one literal without changing the database, call the helper in
the IDAPython console. It returns every exact numeric match in the requested
column, including model aliases. Omitting `ea` uses the cursor. Specify the
operand number for an instruction or the byte width for a data item.

```python
lookup = runpy.run_path(str(folder / "lookup_vi_literal.py"))["lookup"]
lookup("vehicles", "key", operand=1)
lookup("combat-attributes", "hash", ea=0x1462E7D10, width=4)
lookup("reference-class-ids", "stored_u32", ea=0x140D35065, operand=1)
```

The research header adds the 0x150-byte blip slot, three concrete blip
position providers, radio receiver and emitter layouts, the 32-family entity
pool table, a packed entity pool handle, and the model registry prefix.
The receiver layout at +0x3E8 and +0x3F0 is specific to vehicle receivers.
The generic receiver prefix ends at the on/off byte. The registry's model
lookup loads a pointer from a variable-stride row, then the entity-model
command reads a 64-bit key at model+0x60. Annotation of the separate
pool/registry views uses their verified consumers when a global is embedded
in a larger pre-existing IDA data item.

The owning native-name feed is `C:/Game Dumps/IDC/GTA6/natives/gta6_native_names.idc`.
Compare the complete [Kerosene native dataset](../kerosene/tables/natives.json)
with that feed from the repository root:

```text
python -B tools/ida/join_native_catalog.py
python -B tools/ida/join_native_catalog.py --differences
```

For this snapshot, all 6,829 hash/RVA pairs agree. Both sources use the
same name on 6,721 entries, 105 have only a local descriptive name, and
three have competing names. Setting `OPENVHOOK_IDA_NATIVE_JOIN=1` when
running the label pass adds a comment with the alternate source name and
confidence on those three handlers. The pass retains their current names.
It checks the complete catalog join offline and touches only the selected
addresses in IDA.

The behavioural flags table begins at raw file offset `0x62E6B10`
(RVA `0x62E7D10`). Its 163 records contain a name hash, signed ID and
third 32-bit field. All 163 pairs matched. CombatMovement has four matching
records at RVA `0x62E856C`. CombatFloats uses a nested parser descriptor
at RVA `0x690F398` with 85 fields. Each field's byte offset equals
four times its ID. All 13 published combat-float hash/ID pairs matched.
The pass also verifies all 85 offsets and hashes against the
[recovered combat table](../kerosene/source/vi-combat.tsv).
The getter also addresses the fallback values at `CCombatInfo+0x58+4*ID`.

See [the vehicle search investigation](VehicleSearch.md) for the component
profile lifecycle and build-specific limits.

## Native fundamentals

The [entity and vehicle layout update](EntityVehicleLayouts.md) adds the inline
extension list, physics pointer, LOD, alpha, state bits and verified vehicle
component fields. The full [V PDB reference](VEntityVehicleReference.md) explains
the difference between V's 0x1470-byte CVehicle and VI's complete 0x100-byte
pooled instances. [ViVehicleComponents.h](ViVehicleComponents.h) supplies the
damage, model-channel, dirt and seat records with explicit padding and observed
array strides. The reopened VI database received the extension and passed
type and prototype readback. Repeating the import changed nothing.

The label pass and type importer also consume 70 function records, with the
supporting V and VI addresses in each source row. The [clock and timer](vi_clock_fundamentals.py)
set covers seven date/time fields, seconds since midnight, frame count,
milliseconds and frame duration. The [motion](vi_motion_fundamentals.py) set
follows forward direction and speed through the entity transform and component
lookup. The [camera](vi_camera_fundamentals.py) set follows field of view,
heading and pitch through their actual return registers and VM result cells.
Large existing IDA data items enclose the clock and timer globals. Their
layouts are available as local types and through their named accessor functions.

The [tow-truck walkthrough](VehicleClassIds.md) records how to distinguish an
object pointer from a script reference, a predicate return and a folded class
constant. The [V class-ID index](reference-class-ids.tsv) supplies 413 static
member identities and their recorded storage. A V lookup result is a candidate
until the target's class check, getter or constructor corroborates it.

## Class types at script reference boundaries

The [resolver type pass](apply_vi_resolver_types.py) runs from the type importer.
It checks the instruction bytes and relative target for each of eleven resolver
bodies. Six return the checked object pointer. Five tail-call vtable slot +8
and return a Boolean. Installing the type at that shared boundary propagates
pointer types into callers during decompilation. The vehicle pointer producer
alone has 706 code references in the inspected database. No caller-wide
rename or global numeric substitution is involved.

The source class aliases `CVehicle`, `CPed`, `CObject`, `CEntity`,
`CDynamicEntity` and `rage::fwEntity` refer to layouts from this VI image.
The V PDB supplies the name `CVehicle::ms_ClassId_CVehicle`. Its V resolver
loads a static member. VI passes the same unsigned 32-bit value
(`0xF820AAA9`) as an immediate. The local enum and class-dispatch prototype
retain that distinction in IDA and Hex-Rays.

The tow-truck pilot originally decompiled its arguments as two `__int64 *`
and its resolved vehicles as union values. The virtual dispatch compared
`0xF820AAA9LL`. Readback after the pass shows:

```cpp
CVehicle *rage::fwScriptGuid::FromGuid<CVehicle>(const ViEntityReference *ref)
// Virtual call in that resolver (0x140D3506D)
u8_->vtable->GetIsClassId(self: u8_, id: CVehicle::ms_ClassId_CVehicle)
// CommandIsVehicleAttachedToTowTruck, following both resolved refs
entityId = v7->base.base.entityId;
Entity_ReadRelationFlag(entityId) != 0
Entity_GetRelatedParent(entityId) == (CEntity *)v5
```

The specific pre-existing assembly operand at `0x140D35065` used a
sign-extended member of `VatHashValue`. The pass replaces that assignment
only after checking the previous enum, member, value, serial and instruction.
Its previous enum TID in this IDB was `0xff00000000115e9b`, serial 0,
operand 1. The existing enum definition is retained. In the same resolver,
an existing saved local named `u8_` at definition `0x140D35056`,
Hex-Rays register 8, had type `__int64`. Its type is corrected to the
base pointer returned by the preceding call. Other saved locals are preserved.
To replay just the typed resolver pass after installing the engine types:

```python
runpy.run_path(str(folder / "apply_vi_resolver_types.py"), run_name="__main__")
```
