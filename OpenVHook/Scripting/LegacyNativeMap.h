#pragma once

#include <stdint.h>

// One Grand Theft Auto VI argument, built from the arguments a Grand Theft Auto V script pushed. A step is the kind in
// the high byte and the index of the script's first argument slot it reads in the low byte.
enum class LegacyStep : uint8_t {
	Slot,			// one slot, unchanged
	Entity,			// an entity handle, as the two slots of its reference
	Vector,			// three float slots, as a two-slot vector
	Hash,			// a 32-bit hash, as the 64-bit hash it was narrowed from
	EntityPointer,	// a pointer to an entity handle
	VectorPointer,	// a pointer to a three-slot vector
	HashPointer,	// a pointer to a 32-bit hash
	Zero,			// one zero slot the script has no argument for
	PlayerPed,		// a player index, as the two slots of that player's ped reference
	LowHalf,		// the low four bytes of one slot, in a slot of their own
	HighHalf,		// the low four bytes of one slot, as the high four bytes of the slot before
};

enum class LegacyResult : uint8_t {
	Raw,
	Entity,
	Vector,
	Hash,
};

// A Grand Theft Auto V native and the Grand Theft Auto VI native that took its place. Arguments no step reads are
// not passed on.
struct LegacyNative {
	uint64_t		hashV;
	uint64_t		hashVI;
	uint16_t		firstStep;
	uint8_t			stepCount;
	LegacyResult	result;
};

// Sorted by hashV, which is the hash SDK/inc/natives.h gives the native.
extern const LegacyNative	g_legacyNatives[];
extern const int			g_legacyNativeCount;
extern const uint16_t		g_legacyNativeSteps[];

// The Grand Theft Auto VI native that gives the ped of a player index.
extern const uint64_t		g_legacyPlayerPedNative;
