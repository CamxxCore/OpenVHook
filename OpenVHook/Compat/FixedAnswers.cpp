#include "FixedAnswers.h"

#include <algorithm>

namespace {

	struct FixedNative {
		uint64_t				hashV;
		FixedAnswers::Answer	answer;
	};

	using FixedAnswers::Answer;

	constexpr FixedNative Natives[] = {
		{ 0x01BF60A500E28887, Answer::True },			// NETWORK_HAS_CONTROL_OF_ENTITY
		{ 0xB69317BF5E782347, Answer::True },			// NETWORK_REQUEST_CONTROL_OF_ENTITY
		{ 0xA670B3662FAFFBD0, Answer::True },			// NETWORK_REQUEST_CONTROL_OF_NETWORK_ID
		{ 0x4D36070FE0215186, Answer::True },			// NETWORK_HAS_CONTROL_OF_NETWORK_ID
		{ 0x38CE16C96BD11344, Answer::True },			// NETWORK_DOES_NETWORK_ID_EXIST
		{ 0xADBF060E2B30C5BC, Answer::True },			// HAS_THIS_ADDITIONAL_TEXT_LOADED
		{ 0x2F844A8B08D76685, Answer::True },			// REQUEST_SCRIPT_AUDIO_BANK
		{ 0x36E353271F0E90EE, Answer::True },			// HAS_WEAPON_ASSET_LOADED
		{ 0xF2D0E6A75CC05597, Answer::True },			// ROPE_ARE_TEXTURES_LOADED
		{ 0x430386FE9BF80B45, Answer::MinusOne },		// GET_SOUND_ID
		{ 0x898CC20EA75BACD8, Answer::MinusOne },		// GET_PED_PROP_INDEX
		{ 0xE131A28626F81AB2, Answer::MinusOne },		// GET_PED_PROP_TEXTURE_INDEX
		{ 0xA60EF3B6461A4D43, Answer::NoHeadOverlay },	// GET_PED_HEAD_OVERLAY
		{ 0x6D0DE6A7B5DA71F8, Answer::PlayerName },		// GET_PLAYER_NAME
		{ 0x0EDEC3C276198689, Answer::FirstArgument },	// PED_TO_NET
		{ 0x99BFDC94A603E541, Answer::FirstArgument },	// OBJ_TO_NET
		{ 0xB4C94523F023419C, Answer::FirstArgument },	// VEH_TO_NET
		{ 0xA11700682F3AD45C, Answer::FirstArgument },	// NETWORK_GET_NETWORK_ID_FROM_ENTITY
		{ 0xCE4E5D9B0A4FF560, Answer::FirstArgument },	// NETWORK_GET_ENTITY_FROM_NETWORK_ID
		{ 0x367B936610BA360C, Answer::FirstArgument },	// NET_TO_VEH
		{ 0xBDCD95FC216A8B3E, Answer::FirstArgument },	// NET_TO_PED
		{ 0xD8515F5FEA14CB3F, Answer::FirstArgument },	// NET_TO_OBJ
		{ 0xBFFEAB45A9A9094A, Answer::FirstArgument },	// NET_TO_ENT
	};
}

FixedAnswers::Answer FixedAnswers::Find( uint64_t hashV ) {

	const auto found = std::ranges::find( Natives, hashV, &FixedNative::hashV );
	return found != std::end( Natives ) ? found->answer : Answer::None;
}

uint64_t * FixedAnswers::Invoke( Answer answer, NativeContext & context ) {

	// The result can share the arguments' storage, so the argument is taken first.
	const uint64_t first = context.GetArgumentCount() > 0 ? *reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() ) : 0;

	context.ClearResult();
	uint64_t * const result = reinterpret_cast<uint64_t *>( context.GetResultPointer() );

	switch ( answer ) {
		case Answer::True:			result[0] = 1; break;
		case Answer::MinusOne:		result[0] = 0xFFFFFFFF; break;
		case Answer::NoHeadOverlay:	result[0] = 255; break;
		case Answer::PlayerName:	result[0] = reinterpret_cast<uint64_t>( "Player" ); break;
		case Answer::FirstArgument:	result[0] = first & 0xFFFFFFFF; break;
		default:					break;
	}
	return result;
}
