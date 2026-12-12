#ifndef __NATIVE_HASH_MAP_H__
#define __NATIVE_HASH_MAP_H__

#include <stdint.h>

inline constexpr int fullHashMapCount = 6354;
inline constexpr int fullHashMapDepth = 24;

// Grand Theft Auto V native hashes: one row per native, one column per hash revision, oldest first. A zero means the
// revision did not change that native's hash.
extern uint64_t fullHashMap[fullHashMapCount][fullHashMapDepth];

#endif // __NATIVE_HASH_MAP_H__
