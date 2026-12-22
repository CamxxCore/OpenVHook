#pragma once

#include "..\Scripting\NativeInvoker.h"

// Grand Theft Auto V natives about systems Grand Theft Auto VI's single player has no part of (network ownership,
// network ids, the sound id pool, loading by Grand Theft Auto V asset names). Each has one right answer there, and a
// script waiting on zero would never go on.
namespace FixedAnswers {

	enum class Answer : uint8_t {
		None,
		True,
		MinusOne,
		NoHeadOverlay,		// 255, GET_PED_HEAD_OVERLAY for a ped without one
		PlayerName,			// a constant name: the title has no player names
		FirstArgument,		// a network id is the entity's own handle, and back
	};

	Answer			Find( uint64_t hashV );
	uint64_t *		Invoke( Answer answer, NativeContext & context );
}
