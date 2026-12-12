#pragma once

#include <stdint.h>

inline constexpr int NativeHashMapCount = 6354;
inline constexpr int NativeHashMapDepth = 24;

// Grand Theft Auto V native hashes: one row per native, one column per hash revision, oldest first. A zero means the
// revision did not change that native's hash.
extern uint64_t g_nativeHashMap[NativeHashMapCount][NativeHashMapDepth];
