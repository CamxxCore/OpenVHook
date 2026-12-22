/* Additional Xbox 1.0.2.1 layouts, verified against the Kerosene handbook's
 * radio-and-audio and map-blips sites. Prefixes end after the last mapped field.
 */
#ifndef VI_RESEARCH_TYPES_H
#define VI_RESEARCH_TYPES_H
#include "ViEngineTypes.h"

/* 0x14245D030 composes index[0:16], family[17:21], generation[22:31].
 * This is an engine reference to a pool slot. Blip and script handles
 * have different encodings.
 */
typedef struct ViEntityPoolHandle {
    ViU32 bits;
} ViEntityPoolHandle;

/* Array at 0x14ABBE7C0. The five family bits select one pool. */
typedef struct ViEntityFamilyPools {
    ViFwSlotPool *pools[32];
} ViEntityFamilyPools;

/* View from 0x1476D5C98. 0x144E929D0 masks the definition's model
 * index to 22 bits, checks the bitmap, then loads the model pointer
 * from the start of the selected row. The row stride is runtime data.
 */
typedef struct ViModelRegistryPrefix {
    ViU8 *rows;
    ViU32 rowStride;
    ViU8 unknown0C[0x1C];
    ViU8 *allocatedBits;
} ViModelRegistryPrefix;

/* 0x1458407A1 allocates 0x150-byte slots. The lookup at 0x140C1A900
 * indexes with handle >> 8 and rejects a nonzero byte at +0x14A.
 */
typedef struct ViBlipSlot {
    ViU8 unknown00[0x44];
    ViU32 styleCount;
    ViU32 *styleHashes;
    ViU8 unknown50[0x38];
    ViU32 primaryStyleHash;
    ViU8 unknown8C[0x24];
    void *positionProvider;
    ViU8 unknownB8[0x10];
    ViU32 fallbackTextKey;
    ViU8 unknownCC[0x14];
    void *clipRecord;
    ViU8 unknownE8[0x18];
    ViU32 spriteKey;
    ViU8 unknown104[0x10];
    ViU16 publishFlags;
    ViU8 unknown116[0x1A];
    void *textOverride;
    ViU8 unknown138[8];
    ViU32 handle;
    ViU8 unknown144[6];
    ViU8 lookupExclusion;
    ViU8 unknown14B[5];
} ViBlipSlot;

/* Slot +0x20 in each vtable is a sized deleting destructor. The point
 * provider passes 0x20, the area and this entity provider pass 0x50.
 * Point/area constructors write aligned SIMD rows at +0x10/+0x20.
 */
#if defined(_MSC_VER)
#define VI_ALIGN16 __declspec(align(16))
#elif defined(__GNUC__) || defined(__clang__)
#define VI_ALIGN16 __attribute__((aligned(16)))
#else
#define VI_ALIGN16
#endif
typedef struct VI_ALIGN16 ViBlipPointProvider {
    void **vtable;
    ViU8 unknown08[8];
    ViBasisRow position;
} ViBlipPointProvider;

typedef struct VI_ALIGN16 ViBlipAreaProvider {
    void **vtable;
    ViU8 unknown08[0x18];
    ViBasisRow centre;
    ViBasisRow extentParameters;
    ViU8 unknown40[0x10];
} ViBlipAreaProvider;

/* This layout is for vtable 0x1461976A0. The common constructor at
 * 0x141DBE780 copies three floats, and writes the 32-bit attachment.
 */
typedef struct ViBlipEntityProvider {
    void **vtable;
    ViVector3 offset;
    ViU8 unknown14[0x0C];
    ViU32 attachmentHandle;
    ViU8 unknown24[0x2C];
} ViBlipEntityProvider;
#undef VI_ALIGN16

/* At 0x142432340 mode is a dword and enabled a byte. The two station
 * fields copy qwords; the pointed-to station layout is unconfirmed.
 * Vehicle receiver vtable+0x40 reads the entity pointer at +0x3E8,
 * or falls back to a vector at +0x3F0. Other receiver subclasses have
 * different data at these last two offsets.
 */
typedef struct ViRadioReceiverPrefix {
    void **vtable;
    ViU8 unknown08[0x1B8];
    void *playingStation;
    ViU8 unknown1C8[8];
    void *selectedStation;
    ViU8 unknown1D8[0x1B4];
    ViU32 mode;
    ViU8 unknown390[0x47];
    ViU8 enabled;
} ViRadioReceiverPrefix;

typedef struct ViVehicleRadioReceiverPrefix {
    ViRadioReceiverPrefix base;
    ViU8 unknown3D8[0x10];
    ViFwEntityPrefix *entity;
    ViBasisRow fallbackPosition;
} ViVehicleRadioReceiverPrefix;

/* Array growth and row initialization in 0x14245FD20 use stride 24. */
typedef struct ViScriptRadioEmitter {
    ViEntityPoolHandle entity;
    ViU8 unknown04[4];
    void *station;
    ViU32 state;
    ViU8 unknown14[4];
} ViScriptRadioEmitter;

typedef struct ViRadioEmitterList {
    ViU32 capacity;
    ViU32 count;
    ViScriptRadioEmitter *entries;
} ViRadioEmitterList;

/* 0x144EBB890 combines these three signed dwords into seconds since midnight. */
typedef struct ViClockTime {
    int hour;
    int minute;
    int second;
} ViClockTime;

/* Seven adjacent dword getters in the clock native family, starting at 0x14AB5CDC0. */
typedef struct ViClockDateTimePrefix {
    int dayOfWeek;
    int dayOfMonth;
    int month;
    int year;
    ViClockTime time;
} ViClockDateTimePrefix;

/* GET_GAME_TIMER, GET_FRAME_COUNT and GET_FRAME_TIME address this view at 0x14ABBEF40. */
typedef struct ViGameTimerPrefix {
    ViU32 milliseconds;
    ViU32 frameCount;
    ViU8 unknown08[4];
    float stepInSeconds;
} ViGameTimerPrefix;

#ifdef VI_CHECK_LAYOUT
#ifdef __cplusplus
#define VI_ASSERT(c) static_assert(c, #c)
#else
#define VI_ASSERT(c) _Static_assert(c, #c)
#endif
#define VI_OFFSET(t, m, o) VI_ASSERT(offsetof(t, m) == o)
VI_ASSERT(sizeof(ViEntityPoolHandle) == 4);
VI_ASSERT(sizeof(ViEntityFamilyPools) == 0x100);
VI_OFFSET(ViModelRegistryPrefix, rowStride, 0x08);
VI_OFFSET(ViModelRegistryPrefix, allocatedBits, 0x28);
VI_ASSERT(sizeof(ViBlipSlot) == 0x150);
VI_OFFSET(ViBlipSlot, styleCount, 0x44);
VI_OFFSET(ViBlipSlot, styleHashes, 0x48);
VI_OFFSET(ViBlipSlot, primaryStyleHash, 0x88);
VI_OFFSET(ViBlipSlot, positionProvider, 0xB0);
VI_OFFSET(ViBlipSlot, fallbackTextKey, 0xC8);
VI_OFFSET(ViBlipSlot, clipRecord, 0xE0);
VI_OFFSET(ViBlipSlot, spriteKey, 0x100);
VI_OFFSET(ViBlipSlot, publishFlags, 0x114);
VI_OFFSET(ViBlipSlot, textOverride, 0x130);
VI_OFFSET(ViBlipSlot, handle, 0x140);
VI_OFFSET(ViBlipSlot, lookupExclusion, 0x14A);
VI_ASSERT(sizeof(ViBlipPointProvider) == 0x20);
VI_OFFSET(ViBlipPointProvider, position, 0x10);
VI_ASSERT(sizeof(ViBlipAreaProvider) == 0x50);
VI_OFFSET(ViBlipAreaProvider, centre, 0x20);
VI_ASSERT(sizeof(ViBlipEntityProvider) == 0x50);
VI_OFFSET(ViBlipEntityProvider, offset, 0x08);
VI_OFFSET(ViBlipEntityProvider, attachmentHandle, 0x20);
VI_OFFSET(ViRadioReceiverPrefix, playingStation, 0x1C0);
VI_OFFSET(ViRadioReceiverPrefix, selectedStation, 0x1D0);
VI_OFFSET(ViRadioReceiverPrefix, mode, 0x38C);
VI_OFFSET(ViRadioReceiverPrefix, enabled, 0x3D7);
VI_OFFSET(ViVehicleRadioReceiverPrefix, entity, 0x3E8);
VI_OFFSET(ViVehicleRadioReceiverPrefix, fallbackPosition, 0x3F0);
VI_ASSERT(sizeof(ViScriptRadioEmitter) == 0x18);
VI_OFFSET(ViScriptRadioEmitter, station, 0x08);
VI_OFFSET(ViScriptRadioEmitter, state, 0x10);
VI_ASSERT(sizeof(ViRadioEmitterList) == 0x10);
VI_OFFSET(ViRadioEmitterList, entries, 0x08);
VI_ASSERT(sizeof(ViClockTime) == 0x0C);
VI_OFFSET(ViClockDateTimePrefix, time, 0x10);
VI_ASSERT(sizeof(ViClockDateTimePrefix) == 0x1C);
VI_OFFSET(ViGameTimerPrefix, stepInSeconds, 0x0C);
VI_ASSERT(sizeof(ViGameTimerPrefix) == 0x10);
#undef VI_OFFSET
#undef VI_ASSERT
#endif
#endif
