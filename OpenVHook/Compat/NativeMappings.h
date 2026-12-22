#pragma once

#include <stdint.h>

// How one Grand Theft Auto VI argument is built from the arguments a Grand Theft Auto V script pushed. A step is the
// kind in the high byte and the index of the script's first argument slot it reads in the low byte.
enum class ArgumentKind : uint8_t {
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
	Control,		// a Grand Theft Auto V control index, as the action hash of the same input name
	Thousandth,		// one float slot, divided by 1000
	NameHash,		// a pointer to a string, as the 64-bit joaat hash of its lower-case text
	Radians,		// one float slot in degrees, as radians
	RadiansVector,	// three float slots in degrees, as a two-slot vector in radians
	HeadingPointer,	// a pointer to a heading the native writes, read by the script in degrees
	TaskHeading,	// Radians, with 40000 kept as "any heading"
	CombatFlag,		// V behaviour flag index to its VI index
	CombatFloat,	// V combat float index to its VI index
	LocalPlayerPed,	// no script argument: the two slots of the local player's ped reference
	Constant,		// no script argument: one slot holding g_nativeMappingConstants[index]
	Bits8,			// eight flag slots, as one slot with a bit for each that is set
};

enum class ResultKind : uint8_t {
	Raw,
	Entity,
	Vector,
	Hash,
	Thousandfold,	// a float, multiplied by 1000
	Degrees,		// a float in radians, as degrees
	Heading,		// a float in radians, as degrees from 0 up to 360
	DegreesVector,	// a vector in radians, as degrees
};

// A Grand Theft Auto V native and the Grand Theft Auto VI native that took its place. Arguments no step reads are
// not passed on.
struct NativeMapping {
	uint64_t		hashV;
	uint64_t		hashVI;
	uint16_t		firstStep;
	uint8_t			stepCount;
	ResultKind		result;
};

// Sorted by hashV, which is the hash SDK/inc/natives.h gives the native.
extern const NativeMapping	g_nativeMappings[];
extern const int			g_nativeMappingCount;
extern const uint16_t		g_nativeMappingSteps[];

// The values a hand-written pair passes where the script has no argument.
extern const uint32_t		g_nativeMappingConstants[];

// joaat of each Grand Theft Auto V input name in lower case, by control index; Grand Theft Auto VI names its actions
// the same way.
extern const uint32_t		g_controlActions[];
extern const int			g_controlActionCount;

// A further Grand Theft Auto VI action a Grand Theft Auto V control reads as pressed from, sorted by control index. Which
// action a key drives follows the game's active control context.
struct ControlAlternate {
	uint16_t		control;
	uint32_t		action;
};

extern const ControlAlternate	g_controlAlternates[];
extern const int				g_controlAlternateCount;

// The Grand Theft Auto VI native that gives the ped of a player index.
extern const uint64_t		g_playerPedNative;
