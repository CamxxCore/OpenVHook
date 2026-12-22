/* GTA VI, game_scarlett_master.exe, PE timestamp 1794606036, x64.
 * Import as C declarations into a 64-bit IDB. Define VI_CHECK_LAYOUT for
 * a C11/C++11 compiler to check offsets and sizes with the target ABI.
 * Prefix types describe observed fields only. Unknown ranges are opaque.
 */
#ifndef VI_ENGINE_TYPES_H
#define VI_ENGINE_TYPES_H

typedef unsigned char ViU8;
typedef short ViI16;
typedef unsigned short ViU16;
typedef unsigned int ViU32;
typedef unsigned long long ViU64;

/* Use these constants to interpret the byte/word members at their actual widths. */
typedef enum ViEntityFamily {
    ViEntityFamily_Vehicle = 2,
    ViEntityFamily_Ped = 3,
    ViEntityFamily_Object = 4
} ViEntityFamily;

typedef enum ViVehicleComponentProfile {
    ViVehicleProfile_MissionSetup = 6,
    ViVehicleProfile_7 = 7,
    ViVehicleProfile_8 = 8,
    ViVehicleProfile_CommonCreation = 9
} ViVehicleComponentProfile;

/* These are masks on the actual integer fields, not a complete enum inventory. */
typedef enum ViEntityFlags34 {
    ViEntityFlags34_Visible = 0x00000001,
    ViEntityFlags34_Frozen = 0x00020000,
    ViEntityFlags34_ZeroAlpha = 0x02000000
} ViEntityFlags34;

typedef enum ViEntityCollisionFlags31 {
    ViEntityCollisionFlags31_CollisionEnabled = 0x02
} ViEntityCollisionFlags31;

/* The fwEntity constructor uses aligned SIMD stores at +0x20 and +0x40. */
#if defined(_MSC_VER)
#define VI_ALIGN16 __declspec(align(16))
#elif defined(__GNUC__) || defined(__clang__)
#define VI_ALIGN16 __attribute__((aligned(16)))
#else
#define VI_ALIGN16
#endif

typedef struct ViVector3 {
    float x, y, z;
} ViVector3;

typedef struct ViBasisRow {
    ViVector3 xyz;
    ViU32 lane3;
} ViBasisRow;

/* 0x144DC3790 decodes (x + 32 * sectorX, y + 32 * sectorY, z). */
typedef struct ViSectorPosition {
    ViVector3 local;
    ViI16 sectorX;
    ViI16 sectorY;
} ViSectorPosition;

typedef struct VI_ALIGN16 ViEntityTransform {
    ViBasisRow right;
    ViBasisRow forward;
    ViBasisRow up;
    ViSectorPosition translation;
} ViEntityTransform;

typedef struct ViTransformHandle {
    ViU16 index;
    ViU16 generation;
} ViTransformHandle;

/* GET_ENTITY_MODEL follows definition -> model index -> model info. */
typedef struct ViEntityDefinitionPrefix {
    char pad_00[0x50];
    ViU64 packedFlags50; /* freeze path tests bit 26 via 0x1451F9A70 */
    char pad_58[4];
    ViU32 modelIndex; /* low 22 bits, 0x3FFFFF is invalid */
} ViEntityDefinitionPrefix;

typedef struct ViModelInfoPrefix {
    ViU8 unknown00[0x60];
    ViU64 modelKey;
    ViU32 nameHash;
} ViModelInfoPrefix;

/* Extension traversal at 0x144E8F440. Nodes carry the extension and next node. */
typedef struct ViEntityExtensionNode {
    void *extension;
    struct ViEntityExtensionNode *next;
} ViEntityExtensionNode;

/* Collision worker 0x1420833E0 and static query 0x143C2C0A0.
 * The complete physics instance allocation remains unknown.
 */
typedef struct ViPhysicsInstancePrefix {
    char pad_00[0x10];
    ViU32 flags10;
    char pad_14[9];
    ViU8 flags1D; /* static query returns true if bit 1 is clear */
    char pad_1E[0x138];
    ViU8 state156; /* static query returns false for state 1 */
} ViPhysicsInstancePrefix;

/* Sized delete 0x1422D4080. */
typedef struct ViFwExtensibleBase {
    void **vtable;
    ViU8 unknown08[0x08];
    ViEntityExtensionNode *extensionHead;
    ViU32 extensionPresence[2]; /* ID 0..61, word=id/32, mask=1<<(id%32) */
} ViFwExtensibleBase;

typedef struct ViFwEntityPrefix {
    ViFwExtensibleBase base;
    ViEntityDefinitionPrefix *definition;
    ViU8 unknown28[0x08];
    ViU8 entityType;
    ViU8 collisionFlags31; /* bit 1 enables collision; GET_ENTITY_COLLISION_DISABLED inverts it */
    char pad_32[0x02];
    ViU32 flags34; /* visibility bit 0, frozen bit 17, zero-alpha bit 25 */
    ViPhysicsInstancePrefix *physicsInstance;
    ViEntityTransform transform;
    char pad_80[0x08];
    ViU16 lodDistance; /* GET/SET_ENTITY_LOD_DIST: 0x143C2FEA9 / 0x145DAA8F0 */
    char pad_8A[0x06];
    ViU8 baseAlpha; /* alpha getter fallback; per-script override rows can supersede it */
    char pad_91[1];
    ViU16 packedState92[2]; /* unaligned dword at +0x92, constructor writes 0x4000FFFF */
    ViU16 packedFlags96; /* constructor sets low 12 bits to 5, retains upper nibble */
    char pad_98[4];
    ViU32 entityId; /* index[16:0], family[21:17], generation[31:22] */
    char pad_A0[4]; /* embedded subobject initialized at +0xA0 */
    ViU32 flagsA4;
    char pad_A8[8];
} ViFwEntityPrefix;

/* Sized delete 0x142742700. Both flag words have additional unknown bits. */
typedef struct ViCEntity {
    ViFwEntityPrefix base;
    ViU32 flagsB0;
    ViU32 flagsB4;
    ViU8 unknownB8[0x08];
    ViU16 activeComponentProfile; /* vehicle profiles 6..9; mission setup selects 6 */
    ViU16 requestedComponentProfile;
    ViU16 halfC4; /* ctor stores zero via vcvtps2ph / vpextrw */
    ViU8 unknownC6[0x12];
    void *refCountedD8;
} ViCEntity;

/* Sized delete 0x14274F720. Bits 18..21 of flagsE8 encode population. */
typedef struct ViCDynamicEntity {
    ViCEntity base;
    ViU8 unknownE0[0x08];
    ViU32 flagsE8;
    ViU32 flagsEC; /* constructor initializes 0x60 */
    char pad_F0[8];
    ViU16 randomValueF8; /* PRNG result masked with 0x7FFF at construction */
    ViU8 unknownFA[0x06];
} ViCDynamicEntity;

/* The named Vehicles pool requests 0x100-byte slots at 0x1424DE31E.
 * Factory 0x140F3E640 constructs subclasses there. CDynamicEntity clears
 * +0xFA..0xFB; CVehicle writes the byte at +0xFA (0x140A8A8FF).
 */
typedef struct ViCVehicle {
    ViCEntity base;
    ViU8 unknownE0[0x08];
    ViU32 flagsE8;
    ViU32 flagsEC;
    char pad_F0[8];
    ViU16 randomValueF8;
    ViU8 vehicleSubtype;
    ViU8 unknownFB[0x05];
} ViCVehicle;

/* The CPed ctor at 0x141FAE9D0 selects family 3. Its deleting destructor
 * returns it to the 0x100-stride pool initialized at 0x141D811A0.
 * Subsystems such as tasks are looked up using base.base.base.entityId.
 */
typedef struct ViCPed {
    ViCDynamicEntity base;
} ViCPed;

/* 0x145149B20 constructs the tail at +0x100 and sets both profiles to 10.
 * The CObject pool at 0x145AD8EC0 has stride 0x110.
 */
typedef struct ViCObject {
    ViCDynamicEntity base;
    ViU8 unknown100[0x10];
} ViCObject;

/* 0x14501C1A0 validates the family for a profile. 0x14501C1E0 walks
 * the component entries for that profile when calculating changes.
 */
typedef struct ViComponentProfile {
    ViU32 entityFamily;
    ViU8 unknown04[0x08];
    ViU32 componentCount;
    ViU16 *componentEntries;
} ViComponentProfile;

/* 0x144AB3780 consumes these in 16-byte steps. The first pointer is
 * spatial data. The caller extracts a tagged owner separately.
 */
typedef struct ViVehicleSearchHit {
    void *spatialEntry;
    float distanceSquared;
    ViU8 unknown0C[4];
} ViVehicleSearchHit;

/* 0x144AAD563 reads +8 for the seat count. 0x144DB6390 receives +0x40
 * and resolves seat-array entries at +0x44 against the ped pool.
 * These are pool references with their own generation encoding.
 */
typedef struct ViVehicleSeatsPrefix {
    ViU8 unknown00[0x08];
    ViU64 taggedSeatCountSource;
    ViU8 unknown10[0x74];
    ViU32 occupantPoolRefs[16];
} ViVehicleSeatsPrefix;

/* Extension ctor 0x140CB5A90. The script-object interface at +8
 * receives registration and cleanup callbacks with an adjusted this.
 */
typedef struct ViScriptEntityExtensionPrefix {
    void **extensionVtable;
    void **scriptObjectVtable;
    ViU8 unknown10[0x58];
    ViCEntity *target;
    ViU8 flags70;
} ViScriptEntityExtensionPrefix;

/* 0x1416CBE00 initializes a 0x38-byte pool. Rows use itemStride.
 * The low 17 bits of a live slot word are set; free rows may be uncommitted.
 */
typedef struct ViFwSlotPool {
    ViU8 *storage;
    ViU32 itemStride;
    ViU32 capacity;
    ViU32 liveCount;
    ViU8 unknown14[0x04];
    ViU16 *pageCommitCounts;
    ViU64 freeListHead;
    ViU32 *slotWords;
    ViU32 liveMarker;
    ViU8 unknown34[0x04];
} ViFwSlotPool;

/* 0x145049640 indexes world records at stride 0x238. Component index
 * table is row-major. 0xFFFF denotes an absent component.
 */
typedef struct ViComponentStorage {
    ViU8 *base;
    ViU64 stride;
} ViComponentStorage;

typedef struct ViComponentWorld {
    ViU8 unknown00[0x14];
    ViU32 slotsPerEntity;
    ViU8 unknown18[0x08];
    ViU16 *componentIndices;
    ViU8 unknown28[0x08];
    ViComponentStorage *storage;
    char pad_38[0x15];
    ViU8 damageColumn; /* +0x4D, 0xFF means absent */
    char pad_4E[0x18];
    ViU8 motionColumn; /* +0x66, also used by freeze dispatch */
    char pad_67[0x1D1];
} ViComponentWorld;

/* 0x143DE7411..0x143DE750E builds a native frame over 8-byte cells.
 * Entity references occupy two cells. The compact SDK int handle
 * belongs to the compatibility layer.
 */
typedef struct ViEntityReference {
    ViU64 lo;
    ViU64 hi;
} ViEntityReference;

typedef struct ViNativeFrame {
    ViU64 *args;
    ViU64 *results;
    ViU32 argCount;
    ViU32 resultCount;
} ViNativeFrame;

typedef struct ViScriptProgramPrefix {
    ViU8 unknown00[0x10];
    ViU32 nameHash;
    ViU8 unknown14[0xD4];
    ViU8 *code;
    ViU8 unknownF0[0x08];
    ViU32 codeSize;
} ViScriptProgramPrefix;

typedef struct ViScriptThreadPrefix {
    ViU8 unknown00[0x270];
    ViScriptProgramPrefix *program;
    ViU8 unknown278[0x68];
    ViU32 entryKind;
    ViU8 unknown2E4[0x04];
    ViU64 entry;
    ViU8 unknown2F0[0x54];
    ViU8 state;
    ViU8 unknown345[0x03];
    ViU32 id;
} ViScriptThreadPrefix;

typedef struct ViScriptStart {
    ViU32 kind;
    ViU8 unknown04[0x04];
    ViU64 entry;
    ViU64 *args;
    ViU64 argCount;
} ViScriptStart;

typedef struct ViScriptFunctionRef {
    ViU32 offset;
    ViU8 unknown04[0x04];
    ViScriptProgramPrefix *program;
} ViScriptFunctionRef;

/* 12-cell vehicle creation block consumed by the async wrapper at
 * 0x144A80260. The initializer sets field1C to -1 and field54 to -1.0f.
 */
typedef struct ViVehicleCreateParams {
    ViU64 modelKey;
    ViU8 unknown08[0x14];
    int field1C;
    ViVector3 position;
    ViU8 unknown2C[0x04];
    float heading;
    ViU8 unknown34[0x04];
    ViU8 setupFlags[0x16];
    ViU8 unknown4E[0x06];
    float field54;
    ViU8 unknown58[0x08];
} ViVehicleCreateParams;

#ifdef VI_CHECK_LAYOUT
#include <stddef.h>
#ifdef __cplusplus
#define VI_ASSERT(condition) static_assert(condition, #condition)
#else
#define VI_ASSERT(condition) _Static_assert(condition, #condition)
#endif
#define VI_OFFSET(type, member, offset) VI_ASSERT(offsetof(type, member) == offset)
VI_ASSERT(sizeof(void *) == 8);
VI_ASSERT(sizeof(ViVector3) == 0x0C);
VI_ASSERT(sizeof(ViBasisRow) == 0x10);
VI_ASSERT(sizeof(ViSectorPosition) == 0x10);
VI_ASSERT(sizeof(ViEntityTransform) == 0x40);
VI_ASSERT(sizeof(ViTransformHandle) == 4);
VI_OFFSET(ViSectorPosition, sectorX, 0x0C);
VI_OFFSET(ViSectorPosition, sectorY, 0x0E);
VI_OFFSET(ViEntityTransform, translation, 0x30);
VI_OFFSET(ViEntityDefinitionPrefix, modelIndex, 0x5C);
VI_OFFSET(ViEntityDefinitionPrefix, packedFlags50, 0x50);
VI_OFFSET(ViPhysicsInstancePrefix, flags10, 0x10);
VI_OFFSET(ViPhysicsInstancePrefix, flags1D, 0x1D);
VI_OFFSET(ViPhysicsInstancePrefix, state156, 0x156);
VI_OFFSET(ViModelInfoPrefix, modelKey, 0x60);
VI_OFFSET(ViModelInfoPrefix, nameHash, 0x68);
VI_ASSERT(sizeof(ViFwExtensibleBase) == 0x20);
VI_OFFSET(ViFwExtensibleBase, extensionHead, 0x10);
VI_OFFSET(ViFwExtensibleBase, extensionPresence, 0x18);
VI_OFFSET(ViFwEntityPrefix, definition, 0x20);
VI_OFFSET(ViFwEntityPrefix, entityType, 0x30);
VI_OFFSET(ViFwEntityPrefix, collisionFlags31, 0x31);
VI_OFFSET(ViFwEntityPrefix, flags34, 0x34);
VI_OFFSET(ViFwEntityPrefix, physicsInstance, 0x38);
VI_OFFSET(ViFwEntityPrefix, transform, 0x40);
VI_OFFSET(ViFwEntityPrefix, entityId, 0x9C);
VI_OFFSET(ViFwEntityPrefix, lodDistance, 0x88);
VI_OFFSET(ViFwEntityPrefix, baseAlpha, 0x90);
VI_OFFSET(ViFwEntityPrefix, packedState92, 0x92);
VI_OFFSET(ViFwEntityPrefix, packedFlags96, 0x96);
VI_OFFSET(ViFwEntityPrefix, flagsA4, 0xA4);
VI_ASSERT(sizeof(ViCEntity) == 0xE0);
VI_OFFSET(ViCEntity, flagsB0, 0xB0);
VI_OFFSET(ViCEntity, flagsB4, 0xB4);
VI_OFFSET(ViCEntity, activeComponentProfile, 0xC0);
VI_OFFSET(ViCEntity, requestedComponentProfile, 0xC2);
VI_OFFSET(ViCEntity, halfC4, 0xC4);
VI_OFFSET(ViCEntity, refCountedD8, 0xD8);
VI_ASSERT(sizeof(ViCDynamicEntity) == 0x100);
VI_OFFSET(ViCDynamicEntity, flagsE8, 0xE8);
VI_OFFSET(ViCDynamicEntity, flagsEC, 0xEC);
VI_OFFSET(ViCDynamicEntity, randomValueF8, 0xF8);
VI_ASSERT(sizeof(ViCVehicle) == 0x100);
VI_OFFSET(ViCVehicle, flagsE8, 0xE8);
VI_OFFSET(ViCVehicle, flagsEC, 0xEC);
VI_OFFSET(ViCVehicle, randomValueF8, 0xF8);
VI_OFFSET(ViCVehicle, vehicleSubtype, 0xFA);
VI_ASSERT(sizeof(ViCPed) == 0x100);
VI_ASSERT(sizeof(ViCObject) == 0x110);
VI_OFFSET(ViCObject, unknown100, 0x100);
VI_ASSERT(sizeof(ViComponentProfile) == 0x18);
VI_OFFSET(ViComponentProfile, componentCount, 0x0C);
VI_OFFSET(ViComponentProfile, componentEntries, 0x10);
VI_ASSERT(sizeof(ViVehicleSearchHit) == 0x10);
VI_OFFSET(ViVehicleSearchHit, distanceSquared, 0x08);
VI_OFFSET(ViVehicleSeatsPrefix, taggedSeatCountSource, 0x08);
VI_OFFSET(ViVehicleSeatsPrefix, occupantPoolRefs, 0x84);
VI_OFFSET(ViScriptEntityExtensionPrefix, target, 0x68);
VI_OFFSET(ViScriptEntityExtensionPrefix, flags70, 0x70);
VI_ASSERT(sizeof(ViFwSlotPool) == 0x38);
VI_OFFSET(ViFwSlotPool, itemStride, 0x08);
VI_OFFSET(ViFwSlotPool, liveCount, 0x10);
VI_OFFSET(ViFwSlotPool, pageCommitCounts, 0x18);
VI_OFFSET(ViFwSlotPool, freeListHead, 0x20);
VI_OFFSET(ViFwSlotPool, slotWords, 0x28);
VI_OFFSET(ViFwSlotPool, liveMarker, 0x30);
VI_ASSERT(sizeof(ViComponentStorage) == 0x10);
VI_ASSERT(sizeof(ViComponentWorld) == 0x238);
VI_OFFSET(ViComponentWorld, slotsPerEntity, 0x14);
VI_OFFSET(ViComponentWorld, componentIndices, 0x20);
VI_OFFSET(ViComponentWorld, storage, 0x30);
VI_OFFSET(ViComponentWorld, damageColumn, 0x4D);
VI_OFFSET(ViComponentWorld, motionColumn, 0x66);
VI_ASSERT(sizeof(ViEntityReference) == 0x10);
VI_ASSERT(sizeof(ViNativeFrame) == 0x18);
VI_OFFSET(ViNativeFrame, argCount, 0x10);
VI_OFFSET(ViNativeFrame, resultCount, 0x14);
VI_OFFSET(ViScriptProgramPrefix, code, 0xE8);
VI_OFFSET(ViScriptProgramPrefix, codeSize, 0xF8);
VI_OFFSET(ViScriptThreadPrefix, program, 0x270);
VI_OFFSET(ViScriptThreadPrefix, state, 0x344);
VI_OFFSET(ViScriptThreadPrefix, id, 0x348);
VI_ASSERT(sizeof(ViScriptStart) == 0x20);
VI_ASSERT(sizeof(ViScriptFunctionRef) == 0x10);
VI_ASSERT(sizeof(ViVehicleCreateParams) == 0x60);
VI_OFFSET(ViVehicleCreateParams, field1C, 0x1C);
VI_OFFSET(ViVehicleCreateParams, position, 0x20);
VI_OFFSET(ViVehicleCreateParams, heading, 0x30);
VI_OFFSET(ViVehicleCreateParams, setupFlags, 0x38);
VI_OFFSET(ViVehicleCreateParams, field54, 0x54);
#undef VI_OFFSET
#undef VI_ASSERT
#endif
#undef VI_ALIGN16
#endif
