#pragma once

#include <stdint.h>

inline constexpr int NativeRowCount = 6565;
inline constexpr int NativeRevisionCount = 28;

// Each row is one Grand Theft Auto V native, oldest revision first. Zero means absent in that revision.
extern const uint64_t g_nativeRevisions[NativeRowCount][NativeRevisionCount];
