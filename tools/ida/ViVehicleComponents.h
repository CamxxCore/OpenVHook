/* Scarlett 1.0.2.1. CVehicle is the 0x100-byte pooled object.
 * CDynamicEntity's sized delete passes 0x100 at 0x14274F734. The
 * Vehicles pool has stride 0x100 at 0x1424DE31E. All eight concrete
 * construction sites in 0x140F3E640 pass the slot start as this:
 * for example 0x140F3E70E..0x140F3E737. The leaf vtable at
 * 0x146512FA0 uses 0x1424DE460 to return this slot to the same pool.
 * The larger records below live in ECS storage or model data.
 * Prefix means only the verified leading extent is shown. Runtime
 * table strides are included where the binary indexes adjacent elements.
 */
#ifndef VI_VEHICLE_COMPONENTS_H
#define VI_VEHICLE_COMPONENTS_H
#include "ViEngineTypes.h"

/* Keys supplied to 0x141733D90 by the three health natives. */
typedef enum ViVehicleDamageChannel {
    ViDamageChannel_Body = 0x7570E9F7u,
    ViDamageChannel_Engine = 0xC647B0E0u,
    ViDamageChannel_PetrolTank = 0x1A5B72CCu
} ViVehicleDamageChannel;

/* 0x140389A50 compares key and advances 0x18 bytes per definition.
 * 0x144F7C510 uses the three fields at +8/+C/+10 in its aggregation.
 */
typedef struct ViVehicleDamageChannelDef {
    ViU32 key;
    char pad_04[4];
    ViU32 modifierKey;
    float aggregationParameter;
    ViU32 sampleCountLimit;
    char pad_14[4];
} ViVehicleDamageChannelDef;

/* 0x141733DE8 reads this table after resolving the model configuration.
 * The lookup returns index zero on a miss, making the first entry special.
 */
typedef struct ViVehicleDamageModelPrefix {
    char pad_00[0x2C];
    ViU32 channelCount;
    ViVehicleDamageChannelDef *channels;
} ViVehicleDamageModelPrefix;

/* 0x1437FD877 reads the amount. 0x1400F0150 reads the model-table
 * index. A filter value of 1000 at 0x1437FD842 skips the ID test.
 */
typedef struct ViVehicleDamageSamplePrefix {
    float referenceAmount; /* divisor at 0x1437FD908 */
    ViU32 channelIndex;
    float aggregationInput; /* second callback output, 0x1437FD924 */
    ViU32 filterId;
} ViVehicleDamageSamplePrefix;

/* 0x1400F0144 and 0x1437FD86C fall back to source->defaults+8. */
typedef struct ViVehicleDamageSampleDefaultsPrefix {
    char pad_00[8];
    ViVehicleDamageSamplePrefix sample;
} ViVehicleDamageSampleDefaultsPrefix;

typedef struct ViVehicleDamageSourcePrefix {
    char pad_00[8];
    ViVehicleDamageModelPrefix *model;
    ViVehicleDamageSampleDefaultsPrefix *defaults;
} ViVehicleDamageSourcePrefix;

/* 0x1400F0137 reads the source/override pair, and 0x1400F01F6
 * advances to the next entry by 0x20. A null override uses defaults.
 */
typedef struct ViVehicleDamageRuntimeEntry {
    ViVehicleDamageSourcePrefix *source;
    ViVehicleDamageSamplePrefix *overrideSample;
    float currentAmount; /* divided by referenceAmount at 0x1437FD903 */
    char pad_14[0xC];
} ViVehicleDamageRuntimeEntry;

/* Optional sample modifier selected by key at 0x140252C54. The
 * callback modifies the reference amount via vtable+0x50.
 */
typedef struct ViVehicleDamageModifierPrefix {
    void **vtable;
    ViU32 key;
} ViVehicleDamageModifierPrefix;

/* 0x144DB7B80 and 0x145049640 select the same per-family mapping
 * byte at world+0x4D. 0x1400F0229 untags the owner; 0x14524FBFE
 * returns the overall damage fraction used by GET_ENTITY_HEALTH.
 * 0x141A9CB56/0x141A9CC03/0x141A9CC0B read, rebuild and mark the
 * body damage contribution clean. Other bits of cacheFlags are unknown.
 */
typedef struct ViVehicleDamageComponentPrefix {
    char pad_00[8];
    ViU64 taggedOwner;
    char pad_10[0x10];
    void *configurationProvider;
    char pad_28[0x48];
    float overallDamageFraction;
    char pad_74[0xD8];
    ViU32 entryCount;
    ViVehicleDamageRuntimeEntry *entries;
    char pad_158[4];
    ViU32 modifierCount;
    ViVehicleDamageModifierPrefix **modifiers;
    char pad_168[0xF0];
    ViU32 configurationKeyOverride;
    char pad_25C[0x48];
    float cachedBodyDamageContribution;
    char pad_2A8[9];
    ViU8 cacheFlags; /* bit 2 requests recalculation */
} ViVehicleDamageComponentPrefix;

/* 0x144EC8C40 selects vehicle family storage slot 0x16. 0x144AAC114
 * returns dirtLevel. 0x140967BDE writes one of the scalar channels,
 * with index zero from the dirt native. Channel 2 is read at +0xAC.
 */
typedef struct ViVehicleDirtComponentPrefix {
    char pad_00[8];
    ViU64 taggedOwner;
    char pad_10[0x2D];
    ViU8 updateFlags;
    char pad_3E[0x1A];
    void *updateTarget;
    char pad_60[0x44];
    float dirtLevel;
    char pad_A8[4];
    float channel2;
} ViVehicleDirtComponentPrefix;

/* GET_PED_IN_VEHICLE_SEAT adds 1 to the signed script index and
 * passes seatComponent+0x40 here. 0x144DB6390 indexes the 16 dwords
 * and validates each against the ped pool's slot generation. A second
 * resolver at 0x144EB37F0 takes the index from the leading byte.
 */
typedef struct ViVehicleSeatTablePrefix {
    ViU8 selectedSeatIndex;
    char pad_01[0x43];
    ViU32 occupantPoolRefs[16];
} ViVehicleSeatTablePrefix;

#ifdef VI_CHECK_LAYOUT
#include <stddef.h>
#ifdef __cplusplus
#define VI_ASSERT(condition) static_assert(condition, #condition)
#else
#define VI_ASSERT(condition) _Static_assert(condition, #condition)
#endif
#define VI_OFFSET(type, member, offset) VI_ASSERT(offsetof(type, member) == offset)
VI_ASSERT(sizeof(ViVehicleDamageChannel) == 4);
VI_ASSERT(sizeof(ViVehicleDamageChannelDef) == 0x18);
VI_OFFSET(ViVehicleDamageChannelDef, modifierKey, 0x8);
VI_OFFSET(ViVehicleDamageChannelDef, aggregationParameter, 0xC);
VI_OFFSET(ViVehicleDamageChannelDef, sampleCountLimit, 0x10);
VI_OFFSET(ViVehicleDamageModelPrefix, channelCount, 0x2C);
VI_OFFSET(ViVehicleDamageModelPrefix, channels, 0x30);
VI_OFFSET(ViVehicleDamageSamplePrefix, channelIndex, 0x4);
VI_OFFSET(ViVehicleDamageSamplePrefix, aggregationInput, 0x8);
VI_OFFSET(ViVehicleDamageSamplePrefix, filterId, 0xC);
VI_OFFSET(ViVehicleDamageSampleDefaultsPrefix, sample, 0x8);
VI_OFFSET(ViVehicleDamageSourcePrefix, model, 0x8);
VI_OFFSET(ViVehicleDamageSourcePrefix, defaults, 0x10);
VI_ASSERT(sizeof(ViVehicleDamageRuntimeEntry) == 0x20);
VI_OFFSET(ViVehicleDamageRuntimeEntry, overrideSample, 0x8);
VI_OFFSET(ViVehicleDamageRuntimeEntry, currentAmount, 0x10);
VI_OFFSET(ViVehicleDamageModifierPrefix, key, 0x8);
VI_OFFSET(ViVehicleDamageComponentPrefix, taggedOwner, 0x8);
VI_OFFSET(ViVehicleDamageComponentPrefix, configurationProvider, 0x20);
VI_OFFSET(ViVehicleDamageComponentPrefix, overallDamageFraction, 0x70);
VI_OFFSET(ViVehicleDamageComponentPrefix, entryCount, 0x14C);
VI_OFFSET(ViVehicleDamageComponentPrefix, entries, 0x150);
VI_OFFSET(ViVehicleDamageComponentPrefix, modifierCount, 0x15C);
VI_OFFSET(ViVehicleDamageComponentPrefix, modifiers, 0x160);
VI_OFFSET(ViVehicleDamageComponentPrefix, configurationKeyOverride, 0x258);
VI_OFFSET(ViVehicleDamageComponentPrefix, cachedBodyDamageContribution, 0x2A4);
VI_OFFSET(ViVehicleDamageComponentPrefix, cacheFlags, 0x2B1);
VI_OFFSET(ViVehicleDirtComponentPrefix, updateFlags, 0x3D);
VI_OFFSET(ViVehicleDirtComponentPrefix, updateTarget, 0x58);
VI_OFFSET(ViVehicleDirtComponentPrefix, dirtLevel, 0xA4);
VI_OFFSET(ViVehicleDirtComponentPrefix, channel2, 0xAC);
VI_OFFSET(ViVehicleSeatTablePrefix, occupantPoolRefs, 0x44);
VI_ASSERT(offsetof(ViVehicleSeatsPrefix, occupantPoolRefs) ==
          0x40 + offsetof(ViVehicleSeatTablePrefix, occupantPoolRefs));
#undef VI_OFFSET
#undef VI_ASSERT
#endif
#endif
