# Entity and vehicle storage in the two builds

The V master PDB describes a 0x1470-byte CVehicle with CPhysical as a base.
The matching VI executable allocates complete vehicle instances in 0x100-byte
pool slots. Its entity carries an ECS ID and resolves the larger state records
through per-family component tables. The full [V layout reference](VEntityVehicleReference.md)
includes the members below 0x1000 and their original source types.

| Class | V size | VI size or observed extent |
| --- | --- | --- |
| fwExtensibleBase | 0x20 | 0x20 |
| fwEntity | 0xC0 | 0xB0 mapped prefix |
| CEntity | 0xD0 | 0xE0, sized deletion |
| CDynamicEntity | 0x180 | 0x100, sized deletion |
| CPhysical | 0x310 | State reached through components |
| CVehicle | 0x1470 | 0x100, complete pooled instance |

For a concrete derived vehicle, the factory at 0x140F3E640 dispatches model kind
14 through 0x140F3E6BA. Instructions at 0x140F3E70E and 0x140F3E71A obtain
the pool storage and multiply the selected slot by its stride. The exact slot
start is passed as this to 0x1438394D0, then 0x145807D70, 0x141A23220 and the
CVehicle constructor at 0x140A8A8E0. These derived constructors install their
vptr and return the same pointer. The leaf vtable at 0x146512FA0 uses deleting
destructor 0x1424DE460, which recovers the slot index from the unadjusted pointer.
The pool initializer supplies stride 0x100 at 0x1424DE31E.

## Inline fields

[ViEngineTypes.h](ViEngineTypes.h) preserves the size and alignment and fills
unmapped ranges with padding. Fields whose meaning remains partial use neutral
names, with only the proven bits described.

| VI offset | Member | Evidence |
| --- | --- | --- |
| 0x10 | Extension list head | List getter and node traversal, including null head |
| 0x18 | Two-word extension presence bitmap | Extension ID range 0..61, indexed by ID/32 |
| 0x20 | Entity definition | Model lookup, model index at definition+0x5C |
| 0x30 | Entity family | Vehicle 2, ped 3, object 4 |
| 0x31 | Collision flags | Collision-disabled query inverts bit 1 |
| 0x34 | Flags | Visibility bit 0, frozen query bit 17, zero script alpha bit 25 |
| 0x38 | Physics instance pointer | Independent collision and static queries dereference a full qword |
| 0x40 | Transform | Right/forward/up rows, packed sector translation at 0x70 |
| 0x88 | LOD distance, unsigned word | Getter and setter both access a word |
| 0x90 | Base alpha byte | Fallback after searching per-entity override records |
| 0x92 | Packed constructor state | Unaligned dword, represented as two words |
| 0x96 | Packed flags | Low 12 bits initialized to 5 |
| 0x9C | Packed ECS entity ID | Index, family and generation |
| 0xA4 | Embedded-subobject flags | Constructor and state operations |
| 0xB0, 0xB4 | CEntity flag words | Partially decoded |
| 0xC0, 0xC2 | Active and requested component profiles | Profile transition and mission lifecycle |
| 0xD8 | Referenced object pointer | Lifetime operations, exact class unresolved |
| 0xE8 | Dynamic flags | Population type in bits 18..21 |
| 0xEC | Dynamic flags | Independent read/modify/write, constructor value 0x60 |
| 0xF8 | Random value | Constructor PRNG masked to 15 bits |
| 0xFA | Vehicle subtype | Constructor and vehicle search predicate |

The earlier transform-handle interpretation at +0x38 was incorrect. It is now
a typed pointer to a physics-instance prefix. The [inline evidence](entity-inline-evidence.json)
records the individual reads, writes and limitations.

## Vehicle components

[ViVehicleComponents.h](ViVehicleComponents.h) describes the actual owners of
vehicle damage, dirt and seat state, including the nested runtime and model
records. Their exact total allocations remain open where the types say Prefix.
The 0x18-byte damage-channel definitions and 0x20-byte runtime entries have
independently observed array strides.

| Component location | Meaning |
| --- | --- |
| Damage +0x70 | Overall damage fraction. Vehicle entity health is (1 - fraction) * 1000 |
| Damage +0x14C, +0x150 | Runtime entry count and array |
| Damage +0x15C, +0x160 | Modifier count and pointer array |
| Damage +0x258 | Configuration key override |
| Damage +0x2A4, +0x2B1 | Cached body contribution and cache flags |
| Damage model +0x2C, +0x30 | Named channel count and 0x18-stride definitions |
| Runtime damage entry +0x00, +0x08 | Source and optional override sample |
| Runtime damage entry +0x10 | Current amount |
| Dirt +0xA4 | Dirt scalar, setter bounds it to 0..1 |
| Seat component +0x84 | Sixteen generation-checked occupant pool references |

Engine, body and petrol-tank health select named channels and aggregate their
runtime samples. They cannot be recovered by treating an arbitrary vehicle
offset as one conventional V health member. The motion and freeze paths also
resolve a component through the world mapping byte at +0x66. The damage mapping
byte is at world+0x4D. Both reject absent mappings.

## Applying and checking the additions

The [type importer](import_vi_engine_types.py) loads the inline and component
headers together and installs the verified consumer contracts from
[entity members](vi_entity_members_fundamentals.py) and
[vehicle damage](vi_vehicle_damage_fundamentals.py). It permits padding to
acquire fields at the same size and preserves conflicting user definitions.
The two corrected old header interpretations have explicit migration rules.

The new definitions were checked against the original executable, compiled
with layout assertions, and tested in private IDA type libraries. The VI
database was then reopened and upgraded successfully. All 64 declarations and
91 consumer contracts matched on the repeat run, along with 23 resolver
contracts. Readback confirmed the canonical CVehicle and CEntity sizes and
named fields in the LOD, visibility and body-damage consumers. The body-damage
consumer's shared generic lookup result also has a local component type, so
its cache accesses display named members. The database remains unsaved.
