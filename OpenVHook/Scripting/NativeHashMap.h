#pragma once

#include <stdint.h>

inline constexpr int NativeHashMapCount = 6565;
inline constexpr int NativeHashMapDepth = 28;

// Each row is one native, oldest revision first. Zero means absent in that revision.
extern const uint64_t g_nativeHashMap[NativeHashMapCount][NativeHashMapDepth];
