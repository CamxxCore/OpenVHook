// Typed GTA VI natives used by the trainer. Hashes and slot layouts come from the scripthook-vi native database for
// build 1794606036; entities and vectors occupy two 8-byte slots each.
#pragma once

#include <windows.h>

#include <cstdint>
#include <cstring>

#include "main.h"

struct Guid { uint64_t lo = 0, hi = 0; bool Valid() const { return lo != 0 || hi != 0; } };
struct Vec3 { float x = 0, y = 0, z = 0, pad = 0; };

namespace call {

	inline void Push( uint64_t value ) { nativePush64( value ); }
	inline void Push( int value ) { nativePush64( static_cast<uint32_t>( value ) ); }
	inline void Push( bool value ) { nativePush64( value ? 1 : 0 ); }
	inline void Push( void * value ) { nativePush64( reinterpret_cast<uint64_t>( value ) ); }

	inline void Push( float value ) {

		uint32_t bits;
		memcpy( &bits, &value, sizeof( bits ) );
		nativePush64( bits );
	}

	inline void Push( const Guid & value ) {

		nativePush64( value.lo );
		nativePush64( value.hi );
	}

	inline void Push( const Vec3 & value ) {

		uint64_t slots[2];
		memcpy( slots, &value, sizeof( slots ) );
		nativePush64( slots[0] );
		nativePush64( slots[1] );
	}

	template<typename R, typename... Args>
	R Invoke( uint64_t hash, const Args &... args ) {

		nativeInit( hash );
		( Push( args ), ... );
		const uint64_t * result = nativeCall();

		R value{};
		memcpy( &value, result, sizeof( R ) );
		return value;
	}

	template<typename... Args>
	void InvokeVoid( uint64_t hash, const Args &... args ) {

		nativeInit( hash );
		( Push( args ), ... );
		nativeCall();
	}
}

namespace natives {

	// PLAYER
	inline Guid PLAYER_PED_ID() { return call::Invoke<Guid>( 0x6471F11FF69D8A77 ); }
	inline int GET_PLAYER_WANTED_LEVEL( const Guid & player ) { return call::Invoke<int>( 0xF6740262543ACD06, player ); }
	inline void CLEAR_PLAYER_WANTED_LEVEL( const Guid & player ) { call::InvokeVoid( 0x6D738559B1B46693, player ); }
	inline void SET_POLICE_IGNORE_PLAYER( const Guid & player, bool toggle ) { call::InvokeVoid( 0x3CDC5451252F7504, player, toggle ); }

	// ENTITY
	inline Vec3 GET_ENTITY_COORDS( const Guid & entity, bool alive ) { return call::Invoke<Vec3>( 0x6C660BB25792A0F9, entity, alive ); }
	inline float GET_ENTITY_HEADING( const Guid & entity ) { return call::Invoke<float>( 0x91D0AAF83DCF226A, entity ); }
	inline float GET_ENTITY_SPEED( const Guid & entity ) { return call::Invoke<float>( 0x5ACC207E04945AEF, entity ); }
	inline int GET_ENTITY_MAX_HEALTH( const Guid & entity ) { return call::Invoke<int>( 0x92E8F3C3EA28A89F, entity, false ); }
	inline bool IS_ENTITY_DEAD( const Guid & entity ) { return call::Invoke<int>( 0x18AFB44582A4E077, entity ) != 0; }
	inline Vec3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS( const Guid & entity, const Vec3 & offset ) { return call::Invoke<Vec3>( 0x4F1ED7B7E7660CD7, entity, offset ); }
	inline void SET_ENTITY_COORDS( const Guid & entity, const Vec3 & position ) { call::InvokeVoid( 0xF9F5FD94F97BC258, entity, position, false, false, false, true, 0.0f ); }
	inline void SET_ENTITY_HEALTH( const Guid & entity, int health ) { call::InvokeVoid( 0x742054EA53D89812, entity, health, Guid{}, false, false ); }
	inline void SET_ENTITY_INVINCIBLE( const Guid & entity, bool toggle ) { call::InvokeVoid( 0x3BD903475A3C78C9, entity, toggle ); }

	// PED / WEAPON
	inline bool IS_PED_IN_ANY_VEHICLE( const Guid & ped ) { return call::Invoke<int>( 0xE2DA35F466854298, ped, false, false, false ) != 0; }
	inline Guid GET_VEHICLE_PED_IS_USING( const Guid & ped ) { return call::Invoke<Guid>( 0xE5D157829F6B52FE, ped, false ); }
	inline bool GET_CURRENT_PED_WEAPON( const Guid & ped, uint32_t * weapon ) { return call::Invoke<int>( 0x465FE2ABC5781BB4, ped, static_cast<void *>( weapon ), 0, true ) != 0; }
	inline int GET_MAX_AMMO_IN_CLIP( const Guid & ped, uint32_t weapon ) { return call::Invoke<int>( 0x15769D055C723003, ped, static_cast<int>( weapon ) ); }
	inline void SET_AMMO_IN_CLIP( const Guid & ped, uint32_t weapon, int ammo ) { call::InvokeVoid( 0x29A34B68232D56CB, ped, static_cast<int>( weapon ), ammo ); }

	// VEHICLE
	inline void SET_VEHICLE_FIXED( const Guid & vehicle ) { call::InvokeVoid( 0x562E51A9867EED7D, vehicle ); }
	inline void SET_VEHICLE_FORWARD_SPEED( const Guid & vehicle, float speed ) { call::InvokeVoid( 0x60ED09180606D50B, vehicle, speed, false ); }
	inline void SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0x17EEABE3B407ECE5, vehicle, toggle ); }
	inline void SET_VEHICLE_HAS_STRONG_AXLES( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0x5BA55E03DADDAC37, vehicle, toggle ); }
	inline void SET_VEHICLE_WHEELS_CAN_BREAK( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0xFD8A04887C6EC83B, vehicle, toggle ); }
	inline void SET_VEHICLE_TYRES_CAN_BURST( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0xCAEF901A142F5B16, vehicle, toggle ); }

	// MISC / WORLD
	inline void SET_GRAVITY_LEVEL( int level ) { call::InvokeVoid( 0x469B4D7149A5CD26, level ); }
	inline void SET_CREATE_RANDOM_COPS( bool toggle ) { call::InvokeVoid( 0xFDB2AC92EFD1974D, toggle ); }
	inline void SET_RANDOM_TRAINS( bool toggle ) { call::InvokeVoid( 0x817D5675EEA93911, toggle ); }
	inline void SET_RANDOM_BOATS( bool toggle ) { call::InvokeVoid( 0xB1C924780BB2BB92, toggle ); }

	// FIRE; guide name in the database (layout position), not behaviour-checked.
	inline void ADD_EXPLOSION( const Vec3 & position, int type, float damageScale ) { call::InvokeVoid( 0x6256DACF8290A709, position, type, damageScale, true, false, 0.5f ); }

	// CLOCK
	inline int GET_CLOCK_HOURS() { return call::Invoke<int>( 0x3D4E6E6637D30DF7 ); }
	inline int GET_CLOCK_MINUTES() { return call::Invoke<int>( 0x47DC2440B1E9DDCE ); }
	inline void SET_CLOCK_TIME( int hour, int minute, int second ) { call::InvokeVoid( 0x04D21127C5AD3A60, hour, minute, second, false ); }

	// WEATHER
	inline void SET_WIND_SPEED( float speed ) { call::InvokeVoid( 0x23FB56602FF3D27D, speed ); }
	inline void SET_WIND_DIRECTION( float direction ) { call::InvokeVoid( 0xA0A82DD5D52BBF6E, direction ); }
	inline void CLEAR_OVERRIDE_WEATHER() { call::InvokeVoid( 0x9001C33C7F5C670E ); }
	inline void CLEAR_WEATHER_TYPE_PERSIST() { call::InvokeVoid( 0xECE1B51627A201A3 ); }

	// AUDIO
	inline void SKIP_RADIO_FORWARD() { call::InvokeVoid( 0x71D163DA92244226 ); }
}
