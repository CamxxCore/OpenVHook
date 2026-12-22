// Typed Grand Theft Auto VI natives. Hashes are read from the game's native handlers; names and slot layouts come from a
// public Grand Theft Auto VI native database (CC BY 4.0). Entities and vectors occupy two 8-byte slots each.
#pragma once

#include <windows.h>

#include <cstdint>
#include <cstring>
#include <type_traits>

#include "main.h"

struct Guid { uint64_t lo = 0, hi = 0; bool Valid() const { return lo != 0 || hi != 0; } };
struct Vec2 { float x = 0, y = 0; };
struct alignas(16) Vec4 { float x = 0, y = 0, z = 0, w = 0; };
struct alignas(16) Vec3 { float x = 0, y = 0, z = 0, pad = 0; };

template<size_t Count> struct NativeCells { uint64_t values[Count]; };

namespace call {

	template<size_t Count>
	inline void Push( const NativeCells<Count> & packet ) {
		for ( uint64_t value : packet.values ) nativePush64( value );
	}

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

	inline void Push( const Vec2 & value ) {
		uint64_t cell;
		static_assert( sizeof( value ) == sizeof( cell ) );
		memcpy( &cell, &value, sizeof( cell ) );
		Push( cell );
	}

	inline void Push( const Vec4 & value ) {
		uint64_t cells[2];
		static_assert( sizeof( value ) == sizeof( cells ) );
		memcpy( cells, &value, sizeof( cells ) );
		Push( cells[0] );
		Push( cells[1] );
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
	inline Guid GET_CLOSEST_VEHICLE( const Vec3 & position, float radius, uint64_t modelKey, int flags ) { return call::Invoke<Guid>( 0xC9BAE7E4AD0BA2FC, position, radius, modelKey, flags ); }
	// Older trainer headers used a Guid for the two position cells and a pointer for the model key.
	template<typename Position, std::enable_if_t<std::is_same_v<Position, Guid>, int> = 0>
	inline Guid GET_CLOSEST_VEHICLE( const Position & packedPosition, float radius, void * modelKey, int flags ) {
		return call::Invoke<Guid>( 0xC9BAE7E4AD0BA2FC, packedPosition, radius, modelKey, flags );
	}
	inline bool IS_VEHICLE_ATTACHED_TO_TOW_TRUCK( const Guid & towTruck, const Guid & towedVehicle ) { return call::Invoke<int>( 0xCF8C9C9D77880E7A, towTruck, towedVehicle ) != 0; }
	inline void SET_VEHICLE_FIXED( const Guid & vehicle ) { call::InvokeVoid( 0x562E51A9867EED7D, vehicle ); }
	inline void SET_VEHICLE_FORWARD_SPEED( const Guid & vehicle, float speed ) { call::InvokeVoid( 0x60ED09180606D50B, vehicle, speed, false ); }
	inline void SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0x17EEABE3B407ECE5, vehicle, toggle ); }
	inline void SET_VEHICLE_HAS_STRONG_AXLES( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0x5BA55E03DADDAC37, vehicle, toggle ); }
	inline void SET_VEHICLE_WHEELS_CAN_BREAK( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0xFD8A04887C6EC83B, vehicle, toggle ); }
	inline void SET_VEHICLE_TYRES_CAN_BURST( const Guid & vehicle, bool toggle ) { call::InvokeVoid( 0xCAEF901A142F5B16, vehicle, toggle ); }

	// MISC / WORLD
	inline void SET_CAM_COORD( int cam, const Vec3 & position, bool p2 ) { call::InvokeVoid( 0x611B6219061182BE, cam, position, p2 ); }
	inline void SET_CAM_ROT( int cam, const Vec3 & rotation, int rotationOrder, bool p3 ) { call::InvokeVoid( 0xF52878E69C20597E, cam, rotation, rotationOrder, p3 ); }
	inline void SET_FOCUS_POS_AND_VEL( const Vec3 & position, const Vec3 & velocity ) { call::InvokeVoid( 0x99BABF1DDA091077, position, velocity ); }
	inline int BLIP_ADD_FOR_COORDS( int styleHash, const Vec3 & position ) { return call::Invoke<int>( 0x09692FFDAAB262AC, styleHash, position ); }
	inline bool SET_BLIP_COORDS( int blip, const Vec3 & position ) { return call::Invoke<int>( 0x1DC2B631B0098B0A, blip, position ) != 0; }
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
	inline void SET_WEATHER_TYPE( int weatherNameHash, bool now, bool persist, bool transition, float seconds, int p5, bool p6 ) { call::InvokeVoid( 0x01F6A4A5A6E8B0E5, weatherNameHash, now, persist, transition, seconds, p5 != 0, p6 ); }
	inline void SET_WIND_SPEED( float speed ) { call::InvokeVoid( 0x23FB56602FF3D27D, speed ); }
	inline void SET_WIND_DIRECTION( float direction ) { call::InvokeVoid( 0xA0A82DD5D52BBF6E, direction ); }
	inline void CLEAR_OVERRIDE_WEATHER() { call::InvokeVoid( 0x9001C33C7F5C670E ); }
	inline void CLEAR_WEATHER_TYPE_PERSIST() { call::InvokeVoid( 0xECE1B51627A201A3 ); }

	// AUDIO
	inline uint32_t _GET_PLAYER_RADIO_STATION_HASH() { return call::Invoke<uint32_t>( 0x0329D4DB2FC4C2D5 ); }
	// Legacy VI spelling. This returns the 32-bit station name hash.
	inline int GET_PLAYER_RADIO_STATION_GENRE() { return static_cast<int>( _GET_PLAYER_RADIO_STATION_HASH() ); }
	inline void SKIP_RADIO_FORWARD() { call::InvokeVoid( 0x71D163DA92244226 ); }

	// Some handlers read packed subfields of one cell. Keep all eight bytes of those cells.
	inline bool _0x10EBE15121CAB32A( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x10EBE15121CAB32A, p0, p1, packed ) != 0; } // call 0x144474910
	inline bool _0x146B1CD1E0D9C3C3( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x146B1CD1E0D9C3C3, p0, p1, packed ) != 0; } // call 0x144475370
	inline bool _0x1970F7D08DCC69EC( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x1970F7D08DCC69EC, p0, p1, packed ) != 0; } // call 0x1444740F0
	inline bool _0x50309267421BFAA2( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x50309267421BFAA2, p0, p1, packed ) != 0; } // call 0x144473EE0
	inline void _0x61E8027667A9FFC6( int p0, int p1, uint64_t packed ) { call::InvokeVoid( 0x61E8027667A9FFC6, p0, p1, packed ); } // call 0x145C4CA00
	inline bool _0x71F7D7BC499601A7( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x71F7D7BC499601A7, p0, p1, packed ) != 0; } // call 0x144474D60
	inline bool _0x82C436D9CF2D9600( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x82C436D9CF2D9600, p0, p1, packed ) != 0; } // call 0x144473AD0
	inline bool _0x9ED008F5E359FFF8( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0x9ED008F5E359FFF8, p0, p1, packed ) != 0; } // call 0x144474500
	inline void _0xB3B3ABAD40F11A62( int p0, int p1, uint64_t packed ) { call::InvokeVoid( 0xB3B3ABAD40F11A62, p0, p1, packed ); } // call 0x14446D830
	inline bool _0xC7A809F88942CC76( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0xC7A809F88942CC76, p0, p1, packed ) != 0; } // call 0x144474B20
	inline int _0xFCF521ABE199E7EF( int p0, int p1, uint64_t packed ) { return call::Invoke<int>( 0xFCF521ABE199E7EF, p0, p1, packed ); } // call 0x144BEFAA0
	inline int _0x57C08508BA6108A5( int p0, uint64_t packed ) { return call::Invoke<int>( 0x57C08508BA6108A5, p0, packed ); } // call 0x145E8F690
	inline void _0x5DC95A285DF53D4D( int p0, uint64_t packed ) { call::InvokeVoid( 0x5DC95A285DF53D4D, p0, packed ); } // call 0x144478720
	inline void _0x75549F1970AC6ACD( int p0, uint64_t packed ) { call::InvokeVoid( 0x75549F1970AC6ACD, p0, packed ); } // call 0x141B9CA80
	inline void _0x83B0DF0FFCBE9C28( int p0, uint64_t packed ) { call::InvokeVoid( 0x83B0DF0FFCBE9C28, p0, packed ); } // call 0x14591DCA0
	inline void _0x15A392F3BE10012F( const Guid & p0, uint64_t cell1, uint64_t cell2, uint64_t cell3, uint64_t cell4, uint64_t cell5, uint64_t cell6, uint64_t cell7 ) { call::InvokeVoid( 0x15A392F3BE10012F, p0, cell1, cell2, cell3, cell4, cell5, cell6, cell7 ); } // call 0x143808500
	inline void _0x3416604EA3AAF407( int p0, int p1, int p2, const Guid & p3, uint64_t packed ) { call::InvokeVoid( 0x3416604EA3AAF407, p0, p1, p2, p3, packed ); } // call 0x143C1DF70
	// The handler copies the 0x90-byte argument frame into a local at 0x144504D93.
	inline int _0xD3CF049D2B06083D( const NativeCells<18> & packet ) { return call::Invoke<int>( 0xD3CF049D2B06083D, packet ); }
	inline bool IS_POINT_ON_ROAD( const Vec3 & coords, const Guid & vehicle ) { return call::Invoke<int>( 0x03AC94F6EDA40B54, coords, vehicle ) != 0; }
	inline bool IS_POINT_ON_ROAD( const Vec3 & coords ) { return IS_POINT_ON_ROAD( coords, Guid{} ); }
	template<typename Position, std::enable_if_t<std::is_same_v<Position, Guid>, int> = 0>
	inline bool IS_POINT_ON_ROAD( const Position & packedCoords ) {
		Vec3 coords;
		memcpy( &coords, &packedCoords, sizeof( coords ) );
		return IS_POINT_ON_ROAD( coords );
	}
	inline bool GET_CLOSEST_VEHICLE_NODE_WITH_HEADING( const Vec3 & coords, Vec3 * outPosition, float * outHeading, int nodeType, float p6, bool p7 ) { return call::Invoke<int>( 0x34DBCCABDC3002B3, coords, outPosition, outHeading, nodeType, p6, p7 ) != 0; }
	inline bool GET_CLOSEST_VEHICLE_NODE_WITH_HEADING( const Vec3 & coords, Vec3 * outPosition, float * outHeading, int nodeType ) {
		return GET_CLOSEST_VEHICLE_NODE_WITH_HEADING( coords, outPosition, outHeading, nodeType, 0.0f, false );
	}
	template<typename Position, std::enable_if_t<std::is_same_v<Position, Guid>, int> = 0>
	inline bool GET_CLOSEST_VEHICLE_NODE_WITH_HEADING( const Position & packedCoords, void * outPosition, void * outHeading, int nodeType ) {
		Vec3 coords;
		memcpy( &coords, &packedCoords, sizeof( coords ) );
		return GET_CLOSEST_VEHICLE_NODE_WITH_HEADING( coords, static_cast<Vec3 *>( outPosition ), static_cast<float *>( outHeading ), nodeType );
	}
	inline void SET_RANDOM_WEATHER_TYPE( bool p0, bool p1 ) { call::InvokeVoid( 0x1354C38D91A58041, p0, p1 ); }
	inline void SET_RANDOM_WEATHER_TYPE( bool p0 ) { SET_RANDOM_WEATHER_TYPE( p0, false ); }
	inline void ENABLE_CONTROL_ACTION( int control, int action, bool enableRelatedActions ) { call::InvokeVoid( 0xA29B3EAACAEDDFDA, control, action, enableRelatedActions ); }
	inline void ENABLE_CONTROL_ACTION( int control, int action ) { ENABLE_CONTROL_ACTION( control, action, false ); }

	inline bool _0x37E7EAF72A7ECC79( const Vec2 & position, uint64_t unused ) { return call::Invoke<int>( 0x37E7EAF72A7ECC79, position, unused ) != 0; } // call 0x145E523F0
	inline int _0x47E1A0E4C2A8730C( uint64_t packed ) { return call::Invoke<int>( 0x47E1A0E4C2A8730C, packed ); } // call 0x144BEB3F0
	inline Vec4 _0x7640533B8ABF1655( const Vec4 & p0, const Vec4 & p1, const Vec4 & p2, int p3, int p4, int p5 ) { return call::Invoke<Vec4>( 0x7640533B8ABF1655, p0, p1, p2, p3, p4, p5 ); } // call 0x14540E340
	inline int _0x883D8E175F579543() { return call::Invoke<int>( 0x883D8E175F579543 ); } // 0x144952B66..0x144952B71 returns zero.
}

// BEGIN GENERATED NATIVES (declare_natives.py)
// Prototypes derived from handler code; void * marks an 8-byte slot whose meaning is not known yet.
namespace natives {

	inline void * _GET_STREAMING_FOCUS_ENTITY() { return call::Invoke<void *>( 0xBE0F39BFDF49C015 ); } // call 0x1418343E0
	inline int _SCRIPT_GET_THREAD_RESOURCE_COUNT_BY_TYPE( int p0 ) { return call::Invoke<int>( 0x4566E7F729CA9638, p0 ); } // call 0x1410344E0
	inline void _SCRIPT_CLEAR_THREAD_RESOURCE_ENTRY( int p0, int p1 ) { call::InvokeVoid( 0x967A55034874451C, p0, p1 ); } // call 0x1429D13B0
	inline bool _0x584E70EE794A16F5( void * p0, bool p1, int p2 ) { return call::Invoke<int>( 0x584E70EE794A16F5, p0, p1, p2 ) != 0; } // call 0x1429CE220
	inline bool _SCRIPT_FILL_RESOURCE_IDS_BY_TYPE( int p0, void * p1, const Guid & p2 ) { return call::Invoke<int>( 0x5C5835CC943D0D9B, p0, p1, p2 ) != 0; } // call 0x140EE5F70
	inline Guid _SCRIPT_POP_RESOURCE_ID( int p0, int p1 ) { return call::Invoke<Guid>( 0x3669B73C80DCFA53, p0, p1 ); } // call 0x1429CE1F0
	inline int _0xB43C52820BB931FC( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0xB43C52820BB931FC, p0, p1, p2, p3 ); } // call 0x1409D4270
	inline bool _SCRIPT_HAS_RESOURCE_ENTRY( int p0, int p1 ) { return call::Invoke<int>( 0x53DA7F430ADB8710, p0, p1 ) != 0; } // call 0x1429CDFC0
	inline void * _SCRIPT_EXECUTE_RESOURCE_FUNC_WITH_RETURN( int p0, int p1, void * p2 ) { return call::Invoke<void *>( 0x57CD9BE02CC675FC, p0, p1, p2 ); } // call 0x1429CD780
	inline Guid _SCRIPT_GET_RESOURCE_ID( int p0, int p1 ) { return call::Invoke<Guid>( 0x14854FAF0156CE5F, p0, p1 ); } // call 0x1429CD450
	inline void _SCRIPT_REGISTER_RESOURCE_ID( int p0, const Guid & p1 ) { call::InvokeVoid( 0x1E5CB67576A79F57, p0, p1 ); } // call 0x1429CCDD0
	inline void _SCRIPT_SET_THREAD_CONTEXT_VALUE( void * p0 ) { call::InvokeVoid( 0x50F5DDF10038C824, p0 ); } // call 0x141825350
	inline void _SCRIPT_ADD_THREAD_RESOURCE_REF( int p0, int p1 ) { call::InvokeVoid( 0xC148E39994ED217E, p0, p1 ); } // call 0x14124C980
	inline void _SCRIPT_REMOVE_THREAD_RESOURCE_REF( int p0, int p1 ) { call::InvokeVoid( 0x36A8BA7B778D681D, p0, p1 ); } // call 0x1411F9690
	inline void * _SCRIPT_CREATE_RESOURCE_WRAPPER( void * p0 ) { return call::Invoke<void *>( 0xDF8574FFC713A109, p0 ); } // call 0x1429CC6E0
	inline bool _NETWORK_IS_ENTITY_SCRIPT_CONTROLLED_OR_FREE( const Guid & p0 ) { return call::Invoke<int>( 0x7E4128590A47CC92, p0 ) != 0; } // call 0x142B7BC90
	inline bool _NETWORK_IS_ENTITY_NETWORK_CONTROL_ALLOWED( const Guid & p0 ) { return call::Invoke<int>( 0xAB22C6F2876507BD, p0 ) != 0; } // call 0x142B7BC30
	inline void _NETWORK_REQUEST_ENTITY_SCRIPT_CONTROL_PATH( const Guid & p0 ) { call::InvokeVoid( 0xCF82A1E0E40A9013, p0 ); } // call 0x142B7BB80
	inline void _NETWORK_CLEAR_ENTITY_CONTROL_FLAG( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF4CDF374E3EB9E69, p0, p1 ); } // call 0x142B7BAB0
	inline void _NETWORK_SET_ENTITY_CONTROL_FLAG( const Guid & p0, int p1 ) { call::InvokeVoid( 0x017A5FD5D6677F0C, p0, p1 ); } // call 0x142B7B9E0
	inline bool _0x282FA1C2890CEA5F( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x282FA1C2890CEA5F, p0, p1, p2 ) != 0; } // call 0x142B7B970
	inline bool _0x6E0B2C1768B0DA7B( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6E0B2C1768B0DA7B, p0, p1, p2 ) != 0; } // call 0x142B7B530
	inline float _0xC2A9EC39C422A806( const Guid & p0 ) { return call::Invoke<float>( 0xC2A9EC39C422A806, p0 ); } // call 0x142B7B4D0
	inline float _0xC26C7E69CF94CBB1( const Guid & p0 ) { return call::Invoke<float>( 0xC26C7E69CF94CBB1, p0 ); } // call 0x142B7B470
	inline float _0x93C629215C54A852( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x93C629215C54A852, p0, p1 ); } // call 0x141733D90
	inline float _0x127FAA37E18754BC( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x127FAA37E18754BC, p0, p1 ); } // call 0x142B7B380
	inline void * _0x3A3276E85EA2736E( const Guid & p0, int p1, int p2 ) { return call::Invoke<void *>( 0x3A3276E85EA2736E, p0, p1, p2 ); } // call 0x142B7B080
	inline float _0x3AF90116C7183177( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x3AF90116C7183177, p0, p1 ); } // call 0x142B7B000
	inline float _0xB682036E53B403BE( const Guid & p0 ) { return call::Invoke<float>( 0xB682036E53B403BE, p0 ); } // call 0x142B7AFA0
	inline float _0x5D3957FD8E8CFC2D( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x5D3957FD8E8CFC2D, p0, p1 ); } // call 0x142B7AEF0
	inline void _0x41281B362479E5A8( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x41281B362479E5A8, p0, p1, p2 ); } // call 0x142B7A160
	inline void _APPLY_SCRIPT_THREAD_INT( const Guid & p0, int p1 ) { call::InvokeVoid( 0x39BF898F1305D8F6, p0, p1 ); } // call 0x142B7A080
	inline void _SET_VEHICLE_FIXED_2( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE645C63385285F13, p0, p1 ); } // call 0x145A9E360
	inline bool _0xD525D75318B2353C( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xD525D75318B2353C, p0, p1, p2 ) != 0; } // call 0x142B79F40
	inline void _SET_THREAD_FLAG_B1( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4206462198644846, p0, p1 ); } // call 0x142B79E80
	inline void _SET_THREAD_FLAG_B2( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x763A381E2860FF6B, p0, p1 ); } // call 0x142B79DC0
	inline void _SET_THREAD_FLAG_B0( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5F3B5E8B3A87F93A, p0, p1 ); } // call 0x142B79D00
	inline void _0x51DC189B5D8AEC27( const Guid & p0, int p1, int p2, bool p3, const Guid & p4, int p5 ) { call::InvokeVoid( 0x51DC189B5D8AEC27, p0, p1, p2, p3, p4, p5 ); } // call 0x142B79BA0
	inline void _0x7D6D6C67FD875D32( const Guid & p0, int p1, float p2, bool p3, int p4, const Guid & p5, int p6 ) { call::InvokeVoid( 0x7D6D6C67FD875D32, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x142B79A20
	inline void _0x3D6794180DCB4191( const Guid & p0, int p1, int p2, bool p3, const Guid & p4, int p5 ) { call::InvokeVoid( 0x3D6794180DCB4191, p0, p1, p2, p3, p4, p5 ); } // call 0x142B798E0
	inline void _0xAE3C5DD8D5A27CA5( const Guid & p0, int p1, float p2, bool p3, int p4, const Guid & p5, int p6 ) { call::InvokeVoid( 0xAE3C5DD8D5A27CA5, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145B3B140
	inline void SET_PED_MICRO_MORPH( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xE328B8CEB1FC19FA, p0, p1, p2 ); } // call 0x142B79710
	inline bool _QUERY_PED_COMMAND_ENTRY( const Guid & p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x610E49FFC0081A6C, p0, p1, p2, p3 ) != 0; } // call 0x145AD72B0
	inline void * _UGC_REQUEST_CONTENT_DATA( void * p0, void * p1 ) { return call::Invoke<void *>( 0x9278B505EEAE400F, p0, p1 ); } // call 0x14081B9A0
	inline void * _0x07951F625AC95F4E( void * p0, void * p1 ) { return call::Invoke<void *>( 0x07951F625AC95F4E, p0, p1 ); } // call 0x14081B9A0
	inline void * _0x43B7B995FD682F72( void * p0, void * p1 ) { return call::Invoke<void *>( 0x43B7B995FD682F72, p0, p1 ); } // call 0x14081B9A0
	inline void * _0x0644E68779ADDFB5( void * p0, void * p1 ) { return call::Invoke<void *>( 0x0644E68779ADDFB5, p0, p1 ); } // call 0x14081B9A0
	inline void * _0xA64EB6AE4C2C9799( void * p0, void * p1 ) { return call::Invoke<void *>( 0xA64EB6AE4C2C9799, p0, p1 ); } // call 0x14081B9A0
	inline void _QUEUE_NETWORK_EVENT_ENTRY( int p0, int p1, void * p2, int p3, void * p4, bool p5 ) { call::InvokeVoid( 0xCE97EBA619D25DA6, p0, p1, p2, p3, p4, p5 ); } // call 0x145B58A30
	inline void * _LOOKUP_NETWORK_EVENT_ENTRY( int p0 ) { return call::Invoke<void *>( 0xC4B8BF0E06733F78, p0 ); } // call 0x142BB2D70
	inline void * _0xCB8C91AA3CBCB939( const Guid & p0, int p1, int p2, int p3, int p4 ) { return call::Invoke<void *>( 0xCB8C91AA3CBCB939, p0, p1, p2, p3, p4 ); } // call 0x142E12160
	inline void * _0xADD7AE02C8476ACD( int p0 ) { return call::Invoke<void *>( 0xADD7AE02C8476ACD, p0 ); } // call 0x142E0FE70
	inline bool _0x709FD3E754324D2A( int p0, void * p1 ) { return call::Invoke<int>( 0x709FD3E754324D2A, p0, p1 ) != 0; } // call 0x1414A4930
	inline bool _0x433592D1FAC6828F( int p0, void * p1, void * p2, void * p3, void * p4, void * p5, void * p6 ) { return call::Invoke<int>( 0x433592D1FAC6828F, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x144F950D0
	inline float _0xFC796020E2D4594F( void * p0 ) { return call::Invoke<float>( 0xFC796020E2D4594F, p0 ); } // call 0x141FFFB70
	inline bool _0xFE9AEBD6F9FD3B0E( void * p0, int p1, void * p2 ) { return call::Invoke<int>( 0xFE9AEBD6F9FD3B0E, p0, p1, p2 ) != 0; } // call 0x141FFFAA0
	inline float _0xB89853B7B9903B39( void * p0 ) { return call::Invoke<float>( 0xB89853B7B9903B39, p0 ); } // call 0x140DE03C0
	inline bool _0xF6391E3C4090072A( void * p0, int p1, void * p2 ) { return call::Invoke<int>( 0xF6391E3C4090072A, p0, p1, p2 ) != 0; } // call 0x141FFFA40
	inline bool _0xBD108B2F2E5D5F55( void * p0 ) { return call::Invoke<int>( 0xBD108B2F2E5D5F55, p0 ) != 0; } // call 0x141FFFA00
	inline bool _0x73E518F7444ED924( void * p0 ) { return call::Invoke<int>( 0x73E518F7444ED924, p0 ) != 0; } // call 0x141FFF9D0
	inline void _0xC20A8681434F3F40( void * p0, float p1, float p2 ) { call::InvokeVoid( 0xC20A8681434F3F40, p0, p1, p2 ); } // call 0x143182CA0
	inline void _0x532057B50B55360F( void * p0, float p1, float p2 ) { call::InvokeVoid( 0x532057B50B55360F, p0, p1, p2 ); } // call 0x143182C40
	inline void _0x1E250D26787BFAE6( void * p0, float p1, float p2 ) { call::InvokeVoid( 0x1E250D26787BFAE6, p0, p1, p2 ); } // call 0x143182BE0
	inline void _0x0FB59CA149FB9AD1( void * p0, float p1, float p2 ) { call::InvokeVoid( 0x0FB59CA149FB9AD1, p0, p1, p2 ); } // call 0x143182B80
	inline void _APPLY_BUFFER_ENTRIES_WITH_VECTOR( void * p0, const Guid & p1 ) { call::InvokeVoid( 0xC42E612F78EF8E8D, p0, p1 ); } // call 0x143182B00
	inline void _APPLY_BUFFER_ENTRIES( void * p0, const Guid & p1 ) { call::InvokeVoid( 0x25AB2756110D7FD8, p0, p1 ); } // call 0x144E58610
	inline void * _GET_SCRIPT_COMMAND_MODULE() { return call::Invoke<void *>( 0x077C944C9453210E ); } // call 0x14321C0E0
	inline void * _0x30362AF8D0FB8956() { return call::Invoke<void *>( 0x30362AF8D0FB8956 ); } // call 0x143219F40
	inline void * _0x44231ADF1D912AB4() { return call::Invoke<void *>( 0x44231ADF1D912AB4 ); } // call 0x143218750
	inline void * _0x890F22D957C86D4B() { return call::Invoke<void *>( 0x890F22D957C86D4B ); } // call 0x141CBD830
	inline void * _0x4E5018D56E5FBB01() { return call::Invoke<void *>( 0x4E5018D56E5FBB01 ); } // call 0x143216940
	inline void * _0xAC1459FCF4E74606() { return call::Invoke<void *>( 0xAC1459FCF4E74606 ); } // call 0x143215D00
	inline void * _0x15235934F23A5F99() { return call::Invoke<void *>( 0x15235934F23A5F99 ); } // call 0x141B50BD0
	inline void * _GET_OBJECT_IF_AVAILABLE() { return call::Invoke<void *>( 0x78F783259F24AAFF ); } // call 0x145B57CA0
	inline void * _0x973D9118C2C1C3D6() { return call::Invoke<void *>( 0x973D9118C2C1C3D6 ); } // call 0x143214450
	inline void * _0xC0D92276715AAD62() { return call::Invoke<void *>( 0xC0D92276715AAD62 ); } // call 0x143213B40
	inline void * _0x4801FE7000EA8EFD() { return call::Invoke<void *>( 0x4801FE7000EA8EFD ); } // call 0x143212D00
	inline void * _RESOLVE_HANDLE_TO_OBJECT( void * p0 ) { return call::Invoke<void *>( 0xEA1B663679B66ED1, p0 ); } // call 0x143759820
	inline void * _GET_GLOBAL_SINGLETON_OBJECT() { return call::Invoke<void *>( 0xF6A70862450D627C ); } // call 0x141BDD7E0
	inline void * _GET_MANAGER_OBJECT_BY_INDEX( int p0 ) { return call::Invoke<void *>( 0xD6D72999D007EBF0, p0 ); } // call 0x143759660
	inline void * _GET_OBJECT_BY_INDEX_AND_KEY( int p0, int p1, void * p2 ) { return call::Invoke<void *>( 0x6A8A4B809BEC56D9, p0, p1, p2 ); } // call 0x143759410
	inline void * _0xC353F42F8DF7CA46( int p0, int p1, void * p2, void * p3 ) { return call::Invoke<void *>( 0xC353F42F8DF7CA46, p0, p1, p2, p3 ); } // call 0x143758B00
	inline void * _0x2383CE86E9D52467( int p0, int p1, void * p2 ) { return call::Invoke<void *>( 0x2383CE86E9D52467, p0, p1, p2 ); } // call 0x143758AE0
	inline bool _0x018EAFFAA2C501E5( void * p0 ) { return call::Invoke<int>( 0x018EAFFAA2C501E5, p0 ) != 0; } // call 0x141323480
	inline void _0xD37DE96EBD7E76AF( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD37DE96EBD7E76AF, p0, p1 ); } // call 0x143808460
	inline void _0xA6B7FAA17851B238( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA6B7FAA17851B238, p0, p1 ); } // call 0x1438083D0
	inline void _0x67ECBD982B3D09A5( const Guid & p0, void * p1, float p2, int p3 ) { call::InvokeVoid( 0x67ECBD982B3D09A5, p0, p1, p2, p3 ); } // call 0x145D96B10
	inline void _0xB400FB7162A3A5BE( const Guid & p0, void * p1, int p2, int p3 ) { call::InvokeVoid( 0xB400FB7162A3A5BE, p0, p1, p2, p3 ); } // call 0x145D96A80
	inline bool _0x42BCC36F0815FE67( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x42BCC36F0815FE67, p0, p1, p2 ) != 0; } // call 0x143826E60
	inline bool _0x2FB102F52A8CC950( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x2FB102F52A8CC950, p0, p1, p2 ) != 0; } // call 0x143826D90
	inline void _0x6FB8352B1760566E( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x6FB8352B1760566E, p0, p1 ); } // call 0x143826CF0
	inline void _0xCE8D72FFBB04E340( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0xCE8D72FFBB04E340, p0, p1, p2 ); } // call 0x143826C90
	inline void _0x1D9249664F42B3DC( const Guid & p0, void * p1, void * p2, void * p3 ) { call::InvokeVoid( 0x1D9249664F42B3DC, p0, p1, p2, p3 ); } // call 0x145A82370
	inline void _0x128FB78EEF05D67F( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x128FB78EEF05D67F, p0, p1, p2, p3 ); } // call 0x143826C00
	inline void _0xF617195306751EC8( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF617195306751EC8, p0, p1, p2 ); } // call 0x143C396E0
	inline void _0x86C2F731EA528E4D( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x86C2F731EA528E4D, p0, p1, p2 ); } // call 0x143C39670
	inline void _0x18C604751D80CE34( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x18C604751D80CE34, p0, p1, p2 ); } // call 0x143C39620
	inline void _0x765EEACC6CBCDD50( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x765EEACC6CBCDD50, p0, p1, p2 ); } // call 0x143C395B0
	inline int _0xA2BD4F18E965537B( int p0 ) { return call::Invoke<int>( 0xA2BD4F18E965537B, p0 ); } // call 0x143C395A0
	inline bool _0xCBB3608EE82081CE( const Guid & p0 ) { return call::Invoke<int>( 0xCBB3608EE82081CE, p0 ) != 0; } // call 0x143C39560
	inline void _ADD_BLOOD_POOL_2( const Guid & p0, float p1, float p2, float p3, void * p4, void * p5, int p6 ) { call::InvokeVoid( 0x8A54239508F7D679, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C394E0
	inline void _ADD_BLOOD_POOL( const Guid & p0 ) { call::InvokeVoid( 0x59FEB2B005D13387, p0 ); } // call 0x143C394C0
	inline void _ADD_BLOOD_POOLS_FOR_PED_WITH_PARAMS( const Guid & p0, float p1, float p2, float p3, int p4 ) { call::InvokeVoid( 0x9105B6B43CB611E1, p0, p1, p2, p3, p4 ); } // call 0x143C393B0
	inline void _ADD_BLOOD_POOLS_FOR_PED( const Guid & p0 ) { call::InvokeVoid( 0x0C1416C020317316, p0 ); } // call 0x143C39370
	inline void _0xB08642659114809D( int p0, int p1, int p2 ) { call::InvokeVoid( 0xB08642659114809D, p0, p1, p2 ); } // call 0x143C39360
	inline int _0xD5FD8059A5ADD7F7( void * p0 ) { return call::Invoke<int>( 0xD5FD8059A5ADD7F7, p0 ); } // call 0x143C390B0
	inline int ADD_DECAL( int p0, const Guid & p1, const Guid & p2, const Guid & p3, float p4, float p5, float p6, float p7, float p8, float p9, float p10, float p11, int p12, int p13, int p14, int p15 ) { return call::Invoke<int>( 0xDB107A3FA834D989, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15 ); } // call 0x143C38E20
	inline void _0xCB597BC119FC3BCE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xCB597BC119FC3BCE, p0, p1 ); } // call 0x143C38D70
	inline void _0xE949D65FD9A8E239( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xE949D65FD9A8E239, p0, p1, p2 ); } // call 0x143C38C90
	inline void _ADD_ENTITY_TO_ENTITY_MASK_WITH_INTENSITY( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xCAC3F6CA6A721426, p0, p1, p2 ); } // call 0x143C38C00
	inline void _ADD_ENTITY_TO_ENTITY_MASK( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEACAFCDC3907E032, p0, p1 ); } // call 0x143C38B70
	inline void _ADD_ENTITY_TRACKING_TRAILS( const Guid & p0 ) { call::InvokeVoid( 0xAFC7210CE526DD54, p0 ); } // call 0x140350170
	inline void ADD_EXPLOSION_WITH_USER_VFX( const Guid & p0, int p1, int p2, float p3, int p4, int p5, float p6 ) { call::InvokeVoid( 0xC5985661AC45DA60, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C388D0
	inline void ADD_PETROL_TRAIL_DECAL_INFO( const Guid & p0, float p1 ) { call::InvokeVoid( 0x2FC2D1758CCAB049, p0, p1 ); } // call 0x143C37C30
	inline void _0x664F7B66A047DC8C( const Guid & p0 ) { call::InvokeVoid( 0x664F7B66A047DC8C, p0 ); } // call 0x143C38850
	inline void _ADD_MODEL_TO_EVENT_MONITOR( void * p0, bool p1, bool p2 ) { call::InvokeVoid( 0x9BB568019F752C95, p0, p1, p2 ); } // call 0x141BBA720
	inline Guid _0xF9190E61D22BD052( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<Guid>( 0xF9190E61D22BD052, p0, p1, p2 ); } // call 0x143C387E0
	inline int _0x3E0305B7E716C140( int p0, bool p1, bool p2 ) { return call::Invoke<int>( 0x3E0305B7E716C140, p0, p1, p2 ); } // call 0x143C38790
	inline void ADD_OWNED_EXPLOSION( const Guid & p0, const Guid & p1, int p2, float p3, int p4, int p5, float p6 ) { call::InvokeVoid( 0x9B2B2FE927B56E85, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C38540
	inline void _0xEB4BDA9D2F48B992( float p0, float p1, float p2 ) { call::InvokeVoid( 0xEB4BDA9D2F48B992, p0, p1, p2 ); } // call 0x143C38510
	inline void _0x56DA22EEE710CD38( const Guid & p0, const Guid & p1, float p2, float p3, float p4, float p5 ) { call::InvokeVoid( 0x56DA22EEE710CD38, p0, p1, p2, p3, p4, p5 ); } // call 0x143C38390
	inline float _0x1901FB8088931194( const Guid & p0, const Guid & p1, float p2, float p3, float p4 ) { return call::Invoke<float>( 0x1901FB8088931194, p0, p1, p2, p3, p4 ); } // call 0x143C38090
	inline int ADD_SHOCKING_EVENT_AT_POSITION( int p0, const Guid & p1, float p2, float p3, float p4, float p5, float p6, float p7, float p8, const Guid & p9, float p10, int p11, int p12 ) { return call::Invoke<int>( 0xF64ADA162607BAAB, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12 ); } // call 0x143C37EC0
	inline int ADD_SHOCKING_EVENT_FOR_ENTITY( int p0, const Guid & p1, float p2, float p3, float p4, float p5, float p6, float p7, float p8, const Guid & p9, float p10, float p11, int p12, int p13, int p14 ) { return call::Invoke<int>( 0x89076BDD80270C41, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14 ); } // call 0x143C37C50
	inline void _0x4867B623E50FD1C3( const Guid & p0, float p1 ) { call::InvokeVoid( 0x4867B623E50FD1C3, p0, p1 ); } // call 0x143C37C30
	inline void _0x2193BF6A96393F03( int p0, int p1, int p2 ) { call::InvokeVoid( 0x2193BF6A96393F03, p0, p1, p2 ); } // call 0x143C37C20
	inline void ADD_PATROL_ROUTE_LINK( int p0, int p1 ) { call::InvokeVoid( 0x581750061E0C2116, p0, p1 ); } // call 0x143C37C10
	inline void _ADD_UNIQUE_HASH_OVERRIDE( int p0, int p1 ) { call::InvokeVoid( 0x22FB932ECB86D078, p0, p1 ); } // call 0x143C37C00
	inline int ADD_VEG_MODIFIER_SPHERE( const Guid & p0, float p1, int p2, int p3, const Guid & p4 ) { return call::Invoke<int>( 0xA88BA18B05AF086D, p0, p1, p2, p3, p4 ); } // call 0x143C37AF0
	inline int _ADD_VEG_MODIFIER_ZONE( int p0, int p1, int p2, const Guid & p3 ) { return call::Invoke<int>( 0xE17466CC42CCDBD7, p0, p1, p2, p3 ); } // call 0x143C37760
	inline void _0x1790CCB4DF2EC0CF( int p0, int p1, int p2 ) { call::InvokeVoid( 0x1790CCB4DF2EC0CF, p0, p1, p2 ); } // call 0x143C37750
	inline int _0x1C97BB4B57671734( int p0, int p1, int p2, bool p3 ) { return call::Invoke<int>( 0x1C97BB4B57671734, p0, p1, p2, p3 ); } // call 0x143C37740
	inline void _SET_ANIMAL_IS_WILD( const Guid & p0, int p1 ) { call::InvokeVoid( 0x320C3FF45146827B, p0, p1 ); } // call 0x143C37710
	inline int _0xCF8DF71A16CBEA4C( int p0, const Guid & p1, float p2, float p3, float p4, float p5, float p6, float p7, int p8 ) { return call::Invoke<int>( 0xCF8DF71A16CBEA4C, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x143C37550
	inline void _0xB43F5E0F3C2A7E5C( int p0, int p1 ) { call::InvokeVoid( 0xB43F5E0F3C2A7E5C, p0, p1 ); } // call 0x143C37520
	inline bool _0x3811EA41E678F3BF( int p0, int p1 ) { return call::Invoke<int>( 0x3811EA41E678F3BF, p0, p1 ) != 0; } // call 0x143C374E0
	inline bool GET_ANIMAL_TUNING_BOOL_PARAM( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xB5C699FCE3E66C7D, p0, p1 ) != 0; } // call 0x143C37480
	inline void SET_ANIMAL_TUNING_BOOL_PARAM( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x05A68E78600E1FBD, p0, p1, p2 ); } // call 0x143C37430
	inline void SET_ANIMAL_TUNING_FLOAT_PARAM( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x8688DBB03425DD37, p0, p1, p2 ); } // call 0x143C37360
	inline int _ANIMPOSTFX_GET_STACKHASH( int p0 ) { return call::Invoke<int>( 0x6E0032647BD3336B, p0 ); } // call 0x143C37350
	inline void _0xE2CCA3D98906D13D( int p0, const Guid & p1 ) { call::InvokeVoid( 0xE2CCA3D98906D13D, p0, p1 ); } // call 0x143C37300
	inline void _0x36A2FD5E51462329( bool p0 ) { call::InvokeVoid( 0x36A2FD5E51462329, p0 ); } // call 0x143C372F0
	inline void APPLY_FORCE_TO_ENTITY_CENTER_OF_MASS( const Guid & p0, int p1, const Guid & p2, void * p3, bool p4, int p5, int p6 ) { call::InvokeVoid( 0xACCB24C8CE258313, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C37270
	inline void APPLY_FORCE_TO_ENTITY( const Guid & p0, int p1, const Guid & p2, const Guid & p3, int p4, int p5, int p6, int p7, int p8, int p9 ) { call::InvokeVoid( 0xCCC0F63B0EA170A2, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x143C36D50
	inline bool _0xB55A9FF9567B7181( int p0 ) { return call::Invoke<int>( 0xB55A9FF9567B7181, p0 ) != 0; } // call 0x143C36D40
	inline bool _0xD80E589A54AFD484( int p0 ) { return call::Invoke<int>( 0xD80E589A54AFD484, p0 ) != 0; } // call 0x143C36D30
	inline bool _0x1AD580815ED69C46( int p0 ) { return call::Invoke<int>( 0x1AD580815ED69C46, p0 ) != 0; } // call 0x143C36D20
	inline void _0x48A2E72C85A0662A( int p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x48A2E72C85A0662A, p0, p1, p2 ); } // call 0x140350170
	inline void _0x9260B80BE1CB2C3A( int p0, const Guid & p1 ) { call::InvokeVoid( 0x9260B80BE1CB2C3A, p0, p1 ); } // call 0x140350170
	inline void ATTACH_ENTITY_TO_ENTITY_PHYSICALLY( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x5E9BCB7E49D65BC3, p0, p1 ); } // call 0x145DAB340
	inline void ATTACH_ENTITY_TO_ENTITY( const Guid & p0, const Guid & p1, int p2, const Guid & p3, const Guid & p4, int p5, int p6, int p7, int p8, int p9 ) { call::InvokeVoid( 0x54F86920946442C7, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x143C36900
	inline bool BEGIN_CREATE_MISSION_CREATOR_PHOTO_PREVIEW() { return call::Invoke<int>( 0x9A94E2D4E005DF1F ) != 0; } // call 0x1413919B0
	inline bool BEGIN_TAKE_HIGH_QUALITY_PHOTO() { return call::Invoke<int>( 0x5FE4CB1E5EA4003F ) != 0; } // call 0x143C368F0
	inline void _0x33CEBBB25F6FBF3B( const Guid & p0, int p1 ) { call::InvokeVoid( 0x33CEBBB25F6FBF3B, p0, p1 ); } // call 0x143C368A0
	inline void _0x8E362010C40045F2( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x8E362010C40045F2, p0, p1, p2 ); } // call 0x143C36730
	inline void CASCADE_SHADOWS_ENABLE_FREEZER( bool p0 ) { call::InvokeVoid( 0x0BB4E5BDAF5B995F, p0 ); } // call 0x143C36720
	inline void _BLOCK_PICKUP_OBJECT_LIGHT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xEE61E22EAF3EBCD7, p0, p1 ); } // call 0x143C36680
	inline void _0x6794003CE830F2E7( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x6794003CE830F2E7, p0, p1, p2 ); } // call 0x143C364B0
	inline void _0x9F0DA767C013CCBF( int p0, const Guid & p1 ) { call::InvokeVoid( 0x9F0DA767C013CCBF, p0, p1 ); } // call 0x143C364A0
	inline bool _0xE53F76C4D9FAB147( const Guid & p0 ) { return call::Invoke<int>( 0xE53F76C4D9FAB147, p0 ) != 0; } // call 0x143C36470
	inline bool _0x350ECDB6FA14F4AE( const Guid & p0 ) { return call::Invoke<int>( 0x350ECDB6FA14F4AE, p0 ) != 0; } // call 0x143C36410
	inline void _0xB5E624F346D66A30( const Guid & p0 ) { call::InvokeVoid( 0xB5E624F346D66A30, p0 ); } // call 0x143C363C0
	inline void _0xAFEF6B9511D9DE3A( int p0 ) { call::InvokeVoid( 0xAFEF6B9511D9DE3A, p0 ); } // call 0x143C363B0
	inline void _0xD0D6F56EB6EA0DB8( int p0, int p1 ) { call::InvokeVoid( 0xD0D6F56EB6EA0DB8, p0, p1 ); } // call 0x143C363A0
	inline void _0x1EF22F2F686C14C4( const Guid & p0 ) { call::InvokeVoid( 0x1EF22F2F686C14C4, p0 ); } // call 0x143C36350
	inline void BLIP_SIREN( const Guid & p0 ) { call::InvokeVoid( 0x90AC4FB7C2836E4D, p0 ); } // call 0x143C36300
	inline void _0x71510E0E24F643D8( const Guid & p0, int p1 ) { call::InvokeVoid( 0x71510E0E24F643D8, p0, p1 ); } // call 0x143C362B0
	inline void _0x5F1BAD05D88F4B02( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5F1BAD05D88F4B02, p0, p1 ); } // call 0x143C36260
	inline void _0xD92FEE40335611E3( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD92FEE40335611E3, p0, p1 ); } // call 0x143C36210
	inline void _0x19438C0E76A3F5C0( const Guid & p0, int p1 ) { call::InvokeVoid( 0x19438C0E76A3F5C0, p0, p1 ); } // call 0x143C361C0
	inline void _0x31FE5F2E6D38E5A1( const Guid & p0 ) { call::InvokeVoid( 0x31FE5F2E6D38E5A1, p0 ); } // call 0x143C36180
	inline void CLEAR_ENTITY_LAST_DAMAGE_ENTITY( const Guid & p0 ) { call::InvokeVoid( 0xB23102F044E65382, p0 ); } // call 0x143C36110
	inline void _0x1220024A2C5E21A7( const Guid & p0 ) { call::InvokeVoid( 0x1220024A2C5E21A7, p0 ); } // call 0x143C360A0
	inline void _0xD2E370F78B14A944( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0xD2E370F78B14A944, p0, p1, p2 ); } // call 0x143C36030
	inline void _0x22F9E65651D3EEE8( int p0 ) { call::InvokeVoid( 0x22F9E65651D3EEE8, p0 ); } // call 0x143C36020
	inline void _0xC907A21587638C98( int p0 ) { call::InvokeVoid( 0xC907A21587638C98, p0 ); } // call 0x1459AE3B0
	inline void _0xA69A47FF7FACE4E7( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA69A47FF7FACE4E7, p0, p1 ); } // call 0x143C35FE0
	inline void _0x8AFBFE47C719B4D7( const Guid & p0 ) { call::InvokeVoid( 0x8AFBFE47C719B4D7, p0 ); } // call 0x143C35F90
	inline void _0x107BB423DDF436EA( int p0 ) { call::InvokeVoid( 0x107BB423DDF436EA, p0 ); } // call 0x143C35F80
	inline void _0xED8DCFCD7DCDCE0C( int p0, int p1 ) { call::InvokeVoid( 0xED8DCFCD7DCDCE0C, p0, p1 ); } // call 0x143C35F70
	inline void CLEAR_TIMECYCLE_MODIFIER() { call::InvokeVoid( 0x29CB6E04F1C0B50D ); } // call 0x143C35F40
	inline void _0xBAE671650F1973DD( int p0 ) { call::InvokeVoid( 0xBAE671650F1973DD, p0 ); } // call 0x143C35F30
	inline bool _0x80FBAA671CCD5F19( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x80FBAA671CCD5F19, p0, p1, p2 ) != 0; } // call 0x143C35F20
	inline void _0xCA35EE86ED344EC8( void * p0, int p1 ) { call::InvokeVoid( 0xCA35EE86ED344EC8, p0, p1 ); } // call 0x143C35F10
	inline void _0x468C4356AD8674E6( int p0, int p1 ) { call::InvokeVoid( 0x468C4356AD8674E6, p0, p1 ); } // call 0x143C35F00
	inline int _0xFE05D47DDFE3E5D4( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xFE05D47DDFE3E5D4, p0, p1 ); } // call 0x143C35CF0
	inline void _0x2BA2D5BE6349EA8C( int p0, bool p1 ) { call::InvokeVoid( 0x2BA2D5BE6349EA8C, p0, p1 ); } // call 0x143C35CE0
	inline int _0xD0487A38CFFAC0C9( const Guid & p0, const Guid & p1, float p2, float p3, int p4, float p5, float p6, float p7, int p8, const Guid & p9, float p10, float p11, float p12, float p13 ) { return call::Invoke<int>( 0xD0487A38CFFAC0C9, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13 ); } // call 0x143C35B10
	inline int _0x3EE3A8EDB00C611A( void * p0 ) { return call::Invoke<int>( 0x3EE3A8EDB00C611A, p0 ); } // call 0x143C35A80
	inline void CREATE_MODEL_HIDE_EXCLUDING_SCRIPT_OBJECTS( const Guid & p0, float p1, void * p2, bool p3 ) { call::InvokeVoid( 0x65554E822EC9F6F5, p0, p1, p2, p3 ); } // call 0x143C35A10
	inline void CREATE_MODEL_HIDE( const Guid & p0, float p1, void * p2, bool p3, int p4 ) { call::InvokeVoid( 0x04C3BBD9F967B74C, p0, p1, p2, p3, p4 ); } // call 0x143C35920
	inline void CREATE_MODEL_SWAP( const Guid & p0, float p1, void * p2, void * p3, int p4 ) { call::InvokeVoid( 0xDF490A53EF4DDE7C, p0, p1, p2, p3, p4 ); } // call 0x143C358A0
	inline int _CREATE_SHOCKING_EVENT( void * p0 ) { return call::Invoke<int>( 0xC465D7B835ECEA3C, p0 ); } // call 0x143C35620
	inline bool _0xA95AF82C238B2A71( int p0, int p1 ) { return call::Invoke<int>( 0xA95AF82C238B2A71, p0, p1 ) != 0; } // call 0x143C35610
	inline bool _CREATE_FOOTPATH_TRAIL( const Guid & p0, int p1, bool p2, float p3, float p4, int p5, float p6, float p7, float p8, float p9, int p10, int p11 ) { return call::Invoke<int>( 0xCDE1A593D6456087, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ) != 0; } // call 0x143C35520
	inline int CREATE_TRACKED_POINT() { return call::Invoke<int>( 0xA839634604BFA34C ); } // call 0x142085220
	inline void _0xEB6E2CA502645108( int p0 ) { call::InvokeVoid( 0xEB6E2CA502645108, p0 ); } // call 0x143C35510
	inline void _0xB349B42239365CDF( int p0 ) { call::InvokeVoid( 0xB349B42239365CDF, p0 ); } // call 0x143C35500
	inline void _DELETE_CARRIABLE( void * p0 ) { call::InvokeVoid( 0x50E65678F2F24D49, p0 ); } // call 0x143C35470
	inline void _0x18DF83E9A16B15F6( const Guid & p0 ) { call::InvokeVoid( 0x18DF83E9A16B15F6, p0 ); } // call 0x143C353D0
	inline void DELETE_ENTITY( void * p0 ) { call::InvokeVoid( 0x42E65B68B32C7387, p0 ); } // call 0x143C353C0
	inline void _0x08E7C6BC9F842D48( void * p0, float p1 ) { call::InvokeVoid( 0x08E7C6BC9F842D48, p0, p1 ); } // call 0x143C35330
	inline void _0xB1F9F3E4F917063E( void * p0 ) { call::InvokeVoid( 0xB1F9F3E4F917063E, p0 ); } // call 0x143C35320
	inline void _0xAC78197D136FD94B( int p0 ) { call::InvokeVoid( 0xAC78197D136FD94B, p0 ); } // call 0x143C35310
	inline bool _0x79A0E2D3F1CB9FAA( int p0, int p1 ) { return call::Invoke<int>( 0x79A0E2D3F1CB9FAA, p0, p1 ) != 0; } // call 0x143C35300
	inline void DESTROY_TRACKED_POINT( int p0 ) { call::InvokeVoid( 0xEF6070E3C85A66DD, p0 ); } // call 0x143C352C0
	inline void DETACH_ENTITY( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x4071352C9B321629, p0, p1, p2 ); } // call 0x143C351A0
	inline void _0xAC69B7B41EFE003A( bool p0 ) { call::InvokeVoid( 0xAC69B7B41EFE003A, p0 ); } // call 0x143C35160
	inline void SET_PARTICLE_FX_BLOOD_SCALE( bool p0 ) { call::InvokeVoid( 0x32745BC262D684F9, p0 ); } // call 0x143C35120
	inline void DISABLE_ENTITYMASK() { call::InvokeVoid( 0x5C23C2F2A366875D ); } // call 0x143C35110
	inline void _0xCC2F12410497F564( bool p0 ) { call::InvokeVoid( 0xCC2F12410497F564, p0 ); } // call 0x143C350E0
	inline void _DISABLE_FAR_ARTIFICIAL_LIGHTS( bool p0 ) { call::InvokeVoid( 0x953D811632D7B1D0, p0 ); } // call 0x143C350D0
	inline void _DISABLE_REGION_VFX( bool p0 ) { call::InvokeVoid( 0xC242E7CD0E84F211, p0 ); } // call 0x143C350A0
	inline void _0x9E6374B199417259( bool p0 ) { call::InvokeVoid( 0x9E6374B199417259, p0 ); } // call 0x145EFBD40
	inline void DISABLE_VEHICLE_DISTANTLIGHTS() { call::InvokeVoid( 0x2E0E737BE23808C2 ); } // inline
	inline bool DOES_ENTITY_BELONG_TO_THIS_SCRIPT( const Guid & p0 ) { return call::Invoke<int>( 0x341ECCCD9DD4E67F, p0 ) != 0; } // call 0x143C35030
	inline bool DOES_ENTITY_EXIST( const Guid & p0 ) { return call::Invoke<int>( 0xD1F0E9882BD42914, p0 ) != 0; } // call 0x140437490
	inline bool DOES_ENTITY_HAVE_DRAWABLE( const Guid & p0 ) { return call::Invoke<int>( 0x5650E9B5DFB780F2, p0 ) != 0; } // call 0x140350170
	inline bool DOES_ENTITY_HAVE_PHYSICS( const Guid & p0 ) { return call::Invoke<int>( 0x4D5F4AE35AED4C0E, p0 ) != 0; } // call 0x143C34FD0
	inline bool _0x65A35CABEDA0A9B5( int p0 ) { return call::Invoke<int>( 0x65A35CABEDA0A9B5, p0 ) != 0; } // call 0x142085200
	inline bool _0x2AD891B27C2BC0F0( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2AD891B27C2BC0F0, p0, p1 ) != 0; } // call 0x143C34F90
	inline bool _0x8E6BEA54E2E4BB72( const Guid & p0 ) { return call::Invoke<int>( 0x8E6BEA54E2E4BB72, p0 ) != 0; } // call 0x143C34F40
	inline bool _0xE93AD17DEBD1246F( int p0 ) { return call::Invoke<int>( 0xE93AD17DEBD1246F, p0 ) != 0; } // call 0x143C34F30
	inline bool DOES_PARTICLE_FX_LOOPED_EXIST( int p0 ) { return call::Invoke<int>( 0x9E1770D5622A500A, p0 ) != 0; } // call 0x143C34F20
	inline bool _0xAC2DB18EE255D205( int p0 ) { return call::Invoke<int>( 0xAC2DB18EE255D205, p0 ) != 0; } // call 0x143C34E50
	inline bool _0x918BC0E7BB2C0EA6( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x918BC0E7BB2C0EA6, p0, p1 ) != 0; } // call 0x143C34DE0
	inline bool _DOES_THREAD_OWN_THIS_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0xF272CA4D7752933E, p0 ) != 0; } // call 0x141400AE0
	inline int DOES_VEHICLE_HAVE_CREW_EMBLEM( const Guid & p0 ) { return call::Invoke<int>( 0x08659E40A09AAA6C, p0 ); } // call 0x143C29630, always 0
	inline void DRAW_BINK_MOVIE( int p0, float p1, float p2, float p3, float p4, float p5, int p6, int p7, int p8, int p9 ) { call::InvokeVoid( 0xC55C0C33D58CEC75, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x143C34CC0
	inline void DRAW_LIGHT_WITH_RANGE( const Guid & p0, int p1, int p2, int p3, float p4, float p5 ) { call::InvokeVoid( 0xF206D80B2D261FB3, p0, p1, p2, p3, p4, p5 ); } // call 0x143C34B80
	inline void _0x9F47B86CD5A28148( void * p0, int p1, float p2, float p3, float p4, float p5, float p6, int p7, int p8, int p9, int p10, float p11, float p12, float p13, float p14 ) { call::InvokeVoid( 0x9F47B86CD5A28148, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14 ); } // call 0x143C34A60
	inline void _0x7EA9CE4910A25596( void * p0, void * p1, float p2, float p3, float p4, float p5, float p6, int p7, int p8, int p9, int p10, int p11, float p12, float p13, float p14, float p15 ) { call::InvokeVoid( 0x7EA9CE4910A25596, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15 ); } // call 0x143C34910
	inline void _0x8D4DB9B0A2CE7065( void * p0, void * p1, float p2, float p3, float p4, float p5, float p6, int p7, int p8, int p9, int p10, float p11, float p12, float p13, float p14 ) { call::InvokeVoid( 0x8D4DB9B0A2CE7065, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14 ); } // call 0x143C345D0
	inline void ENABLE_ENTITYMASK() { call::InvokeVoid( 0x85AB03EB0552DC21 ); } // call 0x143C345C0
	inline void _0xAF4381759A6B481F( const Guid & p0 ) { call::InvokeVoid( 0xAF4381759A6B481F, p0 ); } // call 0x143C34550
	inline void ENABLE_MOVIE_SUBTITLES( bool p0 ) { call::InvokeVoid( 0xCBF612621AD6D7E4, p0 ); } // call 0x143C34540
	inline void ENABLE_PROCOBJ_CREATION() { call::InvokeVoid( 0xE7A3904D7ED3EA9C ); } // call 0x143C34530
	inline void END_PETROL_TRAIL_DECALS() { call::InvokeVoid( 0x6CC0C4A9F1ED9551 ); } // call 0x143C34520
	inline void _0xFBAD8EC050374802() { call::InvokeVoid( 0xFBAD8EC050374802 ); } // call 0x143C34520
	inline void _SET_ENTITY_VISIBLE( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x7CD027BC15860A21, p0, p1, p2 ); } // call 0x143C344D0
	inline int _0x8F48D5374B35B565( const Guid & p0 ) { return call::Invoke<int>( 0x8F48D5374B35B565, p0 ); } // call 0x143C34480
	inline bool _0x81BB2A5FADF18311( const Guid & p0 ) { return call::Invoke<int>( 0x81BB2A5FADF18311, p0 ) != 0; } // call 0x143C34190
	inline bool _0xDFBDBA6EC647BCFA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xDFBDBA6EC647BCFA, p0, p1 ) != 0; } // call 0x140350170
	inline bool _0x210599E39B0BDC4B( const Guid & p0, void * p1, void * p2, void * p3, int p4 ) { return call::Invoke<int>( 0x210599E39B0BDC4B, p0, p1, p2, p3, p4 ) != 0; } // call 0x145520000
	inline bool _0x700BCB9543335057( const Guid & p0, void * p1, void * p2, void * p3, void * p4, int p5 ) { return call::Invoke<int>( 0x700BCB9543335057, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143C32D00
	inline void _EVENT_FLUSH_ALL_EVENT_TRACKERS( const Guid & p0 ) { call::InvokeVoid( 0x391E1C575270DBDB, p0 ); } // call 0x143C32C90
	inline void _0x727BF12A5A3630B2( const Guid & p0 ) { call::InvokeVoid( 0x727BF12A5A3630B2, p0 ); } // call 0x143C32C50
	inline void _0xFF97598CE5A3A2CA( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFF97598CE5A3A2CA, p0, p1 ); } // call 0x143C32C10
	inline Guid _EVENT_GET_SOURCE_ENTITY_FROM_EVENT( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<Guid>( 0x315A427E7DD5FFE4, p0, p1, p2, p3 ); } // call 0x143C32B20
	inline int _EVENT_GET_TIME_SINCE_EVENT( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x916B012A395823AB, p0, p1, p2, p3 ); } // call 0x143C32AC0
	inline bool _0x220A0FCDC8825C4C( const Guid & p0, int p1, float p2, int p3 ) { return call::Invoke<int>( 0x220A0FCDC8825C4C, p0, p1, p2, p3 ) != 0; } // call 0x143C32A40
	inline void _0xC3552586DCA41B1C( const Guid & p0 ) { call::InvokeVoid( 0xC3552586DCA41B1C, p0 ); } // call 0x143C32A20
	inline void _0x29EE980A60D27C04( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x29EE980A60D27C04, p0, p1 ); } // call 0x143C32A00
	inline bool _0x5C9CF2457D368D8B( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x5C9CF2457D368D8B, p0, p1, p2 ) != 0; } // call 0x143C329F0
	inline Guid _FIND_ENTITY_LOOTING_PED( const Guid & p0 ) { return call::Invoke<Guid>( 0x3197B0F710D26128, p0 ); } // call 0x143C32970
	inline void FORCE_ENTITY_AI_AND_ANIMATION_UPDATE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xC2B0E577B36169B8, p0, p1 ); } // call 0x143C32890
	inline void FORCE_EXPOSURE_READBACK( int p0 ) { call::InvokeVoid( 0x03A0BBFA38903B3D, p0 ); } // call 0x143C32880
	inline void _0xBE5376C2EC43A6CC( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xBE5376C2EC43A6CC, p0, p1 ); } // call 0x143C32810
	inline void FREE_MEMORY_FOR_HIGH_QUALITY_PHOTO() { call::InvokeVoid( 0xC690FFD52BAAB827 ); } // call 0x143C32800
	inline void _0x2FF1B85A20BAE9E1( int p0 ) { call::InvokeVoid( 0x2FF1B85A20BAE9E1, p0 ); } // call 0x143C327F0
	inline void FREEZE_ENTITY_POSITION( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x294E68AB82610485, p0, p1 ); } // call 0x143C32630
	inline void GET_ACTUAL_SCREEN_RESOLUTION( void * p0, void * p1 ) { call::InvokeVoid( 0xB7AE79EB148BBA50, p0, p1 ); } // call 0x145EFBD20
	inline void * _0x2FAA28C16C830F1C( const Guid & p0 ) { return call::Invoke<void *>( 0x2FAA28C16C830F1C, p0 ); } // call 0x145DAB260
	inline void * _0x19ABD85B91CEBB7D( int p0, void * p1, int p2, void * p3 ) { return call::Invoke<void *>( 0x19ABD85B91CEBB7D, p0, p1, p2, p3 ); } // call 0x143C32140
	inline Guid _0x01A9E2B2E1441547( int p0 ) { return call::Invoke<Guid>( 0x01A9E2B2E1441547, p0 ); } // call 0x143C32100
	inline void * _0x14530F74F9DD2614() { return call::Invoke<void *>( 0x14530F74F9DD2614 ); } // call 0x143C318D0
	inline bool _0x80A59E1951907606( const Guid & p0 ) { return call::Invoke<int>( 0x80A59E1951907606, p0 ) != 0; } // call 0x141533080
	inline void _0xFB43FED3F2BB8213( void * p0 ) { call::InvokeVoid( 0xFB43FED3F2BB8213, p0 ); } // call 0x143C31860
	inline int _0x0435B9DE747F9CE2( int p0 ) { return call::Invoke<int>( 0x0435B9DE747F9CE2, p0 ); } // call 0x140DC57C0
	inline int _0xB996FBF1B9CC5802( int p0 ) { return call::Invoke<int>( 0xB996FBF1B9CC5802, p0 ); } // call 0x143C31850
	inline float _0xCACA84DF879BF2D4( int p0 ) { return call::Invoke<float>( 0xCACA84DF879BF2D4, p0 ); } // call 0x143C31830
	inline int _0xB40DF5812D83D419( const Guid & p0 ) { return call::Invoke<int>( 0xB40DF5812D83D419, p0 ); } // call 0x1420851C0
	inline void * _0x69BBC28AFCC0AD86( const Guid & p0, int p1, int p2 ) { return call::Invoke<void *>( 0x69BBC28AFCC0AD86, p0, p1, p2 ); } // call 0x143C31670
	inline int GET_CARRIABLE_ENTITY_STATE( const Guid & p0 ) { return call::Invoke<int>( 0x3C9102249E6EBDF6, p0 ); } // call 0x143C31630
	inline bool _0x480B3D4C08C4EA8E( int p0, void * p1 ) { return call::Invoke<int>( 0x480B3D4C08C4EA8E, p0, p1 ) != 0; } // call 0x143C31620
	inline bool GET_CLOSEST_FIRE_POS( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x80BB7D9E49B9049A, p0, p1 ) != 0; } // call 0x143C315E0
	inline float _GET_COLLISION_INTENSITY( const Guid & p0 ) { return call::Invoke<float>( 0x9DDC7D7B92A7E980, p0 ); } // call 0x143C31580
	inline Guid GET_COLLISION_NORMAL_OF_LAST_HIT_FOR_ENTITY( const Guid & p0 ) { return call::Invoke<Guid>( 0xC4BEC4FE44FB40C6, p0 ); } // call 0x143C314B0
	inline Guid _0x204BCBA2DC0FB235( int p0, int p1 ) { return call::Invoke<Guid>( 0x204BCBA2DC0FB235, p0, p1 ); } // call 0x143C31440
	inline int _0x8FEF5D9811B475D3( int p0 ) { return call::Invoke<int>( 0x8FEF5D9811B475D3, p0 ); } // call 0x143C31430
	inline void _0x90AF79FF69428A0E( void * p0 ) { call::InvokeVoid( 0x90AF79FF69428A0E, p0 ); } // call 0x143C31410
	inline void _0xA35DCD7409FEFE79( void * p0 ) { call::InvokeVoid( 0xA35DCD7409FEFE79, p0 ); } // call 0x143C313E0
	inline Guid _0xA411D12C1B516328() { return call::Invoke<Guid>( 0xA411D12C1B516328 ); } // call 0x143C313A0
	inline void _0x22844464E328C28F( void * p0 ) { call::InvokeVoid( 0x22844464E328C28F, p0 ); } // call 0x145EFBD10
	inline int _GET_CURRENT_NUMBER_OF_LOCAL_PHOTOS() { return call::Invoke<int>( 0x84E2FFF3873A9475 ); } // call 0x143C31380
	inline int GET_COMMERCE_ITEM_NUM_CATS( int p0 ) { return call::Invoke<int>( 0x3AD0964A4EA29E71, p0 ); } // call 0x143C31370
	inline int _0x5A1D052797B8F304( int p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0x5A1D052797B8F304, p0, p1, p2 ); } // call 0x143C31340
	inline int _0x4382DFD9B5266CA6( const Guid & p0, int p1, float p2 ) { return call::Invoke<int>( 0x4382DFD9B5266CA6, p0, p1, p2 ); } // call 0x143C312C0
	inline int _GET_OPTIMAL_CARRY_CONFIG( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x1B73B694CB0FF758, p0, p1 ); } // call 0x143C31250
	inline int _0x97A994169AF43049() { return call::Invoke<int>( 0x97A994169AF43049 ); } // call 0x143C31240
	inline int GET_DEFAULT_SCRIPT_RENDERTARGET_RENDER_ID() { return call::Invoke<int>( 0x92C93F43E72CA7D7 ); } // inline, always 0
	inline int GET_DISCOVERABLE_NAME_HASH_AND_TYPE_FOR_ENTITY( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xC4007492FEC69C85, p0, p1 ); } // call 0x143C311C0
	inline int _GET_CONSTRUCTED_DISCOVERED_CHARACTER_NAME( void * p0, int p1, int p2 ) { return call::Invoke<int>( 0xDC3E99DC717BEE65, p0, p1, p2 ); } // call 0x143C31170
	inline int _0xDA2DD28D9463378A( void * p0 ) { return call::Invoke<int>( 0xDA2DD28D9463378A, p0 ); } // call 0x1416D1E40
	inline int _GET_ENTITIES_NEAR_POINT( const Guid & p0, float p1, int p2, int p3 ) { return call::Invoke<int>( 0xF9ACE1E1A64A83B4, p0, p1, p2, p3 ); } // call 0x141331700
	inline int _0x9EB040991466AE6B( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x9EB040991466AE6B, p0, p1, p2 ); } // call 0x145BA7A20
	inline int _GET_ENTITIES_IN_VOLUME( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xD0BFF476779E8E5E, p0, p1, p2 ); } // call 0x145B816E0
	inline int GET_ENTITY_ALPHA( const Guid & p0 ) { return call::Invoke<int>( 0xB050D415E44AFE9D, p0 ); } // call 0x143C31120
	inline float GET_ENTITY_ANIM_CURRENT_TIME( const Guid & p0, int p1, int p2 ) { return call::Invoke<float>( 0x61D7758C9D8ADFC7, p0, p1, p2 ); } // call 0x143C31080
	inline Guid _0x198C46E39DEC3567( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x198C46E39DEC3567, p0, p1 ); } // call 0x143C30F40
	inline Guid _0xECDA45FE2912BC38( const Guid & p0 ) { return call::Invoke<Guid>( 0xECDA45FE2912BC38, p0 ); } // call 0x143C30E20
	inline Guid _0x562E4C2A72A20A2F( const Guid & p0 ) { return call::Invoke<Guid>( 0x562E4C2A72A20A2F, p0 ); } // call 0x143C30D00
	inline int _0x191D55E268D66BAE( const Guid & p0 ) { return call::Invoke<int>( 0x191D55E268D66BAE, p0 ); } // call 0x140350170
	inline Guid GET_ENTITY_ATTACHED_TO( const Guid & p0 ) { return call::Invoke<Guid>( 0x75A99B7EA928EC77, p0 ); } // call 0x143C30C60
	inline int GET_ENTITY_BONE_INDEX_BY_NAME( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x3893EDB145357016, p0, p1 ); } // call 0x143C30BA0
	inline bool GET_ENTITY_CAN_BE_DAMAGED( const Guid & p0 ) { return call::Invoke<int>( 0x0D0FFA028A20618C, p0 ) != 0; } // call 0x143C30B50
	inline bool _GET_ENTITY_CARRYING_FLAG( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x87A9219D7F7F889B, p0, p1 ) != 0; } // call 0x143C30AC0
	inline bool _0xB3F771DE11164B26( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xB3F771DE11164B26, p0, p1, p2 ) != 0; } // call 0x142085090
	inline bool GET_ENTITY_COLLISION_DISABLED( const Guid & p0 ) { return call::Invoke<int>( 0xF0BA562555D0522C, p0 ) != 0; } // call 0x142085050
	inline float _0xD13F5B71C9A1B7B0( const Guid & p0, const Guid & p1 ) { return call::Invoke<float>( 0xD13F5B71C9A1B7B0, p0, p1 ); } // call 0x143C30A30
	inline int _0x5DC1ECAACB63CB15( const Guid & p0 ) { return call::Invoke<int>( 0x5DC1ECAACB63CB15, p0 ); } // call 0x142085000
	inline Vec3 GET_ENTITY_FORWARD_VECTOR( const Guid & p0 ) { return call::Invoke<Vec3>( 0xA44F6468DBED263F, p0 ); } // call 0x145DAB210
	inline int GET_ENTITY_HEALTH( const Guid & p0 ) { return call::Invoke<int>( 0x158C3F087DC97878, p0 ); } // call 0x145DAB190
	inline float GET_ENTITY_HEIGHT_ABOVE_GROUND( const Guid & p0, bool p1 ) { return call::Invoke<float>( 0x5F709C16F2C4A451, p0, p1 ); } // call 0x142084E30
	inline float GET_ENTITY_HEIGHT( const Guid & p0, const Guid & p1, bool p2, bool p3 ) { return call::Invoke<float>( 0xBB8B4C8AD6921437, p0, p1, p2, p3 ); } // call 0x143C300A0
	inline Guid _0x32B9C4778D77BFAA( const Guid & p0 ) { return call::Invoke<Guid>( 0x32B9C4778D77BFAA, p0 ); } // call 0x143C2FFD0
	inline bool _0xBA0B3E22173F9FD0( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xBA0B3E22173F9FD0, p0, p1 ) != 0; } // call 0x142084DC0
	inline bool _0x84E5854E21FEB0E7( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x84E5854E21FEB0E7, p0, p1 ) != 0; } // call 0x143C2FF70
	inline bool _0x06E02A93249AE9DD( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x06E02A93249AE9DD, p0, p1 ) != 0; } // call 0x142084D30
	inline int _0x2DAD857725B788D7( const Guid & p0 ) { return call::Invoke<int>( 0x2DAD857725B788D7, p0 ); } // call 0x143C2FF20
	inline void _0x5BEB396E809C3855( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x5BEB396E809C3855, p0, p1, p2 ); } // call 0x143C2FEC0
	inline int GET_ENTITY_LOD_DIST( const Guid & p0 ) { return call::Invoke<int>( 0xD56B797C20DBF2F3, p0 ); } // call 0x143C2FE80
	inline float _0xA558E927B96DD88C( const Guid & p0 ) { return call::Invoke<float>( 0xA558E927B96DD88C, p0 ); } // call 0x143C2FE30
	inline void * GET_ENTITY_MODEL( const Guid & p0 ) { return call::Invoke<void *>( 0x6DEF2C9A2589560C, p0 ); } // call 0x140C51630
	inline Guid _0xE956E86716429496( const Guid & p0 ) { return call::Invoke<Guid>( 0xE956E86716429496, p0 ); } // call 0x143C2FD80
	inline bool _0x2C729AAE36200A80( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x2C729AAE36200A80, p0, p1 ) != 0; } // call 0x142084BB0
	inline int GET_ENTITY_POPULATION_TYPE( const Guid & p0 ) { return call::Invoke<int>( 0x492847A4521D779D, p0 ); } // call 0x143C2FD10
	inline int GET_ENTITY_PROOFS( const Guid & p0 ) { return call::Invoke<int>( 0x05EF7715930F2528, p0 ); } // call 0x143C2FCA0
	inline void GET_ENTITY_QUATERNION( const Guid & p0, void * p1, void * p2, void * p3, void * p4 ) { call::InvokeVoid( 0x2EDAE1E0ED4ED0A7, p0, p1, p2, p3, p4 ); } // call 0x143C2FAE0
	inline Vec3 _GET_ENTITY_FORWARD_VECTOR_YX( const Guid & p0 ) { return call::Invoke<Vec3>( 0x7704EFEB6CA5CF55, p0 ); } // call 0x145DAB110
	inline Vec3 GET_ENTITY_ROTATION_VELOCITY( const Guid & p0 ) { return call::Invoke<Vec3>( 0x9749C5EA51F1FB46, p0 ); } // call 0x143C2FA50
	inline Vec3 GET_ENTITY_ROTATION( const Guid & p0, int p1 ) { return call::Invoke<Vec3>( 0x3CD34B701F635079, p0, p1 ); } // call 0x141B4F080
	inline int GET_ENTITY_SCRIPT( const Guid & p0 ) { return call::Invoke<int>( 0x5B4D4934A2E49B9E, p0 ); } // call 0x143C2F9E0
	inline Vec3 GET_ENTITY_SPEED_VECTOR( const Guid & p0, bool p1 ) { return call::Invoke<Vec3>( 0x95BE623A0D24F67E, p0, p1 ); } // call 0x142084AF0
	inline float GET_ENTITY_SUBMERGED_LEVEL( const Guid & p0 ) { return call::Invoke<float>( 0xC02617CEB5883C08, p0 ); } // call 0x1420849C0
	inline int GET_ENTITY_TYPE( const Guid & p0 ) { return call::Invoke<int>( 0x5B994B1F68096953, p0 ); } // call 0x145DAB0D0
	inline float GET_ENTITY_UPRIGHT_VALUE( const Guid & p0 ) { return call::Invoke<float>( 0xAE9F3C41A9C67419, p0 ); } // call 0x142084980
	inline Vec3 GET_ENTITY_VELOCITY( const Guid & p0, int p1 ) { return call::Invoke<Vec3>( 0x27306B56B7FA2D4E, p0, p1 ); } // call 0x140A9D5A0
	inline void _GET_ENTITY_WORLD_POSITION_OF_DIMENSIONS( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0xE85EAEBA0C025659, p0, p1, p2 ); } // call 0x145DAAF30
	inline int _0x29D25E8CEB64B77F( int p0 ) { return call::Invoke<int>( 0x29D25E8CEB64B77F, p0 ); } // call 0x143C2F9D0
	inline bool _0x6FE0A6811EB17395( int p0 ) { return call::Invoke<int>( 0x6FE0A6811EB17395, p0 ) != 0; } // call 0x143C2F9C0
	inline int _0x9DE59DC1E06795F6( int p0 ) { return call::Invoke<int>( 0x9DE59DC1E06795F6, p0 ); } // call 0x143C2F9B0
	inline int _0x1DF6322485C715F2( const Guid & p0, int p1, const Guid & p2, bool p3 ) { return call::Invoke<int>( 0x1DF6322485C715F2, p0, p1, p2, p3 ); } // call 0x14155A430
	inline Guid _GET_GALLERY_APP_LABEL_HASH( int p0, bool p1 ) { return call::Invoke<Guid>( 0x0DD94444C5DCA0B1, p0, p1 ); } // call 0x143C2F960
	inline void _0x3DD1902544B361DE( void * p0 ) { call::InvokeVoid( 0x3DD1902544B361DE, p0 ); } // call 0x145C07EF0
	inline void * _0x8328220B8FBD3BF3() { return call::Invoke<void *>( 0x8328220B8FBD3BF3 ); } // call 0x143C2F6D0
	inline bool _0xD792AE61AEF08048( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xD792AE61AEF08048, p0, p1 ) != 0; } // call 0x143C2F660
	inline void _0x3CE405F3E671A847( void * p0 ) { call::InvokeVoid( 0x3CE405F3E671A847, p0 ); } // call 0x143C2F640
	inline int _0x3585EE0796705488( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x3585EE0796705488, p0, p1 ); } // call 0x143C2F5C0
	inline bool _0x29903C7A0C637A32( const Guid & p0, int p1, void * p2, void * p3, void * p4 ) { return call::Invoke<int>( 0x29903C7A0C637A32, p0, p1, p2, p3, p4 ) != 0; } // call 0x143C2F2D0
	inline bool _0x90764633157666D2( const Guid & p0, int p1, void * p2, void * p3, int p4 ) { return call::Invoke<int>( 0x90764633157666D2, p0, p1, p2, p3, p4 ) != 0; } // call 0x143C2ECE0
	inline bool GET_IS_ANIMAL( const Guid & p0 ) { return call::Invoke<int>( 0x0BAB99D665EFF0E3, p0 ) != 0; } // call 0x142084930
	inline bool _GET_IS_BIRD( const Guid & p0 ) { return call::Invoke<int>( 0x9ED3B6563CB95AB9, p0 ) != 0; } // call 0x143C2EC80
	inline bool _0x7F09F2655807E344( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x7F09F2655807E344, p0, p1 ) != 0; } // call 0x143C2EC20
	inline bool _0xDBA0C219686F9FE8( const Guid & p0 ) { return call::Invoke<int>( 0xDBA0C219686F9FE8, p0 ) != 0; } // call 0x1420848F0
	inline bool _0xC422CF44DBFC497F( const Guid & p0 ) { return call::Invoke<int>( 0xC422CF44DBFC497F, p0 ) != 0; } // call 0x145DAAEF0
	inline bool _0x386EFFA38B75F0DE( const Guid & p0 ) { return call::Invoke<int>( 0x386EFFA38B75F0DE, p0 ) != 0; } // call 0x14588A730
	inline bool _0x78CFC908AAEA8DE0( const Guid & p0 ) { return call::Invoke<int>( 0x78CFC908AAEA8DE0, p0 ) != 0; } // call 0x145DAAE90
	inline bool _0xCE42637BF7010096( const Guid & p0 ) { return call::Invoke<int>( 0xCE42637BF7010096, p0 ) != 0; } // call 0x145DAAE30
	inline bool _0x57979A4864FDF531( const Guid & p0 ) { return call::Invoke<int>( 0x57979A4864FDF531, p0 ) != 0; } // call 0x145DAADF0
	inline bool _0x9F5C8751A026B099( const Guid & p0 ) { return call::Invoke<int>( 0x9F5C8751A026B099, p0 ) != 0; } // call 0x145887A90
	inline float _0x0B9CD4714F596CF2( const Guid & p0, const Guid & p1, void * p2 ) { return call::Invoke<float>( 0x0B9CD4714F596CF2, p0, p1, p2 ); } // call 0x14185A9E0
	inline int _0xC15ACC90F5FD6D94( int p0 ) { return call::Invoke<int>( 0xC15ACC90F5FD6D94, p0 ); } // call 0x143C2EC10
	inline void _0xC6DE7361B22171E9( void * p0 ) { call::InvokeVoid( 0xC6DE7361B22171E9, p0 ); } // call 0x143C2EBA0
	inline Guid _0x7F9A6E15A1DEBEED( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x7F9A6E15A1DEBEED, p0, p1 ); } // call 0x143C2EAA0
	inline Guid _0xE3EDB5DDBDE4CB12( const Guid & p0, int p1, bool p2, int p3 ) { return call::Invoke<Guid>( 0xE3EDB5DDBDE4CB12, p0, p1, p2, p3 ); } // call 0x143C2E8C0
	inline void _0x249A764B1F4692DB( int p0, void * p1, void * p2, void * p3, int p4 ) { call::InvokeVoid( 0x249A764B1F4692DB, p0, p1, p2, p3, p4 ); } // call 0x143C2E7E0
	inline Guid _0x8F9A393434BD93EF( const Guid & p0 ) { return call::Invoke<Guid>( 0x8F9A393434BD93EF, p0 ); } // call 0x143C2E740
	inline Guid _0x42941DA5FAB0C91A( int p0 ) { return call::Invoke<Guid>( 0x42941DA5FAB0C91A, p0 ); } // call 0x143C2E700
	inline int _0x3BFBC0CDD9318DB2( const Guid & p0 ) { return call::Invoke<int>( 0x3BFBC0CDD9318DB2, p0 ); } // call 0x143C2E6A0
	inline bool _0x6A19993CF58EAD74( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6A19993CF58EAD74, p0, p1, p2 ) != 0; } // call 0x143C2E690
	inline bool _0x58257ED08C62A66A( int p0 ) { return call::Invoke<int>( 0x58257ED08C62A66A, p0 ) != 0; } // call 0x143C2E680
	inline int _0xF264E6DA6193AEFB( int p0, int p1, int p2, int p3, void * p4, void * p5 ) { return call::Invoke<int>( 0xF264E6DA6193AEFB, p0, p1, p2, p3, p4, p5 ); } // call 0x141DB0860
	inline int GET_MATCHING_ENTITIES( int p0, int p1, int p2, int p3, void * p4, void * p5 ) { return call::Invoke<int>( 0xD6BD37C27B33065E, p0, p1, p2, p3, p4, p5 ); } // call 0x145B81710
	inline int _0x199A58B6202B1C44() { return call::Invoke<int>( 0x199A58B6202B1C44 ); } // inline, always 32
	inline bool _0x05F23D92E3E4FE8D( int p0, void * p1 ) { return call::Invoke<int>( 0x05F23D92E3E4FE8D, p0, p1 ) != 0; } // call 0x143C2E640
	inline bool _0x2B2BAEAC460E8369( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x2B2BAEAC460E8369, p0, p1 ) != 0; } // call 0x143C2E5E0
	inline int _0xE692F121AA0A2CCA( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xE692F121AA0A2CCA, p0, p1, p2 ); } // call 0x143C2E2C0
	inline int _0x3A0AF4C29C855645( int p0 ) { return call::Invoke<int>( 0x3A0AF4C29C855645, p0 ); } // call 0x143C2E2B0
	inline int _0x0A39FD3BB0CC7794( const Guid & p0 ) { return call::Invoke<int>( 0x0A39FD3BB0CC7794, p0 ); } // call 0x143C2E270
	inline int GET_NUMBER_OF_FIRES_IN_RANGE( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x0519E1F7069E8439, p0, p1 ); } // call 0x143C2E250
	inline Vec3 GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS( const Guid & p0, const Vec3 & p1 ) { return call::Invoke<Vec3>( 0xD3651963B68394E5, p0, p1 ); } // call 0x145B8F700
	inline void * _0x144D456E691F7AD6( void * p0 ) { return call::Invoke<void *>( 0x144D456E691F7AD6, p0 ); } // call 0x143C2E220
	inline Guid _0x1717D2008BA47666( const Guid & p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x1717D2008BA47666, p0, p1, p2 ); } // call 0x140350170
	inline Guid _0x2DAFA3BA20273F5A( const Guid & p0 ) { return call::Invoke<Guid>( 0x2DAFA3BA20273F5A, p0 ); } // call 0x140350170
	inline Guid _0x277BE279758C4C86( const Guid & p0 ) { return call::Invoke<Guid>( 0x277BE279758C4C86, p0 ); } // call 0x143C2E150
	inline Guid _0x263380AB316081AC( int p0 ) { return call::Invoke<Guid>( 0x263380AB316081AC, p0 ); } // call 0x143C2E070
	inline int _0x3DF2532E5ACD9A72() { return call::Invoke<int>( 0x3DF2532E5ACD9A72 ); } // inline, always 255
	inline Guid _GET_PINNED_MAP_ENTITY( int p0 ) { return call::Invoke<Guid>( 0x447C2625B8CA1D5B, p0 ); } // call 0x143C2DFC0
	inline bool _0xD60E129B40A3CD50( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xD60E129B40A3CD50, p0, p1, p2 ) != 0; } // call 0x143C2DF10
	inline int _0x5A9D873E78161EBA( int p0 ) { return call::Invoke<int>( 0x5A9D873E78161EBA, p0 ); } // call 0x143C2DEC0
	inline int _0xF775795FF626DC2A( int p0, void * p1 ) { return call::Invoke<int>( 0xF775795FF626DC2A, p0, p1 ); } // call 0x143C2DEB0, always 1
	inline int _0x5CF9E36084F43F80( int p0 ) { return call::Invoke<int>( 0x5CF9E36084F43F80, p0 ); } // call 0x143C2DEA0
	inline bool _0xA6B3CD9B125884DC( int p0 ) { return call::Invoke<int>( 0xA6B3CD9B125884DC, p0 ) != 0; } // call 0x143C2DE40
	inline int _0x0966BC4A9F574FC6( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x0966BC4A9F574FC6, p0, p1 ); } // call 0x140350170
	inline int _0xC65CB2F2359E5F03( int p0, int p1 ) { return call::Invoke<int>( 0xC65CB2F2359E5F03, p0, p1 ); } // call 0x143C2DDF0
	inline int _0x667EB624B4425D48( void * p0, int p1 ) { return call::Invoke<int>( 0x667EB624B4425D48, p0, p1 ); } // call 0x143C2DDE0
	inline int _0xBB2B5BD41887D70D( void * p0 ) { return call::Invoke<int>( 0xBB2B5BD41887D70D, p0 ); } // call 0x14171F5B0
	inline int _0x8B8AE2175CD2651A( int p0 ) { return call::Invoke<int>( 0x8B8AE2175CD2651A, p0 ); } // call 0x143C2DDD0
	inline float _0x8831E3130CC3E2F3( int p0 ) { return call::Invoke<float>( 0x8831E3130CC3E2F3, p0 ); } // call 0x143C2DD80
	inline float _GET_ASPECT_RATIO() { return call::Invoke<float>( 0xF9F0FE6C20641BA6 ); } // call 0x143C2DD60
	inline bool GET_SCREEN_COORD_FROM_WORLD_COORD( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x3374F13934AF2850, p0, p1, p2 ) != 0; } // call 0x143C2DD40
	inline bool _0x57CF6D095691C719( void * p0 ) { return call::Invoke<int>( 0x57CF6D095691C719, p0 ) != 0; } // call 0x145BF5930
	inline int _0xA465BA109B2A16B7( int p0, int p1 ) { return call::Invoke<int>( 0xA465BA109B2A16B7, p0, p1 ); } // call 0x143C2DD10
	inline float _0xA1522E40CA1C2973() { return call::Invoke<float>( 0xA1522E40CA1C2973 ); } // call 0x143C2DD00
	inline int GET_SCREEN_RESOLUTION( void * p0 ) { return call::Invoke<int>( 0x8F3A432BAA08CFCE, p0 ); } // call 0x145EFBCF0, always 1
	inline bool _0x6D8EA72D59D06D57( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6D8EA72D59D06D57, p0, p1, p2 ) != 0; } // call 0x143C2DCF0
	inline int GET_STATUS_OF_SAVE_HIGH_QUALITY_PHOTO() { return call::Invoke<int>( 0x8BF6DC7C2999C13C ); } // call 0x143C2DCE0
	inline int GET_STATUS_OF_SORTED_LIST_OPERATION() { return call::Invoke<int>( 0x8BF742F34D776B32 ); } // call 0x143C2DCD0
	inline int GET_STATUS_OF_TAKE_HIGH_QUALITY_PHOTO() { return call::Invoke<int>( 0xC334E8DAB5C258B3 ); } // call 0x143C2DCC0
	inline float _0x60C3ABAF41CD75E1() { return call::Invoke<float>( 0x60C3ABAF41CD75E1 ); } // call 0x143C2DCB0
	inline float GET_TV_VOLUME() { return call::Invoke<float>( 0xCEA3CA9CBC0E6009 ); } // call 0x143C2DCA0
	inline Guid _0xEA6B439C08E995B1( int p0 ) { return call::Invoke<Guid>( 0xEA6B439C08E995B1, p0 ); } // call 0x143C2DC60
	inline int GET_TIMECYCLE_MODIFIER_INDEX() { return call::Invoke<int>( 0x6C1D4C2C58FAC6BD ); } // call 0x143C2DC50
	inline int _0xE7175C2A1C48FDFE( int p0, int p1 ) { return call::Invoke<int>( 0xE7175C2A1C48FDFE, p0, p1 ); } // call 0x143C2DC40
	inline Guid _0xAC82BA573EF4F584( int p0 ) { return call::Invoke<Guid>( 0xAC82BA573EF4F584, p0 ); } // call 0x143C2DC00
	inline int _0xA41BBA6BCF0EC57E( int p0 ) { return call::Invoke<int>( 0xA41BBA6BCF0EC57E, p0 ); } // call 0x143C2DBF0
	inline int _0xC271766EB1B0A56E() { return call::Invoke<int>( 0xC271766EB1B0A56E ); } // call 0x143C2DBD0
	inline bool GET_USINGNIGHTVISION() { return call::Invoke<int>( 0x52ABE06D336CE110 ) != 0; } // call 0x143C2DBC0
	inline bool GET_USINGSEETHROUGH() { return call::Invoke<int>( 0x0B15CA92A2856813 ) != 0; } // call 0x143C2DBB0
	inline int _0x8DF6C5F2C685DE34( int p0 ) { return call::Invoke<int>( 0x8DF6C5F2C685DE34, p0 ); } // call 0x143C2DB60
	inline int _0x1D8CEC47A52B0F48( int p0 ) { return call::Invoke<int>( 0x1D8CEC47A52B0F48, p0 ); } // call 0x143C2DB50
	inline Vec3 GET_WORLD_POSITION_OF_ENTITY_BONE( const Guid & p0, int p1 ) { return call::Invoke<Vec3>( 0xCB97E35A7D305AF1, p0, p1 ); } // call 0x145DAAD60
	inline Guid _GET_HEADING_OF_ENTITY_BONE( const Guid & p0, int p1, bool p2, int p3 ) { return call::Invoke<Guid>( 0x8D09B8C0C54C5889, p0, p1, p2, p3 ); } // call 0x143C2D9C0
	inline bool HAS_ANIM_EVENT_FIRED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xBFA0B5F8A7AE33B7, p0, p1 ) != 0; } // call 0x140350170
	inline bool HAS_COLLISION_LOADED_AROUND_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0xAD4630A3414E9FF6, p0 ) != 0; } // call 0x142084750
	inline bool HAS_COLLISION_LOADED_AROUND_POSITION( const Guid & p0 ) { return call::Invoke<int>( 0xEC63BA54940423B9, p0 ) != 0; } // call 0x143C2D940
	inline bool _0x5D24D958058FF276( const Guid & p0 ) { return call::Invoke<int>( 0x5D24D958058FF276, p0 ) != 0; } // call 0x143C2D8F0
	inline bool HAS_ENTITY_BEEN_DAMAGED_BY_ANY_OBJECT( const Guid & p0 ) { return call::Invoke<int>( 0x7F32DC598C4489C7, p0 ) != 0; } // call 0x143C2D890
	inline bool _0x7907CD4D8D69CD89( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x7907CD4D8D69CD89, p0, p1, p2 ) != 0; } // call 0x143C2D830
	inline bool HAS_ENTITY_BEEN_DAMAGED_BY_ANY_PED( const Guid & p0 ) { return call::Invoke<int>( 0xD2AD278166CB163B, p0 ) != 0; } // call 0x143C2D7D0
	inline bool HAS_ENTITY_BEEN_DAMAGED_BY_ANY_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0x219A3BDC96A283D9, p0 ) != 0; } // call 0x143C2D780
	inline bool _0x887F389DDD2CD743( const Guid & p0, const Guid & p1, int p2, int p3, int p4, int p5 ) { return call::Invoke<int>( 0x887F389DDD2CD743, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143C2D5B0
	inline bool HAS_ENTITY_BEEN_DAMAGED_BY_ENTITY( const Guid & p0, const Guid & p1, bool p2, bool p3 ) { return call::Invoke<int>( 0xEEBC537984918413, p0, p1, p2, p3 ) != 0; } // call 0x1420844C0
	inline bool HAS_ENTITY_CLEAR_LOS_TO_COORD( const Guid & p0, const Vec3 & p1, int p2, int p3 ) { return call::Invoke<int>( 0x394591B3F36240B7, p0, p1, p2, p3 ) != 0; } // call 0x140350170
	inline bool HAS_ENTITY_CLEAR_LOS_TO_ENTITY( const Guid & p0, const Guid & p1, int p2, int p3 ) { return call::Invoke<int>( 0xD2DC5E5303200848, p0, p1, p2, p3 ) != 0; } // call 0x140350170
	inline bool HAS_ENTITY_COLLIDED_WITH_ANYTHING( const Guid & p0 ) { return call::Invoke<int>( 0x38B06F0020E78AE1, p0 ) != 0; } // call 0x142084460
	inline bool _0x723168B594433AC4( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x723168B594433AC4, p0, p1, p2 ) != 0; } // call 0x145DAACE0
	inline bool _0x2E3C18BC20C353DB( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2E3C18BC20C353DB, p0, p1 ) != 0; } // call 0x143C2D490
	inline bool _0xA62271C0366ECBA9( int p0 ) { return call::Invoke<int>( 0xA62271C0366ECBA9, p0 ) != 0; } // call 0x143C2D440
	inline bool _0x93B20676CEE6B075( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x93B20676CEE6B075, p0, p1 ) != 0; } // call 0x1418E0000
	inline void _0x899A7A8AEDA43CE7( void * p0 ) { call::InvokeVoid( 0x899A7A8AEDA43CE7, p0 ); } // call 0x143C2D290
	inline void _0x516368F76EA0F2D6( void * p0 ) { call::InvokeVoid( 0x516368F76EA0F2D6, p0 ); } // call 0x143C2CDA0
	inline bool _ANIMPOSTFX_IS_STACKHASH_PLAYING( int p0 ) { return call::Invoke<int>( 0x651F95D81107C58A, p0 ) != 0; } // call 0x143C2CD90
	inline bool _0x1997D1309AC36699() { return call::Invoke<int>( 0x1997D1309AC36699 ) != 0; } // call 0x143C2CD80
	inline bool _0x059C049A71EF20F0( int p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0x059C049A71EF20F0, p0, p1, p2 ) != 0; } // call 0x143C2CD50
	inline bool _0x473BB18D1D7C82E9( const Guid & p0 ) { return call::Invoke<int>( 0x473BB18D1D7C82E9, p0 ) != 0; } // call 0x143C2CCF0
	inline bool _0x5BCEDE49ECAADB25( int p0 ) { return call::Invoke<int>( 0x5BCEDE49ECAADB25, p0 ) != 0; } // call 0x143C2CCE0
	inline bool _0xE77C20FCE7C8AA9F() { return call::Invoke<int>( 0xE77C20FCE7C8AA9F ) != 0; } // call 0x142084440
	inline bool IS_ENTITY_A_MISSION_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0xB24B442EEC7E6F09, p0 ) != 0; } // call 0x1420843F0
	inline bool IS_ENTITY_A_PED( const Guid & p0 ) { return call::Invoke<int>( 0xD225B15A307E896E, p0 ) != 0; } // call 0x1420843B0
	inline bool IS_ENTITY_A_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0xA03313B33C26950B, p0 ) != 0; } // call 0x142084370
	inline bool IS_ENTITY_AN_OBJECT( const Guid & p0 ) { return call::Invoke<int>( 0x5C8A0210F5D85AB9, p0 ) != 0; } // call 0x143C2CCA0
	inline bool IS_ENTITY_AT_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2, bool p3, int p4, int p5 ) { return call::Invoke<int>( 0xFD16B8E7A1A7CBD9, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143C2CB80
	inline bool IS_ENTITY_AT_ENTITY( const Guid & p0, const Guid & p1, const Guid & p2, int p3, int p4, int p5 ) { return call::Invoke<int>( 0x7C85D8093FA80FD4, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x140350170
	inline bool IS_ENTITY_ATTACHED_TO_ANY_OBJECT( const Guid & p0 ) { return call::Invoke<int>( 0x870FE54CCF93E09E, p0 ) != 0; } // call 0x143C2C9F0
	inline bool IS_ENTITY_ATTACHED_TO_ANY_PED( const Guid & p0 ) { return call::Invoke<int>( 0x12D3576537BEEAC2, p0 ) != 0; } // call 0x143C2C9A0
	inline bool IS_ENTITY_ATTACHED_TO_ANY_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0xD18C98B6ED2091F2, p0 ) != 0; } // call 0x143C2C950
	inline bool IS_ENTITY_ATTACHED_TO_ENTITY( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x6B68FAC1EAB5C3AD, p0, p1 ) != 0; } // call 0x143C2C8A0
	inline bool IS_ENTITY_ATTACHED( const Guid & p0 ) { return call::Invoke<int>( 0x40A63F48119529C5, p0 ) != 0; } // call 0x145DAACA0
	inline bool _IS_ENTITY_BEING_DAMAGED_BY_FIRE( const Guid & p0 ) { return call::Invoke<int>( 0x2308366D5BBABA6D, p0 ) != 0; } // call 0x143C2C7E0
	inline bool _IS_ENTITY_CONSUMED_BY_FIRE( const Guid & p0 ) { return call::Invoke<int>( 0x3F29A69C323DACAA, p0 ) != 0; } // call 0x143C2C710
	inline bool _IS_ENTITY_FROZEN( const Guid & p0 ) { return call::Invoke<int>( 0xA848BFF0F7C2B682, p0 ) != 0; } // call 0x1420842F0
	inline bool _IS_ENTITY_FULLY_LOOTED( const Guid & p0 ) { return call::Invoke<int>( 0xFD17A8A9721BE166, p0 ) != 0; } // call 0x143C2C6D0
	inline bool IS_ENTITY_IN_AIR( const Guid & p0 ) { return call::Invoke<int>( 0xB68DFF497791C813, p0 ) != 0; } // call 0x142084190
	inline bool IS_ENTITY_IN_AREA( const Guid & p0, const Guid & p1, const Guid & p2, bool p3, int p4, int p5 ) { return call::Invoke<int>( 0xF5E9E6C1F3D9CB3B, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143C2C550
	inline bool _0x07A22330A969A4B0( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x07A22330A969A4B0, p0, p1, p2 ) != 0; } // call 0x143C2C460
	inline bool _0xB7CABC5805CB43F8( const Guid & p0 ) { return call::Invoke<int>( 0xB7CABC5805CB43F8, p0 ) != 0; } // call 0x143C2C440
	inline bool IS_ENTITY_IN_WATER( const Guid & p0 ) { return call::Invoke<int>( 0x53BB98DC221A3EDA, p0 ) != 0; } // call 0x145B77FC0
	inline bool _0xAEB48D53CC973E22( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xAEB48D53CC973E22, p0, p1, p2 ) != 0; } // call 0x141BEE930
	inline bool _0x935E617EC43B0E02( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x935E617EC43B0E02, p0, p1, p2 ) != 0; } // call 0x143C2C370
	inline bool _0x00536222C13D725E( const Guid & p0, const Guid & p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x00536222C13D725E, p0, p1, p2, p3 ) != 0; } // call 0x142083F10
	inline bool IS_ENTITY_OCCLUDED( const Guid & p0 ) { return call::Invoke<int>( 0x7B9BA9DBEBFE7717, p0 ) != 0; } // call 0x142083B40
	inline bool IS_ENTITY_ON_FIRE( const Guid & p0 ) { return call::Invoke<int>( 0x31DA83C1E4283C8E, p0 ) != 0; } // call 0x142083AE0
	inline bool IS_ENTITY_ON_SCREEN( const Guid & p0 ) { return call::Invoke<int>( 0x272487E09EC3EA2A, p0 ) != 0; } // call 0x142083A50
	inline bool _IS_ENTITY_ON_TRAIN_TRACK( const Guid & p0 ) { return call::Invoke<int>( 0x4B42F2AA7A8534F5, p0 ) != 0; } // call 0x141662B70
	inline bool IS_ENTITY_PLAYING_ANIM( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x593B6EB7211B62A3, p0, p1, p2, p3 ) != 0; } // call 0x143C2C2E0
	inline bool IS_ENTITY_PLAYING_ANIM_SCENE( const Guid & p0, int p1, const Guid & p2 ) { return call::Invoke<int>( 0x44F20B4EC549384F, p0, p1, p2 ) != 0; } // call 0x14162C1A0
	inline bool IS_ENTITY_STATIC( const Guid & p0 ) { return call::Invoke<int>( 0x5F09479E79B97520, p0 ) != 0; } // call 0x140350170
	inline bool _0x633C38B091D470EE( const Guid & p0 ) { return call::Invoke<int>( 0x633C38B091D470EE, p0 ) != 0; } // call 0x143C2C050
	inline bool IS_ENTITY_TOUCHING_ENTITY( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xB3C37BDC65DCFB59, p0, p1 ) != 0; } // call 0x14154EA70
	inline bool IS_ENTITY_TOUCHING_MODEL( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x21468974D51C1437, p0, p1 ) != 0; } // call 0x143C2BF30
	inline bool IS_ENTITY_UPRIGHT( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x2B04D9A709095027, p0, p1 ) != 0; } // call 0x143C2BEC0
	inline bool IS_ENTITY_UPSIDEDOWN( const Guid & p0 ) { return call::Invoke<int>( 0xBE5526B5EF621C25, p0 ) != 0; } // call 0x143C2BE70
	inline bool IS_ENTITY_VISIBLE_TO_SCRIPT( const Guid & p0 ) { return call::Invoke<int>( 0x1880CDE50DEC38DB, p0 ) != 0; } // call 0x140350170
	inline bool IS_ENTITY_VISIBLE( const Guid & p0 ) { return call::Invoke<int>( 0x805BFB3500369134, p0 ) != 0; } // call 0x143C2BE10
	inline bool IS_ENTITY_WAITING_FOR_WORLD_COLLISION( const Guid & p0 ) { return call::Invoke<int>( 0x23CEEE22A1E33D17, p0 ) != 0; } // call 0x145DAAC60
	inline bool IS_EXPLOSION_ACTIVE_IN_AREA( int p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<int>( 0x4005500F26917D51, p0, p1, p2 ) != 0; } // call 0x143C2BDD0
	inline bool IS_EXPLOSION_IN_AREA( int p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<int>( 0xEC5DA52C7C6E45BC, p0, p1, p2 ) != 0; } // call 0x143C2BD10
	inline bool _0x49C2A82A199DB28E( int p0, int p1 ) { return call::Invoke<int>( 0x49C2A82A199DB28E, p0, p1 ) != 0; } // call 0x143C2BCE0
	inline bool IS_EXPLOSION_IN_SPHERE( int p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0x27D3446F29D227B9, p0, p1, p2 ) != 0; } // call 0x143C2BCB0
	inline bool _IS_EXPLOSION_IN_VOLUME( int p0, int p1 ) { return call::Invoke<int>( 0x3036EF851DB7DD5B, p0, p1 ) != 0; } // call 0x143C2BC80
	inline bool _0x59C5FD2519E6ADD4( int p0, int p1 ) { return call::Invoke<int>( 0x59C5FD2519E6ADD4, p0, p1 ) != 0; } // call 0x142083A30
	inline bool _0x051A91985E653B3A( int p0, bool p1 ) { return call::Invoke<int>( 0x051A91985E653B3A, p0, p1 ) != 0; } // call 0x143C2BC50
	inline bool _0x16EB5DC7B31C08F6() { return call::Invoke<int>( 0x16EB5DC7B31C08F6 ) != 0; } // call 0x145EFB3D0
	inline bool _0xD336C4798690C1D2( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xD336C4798690C1D2, p0, p1 ) != 0; } // call 0x143C2BB90
	inline bool _0x81CFD7C096D67A69( int p0 ) { return call::Invoke<int>( 0x81CFD7C096D67A69, p0 ) != 0; } // call 0x143C2BB70
	inline bool _0xFB1B5082EDF64AA7( int p0 ) { return call::Invoke<int>( 0xFB1B5082EDF64AA7, p0 ) != 0; } // call 0x143C2BB60
	inline bool _0x9F09554B2B2A8CCD() { return call::Invoke<int>( 0x9F09554B2B2A8CCD ) != 0; } // call 0x145B40EC0
	inline bool IS_MAP_ENTITY_PINNED( int p0 ) { return call::Invoke<int>( 0x6AB078F6E00BBE28, p0 ) != 0; } // call 0x143C2BB40
	inline bool _0xB7F7404E9EBEE732() { return call::Invoke<int>( 0xB7F7404E9EBEE732 ) != 0; } // call 0x145DAAC20
	inline bool ANIMPOSTFX_IS_PRELOADING_BY_STACKHASH( int p0 ) { return call::Invoke<int>( 0x64792738A6157FF8, p0 ) != 0; } // call 0x143C2BB30
	inline bool _0x985F76BAEAD4B959( int p0 ) { return call::Invoke<int>( 0x985F76BAEAD4B959, p0 ) != 0; } // call 0x143C2BAF0
	inline bool _0x17DD3CABB194332B( void * p0 ) { return call::Invoke<int>( 0x17DD3CABB194332B, p0 ) != 0; } // call 0x143C2BAD0
	inline bool _0xF526872B6EA7D86B( int p0, int p1 ) { return call::Invoke<int>( 0xF526872B6EA7D86B, p0, p1 ) != 0; } // call 0x143C2BAC0
	inline bool IS_SHOCKING_EVENT_IN_SPHERE( int p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0xF9F29CAB624B81E9, p0, p1, p2 ) != 0; } // call 0x143C2B800
	inline bool _0xCF5DB566FA7A2231( int p0, int p1 ) { return call::Invoke<int>( 0xCF5DB566FA7A2231, p0, p1 ) != 0; } // call 0x143C2B7F0
	inline bool _0xD86239668556F644( int p0, int p1 ) { return call::Invoke<int>( 0xD86239668556F644, p0, p1 ) != 0; } // call 0x143C2B7E0
	inline bool _0x2F2C2DDB1F188FC5( int p0, int p1 ) { return call::Invoke<int>( 0x2F2C2DDB1F188FC5, p0, p1 ) != 0; } // call 0x143C2B7D0
	inline bool _0x90D0F9EF97816486( int p0, int p1 ) { return call::Invoke<int>( 0x90D0F9EF97816486, p0, p1 ) != 0; } // call 0x143C2B7C0
	inline bool _0xCD5634ADD7BE2625( int p0, int p1 ) { return call::Invoke<int>( 0xCD5634ADD7BE2625, p0, p1 ) != 0; } // call 0x143C2B7B0
	inline bool _IS_TEXTURE_IN_DICT( void * p0, int p1 ) { return call::Invoke<int>( 0x42128CC45D5AE796, p0, p1 ) != 0; } // call 0x143C2B640
	inline bool _0xDF219CE5868C4DD8( int p0, bool p1 ) { return call::Invoke<int>( 0xDF219CE5868C4DD8, p0, p1 ) != 0; } // call 0x143C2B620
	inline bool _0x8BAF5C1B28EA8D8D( int p0, int p1 ) { return call::Invoke<int>( 0x8BAF5C1B28EA8D8D, p0, p1 ) != 0; } // call 0x143C2B610
	inline bool _0xDD4B49BEFF1901C9( const Guid & p0, float p1 ) { return call::Invoke<int>( 0xDD4B49BEFF1901C9, p0, p1 ) != 0; } // call 0x143C2B4E0
	inline bool _IS_TRACKED_ENTITY_VISIBLE( const Guid & p0 ) { return call::Invoke<int>( 0xD043456D3733248E, p0 ) != 0; } // call 0x143C2B430
	inline bool _0xA998F96C4C70F6A3( int p0 ) { return call::Invoke<int>( 0xA998F96C4C70F6A3, p0 ) != 0; } // call 0x142083A10
	inline bool IS_TRACKED_POINT_VISIBLE( int p0 ) { return call::Invoke<int>( 0xEA604B72344FA945, p0 ) != 0; } // call 0x1420839E0
	inline float _GET_DISTANCE_ENTITY_TO_COORD( const Guid & p0, const Guid & p1, float p2 ) { return call::Invoke<float>( 0x0F04157E0D2A0329, p0, p1, p2 ); } // call 0x143C2B040
	inline bool _0xEC53DB2D723600CC( int p0 ) { return call::Invoke<int>( 0xEC53DB2D723600CC, p0 ) != 0; } // call 0x143C2B030
	inline void _0xA23F519231AA0FDD( int p0 ) { call::InvokeVoid( 0xA23F519231AA0FDD, p0 ); } // call 0x143C2AFE0
	inline void * _0x0DD97259FFBCB442( void * p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x0DD97259FFBCB442, p0, p1, p2 ); } // call 0x143C2AF30
	inline void _0x46BF42C6424CC83D() { call::InvokeVoid( 0x46BF42C6424CC83D ); } // call 0x143C2AF20
	inline void _0x669E392E14195EE9() { call::InvokeVoid( 0x669E392E14195EE9 ); } // call 0x145B78330
	inline void _0xF3DDB629AF1F6698( int p0, int p1 ) { call::InvokeVoid( 0xF3DDB629AF1F6698, p0, p1 ); } // call 0x143C2AF10
	inline void _0x188CF7D85F250922( int p0 ) { call::InvokeVoid( 0x188CF7D85F250922, p0 ); } // call 0x143C2AF00
	inline void _0x54BD042C5F2699A4( float p0, int p1 ) { call::InvokeVoid( 0x54BD042C5F2699A4, p0, p1 ); } // call 0x143C2AEF0
	inline bool _0xF328ABEBE20D5E19( int p0, void * p1 ) { return call::Invoke<int>( 0xF328ABEBE20D5E19, p0, p1 ) != 0; } // call 0x143C2AE30
	inline void _0x6F04859F3376A6E7( int p0, int p1 ) { call::InvokeVoid( 0x6F04859F3376A6E7, p0, p1 ); } // call 0x143C2AE20
	inline int _NUM_PIXELS_VISIBLE_AT_TRACKED_POINT( int p0 ) { return call::Invoke<int>( 0x25901836201CCD5A, p0 ); } // call 0x143C2AE00
	inline void _0x4D96E0CBD540401B( void * p0 ) { call::InvokeVoid( 0x4D96E0CBD540401B, p0 ); } // call 0x143C2ADF0
	inline void _0x977B4F1DC245AD87( const Guid & p0, int p1 ) { call::InvokeVoid( 0x977B4F1DC245AD87, p0, p1 ); } // call 0x143C2ADA0
	inline void _0xB8D9D4CC1D4995AA( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xB8D9D4CC1D4995AA, p0, p1, p2 ); } // call 0x143C2AD90
	inline void _0x7CCAEC052B6D8675( int p0, bool p1 ) { call::InvokeVoid( 0x7CCAEC052B6D8675, p0, p1 ); } // call 0x143C2AD80
	inline void _0xC8E7BC3D89BC19D4( int p0 ) { call::InvokeVoid( 0xC8E7BC3D89BC19D4, p0 ); } // call 0x143C2AD60
	inline int PIN_CLOSEST_MAP_ENTITY( void * p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x75B661AD90CF97DA, p0, p1, p2 ); } // call 0x1419F44C0
	inline int _0x3980B5AE465105CB( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x3980B5AE465105CB, p0, p1, p2 ); } // call 0x143C2AD00
	inline int _PIN_MAP_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0xBD3E412C555348BB, p0 ); } // call 0x143C2ACA0
	inline bool PLACE_ENTITY_ON_GROUND_PROPERLY( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6188D2D66A786EC4, p0, p1 ) != 0; } // call 0x140350170
	inline void _0x5EB9148687FC9B77( int p0, int p1 ) { call::InvokeVoid( 0x5EB9148687FC9B77, p0, p1 ); } // call 0x143C2AC70
	inline void _ANIMPOSTFX_PLAY_TAG( int p0 ) { call::InvokeVoid( 0x4750A74C6472A2B3, p0 ); } // call 0x145DAABF0
	inline void _0xA5016779EEC949E3( int p0 ) { call::InvokeVoid( 0xA5016779EEC949E3, p0 ); } // call 0x141743C50
	inline void _ANIMPOSTFX_PRELOAD_POSTFX_BY_STACKHASH( int p0 ) { call::InvokeVoid( 0xD4042B270C1FC6CD, p0 ); } // call 0x145B13C40
	inline void _0x67F1BF9C5E9C0AA1( int p0 ) { call::InvokeVoid( 0x67F1BF9C5E9C0AA1, p0 ); } // call 0x143C2AC60
	inline void _0xFB52909D66F4178B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFB52909D66F4178B, p0, p1 ); } // call 0x143C2AC10
	inline void PROCESS_ENTITY_ATTACHMENTS( const Guid & p0 ) { call::InvokeVoid( 0xB3184092721004CE, p0 ); } // call 0x143C2ABB0
	inline int _0x505C1435D0F8B556( int p0, void * p1 ) { return call::Invoke<int>( 0x505C1435D0F8B556, p0, p1 ); } // call 0x143C2AB90
	inline bool _0xD53C9847DDA58665( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0xD53C9847DDA58665, p0, p1, p2 ) != 0; } // call 0x14130D330
	inline bool _0x2479A6CCC3FDE36C( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x2479A6CCC3FDE36C, p0, p1 ) != 0; } // call 0x143C2AA10
	inline bool _0xE50CC3D9642FC865( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xE50CC3D9642FC865, p0, p1 ) != 0; } // call 0x143C2A890
	inline void _0x44A9F41AFDE31DED( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x44A9F41AFDE31DED, p0, p1 ); } // call 0x143C2A5C0
	inline int _0xE0FCB7D6D18D9593( int p0, int p1, int p2, float p3, float p4, bool p5 ) { return call::Invoke<int>( 0xE0FCB7D6D18D9593, p0, p1, p2, p3, p4, p5 ); } // call 0x143C2A560
	inline bool QUEUE_OPERATION_TO_CREATE_SORTED_LIST_OF_PHOTOS() { return call::Invoke<int>( 0x778CB5815BD120E1 ) != 0; } // call 0x143C2A550
	inline int _0xE96C16314B175F9B( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xE96C16314B175F9B, p0, p1, p2 ); } // call 0x143C2A540
	inline void _0x2FAD4E388F044CC2( void * p0 ) { call::InvokeVoid( 0x2FAD4E388F044CC2, p0 ); } // call 0x143C2A530
	inline Guid _0x47AD80BB81FD40B6( const Guid & p0, int p1, void * p2 ) { return call::Invoke<Guid>( 0x47AD80BB81FD40B6, p0, p1, p2 ); } // call 0x140350170
	inline Guid _0x51ABEE187023A594( const Guid & p0, int p1, void * p2 ) { return call::Invoke<Guid>( 0x51ABEE187023A594, p0, p1, p2 ); } // call 0x140350170
	inline void _0x3FB8B0D662E10230( void * p0 ) { call::InvokeVoid( 0x3FB8B0D662E10230, p0 ); } // call 0x143C2A400
	inline void _0x074EB246A5DC4D0B( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0x074EB246A5DC4D0B, p0, p1, p2 ); } // call 0x143C2A3F0
	inline bool _0xF6EC0E721D91F1EA( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xF6EC0E721D91F1EA, p0, p1 ) != 0; } // call 0x143C2A360
	inline bool _0x588B18CEA936D6EB( const Guid & p0 ) { return call::Invoke<int>( 0x588B18CEA936D6EB, p0 ) != 0; } // call 0x1420837D0
	inline bool _0x22AC0B6AFDE085CC( int p0 ) { return call::Invoke<int>( 0x22AC0B6AFDE085CC, p0 ) != 0; } // call 0x1458BBB00
	inline void _0x8637ED34701B9A10( int p0, int p1 ) { call::InvokeVoid( 0x8637ED34701B9A10, p0, p1 ); } // call 0x143C2A2F0
	inline Guid _0xF73E2ACAF9E7A743( const Guid & p0, void * p1, int p2 ) { return call::Invoke<Guid>( 0xF73E2ACAF9E7A743, p0, p1, p2 ); } // call 0x143C2A250
	inline void _0xDF7A164CC7262AF0( int p0 ) { call::InvokeVoid( 0xDF7A164CC7262AF0, p0 ); } // call 0x143C2A240
	inline void _0x1F33DC2C833FD48B( int p0 ) { call::InvokeVoid( 0x1F33DC2C833FD48B, p0 ); } // call 0x1420837A0
	inline void _0xE7140EE413B80B9F( void * p0, bool p1 ) { call::InvokeVoid( 0xE7140EE413B80B9F, p0, p1 ); } // call 0x143C2A1F0
	inline void _0x1F0EAFD4F24BE2A6( const Guid & p0 ) { call::InvokeVoid( 0x1F0EAFD4F24BE2A6, p0 ); } // call 0x142083750
	inline bool _0x4D28C916FF0C513B( void * p0 ) { return call::Invoke<int>( 0x4D28C916FF0C513B, p0 ) != 0; } // call 0x143C2A1C0
	inline void _0xFB9CDD3093F62E7C( const Guid & p0 ) { call::InvokeVoid( 0xFB9CDD3093F62E7C, p0 ); } // call 0x143C2A170
	inline void REMOVE_ALL_SHOCKING_EVENTS_OF_TYPE( int p0, bool p1 ) { call::InvokeVoid( 0xAC7B6F4BEE778C22, p0, p1 ); } // call 0x143C29FF0
	inline void REMOVE_ALL_SHOCKING_EVENTS( bool p0 ) { call::InvokeVoid( 0xD546F23B2B85E973, p0 ); } // call 0x143C29FE0
	inline bool _0xEA9F883BDDE03F25( const Guid & p0 ) { return call::Invoke<int>( 0xEA9F883BDDE03F25, p0 ) != 0; } // call 0x143C29FA0
	inline void _0x6476C36EF626339C( const Guid & p0, int p1, bool p2, int p3 ) { call::InvokeVoid( 0x6476C36EF626339C, p0, p1, p2, p3 ); } // call 0x143C29E20
	inline void _0x98681D8AAD9781C2( int p0, int p1 ) { call::InvokeVoid( 0x98681D8AAD9781C2, p0, p1 ); } // call 0x143C29E10
	inline void _0x35CE4BC91654C7BA( int p0 ) { call::InvokeVoid( 0x35CE4BC91654C7BA, p0 ); } // call 0x143C29DF0
	inline void REMOVE_DECAL( int p0 ) { call::InvokeVoid( 0xD14F4477B658DFAA, p0 ); } // call 0x143C29DC0
	inline void REMOVE_DECALS_FROM_OBJECT( const Guid & p0 ) { call::InvokeVoid( 0x1FFECEBF04768D45, p0 ); } // call 0x143C29D30
	inline void REMOVE_DECALS_FROM_VEHICLE( const Guid & p0 ) { call::InvokeVoid( 0x28D1EA2EEAD34512, p0 ); } // call 0x143C29CE0
	inline void REMOVE_DECALS_IN_RANGE( const Guid & p0, float p1 ) { call::InvokeVoid( 0xFD6FD4BF7921A605, p0, p1 ); } // call 0x141785AE0
	inline void _0xB5420FA979ACD641( const Guid & p0 ) { call::InvokeVoid( 0xB5420FA979ACD641, p0 ); } // call 0x142083710
	inline void _0x10487757FAA18802( int p0 ) { call::InvokeVoid( 0x10487757FAA18802, p0 ); } // call 0x143C29CC0
	inline void _0x7D8E439A8AB6C83D( const Guid & p0 ) { call::InvokeVoid( 0x7D8E439A8AB6C83D, p0 ); } // call 0x143C29C60
	inline void _0x35D23FD0882C75F8( const Guid & p0 ) { call::InvokeVoid( 0x35D23FD0882C75F8, p0 ); } // call 0x143C29BF0
	inline void _0x59133F0C1378BF4F( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x59133F0C1378BF4F, p0, p1, p2 ); } // call 0x143C29B60
	inline void _REMOVE_ENTITY_FROM_ENTITY_MASK( const Guid & p0 ) { call::InvokeVoid( 0x800ACB87A9587917, p0 ); } // call 0x143C29B20
	inline void _0x28C3B21AA7D91029( const Guid & p0 ) { call::InvokeVoid( 0x28C3B21AA7D91029, p0 ); } // call 0x140350170
	inline void _0xECD17734BC92760C( const Guid & p0, int p1 ) { call::InvokeVoid( 0xECD17734BC92760C, p0, p1 ); } // call 0x143C29AA0
	inline void _0x4EEB383E9AF1CFD9( void * p0 ) { call::InvokeVoid( 0x4EEB383E9AF1CFD9, p0 ); } // call 0x143C29A00
	inline int _0xAD5DE3C4D6CD6A2C( int p0 ) { return call::Invoke<int>( 0xAD5DE3C4D6CD6A2C, p0 ); } // call 0x143C299F0, always 1
	inline void REMOVE_MODEL_HIDE( const Guid & p0, float p1, void * p2, bool p3 ) { call::InvokeVoid( 0x8909DEC5C0C7567A, p0, p1, p2, p3 ); } // call 0x143C299B0
	inline void REMOVE_MODEL_SWAP( const Guid & p0, float p1, void * p2, void * p3, bool p4 ) { call::InvokeVoid( 0x5EB347E87DB1E3D9, p0, p1, p2, p3, p4 ); } // call 0x143C29970
	inline void _0x108DEA55A83574A6( const Guid & p0 ) { call::InvokeVoid( 0x108DEA55A83574A6, p0 ); } // call 0x143C298F0
	inline void _0xB8A42C02BB9A3C2E( void * p0 ) { call::InvokeVoid( 0xB8A42C02BB9A3C2E, p0 ); } // call 0x143C298E0
	inline void _0x4C62EA295794F116( void * p0 ) { call::InvokeVoid( 0x4C62EA295794F116, p0 ); } // call 0x143C29890
	inline int _0x8C2E59018695AB61( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x8C2E59018695AB61, p0, p1, p2 ); } // call 0x140350170, always 0
	inline bool _0x2A7A3A72438480BB( const Guid & p0 ) { return call::Invoke<int>( 0x2A7A3A72438480BB, p0 ) != 0; } // call 0x140350170
	inline void _0x4660FB5C51610A71() { call::InvokeVoid( 0x4660FB5C51610A71 ); } // call 0x143C29700
	inline void REMOVE_PARTICLE_FX_IN_RANGE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x359DC497784A6FA1, p0, p1 ); } // call 0x141785AC0
	inline void REMOVE_PARTICLE_FX( int p0 ) { call::InvokeVoid( 0x863676D6BA6A670A, p0 ); } // call 0x143C296C0
	inline void _0x6CEAB8DEDA79634D( const Guid & p0 ) { call::InvokeVoid( 0x6CEAB8DEDA79634D, p0 ); } // call 0x140350170
	inline void _0xEC8FD993D6AB21EF( float p0, float p1, float p2 ) { call::InvokeVoid( 0xEC8FD993D6AB21EF, p0, p1, p2 ); } // call 0x143C29680
	inline void REMOVE_SHOCKING_EVENT_SPAWN_BLOCKING_AREAS() { call::InvokeVoid( 0x9ADBDF3A24DB6FDE ); } // call 0x143C29670
	inline bool REMOVE_SHOCKING_EVENT( int p0 ) { return call::Invoke<int>( 0xAC5CBAA61744C33D, p0 ) != 0; } // call 0x141DF28B0
	inline void REMOVE_VEG_MODIFIER_SPHERE( void * p0, bool p1 ) { call::InvokeVoid( 0xFC04985D630E7C93, p0, p1 ); } // call 0x143C29660
	inline void REMOVE_VEHICLE_CREW_EMBLEM( const Guid & p0, int p1 ) { call::InvokeVoid( 0x80843699C4B400F2, p0, p1 ); } // call 0x143C29630
	inline void _0x5B04A4E43A3A5641( int p0, int p1 ) { call::InvokeVoid( 0x5B04A4E43A3A5641, p0, p1 ); } // call 0x143C29620
	inline void _0x8C75F7D783AEE16E( const Guid & p0, void * p1, void * p2, const Guid & p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x8C75F7D783AEE16E, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C29520
	inline bool _0x3F61A01D97F4E87F( int p0 ) { return call::Invoke<int>( 0x3F61A01D97F4E87F, p0 ) != 0; } // call 0x143C29510
	inline void _REQUEST_ENTITY_VISIBILITY_TRACKING( const Guid & p0 ) { call::InvokeVoid( 0xC5B54E29C0F739E9, p0 ); } // call 0x1420836C0
	inline void _0xBF720201793E14A2() { call::InvokeVoid( 0xBF720201793E14A2 ); } // call 0x143C29500
	inline bool _0x38CDAD58BEC805F2( int p0, bool p1 ) { return call::Invoke<int>( 0x38CDAD58BEC805F2, p0, p1 ) != 0; } // call 0x143C294C0
	inline void _0x4C1B2FDA9FA72AB4( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4C1B2FDA9FA72AB4, p0, p1 ); } // call 0x143C293F0
	inline void _0xD3DC4A2C27EBE4E7( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0xD3DC4A2C27EBE4E7, p0, p1, p2 ); } // call 0x143C29240
	inline void _0x7564A64B94C1FF5E( void * p0, bool p1 ) { call::InvokeVoid( 0x7564A64B94C1FF5E, p0, p1 ); } // call 0x143C29170
	inline void _0xC402774945653AA1( int p0 ) { call::InvokeVoid( 0xC402774945653AA1, p0 ); } // call 0x143C29160
	inline void _0x96C64CAEA84EF45C() { call::InvokeVoid( 0x96C64CAEA84EF45C ); } // call 0x143C29150
	inline bool _0xC00942940C1601B1( int p0, bool p1 ) { return call::Invoke<int>( 0xC00942940C1601B1, p0, p1 ) != 0; } // call 0x143C29110
	inline void _0xCAFC7CEBDD4BECF4( const Guid & p0 ) { call::InvokeVoid( 0xCAFC7CEBDD4BECF4, p0 ); } // call 0x143C29040
	inline void _0xFF89AC1327885E72( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xFF89AC1327885E72, p0, p1 ); } // call 0x143C28E30
	inline void _0x7B825B109C4BF96D( void * p0 ) { call::InvokeVoid( 0x7B825B109C4BF96D, p0 ); } // call 0x143C28D60
	inline void _0x8CC2E8FC66770666() { call::InvokeVoid( 0x8CC2E8FC66770666 ); } // call 0x143C28D50
	inline void RESET_ENTITY_ALPHA( const Guid & p0 ) { call::InvokeVoid( 0xB88626548BB4610B, p0 ); } // call 0x143C28C10
	inline void _0x522F748218065DE1( const Guid & p0 ) { call::InvokeVoid( 0x522F748218065DE1, p0 ); } // call 0x143C28B90
	inline void _0xD833AF431F2687E4() { call::InvokeVoid( 0xD833AF431F2687E4 ); } // call 0x143C28B80
	inline void _0x75EDE2B7C4BC2672( const Guid & p0 ) { call::InvokeVoid( 0x75EDE2B7C4BC2672, p0 ); } // call 0x143C28B20
	inline void RESET_PARTICLE_FX_OVERRIDE( int p0 ) { call::InvokeVoid( 0x0818D210D8B4C254, p0 ); } // call 0x143C28AF0
	inline void _0xC46319F18F5AA1F3( int p0 ) { call::InvokeVoid( 0xC46319F18F5AA1F3, p0 ); } // call 0x143C28AE0
	inline void _0xC1757ADC574E9000() { call::InvokeVoid( 0xC1757ADC574E9000 ); } // call 0x143C28AD0
	inline void _0xB6FE1171701C7161( int p0 ) { call::InvokeVoid( 0xB6FE1171701C7161, p0 ); } // call 0x143C28A90
	inline void _0xF87ECCFCBCE9C5B7( int p0 ) { call::InvokeVoid( 0xF87ECCFCBCE9C5B7, p0 ); } // call 0x143C28A80
	inline void _0x1C9988A5E9EC7241( int p0 ) { call::InvokeVoid( 0x1C9988A5E9EC7241, p0 ); } // call 0x143C28A50
	inline void _0x453A5B27FB788D81() { call::InvokeVoid( 0x453A5B27FB788D81 ); } // call 0x143C28A40
	inline bool _0x45A95ACAA3489E76( int p0, int p1 ) { return call::Invoke<int>( 0x45A95ACAA3489E76, p0, p1 ) != 0; } // call 0x143C28A30
	inline void _0xFA642BD906057434( int p0, int p1 ) { call::InvokeVoid( 0xFA642BD906057434, p0, p1 ); } // call 0x143C28A20
	inline bool SAVE_HIGH_QUALITY_PHOTO() { return call::Invoke<int>( 0x8949756EA89C6027 ) != 0; } // call 0x143C28A10
	inline bool SCRIPT_OVERRIDE_ENTITY_LOOT_TABLE_PERMANENT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA1F17A1773FC3294, p0, p1 ) != 0; } // call 0x1458CA5D0
	inline void _0x0CFD5B7FA2B4C3AC( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0CFD5B7FA2B4C3AC, p0, p1 ); } // call 0x143C289B0
	inline void _0xD03378EF82AED379( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xD03378EF82AED379, p0, p1 ); } // call 0x143C28920
	inline void _0x58B21C715DBFC527( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x58B21C715DBFC527, p0, p1 ); } // call 0x143C28890
	inline void _0x112DDA7969E67998( const Guid & p0, int p1 ) { call::InvokeVoid( 0x112DDA7969E67998, p0, p1 ); } // call 0x143C28810
	inline void _0xE6402D985973A366( void * p0, bool p1 ) { call::InvokeVoid( 0xE6402D985973A366, p0, p1 ); } // call 0x143C287C0
	inline void _0x1F25C3E7BBDD3228( void * p0, bool p1 ) { call::InvokeVoid( 0x1F25C3E7BBDD3228, p0, p1 ); } // call 0x143C28770
	inline void _0x9E147BC5472B7FB4( void * p0, bool p1 ) { call::InvokeVoid( 0x9E147BC5472B7FB4, p0, p1 ); } // call 0x143C28720
	inline void _0xC77B034AD5AFFB48( void * p0, bool p1 ) { call::InvokeVoid( 0xC77B034AD5AFFB48, p0, p1 ); } // call 0x143C286D0
	inline void _0xBA6669384FF81113( int p0, int p1, int p2 ) { call::InvokeVoid( 0xBA6669384FF81113, p0, p1, p2 ); } // call 0x143C286C0
	inline void _0x8D49840EF45D8215( int p0, const Guid & p1, float p2, bool p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x8D49840EF45D8215, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C28670
	inline void _ANIMPOSTFX_SET_STRENGTH( int p0, float p1 ) { call::InvokeVoid( 0xA4D48DB9354B22D2, p0, p1 ); } // call 0x143C28660
	inline void _0x51E810D95B44FFF6( int p0, void * p1, void * p2, float p3 ) { call::InvokeVoid( 0x51E810D95B44FFF6, p0, p1, p2, p3 ); } // call 0x143C28630
	inline void _ANIMPOSTFX_SET_POTENCY( int p0, int p1, float p2 ) { call::InvokeVoid( 0xE923AD9F068D0F54, p0, p1, p2 ); } // call 0x143C28620
	inline void _0x547E6D1C1BBD6D88( int p0, int p1, float p2 ) { call::InvokeVoid( 0x547E6D1C1BBD6D88, p0, p1, p2 ); } // call 0x143C28600
	inline void _0xE34666972583A6E1( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xE34666972583A6E1, p0, p1, p2 ); } // call 0x143C285F0
	inline void _0x2120C1A1A2CE9F84( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2120C1A1A2CE9F84, p0, p1 ); } // call 0x143C285A0
	inline void _0xAC491CAF5FD9421C( int p0, bool p1 ) { call::InvokeVoid( 0xAC491CAF5FD9421C, p0, p1 ); } // call 0x14192A2B0
	inline int _0x41A3B779106F0024( int p0, bool p1, bool p2, int p3, bool p4, float p5 ) { return call::Invoke<int>( 0x41A3B779106F0024, p0, p1, p2, p3, p4, p5 ); } // call 0x143C284A0
	inline void _0x68E60CFD8037E898( int p0, float p1 ) { call::InvokeVoid( 0x68E60CFD8037E898, p0, p1 ); } // call 0x14198BB20
	inline void _0x1EB7555E83290BD6( int p0, float p1 ) { call::InvokeVoid( 0x1EB7555E83290BD6, p0, p1 ); } // call 0x1414A4580
	inline void SET_CAN_AUTO_VAULT_ON_ENTITY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x057706287F9B98BB, p0, p1 ); } // call 0x143C28450
	inline void _0x5A45C32091206DB5( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5A45C32091206DB5, p0, p1 ); } // call 0x142083660
	inline void SET_CAN_CLIMB_ON_ENTITY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF706C3B3DB512D59, p0, p1 ); } // call 0x143C28400
	inline void _SET_CARRIABLE_PICKUP_LIGHT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2142081B5B71B7FE, p0, p1 ); } // call 0x143C283B0
	inline void _0x828B505A3C543043( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x828B505A3C543043, p0, p1, p2 ); } // call 0x143C281D0
	inline void _0x31786E57AA97969D( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0x31786E57AA97969D, p0, p1, p2 ); } // call 0x143C281C0
	inline void _0xFA503D9259C7B876( const Guid & p0 ) { call::InvokeVoid( 0xFA503D9259C7B876, p0 ); } // call 0x143C28180
	inline bool _0xE75D1448FD3B5770( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xE75D1448FD3B5770, p0, p1 ) != 0; } // call 0x143C28100
	inline void _0x3018DD44F15019DC( int p0 ) { call::InvokeVoid( 0x3018DD44F15019DC, p0 ); } // call 0x143C280E0
	inline void _0xE333698E8BDBB680( int p0, float p1 ) { call::InvokeVoid( 0xE333698E8BDBB680, p0, p1 ); } // call 0x143C280D0
	inline void _0x7E61DEB7D20A1709( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7E61DEB7D20A1709, p0, p1 ); } // call 0x142083610
	inline void SET_DECISION_MAKER_TO_DEFAULT( const Guid & p0 ) { call::InvokeVoid( 0x7C7049199463A3C7, p0 ); } // call 0x143C28080
	inline void SET_DECISION_MAKER( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3224705B751D067E, p0, p1 ); } // call 0x143C28030
	inline void SET_ENTITY_ALPHA( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xE2618458F20896D4, p0, p1, p2 ); } // call 0x143C27E70
	inline void SET_ENTITY_ANGULAR_VELOCITY( const Guid & p0, const Vec3 & p1 ) { call::InvokeVoid( 0x6C024422F1CAC1EA, p0, p1 ); } // call 0x145DAAB90
	inline void SET_ENTITY_AS_MISSION_ENTITY( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xF7D1A79123E63D77, p0, p1, p2 ); } // call 0x141852B70
	inline void SET_PED_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0xC9AB631CDA6A22BD, p0 ); } // call 0x141556AA0
	inline void SET_OBJECT_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0xA45A5C19C51DD214, p0 ); } // call 0x141556AA0
	inline void SET_ENTITY_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0xE9D4698BB68E2D07, p0 ); } // call 0x141556AA0
	inline void SET_VEHICLE_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0xBE729DC69D64058B, p0 ); } // call 0x141556AA0
	inline void _0x03281C279D719709( const Guid & p0, int p1 ) { call::InvokeVoid( 0x03281C279D719709, p0, p1 ); } // call 0x140350170
	inline void _0xB89B3E498232E254( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB89B3E498232E254, p0, p1 ); } // call 0x140350170
	inline void _0xF3A1FCE55EB613D3( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF3A1FCE55EB613D3, p0, p1, p2 ); } // call 0x143C27D20
	inline void _0xF8D32A3691B174F6( int p0, const Guid & p1, float p2, int p3 ) { call::InvokeVoid( 0xF8D32A3691B174F6, p0, p1, p2, p3 ); } // call 0x140350170
	inline void SET_ENTITY_CAN_BE_DAMAGED_BY_RELATIONSHIP_GROUP( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x79B61FEAF10E504E, p0, p1, p2 ); } // call 0x143C27CC0
	inline void SET_ENTITY_CAN_BE_DAMAGED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x46F179E0F2F92ADD, p0, p1 ); } // call 0x145DAAB20
	inline void SET_ENTITY_CAN_BE_TARGETED_WITHOUT_LOS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xD7B2F04892F60CD1, p0, p1 ); } // call 0x145DAAA60
	inline void SET_ENTITY_CAN_ONLY_BE_DAMAGED_BY_SCRIPT_PARTICIPANTS() { call::InvokeVoid( 0xBEA94C66007C50AC ); } // inline
	inline void _SET_ENTITY_CARRYING_FLAG( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0x30B8EEA2E700CEEF, p0, p1, p2 ); } // call 0x142083540
	inline void _0xFA37CC1E975D99EE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFA37CC1E975D99EE, p0, p1 ); } // call 0x143C27C50
	inline void SET_ENTITY_COLLISION( const Guid & p0, bool p1, bool p2, bool p3 ) { call::InvokeVoid( 0xF6BAC47309907DF6, p0, p1, p2, p3 ); } // call 0x143C27BA0
	inline void SET_ENTITY_COMPLETELY_DISABLE_COLLISION( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xB7EC78A51FA7F137, p0, p1, p2 ); } // call 0x143C27B30
	inline void _SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET( const Guid & p0, const Vec3 & p1, float p2, bool p3, int p4, float p5 ) { call::InvokeVoid( 0xA3DF0FC3F6E71CA9, p0, p1, p2, p3, p4, p5 ); } // call 0x141B74350
	inline void _SET_ENTITY_COORDS_AND_HEADING( const Guid & p0, const Vec3 & p1, float p2, bool p3, int p4, float p5 ) { call::InvokeVoid( 0x41ED1695DFC41002, p0, p1, p2, p3, p4, p5 ); } // call 0x143C27A50
	inline void SET_ENTITY_COORDS_NO_OFFSET( const Guid & p0, const Vec3 & p1, bool p2, bool p3, int p4, float p5 ) { call::InvokeVoid( 0x53E25C7ADC65CCAE, p0, p1, p2, p3, p4, p5 ); } // call 0x145872C60
	inline void _SET_ENTITY_DISABLE_FIRE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x9D8C4DD8A91F8CA2, p0, p1 ); } // call 0x140350170
	inline void _0x194761E6759EF93A( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x194761E6759EF93A, p0, p1 ); } // call 0x143C27950
	inline void SET_ENTITY_DYNAMIC( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x09931CBB0403BB8C, p0, p1 ); } // call 0x143C278B0
	inline bool _0xCA229D42023CE3E4( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xCA229D42023CE3E4, p0, p1 ) != 0; } // call 0x1417EB040
	inline void _SET_ENTITY_FADE_IN( const Guid & p0 ) { call::InvokeVoid( 0xBBFB173656E19306, p0 ); } // call 0x143C27870
	inline void SET_ENTITY_FLAG_RENDER_SMALL_SHADOW( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA0C567B69BADE54D, p0, p1 ); } // call 0x143C27800
	inline void _SET_ENTITY_FULLY_LOOTED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x700167729430A0C2, p0, p1 ); } // call 0x145DAA9C0
	inline void _0x26DDBE5C164B6E62( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x26DDBE5C164B6E62, p0, p1 ); } // call 0x145DAA970
	inline void SET_ENTITY_HAS_GRAVITY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5EF7C058F31248D7, p0, p1 ); } // call 0x143C277B0
	inline void SET_ENTITY_HEADING( const Guid & p0, float p1 ) { call::InvokeVoid( 0xBA3B9AE430D463F9, p0, p1 ); } // call 0x143C27550
	inline void _0x7B3970ECBECF5106( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x7B3970ECBECF5106, p0, p1 ); } // call 0x143C27310
	inline void _0xA91FFB6553372997( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA91FFB6553372997, p0, p1 ); } // call 0x143C271E0
	inline void _0xDA24B7485219A805( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDA24B7485219A805, p0, p1 ); } // call 0x143C270B0
	inline void _0x4D5D5F12195FFEEE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x4D5D5F12195FFEEE, p0, p1 ); } // call 0x143C26F30
	inline void _0x7B6D151AC33AA2EA( const Guid & p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0x7B6D151AC33AA2EA, p0, p1, p2, p3 ); } // call 0x142083310
	inline void _0x8414D42F14B206A7( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x8414D42F14B206A7, p0, p1, p2 ); } // call 0x143C26EC0
	inline void _0xBEA341AD3E2DBFFF( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xBEA341AD3E2DBFFF, p0, p1, p2 ); } // call 0x143C26D60
	inline void _0x6FE4EF4D0BD57244( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x6FE4EF4D0BD57244, p0, p1 ); } // call 0x143C26CD0
	inline void _0xD2E2C85DC0E3A3EA( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0xD2E2C85DC0E3A3EA, p0, p1, p2 ); } // call 0x142083280
	inline void _0xF3E7324A20472DA9( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF3E7324A20472DA9, p0, p1 ); } // call 0x140350170
	inline void _0x47D1C2D7C2382381( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x47D1C2D7C2382381, p0, p1, p2 ); } // call 0x143C26C70
	inline void _0xB814DD7D7D67D47D( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xB814DD7D7D67D47D, p0, p1, p2 ); } // call 0x143C26C10
	inline void _0xDCBB5EDFAD546A91( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xDCBB5EDFAD546A91, p0, p1, p2 ); } // call 0x143C26BC0
	inline void _0x204CB3441F2E2F57( const Guid & p0, int p1 ) { call::InvokeVoid( 0x204CB3441F2E2F57, p0, p1 ); } // call 0x143C26B70
	inline void _0x945ACBE05BE60650( const Guid & p0, int p1 ) { call::InvokeVoid( 0x945ACBE05BE60650, p0, p1 ); } // call 0x143C26B20
	inline void _0x4773360D08FBE3F7( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x4773360D08FBE3F7, p0, p1, p2 ); } // call 0x143C26AC0
	inline void _0xC04F27725C76C9D0( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xC04F27725C76C9D0, p0, p1, p2 ); } // call 0x143C26A70
	inline void _0xF96D675C5F6AC723( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF96D675C5F6AC723, p0, p1, p2 ); } // call 0x143C26A20
	inline void _0x676986FEB9A66C53( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x676986FEB9A66C53, p0, p1 ); } // call 0x143C268C0
	inline void SET_ENTITY_IS_TARGET_PRIORITY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBB34DE76F5A2E8F3, p0, p1 ); } // call 0x143C26840
	inline void _0xEE259D14CBC7301B( const Guid & p0, const Guid & p1, float p2, float p3, float p4, float p5, float p6 ) { call::InvokeVoid( 0xEE259D14CBC7301B, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C26490
	inline void SET_ENTITY_LIGHTS( const Guid & p0 ) { call::InvokeVoid( 0x470123D0D1D2BAAB, p0 ); } // call 0x143C26400
	inline void _SET_ENTITY_LIGHTS_ENABLED( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE2F865451423ED79, p0, p1 ); } // call 0x140350170
	inline void SET_ENTITY_LOAD_COLLISION_FLAG( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x12B7F8D164611CE5, p0, p1 ); } // call 0x142083230
	inline void SET_ENTITY_LOD_DIST( const Guid & p0, int p1 ) { call::InvokeVoid( 0x58378840A04BF80F, p0, p1 ); } // call 0x145DAA8C0
	inline void SET_LOOTING_FLAG( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xFE4B3F689A960CE5, p0, p1, p2 ); } // call 0x14194EA40
	inline void _0xF710FD0F34B47934( float p0, float p1, float p2, float p3, float p4 ) { call::InvokeVoid( 0xF710FD0F34B47934, p0, p1, p2, p3, p4 ); } // call 0x143C263F0
	inline void SET_ENTITY_MAX_HEALTH( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7A68274AE9918309, p0, p1 ); } // call 0x145DAA840
	inline void SET_ENTITY_MAX_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0x92685101D5F8B3BF, p0, p1 ); } // call 0x143C26380
	inline void SET_ENTITY_NO_COLLISION_ENTITY( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x7DDC3C721FC840F9, p0, p1, p2 ); } // call 0x143C262E0
	inline void SET_ENTITY_NOWEAPONDECALS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7C4165E239B1A688, p0, p1 ); } // call 0x143C26290
	inline void _0x2203B2465619270D( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2203B2465619270D, p0, p1 ); } // call 0x143C26240
	inline void SET_ENTITY_ONLY_DAMAGED_BY_PLAYER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xCF6A2BCFB8CA6797, p0, p1 ); } // call 0x143C261F0
	inline void SET_ENTITY_ONLY_DAMAGED_BY_RELATIONSHIP_GROUP( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x0F522EFB93E0955D, p0, p1, p2 ); } // call 0x143C26190
	inline void _0x0E710EB3F36CCAC4( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x0E710EB3F36CCAC4, p0, p1 ); } // call 0x140350170
	inline void SET_ENTITY_PROOFS( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x9076F4470511F663, p0, p1, p2 ); } // call 0x145BF2B60
	inline void SET_ENTITY_RECORDS_COLLISIONS() { call::InvokeVoid( 0xA209FC5638E6AE66 ); } // inline
	inline void _0x9FBD092A5F0B2ED2( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9FBD092A5F0B2ED2, p0, p1 ); } // call 0x143C26130
	inline void _0x1490BD4CB4A1F498( const Guid & p0, void * p1, void * p2, void * p3, void * p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0x1490BD4CB4A1F498, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x140350170
	inline void _SET_ENTITY_ROTATION_PARALLEL_TO_LINE( const Guid & p0, const Vec3 & p1, const Vec3 & p2, bool p3 ) { call::InvokeVoid( 0xAC03F3022BA44764, p0, p1, p2, p3 ); } // call 0x143C25EC0
	inline void SET_ENTITY_ROTATION( const Guid & p0, const Vec3 & p1, int p2, bool p3 ) { call::InvokeVoid( 0x0121BBE16337CEB2, p0, p1, p2, p3 ); } // call 0x143C25B40
	inline void SET_ENTITY_SHOULD_FREEZE_WAITING_ON_COLLISION( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x09FD360B8BF34B0C, p0, p1 ); } // call 0x1420831B0
	inline void _0x3301ED661ADF9363( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x3301ED661ADF9363, p0, p1 ); } // call 0x143C25A70
	inline void _SET_ENTITY_THREAT_TIER( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x734164F8B4BC9453, p0, p1, p2 ); } // call 0x140350170
	inline void _0x618BFCE29642D86F( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x618BFCE29642D86F, p0, p1, p2 ); } // call 0x145BBA090
	inline void SET_ENTITY_VELOCITY( const Guid & p0, const Vec3 & p1 ) { call::InvokeVoid( 0x91692E90E3664484, p0, p1 ); } // call 0x145DAA7E0
	inline void SET_ENTITY_VISIBLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x37B27ED0E86B4B03, p0, p1 ); } // call 0x143C259A0
	inline void _0xAD448C4FA59E71C8( int p0, int p1 ) { call::InvokeVoid( 0xAD448C4FA59E71C8, p0, p1 ); } // call 0x143C25990
	inline void _0xFC0CDB7461436D3E( int p0, void * p1 ) { call::InvokeVoid( 0xFC0CDB7461436D3E, p0, p1 ); } // call 0x143C25980
	inline void _0x4390F967CB756C77( int p0, int p1 ) { call::InvokeVoid( 0x4390F967CB756C77, p0, p1 ); } // call 0x143C25970
	inline void _SET_EVENT_TRACKER_FOR_PED( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xC2C39DAF44E1BE22, p0, p1, p2 ); } // call 0x143C258E0
	inline void _0x6DDF1206165E7BFC( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x6DDF1206165E7BFC, p0, p1 ); } // call 0x143C25640
	inline void _0x11F70E936A5BD8C4( const Guid & p0, void * p1, int p2, int p3 ) { call::InvokeVoid( 0x11F70E936A5BD8C4, p0, p1, p2, p3 ); } // call 0x143C25270
	inline void _0xBB220F6518A9D70E( const Guid & p0, int p1, const Guid & p2, int p3, int p4, int p5, float p6, int p7 ) { call::InvokeVoid( 0xBB220F6518A9D70E, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x143C250A0
	inline void _0x94A74E5AE05FE832( int p0 ) { call::InvokeVoid( 0x94A74E5AE05FE832, p0 ); } // call 0x143C25090
	inline void _0xC3939178C5E11AA9( int p0 ) { call::InvokeVoid( 0xC3939178C5E11AA9, p0 ); } // call 0x143C25080
	inline void _0xC6C58556C9D87144( int p0 ) { call::InvokeVoid( 0xC6C58556C9D87144, p0 ); } // call 0x143C25070
	inline void _0xE43A0FAFD2A6321A( float p0 ) { call::InvokeVoid( 0xE43A0FAFD2A6321A, p0 ); } // call 0x143C25060
	inline void _0x052867662CC3A791( int p0 ) { call::InvokeVoid( 0x052867662CC3A791, p0 ); } // call 0x1459A0E20
	inline void _0xD770CEF9B796C4AF( const Guid & p0, bool p1, const Guid & p2 ) { call::InvokeVoid( 0xD770CEF9B796C4AF, p0, p1, p2 ); } // call 0x143C25010
	inline void _0x38C4A028FEB899A0( const Guid & p0, int p1 ) { call::InvokeVoid( 0x38C4A028FEB899A0, p0, p1 ); } // call 0x143C24ED0
	inline void _SET_LIGHTS_COLOR_FOR_ENTITY( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x9DD690B6913D5986, p0, p1, p2, p3 ); } // call 0x143C24DC0
	inline void _0xD8D86CF6ABAE9BD1( int p0, int p1 ) { call::InvokeVoid( 0xD8D86CF6ABAE9BD1, p0, p1 ); } // call 0x143C24DB0
	inline void _SET_LIGHTS_INTENSITY_FOR_ENTITY( const Guid & p0, float p1 ) { call::InvokeVoid( 0x53A80D1BF83F0785, p0, p1 ); } // call 0x143C24CF0
	inline void _0x448FEFF7E78952C7( const Guid & p0, float p1 ) { call::InvokeVoid( 0x448FEFF7E78952C7, p0, p1 ); } // call 0x143C24C30
	inline void _0xDB504285E131FEF9( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0xDB504285E131FEF9, p0, p1, p2 ); } // call 0x143C24BD0
	inline void _0x65813967860DE210( const Guid & p0, int p1 ) { call::InvokeVoid( 0x65813967860DE210, p0, p1 ); } // call 0x143C24B40
	inline void _SET_ENTITY_LOCKON_POINT_OFFSET( const Guid & p0, const Vec3 & p1 ) { call::InvokeVoid( 0x46014ACA5080CF66, p0, p1 ); } // call 0x140350170
	inline void _0x9F697509DF5DBD25( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x9F697509DF5DBD25, p0, p1 ); } // call 0x143C24AB0
	inline void _0xBC2126ECAD47C890( int p0, void * p1 ) { call::InvokeVoid( 0xBC2126ECAD47C890, p0, p1 ); } // call 0x143C24AA0
	inline void _0xA07CFB5742F38176( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xA07CFB5742F38176, p0, p1, p2 ); } // call 0x143C24A90
	inline void _SET_MATERIAL_FILL_LEVEL_FOR_ENTITY( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x4D610E569969AA00, p0, p1, p2, p3 ); } // call 0x143C249E0
	inline void _0x81DAE8386FD92B07( const Guid & p0, int p1, int p2, const Guid & p3 ) { call::InvokeVoid( 0x81DAE8386FD92B07, p0, p1, p2, p3 ); } // call 0x143C24930
	inline void SET_NIGHTVISION( bool p0 ) { call::InvokeVoid( 0x2F40D851A5AE175E, p0 ); } // call 0x143C248E0
	inline void SET_PARTICLE_FX_OVERRIDE( int p0, int p1 ) { call::InvokeVoid( 0x6163816A418EE5E9, p0, p1 ); } // call 0x143C248B0
	inline void _0xCA1DD9726ADFE8A4( const Guid & p0, int p1 ) { call::InvokeVoid( 0xCA1DD9726ADFE8A4, p0, p1 ); } // call 0x143C24870
	inline void _0x21A3A4042A77F3DC() { call::InvokeVoid( 0x21A3A4042A77F3DC ); } // call 0x143C24860
	inline void _0x5AABB75840D3E886( int p0, void * p1, void * p2, void * p3, void * p4, int p5, int p6, bool p7 ) { call::InvokeVoid( 0x5AABB75840D3E886, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x143C246E0
	inline void _0x2A600D742A318BD9( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2A600D742A318BD9, p0, p1 ); } // call 0x143C24650
	inline void _0x4A6560C618A11572( const Guid & p0, const Guid & p1, bool p2, float p3, int p4 ) { call::InvokeVoid( 0x4A6560C618A11572, p0, p1, p2, p3, p4 ); } // call 0x143C242A0
	inline void _0xCA831A2D6C5430B0( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xCA831A2D6C5430B0, p0, p1 ); } // call 0x143C241B0
	inline void _0x0AFE63CD19E102C4( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0AFE63CD19E102C4, p0, p1 ); } // call 0x143C240C0
	inline void _0x83CD1CF74C1DBDBA( int p0, int p1 ) { call::InvokeVoid( 0x83CD1CF74C1DBDBA, p0, p1 ); } // call 0x143C240B0
	inline void _0x6EE1E720B7892B16( int p0, bool p1 ) { call::InvokeVoid( 0x6EE1E720B7892B16, p0, p1 ); } // call 0x143C24050
	inline void _0x1BBEB270B8C1C77B( int p0, int p1 ) { call::InvokeVoid( 0x1BBEB270B8C1C77B, p0, p1 ); } // call 0x143C24040
	inline void _0x3DC7ED18A4717EB2( int p0, bool p1 ) { call::InvokeVoid( 0x3DC7ED18A4717EB2, p0, p1 ); } // call 0x143C24030
	inline void _0xBA22CF0CD6185A91( int p0, int p1 ) { call::InvokeVoid( 0xBA22CF0CD6185A91, p0, p1 ); } // call 0x143C24020
	inline void _0x8D895E22CC55EBB1( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x8D895E22CC55EBB1, p0, p1 ); } // call 0x143C23F40
	inline void SET_SCRIPT_GFX_DRAW_ORDER( int p0 ) { call::InvokeVoid( 0xE374C7EB303387C6, p0 ); } // call 0x143C23EE0
	inline void _0xA639BE0BAF3CDDB1( void * p0 ) { call::InvokeVoid( 0xA639BE0BAF3CDDB1, p0 ); } // call 0x143C23E70
	inline void _0x4216A58F72734BD2( float p0 ) { call::InvokeVoid( 0x4216A58F72734BD2, p0 ); } // call 0x143C23E60
	inline void _0xBA025254EF860BBA( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xBA025254EF860BBA, p0, p1, p2 ); } // call 0x143C23E50
	inline void _0xE2BC8358B4D4E576( float p0 ) { call::InvokeVoid( 0xE2BC8358B4D4E576, p0 ); } // call 0x143C23E40
	inline void _0x4B19141A09177B76( const Guid & p0, int p1 ) { call::InvokeVoid( 0x4B19141A09177B76, p0, p1 ); } // call 0x140350170
	inline void _0x444E2D56C3138C38( const Guid & p0, int p1 ) { call::InvokeVoid( 0x444E2D56C3138C38, p0, p1 ); } // call 0x140350170
	inline void _0xE6A2A7B65BB06E72( const Guid & p0, int p1, bool p2, int p3, int p4, int p5, int p6, int p7, int p8, int p9, int p10 ) { call::InvokeVoid( 0xE6A2A7B65BB06E72, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x143C237D0
	inline void _0xF109D710F4ED27E7( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xF109D710F4ED27E7, p0, p1, p2 ); } // call 0x143C23750
	inline void _0x36F111084DF563F4( int p0, int p1, bool p2, int p3 ) { call::InvokeVoid( 0x36F111084DF563F4, p0, p1, p2, p3 ); } // call 0x143C23740
	inline void _0xE2FA57BA011ABD92( bool p0 ) { call::InvokeVoid( 0xE2FA57BA011ABD92, p0 ); } // call 0x143C23730
	inline void _0xA88D9297C4D9358E( int p0, int p1 ) { call::InvokeVoid( 0xA88D9297C4D9358E, p0, p1 ); } // call 0x143C23720
	inline void _0x1D7FBA4C5BE761AA( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x1D7FBA4C5BE761AA, p0, p1, p2 ); } // call 0x143C23710
	inline void _0x8B744E64C8395EDC( int p0, bool p1 ) { call::InvokeVoid( 0x8B744E64C8395EDC, p0, p1 ); } // call 0x143C23700
	inline void _0xC9A1158E603136A2( bool p0 ) { call::InvokeVoid( 0xC9A1158E603136A2, p0 ); } // call 0x143C236B0
	inline void _0xDF6B189FEBC2F881( int p0 ) { call::InvokeVoid( 0xDF6B189FEBC2F881, p0 ); } // call 0x143C23680
	inline void SET_TIMECYCLE_MODIFIER_STRENGTH( float p0 ) { call::InvokeVoid( 0x3AB3C0C80248B363, p0 ); } // call 0x143C23670
	inline void _0x7DFC3475D2052D4E( int p0, int p1, int p2 ) { call::InvokeVoid( 0x7DFC3475D2052D4E, p0, p1, p2 ); } // call 0x143C23660
	inline void _0x77949F0967B23000( int p0, int p1 ) { call::InvokeVoid( 0x77949F0967B23000, p0, p1 ); } // call 0x143C23650
	inline void _0x2182A6CDBAE7E971( void * p0, bool p1 ) { call::InvokeVoid( 0x2182A6CDBAE7E971, p0, p1 ); } // call 0x143C23500
	inline void _0xDDEAD1843B42BA2C( int p0, int p1 ) { call::InvokeVoid( 0xDDEAD1843B42BA2C, p0, p1 ); } // call 0x141BBD1E0
	inline void SET_TRACKED_POINT_INFO( int p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0xBFB2B0D309025C2B, p0, p1, p2 ); } // call 0x1420830A0
	inline void SET_ENTITY_TRAFFICLIGHT_OVERRIDE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB47B9FED1E77D95E, p0, p1 ); } // call 0x143C234B0
	inline void SET_TRANSITION_OUT_OF_TIMECYCLE_MODIFIER( float p0 ) { call::InvokeVoid( 0xDF26AA2B44938F80, p0 ); } // call 0x1459872B0
	inline void SET_TRANSITION_TIMECYCLE_MODIFIER( int p0, float p1 ) { call::InvokeVoid( 0x0B7E27F3006D85F6, p0, p1 ); } // call 0x143C234A0
	inline void SET_PARTICLE_FX_NON_LOOPED_ALPHA( float p0 ) { call::InvokeVoid( 0x58FD9315175CA6C7, p0 ); } // call 0x143C23490
	inline void SET_PARTICLE_FX_NON_LOOPED_COLOUR( float p0, float p1, float p2 ) { call::InvokeVoid( 0x9A885CA49F47A412, p0, p1, p2 ); } // call 0x143C23480
	inline void _0x0AD4C346F4CD486B( int p0, float p1 ) { call::InvokeVoid( 0x0AD4C346F4CD486B, p0, p1 ); } // call 0x143C23470
	inline void _0x54F8BB06CCFEB1E8( int p0, int p1 ) { call::InvokeVoid( 0x54F8BB06CCFEB1E8, p0, p1 ); } // call 0x143C23420
	inline void _0xDA0EE192961DB6EA( int p0, int p1 ) { call::InvokeVoid( 0xDA0EE192961DB6EA, p0, p1 ); } // call 0x143C23410
	inline void _0x992FCF3F04AF2EBD( int p0, int p1, const Guid & p2, const Guid & p3, const Guid & p4, float p5, float p6, float p7, int p8 ) { call::InvokeVoid( 0x992FCF3F04AF2EBD, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x143C23310
	inline void SET_WAIT_FOR_COLLISIONS_BEFORE_PROBE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xC556D3E2BE065033, p0, p1 ); } // call 0x145B3E030
	inline void SET_SKIDMARK_RANGE_SCALE( float p0 ) { call::InvokeVoid( 0xF0738B2F5AC37282, p0 ); } // call 0x143C232C0
	inline void _0x489EE2373C24DB9B( const Guid & p0, int p1 ) { call::InvokeVoid( 0x489EE2373C24DB9B, p0, p1 ); } // call 0x1458CE420
	inline void _0xD26887942AEDDDC6( const Guid & p0 ) { call::InvokeVoid( 0xD26887942AEDDDC6, p0 ); } // call 0x143C23290
	inline void _0x86F7B27E53A30C34( const Guid & p0, int p1 ) { call::InvokeVoid( 0x86F7B27E53A30C34, p0, p1 ); } // call 0x140350170
	inline void _0xBF35B4D438C3A2A1( int p0, bool p1 ) { call::InvokeVoid( 0xBF35B4D438C3A2A1, p0, p1 ); } // call 0x143C23250
	inline void _0x5A8659E2BE07757A( float p0 ) { call::InvokeVoid( 0x5A8659E2BE07757A, p0 ); } // call 0x143C23240
	inline void START_ENTITY_FIRE( const Guid & p0, float p1, int p2, int p3 ) { call::InvokeVoid( 0x5BB297DD3B238BE7, p0, p1, p2, p3 ); } // call 0x140350170
	inline void START_PETROL_TRAIL_DECALS( int p0, float p1 ) { call::InvokeVoid( 0xAFB0FFCEB90DB929, p0, p1 ); } // call 0x143C23140
	inline int START_PARTICLE_FX_LOOPED_AT_COORD( int p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5, int p6, void * p7, int p8 ) { return call::Invoke<int>( 0x98DF1D7AC33CD18C, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x143C230B0
	inline int _0x4F8D9BFB6F7973B3( int p0, const Guid & p1, int p2, const Guid & p3, const Guid & p4, float p5, int p6, int p7, int p8, void * p9, int p10 ) { return call::Invoke<int>( 0x4F8D9BFB6F7973B3, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x143C23010
	inline int _0x5841BD5608DDAE5F( int p0, const Guid & p1, const Guid & p2, const Guid & p3, float p4, int p5, int p6, int p7, void * p8, int p9 ) { return call::Invoke<int>( 0x5841BD5608DDAE5F, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x143C22E40
	inline int START_SCRIPT_FIRE( const Guid & p0, float p1, void * p2, float p3, int p4 ) { return call::Invoke<int>( 0xFBAFC777947C9E81, p0, p1, p2, p3, p4 ); } // call 0x143C22D80
	inline void _0x08FF8E6019BAF963( float p0 ) { call::InvokeVoid( 0x08FF8E6019BAF963, p0 ); } // call 0x143C22D30
	inline void _0x4099BB3CF947ADCE( void * p0 ) { call::InvokeVoid( 0x4099BB3CF947ADCE, p0 ); } // call 0x143C22860
	inline int _0x9608BA7361EBD265( int p0 ) { return call::Invoke<int>( 0x9608BA7361EBD265, p0 ); } // call 0x143C22850
	inline int _0xFBD63755D7BFF6D3() { return call::Invoke<int>( 0xFBD63755D7BFF6D3 ); } // call 0x143C22840
	inline int _0x3A44BF3B9E8247F2( int p0, bool p1 ) { return call::Invoke<int>( 0x3A44BF3B9E8247F2, p0, p1 ); } // call 0x143C22800
	inline void _ANIMPOSTFX_STOP_TAG( int p0 ) { call::InvokeVoid( 0xABE54678528B3DD5, p0 ); } // call 0x143C227F0
	inline void ANIMPOSTFX_STOP_ALL() { call::InvokeVoid( 0xB39B02DE99A9F5F2 ); } // call 0x145C3B150
	inline void _ANIMPOSTFX_STOP_STACKHASH_POSTFX( int p0 ) { call::InvokeVoid( 0x0A91EC79125A3413, p0 ); } // call 0x143C227E0
	inline void _0x2A7CF556B27DD496( int p0 ) { call::InvokeVoid( 0x2A7CF556B27DD496, p0 ); } // call 0x1414A5E50
	inline void STOP_ENTITY_ANIM( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x79216EA6879A6E26, p0, p1, p2, p3 ); } // call 0x143C22710
	inline void STOP_ENTITY_FIRE( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x3BF3E1677C6F8AE2, p0, p1, p2 ); } // call 0x143C226A0
	inline void STOP_FIRE_IN_RANGE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x42BDE8F724C70DB8, p0, p1 ); } // call 0x143C225D0
	inline void STOP_PARTICLE_FX_LOOPED( int p0 ) { call::InvokeVoid( 0xF774ECC4DD68F0C5, p0 ); } // call 0x143C22590
	inline void _0xFD65655FBAC675BE( int p0 ) { call::InvokeVoid( 0xFD65655FBAC675BE, p0 ); } // call 0x143C22560
	inline bool _0xD63B41849A1396D8() { return call::Invoke<int>( 0xD63B41849A1396D8 ) != 0; } // call 0x14587B2F0
	inline bool _0xECEBA71714785DB6( int p0 ) { return call::Invoke<int>( 0xECEBA71714785DB6, p0 ) != 0; } // call 0x143C22550
	inline void * _0x85F32F00ECA27047( int p0 ) { return call::Invoke<void *>( 0x85F32F00ECA27047, p0 ); } // call 0x143C22540
	inline bool _0x07F7AC553636FE1F( int p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x07F7AC553636FE1F, p0, p1, p2 ) != 0; } // call 0x143C224B0
	inline bool _0x50A8836310CB8585( int p0 ) { return call::Invoke<int>( 0x50A8836310CB8585, p0 ) != 0; } // call 0x143C224A0
	inline void _0xAC6DFA7D490B7DAE() { call::InvokeVoid( 0xAC6DFA7D490B7DAE ); } // call 0x143C22490
	inline void SUPPRESS_SHOCKING_EVENTS_NEXT_FRAME() { call::InvokeVoid( 0xB1B1B1967B66B052 ); } // call 0x143C22480
	inline void _0x7147E84E70E04AF7( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7147E84E70E04AF7, p0, p1 ); } // call 0x143C22370
	inline int _0xAEF262DAD70A4BA1( int p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5, int p6, void * p7, int p8 ) { return call::Invoke<int>( 0xAEF262DAD70A4BA1, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x143C222E0, always 0
	inline int _0x57CE79C1E5D77DA6( int p0, const Guid & p1, int p2, const Guid & p3, const Guid & p4, float p5, int p6, int p7, int p8, void * p9, int p10 ) { return call::Invoke<int>( 0x57CE79C1E5D77DA6, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x143C22240, always 0
	inline int _0xECCBF9DEA3198DF7( int p0, const Guid & p1, const Guid & p2, const Guid & p3, float p4, int p5, int p6, int p7, void * p8, int p9 ) { return call::Invoke<int>( 0xECCBF9DEA3198DF7, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x143C22040, always 0
	inline void _UNPIN_MAP_ENTITY( int p0 ) { call::InvokeVoid( 0xC812A8A62D46387A, p0 ); } // call 0x143C22000
	inline void _0xE742272164C8B8F5( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0xE742272164C8B8F5, p0, p1, p2 ); } // call 0x140350170
	inline void _0x82DF070BC4BF6B97( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x82DF070BC4BF6B97, p0, p1, p2 ); } // call 0x140350170
	inline void _0xBB7010A275BFF591( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0xBB7010A275BFF591, p0, p1, p2 ); } // call 0x143C21D70
	inline void _0x242E33FEE038FB77( const Guid & p0, int p1 ) { call::InvokeVoid( 0x242E33FEE038FB77, p0, p1 ); } // call 0x143C21D20
	inline void UI3DSCENE_CLEAR_PATCHED_DATA() { call::InvokeVoid( 0x7FD1CCEAE434BF6D ); } // call 0x143C21CA0
	inline bool _0x6033F30EB6812EBD( const Guid & p0 ) { return call::Invoke<int>( 0x6033F30EB6812EBD, p0 ) != 0; } // call 0x143C21C10
	inline bool _0x24043B60EEECCDDF( int p0 ) { return call::Invoke<int>( 0x24043B60EEECCDDF, p0 ) != 0; } // call 0x145852AB0
	inline bool _0xB385BE27CFC70B7A( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xB385BE27CFC70B7A, p0, p1, p2 ) != 0; } // call 0x140350170
	inline bool _0xE309B60C1D5C5EFE( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xE309B60C1D5C5EFE, p0, p1, p2 ) != 0; } // call 0x143C21AE0
	inline bool _0x8355B9036B837360( void * p0, int p1, int p2 ) { return call::Invoke<int>( 0x8355B9036B837360, p0, p1, p2 ) != 0; } // call 0x143C21A90
	inline int _0x8322B5196D98C143( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x8322B5196D98C143, p0, p1, p2 ); } // call 0x140350170, always 1
	inline void SET_PARTICLE_FX_LOOPED_ALPHA( int p0, float p1 ) { call::InvokeVoid( 0xDCB08FAB77879189, p0, p1 ); } // call 0x143C21A70
	inline void SET_PARTICLE_FX_LOOPED_COLOUR( int p0, float p1, float p2, float p3 ) { call::InvokeVoid( 0x9E39EF33DC678603, p0, p1, p2, p3 ); } // call 0x143C21A40
	inline void _0x0D96F281DFAF76C5( int p0, bool p1, const Guid & p2 ) { call::InvokeVoid( 0x0D96F281DFAF76C5, p0, p1, p2 ); } // call 0x143C21A20
	inline void SET_PARTICLE_FX_LOOPED_EVOLUTION( int p0, int p1, float p2 ) { call::InvokeVoid( 0x4F05327FC98B0C76, p0, p1, p2 ); } // call 0x143C21A10
	inline void SET_PARTICLE_FX_LOOPED_FAR_CLIP_DIST( int p0, float p1 ) { call::InvokeVoid( 0x25F5285564FB2B8E, p0, p1 ); } // call 0x143C21A00
	inline void _0xB1E7B22CB8441C23( int p0, bool p1, bool p2, const Guid & p3, void * p4 ) { call::InvokeVoid( 0xB1E7B22CB8441C23, p0, p1, p2, p3, p4 ); } // call 0x143C219D0
	inline void SET_PARTICLE_FX_LOOPED_OFFSETS( int p0, const Guid & p1, const Vec3 & p2 ) { call::InvokeVoid( 0x36B017C42C5B56A0, p0, p1, p2 ); } // call 0x143C219A0
	inline void SET_PARTICLE_FX_LOOPED_SCALE( int p0, float p1 ) { call::InvokeVoid( 0x672F6C48E561E3F2, p0, p1 ); } // call 0x143C21990
	inline void USE_FOOTSTEP_SCRIPT_SWEETENERS( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xAE2EBD5AE0226149, p0, p1, p2 ); } // call 0x140350170
	inline void _0xA199544B1C8095C8( void * p0, const Guid & p1, const Guid & p2, float p3, float p4, float p5 ) { call::InvokeVoid( 0xA199544B1C8095C8, p0, p1, p2, p3, p4, p5 ); } // call 0x143C217C0
	inline void _0xC98DB4FF5D1D01DF( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0xC98DB4FF5D1D01DF, p0, p1, p2 ); } // call 0x140350170
	inline void USE_PARTICLE_FX_ASSET( int p0 ) { call::InvokeVoid( 0x3DCB22ED5EF24F80, p0 ); } // call 0x143C21790
	inline bool _0xD02B687D871EB9E6( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xD02B687D871EB9E6, p0, p1, p2 ) != 0; } // call 0x140350170
	inline void WASH_DECALS_FROM_VEHICLE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x4DBA312A4981EA48, p0, p1 ); } // call 0x143C216E0
	inline void WASH_DECALS_IN_RANGE( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0xA46CA2766B1A6B7D, p0, p1, p2 ); } // call 0x143C216B0
	inline bool WOULD_ENTITY_BE_OCCLUDED( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x6C00D67ECAB9054D, p0, p1 ) != 0; } // call 0x141DC2AE0
	inline void _0x8BB3AB79D08FB71F( int p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x8BB3AB79D08FB71F, p0, p1, p2, p3 ); } // call 0x143C216A0
	inline void _0x4C47CBFF01301B5A( int p0 ) { call::InvokeVoid( 0x4C47CBFF01301B5A, p0 ); } // call 0x143C21630
	inline void _0xEB259A73699446F5( int p0, int p1, int p2, int p3, int p4, bool p5, float p6, int p7 ) { call::InvokeVoid( 0xEB259A73699446F5, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x143C21550
	inline bool _0x8D0258883745CB4F( int p0, void * p1 ) { return call::Invoke<int>( 0x8D0258883745CB4F, p0, p1 ) != 0; } // call 0x143C214B0
	inline bool _0xD83ECC83805F6A82( int p0, int p1 ) { return call::Invoke<int>( 0xD83ECC83805F6A82, p0, p1 ) != 0; } // call 0x1416FE590
	inline bool _0x12E3B40F13CFCC30( int p0, const Guid & p1, bool p2, bool p3, int p4 ) { return call::Invoke<int>( 0x12E3B40F13CFCC30, p0, p1, p2, p3, p4 ) != 0; } // call 0x143C21340
	inline bool _0x4A67294CC5D220DF( int p0, const Guid & p1, const Guid & p2, bool p3, int p4, int p5 ) { return call::Invoke<int>( 0x4A67294CC5D220DF, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x1418B3180
	inline void _0x7B2271320C996713( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x7B2271320C996713, p0, p1, p2 ); } // call 0x143C21300
	inline void _0x36D9BB332F527F59( int p0 ) { call::InvokeVoid( 0x36D9BB332F527F59, p0 ); } // call 0x143C210D0
	inline void _0x21E712425D4C26DC( int p0 ) { call::InvokeVoid( 0x21E712425D4C26DC, p0 ); } // call 0x143C210B0
	inline void _0x09E3FC0CC35714E5( int p0, int p1 ) { call::InvokeVoid( 0x09E3FC0CC35714E5, p0, p1 ); } // call 0x143C20D70
	inline void _0x56A85F0636EC3719( int p0 ) { call::InvokeVoid( 0x56A85F0636EC3719, p0 ); } // call 0x143C20D50
	inline void _0xF9E01EE54ADFE622( int p0, void * p1 ) { call::InvokeVoid( 0xF9E01EE54ADFE622, p0, p1 ); } // call 0x14164BB40
	inline int _0x3B648C6FCA9BB8DD( int p0, void * p1 ) { return call::Invoke<int>( 0x3B648C6FCA9BB8DD, p0, p1 ); } // call 0x143C20CF0
	inline bool _0x2C7BE5A3FA68CDEF( int p0, bool p1 ) { return call::Invoke<int>( 0x2C7BE5A3FA68CDEF, p0, p1 ) != 0; } // call 0x143C20CB0
	inline void _0x970900E5BAE85721( int p0 ) { call::InvokeVoid( 0x970900E5BAE85721, p0 ); } // call 0x143C20C60
	inline void _0x9742203B2FF3D67C( int p0, int p1 ) { call::InvokeVoid( 0x9742203B2FF3D67C, p0, p1 ); } // call 0x143C20C30
	inline void _0xBB645630B481D399( int p0, bool p1 ) { call::InvokeVoid( 0xBB645630B481D399, p0, p1 ); } // call 0x143C20BE0
	inline void _0xED7D18ACFB48139F( int p0 ) { call::InvokeVoid( 0xED7D18ACFB48139F, p0 ); } // call 0x143C20BD0
	inline void _0x4DF095208267EDC3( int p0 ) { call::InvokeVoid( 0x4DF095208267EDC3, p0 ); } // call 0x143C20B90
	inline void _0x912443527F91A3A9( int p0, int p1 ) { call::InvokeVoid( 0x912443527F91A3A9, p0, p1 ); } // call 0x143C20B50
	inline int _0xDF64CD687F057374( void * p0 ) { return call::Invoke<int>( 0xDF64CD687F057374, p0 ); } // call 0x145DAA6D0
	inline void * _0xC362C39E29C959CE( int p0, float p1, int p2, const Guid & p3, void * p4, void * p5, int p6 ) { return call::Invoke<void *>( 0xC362C39E29C959CE, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145BD02C0
	inline int _0x48E254F24539F00A( const Guid & p0 ) { return call::Invoke<int>( 0x48E254F24539F00A, p0 ); } // call 0x143C207D0
	inline bool _0x1A48DC6DBBEB4543( void * p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5, int p6, void * p7 ) { return call::Invoke<int>( 0x1A48DC6DBBEB4543, p0, p1, p2, p3, p4, p5, p6, p7 ) != 0; } // call 0x145C042E0
	inline void _0xB893D960C3B34F20() { call::InvokeVoid( 0xB893D960C3B34F20 ); } // call 0x143C20610
	inline void _0xB3F14DF572966FCA() { call::InvokeVoid( 0xB3F14DF572966FCA ); } // call 0x143C20600
	inline int _0xD27A19DCD53DA5DB( int p0 ) { return call::Invoke<int>( 0xD27A19DCD53DA5DB, p0 ); } // call 0x141027D70
	inline int _0x57231A401EEB48B5( int p0, void * p1 ) { return call::Invoke<int>( 0x57231A401EEB48B5, p0, p1 ); } // call 0x143C203B0
	inline float _0x53367505DC197C72( int p0 ) { return call::Invoke<float>( 0x53367505DC197C72, p0 ); } // call 0x143C20380
	inline bool _0x08A5D54B45F63C56( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x08A5D54B45F63C56, p0, p1, p2 ) != 0; } // call 0x143C202E0
	inline bool _0xDFE36C8616E5495D( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xDFE36C8616E5495D, p0, p1, p2 ) != 0; } // call 0x143C1FAB0
	inline bool _0x81EB895A8F9063D0( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x81EB895A8F9063D0, p0, p1, p2 ) != 0; } // call 0x14186BB20
	inline bool _0xE147135ADF6A01CF( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xE147135ADF6A01CF, p0, p1, p2 ) != 0; } // call 0x142083000
	inline bool _0xE519187503FADA24( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xE519187503FADA24, p0, p1, p2, p3 ) != 0; } // call 0x143C1F0D0
	inline bool _0x74D8C81302912328( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x74D8C81302912328, p0, p1, p2 ) != 0; } // call 0x143C1F030
	inline bool _0x6C016EBB332ED942( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x6C016EBB332ED942, p0, p1, p2 ) != 0; } // call 0x145DAA560
	inline float _0x8F093A0F13461EC2( int p0 ) { return call::Invoke<float>( 0x8F093A0F13461EC2, p0 ); } // call 0x142082FD0
	inline Guid _0x4AA9A66CA9376574( int p0 ) { return call::Invoke<Guid>( 0x4AA9A66CA9376574, p0 ); } // call 0x143C1EFA0
	inline Guid _0x454974AD8F840A43( int p0, const Guid & p1 ) { return call::Invoke<Guid>( 0x454974AD8F840A43, p0, p1 ); } // call 0x143C1EF60
	inline int _0x3E6850828449100F( int p0 ) { return call::Invoke<int>( 0x3E6850828449100F, p0 ); } // call 0x143C1EF30
	inline float _0x313893F4A8CE6F55( int p0 ) { return call::Invoke<float>( 0x313893F4A8CE6F55, p0 ); } // call 0x143C1EF00
	inline int _0x69E55D6C3357A17E( int p0 ) { return call::Invoke<int>( 0x69E55D6C3357A17E, p0 ); } // call 0x143C1EED0
	inline int _0xD14839772D837F40( int p0 ) { return call::Invoke<int>( 0xD14839772D837F40, p0 ); } // call 0x143C1EEB0
	inline int _0x13280013DA93A704( int p0 ) { return call::Invoke<int>( 0x13280013DA93A704, p0 ); } // call 0x145820400
	inline float _0x94EEF9AB986182A1( int p0 ) { return call::Invoke<float>( 0x94EEF9AB986182A1, p0 ); } // call 0x143C1EE80
	inline int _0x8D0C84EEE94B8C82( int p0 ) { return call::Invoke<int>( 0x8D0C84EEE94B8C82, p0 ); } // call 0x142082F30
	inline int _0x07DF407B3A0722FF( int p0 ) { return call::Invoke<int>( 0x07DF407B3A0722FF, p0 ); } // call 0x143C1EE60
	inline int _0x0F7C0675598327EC( int p0 ) { return call::Invoke<int>( 0x0F7C0675598327EC, p0 ); } // call 0x143C1EE40
	inline void _0xB2F58CB4F6B65D3B( int p0, void * p1 ) { call::InvokeVoid( 0xB2F58CB4F6B65D3B, p0, p1 ); } // call 0x143C1ED00
	inline int _0x17FA81CF6B917402( int p0 ) { return call::Invoke<int>( 0x17FA81CF6B917402, p0 ); } // call 0x143C1ECE0
	inline int _0x0915253D05EC4541( int p0 ) { return call::Invoke<int>( 0x0915253D05EC4541, p0 ); } // call 0x145DAA520
	inline Vec3 VI_GET_AREA_COORDS( int p0 ) { return call::Invoke<Vec3>( 0xF77F6F37AB9B41BA, p0 ); } // call 0x142082EF0
	inline bool _0xF4500707E601A433( int p0, int p1, const Guid & p2, void * p3 ) { return call::Invoke<int>( 0xF4500707E601A433, p0, p1, p2, p3 ) != 0; } // call 0x141912670
	inline void _0xD33A36F05720C2D7( int p0, const Guid & p1, int p2, void * p3 ) { call::InvokeVoid( 0xD33A36F05720C2D7, p0, p1, p2, p3 ); } // call 0x143C1E640
	inline int _0x85225889AB617288( int p0, void * p1 ) { return call::Invoke<int>( 0x85225889AB617288, p0, p1 ); } // call 0x143C1E540
	inline bool _0x6D433D5A67282592( int p0 ) { return call::Invoke<int>( 0x6D433D5A67282592, p0 ) != 0; } // call 0x143C1E530
	inline void _0xE383B9CDB834430B( int p0, int p1, bool p2, float p3, int p4, bool p5 ) { call::InvokeVoid( 0xE383B9CDB834430B, p0, p1, p2, p3, p4, p5 ); } // call 0x143C1E4D0
	inline void _0x5C92280F8C31EFBB( int p0, int p1, bool p2, float p3, int p4 ) { call::InvokeVoid( 0x5C92280F8C31EFBB, p0, p1, p2, p3, p4 ); } // call 0x143C1E470
	inline void _0x5AA9D48EB12EA410( int p0, int p1, bool p2, float p3, int p4 ) { call::InvokeVoid( 0x5AA9D48EB12EA410, p0, p1, p2, p3, p4 ); } // call 0x143C1E410
	inline void _0xC2C63EA7453EAD41( int p0, int p1, bool p2, float p3, int p4, bool p5 ) { call::InvokeVoid( 0xC2C63EA7453EAD41, p0, p1, p2, p3, p4, p5 ); } // call 0x143C1E3B0
	inline bool _0xCFC87BA6400A3F2D( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xCFC87BA6400A3F2D, p0, p1 ) != 0; } // call 0x140350170
	inline bool _0x692C9A9B3B0DACE6( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x692C9A9B3B0DACE6, p0, p1 ) != 0; } // call 0x140350170
	inline bool _0x7A6B9C85D0AEC247( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x7A6B9C85D0AEC247, p0, p1, p2 ) != 0; } // call 0x143C1E3A0
	inline bool _0x02A538AE86A73FC5( int p0, int p1 ) { return call::Invoke<int>( 0x02A538AE86A73FC5, p0, p1 ) != 0; } // call 0x143C1E330
	inline bool VI_IS_POINT_IN_AREA( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x0EC7D28323E8FF56, p0, p1 ) != 0; } // call 0x143C1E2F0
	inline bool _0x7191C011FD1040FD( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x7191C011FD1040FD, p0, p1, p2 ) != 0; } // call 0x143C1E150
	inline void _0x51F5238905C9A639( int p0, float p1 ) { call::InvokeVoid( 0x51F5238905C9A639, p0, p1 ); } // call 0x143C1E120
	inline bool _0x099EECD180E7F9E9( const Guid & p0, float p1, int p2, void * p3 ) { return call::Invoke<int>( 0x099EECD180E7F9E9, p0, p1, p2, p3 ) != 0; } // call 0x142082C90
	inline void _0x6C8431D01F4F5EDA( int p0 ) { call::InvokeVoid( 0x6C8431D01F4F5EDA, p0 ); } // call 0x143C1E040
	inline void _0x9347F6ECD4C10884( int p0, int p1, float p2, int p3, float p4, float p5, float p6 ) { call::InvokeVoid( 0x9347F6ECD4C10884, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C1DEA0
	inline void _0x73AF5F856B551240( int p0, const Guid & p1, float p2, int p3, float p4, float p5, float p6 ) { call::InvokeVoid( 0x73AF5F856B551240, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143C1DDC0
	inline void _0x5620AB87BC663474( int p0 ) { call::InvokeVoid( 0x5620AB87BC663474, p0 ); } // call 0x143C1DCC0
	inline int _0x375442F85CEAD890( int p0 ) { return call::Invoke<int>( 0x375442F85CEAD890, p0 ); } // call 0x141397590, always 0
	inline void _0xE52EA7D1124F58AF( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xE52EA7D1124F58AF, p0, p1, p2 ); } // call 0x143C1DC90
	inline void _0x0888FECCDB7E6084( bool p0 ) { call::InvokeVoid( 0x0888FECCDB7E6084, p0 ); } // call 0x143C1DC60
	inline void _0xAFC818779E5946F7( int p0, bool p1 ) { call::InvokeVoid( 0xAFC818779E5946F7, p0, p1 ); } // call 0x145A2E890
	inline bool _0x91C24DBF39E12254( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x91C24DBF39E12254, p0, p1, p2 ) != 0; } // call 0x143C1D770
	inline bool _0xAF1936091C11044F( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xAF1936091C11044F, p0, p1, p2 ) != 0; } // call 0x143C1D280
	inline bool _0xB3A33482906E998C( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xB3A33482906E998C, p0, p1, p2 ) != 0; } // call 0x143C1CD10
	inline void _0xCAD100DE1C1D6C98( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xCAD100DE1C1D6C98, p0, p1, p2 ); } // call 0x143C1CCE0
	inline void _0xC40C9383829F8F61( int p0, bool p1 ) { call::InvokeVoid( 0xC40C9383829F8F61, p0, p1 ); } // call 0x143C1CC90
	inline void _0x634D7D8354291CC0( int p0, int p1 ) { call::InvokeVoid( 0x634D7D8354291CC0, p0, p1 ); } // call 0x143C1CC40
	inline void _0x82A28379F1D6C35F( int p0, bool p1 ) { call::InvokeVoid( 0x82A28379F1D6C35F, p0, p1 ); } // call 0x143C1CBF0
	inline void _0xF2B48E17ABB06A33( int p0, int p1 ) { call::InvokeVoid( 0xF2B48E17ABB06A33, p0, p1 ); } // call 0x143C1CB70
	inline void _0xBB4A9EAB2204A5D7( int p0, const Guid & p1 ) { call::InvokeVoid( 0xBB4A9EAB2204A5D7, p0, p1 ); } // call 0x143C1CB30
	inline void _0x8077C1877E7F2923( int p0, int p1 ) { call::InvokeVoid( 0x8077C1877E7F2923, p0, p1 ); } // call 0x143C1C990
	inline bool _0x14CD904C595AE9FD( int p0, void * p1 ) { return call::Invoke<int>( 0x14CD904C595AE9FD, p0, p1 ) != 0; } // call 0x143C1C570
	inline void _0x44237F5568BF8AB6( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x44237F5568BF8AB6, p0, p1, p2 ); } // call 0x143C1C540
	inline bool _0xB0584804833510A0( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xB0584804833510A0, p0, p1, p2 ) != 0; } // call 0x143C1C340
	inline void _0x3354F168955D6D0C( int p0, int p1 ) { call::InvokeVoid( 0x3354F168955D6D0C, p0, p1 ); } // call 0x143C1C310
	inline void _0xC8A7A7186CBCDE09( int p0 ) { call::InvokeVoid( 0xC8A7A7186CBCDE09, p0 ); } // call 0x143C1C2E0
	inline void _0x3CC4845128E435CF( int p0 ) { call::InvokeVoid( 0x3CC4845128E435CF, p0 ); } // call 0x143C1C290
	inline void _0x52A5345C81531C7F( int p0 ) { call::InvokeVoid( 0x52A5345C81531C7F, p0 ); } // call 0x143C1C240
	inline void _0x7BC0BE6506CAE7AA( int p0, const Guid & p1 ) { call::InvokeVoid( 0x7BC0BE6506CAE7AA, p0, p1 ); } // call 0x143C1C1C0
	inline int _0x05DB53CE80F94EE6( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x05DB53CE80F94EE6, p0, p1 ); } // call 0x140350170
	inline void _0x61DEA2C9752A9062( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x61DEA2C9752A9062, p0, p1 ); } // call 0x143C1C010
	inline void * _0xCA2799013784FA60( int p0 ) { return call::Invoke<void *>( 0xCA2799013784FA60, p0 ); } // call 0x143C1C000
	inline int _0x9AB9EA8A6F0865EC( const Guid & p0 ) { return call::Invoke<int>( 0x9AB9EA8A6F0865EC, p0 ); } // call 0x145DAA490
	inline int _0x5637C66490F80792( const Guid & p0, int p1, const Guid & p2, void * p3 ) { return call::Invoke<int>( 0x5637C66490F80792, p0, p1, p2, p3 ); } // call 0x142082660
	inline int _0xB649EB465F68C63D( int p0 ) { return call::Invoke<int>( 0xB649EB465F68C63D, p0 ); } // call 0x143C1BFC0
	inline void * _0x08B4C7DCDAD55422( const Guid & p0, bool p1 ) { return call::Invoke<void *>( 0x08B4C7DCDAD55422, p0, p1 ); } // call 0x143C1BEC0
	inline int _0x6FA1A1E83DD2C8BE( const Guid & p0, int p1, const Guid & p2, void * p3 ) { return call::Invoke<int>( 0x6FA1A1E83DD2C8BE, p0, p1, p2, p3 ); } // call 0x141DCCDE0
	inline bool _0xB508B6766FBBCC27( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xB508B6766FBBCC27, p0, p1, p2 ) != 0; } // call 0x142081F90
	inline int _0x1B177E3B8759EB29( const Guid & p0, int p1, const Guid & p2, void * p3 ) { return call::Invoke<int>( 0x1B177E3B8759EB29, p0, p1, p2, p3 ); } // call 0x145DAA150
	inline bool _0xFCFD91BD6D03E398( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xFCFD91BD6D03E398, p0, p1 ) != 0; } // call 0x143C1BBF0
	inline bool _0x15FA506FF1BA23FF( const Guid & p0, int p1, const Guid & p2, bool p3 ) { return call::Invoke<int>( 0x15FA506FF1BA23FF, p0, p1, p2, p3 ) != 0; } // call 0x140D36890
	inline bool _0xDF2317713B018019( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xDF2317713B018019, p0, p1 ) != 0; } // call 0x145DAA110
	inline bool _0x5AF525F1D06C8F78( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x5AF525F1D06C8F78, p0, p1 ) != 0; } // call 0x142081F50
	inline bool _0xB1753F84B3925BEB( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xB1753F84B3925BEB, p0, p1 ) != 0; } // call 0x140B1FF20
	inline bool _0x81FC72D73621E286( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x81FC72D73621E286, p0, p1 ) != 0; } // call 0x143C1BBD0
	inline void _0xCF65B110D1B61FD3( void * p0 ) { call::InvokeVoid( 0xCF65B110D1B61FD3, p0 ); } // call 0x143C1BBC0
	inline void _0x2979BE146454AA8E( void * p0 ) { call::InvokeVoid( 0x2979BE146454AA8E, p0 ); } // call 0x143C1BBB0
	inline void _0x624ADDE2767A798D( const Guid & p0 ) { call::InvokeVoid( 0x624ADDE2767A798D, p0 ); } // call 0x140350170
	inline void * _0x034AA91DFBAF133D( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<void *>( 0x034AA91DFBAF133D, p0, p1, p2 ); } // call 0x143C1B870
	inline void _0x26641DC33E7A3E2C( const Guid & p0, int p1 ) { call::InvokeVoid( 0x26641DC33E7A3E2C, p0, p1 ); } // call 0x143C1B820
	inline void _0xA3DD97FFE6B3D281( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA3DD97FFE6B3D281, p0, p1 ); } // call 0x143C1B760
	inline void _0x2353393EF86BDFC2( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x2353393EF86BDFC2, p0, p1, p2 ); } // call 0x143C1B680
	inline void _0xA5A37B524A8B714E( const Guid & p0, int p1, const Guid & p2, bool p3, int p4 ) { call::InvokeVoid( 0xA5A37B524A8B714E, p0, p1, p2, p3, p4 ); } // call 0x143C1B600
	inline void _0xC97EB5637561E5B9( void * p0 ) { call::InvokeVoid( 0xC97EB5637561E5B9, p0 ); } // call 0x143C1B5F0
	inline void _0x931FB9A64F52A3C5( void * p0 ) { call::InvokeVoid( 0x931FB9A64F52A3C5, p0 ); } // call 0x143C1B5E0
	inline void _0x45E5B9B501DFA9A8( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x45E5B9B501DFA9A8, p0, p1 ); } // call 0x143CEB0D0
	inline void _0xC9C018F36DC45F85( int p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xC9C018F36DC45F85, p0, p1, p2 ); } // call 0x143CEB090
	inline bool _0x415DC3BF59158479( int p0, int p1 ) { return call::Invoke<int>( 0x415DC3BF59158479, p0, p1 ) != 0; } // call 0x143CEB070
	inline void _0x5DCA159AAD62EEAB( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x5DCA159AAD62EEAB, p0, p1, p2 ); } // call 0x143CEB060
	inline void ADD_TO_CLOCK_TIME( int p0, int p1, int p2 ) { call::InvokeVoid( 0x88FE2CC95483DAE3, p0, p1, p2 ); } // call 0x143CEB050
	inline void _0x78887E27C51AC622( void * p0, int p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x78887E27C51AC622, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14208E0D0
	inline void _0x61BC3587F75FBDFC( int p0, int p1 ) { call::InvokeVoid( 0x61BC3587F75FBDFC, p0, p1 ); } // call 0x143CEB040
	inline void ADVANCE_CLOCK_TIME_TO( int p0, int p1, int p2 ) { call::InvokeVoid( 0x1772F4E2FE7B8AF5, p0, p1, p2 ); } // call 0x143CDE6E0
	inline void ALLOW_MOTION_BLUR_DECAY( int p0, bool p1 ) { call::InvokeVoid( 0xD1FA2EF6BD12A94F, p0, p1 ); } // call 0x143CEAFE0
	inline void _0xB7D41A12927A624F( void * p0, bool p1, bool p2 ) { call::InvokeVoid( 0xB7D41A12927A624F, p0, p1, p2 ); } // call 0x143CEAFA0
	inline void ATTACH_CAM_TO_ENTITY( int p0, const Guid & p1, const Guid & p2, bool p3 ) { call::InvokeVoid( 0x904F5A6D023F2080, p0, p1, p2, p3 ); } // call 0x143CEAEE0
	inline void ATTACH_CAM_TO_PED_BONE( int p0, const Guid & p1, int p2, const Guid & p3, int p4 ) { call::InvokeVoid( 0xB3FCDB35203E1B5B, p0, p1, p2, p3, p4 ); } // call 0x143CEAE10
	inline void _0x1E4CF9F600CCF782( int p0, const Guid & p1 ) { call::InvokeVoid( 0x1E4CF9F600CCF782, p0, p1 ); } // call 0x143CEADB0
	inline void _0x9649072BAF011119( int p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0x9649072BAF011119, p0, p1, p2 ); } // call 0x143CEAD50
	inline void * _0xE217F6D11336F48E( void * p0, void * p1, const Guid & p2 ) { return call::Invoke<void *>( 0xE217F6D11336F48E, p0, p1, p2 ); } // call 0x143CEAC10
	inline void _0xE18B647351886512( float p0, float p1, float p2, bool p3 ) { call::InvokeVoid( 0xE18B647351886512, p0, p1, p2, p3 ); } // call 0x143CEABF0
	inline void _0x9DE5429C2D9AB686( float p0, float p1, float p2 ) { call::InvokeVoid( 0x9DE5429C2D9AB686, p0, p1, p2 ); } // call 0x143CEABA0
	inline void _0x224E1DBA852E7778( float p0, float p1, bool p2 ) { call::InvokeVoid( 0x224E1DBA852E7778, p0, p1, p2 ); } // call 0x143CEAB80
	inline void _CAM_SET_GAMEPLAY_DIRECTOR_FLAG( bool p0 ) { call::InvokeVoid( 0xB1C4929E3F0CECF8, p0 ); } // call 0x145DAD9C0
	inline void _0x4A6B5CCCEFA7811A( bool p0 ) { call::InvokeVoid( 0x4A6B5CCCEFA7811A, p0 ); } // call 0x143CEAB60
	inline bool _0x2C61FA994B5D7377( int p0 ) { return call::Invoke<int>( 0x2C61FA994B5D7377, p0 ) != 0; } // call 0x143CEAB40
	inline void _0xCE14282DFE4FBBCE( int p0, float p1 ) { call::InvokeVoid( 0xCE14282DFE4FBBCE, p0, p1 ); } // call 0x143CEAAC0
	inline void _0xFF8B3ED722711A96( int p0, int p1 ) { call::InvokeVoid( 0xFF8B3ED722711A96, p0, p1 ); } // call 0x145AB1910
	inline void _0x33451AC70E83BC37( bool p0 ) { call::InvokeVoid( 0x33451AC70E83BC37, p0 ); } // call 0x143CEAA60
	inline void _0xFF8FFA4D56ABFA09( bool p0 ) { call::InvokeVoid( 0xFF8FFA4D56ABFA09, p0 ); } // call 0x143CEA9F0
	inline void _0x5CCA85C227C32007( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x5CCA85C227C32007, p0, p1, p2 ); } // call 0x143CEA9C0
	inline bool CHAL_IS_GOAL_ACTIVE( int p0, int p1 ) { return call::Invoke<int>( 0x68691478FB253C6D, p0, p1 ) != 0; } // call 0x143CEA9A0
	inline bool CHAL_MISSION_IS_GOAL_COMPLETE( int p0, int p1 ) { return call::Invoke<int>( 0x964F8E147088502A, p0, p1 ) != 0; } // call 0x141494F30
	inline bool _0x24BA3073F323F757() { return call::Invoke<int>( 0x24BA3073F323F757 ) != 0; } // call 0x143CEA990
	inline bool GET_IS_LOADING_SCREEN_ACTIVE() { return call::Invoke<int>( 0x6F9A64F38E2B40A7 ) != 0; } // call 0x141F6A7C0
	inline void _0xDDC1721536129101() { call::InvokeVoid( 0xDDC1721536129101 ); } // call 0x143CEA980
	inline void _0x2CF00221E03938D8( int p0 ) { call::InvokeVoid( 0x2CF00221E03938D8, p0 ); } // call 0x143CEA940
	inline void _0xADC134C21B0AB75D( void * p0, bool p1 ) { call::InvokeVoid( 0xADC134C21B0AB75D, p0, p1 ); } // call 0x143CEA910
	inline void _0x43F6C662AC4B7271( int p0 ) { call::InvokeVoid( 0x43F6C662AC4B7271, p0 ); } // call 0x143CEA8F0
	inline void _0x9BFDBBCCD9146AD2( int p0 ) { call::InvokeVoid( 0x9BFDBBCCD9146AD2, p0 ); } // call 0x143CEA8E0
	inline bool _0x93AB182059BE0264( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x93AB182059BE0264, p0, p1 ) != 0; } // call 0x143CEA890
	inline void _0x11563E280405C143() { call::InvokeVoid( 0x11563E280405C143 ); } // call 0x143CEA880
	inline void _0x94C7B901D0D198CD() { call::InvokeVoid( 0x94C7B901D0D198CD ); } // call 0x143CEA870
	inline void _0x3DFFFD21CFF3EA1E() { call::InvokeVoid( 0x3DFFFD21CFF3EA1E ); } // call 0x143CEA860
	inline void _0x42E6BD7968107E3E() { call::InvokeVoid( 0x42E6BD7968107E3E ); } // call 0x14208E070
	inline void _0x879D40B162C2AFA6( const Guid & p0 ) { call::InvokeVoid( 0x879D40B162C2AFA6, p0 ); } // call 0x143CEA820
	inline void _CLEAR_PED_COMBAT_STYLE_MOD( const Guid & p0, int p1 ) { call::InvokeVoid( 0x32834DC6E05ECD34, p0, p1 ); } // call 0x143CEA7E0
	inline void _CLEAR_PED_COMBAT_STYLE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD7CD496F877EA03A, p0, p1 ); } // call 0x143CEA790
	inline void _DOOR_SYSTEM_CLEAR_FORCED_OPEN_PLAYER( void * p0 ) { call::InvokeVoid( 0x14F139BAADCF40CB, p0 ); } // call 0x143CEA760
	inline void _0xEBBF995F42C62BAA( void * p0 ) { call::InvokeVoid( 0xEBBF995F42C62BAA, p0 ); } // call 0x143CEA730
	inline void _0xC663AE0D5D968A80( int p0, int p1 ) { call::InvokeVoid( 0xC663AE0D5D968A80, p0, p1 ); } // call 0x143CEA6E0
	inline void _0xB2BE85D00ECEEAB4( int p0, int p1 ) { call::InvokeVoid( 0xB2BE85D00ECEEAB4, p0, p1 ); } // call 0x143CEA6D0
	inline void _0x643DD00429F52E8E( int p0 ) { call::InvokeVoid( 0x643DD00429F52E8E, p0 ); } // call 0x143CEA4E0
	inline void _0xA1F27C0D57E673AA( void * p0, bool p1, void * p2 ) { call::InvokeVoid( 0xA1F27C0D57E673AA, p0, p1, p2 ); } // call 0x145DAD990
	inline void * _0x7BF294AA422DDE1A( int p0, int p1, int p2 ) { return call::Invoke<void *>( 0x7BF294AA422DDE1A, p0, p1, p2 ); } // call 0x14208DF20
	inline int _COLLECTABLE_CATEGORY_GET_NUM_COLLECTABLES( int p0, int p1 ) { return call::Invoke<int>( 0x9D152BCB9D354824, p0, p1 ); } // call 0x143CEA4A0
	inline bool _0x2775E4827D907A69( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x2775E4827D907A69, p0, p1, p2, p3 ) != 0; } // call 0x143CEA470
	inline bool _0x2041CB14F92D92CD( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x2041CB14F92D92CD, p0, p1, p2, p3 ) != 0; } // call 0x143CEA440
	inline bool _0x9DF3B998E4196A44( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x9DF3B998E4196A44, p0, p1, p2, p3 ) != 0; } // call 0x143CEA410
	inline bool _0xE05824820DC40D83( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xE05824820DC40D83, p0, p1, p2, p3 ) != 0; } // call 0x143CEA3E0
	inline bool _0x85D9F0FEF9001AA5( int p0, int p1, int p2, int p3, void * p4 ) { return call::Invoke<int>( 0x85D9F0FEF9001AA5, p0, p1, p2, p3, p4 ) != 0; } // call 0x143CEA390
	inline bool _0xD33450A27D183474( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xD33450A27D183474, p0, p1, p2, p3 ) != 0; } // call 0x143CEA350
	inline bool _0xC6F3CEE762B06AB9( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xC6F3CEE762B06AB9, p0, p1, p2, p3 ) != 0; } // call 0x143CEA320
	inline bool _0xE1799D7D31B0497C( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xE1799D7D31B0497C, p0, p1, p2, p3 ) != 0; } // call 0x143CEA2E0
	inline bool _0x04B2C374EA2D9616( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x04B2C374EA2D9616, p0, p1, p2, p3 ) != 0; } // call 0x143CEA240
	inline int _0x750584A25925483D( int p0 ) { return call::Invoke<int>( 0x750584A25925483D, p0 ); } // call 0x141227F30
	inline int _0x77594609CC7DA58C( int p0, int p1 ) { return call::Invoke<int>( 0x77594609CC7DA58C, p0, p1 ); } // call 0x143CEA200
	inline int _COLLECTABLE_CATEGORY_GET_NUM_FOUND( int p0, int p1 ) { return call::Invoke<int>( 0x2FF01EA5AB9E37DE, p0, p1 ); } // call 0x1412D1F80
	inline int _COLLECTABLE_CATEGORY_GET_NUM_TURNED_IN( int p0, int p1 ) { return call::Invoke<int>( 0xB6EC5FB8C59A0B7B, p0, p1 ); } // call 0x143CEA1B0
	inline bool _0xCE80C3D0540CAD29( int p0, int p1 ) { return call::Invoke<int>( 0xCE80C3D0540CAD29, p0, p1 ) != 0; } // call 0x143CEA170
	inline int _0x091F78A6E0F81670( int p0 ) { return call::Invoke<int>( 0x091F78A6E0F81670, p0 ); } // call 0x14208DEE0
	inline int _0xF137BF05682CC249( int p0, int p1 ) { return call::Invoke<int>( 0xF137BF05682CC249, p0, p1 ); } // call 0x143CEA120
	inline int _COLLECTABLE_GET_CATEGORY( int p0 ) { return call::Invoke<int>( 0xE5A161098DA2AD0D, p0 ); } // call 0x14154F320
	inline bool _0xBB71524C3F619DEF( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xBB71524C3F619DEF, p0, p1, p2 ) != 0; } // call 0x143CEA0F0
	inline bool _0xEAF7737205D063EB( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xEAF7737205D063EB, p0, p1, p2 ) != 0; } // call 0x143CEA0A0
	inline bool _0xD166358DFD9E1589( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xD166358DFD9E1589, p0, p1, p2 ) != 0; } // call 0x143CEA070
	inline bool _0x9E7143820E68C2C3( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x9E7143820E68C2C3, p0, p1, p2 ) != 0; } // call 0x143CEA040
	inline bool _0xB4FC8C80A0C07ECD( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xB4FC8C80A0C07ECD, p0, p1, p2 ) != 0; } // call 0x143CEA000
	inline bool _0xC7ABD23857DB9E83( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xC7ABD23857DB9E83, p0, p1, p2, p3 ) != 0; } // call 0x143CE9FB0
	inline bool _0x3812C7965DE32F7B( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x3812C7965DE32F7B, p0, p1, p2 ) != 0; } // call 0x143CE9F70
	inline bool _0x5701BA0F71F4A5FB( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x5701BA0F71F4A5FB, p0, p1, p2 ) != 0; } // call 0x143CE9F40
	inline bool _0x6B68A1623F0CEE1E( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6B68A1623F0CEE1E, p0, p1, p2 ) != 0; } // call 0x143CE9F00
	inline bool _0x34C0078901D1C621( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x34C0078901D1C621, p0, p1, p2 ) != 0; } // call 0x143CE9E80
	inline int _COLLECTABLE_GET_NUM_FOUND( int p0 ) { return call::Invoke<int>( 0xB2C37E9607C2C225, p0 ); } // call 0x14208DEB0
	inline bool _0x83425A3D6CC38D18( int p0, int p1 ) { return call::Invoke<int>( 0x83425A3D6CC38D18, p0, p1 ) != 0; } // call 0x143CE9E50
	inline int _0x102D596C28D54642( int p0 ) { return call::Invoke<int>( 0x102D596C28D54642, p0 ); } // call 0x143CE9E20
	inline int _0xF591D61635435CB3( int p0, int p1 ) { return call::Invoke<int>( 0xF591D61635435CB3, p0, p1 ); } // call 0x143CE9DD0
	inline void * _0xB1C45259EB284998( int p0 ) { return call::Invoke<void *>( 0xB1C45259EB284998, p0 ); } // call 0x14208DE80
	inline int _COLLECTABLE_GET_SUBCATEGORY( int p0 ) { return call::Invoke<int>( 0x99A897B09FAD4B21, p0 ); } // call 0x14208DE60
	inline void * _0x6D7D3C8D8C395577( int p0 ) { return call::Invoke<void *>( 0x6D7D3C8D8C395577, p0 ); } // call 0x143CE9DB0
	inline int _COLLECTABLE_GET_NUM_TURNED_IN( int p0 ) { return call::Invoke<int>( 0x2BB9115365FC0DD5, p0 ); } // call 0x143CE9D80
	inline void _0x412701E11D67D939( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x412701E11D67D939, p0, p1, p2 ); } // call 0x143CE9D40
	inline void _COLLECTABLE_INCREMENT_NUM_FOUND( int p0, int p1 ) { call::InvokeVoid( 0x0C793668C159D1A9, p0, p1 ); } // call 0x143CE9D00
	inline void _0x39E90BE336D26161( int p0, void * p1 ) { call::InvokeVoid( 0x39E90BE336D26161, p0, p1 ); } // call 0x143CE9CD0
	inline int _0xDB9375109C264048( void * p0 ) { return call::Invoke<int>( 0xDB9375109C264048, p0 ); } // call 0x145A92EB0
	inline void _0xD5FD94BF940D8933() { call::InvokeVoid( 0xD5FD94BF940D8933 ); } // call 0x143CE9CC0
	inline bool _0xB82973D8CEC7B558( int p0 ) { return call::Invoke<int>( 0xB82973D8CEC7B558, p0 ) != 0; } // call 0x145DAD980
	inline bool _0x622C67FF3C2BDB16( int p0 ) { return call::Invoke<int>( 0x622C67FF3C2BDB16, p0 ) != 0; } // call 0x141AC6610
	inline int _0x8358A8449AB90357( void * p0 ) { return call::Invoke<int>( 0x8358A8449AB90357, p0 ); } // call 0x1459A8D10
	inline int _0xCF7B019CE3A92DC9( int p0, void * p1 ) { return call::Invoke<int>( 0xCF7B019CE3A92DC9, p0, p1 ); } // call 0x143CE9CB0, always 1
	inline bool _0xD0D3FDB70A5FEE95( int p0 ) { return call::Invoke<int>( 0xD0D3FDB70A5FEE95, p0 ) != 0; } // call 0x14208DE50
	inline void _0x5A927AB28C7653A7() { call::InvokeVoid( 0x5A927AB28C7653A7 ); } // call 0x143CE9BA0
	inline void _0x55043C6DE50EE2DD( float p0, void * p1, void * p2, void * p3 ) { call::InvokeVoid( 0x55043C6DE50EE2DD, p0, p1, p2, p3 ); } // call 0x143CDE680
	inline float _0xE0770B51E335258D( int p0, int p1, int p2 ) { return call::Invoke<float>( 0xE0770B51E335258D, p0, p1, p2 ); } // call 0x143CE9B40
	inline int _0x70B3CB8CB7AB82B1( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x70B3CB8CB7AB82B1, p0, p1, p2 ); } // call 0x143CE9A50
	inline int COUNT_PEDS_IN_COMBAT_WITH_TARGET_WITHIN_RADIUS( const Guid & p0, const Guid & p1, float p2, int p3 ) { return call::Invoke<int>( 0xF54FF834CC94C2DF, p0, p1, p2, p3 ); } // call 0x14208DE00
	inline int COUNT_PEDS_IN_COMBAT_WITH_TARGET( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x72FB8748ABF848D7, p0, p1 ); } // call 0x14208DDC0
	inline void _0xAA05BD7BCC3E29C1( void * p0 ) { call::InvokeVoid( 0xAA05BD7BCC3E29C1, p0 ); } // call 0x143CE9A30
	inline void _0x32BABBB5B1BD35A4() { call::InvokeVoid( 0x32BABBB5B1BD35A4 ); } // call 0x143CE9A20
	inline void VI_CRASH_NOW_INT( int p0 ) { call::InvokeVoid( 0x8FF02DDB3D89C6BE, p0 ); } // call 0x143CE9A00
	inline void VI_CRASH_NOW_STRING( void * p0 ) { call::InvokeVoid( 0x2F379AA0F02C1306, p0 ); } // call 0x143CE99E0
	inline void _0x11529EB50F2ABA3E() { call::InvokeVoid( 0x11529EB50F2ABA3E ); } // call 0x143CE99C0
	inline void PRINTBOOL( bool p0 ) { call::InvokeVoid( 0x62632AEC5980F4FC, p0 ); } // call 0x143CE99A0
	inline void PRINTFLOAT( float p0 ) { call::InvokeVoid( 0x9610EA9C780FFA36, p0 ); } // call 0x143CE9980
	inline void PRINTINT( int p0 ) { call::InvokeVoid( 0xCF25848518D1DCB4, p0 ); } // call 0x143CE9960
	inline void PRINTVECTOR( const Guid & p0 ) { call::InvokeVoid( 0xBF463411DC335470, p0 ); } // call 0x143CE9920
	inline void PRINTSTRING( void * p0 ) { call::InvokeVoid( 0x5B0F1F5A271C2DD5, p0 ); } // call 0x143CE9900
	inline void _0x93ABE68735F453C8( int p0 ) { call::InvokeVoid( 0x93ABE68735F453C8, p0 ); } // call 0x143CE98F0
	inline int CREATE_CAMERA( int p0, bool p1 ) { return call::Invoke<int>( 0x15B993B9A8320786, p0, p1 ); } // call 0x145A73360
	inline int CREATE_CAMERA_WITH_PARAMS( int p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5 ) { return call::Invoke<int>( 0xD81D29F467466460, p0, p1, p2, p3, p4, p5 ); } // call 0x143CE9850
	inline void _0xAAAFF85ECD474B49( void * p0 ) { call::InvokeVoid( 0xAAAFF85ECD474B49, p0 ); } // call 0x143CE9810
	inline void * _0x48850716AEC19525() { return call::Invoke<void *>( 0x48850716AEC19525 ); } // call 0x145A6FB60
	inline void _0x19A22EB794602C16( float p0, float p1 ) { call::InvokeVoid( 0x19A22EB794602C16, p0, p1 ); } // call 0x143CE3DB0
	inline void _0xC4E16243430F7907( const Guid & p0, bool p1, int p2, bool p3 ) { call::InvokeVoid( 0xC4E16243430F7907, p0, p1, p2, p3 ); } // call 0x143CE3C50
	inline void DESTROY_CAM( int p0, bool p1 ) { call::InvokeVoid( 0x2802AEBAB1981F49, p0, p1 ); } // call 0x145DAD780
	inline void DETACH_CAM( int p0 ) { call::InvokeVoid( 0x14AA6AA9FA4BE224, p0 ); } // call 0x143CE3BF0
	inline void _0x9302CBE369889FFA( int p0 ) { call::InvokeVoid( 0x9302CBE369889FFA, p0 ); } // call 0x143CE3BD0
	inline bool DISABLE_CINEMATIC_SLOW_MO_THIS_UPDATE( const Guid & p0 ) { return call::Invoke<int>( 0xDF8B1477D845EC92, p0 ) != 0; } // call 0x14208DD10
	inline bool DOES_CAM_EXIST( int p0 ) { return call::Invoke<int>( 0x89B028FBEAC52BA8, p0 ) != 0; } // call 0x143CE3B70
	inline bool DOOR_SYSTEM_GET_IS_PHYSICS_LOADED( void * p0 ) { return call::Invoke<int>( 0x03F702CB2068322B, p0 ) != 0; } // call 0x143CE3B40
	inline bool _0xF14DCB878CEA7BD8( int p0, int p1 ) { return call::Invoke<int>( 0xF14DCB878CEA7BD8, p0, p1 ) != 0; } // call 0x143CE3B30
	inline void _0xCCD4E15ECC8E3A8D( int p0 ) { call::InvokeVoid( 0xCCD4E15ECC8E3A8D, p0 ); } // call 0x143CE3B00
	inline float _0x1D77FD96640D7676( int p0, float p1, float p2, float p3 ) { return call::Invoke<float>( 0x1D77FD96640D7676, p0, p1, p2, p3 ); } // call 0x143CE3AF0
	inline float _0x4957A61D1C70F2DF( int p0, float p1, float p2, float p3, float p4, float p5 ) { return call::Invoke<float>( 0x4957A61D1C70F2DF, p0, p1, p2, p3, p4, p5 ); } // call 0x143CE3AE0
	inline float _0x9A87E367ADB62BA4( int p0, float p1 ) { return call::Invoke<float>( 0x9A87E367ADB62BA4, p0, p1 ); } // call 0x143CE3AD0
	inline void * _0xA959FDDA343677C8( int p0 ) { return call::Invoke<void *>( 0xA959FDDA343677C8, p0 ); } // call 0x143CE3A90
	inline int _0xF57F32D06A5B1F7F( int p0 ) { return call::Invoke<int>( 0xF57F32D06A5B1F7F, p0 ); } // call 0x143CE3A70
	inline int _0xC805F4D4FABB1B87( const Guid & p0, float p1, int p2, int p3, int p4 ) { return call::Invoke<int>( 0xC805F4D4FABB1B87, p0, p1, p2, p3, p4 ); } // call 0x143CE39B0
	inline int _0xD55CEF67E43D72EB( const Guid & p0, float p1, int p2, int p3 ) { return call::Invoke<int>( 0xD55CEF67E43D72EB, p0, p1, p2, p3 ); } // call 0x143CE38F0
	inline int _0x19AE747E17A5C889( const Guid & p0, float p1, int p2 ) { return call::Invoke<int>( 0x19AE747E17A5C889, p0, p1, p2 ); } // call 0x143CE38C0
	inline bool _0x1D08D64CD52A2376( const Guid & p0, float p1, int p2, int p3, int p4, int p5, void * p6 ) { return call::Invoke<int>( 0x1D08D64CD52A2376, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x143CE3430
	inline bool _0xCEEF9DE3BABB7872( const Guid & p0, float p1, int p2, bool p3, int p4, int p5, void * p6 ) { return call::Invoke<int>( 0xCEEF9DE3BABB7872, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x143CE33C0
	inline void _0xD505EC79F6B13A40( bool p0, bool p1 ) { call::InvokeVoid( 0xD505EC79F6B13A40, p0, p1 ); } // call 0x143CE3370
	inline void _0x3D071693B6654C41( bool p0 ) { call::InvokeVoid( 0x3D071693B6654C41, p0 ); } // call 0x143CE3340
	inline void _0x85DD325BCE8D9E28( bool p0, float p1, float p2 ) { call::InvokeVoid( 0x85DD325BCE8D9E28, p0, p1, p2 ); } // call 0x143CE3250
	inline bool _0x9083BA7FACB63D4C() { return call::Invoke<int>( 0x9083BA7FACB63D4C ) != 0; } // call 0x1413AFBC0
	inline bool _0xCFE5547D536660B1( void * p0 ) { return call::Invoke<int>( 0xCFE5547D536660B1, p0 ) != 0; } // call 0x143CE3230
	inline bool _0x5ABD65B978E27958( void * p0 ) { return call::Invoke<int>( 0x5ABD65B978E27958, p0 ) != 0; } // call 0x143CE3210
	inline int _0x8292BC7DDD7DFB5C( int p0, int p1 ) { return call::Invoke<int>( 0x8292BC7DDD7DFB5C, p0, p1 ); } // call 0x143CE31F0
	inline int _0xBCB25652C4E6398B( int p0, int p1 ) { return call::Invoke<int>( 0xBCB25652C4E6398B, p0, p1 ); } // call 0x143CE31E0
	inline Vec3 GET_CAM_COORD( int p0 ) { return call::Invoke<Vec3>( 0xD560FCBB94ED0EE3, p0 ); } // call 0x145854FD0
	inline float GET_CAM_FAR_CLIP( int p0 ) { return call::Invoke<float>( 0xA26E871147659F51, p0 ); } // call 0x143CE31A0
	inline float GET_CAM_FOV( int p0 ) { return call::Invoke<float>( 0xF594F09F7EFE2CD5, p0 ); } // call 0x143CE3160
	inline Vec3 GET_CAM_ROT( int p0, int p1 ) { return call::Invoke<Vec3>( 0xDAB18776640694A8, p0, p1 ); } // call 0x145DAD6F0
	inline float GET_CITY_DENSITY() { return call::Invoke<float>( 0x026AE368712401DA ); } // call 0x14208DCF0
	inline int GET_CLOCK_DAY_OF_MONTH() { return call::Invoke<int>( 0x3ABB7F5A20D02869 ); } // call 0x143CE3150
	inline int GET_CLOCK_DAY_OF_WEEK() { return call::Invoke<int>( 0x804CFF89B22FD2B3 ); } // call 0x143CE3140
	inline int GET_CLOCK_MONTH() { return call::Invoke<int>( 0x86154E53D2BB1703 ); } // call 0x143CE3110
	inline int GET_CLOCK_SECONDS() { return call::Invoke<int>( 0x9D4A0F7F49EFE541 ); } // call 0x143CE3100
	inline int GET_CLOCK_YEAR() { return call::Invoke<int>( 0x73B5B7451EC9235D ); } // call 0x143CE30F0
	inline float GET_COMBAT_FLOAT( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xFAF7F6F5AD20075E, p0, p1 ); } // call 0x143CE3090
	inline bool _HAS_PED_COMBAT_STYLE_HASH( int p0, void * p1 ) { return call::Invoke<int>( 0x3E488E76D2A7A0E1, p0, p1 ) != 0; } // call 0x143CE3060
	inline int _GET_PED_COMBAT_STYLE_HASH( int p0 ) { return call::Invoke<int>( 0x2DCDECD1DE3C225A, p0 ); } // call 0x143CE3040
	inline int _GET_PED_COMBAT_STYLE_INDEX( int p0 ) { return call::Invoke<int>( 0xA0A8E2F9BB2F0509, p0 ); } // call 0x143CE3030
	inline Guid _0x8CC0BAF364B79654( int p0 ) { return call::Invoke<Guid>( 0x8CC0BAF364B79654, p0 ); } // call 0x14208DCA0
	inline bool _0xAD99F2BEBF0B1BA8( int p0 ) { return call::Invoke<int>( 0xAD99F2BEBF0B1BA8, p0 ) != 0; } // call 0x143CE3020
	inline int _0xEAEE5B3A3646ABBF( int p0, int p1 ) { return call::Invoke<int>( 0xEAEE5B3A3646ABBF, p0, p1 ); } // call 0x143CE3010
	inline Guid GET_CURRENT_TARGET_FOR_PED( const Guid & p0 ) { return call::Invoke<Guid>( 0x6BFF5F4A3299015D, p0 ); } // call 0x143CE2F30
	inline int _0x8D85DF810E9C5634( int p0 ) { return call::Invoke<int>( 0x8D85DF810E9C5634, p0 ); } // call 0x14208DC70
	inline bool _0x9887ABBBBA8F8913( int p0, void * p1 ) { return call::Invoke<int>( 0x9887ABBBBA8F8913, p0, p1 ) != 0; } // call 0x143CE2EB0
	inline bool _0xE56563B97106A934( int p0, void * p1 ) { return call::Invoke<int>( 0xE56563B97106A934, p0, p1 ) != 0; } // call 0x143CE2E30
	inline bool _0xFF0AA891B3A969D9( int p0, void * p1 ) { return call::Invoke<int>( 0xFF0AA891B3A969D9, p0, p1 ) != 0; } // call 0x143CE2DB0
	inline bool _0x382121B2748F00E4( int p0, void * p1 ) { return call::Invoke<int>( 0x382121B2748F00E4, p0, p1 ) != 0; } // call 0x143CE2D30
	inline bool _0xDDB2E05D1FB0A9F4( void * p0, void * p1 ) { return call::Invoke<int>( 0xDDB2E05D1FB0A9F4, p0, p1 ) != 0; } // call 0x143CE2CF0
	inline float _0x874FA571DF2E3C4B( int p0 ) { return call::Invoke<float>( 0x874FA571DF2E3C4B, p0 ); } // call 0x143CE2CE0
	inline void * _0x54FBFE5B2B6420E1( int p0 ) { return call::Invoke<void *>( 0x54FBFE5B2B6420E1, p0 ); } // inline
	inline void * _0x3B398BDA3DAECA3B( int p0 ) { return call::Invoke<void *>( 0x3B398BDA3DAECA3B, p0 ); } // inline
	inline int _0xAB0C12C0A0139DE5( int p0, void * p1 ) { return call::Invoke<int>( 0xAB0C12C0A0139DE5, p0, p1 ); } // call 0x143CE2C90
	inline void _0xB900CCD4D815908B( int p0, void * p1, void * p2, void * p3, const Guid & p4, void * p5 ) { call::InvokeVoid( 0xB900CCD4D815908B, p0, p1, p2, p3, p4, p5 ); } // call 0x1413D9C00
	inline void _0xCBC750F428797FB8( int p0, int p1, void * p2, void * p3, const Guid & p4, void * p5 ) { call::InvokeVoid( 0xCBC750F428797FB8, p0, p1, p2, p3, p4, p5 ); } // call 0x143CE2C10
	inline void _CONVERT_POSIX_TIME_1( int p0, int p1, void * p2, void * p3, const Guid & p4, const Guid & p5 ) { call::InvokeVoid( 0x96963E57B68D659A, p0, p1, p2, p3, p4, p5 ); } // call 0x1413D9C70
	inline int _0x52A875784069DC29( int p0, int p1 ) { return call::Invoke<int>( 0x52A875784069DC29, p0, p1 ); } // call 0x143CE2B70
	inline Guid _0x46672075B8E14E2E( int p0 ) { return call::Invoke<Guid>( 0x46672075B8E14E2E, p0 ); } // call 0x143CE2B60
	inline int _0x583F7E82D7AEF40D( int p0, int p1 ) { return call::Invoke<int>( 0x583F7E82D7AEF40D, p0, p1 ); } // call 0x143CE2B50
	inline int _0xD4D69ABE605E6C2A( int p0, int p1 ) { return call::Invoke<int>( 0xD4D69ABE605E6C2A, p0, p1 ); } // call 0x143CE2B40
	inline bool _DOOR_SYSTEM_CHECK_ACTION_FLAG( void * p0, int p1 ) { return call::Invoke<int>( 0x4F3FC8D791D557F4, p0, p1 ) != 0; } // call 0x143CE2AF0
	inline int _0xC4502554656C40E2( void * p0 ) { return call::Invoke<int>( 0xC4502554656C40E2, p0 ); } // call 0x143CE2AB0
	inline float _0x1A2EA62463046E17( void * p0 ) { return call::Invoke<float>( 0x1A2EA62463046E17, p0 ); } // call 0x143CE2A70
	inline void * _0x00D31BCE46639701( const Guid & p0 ) { return call::Invoke<void *>( 0x00D31BCE46639701, p0 ); } // call 0x143CE29F0
	inline void * _0xB8F41C8FCC445A9F( int p0 ) { return call::Invoke<void *>( 0xB8F41C8FCC445A9F, p0 ); } // call 0x143CE29D0
	inline bool _0x582304C39FD40485( void * p0, void * p1 ) { return call::Invoke<int>( 0x582304C39FD40485, p0, p1 ) != 0; } // call 0x143CE2990
	inline float _0x568293CB26F4DBBC( void * p0 ) { return call::Invoke<float>( 0x568293CB26F4DBBC, p0 ); } // call 0x143CE2960
	inline float _0xA35FFAE3A19190C1( void * p0 ) { return call::Invoke<float>( 0xA35FFAE3A19190C1, p0 ); } // call 0x143CE2930
	inline void * _0x19C74A0B460288D6( int p0 ) { return call::Invoke<void *>( 0x19C74A0B460288D6, p0 ); } // call 0x143CE28B0
	inline Guid _0x884A4CF4F8B77332( void * p0 ) { return call::Invoke<Guid>( 0x884A4CF4F8B77332, p0 ); } // call 0x143CE22D0
	inline void * _0xE903678CC2989C3D( void * p0 ) { return call::Invoke<void *>( 0xE903678CC2989C3D, p0 ); } // call 0x143CE20F0
	inline int _0xAB054F7E44472D20( int p0 ) { return call::Invoke<int>( 0xAB054F7E44472D20, p0 ); } // call 0x143CE20C0
	inline int _0xFA14CE15C4BEBA70( int p0, int p1 ) { return call::Invoke<int>( 0xFA14CE15C4BEBA70, p0, p1 ); } // call 0x143CE20A0
	inline Vec3 GET_GAMEPLAY_CAM_COORD() { return call::Invoke<Vec3>( 0xF467A691A6ACDFDF ); } // call 0x145DAD6B0
	inline float GET_GAMEPLAY_CAM_FOV() { return call::Invoke<float>( 0x311391AF095691A5 ); } // call 0x143CE2080
	inline float GET_GAMEPLAY_CAM_RELATIVE_HEADING() { return call::Invoke<float>( 0xFB7667553B540AC9 ); } // call 0x143CE2070
	inline float GET_GAMEPLAY_CAM_RELATIVE_PITCH() { return call::Invoke<float>( 0x57FC07D866552144 ); } // call 0x143CE2060
	inline Vec3 GET_GAMEPLAY_CAM_ROT( int p0 ) { return call::Invoke<Vec3>( 0xA7D6A859FDAD2D4A, p0 ); } // call 0x143CE1FF0
	inline int _0xB701846E24BBE5E4( int p0, int p1 ) { return call::Invoke<int>( 0xB701846E24BBE5E4, p0, p1 ); } // call 0x143CE1FA0
	inline int _0xD2C1EBD7A96107A6( int p0 ) { return call::Invoke<int>( 0xD2C1EBD7A96107A6, p0 ); } // call 0x143CE1F90
	inline bool _0x47B44F3D493AC37E( int p0 ) { return call::Invoke<int>( 0x47B44F3D493AC37E, p0 ) != 0; } // call 0x143CE1F70
	inline bool _0xD1BBE23BA6FE756F( int p0 ) { return call::Invoke<int>( 0xD1BBE23BA6FE756F, p0 ) != 0; } // call 0x143CE1F60
	inline int _0xBF3452B158BC08F6( int p0 ) { return call::Invoke<int>( 0xBF3452B158BC08F6, p0 ); } // call 0x14208DC40
	inline bool _0x453AE3B23F2C6BF2() { return call::Invoke<int>( 0x453AE3B23F2C6BF2 ) != 0; } // call 0x143CE1F40
	inline bool _0xA1619DB3AB5B9C6B( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA1619DB3AB5B9C6B, p0, p1 ) != 0; } // call 0x143CE1F20
	inline bool _0x97C581BE878EAE8C( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x97C581BE878EAE8C, p0, p1 ) != 0; } // call 0x140D35050
	inline Guid _0x004F03956E95666E( int p0 ) { return call::Invoke<Guid>( 0x004F03956E95666E, p0 ); } // call 0x143CE1EC0
	inline Guid _0x3B9F6C4A576A5640( int p0 ) { return call::Invoke<Guid>( 0x3B9F6C4A576A5640, p0 ); } // call 0x143CE1E80
	inline Guid _0x47BC079321F54746( int p0, int p1 ) { return call::Invoke<Guid>( 0x47BC079321F54746, p0, p1 ); } // call 0x143CE1E70
	inline void * _0x83680C18D6BD6BBF( int p0, void * p1 ) { return call::Invoke<void *>( 0x83680C18D6BD6BBF, p0, p1 ); } // call 0x14127A480
	inline int GET_MILLISECONDS_PER_GAME_MINUTE() { return call::Invoke<int>( 0x9AFE13AD1B3472ED ); } // call 0x14208DC30
	inline int _0x07AE058BDDD392EC( int p0 ) { return call::Invoke<int>( 0x07AE058BDDD392EC, p0 ); } // call 0x145DAD680
	inline int _0x352E720374F7BCBC( int p0 ) { return call::Invoke<int>( 0x352E720374F7BCBC, p0 ); } // call 0x143CE1E40
	inline void * _0xDE4A3C656620D1D1( int p0, void * p1 ) { return call::Invoke<void *>( 0xDE4A3C656620D1D1, p0, p1 ); } // call 0x143CE1E10
	inline void * _0xA68511918A064CEA( int p0, void * p1 ) { return call::Invoke<void *>( 0xA68511918A064CEA, p0, p1 ); } // call 0x143CE1DE0
	inline int _0xB4AE3238384F9D22( const Guid & p0 ) { return call::Invoke<int>( 0xB4AE3238384F9D22, p0 ); } // call 0x143CE1DD0
	inline int _0xA536E843692D1ABF( const Guid & p0 ) { return call::Invoke<int>( 0xA536E843692D1ABF, p0 ); } // call 0x143CE1DC0
	inline int _0x90B4E77CC07D8C75( int p0 ) { return call::Invoke<int>( 0x90B4E77CC07D8C75, p0 ); } // call 0x143CE1DB0
	inline int _0x04B1499DB603A82E( int p0 ) { return call::Invoke<int>( 0x04B1499DB603A82E, p0 ); } // call 0x143CE1DA0
	inline int _0x2C36CA707D7F4C8F() { return call::Invoke<int>( 0x2C36CA707D7F4C8F ); } // call 0x1458C6160
	inline int _0xE03A741D5FC683BB() { return call::Invoke<int>( 0xE03A741D5FC683BB ); } // call 0x1458CFF90
	inline int _0x1AAAD5644BD46B02( int p0, int p1 ) { return call::Invoke<int>( 0x1AAAD5644BD46B02, p0, p1 ); } // call 0x143CE1D80
	inline int _0x89E617DC04FBE9CF( int p0, int p1 ) { return call::Invoke<int>( 0x89E617DC04FBE9CF, p0, p1 ); } // call 0x143CE1D60
	inline int _0x2942C9D941FA1070( int p0, int p1 ) { return call::Invoke<int>( 0x2942C9D941FA1070, p0, p1 ); } // call 0x143CE1D40
	inline bool _GET_PED_COMBAT_ATTRIBUTE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x91D61B1C33D4DFA6, p0, p1 ) != 0; } // call 0x143CE1CE0
	inline int _0xBF2AA3CD5056E70C( const Guid & p0 ) { return call::Invoke<int>( 0xBF2AA3CD5056E70C, p0 ); } // call 0x143CE1CA0
	inline int GET_PED_COMBAT_MOVEMENT( const Guid & p0 ) { return call::Invoke<int>( 0x03514C0A2156DBED, p0 ); } // call 0x143CE1C60
	inline int GET_PED_COMBAT_RANGE( const Guid & p0 ) { return call::Invoke<int>( 0x2471D05F0626080D, p0 ); } // call 0x143CE1C30
	inline int _0x1B308158B82E9C5D( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x1B308158B82E9C5D, p0, p1 ); } // call 0x143CE1BE0
	inline int _GET_PED_DEFENSIVE_VOLUME( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xF87CC96410D19078, p0, p1 ); } // call 0x143CE1B90
	inline int _0x7C18D4585F0BA630( void * p0 ) { return call::Invoke<int>( 0x7C18D4585F0BA630, p0 ); } // call 0x143CE1B80
	inline void GET_POSIX_TIME( void * p0, void * p1, void * p2, void * p3, const Guid & p4 ) { call::InvokeVoid( 0x587B1BAA6FCC752B, p0, p1, p2, p3, p4 ); } // call 0x143CE1B70
	inline Guid _0xB7C49838D170D6A7( int p0 ) { return call::Invoke<Guid>( 0xB7C49838D170D6A7, p0 ); } // call 0x143CE1B30
	inline Guid _0x205E220513E8BBD1( int p0 ) { return call::Invoke<Guid>( 0x205E220513E8BBD1, p0 ); } // call 0x143CE1AF0
	inline Guid _0x6CE28DBD0B767812( int p0 ) { return call::Invoke<Guid>( 0x6CE28DBD0B767812, p0 ); } // call 0x143CE1AB0
	inline Vec3 GET_FINAL_RENDERED_CAM_COORD() { return call::Invoke<Vec3>( 0x13D4BE90ACAD1FDA ); } // call 0x14208DC20
	inline float GET_FINAL_RENDERED_CAM_FAR_CLIP() { return call::Invoke<float>( 0x8F2AF5909D142522 ); } // call 0x143CE1AA0
	inline float GET_FINAL_RENDERED_CAM_FOV() { return call::Invoke<float>( 0xE1AF7095FB508868 ); } // call 0x143CE1A90
	inline float GET_FINAL_RENDERED_CAM_NEAR_CLIP() { return call::Invoke<float>( 0x5C1AA3DF0CD60C71 ); } // call 0x143CE1A80
	inline Vec3 GET_FINAL_RENDERED_CAM_ROT( int p0 ) { return call::Invoke<Vec3>( 0x7A22D9359FD97A42, p0 ); } // call 0x143CE1A50
	inline int _0xB33E8AB4585E4033( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xB33E8AB4585E4033, p0, p1, p2 ); } // call 0x143CE1A00
	inline Guid _0x99F2649F4A35382E( int p0 ) { return call::Invoke<Guid>( 0x99F2649F4A35382E, p0 ); } // call 0x143CE1980
	inline int _0xC47DF8E8CE79AF1C( int p0 ) { return call::Invoke<int>( 0xC47DF8E8CE79AF1C, p0 ); } // call 0x143CE1950
	inline int VI_GET_CLOCK_EPOCH_SECONDS() { return call::Invoke<int>( 0xED1BC94D87027417 ); } // call 0x140762FD0
	inline void * _0xCF39A624A3C86232( int p0, void * p1 ) { return call::Invoke<void *>( 0xCF39A624A3C86232, p0, p1 ); } // call 0x143CE1920
	inline int _0xC632EEABCBB403C9() { return call::Invoke<int>( 0xC632EEABCBB403C9 ); } // call 0x143CE1910
	inline void * _0x94072A1041DC457F( int p0, void * p1 ) { return call::Invoke<void *>( 0x94072A1041DC457F, p0, p1 ); } // call 0x143CE18E0
	inline int _0xF3D1E646C85D1103( int p0 ) { return call::Invoke<int>( 0xF3D1E646C85D1103, p0 ); } // call 0x143CE18D0
	inline int _0x9F423A432B425A7F( int p0 ) { return call::Invoke<int>( 0x9F423A432B425A7F, p0 ); } // call 0x143CE18C0
	inline Guid _0xCE5A199ACE0F5739( void * p0 ) { return call::Invoke<Guid>( 0xCE5A199ACE0F5739, p0 ); } // call 0x143CE1850
	inline int _0x6E4F3215992D8BC6() { return call::Invoke<int>( 0x6E4F3215992D8BC6 ); } // call 0x1458C6130
	inline void * _0x85CF5CC01E0013D5( int p0, void * p1 ) { return call::Invoke<void *>( 0x85CF5CC01E0013D5, p0, p1 ); } // call 0x141027E20
	inline int _0x1E39988B8EE0911D() { return call::Invoke<int>( 0x1E39988B8EE0911D ); } // call 0x1458CFF60
	inline Guid _0xE6730FDAA0BDEE03( int p0 ) { return call::Invoke<Guid>( 0xE6730FDAA0BDEE03, p0 ); } // call 0x143CE1810
	inline Guid _0x8F268E053AB28017( int p0 ) { return call::Invoke<Guid>( 0x8F268E053AB28017, p0 ); } // call 0x143CE17D0
	inline int _0x4EEA37250E2A1346( int p0 ) { return call::Invoke<int>( 0x4EEA37250E2A1346, p0 ); } // call 0x143CE17A0
	inline bool _0x5D51AD41BD033BA8( int p0 ) { return call::Invoke<int>( 0x5D51AD41BD033BA8, p0 ) != 0; } // call 0x143CE1770
	inline bool _0xDC063390A9407E47() { return call::Invoke<int>( 0xDC063390A9407E47 ) != 0; } // call 0x143CE1760
	inline bool _0x91F71D5FF7D9FD87( int p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x91F71D5FF7D9FD87, p0, p1, p2 ) != 0; } // call 0x143CE1720
	inline bool _0xFE4F0AC3A113154B( void * p0 ) { return call::Invoke<int>( 0xFE4F0AC3A113154B, p0 ) != 0; } // call 0x143CE16F0
	inline bool _0x2CA5AF396475846F( int p0 ) { return call::Invoke<int>( 0x2CA5AF396475846F, p0 ) != 0; } // call 0x143CE16C0
	inline bool _0x4772AFEDF55520CC() { return call::Invoke<int>( 0x4772AFEDF55520CC ) != 0; } // call 0x143CE16A0
	inline void _0xF9D89F596FC8A650( int p0, int p1, int p2, int p3, int p4, bool p5, int p6, int p7 ) { call::InvokeVoid( 0xF9D89F596FC8A650, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x143CE15F0
	inline bool _0x3D5707022479A126() { return call::Invoke<int>( 0x3D5707022479A126 ) != 0; } // call 0x145DAD660
	inline bool _0x6412EED4713A26E5( void * p0 ) { return call::Invoke<int>( 0x6412EED4713A26E5, p0 ) != 0; } // call 0x143CE15C0
	inline bool _0xFB6559CAAF4BB56B( void * p0 ) { return call::Invoke<int>( 0xFB6559CAAF4BB56B, p0 ) != 0; } // call 0x143CE1590
	inline bool _0xDD4AA653EA2F8271( void * p0 ) { return call::Invoke<int>( 0xDD4AA653EA2F8271, p0 ) != 0; } // call 0x143CE1560
	inline bool IS_CAM_ACTIVE( int p0 ) { return call::Invoke<int>( 0xE7EF47199C103381, p0 ) != 0; } // call 0x143CE1530
	inline bool IS_CAM_INTERPOLATING( int p0 ) { return call::Invoke<int>( 0x55E842D4A87070E3, p0 ) != 0; } // call 0x143CE14E0
	inline bool IS_CAM_RENDERING( int p0 ) { return call::Invoke<int>( 0x3AC92C60BBEA0759, p0 ) != 0; } // call 0x143CE1470
	inline bool IS_CAM_SHAKING( int p0 ) { return call::Invoke<int>( 0x28CDFEA6D114BFD4, p0 ) != 0; } // call 0x143CE1430
	inline bool _IS_CAM_DATA_DICT_LOADED( int p0 ) { return call::Invoke<int>( 0x1A708DE222F483A5, p0 ) != 0; } // call 0x143CE1410
	inline bool _0xD6B5E3B63D7A02DE( int p0 ) { return call::Invoke<int>( 0xD6B5E3B63D7A02DE, p0 ) != 0; } // call 0x143CE13F0
	inline bool IS_CINEMATIC_CAM_RENDERING() { return call::Invoke<int>( 0xCE552407408387F8 ) != 0; } // call 0x14014B7A0
	inline bool IS_CINEMATIC_CAM_SHAKING() { return call::Invoke<int>( 0xD2E611B48C32DFC7 ) != 0; } // call 0x143CE13D0
	inline bool IS_CINEMATIC_FIRST_PERSON_VEHICLE_INTERIOR_CAM_RENDERING() { return call::Invoke<int>( 0x7A1B32DF74B52D9A ) != 0; } // call 0x14208DC00
	inline bool IS_CINEMATIC_IDLE_CAM_RENDERING() { return call::Invoke<int>( 0xE140157F368C1995 ) != 0; } // call 0x143CE13C0
	inline bool _0x4EB19B40E527C81E( int p0 ) { return call::Invoke<int>( 0x4EB19B40E527C81E, p0 ) != 0; } // call 0x143CE13A0
	inline bool _0x42123B112A826BCC( int p0 ) { return call::Invoke<int>( 0x42123B112A826BCC, p0 ) != 0; } // call 0x143CE1390
	inline bool _0x0D225FE03F489D7F( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x0D225FE03F489D7F, p0, p1 ) != 0; } // call 0x143CE1370
	inline bool _0xABB2FEE2751F2952( int p0 ) { return call::Invoke<int>( 0xABB2FEE2751F2952, p0 ) != 0; } // call 0x143CE1360
	inline bool IS_DOOR_CLOSED( void * p0 ) { return call::Invoke<int>( 0xEEBA5EB63ACE1175, p0 ) != 0; } // call 0x143CE1310
	inline bool _0x53E6C6D4AD58F0D5( void * p0, float p1 ) { return call::Invoke<int>( 0x53E6C6D4AD58F0D5, p0, p1 ) != 0; } // call 0x143CE12A0
	inline bool _0x1FC35DBBC3E4B1EF( const Guid & p0 ) { return call::Invoke<int>( 0x1FC35DBBC3E4B1EF, p0 ) != 0; } // call 0x145DAD610
	inline bool IS_AIM_CAM_ACTIVE() { return call::Invoke<int>( 0x46F61F889670BA90 ) != 0; } // call 0x143CE1280
	inline bool IS_FIRST_PERSON_AIM_CAM_ACTIVE() { return call::Invoke<int>( 0xB4913DED09CECB3A ) != 0; } // call 0x14117F370
	inline bool IS_FIRST_PERSON_CAMERA_ACTIVE( bool p0, bool p1, bool p2 ) { return call::Invoke<int>( 0xE391F2AC5DB3E2CB, p0, p1, p2 ) != 0; } // call 0x143CE1230
	inline bool IS_GAMEPLAY_CAM_LOOKING_BEHIND() { return call::Invoke<int>( 0x02FB2A5D701F2DB0 ) != 0; } // call 0x143CE1210
	inline bool IS_GAMEPLAY_CAM_RENDERING() { return call::Invoke<int>( 0xB7CB1BED799F158E ) != 0; } // call 0x14208DBE0
	inline bool IS_GAMEPLAY_CAM_SHAKING() { return call::Invoke<int>( 0x5F5B241015B3A0B5 ) != 0; } // call 0x143CE11F0
	inline bool IS_GAMEPLAY_HINT_ACTIVE() { return call::Invoke<int>( 0xFDDC69CD2E8ECC64 ) != 0; } // call 0x142104AF0
	inline bool _0x6BA55EF6A2A154F5() { return call::Invoke<int>( 0x6BA55EF6A2A154F5 ) != 0; } // call 0x143CE11C0
	inline bool _0xBCEC04005EA61048( int p0 ) { return call::Invoke<int>( 0xBCEC04005EA61048, p0 ) != 0; } // call 0x143CE1190
	inline bool IS_INTERPOLATING_FROM_SCRIPT_CAMS() { return call::Invoke<int>( 0x138F8EF9DAEDBE35 ) != 0; } // call 0x143CE1160
	inline bool IS_INTERPOLATING_TO_SCRIPT_CAMS() { return call::Invoke<int>( 0x82BEAB87BC5462A5 ) != 0; } // call 0x143CE1130
	inline bool _0x3ADEA79DDF95AD81( void * p0 ) { return call::Invoke<int>( 0x3ADEA79DDF95AD81, p0 ) != 0; } // call 0x143CE1100
	inline bool _0xC2141194B0CD85A4( int p0 ) { return call::Invoke<int>( 0xC2141194B0CD85A4, p0 ) != 0; } // call 0x140762FA0
	inline bool _0x7A09D1B9D71BABC0( int p0, int p1 ) { return call::Invoke<int>( 0x7A09D1B9D71BABC0, p0, p1 ) != 0; } // call 0x143CE10F0
	inline bool _0x2DA75B0B6ABD5FFE( int p0, int p1 ) { return call::Invoke<int>( 0x2DA75B0B6ABD5FFE, p0, p1 ) != 0; } // call 0x143CE10E0
	inline bool IS_PED_DEFENSIVE_AREA_ACTIVE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xBABEDDB8459C2601, p0, p1 ) != 0; } // call 0x143CE1090
	inline bool IS_PED_IN_COMBAT( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x9959D871B7A60E03, p0, p1 ) != 0; } // call 0x14208DB90
	inline bool _0x2BFDD4D201674F42( const Guid & p0 ) { return call::Invoke<int>( 0x2BFDD4D201674F42, p0 ) != 0; } // call 0x143CE1050
	inline bool _0xAFA6B4522B4C26F0( void * p0 ) { return call::Invoke<int>( 0xAFA6B4522B4C26F0, p0 ) != 0; } // call 0x143CE1030
	inline bool STAT_IS_PLAYER_VEHICLE_ABOVE_OCEAN() { return call::Invoke<int>( 0xA9D50FC8EDC2D109 ) != 0; } // call 0x14154C980
	inline bool _0xB462B7D1CCF5FD3E( const Guid & p0 ) { return call::Invoke<int>( 0xB462B7D1CCF5FD3E, p0 ) != 0; } // call 0x145DAD5C0
	inline bool IS_SCREEN_FADED_IN() { return call::Invoke<int>( 0x0430B50DC8065BD9 ) != 0; } // call 0x14208DB80
	inline bool IS_SCREEN_FADED_OUT() { return call::Invoke<int>( 0x20D007B80AB8D37F ) != 0; } // call 0x14208DB70
	inline bool IS_SCREEN_FADING_IN() { return call::Invoke<int>( 0x005D10DBF313339C ) != 0; } // call 0x145DAD5B0
	inline bool IS_SCREEN_FADING_OUT() { return call::Invoke<int>( 0x184772FFFD0C6410 ) != 0; } // call 0x14208DB60
	inline bool IS_SCRIPT_GLOBAL_SHAKING() { return call::Invoke<int>( 0x37FE7726C15C4CAF ) != 0; } // call 0x143CE1010
	inline bool IS_SPHERE_VISIBLE( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x05D67639D16BE4A0, p0, p1 ) != 0; } // call 0x14208DB30
	inline bool _0x1F246A04BDDA99AE( int p0, int p1 ) { return call::Invoke<int>( 0x1F246A04BDDA99AE, p0, p1 ) != 0; } // call 0x143CE1000
	inline bool _0xB6A97E8EE814A32A( void * p0 ) { return call::Invoke<int>( 0xB6A97E8EE814A32A, p0 ) != 0; } // call 0x143CE0FE0
	inline bool _0x29517EB3D1233D86( int p0 ) { return call::Invoke<int>( 0x29517EB3D1233D86, p0 ) != 0; } // call 0x143CE0FD0
	inline bool _0x7989721DEFD1FBB7() { return call::Invoke<int>( 0x7989721DEFD1FBB7 ) != 0; } // call 0x143CE0FC0
	inline void _LOAD_CAMERA_DATA_DICT( int p0 ) { call::InvokeVoid( 0x389BC6BE95B2DDB0, p0 ); } // call 0x143CE0F80
	inline void _0x46CAAF7F04EBA75E( int p0, int p1 ) { call::InvokeVoid( 0x46CAAF7F04EBA75E, p0, p1 ); } // call 0x143CE0F70
	inline void _0xBF05E2EF908F9B47( void * p0 ) { call::InvokeVoid( 0xBF05E2EF908F9B47, p0 ); } // call 0x143CE0F60
	inline void _0xD888AA4834E08439( void * p0, const Guid & p1 ) { call::InvokeVoid( 0xD888AA4834E08439, p0, p1 ); } // call 0x141BF3280
	inline void _0x2B63C47A5A5303F0( int p0 ) { call::InvokeVoid( 0x2B63C47A5A5303F0, p0 ); } // call 0x143CE0F10
	inline bool _0x9E8EDC53B061C128( int p0 ) { return call::Invoke<int>( 0x9E8EDC53B061C128, p0 ) != 0; } // call 0x14294EFF0
	inline bool _0x989C88F1B5DBE932( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x989C88F1B5DBE932, p0, p1, p2, p3 ) != 0; } // call 0x143CE0E60
	inline int _PARSEDDATA_GET_NUM_CHILDREN( int p0, int p1 ) { return call::Invoke<int>( 0xAE6A18549414E972, p0, p1 ); } // call 0x1419FDD90
	inline bool _0x27562CE5E8973564( int p0, int p1, void * p2, void * p3 ) { return call::Invoke<int>( 0x27562CE5E8973564, p0, p1, p2, p3 ) != 0; } // call 0x141663AA0
	inline bool PARSEDDATA_IS_FILE_LOADED( int p0 ) { return call::Invoke<int>( 0x2B9FD3899FC53CA0, p0 ) != 0; } // call 0x145DAD570
	inline int _PARSEDDATA_LOAD_FILE_HASH( int p0 ) { return call::Invoke<int>( 0xA0EA9D0D2682726F, p0 ); } // call 0x143CE0E20
	inline void * _0xBE0CD35CB9D2103D( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0xBE0CD35CB9D2103D, p0, p1, p2 ); } // call 0x143CE0B10
	inline void _PARSEDDATA_UNLOAD_FILE( int p0 ) { call::InvokeVoid( 0x3FA07E46ED6A980F, p0 ); } // call 0x1418343A0
	inline bool _0xEE789FBD9C38EDF3( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0xEE789FBD9C38EDF3, p0, p1, p2, p3 ) != 0; } // call 0x143CE0A90
	inline bool _0x8FC37BBA67E67836( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x8FC37BBA67E67836, p0, p1, p2, p3 ) != 0; } // call 0x143CE09C0
	inline bool _0x8FB1D17D678986D9( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x8FB1D17D678986D9, p0, p1, p2, p3 ) != 0; } // call 0x143CE08F0
	inline bool _0x8D855A807AA0B5BB( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x8D855A807AA0B5BB, p0, p1, p2, p3 ) != 0; } // call 0x143CE0820
	inline bool _0x3D4A679EFA8D90BC( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x3D4A679EFA8D90BC, p0, p1, p2, p3 ) != 0; } // call 0x143CE07A0
	inline bool _0xBC20BCC96319F611( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0xBC20BCC96319F611, p0, p1, p2, p3 ) != 0; } // call 0x143CE06D0
	inline bool _0x1883A66F05E02502( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x1883A66F05E02502, p0, p1, p2, p3 ) != 0; } // call 0x143CE0600
	inline bool _0x393274A71CE3067D( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x393274A71CE3067D, p0, p1, p2, p3 ) != 0; } // call 0x143CE04A0
	inline void PAUSE_CLOCK( bool p0 ) { call::InvokeVoid( 0x6D40C881B2E5A6F3, p0 ); } // call 0x143CE0480
	inline void _0xFBAFD3343AD46B39( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFBAFD3343AD46B39, p0, p1 ); } // call 0x140350170
	inline void _0xDB223C24C0253DD2( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xDB223C24C0253DD2, p0, p1, p2 ); } // call 0x143CE02C0
	inline void POINT_CAM_AT_COORD( int p0, const Guid & p1 ) { call::InvokeVoid( 0xE3C5BF3D6B74C6CB, p0, p1 ); } // call 0x143CE0260
	inline void POINT_CAM_AT_ENTITY( int p0, const Guid & p1, const Guid & p2, bool p3 ) { call::InvokeVoid( 0xF8B2C59E03D79819, p0, p1, p2, p3 ); } // call 0x143CE01A0
	inline void POINT_CAM_AT_PED_BONE( int p0, const Guid & p1, int p2, const Guid & p3, int p4 ) { call::InvokeVoid( 0x631C84D85C0A271F, p0, p1, p2, p3, p4 ); } // call 0x143CE00D0
	inline void _0x9ED8C3C3883D9C74( void * p0, void * p1, int p2, const Guid & p3, void * p4, void * p5 ) { call::InvokeVoid( 0x9ED8C3C3883D9C74, p0, p1, p2, p3, p4, p5 ); } // call 0x143CE0040
	inline void _0x34A1259D3B92244B( void * p0 ) { call::InvokeVoid( 0x34A1259D3B92244B, p0 ); } // call 0x145C59C30
	inline void _0xAD59FE9380432403( void * p0 ) { call::InvokeVoid( 0xAD59FE9380432403, p0 ); } // call 0x143CDFC90
	inline void REGISTER_HATED_TARGETS_AROUND_PED( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0x407CAB016DDD0CFF, p0, p1, p2 ); } // call 0x143CDFC00
	inline void REGISTER_HATED_TARGETS_IN_AREA( const Guid & p0, const Guid & p1, float p2, bool p3 ) { call::InvokeVoid( 0x5C7123A3278C9102, p0, p1, p2, p3 ); } // call 0x143CDF980
	inline void _REACTIVATE_PED_HEADSHOT_EXECUTE_SLOWCAM( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x11C1E06D679085AE, p0, p1, p2 ); } // call 0x143CDF8F0
	inline void _0xD9EA3C9383EA2D5F( void * p0 ) { call::InvokeVoid( 0xD9EA3C9383EA2D5F, p0 ); } // call 0x143CDF8E0
	inline void _0xF0959BCF3DE80019( void * p0, void * p1 ) { call::InvokeVoid( 0xF0959BCF3DE80019, p0, p1 ); } // call 0x143CDF8C0
	inline void _0x8D486C72956C89A0( void * p0, void * p1 ) { call::InvokeVoid( 0x8D486C72956C89A0, p0, p1 ); } // call 0x143CDF8A0
	inline void _0x399E0B206844DDFF( void * p0, void * p1 ) { call::InvokeVoid( 0x399E0B206844DDFF, p0, p1 ); } // call 0x143CDF880
	inline void _0x313A665390F9BECD( void * p0, void * p1 ) { call::InvokeVoid( 0x313A665390F9BECD, p0, p1 ); } // call 0x143CDF860
	inline void _0x582CE5FAC780410F( const Guid & p0, const Guid & p1, float p2, int p3, int p4 ) { call::InvokeVoid( 0x582CE5FAC780410F, p0, p1, p2, p3, p4 ); } // call 0x143CDF570
	inline void REGISTER_TARGET( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x05CB045DD0DA2651, p0, p1, p2 ); } // call 0x143CDF4C0
	inline void _0xA5E119F695244DFB( int p0 ) { call::InvokeVoid( 0xA5E119F695244DFB, p0 ); } // call 0x143CDF4B0
	inline void _0x11DFF31D77ECA3F6( int p0 ) { call::InvokeVoid( 0x11DFF31D77ECA3F6, p0 ); } // call 0x143CDF4A0
	inline void _0x98CB030ADFD471EF( bool p0 ) { call::InvokeVoid( 0x98CB030ADFD471EF, p0 ); } // call 0x145B3CFB0
	inline void _0x07956039D15A7F34( const Guid & p0 ) { call::InvokeVoid( 0x07956039D15A7F34, p0 ); } // call 0x143CDF470
	inline bool _0x35AA1A4E49E43CEA( int p0, int p1 ) { return call::Invoke<int>( 0x35AA1A4E49E43CEA, p0, p1 ) != 0; } // call 0x143CDF450
	inline void _0xACB7F5570B7A3CA0( int p0 ) { call::InvokeVoid( 0xACB7F5570B7A3CA0, p0 ); } // call 0x145DAD550
	inline void _0xE9B709953296CC38( int p0, int p1 ) { call::InvokeVoid( 0xE9B709953296CC38, p0, p1 ); } // call 0x143CDF440
	inline void REMOVE_PED_DEFENSIVE_AREA( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEF8BAF568B2B1FD7, p0, p1 ); } // call 0x143CDF400
	inline void _REMOVE_TARGET( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xC2735C01B8F8163D, p0, p1 ); } // call 0x143CDF380
	inline void RENDER_SCRIPT_CAMS( bool p0, bool p1, int p2, bool p3, bool p4, int p5 ) { call::InvokeVoid( 0x1B6BD1B0CCD7EE98, p0, p1, p2, p3, p4, p5 ); } // call 0x145B7EB50
	inline int _0x79066333149CF13C( const Guid & p0, bool p1, bool p2, int p3 ) { return call::Invoke<int>( 0x79066333149CF13C, p0, p1, p2, p3 ); } // call 0x143CDF0F0
	inline void _0x395269F19E3F424E( void * p0, bool p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x395269F19E3F424E, p0, p1, p2, p3, p4 ); } // call 0x1417CA540
	inline void _0x817B0652BB38D9C2( int p0 ) { call::InvokeVoid( 0x817B0652BB38D9C2, p0 ); } // call 0x143CDF0E0
	inline void _0xDFF0F2C237224174( const Guid & p0 ) { call::InvokeVoid( 0xDFF0F2C237224174, p0 ); } // call 0x143CDF0B0
	inline void _0xCC07BD2C9EB2F4BA( void * p0 ) { call::InvokeVoid( 0xCC07BD2C9EB2F4BA, p0 ); } // call 0x143CDF070
	inline void _0xA2A64F95E82383DD( void * p0 ) { call::InvokeVoid( 0xA2A64F95E82383DD, p0 ); } // call 0x143CDF040
	inline void _0x3B63083E829E8335( void * p0 ) { call::InvokeVoid( 0x3B63083E829E8335, p0 ); } // call 0x143CDF010
	inline void _0x95941094E5DD8264() { call::InvokeVoid( 0x95941094E5DD8264 ); } // call 0x141B43D30
	inline void _0x4AFC387AA4203167() { call::InvokeVoid( 0x4AFC387AA4203167 ); } // call 0x143CDF000
	inline void _0x57A5A5F896D33466() { call::InvokeVoid( 0x57A5A5F896D33466 ); } // call 0x143CDEFF0
	inline void _RESET_MILLISECONDS_PER_GAME_MINUTE() { call::InvokeVoid( 0xD20E6BAF34F4CF18 ); } // call 0x143CDEFE0
	inline void _0x6A7450138E6A4C29() { call::InvokeVoid( 0x6A7450138E6A4C29 ); } // call 0x143CDEFC0
	inline void _0x4CEEDCC24AA10604( int p0, int p1, int p2 ) { call::InvokeVoid( 0x4CEEDCC24AA10604, p0, p1, p2 ); } // call 0x143CDEE60
	inline void _0x3348F633E2487727( int p0, bool p1 ) { call::InvokeVoid( 0x3348F633E2487727, p0, p1 ); } // call 0x143CDECC0
	inline void _SET_ALLOW_CUSTOM_VEHICLE_DRIVE_BY_CAM_THIS_UPDATE( bool p0 ) { call::InvokeVoid( 0x808588301E24E772, p0 ); } // call 0x143CDECA0
	inline void SET_CAM_ACTIVE_WITH_INTERP( int p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x783E537074EA51D6, p0, p1, p2, p3, p4 ); } // call 0x143CDEAA0
	inline void SET_CAM_ACTIVE( int p0, bool p1 ) { call::InvokeVoid( 0x9EC7FF3778D6A435, p0, p1 ); } // call 0x143CDEA40
	inline void SET_CAM_CONTROLS_MINI_MAP_HEADING( int p0, bool p1 ) { call::InvokeVoid( 0x59FFED67E470C31A, p0, p1 ); } // call 0x143CDE9C0
	inline void SET_CAM_FAR_CLIP( int p0, float p1 ) { call::InvokeVoid( 0x09CFDEEEA1CD7E84, p0, p1 ); } // call 0x143CDE960
	inline void _SET_CAM_FOCUS_DISTANCE( int p0, float p1 ) { call::InvokeVoid( 0xE48A98CDEE0CD449, p0, p1 ); } // call 0x143CDE8F0
	inline void SET_CAM_FOV( int p0, float p1 ) { call::InvokeVoid( 0x77262BD6D89991A6, p0, p1 ); } // call 0x145DAD420
	inline void SET_CAM_MOTION_BLUR_STRENGTH( int p0, float p1 ) { call::InvokeVoid( 0x9BE7E061BA0276EC, p0, p1 ); } // call 0x143CDE890
	inline void SET_CAM_NEAR_CLIP( int p0, float p1 ) { call::InvokeVoid( 0x8D59EC9B56DBFD7D, p0, p1 ); } // call 0x143CDE840
	inline void SET_CAM_PARAMS( int p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5, int p6, int p7, int p8, int p9 ) { call::InvokeVoid( 0x47C2B2F55B844000, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x143CDE750
	inline void _0xFA5A25197421F11B( float p0 ) { call::InvokeVoid( 0xFA5A25197421F11B, p0 ); } // call 0x143CDE730
	inline void SET_CINEMATIC_CAM_SHAKE_AMPLITUDE( float p0 ) { call::InvokeVoid( 0x353680C7EFF988BE, p0 ); } // call 0x143CDE700
	inline void SET_CLOCK_DATE( int p0, int p1, int p2 ) { call::InvokeVoid( 0xA9D6BE1DFD52CF6D, p0, p1, p2 ); } // call 0x143CDE6F0
	inline void _0xB8D92EFD5703A770( float p0, bool p1 ) { call::InvokeVoid( 0xB8D92EFD5703A770, p0, p1 ); } // call 0x143CDE620
	inline void SET_COMBAT_FLOAT( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xBE1267E300BE4B4E, p0, p1, p2 ); } // call 0x14208DAD0
	inline void _0x33F3AD9A608AC56E( int p0, void * p1 ) { call::InvokeVoid( 0x33F3AD9A608AC56E, p0, p1 ); } // call 0x143CDE5D0
	inline void _0x969EC4B3DBF5952A( const Guid & p0, int p1 ) { call::InvokeVoid( 0x969EC4B3DBF5952A, p0, p1 ); } // call 0x145DAD3D0
	inline void _SET_CAM_DOF_PARAMS( int p0, void * p1 ) { call::InvokeVoid( 0x0B0E404D1B486BA1, p0, p1 ); } // call 0x143CDE4F0
	inline void _POSIX_TIME_SET_FIELD_1( void * p0, int p1 ) { call::InvokeVoid( 0xC3A458699A45079D, p0, p1 ); } // call 0x145DAD380
	inline void _0x86627FEF930149FE( int p0, const Guid & p1 ) { call::InvokeVoid( 0x86627FEF930149FE, p0, p1 ); } // call 0x143CDE4A0
	inline void _0x480014E54CD33903( int p0, bool p1 ) { call::InvokeVoid( 0x480014E54CD33903, p0, p1 ); } // call 0x143CDC7F0
	inline void _0xC42EE9A73E81C1EC( void * p0, int p1, int p2 ) { call::InvokeVoid( 0xC42EE9A73E81C1EC, p0, p1, p2 ); } // call 0x143CDE450
	inline void _0x0D3F1ADC72DBF7CB( void * p0, int p1 ) { call::InvokeVoid( 0x0D3F1ADC72DBF7CB, p0, p1 ); } // call 0x143CDE410
	inline void _0xDD9AF6E8DA22B212( void * p0, float p1 ) { call::InvokeVoid( 0xDD9AF6E8DA22B212, p0, p1 ); } // call 0x143CDE3D0
	inline void _0xE7B4FE10ADC1E3B8( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0xE7B4FE10ADC1E3B8, p0, p1, p2 ); } // call 0x143CDE210
	inline void _0xCFF9370180BA74AB( void * p0, void * p1 ) { call::InvokeVoid( 0xCFF9370180BA74AB, p0, p1 ); } // call 0x143CDE060
	inline void _0x1DE879FD25AF2169( void * p0, int p1 ) { call::InvokeVoid( 0x1DE879FD25AF2169, p0, p1 ); } // call 0x143CDE040
	inline void _0xD86113579EC79365( void * p0, float p1, bool p2, void * p3 ) { call::InvokeVoid( 0xD86113579EC79365, p0, p1, p2, p3 ); } // call 0x14208DA80
	inline void _0x3A20BEF482A4EB87( void * p0, float p1, bool p2, const Guid & p3, void * p4 ) { call::InvokeVoid( 0x3A20BEF482A4EB87, p0, p1, p2, p3, p4 ); } // call 0x143CDDFE0
	inline void _0x74747C1F19CCFE39( void * p0, float p1, bool p2, void * p3 ) { call::InvokeVoid( 0x74747C1F19CCFE39, p0, p1, p2, p3 ); } // call 0x145BE71A0
	inline void _0x63A4C87D28A78ABD( void * p0, float p1, bool p2, void * p3 ) { call::InvokeVoid( 0x63A4C87D28A78ABD, p0, p1, p2, p3 ); } // call 0x143CDDF90
	inline void _0x5FADB2F0AE3EEE7D( void * p0, float p1, bool p2, const Guid & p3, void * p4 ) { call::InvokeVoid( 0x5FADB2F0AE3EEE7D, p0, p1, p2, p3, p4 ); } // call 0x143CDDF30
	inline int _0x2F6158CF3B9BB53C( bool p0 ) { return call::Invoke<int>( 0x2F6158CF3B9BB53C, p0 ); } // call 0x143CDDF20, always 1
	inline void _0x484E801B01B4B2DF( void * p0, int p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x484E801B01B4B2DF, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14208D9F0
	inline void _0x6F6F1BF6D2B4DF2C( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x6F6F1BF6D2B4DF2C, p0, p1, p2 ); } // call 0x143CDDDF0
	inline void _0x15BCF836160842C5( const Guid & p0, const Guid & p1, float p2, bool p3, int p4, float p5 ) { call::InvokeVoid( 0x15BCF836160842C5, p0, p1, p2, p3, p4, p5 ); } // call 0x1458C0830
	inline void _0x8A3BB2FCB3507760( const Guid & p0, const Guid & p1, bool p2, bool p3, int p4, float p5 ) { call::InvokeVoid( 0x8A3BB2FCB3507760, p0, p1, p2, p3, p4, p5 ); } // call 0x1458D0700
	inline void _0x65F45909812A5248( void * p0, const Guid & p1 ) { call::InvokeVoid( 0x65F45909812A5248, p0, p1 ); } // call 0x140350170
	inline void _0x1484A0E459DAA87E( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1484A0E459DAA87E, p0, p1 ); } // call 0x143CDDC40
	inline bool _0xCE912BD152B1B563( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xCE912BD152B1B563, p0, p1 ) != 0; } // call 0x143CDDBF0
	inline void _0x71172154609F503F( bool p0 ) { call::InvokeVoid( 0x71172154609F503F, p0 ); } // call 0x143CDDBE0
	inline void _0x45F06CF45EEF51DA( int p0 ) { call::InvokeVoid( 0x45F06CF45EEF51DA, p0 ); } // call 0x143CDDBD0
	inline void SET_GAMEPLAY_CAM_SHAKE_AMPLITUDE( float p0 ) { call::InvokeVoid( 0x3B5BB7C7A8F1CA0A, p0 ); } // call 0x143CDDB90
	inline void _0xE72CDC3C0B121FAC( int p0, bool p1 ) { call::InvokeVoid( 0xE72CDC3C0B121FAC, p0, p1 ); } // call 0x143CDDAC0
	inline void _0x7020758A01022391( int p0, float p1 ) { call::InvokeVoid( 0x7020758A01022391, p0, p1 ); } // call 0x143CDDA90
	inline void _0x6DA2FD9E44C7B556( int p0, bool p1 ) { call::InvokeVoid( 0x6DA2FD9E44C7B556, p0, p1 ); } // call 0x143CDD8A0
	inline void _0x4B5929AFD4A6BC22( int p0, bool p1 ) { call::InvokeVoid( 0x4B5929AFD4A6BC22, p0, p1 ); } // call 0x143CDC810
	inline void _POSIX_TIME_SET_HOUR( void * p0, int p1 ) { call::InvokeVoid( 0xCE7502732F028AF2, p0, p1 ); } // call 0x145DAD320
	inline void _0x87417DE2610632F0( int p0, bool p1 ) { call::InvokeVoid( 0x87417DE2610632F0, p0, p1 ); } // call 0x143CDC8B0
	inline void _0xDFA4DD96B0DE810E( int p0, int p1, int p2 ) { call::InvokeVoid( 0xDFA4DD96B0DE810E, p0, p1, p2 ); } // call 0x143CDD840
	inline void _0xD4A6336CBA38DA2B( float p0 ) { call::InvokeVoid( 0xD4A6336CBA38DA2B, p0 ); } // call 0x143CDD810
	inline void SET_MILLISECONDS_PER_GAME_MINUTE( int p0 ) { call::InvokeVoid( 0xB7253097FB1124C7, p0 ); } // call 0x143CDD800
	inline void _POSIX_TIME_SET_FIELD_2( void * p0, int p1 ) { call::InvokeVoid( 0xB973BE8AF0D5B150, p0, p1 ); } // call 0x145DAD2C0
	inline void _POSIX_TIME_SET_FIELD_3( void * p0, int p1 ) { call::InvokeVoid( 0x7C6034E238A3B554, p0, p1 ); } // call 0x145DAD270
	inline void _0x03E1D92B25423A35( bool p0 ) { call::InvokeVoid( 0x03E1D92B25423A35, p0 ); } // call 0x143CDD7F0
	inline void _0x9B68CBAF97FBC591( const Guid & p0, int p1 ) { call::InvokeVoid( 0x9B68CBAF97FBC591, p0, p1 ); } // call 0x14208D9A0
	inline void _0x8D4C9CA7B13B15D0( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8D4C9CA7B13B15D0, p0, p1 ); } // call 0x143CDD7C0
	inline void SET_PED_COMBAT_ABILITY( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC94D0257389DD3F2, p0, p1 ); } // call 0x14208D970
	inline void SET_PED_COMBAT_ATTRIBUTES( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xF86A1FE660886B8C, p0, p1, p2 ); } // call 0x14208D8A0
	inline void _SET_PED_COMBAT_BEHAVIOUR( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8F444F566DC75C26, p0, p1 ); } // call 0x143CDD760
	inline void _0x8CC3E571D2F493D1( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8CC3E571D2F493D1, p0, p1 ); } // call 0x143CDD710
	inline void _SET_PED_COMBAT_ATTRIBUTE_HASH( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBE1B8DA3428AAFFE, p0, p1 ); } // call 0x145DAD260
	inline void _0x65906998C42CE8FF( const Guid & p0, int p1 ) { call::InvokeVoid( 0x65906998C42CE8FF, p0, p1 ); } // call 0x143CDD660
	inline void SET_PED_COMBAT_MOVEMENT( const Guid & p0, int p1 ) { call::InvokeVoid( 0x65042FA8B2635EFF, p0, p1 ); } // call 0x145DAD230
	inline void SET_PED_COMBAT_RANGE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x4DC1B684C39F98B8, p0, p1 ); } // call 0x145DAD200
	inline void _SET_PED_COMBAT_STYLE_MOD( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x5917EB1574E171CA, p0, p1, p2 ); } // call 0x143CDD5F0
	inline void _SET_PED_COMBAT_STYLE( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x8BC575A37533FAF9, p0, p1, p2, p3 ); } // call 0x1418DA790
	inline void _0x82DFA1E171C31EAE( const Guid & p0, const Guid & p1, float p2, float p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x82DFA1E171C31EAE, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143CDD4D0
	inline void SET_PED_DEFENSIVE_AREA_DIRECTION( const Guid & p0, const Vec3 & p1, int p2 ) { call::InvokeVoid( 0xC5B50052BEC39389, p0, p1, p2 ); } // call 0x143CDD470
	inline void _0xCC6FFA99B91E0EFC( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0xCC6FFA99B91E0EFC, p0, p1, p2, p3 ); } // call 0x1418F8340
	inline void SET_PED_DEFENSIVE_AREA_VOLUME( const Guid & p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x7EBB327E03C24663, p0, p1, p2, p3, p4 ); } // call 0x143CDD3A0
	inline void _SET_PED_DEFENSIVE_SPHERE_ATTACHED_TO_ENTITY( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5 ) { call::InvokeVoid( 0x9BF4C613E7ABDE83, p0, p1, p2, p3, p4, p5 ); } // call 0x143CDD260
	inline void _0x27BE6103257184C7( const Guid & p0, int p1 ) { call::InvokeVoid( 0x27BE6103257184C7, p0, p1 ); } // call 0x143CDD1D0
	inline void SET_PED_FIRING_PATTERN( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5ED52756653A880A, p0, p1 ); } // call 0x143CDD150
	inline void _0xACC25696A15377DC( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xACC25696A15377DC, p0, p1, p2 ); } // call 0x141C19CB0
	inline void _0x6FFAB5DFE61D6A06( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6FFAB5DFE61D6A06, p0, p1 ); } // call 0x143CDCFF0
	inline void _0x55B556B1A49A69CE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x55B556B1A49A69CE, p0, p1 ); } // call 0x143CDCF60
	inline void SET_PED_SHOOT_RATE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x66F8AD239EB25FDD, p0, p1 ); } // call 0x143CDCEF0
	inline void SET_PED_SPHERE_DEFENSIVE_AREA( const Guid & p0, const Guid & p1, float p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0x8C68B7FB62CEAE5C, p0, p1, p2, p3, p4, p5 ); } // call 0x141C3C6D0
	inline void SET_PED_TARGET_LOSS_RESPONSE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x67DC25B5F8FC46F8, p0, p1 ); } // call 0x14208D870
	inline void _0xAAB2F810D2AA2CDC( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAAB2F810D2AA2CDC, p0, p1 ); } // call 0x143CDCEC0
	inline void _0x7C3F6121E0BB481D( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x7C3F6121E0BB481D, p0, p1, p2 ); } // call 0x143CDCE60
	inline void _0x8667064CC3AD657D( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x8667064CC3AD657D, p0, p1, p2 ); } // call 0x143CDCE10
	inline void _0x160F24D0D535E0F7() { call::InvokeVoid( 0x160F24D0D535E0F7 ); } // call 0x143CDCE00
	inline void _0xCD53FC8437702511( float p0 ) { call::InvokeVoid( 0xCD53FC8437702511, p0 ); } // call 0x143CDCDC0
	inline void _0x3F742D3AE00F6D4C( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x3F742D3AE00F6D4C, p0, p1, p2 ); } // call 0x143CDCCD0
	inline void _POSIX_TIME_SET_FIELD_4( void * p0, int p1 ) { call::InvokeVoid( 0xAF864E5A1784B7A6, p0, p1 ); } // call 0x145DAD1A0
	inline void _0xA5376627704B4511( float p0, float p1 ) { call::InvokeVoid( 0xA5376627704B4511, p0, p1 ); } // call 0x143CDCC50
	inline void _0xE4DF10F9E84EFF56( bool p0 ) { call::InvokeVoid( 0xE4DF10F9E84EFF56, p0 ); } // call 0x143CDCBF0
	inline void _0xF7049FB4CE6EA969( int p0, int p1 ) { call::InvokeVoid( 0xF7049FB4CE6EA969, p0, p1 ); } // call 0x143CDC790
	inline void _0x627AE424B521075B( int p0, int p1 ) { call::InvokeVoid( 0x627AE424B521075B, p0, p1 ); } // call 0x143CDC780
	inline void _0x4FE6BB85FEA33ED6( int p0, bool p1 ) { call::InvokeVoid( 0x4FE6BB85FEA33ED6, p0, p1 ); } // call 0x143CDC770
	inline void _0x1E41D470FA1C2965( bool p0 ) { call::InvokeVoid( 0x1E41D470FA1C2965, p0 ); } // call 0x143CDC760
	inline void _0xF8AF6C4B3908C2AD( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF8AF6C4B3908C2AD, p0, p1 ); } // call 0x140D35050
	inline void _0x9A7EE6A1D6661AD0( int p0 ) { call::InvokeVoid( 0x9A7EE6A1D6661AD0, p0 ); } // call 0x143CDC750
	inline void _0xF800DCFF50A3EC2B( bool p0 ) { call::InvokeVoid( 0xF800DCFF50A3EC2B, p0 ); } // call 0x143CDC740
	inline void _0x701688175A848643( int p0 ) { call::InvokeVoid( 0x701688175A848643, p0 ); } // call 0x143CDC730
	inline void _0xEDE645B8F66C2A6D( int p0, int p1 ) { call::InvokeVoid( 0xEDE645B8F66C2A6D, p0, p1 ); } // call 0x143CDC6B0
	inline void _POSIX_TIME_SET_FIELD_5( void * p0, int p1 ) { call::InvokeVoid( 0x323021395B59566A, p0, p1 ); } // call 0x145DAD110
	inline void SHAKE_CAM( int p0, int p1, float p2 ) { call::InvokeVoid( 0x2FAF2B180658430A, p0, p1, p2 ); } // call 0x143CDC640
	inline void SHAKE_CINEMATIC_CAM( int p0, float p1 ) { call::InvokeVoid( 0x5C4C3EF3514BE106, p0, p1 ); } // call 0x143CDC600
	inline void SHAKE_GAMEPLAY_CAM( int p0, float p1 ) { call::InvokeVoid( 0xAFADFAD6264CE4B9, p0, p1 ); } // call 0x143CDC5C0
	inline void SHAKE_SCRIPT_GLOBAL( int p0, float p1 ) { call::InvokeVoid( 0x3AE90DD31506F196, p0, p1 ); } // call 0x143CDC580
	inline void _0xBAF8F65A463DFB9E( int p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xBAF8F65A463DFB9E, p0, p1, p2 ); } // call 0x143CDC560
	inline void _0x16BDCCE79127C2CE( int p0, const Guid & p1 ) { call::InvokeVoid( 0x16BDCCE79127C2CE, p0, p1 ); } // call 0x143CDC540
	inline void _0x47ED6DBD9052004A( void * p0, float p1, bool p2 ) { call::InvokeVoid( 0x47ED6DBD9052004A, p0, p1, p2 ); } // call 0x143CDC4F0
	inline void _0x560B2C8F98982057( void * p0, float p1, bool p2, const Guid & p3 ) { call::InvokeVoid( 0x560B2C8F98982057, p0, p1, p2, p3 ); } // call 0x143CDC490
	inline void _0x20EC7702F599BCE0( void * p0, float p1, bool p2 ) { call::InvokeVoid( 0x20EC7702F599BCE0, p0, p1, p2 ); } // call 0x143CDC440
	inline void _0x3CE0D06D17E5230F( void * p0, float p1, bool p2 ) { call::InvokeVoid( 0x3CE0D06D17E5230F, p0, p1, p2 ); } // call 0x143CDC3F0
	inline void _0x5372511E1F717AFE( void * p0, float p1, bool p2, const Guid & p3 ) { call::InvokeVoid( 0x5372511E1F717AFE, p0, p1, p2, p3 ); } // call 0x143CDC390
	inline void _0x0AA7656EB23C0C68() { call::InvokeVoid( 0x0AA7656EB23C0C68 ); } // call 0x143CDC210
	inline void _0x0F64267B5E4B98B2( int p0 ) { call::InvokeVoid( 0x0F64267B5E4B98B2, p0 ); } // call 0x143CDC200
	inline bool _0x82206BF62D26A401( const Guid & p0 ) { return call::Invoke<int>( 0x82206BF62D26A401, p0 ) != 0; } // call 0x143CDC1B0
	inline void STOP_CAM_POINTING( int p0 ) { call::InvokeVoid( 0xCA838E0E35E4CF5C, p0 ); } // call 0x143CDC160
	inline void STOP_CAM_SHAKING( int p0, bool p1 ) { call::InvokeVoid( 0x8F99EB4F48733B4B, p0, p1 ); } // call 0x143CDC110
	inline void STOP_CINEMATIC_CAM_SHAKING( bool p0 ) { call::InvokeVoid( 0xE785627253B5B4E5, p0 ); } // call 0x143CDC0F0
	inline void _0x2FD87D99797956E1( bool p0 ) { call::InvokeVoid( 0x2FD87D99797956E1, p0 ); } // call 0x143CDC0D0
	inline void STOP_GAMEPLAY_CAM_SHAKING( bool p0 ) { call::InvokeVoid( 0x6F049A061F21BC2D, p0 ); } // call 0x145DAD0F0
	inline void _0xEE35B42DB169C5D0( bool p0, float p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0xEE35B42DB169C5D0, p0, p1, p2, p3, p4 ); } // call 0x143CDC0A0
	inline void STOP_RENDERING_SCRIPT_CAMS_USING_CATCH_UP( bool p0, float p1, int p2, bool p3 ) { call::InvokeVoid( 0x30F1AEAC73838008, p0, p1, p2, p3 ); } // call 0x143CDBFB0
	inline void STOP_SCRIPT_GLOBAL_SHAKING( bool p0 ) { call::InvokeVoid( 0x06AE570AB66D82EB, p0 ); } // call 0x143CDBF90
	inline bool _0xD439F72934628532( const Guid & p0 ) { return call::Invoke<int>( 0xD439F72934628532, p0 ) != 0; } // call 0x143CDBF40
	inline bool _0xC3485200EFB3AAFE( int p0 ) { return call::Invoke<int>( 0xC3485200EFB3AAFE, p0 ) != 0; } // call 0x143CDBDF0
	inline void _0xE464B64A5E486E31( void * p0, int p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xE464B64A5E486E31, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145DAD050
	inline void _POSIX_TIME_SUBTRACT_SECONDS( void * p0, int p1 ) { call::InvokeVoid( 0x14C14198DE653C4E, p0, p1 ); } // call 0x143CDBDE0
	inline bool _0xF4BD6D25E52E1D3E( int p0 ) { return call::Invoke<int>( 0xF4BD6D25E52E1D3E, p0 ) != 0; } // call 0x143CDBC60
	inline void _CONVERT_POSIX_TIME_2( int p0, void * p1, void * p2, void * p3, const Guid & p4, void * p5 ) { call::InvokeVoid( 0xB0C7B08B39252AA9, p0, p1, p2, p3, p4, p5 ); } // call 0x1413D9CB0
	inline void _0x2C3F3E766539A5C9() { call::InvokeVoid( 0x2C3F3E766539A5C9 ); } // call 0x143CDBC40
	inline void _0x9EFCFC119E5203FE() { call::InvokeVoid( 0x9EFCFC119E5203FE ); } // call 0x143CDBC20
	inline bool _0xAF373E716D510F6C( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xAF373E716D510F6C, p0, p1 ) != 0; } // call 0x143CDBB10
	inline bool _0x1709ABE3666B28F6( int p0, void * p1 ) { return call::Invoke<int>( 0x1709ABE3666B28F6, p0, p1 ) != 0; } // call 0x143CDBAE0
	inline bool _0xECBFED88A18A9D7F( void * p0, void * p1, int p2, const Guid & p3, void * p4, void * p5 ) { return call::Invoke<int>( 0xECBFED88A18A9D7F, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143CDB8A0
	inline int _0x9DBD999782D7B7F1( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x9DBD999782D7B7F1, p0, p1 ); } // call 0x143CDB790, always 0
	inline void _0xA69C6CB4B1160F03() { call::InvokeVoid( 0xA69C6CB4B1160F03 ); } // call 0x143CDB780
	inline void _0xA47B83E466CA7A14() { call::InvokeVoid( 0xA47B83E466CA7A14 ); } // call 0x143CDB770
	inline void _0xC4988E95A49C8290( const Guid & p0 ) { call::InvokeVoid( 0xC4988E95A49C8290, p0 ); } // call 0x143CDB6F0
	inline void _0xC8464BDF931E95A6( int p0 ) { call::InvokeVoid( 0xC8464BDF931E95A6, p0 ); } // call 0x143CDB6E0
	inline void _0x9B1C7A04C6E4296C( int p0 ) { call::InvokeVoid( 0x9B1C7A04C6E4296C, p0 ); } // call 0x143CDB6D0
	inline void _UNLOAD_CAMERA_DATA_DICT( int p0 ) { call::InvokeVoid( 0x6C6C9CD486741BC3, p0 ); } // call 0x143CDB690
	inline void _0xAE2AA13AB3174218( int p0, int p1 ) { call::InvokeVoid( 0xAE2AA13AB3174218, p0, p1 ); } // call 0x143CDB680
	inline void _0x10793BF8FF8B4B75( void * p0 ) { call::InvokeVoid( 0x10793BF8FF8B4B75, p0 ); } // call 0x143CDB670
	inline void _0xF25ED533A8CC8962( void * p0 ) { call::InvokeVoid( 0xF25ED533A8CC8962, p0 ); } // call 0x143CDB3F0
	inline void _0xF003D3B9496D287E() { call::InvokeVoid( 0xF003D3B9496D287E ); } // call 0x143CDB3D0
	inline void _0x8508E2CB3193B91F( void * p0 ) { call::InvokeVoid( 0x8508E2CB3193B91F, p0 ); } // call 0x143CDB3C0
	inline void _0xCBD31FB762AAE2C8( void * p0 ) { call::InvokeVoid( 0xCBD31FB762AAE2C8, p0 ); } // call 0x143CDB3B0
	inline void _0x281B084452BF53D8( void * p0 ) { call::InvokeVoid( 0x281B084452BF53D8, p0 ); } // call 0x143CDB3A0
	inline void _0x7D23A5EF4A67E1DF( void * p0 ) { call::InvokeVoid( 0x7D23A5EF4A67E1DF, p0 ); } // call 0x143CDB390
	inline void _0x719237E0C685CB26( bool p0, bool p1, const Guid & p2, const Guid & p3, const Guid & p4, float p5 ) { call::InvokeVoid( 0x719237E0C685CB26, p0, p1, p2, p3, p4, p5 ); } // call 0x143CDB250
	inline bool _0x8EB367D7044B2F79( int p0 ) { return call::Invoke<int>( 0x8EB367D7044B2F79, p0 ) != 0; } // call 0x143CDB0C0
	inline bool _0x421665A2B8669A5F( int p0, int p1 ) { return call::Invoke<int>( 0x421665A2B8669A5F, p0, p1 ) != 0; } // call 0x143CDB090
	inline bool _0xB10C245BE06C34AA( int p0 ) { return call::Invoke<int>( 0xB10C245BE06C34AA, p0 ) != 0; } // call 0x143CDB070
	inline void _0x684AEED2590D8249( int p0, int p1 ) { call::InvokeVoid( 0x684AEED2590D8249, p0, p1 ); } // call 0x143CDB030
	inline bool _0xAAFE785D7DF794DE( int p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0xAAFE785D7DF794DE, p0, p1, p2, p3 ) != 0; } // call 0x143CDAFC0
	inline bool _0x79E95F6C9DC103FC( int p0, int p1 ) { return call::Invoke<int>( 0x79E95F6C9DC103FC, p0, p1 ) != 0; } // call 0x143CDAF70
	inline void _0x28DE783E70651B27( int p0 ) { call::InvokeVoid( 0x28DE783E70651B27, p0 ); } // call 0x143CDAF60
	inline Vec3 GET_PED_DEFENSIVE_AREA_POSITION( const Guid & p0, int p1 ) { return call::Invoke<Vec3>( 0x9226B32EC3F94787, p0, p1 ); } // call 0x143CDAF00
	inline bool DECOR_SET_BOOL( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x64E3C88D01D91B9F, p0, p1, p2 ) != 0; } // call 0x143CDAE90
	inline bool DECOR_SET_INT( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xAD59F6F01770B280, p0, p1, p2 ) != 0; } // call 0x143CDAE20
	inline bool _0xC7E1919B2766AE15( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0xC7E1919B2766AE15, p0, p1, p2 ) != 0; } // call 0x143CDACE0
	inline bool DECOR_SET_STRING( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x00850203F98E3E5C, p0, p1, p2 ) != 0; } // call 0x143CDABD0
	inline bool DECOR_EXIST_ON( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xCB9B2320262E3240, p0, p1 ) != 0; } // call 0x143CDAB90
	inline bool DECOR_GET_BOOL( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x8E544E68210C0E4F, p0, p1 ) != 0; } // call 0x143CDAB20
	inline int DECOR_GET_INT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x889D0264BB249D8D, p0, p1 ); } // call 0x143CDAAB0
	inline void * _0x6B9D823F6721FBB8( const Guid & p0, int p1 ) { return call::Invoke<void *>( 0x6B9D823F6721FBB8, p0, p1 ); } // call 0x143CDAA40
	inline int _0x3B4DC664B99D2889( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x3B4DC664B99D2889, p0, p1 ); } // call 0x143CDA9C0
	inline void _0x59921BFD86FE1993() { call::InvokeVoid( 0x59921BFD86FE1993 ); } // call 0x1457681B0
	inline bool DECOR_IS_REGISTERED_AS_TYPE( int p0, int p1 ) { return call::Invoke<int>( 0x3F960D8D8DCAAD87, p0, p1 ) != 0; } // call 0x143CDA960
	inline void DECOR_REGISTER_LOCK() { call::InvokeVoid( 0x973E4D2E393FF19E ); } // call 0x143CDA950
	inline void _DECOR_REGISTER_NETWORKED( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x7748093DBA78C8B0, p0, p1, p2 ); } // call 0x143CDA930
	inline void DECOR_REGISTER( int p0, int p1 ) { call::InvokeVoid( 0xB1C3C94CF4DAC29B, p0, p1 ); } // call 0x143CDA920
	inline void _0xB6D82EB7FC834996() { call::InvokeVoid( 0xB6D82EB7FC834996 ); } // call 0x143CDA910
	inline bool DECOR_REMOVE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x85F775E2D4580A78, p0, p1 ) != 0; } // call 0x143CDA8D0
	inline void _0x3F7352F891FCAF8B( bool p0 ) { call::InvokeVoid( 0x3F7352F891FCAF8B, p0 ); } // call 0x143CDA8C0
	inline bool DECOR_SET_TIME( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xD7B73299BFA908E6, p0, p1, p2 ) != 0; } // call 0x143CDA840
	inline void * _0x030D885829952274( void * p0 ) { return call::Invoke<void *>( 0x030D885829952274, p0 ); } // call 0x143DDFC50
	inline void * _0xED16F67F17EC96DA( void * p0 ) { return call::Invoke<void *>( 0xED16F67F17EC96DA, p0 ); } // call 0x143DDFC30
	inline void _0xE45695FB6E92CCDA( void * p0 ) { call::InvokeVoid( 0xE45695FB6E92CCDA, p0 ); } // call 0x143DDF920
	inline void SET_THIS_THREAD_PRIORITY( int p0 ) { call::InvokeVoid( 0x0D120D5EBD49A211, p0 ); } // call 0x141564B30
	inline void _0x0DBE8AFEE93E1FA1( void * p0 ) { call::InvokeVoid( 0x0DBE8AFEE93E1FA1, p0 ); } // call 0x143DDF610
	inline int _0x5B66B36A0DF963D0( void * p0, void * p1 ) { return call::Invoke<int>( 0x5B66B36A0DF963D0, p0, p1 ); } // call 0x142098C60
	inline int START_NEW_SCRIPT_WITH_NAME_HASH( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x5ACCC56D14E3983C, p0, p1, p2 ); } // call 0x143DDF4F0
	inline void ACTIVATE_INTERIOR_ENTITY_SET( int p0, int p1, int p2, bool p3 ) { call::InvokeVoid( 0xEE3128C6E8B2F554, p0, p1, p2, p3 ); } // call 0x143EB97B0
	inline void _0x26FA619ECE2C18F9( int p0, int p1 ) { call::InvokeVoid( 0x26FA619ECE2C18F9, p0, p1 ); } // call 0x143EB9750
	inline void _0x9016459C981FF906( const Guid & p0 ) { call::InvokeVoid( 0x9016459C981FF906, p0 ); } // call 0x143EB9720
	inline bool GET_LINE_PLANE_INTERSECTION( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, void * p4 ) { return call::Invoke<int>( 0x3BD7DA745495FB31, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EB96B0
	inline void _0x075570F6E288FDC5( int p0 ) { call::InvokeVoid( 0x075570F6E288FDC5, p0 ); } // call 0x143EB9680
	inline void _0x9E1672BF38BA217A( int p0, int p1 ) { call::InvokeVoid( 0x9E1672BF38BA217A, p0, p1 ); } // call 0x143EB9650
	inline int _0x428C3B6501DBFE54( int p0 ) { return call::Invoke<int>( 0x428C3B6501DBFE54, p0 ); } // call 0x143EB9620
	inline int _INSERT_DISPATCH_BLOCKING_SPHERE( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x55DF89ED587EA8DF, p0, p1 ); } // call 0x143EB9600
	inline int _ADD_DISPATCH_SPAWN_BLOCKING_AREA( int p0 ) { return call::Invoke<int>( 0xF7BDEBD95D2A5D9D, p0 ); } // call 0x143EB95D0
	inline int _0x8575899695989DB0( int p0, void * p1 ) { return call::Invoke<int>( 0x8575899695989DB0, p0, p1 ); } // call 0x143EB95A0
	inline bool _0x702229C7017811F7( int p0, void * p1 ) { return call::Invoke<int>( 0x702229C7017811F7, p0, p1 ) != 0; } // call 0x143EB9560
	inline bool _0x3E3C457F9E0D201B( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x3E3C457F9E0D201B, p0, p1, p2 ) != 0; } // call 0x143EB94C0
	inline int _INSERT_POP_MULTIPLIER_SPHERE() { return call::Invoke<int>( 0x2E89A454BD6A8373 ); } // inline, always 18446744073709551615
	inline void SET_STUNT_JUMPS_CAN_TRIGGER( bool p0 ) { call::InvokeVoid( 0x58B086DFD377A745, p0 ); } // call 0x143EB94A0
	inline void SET_THIS_SCRIPT_CAN_BE_PAUSED( bool p0 ) { call::InvokeVoid( 0x860915E7CDEAC891, p0 ); } // call 0x143EB9470
	inline void * _0xCB938A84ADA7AA53( const Guid & p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0xCB938A84ADA7AA53, p0, p1, p2, p3 ); } // call 0x143EB9110
	inline bool _0x33E80177B03DA5B6( const Guid & p0, void * p1, int p2, bool p3 ) { return call::Invoke<int>( 0x33E80177B03DA5B6, p0, p1, p2, p3 ) != 0; } // call 0x143EB8F90
	inline void _0x1CBAF3CD83359F0E() { call::InvokeVoid( 0x1CBAF3CD83359F0E ); } // inline
	inline bool _0xCCDE4ED762A365A5( const Guid & p0 ) { return call::Invoke<int>( 0xCCDE4ED762A365A5, p0 ) != 0; } // call 0x143EB8F60
	inline bool _0x6FD10A05F266475D( int p0, bool p1 ) { return call::Invoke<int>( 0x6FD10A05F266475D, p0, p1 ) != 0; } // call 0x143EB8F10
	inline bool ARE_WITNESSES_ACTIVE( const Guid & p0 ) { return call::Invoke<int>( 0xD7790B74961E7E88, p0 ) != 0; } // call 0x140FC5FB0
	inline bool _ARE_LAW_PEDS_ENABLED_FOR_TRAIN( const Guid & p0 ) { return call::Invoke<int>( 0x9CA6B8E35DD3B90E, p0 ) != 0; } // call 0x143EB8EC0
	inline int _0x21066F23131802B8() { return call::Invoke<int>( 0x21066F23131802B8 ); } // inline, always 0
	inline void _0x6943D1B100141A55( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x6943D1B100141A55, p0, p1, p2 ); } // call 0x143EB8E30
	inline void _0xD249F5808AAA44B2() { call::InvokeVoid( 0xD249F5808AAA44B2 ); } // call 0x143EB8E20
	inline int _0x7F5ACEFFA35F1771() { return call::Invoke<int>( 0x7F5ACEFFA35F1771 ); } // call 0x143EB8E00
	inline void * _0x1AF16A33F5E8CA9A( void * p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<void *>( 0x1AF16A33F5E8CA9A, p0, p1, p2 ); } // call 0x143EB8AA0
	inline bool _0xF67692D39CA33C5A( bool p0 ) { return call::Invoke<int>( 0xF67692D39CA33C5A, p0 ) != 0; } // call 0x143EB8870
	inline void CANCEL_STUNT_JUMP() { call::InvokeVoid( 0xF5035A70634ED585 ); } // call 0x143EB8850
	inline void _0x9C98EADF5915924A() { call::InvokeVoid( 0x9C98EADF5915924A ); } // call 0x1458A37F0
	inline void CLEAR_AREA( const Guid & p0, float p1, void * p2 ) { call::InvokeVoid( 0x15882A4EC477D569, p0, p1, p2 ); } // call 0x145A9A300
	inline void _0xDE5E897C76041647( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDE5E897C76041647, p0, p1 ); } // call 0x143EB8810
	inline void _CLEAR_ITEMSET( int p0 ) { call::InvokeVoid( 0xF6411EB9DF5B40F1, p0 ); } // call 0x143EB87F0
	inline void _0xD5D7B19505934E00() { call::InvokeVoid( 0xD5D7B19505934E00 ); } // call 0x143EB87E0
	inline void _0x3A650F2D87854D7D( const Guid & p0 ) { call::InvokeVoid( 0x3A650F2D87854D7D, p0 ); } // call 0x143EB8780
	inline void _0x769471CF0B53E802( const Guid & p0 ) { call::InvokeVoid( 0x769471CF0B53E802, p0 ); } // call 0x143EB8730
	inline void _0x3A56D3FE817FF82F() { call::InvokeVoid( 0x3A56D3FE817FF82F ); } // call 0x143EB8720
	inline void _0x0E31A388B1913533( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0E31A388B1913533, p0, p1 ); } // call 0x143EB86D0
	inline void CLEAR_ROOM_FOR_ENTITY( const Guid & p0 ) { call::InvokeVoid( 0x4035EC575E89D2A4, p0 ); } // call 0x143EB85E0
	inline void CLEAR_SCENARIO_SPAWN_HISTORY() { call::InvokeVoid( 0x06F0F25CE8AA699A ); } // call 0x143EB85D0
	inline void _0x43B461B03BE025BF( int p0, int p1 ) { call::InvokeVoid( 0x43B461B03BE025BF, p0, p1 ); } // call 0x143EB85C0
	inline void _0xCE775B6F898FBB90( int p0, void * p1 ) { call::InvokeVoid( 0xCE775B6F898FBB90, p0, p1 ); } // call 0x145972BF0
	inline void _CLEAR_VOLUME_AREA( int p0, void * p1 ) { call::InvokeVoid( 0xC681A377D032AD75, p0, p1 ); } // call 0x143EB8590
	inline void _0xA117AF47CF2C2E11() { call::InvokeVoid( 0xA117AF47CF2C2E11 ); } // call 0x143EB8500
	inline Guid GET_CLOSEST_POINT_ON_LINE( const Guid & p0, const Guid & p1, const Guid & p2, int p3 ) { return call::Invoke<Guid>( 0x65313A107C5339A2, p0, p1, p2, p3 ); } // call 0x145EFF550
	inline float GET_RATIO_OF_CLOSEST_POINT_ON_LINE( const Guid & p0, const Guid & p1, const Guid & p2, bool p3 ) { return call::Invoke<float>( 0xC1E9863F280D9A9B, p0, p1, p2, p3 ); } // call 0x143EB8440
	inline bool _0xC4A66B60B1AB2291( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC4A66B60B1AB2291, p0, p1 ) != 0; } // call 0x143EB83C0
	inline bool _0xFE3B247C095DE5E5( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xFE3B247C095DE5E5, p0, p1, p2 ) != 0; } // call 0x143EB83B0
	inline bool _0x01905CE10F8F2159( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x01905CE10F8F2159, p0, p1 ) != 0; } // call 0x143EB8330
	inline bool _0xB50C7619AE6B8700( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xB50C7619AE6B8700, p0, p1 ) != 0; } // call 0x143EB82B0
	inline int _FORCE_LAW_ON_LOCAL_PLAYER_IMMEDIATELY( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x3C94A39B6A9AEF07, p0, p1, p2 ); } // call 0x140350170
	inline int _0x4E6568CC610F8304( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x4E6568CC610F8304, p0, p1, p2 ); } // call 0x143EB8160
	inline int CREATE_ITEMSET( bool p0 ) { return call::Invoke<int>( 0xCCDFF9A55E50E9F7, p0 ); } // call 0x140D3B8E0
	inline void * _0x38DF8677F06E106C( int p0, const Guid & p1, const Guid & p2, bool p3, void * p4, int p5 ) { return call::Invoke<void *>( 0x38DF8677F06E106C, p0, p1, p2, p3, p4, p5 ); } // call 0x143EB6980
	inline int _CREATE_LAW_DISPATCH_RESPONSE_FOR_COORDS( const Guid & p0, const Vec3 & p1, int p2, int p3, int p4, int p5, int p6 ) { return call::Invoke<int>( 0x5B81B0768A340DF4, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143EB66F0
	inline bool _0xBC7A23E46395D471( int p0, int p1 ) { return call::Invoke<int>( 0xBC7A23E46395D471, p0, p1 ) != 0; } // call 0x143EB66E0
	inline void DELETE_INCIDENT( int p0 ) { call::InvokeVoid( 0x9551F511A302F0F2, p0 ); } // call 0x143EB66C0
	inline void DESTROY_ITEMSET( int p0 ) { call::InvokeVoid( 0xEFAB646D8ED43960, p0 ); } // call 0x140A54D60
	inline void _0x7E91805A03AEDDFF( int p0 ) { call::InvokeVoid( 0x7E91805A03AEDDFF, p0 ); } // call 0x143EB6340
	inline void _0x6BB683296837DCDB() { call::InvokeVoid( 0x6BB683296837DCDB ); } // call 0x143EB6330
	inline void _0xAEB8E37D5C576D96() { call::InvokeVoid( 0xAEB8E37D5C576D96 ); } // call 0x143EB6320
	inline void _0x26C0FED09E467C98( const Guid & p0 ) { call::InvokeVoid( 0x26C0FED09E467C98, p0 ); } // call 0x143EB62E0
	inline bool _DOES_ITEM_HAVE_VALID_BASE( int p0 ) { return call::Invoke<int>( 0x36387E8742391C9B, p0 ) != 0; } // call 0x141657510
	inline bool _0xE1E167B6AC1CD34E( void * p0, int p1 ) { return call::Invoke<int>( 0xE1E167B6AC1CD34E, p0, p1 ) != 0; } // call 0x143EB62D0
	inline bool _0x28E82D6395957260( void * p0, int p1 ) { return call::Invoke<int>( 0x28E82D6395957260, p0, p1 ) != 0; } // call 0x143EB62C0
	inline bool _0x96E960A6566F49B5( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x96E960A6566F49B5, p0, p1 ) != 0; } // call 0x143EB6250
	inline bool _0x99AD1AF85893C271( int p0, int p1 ) { return call::Invoke<int>( 0x99AD1AF85893C271, p0, p1 ) != 0; } // call 0x143EB6240
	inline bool _0xB92BEDE7C6CCDCA1( int p0 ) { return call::Invoke<int>( 0xB92BEDE7C6CCDCA1, p0 ) != 0; } // call 0x143EB6230
	inline bool _0x76517B4F83CD27C4( const Guid & p0, const Guid & p1, const Guid & p2, float p3, const Guid & p4, void * p5 ) { return call::Invoke<int>( 0x76517B4F83CD27C4, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143EB6110
	inline void _0xC7EEFE169F131B1B( int p0, bool p1 ) { call::InvokeVoid( 0xC7EEFE169F131B1B, p0, p1 ); } // call 0x143EB60C0
	inline bool _0x1C1C58030AAA1665( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x1C1C58030AAA1665, p0, p1, p2 ) != 0; } // call 0x143EB60B0
	inline void _0x393BEE86D6E94CF2() { call::InvokeVoid( 0x393BEE86D6E94CF2 ); } // inline
	inline void _FADE_IN_WEATHER_EFFECT( float p0 ) { call::InvokeVoid( 0x8D8F3FA93F9BF140, p0 ); } // call 0x143EB60A0
	inline void _FADE_OUT_WEATHER_EFFECT( float p0 ) { call::InvokeVoid( 0x2AD2076436266599, p0 ); } // call 0x143EB6090
	inline void * _0x7CB2C44217AD78A0( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x7CB2C44217AD78A0, p0, p1, p2 ); } // call 0x143EB5E50
	inline bool _0x28C06A9D385C0DAE( int p0, void * p1, void * p2, void * p3, bool p4, void * p5, int p6 ) { return call::Invoke<int>( 0x28C06A9D385C0DAE, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x143EB50E0
	inline bool _0xA490361132B4E30A( int p0, void * p1, void * p2, bool p3, void * p4, int p5 ) { return call::Invoke<int>( 0xA490361132B4E30A, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143EB4230
	inline int _0xD502D51366AA74F3( const Guid & p0 ) { return call::Invoke<int>( 0xD502D51366AA74F3, p0 ); } // call 0x1420A1960
	inline void SHOOT_SINGLE_BULLET_BETWEEN_COORDS_IGNORE_ENTITY_NEW( const Guid & p0, const Vec3 & p1, int p2, bool p3, int p4, const Vec3 & p5, int p6, float p7, const Vec3 & p8, int p9, int p10, int p11, const Vec3 & p12 ) { call::InvokeVoid( 0x8BF8F9B5401A8A91, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12 ); } // call 0x143EB4160
	inline void SHOOT_SINGLE_BULLET_BETWEEN_COORDS_IGNORE_ENTITY( const Guid & p0, const Vec3 & p1, int p2, bool p3, int p4, const Vec3 & p5, int p6, float p7, int p8, const Vec3 & p9, const Vec3 & p10 ) { call::InvokeVoid( 0xF485D0741C588BD1, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x143EB40B0
	inline void SHOOT_SINGLE_BULLET_BETWEEN_COORDS( const Guid & p0, const Vec3 & p1, int p2, bool p3, int p4, const Vec3 & p5, int p6, float p7, int p8 ) { call::InvokeVoid( 0x389F90D37989AB34, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x143EB4010
	inline void FIRE_SINGLE_BULLET( void * p0 ) { call::InvokeVoid( 0x95D5986334365DE0, p0 ); } // call 0x143EB3A90
	inline bool _0xE8D8030504D180D3( int p0, void * p1, const Guid & p2, void * p3, void * p4, int p5 ) { return call::Invoke<int>( 0xE8D8030504D180D3, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143EB39E0
	inline bool _0x445E49C55E96BD9E( int p0, void * p1, const Guid & p2, int p3 ) { return call::Invoke<int>( 0x445E49C55E96BD9E, p0, p1, p2, p3 ) != 0; } // call 0x143EB3960
	inline void _0x1B2FD25990E7ED74() { call::InvokeVoid( 0x1B2FD25990E7ED74 ); } // inline
	inline void _0xD7387DCE9FF752DA() { call::InvokeVoid( 0xD7387DCE9FF752DA ); } // inline
	inline void FORCE_LIGHTNING_FLASH() { call::InvokeVoid( 0xAEF05F7FC9624A4D ); } // call 0x143EB3950
	inline void _FORCE_LIGHTNING_FLASH_AT_COORDS( const Guid & p0 ) { call::InvokeVoid( 0x2E86A683986BCAC8, p0 ); } // call 0x143EB3930
	inline void _0xD156EE4F49B5BE78( int p0, bool p1 ) { call::InvokeVoid( 0xD156EE4F49B5BE78, p0, p1 ); } // call 0x143EB38F0
	inline void FORCE_ROOM_FOR_ENTITY( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB36896BA43D65676, p0, p1 ); } // call 0x143EB37F0
	inline void _0x308436E3C5EA8917( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x308436E3C5EA8917, p0, p1 ); } // call 0x143EB3760
	inline int _0x191BF9A5317725A0( int p0, bool p1 ) { return call::Invoke<int>( 0x191BF9A5317725A0, p0, p1 ); } // call 0x143EB3750
	inline void _0x920EFDFEADD08B9C( const Guid & p0, int p1 ) { call::InvokeVoid( 0x920EFDFEADD08B9C, p0, p1 ); } // call 0x143EB36C0
	inline bool _0x700BF7CCD29D042B( int p0, int p1, int p2, int p3, void * p4 ) { return call::Invoke<int>( 0x700BF7CCD29D042B, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EB3420
	inline void * _0x677D547AB69E8E97() { return call::Invoke<void *>( 0x677D547AB69E8E97 ); } // call 0x140E5EBF0
	inline bool _0x1BA1123A4512B84D( int p0, void * p1 ) { return call::Invoke<int>( 0x1BA1123A4512B84D, p0, p1 ) != 0; } // call 0x143EB3320
	inline bool _0x2A61DAEA1893CA35( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x2A61DAEA1893CA35, p0, p1, p2 ) != 0; } // call 0x143EB3240
	inline float GET_ANGLE_BETWEEN_2D_VECTORS( float p0, float p1, float p2, float p3 ) { return call::Invoke<float>( 0x79F684442F201E3B, p0, p1, p2, p3 ); } // call 0x143EB31C0
	inline int _0xAFA09F8BEEEE7FB7( int p0 ) { return call::Invoke<int>( 0xAFA09F8BEEEE7FB7, p0 ); } // call 0x143EB31A0
	inline void * _0xE6F5EF355D60987E( void * p0 ) { return call::Invoke<void *>( 0xE6F5EF355D60987E, p0 ); } // call 0x1420A1950
	inline bool _0x43D99B6876AB6B17( const Guid & p0 ) { return call::Invoke<int>( 0x43D99B6876AB6B17, p0 ) != 0; } // call 0x143EB3150
	inline int _0x6C2973E1EC132C3D( int p0, float p1, float p2, float p3, void * p4 ) { return call::Invoke<int>( 0x6C2973E1EC132C3D, p0, p1, p2, p3, p4 ); } // call 0x143EB30D0
	inline int _0x06453B8AE7AE3E39( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x06453B8AE7AE3E39, p0, p1, p2 ); } // call 0x143EB3080
	inline int _0x8456A4A63BF91AF7( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x8456A4A63BF91AF7, p0, p1, p2 ); } // call 0x143EB2F60
	inline void _0x69AA41189543AF68( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x69AA41189543AF68, p0, p1, p2 ); } // call 0x143EB2F10
	inline bool GET_COORDS_OF_PROJECTILE_TYPE_WITHIN_DISTANCE( const Guid & p0, int p1, float p2, void * p3, int p4, int p5 ) { return call::Invoke<int>( 0x97EFAD2028C369F5, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143EB2EE0
	inline int _0x285428D440A82814( int p0, int p1 ) { return call::Invoke<int>( 0x285428D440A82814, p0, p1 ); } // call 0x1418BE9A0
	inline int _GET_CRIME_DISPATCH_TYPE_FOR_PLAYER( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xEBE3619BEB718537, p0, p1, p2 ); } // call 0x143EB2E10
	inline bool _0x40221393C9671267() { return call::Invoke<int>( 0x40221393C9671267 ) != 0; } // call 0x145DC39C0
	inline bool _0x8633229BB9084E2F() { return call::Invoke<int>( 0x8633229BB9084E2F ) != 0; } // call 0x143EB2E00
	inline bool _0x95870E1A0ED5FA36() { return call::Invoke<int>( 0x95870E1A0ED5FA36 ) != 0; } // call 0x145DC39B0
	inline int _GET_OVERRIDE_WEATHER() { return call::Invoke<int>( 0xA830EBBC8EF3BBB2 ); } // call 0x143EB2DF0
	inline int _0x9FB536C1F4096ED3( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x9FB536C1F4096ED3, p0, p1, p2 ); } // call 0x143EB2DA0
	inline int _0xD4FA814DA5711897() { return call::Invoke<int>( 0xD4FA814DA5711897 ); } // call 0x143EB2D90
	inline void * _0x38363B4EA1F48A64() { return call::Invoke<void *>( 0x38363B4EA1F48A64 ); } // call 0x143EB2BD0
	inline void _0x81699B9B6375D40C( const Guid & p0, int p1 ) { call::InvokeVoid( 0x81699B9B6375D40C, p0, p1 ); } // call 0x143EB2B70
	inline void * _0x953E3D745EBD5F97( void * p0 ) { return call::Invoke<void *>( 0x953E3D745EBD5F97, p0 ); } // call 0x143EB2B50
	inline bool _0x279EBA5C6B88DD2F( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x279EBA5C6B88DD2F, p0, p1, p2 ) != 0; } // call 0x143EB2840
	inline void _0x6EB039853E3CE8B9( int p0, int p1 ) { call::InvokeVoid( 0x6EB039853E3CE8B9, p0, p1 ); } // call 0x143EB27B0
	inline void * _0xE981890A1D04A3A6( int p0, int p1 ) { return call::Invoke<void *>( 0xE981890A1D04A3A6, p0, p1 ); } // call 0x143EB2660
	inline Guid _GET_ENTITY_FROM_ITEM( int p0 ) { return call::Invoke<Guid>( 0x2B1050F111FB3F50, p0 ); } // call 0x14026AD30
	inline bool _0xF58B6C49DED21EFB( int p0, void * p1 ) { return call::Invoke<int>( 0xF58B6C49DED21EFB, p0, p1 ) != 0; } // call 0x143EB23E0
	inline void * _0x21657BA953693A3B( const Guid & p0 ) { return call::Invoke<void *>( 0x21657BA953693A3B, p0 ); } // call 0x143EB21E0
	inline int _0xC876053467457493( const Guid & p0 ) { return call::Invoke<int>( 0xC876053467457493, p0 ); } // call 0x143EB2130
	inline int _0x336FF3B161B9577A( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x336FF3B161B9577A, p0, p1, p2 ); } // call 0x14135A820
	inline void * _0x8A7A172421D89484( void * p0, int p1 ) { return call::Invoke<void *>( 0x8A7A172421D89484, p0, p1 ); } // call 0x143EB1F00
	inline int GET_FRAME_COUNT() { return call::Invoke<int>( 0x030EFF3E882056A7 ); } // call 0x143EB1EF0
	inline float GET_FRAME_TIME() { return call::Invoke<float>( 0xEB31C3C7A18DFDD6 ); } // call 0x140738420
	inline int _0x03EA8FCE23FA8479() { return call::Invoke<int>( 0x03EA8FCE23FA8479 ); } // inline, always 1
	inline int _GET_GAME_TIMER_NON_SCALED_CLIPPED() { return call::Invoke<int>( 0xDEFC528DB7C473AB ); } // call 0x1400708D0
	inline int GET_GAME_TIMER() { return call::Invoke<int>( 0x582C0998B0981713 ); } // call 0x1405F2EF0
	inline bool _0xE7622B4886266059( void * p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xE7622B4886266059, p0, p1, p2 ) != 0; } // call 0x143EB1D10
	inline bool _GET_GROUND_Z_AND_MATERIAL_FOR_3D_COORD( const Guid & p0, int p1, int p2, void * p3, const Vec3 & p4 ) { return call::Invoke<int>( 0x004F7197441A49C1, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EB1B70
	inline bool GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x9CE61954D5D63565, p0, p1, p2 ) != 0; } // call 0x1419AFE80
	inline void * _0xFE58E801D3E689E1( int p0 ) { return call::Invoke<void *>( 0xFE58E801D3E689E1, p0 ); } // call 0x143EB1990
	inline int _0xC5DCDCD7FA57F0DE( const Guid & p0 ) { return call::Invoke<int>( 0xC5DCDCD7FA57F0DE, p0 ); } // call 0x1420A1920
	inline int _0x0E21C2761D0FB0EB( int p0, int p1 ) { return call::Invoke<int>( 0x0E21C2761D0FB0EB, p0, p1 ); } // call 0x143EB1980
	inline int GET_HASH_KEY( void * p0 ) { return call::Invoke<int>( 0x36D40BF6D8EA1B16, p0 ); } // call 0x1420A1910
	inline float GET_HEADING_FROM_VECTOR_2D( float p0, float p1 ) { return call::Invoke<float>( 0x06D8E39DC72ADFD0, p0, p1 ); } // call 0x1418909C0
	inline bool _0xEE7226110FF2DCC4( void * p0, int p1, void * p2 ) { return call::Invoke<int>( 0xEE7226110FF2DCC4, p0, p1, p2 ) != 0; } // call 0x143EB1860
	inline bool _0xD2FA4DD15D9B71AD( void * p0, void * p1 ) { return call::Invoke<int>( 0xD2FA4DD15D9B71AD, p0, p1 ) != 0; } // call 0x143EB17B0
	inline bool _0x417DA746507A12C5( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x417DA746507A12C5, p0, p1, p2 ) != 0; } // call 0x143EB15A0
	inline int GET_INDEXED_ITEM_IN_ITEMSET( int p0, int p1 ) { return call::Invoke<int>( 0xF05489EDD8A5D1D3, p0, p1 ); } // call 0x140A61390
	inline void _0x55B7A478431ADA8F( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x55B7A478431ADA8F, p0, p1, p2 ); } // call 0x1420A1880
	inline int GET_INTERIOR_AT_COORDS_WITH_TYPE( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x5CC4EC3F5529E8F5, p0, p1 ); } // call 0x145DC3990
	inline int GET_INTERIOR_AT_COORDS( const Guid & p0 ) { return call::Invoke<int>( 0xA3B96F8F322C9361, p0 ); } // call 0x141B824C0
	inline int _0xABBC7BD3B2060572( void * p0 ) { return call::Invoke<int>( 0xABBC7BD3B2060572, p0 ); } // call 0x143EB1550
	inline int GET_INTERIOR_FROM_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0xA89B909E4BE89767, p0 ); } // call 0x1407BA550
	inline int GET_INTERIOR_FROM_PRIMARY_VIEW() { return call::Invoke<int>( 0x0EDA39AA4375D7E0 ); } // call 0x143EB1510
	inline void GET_INTERIOR_LOCATION_AND_NAMEHASH( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0xC3D4FD797BAE1782, p0, p1, p2 ); } // call 0x143EB14B0
	inline bool _0xEF280E0ED5DFF234( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xEF280E0ED5DFF234, p0, p1 ) != 0; } // call 0x145A144A0
	inline int _GET_ITEM_TYPE( int p0 ) { return call::Invoke<int>( 0x87206AAC2372D00B, p0 ); } // call 0x143EB1330
	inline int GET_ITEMSET_SIZE( int p0 ) { return call::Invoke<int>( 0x539FE756AA0D1C8A, p0 ); } // call 0x1408BC4E0
	inline int _0x8822848B713C385E( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x8822848B713C385E, p0, p1 ); } // call 0x143EB12B0
	inline int _0x59419E5A4F5129FB( const Guid & p0 ) { return call::Invoke<int>( 0x59419E5A4F5129FB, p0 ); } // call 0x1456F4350
	inline int _0x0679B1B4C9972BAE( int p0, int p1 ) { return call::Invoke<int>( 0x0679B1B4C9972BAE, p0, p1 ); } // call 0x1420A1820
	inline Guid _0xFB7FCD582A0EF376( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0xFB7FCD582A0EF376, p0, p1, p2 ); } // call 0x1420A1790
	inline int _0xDF23DD34C99FFEF8( const Guid & p0 ) { return call::Invoke<int>( 0xDF23DD34C99FFEF8, p0 ); } // call 0x1420A1780
	inline int GET_KEY_FOR_ENTITY_IN_ROOM( const Guid & p0 ) { return call::Invoke<int>( 0x61E0B9FCD8284908, p0 ); } // call 0x143EB1220
	inline int _0xDD880D8F2B9452E2( int p0 ) { return call::Invoke<int>( 0xDD880D8F2B9452E2, p0 ); } // call 0x143EB11F0
	inline void * _0xE8BF3A800EA89901( void * p0 ) { return call::Invoke<void *>( 0xE8BF3A800EA89901, p0 ); } // call 0x143EB1030
	inline bool _0xE5F387B05E55867B( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xE5F387B05E55867B, p0, p1, p2 ) != 0; } // call 0x143EB0F40
	inline int _0x8AF34C79C135154E( int p0 ) { return call::Invoke<int>( 0x8AF34C79C135154E, p0 ); } // call 0x143EB0F30
	inline Guid _0x1526D90058E77B0B( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x1526D90058E77B0B, p0, p1 ); } // call 0x143EB0DE0
	inline Guid _0xF956E9F9C834CCDA( const Guid & p0, int p1, int p2 ) { return call::Invoke<Guid>( 0xF956E9F9C834CCDA, p0, p1, p2 ); } // call 0x143EB0D50
	inline void _0x8B9AAE89F3C6D24C( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x8B9AAE89F3C6D24C, p0, p1, p2 ); } // call 0x1412FED90
	inline void * _0xB328887994A50698( void * p0 ) { return call::Invoke<void *>( 0xB328887994A50698, p0 ); } // call 0x143EB0D30
	inline int _0x1738B5FC246D29A8( void * p0 ) { return call::Invoke<int>( 0x1738B5FC246D29A8, p0 ); } // call 0x145DC3970
	inline int _0xFAEE8DE190FD4A1A( const Guid & p0 ) { return call::Invoke<int>( 0xFAEE8DE190FD4A1A, p0 ); } // call 0x145EFF4F0
	inline void * _0x80C6E1F184E0E32E( void * p0 ) { return call::Invoke<void *>( 0x80C6E1F184E0E32E, p0 ); } // call 0x143EB0D20
	inline int GET_MAX_WANTED_LEVEL() { return call::Invoke<int>( 0x1D4867B52FB3052E ); } // call 0x143EB0D10
	inline void GET_MODEL_DIMENSIONS( void * p0, void * p1, void * p2 ) { call::InvokeVoid( 0x2FAB58182347222A, p0, p1, p2 ); } // call 0x1420A1740
	inline int GET_NEXT_WEATHER_TYPE_HASH_NAME() { return call::Invoke<int>( 0x09D5557CAEFDE2C9 ); } // call 0x143EB0CF0
	inline void * _0xB89BD7319094ADD8( void * p0 ) { return call::Invoke<void *>( 0xB89BD7319094ADD8, p0 ); } // call 0x143EB0CD0
	inline int _0x6CD3654A4EA32D06( const Guid & p0 ) { return call::Invoke<int>( 0x6CD3654A4EA32D06, p0 ); } // call 0x143EB0CB0
	inline int _0x8BAC713CC3A0E4B8( int p0, int p1 ) { return call::Invoke<int>( 0x8BAC713CC3A0E4B8, p0, p1 ); } // call 0x143EB0C70
	inline int _0xB92F90AC7F21B6AD( int p0, int p1 ) { return call::Invoke<int>( 0xB92F90AC7F21B6AD, p0, p1 ); } // call 0x143EB0C30
	inline int _GET_NUMBER_OF_BULLETS_IMPACTED_ENTITY( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<int>( 0x5B021AE768FCC610, p0, p1, p2 ); } // call 0x143EB0BB0
	inline int _0x767DF28F7ACBEBBB( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x767DF28F7ACBEBBB, p0, p1, p2 ); } // call 0x143EB0B60
	inline Guid _GET_OBJECT_FROM_INDEXED_ITEM( int p0 ) { return call::Invoke<Guid>( 0xAFE31A23E7FECC6D, p0 ); } // call 0x143EB0AE0
	inline int _0xA1A61CD4B04C12D2( int p0 ) { return call::Invoke<int>( 0xA1A61CD4B04C12D2, p0 ); } // call 0x143EB0AC0
	inline void * _0xEC3033DE5262205E( int p0 ) { return call::Invoke<void *>( 0xEC3033DE5262205E, p0 ); } // call 0x143EB08D0
	inline bool _0x720E1FEEB8C2F549() { return call::Invoke<int>( 0x720E1FEEB8C2F549 ) != 0; } // call 0x143EB0870
	inline Guid _GET_PED_FROM_INDEXED_ITEM( int p0 ) { return call::Invoke<Guid>( 0xBF98232BC004EAAC, p0 ); } // call 0x143EB07B0
	inline Guid _0xBD9503EBA72EEA97( int p0 ) { return call::Invoke<Guid>( 0xBD9503EBA72EEA97, p0 ); } // call 0x143EB0750
	inline bool _GET_PLAYER_CHARACTER_SWAP_ACTIVE() { return call::Invoke<int>( 0xDDDB538E4C474272 ) != 0; } // call 0x143EB0740
	inline bool _0x7F8ADB0301DBABC2( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x7F8ADB0301DBABC2, p0, p1, p2 ) != 0; } // call 0x143EB0680
	inline float _0xD3772573BB676DDD( int p0 ) { return call::Invoke<float>( 0xD3772573BB676DDD, p0 ); } // call 0x143EB0670
	inline bool _0xB6A912351184D06A( int p0, void * p1, void * p2, void * p3 ) { return call::Invoke<int>( 0xB6A912351184D06A, p0, p1, p2, p3 ) != 0; } // call 0x143EB0600
	inline bool _0xD542F43AAF6245E2( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xD542F43AAF6245E2, p0, p1, p2 ) != 0; } // call 0x143EB05A0
	inline int GET_PREV_WEATHER_TYPE_HASH_NAME() { return call::Invoke<int>( 0x4358CD16B414BD51 ); } // call 0x143EB0580
	inline bool GET_PROJECTILE_OF_PROJECTILE_TYPE_WITHIN_DISTANCE( const Guid & p0, int p1, float p2, void * p3, void * p4, int p5, int p6 ) { return call::Invoke<int>( 0x9EFA59526A876795, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x143EB0380
	inline int _0xCFAA3941C99C273E( void * p0 ) { return call::Invoke<int>( 0xCFAA3941C99C273E, p0 ); } // call 0x143EB0370
	inline float GET_RAIN_LEVEL() { return call::Invoke<float>( 0x3ECFDDB46CE4A0B3 ); } // call 0x14318A120
	inline float _0xDBF781FADEF18E60() { return call::Invoke<float>( 0xDBF781FADEF18E60 ); } // call 0x143EB0360
	inline float _0x549A950E5103428F( float p0 ) { return call::Invoke<float>( 0x549A950E5103428F, p0 ); } // call 0x143EB0350
	inline int GET_REAL_WORLD_TIME() { return call::Invoke<int>( 0x7F4740FDD1FC90FB ); } // call 0x143EB0330
	inline int _0x13862361F7FDA81F( const Guid & p0, int p1, int p2, void * p3, int p4, int p5 ) { return call::Invoke<int>( 0x13862361F7FDA81F, p0, p1, p2, p3, p4, p5 ); } // call 0x143EB0310
	inline int _0xB436A07F7A99227E( const Guid & p0, int p1, int p2, void * p3, int p4, int p5 ) { return call::Invoke<int>( 0xB436A07F7A99227E, p0, p1, p2, p3, p4, p5 ); } // call 0x143EB02F0
	inline int _0x030E16E5AB6D70F9( const Guid & p0, int p1, int p2, void * p3, int p4, int p5 ) { return call::Invoke<int>( 0x030E16E5AB6D70F9, p0, p1, p2, p3, p4, p5 ); } // call 0x143EB02D0
	inline int _0x6D33F1CC8C1FB6A6( const Guid & p0, int p1, int p2, int p3, void * p4, int p5, int p6 ) { return call::Invoke<int>( 0x6D33F1CC8C1FB6A6, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143EB0210
	inline int _0x10C356DB91BC37FE( const Guid & p0, int p1, int p2, int p3, void * p4, int p5, int p6 ) { return call::Invoke<int>( 0x10C356DB91BC37FE, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143EB0150
	inline float _0xC89881405AB31556( const Guid & p0, int p1, int p2, int p3, void * p4, int p5, int p6 ) { return call::Invoke<float>( 0xC89881405AB31556, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x143EB0070
	inline bool _COLLECT_PAYMENT_STACKS( int p0, int p1, int p2, int p3, void * p4 ) { return call::Invoke<int>( 0xB5861D31A27F7772, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EAFDD0
	inline bool _0xB64F9880642AC1D1( int p0, void * p1, bool p2 ) { return call::Invoke<int>( 0xB64F9880642AC1D1, p0, p1, p2 ) != 0; } // call 0x143EAFCF0
	inline int GET_ROOM_KEY_FROM_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0x14AD5039F891B91F, p0 ); } // call 0x143EAFC50
	inline void * _0x5EC56300AD7D1084() { return call::Invoke<void *>( 0x5EC56300AD7D1084 ); } // call 0x143EAFA70
	inline void * _0x57DDE4CA53308CAD( void * p0 ) { return call::Invoke<void *>( 0x57DDE4CA53308CAD, p0 ); } // call 0x143EAFA50
	inline int _0x355B7C1AFF13C265( void * p0 ) { return call::Invoke<int>( 0x355B7C1AFF13C265, p0 ); } // call 0x143EAFA30
	inline int _0x71824647B793C743( void * p0 ) { return call::Invoke<int>( 0x71824647B793C743, p0 ); } // call 0x143EAFA10
	inline void * _0xC301F0251E3B2F53( void * p0 ) { return call::Invoke<void *>( 0xC301F0251E3B2F53, p0 ); } // call 0x143EAF9F0
	inline int _0x32B7558ED047F5E5( void * p0 ) { return call::Invoke<int>( 0x32B7558ED047F5E5, p0 ); } // call 0x143EAF9D0
	inline void * _0xD37EFD1FF61FC00A( void * p0 ) { return call::Invoke<void *>( 0xD37EFD1FF61FC00A, p0 ); } // call 0x143EAF9B0
	inline float _0xAC6FA54338A21472() { return call::Invoke<float>( 0xAC6FA54338A21472 ); } // call 0x143EAF9A0
	inline float GET_SCRIPT_TIME_WITHIN_FRAME_IN_MICROSECONDS() { return call::Invoke<float>( 0x3A7999839CDE6897 ); } // call 0x143EAF960
	inline void * _0x5B18E7A46F12F62E( int p0 ) { return call::Invoke<void *>( 0x5B18E7A46F12F62E, p0 ); } // call 0x143EAF780
	inline int _0x0ACC0AA2A49B0ABF( int p0, int p1 ) { return call::Invoke<int>( 0x0ACC0AA2A49B0ABF, p0, p1 ); } // call 0x143EAF770
	inline int _0xD8FB6FBC27A4DA76( int p0, int p1 ) { return call::Invoke<int>( 0xD8FB6FBC27A4DA76, p0, p1 ); } // call 0x143EAF760
	inline float GET_SNOW_LEVEL() { return call::Invoke<float>( 0xBE41E8F6E1A28D8F ); } // call 0x143EAF750
	inline int _0x7E79460914D3E425( void * p0 ) { return call::Invoke<int>( 0x7E79460914D3E425, p0 ); } // call 0x143EAF730
	inline int _0x51BF6DDF6E7237B1( int p0 ) { return call::Invoke<int>( 0x51BF6DDF6E7237B1, p0 ); } // call 0x1457E0A50
	inline int _GET_STATUS_OF_SAVEGAME_OPERATION( int p0 ) { return call::Invoke<int>( 0x086AC7EAE4F9A5D4, p0 ); } // call 0x143EAF720
	inline int _0xABA6395F01117A29( int p0, int p1 ) { return call::Invoke<int>( 0xABA6395F01117A29, p0, p1 ); } // call 0x143EAF600
	inline float GET_SYSTEM_TIME_STEP() { return call::Invoke<float>( 0x51C501E3C0CE8D01 ); } // call 0x143EAF5F0
	inline int GET_SYSTEM_TIME() { return call::Invoke<int>( 0xE81CA5834180DDAB ); } // call 0x140538F70
	inline int _0x0BB20F74B5A25613() { return call::Invoke<int>( 0x0BB20F74B5A25613 ); } // call 0x143EAF5D0
	inline int _0xD12B57E626BBC4B2( const Guid & p0 ) { return call::Invoke<int>( 0xD12B57E626BBC4B2, p0 ); } // call 0x143EAF5C0
	inline float _GET_TIME_SINCE_LAST_SEEN_BY_LAW( const Guid & p0, int p1, int p2 ) { return call::Invoke<float>( 0xE206F7AA8E825DD7, p0, p1, p2 ); } // call 0x145DC3940
	inline void * _0x3B786C0D6288906E( void * p0 ) { return call::Invoke<void *>( 0x3B786C0D6288906E, p0 ); } // call 0x143EAF5A0
	inline int _0x7BE95D5FB0856A94( void * p0 ) { return call::Invoke<int>( 0x7BE95D5FB0856A94, p0 ); } // call 0x143EAF580
	inline int _0x79CCE2275741E1B9( void * p0 ) { return call::Invoke<int>( 0x79CCE2275741E1B9, p0 ); } // call 0x143EAF560
	inline Guid _GET_VEHICLE_FROM_INDEXED_ITEM( int p0 ) { return call::Invoke<Guid>( 0xE8C8E64C1A873751, p0 ); } // call 0x143EAF4E0
	inline int _0xC6083B9EAAA46238( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xC6083B9EAAA46238, p0, p1, p2 ); } // call 0x1420A16F0
	inline bool _0x0D1C6CB33404B6AE( int p0, void * p1, bool p2 ) { return call::Invoke<int>( 0x0D1C6CB33404B6AE, p0, p1, p2 ) != 0; } // call 0x143EAF480
	inline float _0xA738577037841648( int p0 ) { return call::Invoke<float>( 0xA738577037841648, p0 ); } // call 0x1420A15D0
	inline float _0xCBFBC5628262AF10( int p0, bool p1, bool p2, bool p3 ) { return call::Invoke<float>( 0xCBFBC5628262AF10, p0, p1, p2, p3 ); } // call 0x145DC3930
	inline float _0xCB05E36A4C6A877F( int p0 ) { return call::Invoke<float>( 0xCB05E36A4C6A877F, p0 ); } // call 0x141397360
	inline float _0x920A74A242761CEA( int p0, bool p1, bool p2, bool p3 ) { return call::Invoke<float>( 0x920A74A242761CEA, p0, p1, p2, p3 ); } // call 0x143EAF470
	inline int _0xB26AD661DC03CFB8( int p0, bool p1 ) { return call::Invoke<int>( 0xB26AD661DC03CFB8, p0, p1 ); } // call 0x143EAF420
	inline Guid _0x0AD17D3FEACC4526( int p0, bool p1 ) { return call::Invoke<Guid>( 0x0AD17D3FEACC4526, p0, p1 ); } // call 0x143EAF3C0
	inline bool _0x7889750644D82A6E( int p0, bool p1 ) { return call::Invoke<int>( 0x7889750644D82A6E, p0, p1 ) != 0; } // call 0x143EAF370
	inline int GET_WANTED_LEVEL_THRESHOLD( int p0 ) { return call::Invoke<int>( 0x708270F8E4E5C4CA, p0 ); } // call 0x145DC3920
	inline int GET_WANTED_SCORE( const Guid & p0 ) { return call::Invoke<int>( 0xB7E09B7422A029FE, p0 ); } // call 0x143EAF350
	inline void _0x9F82522B74A82A30( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x9F82522B74A82A30, p0, p1 ); } // call 0x143EAF2D0
	inline void * _0x12BE9A65F39CEAC2( int p0 ) { return call::Invoke<void *>( 0x12BE9A65F39CEAC2, p0 ); } // call 0x143EAF290
	inline int _0xF412902D02181CB9( int p0 ) { return call::Invoke<int>( 0xF412902D02181CB9, p0 ); } // call 0x143EAF250
	inline void * _GET_WEATHER_NAME_FROM_HASH( int p0 ) { return call::Invoke<void *>( 0x4BDD7280D3CBCA51, p0 ); } // call 0x143EAF210
	inline void * _GET_WEATHER_TYPE_NAME_FROM_HASH( int p0 ) { return call::Invoke<void *>( 0xB01E03C4CC699E96, p0 ); } // call 0x143EAF1D0
	inline void _GET_FORCED_WEATHER( void * p0, void * p1 ) { call::InvokeVoid( 0x0A2C87B322A9F541, p0, p1 ); } // call 0x143EAF180
	inline int _GET_WEATHER_CYCLE_TYPE() { return call::Invoke<int>( 0x3F3ACBCC0677FAF4 ); } // call 0x143EAF160
	inline int _GET_CURRENT_WEATHER_GROUP_HASH() { return call::Invoke<int>( 0xA8DEA12430B4DBDA ); } // call 0x143EAF140
	inline bool _GET_CURR_WEATHER_IS_FROZEN() { return call::Invoke<int>( 0x538F38AD956F1774 ) != 0; } // call 0x143EAF130
	inline void GET_CURR_WEATHER_STATE( void * p0, void * p1, void * p2 ) { call::InvokeVoid( 0xCBD0EB0DF539864D, p0, p1, p2 ); } // call 0x143EAF0F0
	inline float _0x5071F60BB354A77E( int p0, bool p1 ) { return call::Invoke<float>( 0x5071F60BB354A77E, p0, p1 ); } // call 0x143EAF080
	inline void _0x1DB7C07A600EA75A( float p0, void * p1, void * p2, void * p3, const Guid & p4, bool p5 ) { call::InvokeVoid( 0x1DB7C07A600EA75A, p0, p1, p2, p3, p4, p5 ); } // call 0x143EAEF80
	inline float GET_WIND_SPEED() { return call::Invoke<float>( 0xFBEEAF5B004818B1 ); } // call 0x1405C7D70
	inline void GIVE_PLAYER_RAGDOLL_CONTROL( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xC10B2518DEDEC47C, p0, p1 ); } // call 0x143EAEF00
	inline int _0xB26F723EC6E0F618( int p0 ) { return call::Invoke<int>( 0xB26F723EC6E0F618, p0 ); } // call 0x143EAEEB0
	inline int _0x6B56EBD5447CE98C( int p0 ) { return call::Invoke<int>( 0x6B56EBD5447CE98C, p0 ); } // call 0x143EAEE70
	inline bool _0x2241C9B6F0DCF21F( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x2241C9B6F0DCF21F, p0, p1, p2 ) != 0; } // call 0x143EAEE40
	inline bool _HAS_PLAYER_BEEN_FOUND_BY_LAW_ACTIVE_SEARCH( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xAD75FD1766BA5C1D, p0, p1, p2 ) != 0; } // call 0x143EAEE00
	inline bool HAS_BULLET_IMPACTED_IN_AREA( const Guid & p0, float p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x30BEE7EB3EAC1A43, p0, p1, p2, p3 ) != 0; } // call 0x143EAED90
	inline bool _0x7A04DDFF3F92707F( int p0, bool p1, bool p2 ) { return call::Invoke<int>( 0x7A04DDFF3F92707F, p0, p1, p2 ) != 0; } // call 0x143EAED30
	inline bool ARE_PLAYER_FLASHING_STARS_ABOUT_TO_DROP( const Guid & p0 ) { return call::Invoke<int>( 0x67F550CEA2069617, p0 ) != 0; } // call 0x1420A1560
	inline bool _0xF0A0B942B6F71A39( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xF0A0B942B6F71A39, p0, p1 ) != 0; } // call 0x1420A1510
	inline bool _0xA63AF79C781BB541( int p0, int p1 ) { return call::Invoke<int>( 0xA63AF79C781BB541, p0, p1 ) != 0; } // call 0x143EAED00
	inline bool _0xFCB8DFE9665755DB( void * p0, int p1 ) { return call::Invoke<int>( 0xFCB8DFE9665755DB, p0, p1 ) != 0; } // call 0x143EAECF0
	inline bool _0x2C0DA863D96CBF7C( const Guid & p0 ) { return call::Invoke<int>( 0x2C0DA863D96CBF7C, p0 ) != 0; } // call 0x143EAEC10
	inline bool _0xFDF92E7C584EED5A() { return call::Invoke<int>( 0xFDF92E7C584EED5A ) != 0; } // call 0x143EAEBB0
	inline bool _0x84CF02E7B3799D9D() { return call::Invoke<int>( 0x84CF02E7B3799D9D ) != 0; } // call 0x143EAEB90
	inline void _0x18CF65CAE4C1D544( int p0, float p1, float p2, void * p3, const Guid & p4 ) { call::InvokeVoid( 0x18CF65CAE4C1D544, p0, p1, p2, p3, p4 ); } // call 0x143EAEA90
	inline void _0xE349AAF564B186C4() { call::InvokeVoid( 0xE349AAF564B186C4 ); } // call 0x141518330
	inline int _0x89A26B655BE4EE2C( int p0, void * p1 ) { return call::Invoke<int>( 0x89A26B655BE4EE2C, p0, p1 ); } // call 0x143EAE9C0
	inline bool _0x35495A6A573B5D01( const Guid & p0 ) { return call::Invoke<int>( 0x35495A6A573B5D01, p0 ) != 0; } // call 0x143EAE970
	inline bool _0x3BA6786D32DAC86E( const Guid & p0 ) { return call::Invoke<int>( 0x3BA6786D32DAC86E, p0 ) != 0; } // call 0x143EAE920
	inline int _0xF1FDDA92A0A0FE0D( int p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0xF1FDDA92A0A0FE0D, p0, p1, p2, p3 ); } // call 0x143EAE190
	inline int _INVENTORY_TRANSACTION_COMMIT( int p0 ) { return call::Invoke<int>( 0x0F6ED769F4BE5742, p0 ); } // call 0x143EAE0F0
	inline bool _0x97EF00AE2929FDB1( int p0, int p1 ) { return call::Invoke<int>( 0x97EF00AE2929FDB1, p0, p1 ) != 0; } // call 0x143EAE0B0
	inline int _0x805257DB900F3DE4( int p0, void * p1 ) { return call::Invoke<int>( 0x805257DB900F3DE4, p0, p1 ); } // call 0x143EADF70
	inline int _0xFE42D314AE5BFD32( int p0, void * p1 ) { return call::Invoke<int>( 0xFE42D314AE5BFD32, p0, p1 ); } // call 0x143EADE30
	inline int _0xC9EDCC5CD8AED9FD( int p0, void * p1 ) { return call::Invoke<int>( 0xC9EDCC5CD8AED9FD, p0, p1 ); } // call 0x143EADCF0
	inline int _0x33A0BCDC3D828DE9( int p0, void * p1 ) { return call::Invoke<int>( 0x33A0BCDC3D828DE9, p0, p1 ); } // call 0x143EADBD0
	inline int _INVENTORY_TRANSACTION_ADD_OP( int p0, void * p1 ) { return call::Invoke<int>( 0x3478D513180FEE2F, p0, p1 ); } // call 0x143EAC0E0
	inline int _0xD164F9540BA81328( int p0, void * p1 ) { return call::Invoke<int>( 0xD164F9540BA81328, p0, p1 ); } // call 0x143EABFC0
	inline int _0x01E80CB455F4D57A( int p0, void * p1 ) { return call::Invoke<int>( 0x01E80CB455F4D57A, p0, p1 ); } // call 0x143EABEC0
	inline int _INVENTORY_TRANSACTION_BEGIN( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x63DA4F4BDF9233AA, p0, p1, p2 ); } // call 0x143EABD20
	inline int _INVENTORY_CREATE_ITEM_COLLECTION_WITH_FILTER( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xC1A5C0029BF076F3, p0, p1, p2 ); } // call 0x143EABBD0
	inline bool _INVENTORY_TRANSACTION_ABORT( int p0 ) { return call::Invoke<int>( 0x9BD7612F1564857B, p0 ) != 0; } // call 0x143EABB70
	inline int _INVENTORY_EQUIP_ITEM_WITH_GUID( int p0, void * p1, bool p2, int p3 ) { return call::Invoke<int>( 0x7AD89F2F8CBCEE1D, p0, p1, p2, p3 ); } // call 0x143EABAB0
	inline bool _0x1CBF7518D855D957( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x1CBF7518D855D957, p0, p1, p2 ) != 0; } // call 0x143EABA50
	inline Guid _0xAAD84E6D43647EEB( int p0, int p1 ) { return call::Invoke<Guid>( 0xAAD84E6D43647EEB, p0, p1 ); } // call 0x143EABA00
	inline void * _0x8494376A48A2BF5C( int p0, int p1 ) { return call::Invoke<void *>( 0x8494376A48A2BF5C, p0, p1 ); } // call 0x143EA85F0
	inline bool _0xB16211843394CBCF( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xB16211843394CBCF, p0, p1, p2 ) != 0; } // call 0x143EA8570
	inline int _INVENTORY_TRANSACTION_GET_STATE( int p0 ) { return call::Invoke<int>( 0x3F096D50335764C0, p0 ); } // call 0x143EA8530
	inline int _0x1D700EA3D8997483( int p0 ) { return call::Invoke<int>( 0x1D700EA3D8997483, p0 ); } // call 0x143EA84F0
	inline void _0x3A4F8A203A40DC55( int p0, void * p1 ) { call::InvokeVoid( 0x3A4F8A203A40DC55, p0, p1 ); } // call 0x143EA84A0
	inline int INVENTORY_GET_CHILDREN_IN_SLOT_COUNT( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x60C53ABAFCC11B47, p0, p1, p2 ); } // call 0x143EA83F0
	inline bool _INVENTORY_GET_INVENTORY_ITEM_EQUIPPED_IN_SLOT( int p0, void * p1, int p2, int p3, void * p4 ) { return call::Invoke<int>( 0x4DA0A53541FEDA8E, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EA8280
	inline int _0x8F1FD60C134D4A0C( int p0 ) { return call::Invoke<int>( 0x8F1FD60C134D4A0C, p0 ); } // call 0x143EA8250
	inline bool INVENTORY_GET_GUID_FROM_ITEMID( int p0, void * p1, int p2, int p3, void * p4 ) { return call::Invoke<int>( 0xE7A37576779202C1, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EA81B0
	inline int _0x406BB357E4B54984( const Guid & p0 ) { return call::Invoke<int>( 0x406BB357E4B54984, p0 ); } // call 0x1420A0D90
	inline int _INVENTORY_GET_INVENTORY_ID_FROM_PED( const Guid & p0 ) { return call::Invoke<int>( 0x5C09919CEC2DCB5D, p0 ); } // call 0x143EA8150
	inline int _0xE4281958371DFEEC( const Guid & p0 ) { return call::Invoke<int>( 0xE4281958371DFEEC, p0 ); } // call 0x1420A0D30
	inline int _0x370F26D5ED02CF31( int p0, int p1 ) { return call::Invoke<int>( 0x370F26D5ED02CF31, p0, p1 ); } // call 0x143EA8110
	inline bool _INVENTORY_GET_INVENTORY_ITEM_CHILD( int p0, void * p1, int p2, void * p3 ) { return call::Invoke<int>( 0xD4C7C4BB3265B7A0, p0, p1, p2, p3 ) != 0; } // call 0x143EA7FC0
	inline bool _0x966C9177B27F5C85( int p0 ) { return call::Invoke<int>( 0x966C9177B27F5C85, p0 ) != 0; } // call 0x1420A0D00
	inline bool INVENTORY_GET_INVENTORY_ITEM( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x3B546F7668FF1710, p0, p1, p2 ) != 0; } // call 0x143EA7E90
	inline int _0xE31904351FEC1B2A( int p0 ) { return call::Invoke<int>( 0xE31904351FEC1B2A, p0 ); } // call 0x143EA7E60
	inline bool _0xBEE0057C21BA7283( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xBEE0057C21BA7283, p0, p1, p2 ) != 0; } // call 0x143EA7E00
	inline void * _INVENTORY_GET_FULL_INVENTORY_ITEM_DATA( int p0, void * p1 ) { return call::Invoke<void *>( 0x4FC0409EFDA5E4E0, p0, p1 ); } // call 0x143EA7C00
	inline bool _INVENTORY_GET_ITEM_FROM_COLLECTION_INDEX( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x2C0326487D05DB3C, p0, p1, p2 ) != 0; } // call 0x143EA7AD0
	inline bool _0x0AAC99DD4E228B5E( int p0, void * p1 ) { return call::Invoke<int>( 0x0AAC99DD4E228B5E, p0, p1 ) != 0; } // call 0x143EA7A50
	inline void * _GET_ITEM_ROLE_MAX_LEVEL_COUNT( int p0, int p1, int p2 ) { return call::Invoke<void *>( 0xF130826A5222E183, p0, p1, p2 ); } // call 0x143EA7A00
	inline bool _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_GUID( int p0, void * p1, bool p2 ) { return call::Invoke<int>( 0xFDC7DDEE3681F2DC, p0, p1, p2 ) != 0; } // call 0x143EA7960
	inline bool _0x0328E842CB0780BF( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x0328E842CB0780BF, p0, p1, p2, p3 ) != 0; } // call 0x143EA7890
	inline bool _INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x0368842118780FA2, p0, p1, p2 ) != 0; } // call 0x143EA75E0
	inline int _0xCB42F8FF25FC62F2( int p0 ) { return call::Invoke<int>( 0xCB42F8FF25FC62F2, p0 ); } // call 0x143EA75A0
	inline int _0x5CC9FBE1A2B8EE20( int p0 ) { return call::Invoke<int>( 0x5CC9FBE1A2B8EE20, p0 ); } // call 0x143EA7570
	inline bool _0x816B3FF0E9A2B799( int p0, void * p1, bool p2 ) { return call::Invoke<int>( 0x816B3FF0E9A2B799, p0, p1, p2 ) != 0; } // call 0x143EA7410
	inline void _0xD3DDBD29249CD056( int p0, void * p1 ) { call::InvokeVoid( 0xD3DDBD29249CD056, p0, p1 ); } // call 0x143EA73C0
	inline int _0xE041D5177BD5F2F5( int p0, int p1 ) { return call::Invoke<int>( 0xE041D5177BD5F2F5, p0, p1 ); } // call 0x143EA7360
	inline int _0x223487AAD381956F( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x223487AAD381956F, p0, p1, p2 ); } // call 0x143EA72D0
	inline bool _0x0B88DA9E042A8057( int p0, int p1, int p2, void * p3, const Guid & p4 ) { return call::Invoke<int>( 0x0B88DA9E042A8057, p0, p1, p2, p3, p4 ) != 0; } // call 0x143EA7230
	inline bool _0x59AA21A0E6CDE74E( int p0 ) { return call::Invoke<int>( 0x59AA21A0E6CDE74E, p0 ) != 0; } // call 0x140604E00
	inline bool _0x5D62B2105F6B4819() { return call::Invoke<int>( 0x5D62B2105F6B4819 ) != 0; } // call 0x1414F6BC0
	inline bool _0x4C1CEDAD1A068D83( int p0 ) { return call::Invoke<int>( 0x4C1CEDAD1A068D83, p0 ) != 0; } // call 0x1420A0CF0
	inline bool _0xB565F6212F904127( int p0 ) { return call::Invoke<int>( 0xB565F6212F904127, p0 ) != 0; } // call 0x143EA7220
	inline bool _0xDD3CEDB4D0457EDD( int p0 ) { return call::Invoke<int>( 0xDD3CEDB4D0457EDD, p0 ) != 0; } // call 0x1420A0CE0
	inline bool _0xDFD713058BEEB473( int p0 ) { return call::Invoke<int>( 0xDFD713058BEEB473, p0 ) != 0; } // call 0x1420A0CD0
	inline bool _0xDF7F8024FCA558F1( int p0, void * p1 ) { return call::Invoke<int>( 0xDF7F8024FCA558F1, p0, p1 ) != 0; } // call 0x143EA7170
	inline int _0xE34EDF9C15A49831( const Guid & p0 ) { return call::Invoke<int>( 0xE34EDF9C15A49831, p0 ); } // call 0x143EA6F30
	inline void _0x54BBBDF3456E23C5( int p0 ) { call::InvokeVoid( 0x54BBBDF3456E23C5, p0 ); } // call 0x143EA6EE0
	inline bool _0xEEE1A7927BDBDDFD( int p0, void * p1, bool p2, bool p3, void * p4, int p5 ) { return call::Invoke<int>( 0xEEE1A7927BDBDDFD, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143EA6750
	inline int _0x6B17F62D4AAF7658( int p0, void * p1 ) { return call::Invoke<int>( 0x6B17F62D4AAF7658, p0, p1 ); } // call 0x143EA6630
	inline bool _INVENTORY_RELEASE_ITEM_COLLECTION( int p0 ) { return call::Invoke<int>( 0xE6BD179ABD5D0CC5, p0 ) != 0; } // call 0x143EA65F0
	inline void _0xBDAD82FDFA0F51C5( int p0 ) { call::InvokeVoid( 0xBDAD82FDFA0F51C5, p0 ); } // call 0x143EA65A0
	inline int _0xBA84388F35C64927( int p0, void * p1 ) { return call::Invoke<int>( 0xBA84388F35C64927, p0, p1 ); } // call 0x143EA64A0
	inline bool _0xCF585BE8C3E5AD49( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xCF585BE8C3E5AD49, p0, p1, p2 ) != 0; } // call 0x143EA6060
	inline bool _0xB48FBC6D23CF4507( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xB48FBC6D23CF4507, p0, p1, p2 ) != 0; } // call 0x143EA5FD0
	inline bool _0xDBEAF62AAB3C57DD( int p0, void * p1 ) { return call::Invoke<int>( 0xDBEAF62AAB3C57DD, p0, p1 ) != 0; } // call 0x143EA5F50
	inline void _0x7974A009B6EC32E0( void * p0, void * p1 ) { call::InvokeVoid( 0x7974A009B6EC32E0, p0, p1 ); } // call 0x143EA5930
	inline int _EXECUTE_INVENTORY_TRANSACTION( int p0, void * p1 ) { return call::Invoke<int>( 0xC18C6FA3D796192A, p0, p1 ); } // call 0x143EA5800
	inline int _INVENTORY_SWAP_INVENTORY_ITEM( int p0, void * p1 ) { return call::Invoke<int>( 0xE4325CEB0D8AC296, p0, p1 ); } // call 0x143EA56F0
	inline bool _0x7145869C1D7EF209( int p0, int p1, void * p2, void * p3, void * p4, int p5, void * p6 ) { return call::Invoke<int>( 0x7145869C1D7EF209, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x143EA55F0
	inline bool _0x516AB3462C14431D( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x516AB3462C14431D, p0, p1, p2, p3 ) != 0; } // call 0x143EA5120
	inline bool _0x3804B0766C7C3C45( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x3804B0766C7C3C45, p0, p1, p2, p3 ) != 0; } // call 0x143EA4EE0
	inline int _0x14CF9C31606769B5( int p0, void * p1 ) { return call::Invoke<int>( 0x14CF9C31606769B5, p0, p1 ); } // call 0x143EA4C40
	inline bool _INVENTORY_USE_MISSION_INVENTORY( bool p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x439300A7595560A9, p0, p1, p2 ) != 0; } // call 0x143EA4B90
	inline int _0x57630A15EAAA0AC4( int p0, void * p1 ) { return call::Invoke<int>( 0x57630A15EAAA0AC4, p0, p1 ); } // call 0x143EA4A50
	inline int _0xDB7F6CAE1493F80E( int p0, void * p1 ) { return call::Invoke<int>( 0xDB7F6CAE1493F80E, p0, p1 ); } // call 0x143EA0790
	inline bool _0x8AE0D845F1506E70( const Guid & p0 ) { return call::Invoke<int>( 0x8AE0D845F1506E70, p0 ) != 0; } // call 0x143EA0360
	inline bool IS_AREA_OCCUPIED( const Guid & p0, const Guid & p1, bool p2, bool p3, int p4, int p5, int p6, const Guid & p7, int p8 ) { return call::Invoke<int>( 0x89DB83537C66BE27, p0, p1, p2, p3, p4, p5, p6, p7, p8 ) != 0; } // call 0x143EA06C0
	inline bool IS_PLAYER_BEING_ARRESTED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x9C3A7C8B37E7C516, p0, p1 ) != 0; } // call 0x1420A0A80
	inline bool IS_BULLET_IN_AREA( const Guid & p0, float p1, bool p2 ) { return call::Invoke<int>( 0x788D286139AD02CF, p0, p1, p2 ) != 0; } // call 0x143EA0660
	inline bool _0x765C023CFD68C8C9( int p0, bool p1 ) { return call::Invoke<int>( 0x765C023CFD68C8C9, p0, p1 ) != 0; } // call 0x143EA0600
	inline bool _0x53E6F24E5FE3AEE7( int p0 ) { return call::Invoke<int>( 0x53E6F24E5FE3AEE7, p0 ) != 0; } // call 0x143EA05E0
	inline int IS_FRONTEND_FADING() { return call::Invoke<int>( 0x128B4AF1E366DE4D ); } // inline, always 0
	inline bool IS_LAW_INCIDENT_ACTIVE( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xEA75345552BFE39C, p0, p1, p2 ) != 0; } // call 0x1409DDEE0
	inline bool IS_INCIDENT_VALID( int p0, bool p1 ) { return call::Invoke<int>( 0x2BEDDB95C60D4E45, p0, p1 ) != 0; } // call 0x143EA05A0
	inline bool IS_INTERIOR_READY( int p0 ) { return call::Invoke<int>( 0x2BA240376BEA9F2D, p0 ) != 0; } // call 0x143EA0540
	inline bool IS_INTERIOR_SCENE( const Guid & p0 ) { return call::Invoke<int>( 0xAF04EFE13F20E9E6, p0 ) != 0; } // call 0x143EA04F0
	inline bool IS_ITEMSET_VALID( int p0 ) { return call::Invoke<int>( 0xAC10A3892CF89A2E, p0 ) != 0; } // call 0x1420A0A60
	inline bool _0xF56CB563EE229030( int p0 ) { return call::Invoke<int>( 0xF56CB563EE229030, p0 ) != 0; } // call 0x143EA04C0
	inline bool _0xB9548C32BD16DC09( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xB9548C32BD16DC09, p0, p1 ) != 0; } // call 0x143EA03D0
	inline bool _0x9C41AE345C272F36( void * p0, int p1 ) { return call::Invoke<int>( 0x9C41AE345C272F36, p0, p1 ) != 0; } // call 0x143EA03C0
	inline bool _0x7A98585A5E66D0D9() { return call::Invoke<int>( 0x7A98585A5E66D0D9 ) != 0; } // call 0x143EA03B0
	inline bool _0xCC532654BF7AE433( const Guid & p0 ) { return call::Invoke<int>( 0xCC532654BF7AE433, p0 ) != 0; } // call 0x145DC3680
	inline bool _0x1DBE99FD7A931702( const Guid & p0 ) { return call::Invoke<int>( 0x1DBE99FD7A931702, p0 ) != 0; } // call 0x143EA0360
	inline bool _0xEF6490AA6C162BBA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xEF6490AA6C162BBA, p0, p1 ) != 0; } // call 0x143EA02F0
	inline bool _0x71047516D733B7C2( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x71047516D733B7C2, p0, p1, p2 ) != 0; } // call 0x143EA0270
	inline bool _0x7A514E53A338357C( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x7A514E53A338357C, p0, p1, p2 ) != 0; } // call 0x143EA0220
	inline bool IS_POSITION_OCCUPIED( const Guid & p0, float p1, bool p2, bool p3, int p4, bool p5, int p6, const Vec3 & p7, int p8 ) { return call::Invoke<int>( 0xBC7CEFEA7DA35C12, p0, p1, p2, p3, p4, p5, p6, p7, p8 ) != 0; } // call 0x143EA0030
	inline bool IS_PROJECTILE_IN_AREA( const Guid & p0, const Guid & p1, bool p2 ) { return call::Invoke<int>( 0x020376BEFA4FF9E1, p0, p1, p2 ) != 0; } // call 0x143E9FFC0
	inline bool _0x2CCF466CEB1A1080( int p0, bool p1 ) { return call::Invoke<int>( 0x2CCF466CEB1A1080, p0, p1 ) != 0; } // call 0x143E9FF60
	inline bool IS_PROJECTILE_TYPE_IN_AREA( const Guid & p0, const Guid & p1, int p2, bool p3 ) { return call::Invoke<int>( 0x1EBDCA38FB69A046, p0, p1, p2, p3 ) != 0; } // call 0x143E9FD00
	inline bool _0x7753CBBD1F06EB8C( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x7753CBBD1F06EB8C, p0, p1, p2 ) != 0; } // call 0x143E9FB60
	inline bool IS_PROJECTILE_TYPE_WITHIN_DISTANCE( const Guid & p0, int p1, float p2, bool p3 ) { return call::Invoke<int>( 0x26129B3B0AE36455, p0, p1, p2, p3 ) != 0; } // call 0x143E9F9D0
	inline bool _0xA45AD5720492E7C4() { return call::Invoke<int>( 0xA45AD5720492E7C4 ) != 0; } // call 0x143E9F9B0
	inline bool IS_STUNT_JUMP_IN_PROGRESS() { return call::Invoke<int>( 0xDF426314DCD4B02A ) != 0; } // call 0x143E9F9B0
	inline bool _0xD9CB15D99D119658( int p0 ) { return call::Invoke<int>( 0xD9CB15D99D119658, p0 ) != 0; } // call 0x143E9F9A0
	inline bool IS_VALID_INTERIOR( int p0 ) { return call::Invoke<int>( 0xA6086093FE83E4CE, p0 ) != 0; } // call 0x1407CD910
	inline bool _0xA2DB9D3C520E55C6( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xA2DB9D3C520E55C6, p0, p1, p2 ) != 0; } // call 0x143E9F920
	inline bool _0xF700889224CEC3F4( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xF700889224CEC3F4, p0, p1, p2 ) != 0; } // call 0x143E9F8F0
	inline bool _0x607BEC74A4846816( const Guid & p0 ) { return call::Invoke<int>( 0x607BEC74A4846816, p0 ) != 0; } // call 0x1420A0A20
	inline bool IS_PLAYER_WANTED_LEVEL_GREATER( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xDBCDB3C91E3F52B3, p0, p1 ) != 0; } // call 0x1420A09D0
	inline bool _IS_OVERRIDE_WEATHER_ACTIVE() { return call::Invoke<int>( 0x9E97248D209BAC99 ) != 0; } // call 0x143E9F8E0
	inline bool _ITEMDATABASE_CAN_EQUIP_ITEM_ON_CATEGORY( int p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0xA88BD51A7A9006D3, p0, p1, p2, p3 ) != 0; } // call 0x143E9F890
	inline int _ITEMDATABASE_CREATE_ITEM_COLLECTION( const Guid & p0, const Guid & p1, const Guid & p2, void * p3, void * p4, void * p5, int p6, int p7 ) { return call::Invoke<int>( 0x65186BF78E105866, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x143E9F360
	inline bool _0x3B4847F6025E2FB2( int p0, const Guid & p1, void * p2, int p3 ) { return call::Invoke<int>( 0x3B4847F6025E2FB2, p0, p1, p2, p3 ) != 0; } // call 0x143E9F2F0
	inline bool _ITEMDATABASE_DOES_ITEM_HAVE_TAG( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xA52A97A900A04A9F, p0, p1, p2 ) != 0; } // call 0x143E9F290
	inline bool _0xD60FBEFE15804600( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xD60FBEFE15804600, p0, p1, p2 ) != 0; } // call 0x145867BA0
	inline bool _0x0307BB72CAD44418( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x0307BB72CAD44418, p0, p1, p2 ) != 0; } // call 0x143E9EE30
	inline bool _ITEMDATABASE_FILLOUT_AWARD_ITEM_INFO( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x229BB694EDE2DFFA, p0, p1, p2, p3 ) != 0; } // call 0x143E9EDC0
	inline bool _ITEMDATABASE_FILLOUT_AWARD_UNLOCK_FLAG( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x35D6BF6472FD66B7, p0, p1, p2, p3 ) != 0; } // call 0x1420A07A0
	inline int _ITEMDATABASE_FILLOUT_BUNDLE_UI_DATA( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xC8D72D9C8B3C4EF6, p0, p1, p2 ); } // call 0x143E9EAF0, always 1
	inline bool _ITEMDATABASE_FILLOUT_BUY_AWARD_ACQUIRE_COSTS( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x8985F65D4AD1DF09, p0, p1, p2 ) != 0; } // call 0x143E9E6A0
	inline bool _0x3ACEE1955E2D7A53( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x3ACEE1955E2D7A53, p0, p1, p2 ) != 0; } // call 0x145DC3640
	inline bool _ITEMDATABASE_FILLOUT_BUY_AWARD_UI_DATA( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x319E2840072F6107, p0, p1, p2 ) != 0; } // call 0x143E9E3B0
	inline bool ITEMDATABASE_FILLOUT_ITEM_EFFECT_ID_INFO( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xD802E54030D2C9F2, p0, p1, p2 ) != 0; } // call 0x14194E730
	inline bool ITEMDATABASE_FILLOUT_ITEM_BY_NAME( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x82CBE33BD59EF411, p0, p1, p2 ) != 0; } // call 0x141D1D9F0
	inline bool _ITEMDATABASE_FILLOUT_ITEM_EFFECT_IDS( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x23AA44196C86419F, p0, p1, p2 ) != 0; } // call 0x143E9DE50
	inline bool ITEMDATABASE_FILLOUT_ITEM_INFO( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x4023EC4D016F5443, p0, p1, p2 ) != 0; } // call 0x1420A0750
	inline int _ITEMDATABASE_FILLOUT_UI_DATA( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x2398539F4790833D, p0, p1, p2 ); } // call 0x141A87A70, always 1
	inline bool _GET_SHOP_OFFER_DATA_1( int p0, int p1, void * p2, int p3, int p4 ) { return call::Invoke<int>( 0x985DA88A988D57C3, p0, p1, p2, p3, p4 ) != 0; } // call 0x141906B70
	inline int _ITEMDATABASE_GET_ACQUIRE_COSTS_COUNT( int p0, int p1 ) { return call::Invoke<int>( 0x6D2FBEBBFE02252C, p0, p1 ); } // call 0x1420A0680
	inline int _ITEMDATABASE_GET_AWARD_ITEM_COUNT( int p0, int p1 ) { return call::Invoke<int>( 0x86A6E89EC0556D75, p0, p1 ); } // call 0x143E9DE20
	inline int _0x8F4C0D000EAB7E44( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x8F4C0D000EAB7E44, p0, p1, p2 ); } // call 0x1420A0710
	inline int _0xCBAAABFE40F0766F( int p0, int p1 ) { return call::Invoke<int>( 0xCBAAABFE40F0766F, p0, p1 ); } // call 0x1416265C0
	inline bool _0x47B8464CA68E127D( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x47B8464CA68E127D, p0, p1, p2 ) != 0; } // call 0x141CEB8F0
	inline bool _ITEMDATABASE_GET_AWARD_COST_MODIFIERS( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x5C7B18AA17E2FC87, p0, p1, p2 ) != 0; } // call 0x143E9DDF0
	inline int _ITEMDATABASE_GET_AWARD_UNLOCK_FLAG_COUNT( int p0, int p1 ) { return call::Invoke<int>( 0x386C7DC8B7DD631F, p0, p1 ); } // call 0x145DC3610
	inline bool _ITEMDATABASE_GET_BUNDLE_ACQUIRE_COST( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x40078091C5F49985, p0, p1, p2, p3 ) != 0; } // call 0x143E9DAD0
	inline int _ITEMDATABASE_GET_BUNDLE_ACQUIRE_COSTS_COUNT( int p0, int p1 ) { return call::Invoke<int>( 0x96D4162485CA58D5, p0, p1 ); } // call 0x143E9DAC0
	inline bool _0xCD3C022E858E82B5( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xCD3C022E858E82B5, p0, p1, p2 ) != 0; } // call 0x143E9D090
	inline bool _0xA3D6688E35566E81( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0xA3D6688E35566E81, p0, p1, p2, p3 ) != 0; } // call 0x143E9C4F0
	inline bool _0x3FBA615FA8BDD24A( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x3FBA615FA8BDD24A, p0, p1, p2 ) != 0; } // call 0x143E9C4C0
	inline int _GET_DEFAULT_ITEM_SLOT_INFO( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xA827E8BD9BAD4E2C, p0, p1, p2 ); } // call 0x141A4A9D0
	inline int _ITEMDATABASE_GET_FITS_SLOT_COUNT( int p0, int p1 ) { return call::Invoke<int>( 0x403064B9D68F2E29, p0, p1 ); } // call 0x145DC35E0
	inline bool _ITEMDATABASE_GET_FITS_SLOT_INFO( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x9312AD9E88DEF3EB, p0, p1, p2, p3 ) != 0; } // call 0x1420A0630
	inline int _ITEMDATABASE_GET_HAS_SLOT_COUNT( int p0, int p1 ) { return call::Invoke<int>( 0xA86288EFBB6EAF97, p0, p1 ); } // call 0x145DC35B0
	inline bool _ITEMDATABASE_GET_HAS_SLOT_INFO( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0x817C893075642F24, p0, p1, p2, p3 ) != 0; } // call 0x1420A05D0
	inline int _ITEMDATABASE_GET_ITEM_PATHSET( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xCEE738C70BBAD317, p0, p1, p2 ); } // call 0x14138C560
	inline int _ITEMDATABASE_GET_BUNDLE_ITEM_COUNT( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xFEFEA206CCCD96A4, p0, p1, p2 ); } // call 0x143E9C470
	inline bool _ITEMDATABASE_GET_BUNDLE_ITEM_INFO( int p0, void * p1, void * p2, int p3 ) { return call::Invoke<int>( 0xB49974A8A2B75881, p0, p1, p2, p3 ) != 0; } // call 0x143E9C100
	inline int _ITEMDATABASE_GET_BUNDLE_ID( int p0, int p1 ) { return call::Invoke<int>( 0xF494897576E5BA69, p0, p1 ); } // call 0x143E9C0E0
	inline bool _INVENTORY_GET_INVENTORY_ITEM_FIT_SLOT( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x90507B02466E01E9, p0, p1, p2 ) != 0; } // call 0x143E9C020
	inline bool _ITEMDATABASE_GET_COMPONENT_ITEM( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x8DF3D1BE78AF0965, p0, p1, p2 ) != 0; } // call 0x143E9BFE0
	inline bool _INVENTORY_GET_INVENTORY_ITEM_COMPATIBLE_SLOTS( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x6F84BBD7653AC349, p0, p1, p2 ) != 0; } // call 0x1420A04F0
	inline int _GET_ITEM_SLOT_MAX_COUNT( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x1D895AB517F1AF41, p0, p1, p2 ); } // call 0x141729700
	inline bool _ITEMDATABASE_GET_ITEM_PRICE_MODIFIERS( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x8654F3B7B14C8554, p0, p1, p2 ) != 0; } // call 0x141868FC0
	inline Guid _0x5A40EA054C33F259( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x5A40EA054C33F259, p0, p1, p2 ); } // call 0x143E9BF10
	inline bool _GET_SHOP_OFFER_DATA_2( int p0, int p1, void * p2, int p3, int p4, int p5 ) { return call::Invoke<int>( 0xD69755B93B2427DE, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x141906B90
	inline bool _0xF84A314BE7F31CCE( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xF84A314BE7F31CCE, p0, p1, p2 ) != 0; } // call 0x143E9BC80
	inline bool _0xF1F90ECDD790EABF( int p0, int p1, void * p2, int p3 ) { return call::Invoke<int>( 0xF1F90ECDD790EABF, p0, p1, p2, p3 ) != 0; } // call 0x143E9B9E0
	inline int _0x007D089A5F4A8CBA( int p0, int p1 ) { return call::Invoke<int>( 0x007D089A5F4A8CBA, p0, p1 ); } // call 0x143E9B950
	inline bool _0x8BFBFDE2CEE11699( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x8BFBFDE2CEE11699, p0, p1, p2 ) != 0; } // call 0x143E9B900
	inline bool _0xA5E78ACDE0708B78( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xA5E78ACDE0708B78, p0, p1, p2 ) != 0; } // call 0x143E9B890
	inline Guid _0xD6970931B37304B3( int p0, void * p1, int p2 ) { return call::Invoke<Guid>( 0xD6970931B37304B3, p0, p1, p2 ); } // call 0x143E9B7A0
	inline void * _0xFFE079C8E451C6C2( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0xFFE079C8E451C6C2, p0, p1, p2 ); } // call 0x143E9B500
	inline int _0x0EDEAC7A7A8ED961( int p0, int p1 ) { return call::Invoke<int>( 0x0EDEAC7A7A8ED961, p0, p1 ); } // call 0x143E9B4C0
	inline bool _0x3E2BAA92DAD86190( int p0, int p1 ) { return call::Invoke<int>( 0x3E2BAA92DAD86190, p0, p1 ) != 0; } // call 0x1420A04C0
	inline bool _ITEMDATABASE_GET_PRIORITY_ACCESS_AWARD( int p0, int p1 ) { return call::Invoke<int>( 0xB3F7481910DAB0E5, p0, p1 ) != 0; } // call 0x1420A04A0
	inline bool _ITEMDATABASE_IS_BUNDLE_VALID( int p0, int p1 ) { return call::Invoke<int>( 0x916359D1BCF77ED5, p0, p1 ) != 0; } // call 0x143E9B4A0
	inline bool ITEMDATABASE_IS_BUYABLE_AWARD_VALID( int p0, int p1 ) { return call::Invoke<int>( 0xC05BDDEBB318ACDF, p0, p1 ) != 0; } // call 0x1419A2FB0
	inline bool _ITEMDATABASE_IS_INTRINSIC_ITEM( int p0, int p1 ) { return call::Invoke<int>( 0x5F9C66A1CC80771C, p0, p1 ) != 0; } // call 0x143E9B470
	inline bool _0x5244C93E0454924A( int p0 ) { return call::Invoke<int>( 0x5244C93E0454924A, p0 ) != 0; } // call 0x143E9B440
	inline bool _ITEMDATABASE_IS_KEY_VALID( int p0, int p1 ) { return call::Invoke<int>( 0x77CCC02E92A2AE4E, p0, p1 ) != 0; } // call 0x1420A0480
	inline bool _0xD790C2F4B1F419C5( int p0, int p1, int p2, int p3, int p4 ) { return call::Invoke<int>( 0xD790C2F4B1F419C5, p0, p1, p2, p3, p4 ) != 0; } // call 0x143E9B220
	inline int _ITEMDATABASE_LOCALIZATION_GET_NUM_LABEL_TYPES( int p0, int p1 ) { return call::Invoke<int>( 0x76EFB79531395BE1, p0, p1 ); } // call 0x143E9B190
	inline int _ITEMDATABASE_LOCALIZATION_GET_NUM_VALUES( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x5EC11515B677A27D, p0, p1, p2 ); } // call 0x143E9B0E0
	inline int _ITEMDATABASE_LOCALIZATION_GET_TYPE( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x2FF8C2B53540A2BE, p0, p1, p2 ); } // call 0x143E9B030
	inline int _ITEMDATABASE_LOCALIZATION_GET_VALUE( int p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x23129158651A9EF0, p0, p1, p2, p3 ); } // call 0x143E9AF60
	inline bool _ITEMDATABASE_RELEASE_ITEM_COLLECTION( int p0 ) { return call::Invoke<int>( 0x056CC52134484912, p0 ) != 0; } // call 0x143E9AF30
	inline bool _0xEC2A81094EF254A1( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, void * p6, int p7, int p8 ) { return call::Invoke<int>( 0xEC2A81094EF254A1, p0, p1, p2, p3, p4, p5, p6, p7, p8 ) != 0; } // call 0x143E9AAB0
	inline bool _0x1CCE7A09C5E0E660( const Guid & p0, const Guid & p1, float p2, float p3, const Guid & p4, const Guid & p5, const Guid & p6, void * p7, int p8, int p9 ) { return call::Invoke<int>( 0x1CCE7A09C5E0E660, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ) != 0; } // call 0x143E9A8D0
	inline bool _0x2021112D62335EEF( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, int p6, int p7 ) { return call::Invoke<int>( 0x2021112D62335EEF, p0, p1, p2, p3, p4, p5, p6, p7 ) != 0; } // call 0x143E9A780
	inline float _0x9E8C7CE1C021404F( float p0 ) { return call::Invoke<float>( 0x9E8C7CE1C021404F, p0 ); } // call 0x143E9A770
	inline float _0x955C8F255C4B8419( float p0 ) { return call::Invoke<float>( 0x955C8F255C4B8419, p0 ); } // call 0x143E9A760
	inline bool _0x9D19D207FE70CF28( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x9D19D207FE70CF28, p0, p1 ) != 0; } // call 0x143E9A600
	inline bool _0xC64DB284D4D105EB( int p0 ) { return call::Invoke<int>( 0xC64DB284D4D105EB, p0 ) != 0; } // call 0x143E9A530
	inline bool _0xD6D2DC0371BFC197( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xD6D2DC0371BFC197, p0, p1, p2 ) != 0; } // call 0x143E9A520
	inline int NUM_CRIMES_SUPPRESSED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6E0B837F3F717FB3, p0, p1 ); } // call 0x143E9A4E0
	inline void _0x1AA4540B8F029320( bool p0 ) { call::InvokeVoid( 0x1AA4540B8F029320, p0 ); } // call 0x143E9A4C0
	inline void _0x22659BE4BEDD26A1( int p0 ) { call::InvokeVoid( 0x22659BE4BEDD26A1, p0 ); } // call 0x141A4AAC0
	inline int _0x7924F9AB59D03AFB( int p0, int p1 ) { return call::Invoke<int>( 0x7924F9AB59D03AFB, p0, p1 ); } // call 0x143E9A420
	inline int _0x526663DE0590F705( int p0, int p1 ) { return call::Invoke<int>( 0x526663DE0590F705, p0, p1 ); } // call 0x143E9A380
	inline int _0x729BF23DF0F35D0D( int p0 ) { return call::Invoke<int>( 0x729BF23DF0F35D0D, p0 ); } // call 0x143E9A2A0
	inline void PIN_INTERIOR_IN_MEMORY( int p0 ) { call::InvokeVoid( 0x4097FE9742C2CC15, p0 ); } // call 0x143E9A260
	inline void _0x0C684A9E1350568E( int p0, bool p1 ) { call::InvokeVoid( 0x0C684A9E1350568E, p0, p1 ); } // call 0x143E9A220
	inline void _0x5A61BC091BDB0458( int p0, void * p1 ) { call::InvokeVoid( 0x5A61BC091BDB0458, p0, p1 ); } // call 0x141BCA530
	inline bool _0x9A57564FCCB72942( int p0 ) { return call::Invoke<int>( 0x9A57564FCCB72942, p0 ) != 0; } // call 0x1459E0D60
	inline bool _0x067CE418333A1B8A( int p0, int p1 ) { return call::Invoke<int>( 0x067CE418333A1B8A, p0, p1 ) != 0; } // call 0x143E9A210
	inline bool _QUEUE_SAVEGAME_OPERATION( int p0 ) { return call::Invoke<int>( 0x25B9A814D864F969, p0 ) != 0; } // call 0x143E9A200
	inline void _0x96ECCB0515355B5A() { call::InvokeVoid( 0x96ECCB0515355B5A ); } // call 0x143E9A1A0
	inline void _0x01668BE528FB3042( void * p0 ) { call::InvokeVoid( 0x01668BE528FB3042, p0 ); } // call 0x1459497C0
	inline void _0xB31A695CA55825E5( void * p0 ) { call::InvokeVoid( 0xB31A695CA55825E5, p0 ); } // call 0x1459495F0
	inline bool _0x0FE70805F79483CA( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x0FE70805F79483CA, p0, p1, p2 ) != 0; } // call 0x143E9A190
	inline int _0x7F60561B4C0BEB25( int p0, void * p1, int p2, int p3 ) { return call::Invoke<int>( 0x7F60561B4C0BEB25, p0, p1, p2, p3 ); } // call 0x1405F2DF0
	inline void _0x3CFD57A79D6877CE( int p0 ) { call::InvokeVoid( 0x3CFD57A79D6877CE, p0 ); } // call 0x143E9A170
	inline void _0x8D7FC24751107432( int p0 ) { call::InvokeVoid( 0x8D7FC24751107432, p0 ); } // call 0x143E9A140
	inline void _0x73D9CF64D8561193( void * p0, int p1 ) { call::InvokeVoid( 0x73D9CF64D8561193, p0, p1 ); } // call 0x145DC35A0
	inline void _0x3D5E3D9C92683648( const Guid & p0 ) { call::InvokeVoid( 0x3D5E3D9C92683648, p0 ); } // call 0x143E9A100
	inline void _0x24B7F84B4D189D25( int p0, void * p1 ) { call::InvokeVoid( 0x24B7F84B4D189D25, p0, p1 ); } // call 0x143E99FC0
	inline void REMOVE_DISPATCH_SPAWN_BLOCKING_AREA( int p0 ) { call::InvokeVoid( 0x797223A4B608AE09, p0 ); } // call 0x143E99FB0
	inline void REMOVE_FROM_ITEMSET( int p0, int p1 ) { call::InvokeVoid( 0x4BD623DB3A455BCD, p0, p1 ); } // call 0x143E99F70
	inline bool _0xAEF2ADBC05DF3388( int p0, int p1 ) { return call::Invoke<int>( 0xAEF2ADBC05DF3388, p0, p1 ) != 0; } // call 0x143E99F40
	inline bool _0x015459341C6A1F83( int p0, int p1 ) { return call::Invoke<int>( 0x015459341C6A1F83, p0, p1 ) != 0; } // call 0x143E99F20
	inline bool _0xE9714D059B583460( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xE9714D059B583460, p0, p1, p2 ) != 0; } // call 0x143E99F10
	inline bool _0xE046A2B252AF148F( int p0, int p1 ) { return call::Invoke<int>( 0xE046A2B252AF148F, p0, p1 ) != 0; } // call 0x143E99EF0
	inline void _0xD91AA37E72B91618( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD91AA37E72B91618, p0, p1 ); } // call 0x143E99E20
	inline void _0xE5F19E66941F1B31( int p0, bool p1 ) { call::InvokeVoid( 0xE5F19E66941F1B31, p0, p1 ); } // call 0x143E99E10
	inline bool _0x115D54F1C14FDA93( const Guid & p0 ) { return call::Invoke<int>( 0x115D54F1C14FDA93, p0 ) != 0; } // call 0x143E99DA0
	inline void _REMOVE_POP_MULTIPLIER_SPHERE( int p0, bool p1 ) { call::InvokeVoid( 0x1ACBD22F4F52F0C1, p0, p1 ); } // call 0x143E99D00
	inline void REMOVE_SCRIPT_FIRE_POSITION() { call::InvokeVoid( 0x35DECF1A3B15507B ); } // call 0x143E99CF0
	inline void REPORT_CRIME( void * p0 ) { call::InvokeVoid( 0xF787567009FC7988, p0 ); } // call 0x143E99BC0
	inline void REPORT_POLICE_SPOTTED_PLAYER( const Guid & p0, int p1 ) { call::InvokeVoid( 0x05963394343308C0, p0, p1 ); } // call 0x143E99A80
	inline bool _IS_LAW_PED_INVESTIGATING_PLAYER( int p0 ) { return call::Invoke<int>( 0x5F1FCCF0AE7A57DB, p0 ) != 0; } // call 0x143E99A60
	inline int _0xF3C87E2F9F2FF6B1() { return call::Invoke<int>( 0xF3C87E2F9F2FF6B1 ); } // call 0x143E99A40
	inline bool _0x3917CCB414B4228D( void * p0, int p1, int p2, bool p3, void * p4, int p5 ) { return call::Invoke<int>( 0x3917CCB414B4228D, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143E99700
	inline void * _0xAAB1DA038E5C18C0( const Guid & p0, int p1, int p2, void * p3, int p4 ) { return call::Invoke<void *>( 0xAAB1DA038E5C18C0, p0, p1, p2, p3, p4 ); } // call 0x143E98F10
	inline void * _0xF5232E6708E87849( void * p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0xF5232E6708E87849, p0, p1, p2, p3 ); } // call 0x143E98E80
	inline void * _0x0D705C30D6E46F42( const Guid & p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0x0D705C30D6E46F42, p0, p1, p2, p3 ); } // call 0x143E986C0
	inline bool _0xAC4EF8F92E5C040C( void * p0, int p1, bool p2, void * p3, int p4 ) { return call::Invoke<int>( 0xAC4EF8F92E5C040C, p0, p1, p2, p3, p4 ) != 0; } // call 0x143E97F80
	inline void * _0x9E4F889A82485E21( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x9E4F889A82485E21, p0, p1, p2 ); } // call 0x143E97600
	inline int _0xF2713A2FA9ED06EC( int p0 ) { return call::Invoke<int>( 0xF2713A2FA9ED06EC, p0 ); } // call 0x143E975A0
	inline bool _0x40EE23F48CCDCC65( const Guid & p0, const Guid & p1, int p2, const Guid & p3, int p4, int p5 ) { return call::Invoke<int>( 0x40EE23F48CCDCC65, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x143E974A0
	inline void _0xB97DFBC724BFCF47( int p0 ) { call::InvokeVoid( 0xB97DFBC724BFCF47, p0 ); } // call 0x143E97490
	inline void RESET_PLAYER_ARREST_STATE( const Guid & p0 ) { call::InvokeVoid( 0x3CE0E8AFED6E86CE, p0 ); } // call 0x143E97460
	inline void _0x5BAF165C48306867() { call::InvokeVoid( 0x5BAF165C48306867 ); } // call 0x145946DE0
	inline void _CLEAR_OVERRIDE_WEATHER() { call::InvokeVoid( 0xD887F29B1E4B71CB ); } // call 0x143E97450
	inline void RESET_DISPATCH_SPAWN_BLOCKING_AREAS() { call::InvokeVoid( 0x3A33291F0FB70F9A ); } // call 0x143E97440
	inline void _0x1BEBB141206D576B( int p0, int p1 ) { call::InvokeVoid( 0x1BEBB141206D576B, p0, p1 ); } // call 0x143E97430
	inline void _0x4A36708A59FA5270( int p0, void * p1 ) { call::InvokeVoid( 0x4A36708A59FA5270, p0, p1 ); } // call 0x143E97300
	inline void _0xE682DACD61620579() { call::InvokeVoid( 0xE682DACD61620579 ); } // call 0x143E972C0
	inline bool _0xA70D7ED4A603BE28( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xA70D7ED4A603BE28, p0, p1, p2 ) != 0; } // call 0x143E97280
	inline int _0xE6A54FA37EBEEFF1( int p0, bool p1 ) { return call::Invoke<int>( 0xE6A54FA37EBEEFF1, p0, p1 ); } // call 0x143E97220
	inline void RESET_WANTED_LEVEL_DIFFICULTY( const Guid & p0 ) { call::InvokeVoid( 0x7174F351F9D2EB0E, p0 ); } // call 0x143E971F0
	inline void _0x06E9466BDBC31217() { call::InvokeVoid( 0x06E9466BDBC31217 ); } // inline
	inline int _0x18BF4B8DCC2DA693( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x18BF4B8DCC2DA693, p0, p1, p2 ); } // call 0x143E97020
	inline void _0x5DC1B8E8C7FA6938( int p0 ) { call::InvokeVoid( 0x5DC1B8E8C7FA6938, p0 ); } // call 0x143E96FF0
	inline void RETAIN_ENTITY_IN_INTERIOR( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA0E940A3A429E98C, p0, p1 ); } // call 0x143E96F70
	inline void _0xD6F4C201E1AFE58E( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xD6F4C201E1AFE58E, p0, p1, p2 ); } // call 0x143E96F60
	inline void _0x3DB4761858FD0535( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3DB4761858FD0535, p0, p1 ); } // call 0x143E96F30
	inline void SET_ALL_NEUTRAL_RANDOM_PEDS_FLEE_THIS_FRAME( const Guid & p0 ) { call::InvokeVoid( 0x8192C08DE98AD255, p0 ); } // call 0x143E96F10
	inline void _0xC1633965659D7DBA( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC1633965659D7DBA, p0, p1 ); } // call 0x143E96EE0
	inline void _0xDBAEABF8D0727603( bool p0 ) { call::InvokeVoid( 0xDBAEABF8D0727603, p0 ); } // call 0x143E96ED0
	inline void _0xCC94A82A03884C23( const Guid & p0, int p1 ) { call::InvokeVoid( 0xCC94A82A03884C23, p0, p1 ); } // call 0x143E96EA0
	inline void SET_ALL_RANDOM_PEDS_FLEE_THIS_FRAME( const Guid & p0 ) { call::InvokeVoid( 0xD0E214F52A3E6759, p0 ); } // call 0x143E96E80
	inline void _0xA60F156AFF14261A( int p0, bool p1 ) { call::InvokeVoid( 0xA60F156AFF14261A, p0, p1 ); } // call 0x143E96E40
	inline void _SET_AMBIENT_LAW_IGNORE_PED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE34DDDDEB5DCE9F9, p0, p1 ); } // call 0x143E96DD0
	inline void _0x4EF83194F9141FBD( void * p0, int p1, bool p2, int p3 ) { call::InvokeVoid( 0x4EF83194F9141FBD, p0, p1, p2, p3 ); } // call 0x143E96910
	inline void _0x3F4D07D3293F5738( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3F4D07D3293F5738, p0, p1 ); } // call 0x143E968E0
	inline void _0x62D6FDFEA82F839E( int p0 ) { call::InvokeVoid( 0x62D6FDFEA82F839E, p0 ); } // call 0x143E968D0
	inline void _0x8A31B74018B9ED44( int p0, bool p1 ) { call::InvokeVoid( 0x8A31B74018B9ED44, p0, p1 ); } // call 0x143E96890
	inline void _0xC62EB7180D2D9B96( int p0, bool p1 ) { call::InvokeVoid( 0xC62EB7180D2D9B96, p0, p1 ); } // call 0x143E96840
	inline void _0x4095C5D4D9C37B64( int p0, float p1 ) { call::InvokeVoid( 0x4095C5D4D9C37B64, p0, p1 ); } // call 0x143E96800
	inline void _0xC728BBA9810D5D01( int p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0xC728BBA9810D5D01, p0, p1, p2, p3 ); } // call 0x143E96790
	inline bool _0xC564DBE7301F124C( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xC564DBE7301F124C, p0, p1, p2 ) != 0; } // call 0x143E96700
	inline void _0x7042B9CCAD69C9EC( int p0, bool p1 ) { call::InvokeVoid( 0x7042B9CCAD69C9EC, p0, p1 ); } // call 0x143E966D0
	inline void SET_EVERYONE_IGNORE_PLAYER( const Guid & p0, int p1 ) { call::InvokeVoid( 0x76DA47ADCB9CF589, p0, p1 ); } // call 0x143E96610
	inline void _0xFC2FB742A0E6A6F3( void * p0, bool p1 ) { call::InvokeVoid( 0xFC2FB742A0E6A6F3, p0, p1 ); } // call 0x143E96530
	inline void _0x8A9EF83DB9739893( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8A9EF83DB9739893, p0, p1 ); } // call 0x143E96510
	inline void _0x080FFE81EDA3499E( void * p0, bool p1 ) { call::InvokeVoid( 0x080FFE81EDA3499E, p0, p1 ); } // call 0x143E96430
	inline void _0xD41C3E867A5D4652( bool p0 ) { call::InvokeVoid( 0xD41C3E867A5D4652, p0 ); } // call 0x143E96410
	inline void _0xA222228308F4B874( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA222228308F4B874, p0, p1 ); } // call 0x143E963A0
	inline void SET_GAME_PAUSED( bool p0 ) { call::InvokeVoid( 0xD74E21B50513F772, p0 ); } // call 0x143E96360
	inline void _0xDDB8A43E03C55389( int p0 ) { call::InvokeVoid( 0xDDB8A43E03C55389, p0 ); } // call 0x1457E1C60
	inline bool _0xBCDD1890C94DD6E5( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xBCDD1890C94DD6E5, p0, p1, p2 ) != 0; } // call 0x143E96300
	inline void _0x37C62CA51CFFFBFF( int p0, bool p1 ) { call::InvokeVoid( 0x37C62CA51CFFFBFF, p0, p1 ); } // call 0x143E962C0
	inline void _0xF851225DB2846A9D( int p0, const Guid & p1 ) { call::InvokeVoid( 0xF851225DB2846A9D, p0, p1 ); } // call 0x143E96290
	inline void _0xDB556AD884F1EAA1( bool p0 ) { call::InvokeVoid( 0xDB556AD884F1EAA1, p0 ); } // call 0x143E96280
	inline void _0x17F3890A33BB0E1C( bool p0 ) { call::InvokeVoid( 0x17F3890A33BB0E1C, p0 ); } // call 0x143E96260
	inline void _0x9B10D2F10DC7C11E( int p0, const Guid & p1, void * p2 ) { call::InvokeVoid( 0x9B10D2F10DC7C11E, p0, p1, p2 ); } // call 0x143E96110
	inline void _SET_ITEM_PROMPT_INFO_REQUEST( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xCAF09BEC02BE2E2B, p0, p1 ); } // call 0x14183AFB0
	inline void _0x3C5C1656AED113D2( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3C5C1656AED113D2, p0, p1 ); } // call 0x143E960E0
	inline bool _0xBBBABB267446647A( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xBBBABB267446647A, p0, p1 ) != 0; } // call 0x14582A390
	inline void _0xCB698BE5499AABE9( bool p0 ) { call::InvokeVoid( 0xCB698BE5499AABE9, p0 ); } // call 0x143E960D0
	inline void SET_MAX_WANTED_LEVEL( int p0 ) { call::InvokeVoid( 0x11DC91E6D75B42D3, p0 ); } // call 0x143E960C0
	inline void _SET_MAX_WANTED_LEVEL_2( int p0 ) { call::InvokeVoid( 0xEA51341D15921F32, p0 ); } // call 0x143E960B0
	inline void _0x1DE2344762D1AE35( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1DE2344762D1AE35, p0, p1 ); } // call 0x143E96040
	inline void _0xD7E57470B7F6F964( int p0, bool p1 ) { call::InvokeVoid( 0xD7E57470B7F6F964, p0, p1 ); } // call 0x143E95FF0
	inline void _SET_PED_LAW_BEHAVIOUR( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0E8BD0B87E6522A1, p0, p1 ); } // call 0x143E95F80
	inline bool _0xE87223F8BC3B8547( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xE87223F8BC3B8547, p0, p1, p2 ) != 0; } // call 0x143E95EB0
	inline bool _0x895DCFB4698674C9( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x895DCFB4698674C9, p0, p1 ) != 0; } // call 0x143E95DF0
	inline void _0x37A6A63FE57FA549( bool p0 ) { call::InvokeVoid( 0x37A6A63FE57FA549, p0 ); } // call 0x143E95DE0
	inline void SET_MISSION_FLAG( bool p0 ) { call::InvokeVoid( 0xA57D0A7C46C570F5, p0 ); } // call 0x143E95DD0
	inline void _0x8F569CB89CA9B778( int p0, float p1 ) { call::InvokeVoid( 0x8F569CB89CA9B778, p0, p1 ); } // call 0x143E95DC0
	inline void _0x5599F0AA2537F0C7( int p0, int p1, float p2 ) { call::InvokeVoid( 0x5599F0AA2537F0C7, p0, p1, p2 ); } // call 0x143E95DB0
	inline void _0x2901BF954B911492() { call::InvokeVoid( 0x2901BF954B911492 ); } // call 0x143E95D70
	inline void _0x307EF1D689D879F5() { call::InvokeVoid( 0x307EF1D689D879F5 ); } // call 0x143E95D30
	inline void _0x9D9CD2CF2AE9AF0E() { call::InvokeVoid( 0x9D9CD2CF2AE9AF0E ); } // call 0x1459447E0
	inline void _0x29D7CBBB791D763F( int p0, bool p1 ) { call::InvokeVoid( 0x29D7CBBB791D763F, p0, p1 ); } // call 0x143E95C40
	inline void _0x70B8F3167CBC667E( int p0, int p1, void * p2 ) { call::InvokeVoid( 0x70B8F3167CBC667E, p0, p1, p2 ); } // call 0x143E95BF0
	inline void _0x412FBFBBAD843E28( int p0, float p1 ) { call::InvokeVoid( 0x412FBFBBAD843E28, p0, p1 ); } // call 0x143E95B90
	inline void _0xFBEE0B72DA4A38F0( int p0, void * p1 ) { call::InvokeVoid( 0xFBEE0B72DA4A38F0, p0, p1 ); } // call 0x143E95B30
	inline void _0x031736BF9126F80D( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x031736BF9126F80D, p0, p1, p2 ); } // call 0x143E95AC0
	inline void _0x1447D878C2BBC92C( int p0, bool p1 ) { call::InvokeVoid( 0x1447D878C2BBC92C, p0, p1 ); } // call 0x143E95A80
	inline void _0xC8F5969A8EA2F52B( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC8F5969A8EA2F52B, p0, p1 ); } // call 0x143E95A10
	inline void _0x2387008DF9672C78( int p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x2387008DF9672C78, p0, p1, p2 ); } // call 0x143E95950
	inline void _0xB565357909C05D62( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB565357909C05D62, p0, p1 ); } // call 0x14179BB00
	inline void _0x6A9F030D8D984D25( float p0 ) { call::InvokeVoid( 0x6A9F030D8D984D25, p0 ); } // call 0x143E95940
	inline void SET_RAIN( float p0 ) { call::InvokeVoid( 0xD97CF029E6C203FA, p0 ); } // call 0x143E95930
	inline void _0x1911CB718B03970E( int p0 ) { call::InvokeVoid( 0x1911CB718B03970E, p0 ); } // call 0x143E95900
	inline void _0x0A448C7BE12A8065( void * p0 ) { call::InvokeVoid( 0x0A448C7BE12A8065, p0 ); } // call 0x145C20B00
	inline void _0x5DEA1F1A979DE4FB( int p0, int p1, int p2 ) { call::InvokeVoid( 0x5DEA1F1A979DE4FB, p0, p1, p2 ); } // call 0x143E958F0
	inline void _0xF33E27C8D1F03DC0( int p0, int p1, int p2 ) { call::InvokeVoid( 0xF33E27C8D1F03DC0, p0, p1, p2 ); } // call 0x143E958E0
	inline void _0xB95D6C052D41C9D1( float p0 ) { call::InvokeVoid( 0xB95D6C052D41C9D1, p0 ); } // call 0x143E958B0
	inline void _0xE9A47BB4FEA07BFB( float p0 ) { call::InvokeVoid( 0xE9A47BB4FEA07BFB, p0 ); } // call 0x143E95880
	inline void _0x670513015E5CCC78( float p0 ) { call::InvokeVoid( 0x670513015E5CCC78, p0 ); } // call 0x143E95850
	inline void SET_TIME_SCALE( float p0 ) { call::InvokeVoid( 0xAF7AB7A9697D509F, p0 ); } // call 0x143E957B0
	inline void _0xAD8AF72A3A7F5A90( int p0 ) { call::InvokeVoid( 0xAD8AF72A3A7F5A90, p0 ); } // call 0x143E95790
	inline void _0x83959D5574D7F0BE( int p0, bool p1 ) { call::InvokeVoid( 0x83959D5574D7F0BE, p0, p1 ); } // call 0x143E95740
	inline void _0xD68498E65D4DEE16( bool p0 ) { call::InvokeVoid( 0xD68498E65D4DEE16, p0 ); } // call 0x145EFF090
	inline void _SET_DISABLE_PLAYER_WANTED_LEVEL( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC6E004E4798B2EC7, p0, p1 ); } // call 0x143E95710
	inline void _0xB6D3463D3684A7C8( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB6D3463D3684A7C8, p0, p1 ); } // call 0x143E956B0
	inline void _0xF7A9FC33FE08B0FA( int p0, bool p1 ) { call::InvokeVoid( 0xF7A9FC33FE08B0FA, p0, p1 ); } // call 0x143E95670
	inline void _0xC359E06DA2A87B62( int p0, int p1 ) { call::InvokeVoid( 0xC359E06DA2A87B62, p0, p1 ); } // call 0x143E955C0
	inline void _0xC2F0F59F0FE34DE2( int p0, bool p1 ) { call::InvokeVoid( 0xC2F0F59F0FE34DE2, p0, p1 ); } // call 0x143E95590
	inline void _0xFF6F18C5F9E9CDA0( int p0 ) { call::InvokeVoid( 0xFF6F18C5F9E9CDA0, p0 ); } // call 0x143E95560
	inline void _0x058300C864B3A9B4( int p0, float p1, bool p2 ) { call::InvokeVoid( 0x058300C864B3A9B4, p0, p1, p2 ); } // call 0x143E95500
	inline void _0x21BDB85D84375015( int p0, bool p1 ) { call::InvokeVoid( 0x21BDB85D84375015, p0, p1 ); } // call 0x143E954E0
	inline void _SET_CUSTOM_LAW_DISPATCH_RESPONSE( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x668D3D67FF63065D, p0, p1, p2 ); } // call 0x143E95450
	inline void _0xDE3A98CC00C0AD3D( int p0, bool p1 ) { call::InvokeVoid( 0xDE3A98CC00C0AD3D, p0, p1 ); } // call 0x143E953F0
	inline void _0xD92913E9176047D0( int p0, bool p1 ) { call::InvokeVoid( 0xD92913E9176047D0, p0, p1 ); } // call 0x143E953C0
	inline void _0xF1DA91BC5BD3E664( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xF1DA91BC5BD3E664, p0, p1, p2 ); } // call 0x143E95370
	inline void _0xD83248EA117A958C( int p0 ) { call::InvokeVoid( 0xD83248EA117A958C, p0 ); } // call 0x143E95330
	inline void SET_WANTED_LEVEL_DIFFICULTY( const Guid & p0, float p1 ) { call::InvokeVoid( 0x6A7ECA88BD1256CE, p0, p1 ); } // call 0x143E952E0
	inline void SET_PLAYER_WANTED_LEVEL( const Guid & p0, int p1 ) { call::InvokeVoid( 0x88C97E5E37D82C5F, p0, p1 ); } // call 0x143E952C0
	inline void _0xBD98CF676638B3A1( bool p0 ) { call::InvokeVoid( 0xBD98CF676638B3A1, p0 ); } // call 0x143E952A0
	inline void _SET_WEATHER_CYCLE_TYPE( int p0 ) { call::InvokeVoid( 0xF0906FD6CFF109C4, p0 ); } // call 0x143E95290
	inline void _SET_WEATHER_REGION_TYPE( int p0, int p1 ) { call::InvokeVoid( 0xA1AFF1EBFAAD1345, p0, p1 ); } // call 0x143E95280
	inline void _SET_WEATHER_SEQUENCE( int p0 ) { call::InvokeVoid( 0x297621194AA4E314, p0 ); } // call 0x143E95270
	inline void WATER_OVERRIDE_SET_STRENGTH( float p0 ) { call::InvokeVoid( 0x4D39395F74FBE457, p0 ); } // call 0x143E95260
	inline void _SET_WEATHER_TYPE_FROZEN( bool p0 ) { call::InvokeVoid( 0x247EEB5028B53208, p0 ); } // call 0x143E95250
	inline void SET_CURR_WEATHER_STATE( int p0, int p1, float p2, bool p3 ) { call::InvokeVoid( 0x5E2192A205C1C357, p0, p1, p2, p3 ); } // call 0x143E95200
	inline void _SET_WEATHER_TYPE_OVERTIME_PERSIST( int p0, float p1, float p2 ) { call::InvokeVoid( 0xB271E5BC174BBA1F, p0, p1, p2 ); } // call 0x143E951A0
	inline void _0x16D61BD21189FA24( int p0, bool p1 ) { call::InvokeVoid( 0x16D61BD21189FA24, p0, p1 ); } // call 0x1419075A0
	inline void _0x1739EA0648CE27FD( int p0, int p1 ) { call::InvokeVoid( 0x1739EA0648CE27FD, p0, p1 ); } // call 0x143E95060
	inline bool SHOULD_USE_METRIC_MEASUREMENTS() { return call::Invoke<int>( 0xFCB571B66B36854D ) != 0; } // call 0x142EDB690
	inline bool _0x6F76FDF36D014BBC( const Guid & p0, const Guid & p1, int p2, int p3 ) { return call::Invoke<int>( 0x6F76FDF36D014BBC, p0, p1, p2, p3 ) != 0; } // call 0x140ECC100
	inline bool _SHOULD_USE_24_HOUR_CLOCK() { return call::Invoke<int>( 0xCBA0BB22FE8830DF ) != 0; } // call 0x143E95050
	inline bool _SHOULD_USE_METRIC_MEASUREMENTS_2() { return call::Invoke<int>( 0x45ADEEF5A743238A ) != 0; } // call 0x143E95040
	inline bool _SHOULD_USE_METRIC_TEMPERATURE() { return call::Invoke<int>( 0x8A4554B000B550CD ) != 0; } // call 0x143E95030
	inline bool _SHOULD_USE_METRIC_WEIGHT() { return call::Invoke<int>( 0x1247A15D70DBEA80 ) != 0; } // call 0x143E95020
	inline void _0xBD005E57FD17BD69() { call::InvokeVoid( 0xBD005E57FD17BD69 ); } // call 0x143E95010
	inline bool _0xAF10CDDE830690ED( int p0 ) { return call::Invoke<int>( 0xAF10CDDE830690ED, p0 ) != 0; } // call 0x143E95000
	inline int _0x55BA386B4D608246() { return call::Invoke<int>( 0x55BA386B4D608246 ); } // call 0x143E94FF0
	inline void * _0x61AFCD525911DC6C( int p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0x61AFCD525911DC6C, p0, p1, p2, p3 ); } // call 0x145BD3150
	inline void _0x6E17E8E6D54EB2D2( void * p0 ) { call::InvokeVoid( 0x6E17E8E6D54EB2D2, p0 ); } // call 0x1417BB720
	inline void _0x25FB18B92A6F2FE1( int p0 ) { call::InvokeVoid( 0x25FB18B92A6F2FE1, p0 ); } // call 0x143E94FE0
	inline void _0x05F33D59170214EA( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0x05F33D59170214EA, p0, p1, p2 ); } // call 0x143E94F90
	inline void SUPPRESS_CRIME_THIS_FRAME( const Guid & p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x2A828C7687AE881B, p0, p1, p2, p3, p4 ); } // call 0x143E94F40
	inline void _ARE_ANY_LAW_PEDS_INVESTIGATING( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xD8FBD72A131C3CB4, p0, p1 ); } // call 0x143E94EE0
	inline void _0x7B8DBF7F6AEE79ED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7B8DBF7F6AEE79ED, p0, p1 ); } // call 0x143E94E80
	inline void _0x69669A8B7D0EE1ED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x69669A8B7D0EE1ED, p0, p1 ); } // call 0x143E94E20
	inline void _ENABLE_DISPATCH_LAW_2( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB59B3DEC8EFBB72B, p0, p1 ); } // call 0x143E94DC0
	inline void * _0x1DB1E7D1420C2FDB( void * p0 ) { return call::Invoke<void *>( 0x1DB1E7D1420C2FDB, p0 ); } // call 0x143E94D90
	inline void NETWORK_SET_SCRIPT_IS_SAFE_FOR_NETWORK_GAME() { call::InvokeVoid( 0x7A229EFFC2F1539C ); } // call 0x143E94D60
	inline void _0xB21EAEECFFE1B337( int p0, int p1 ) { call::InvokeVoid( 0xB21EAEECFFE1B337, p0, p1 ); } // call 0x143E94D50
	inline bool _0x3F78690E9BF05522( void * p0, int p1 ) { return call::Invoke<int>( 0x3F78690E9BF05522, p0, p1 ) != 0; } // call 0x143E94CD0
	inline bool _0xE7A071149A73631C( int p0, void * p1 ) { return call::Invoke<int>( 0xE7A071149A73631C, p0, p1 ) != 0; } // call 0x143E94BD0
	inline bool _0xA438C806B972B667( int p0, void * p1 ) { return call::Invoke<int>( 0xA438C806B972B667, p0, p1 ) != 0; } // call 0x143E94B90
	inline bool _0x69BA2F8A74D8585D( void * p0, void * p1 ) { return call::Invoke<int>( 0x69BA2F8A74D8585D, p0, p1 ) != 0; } // call 0x143E94A90
	inline bool _0xB1C514F4193141C0( int p0, void * p1 ) { return call::Invoke<int>( 0xB1C514F4193141C0, p0, p1 ) != 0; } // call 0x143E94A60
	inline Guid _0xB4050785364D865A( int p0, void * p1 ) { return call::Invoke<Guid>( 0xB4050785364D865A, p0, p1 ); } // call 0x143E94A10
	inline bool _0x5EFC49F088F38578( int p0, void * p1 ) { return call::Invoke<int>( 0x5EFC49F088F38578, p0, p1 ) != 0; } // call 0x143E949E0
	inline bool _0xE303B820846F6E53( int p0, void * p1 ) { return call::Invoke<int>( 0xE303B820846F6E53, p0, p1 ) != 0; } // call 0x143E947A0
	inline bool _0x3D6802361C5BBB26( int p0, void * p1 ) { return call::Invoke<int>( 0x3D6802361C5BBB26, p0, p1 ) != 0; } // call 0x143E94770
	inline bool _0x0CF51CD7FE7BFD8A( int p0, void * p1 ) { return call::Invoke<int>( 0x0CF51CD7FE7BFD8A, p0, p1 ) != 0; } // call 0x143E94740
	inline bool _0x8B0CFD21E25B51C4( void * p0, void * p1, void * p2, int p3, int p4, const Guid & p5, bool p6 ) { return call::Invoke<int>( 0x8B0CFD21E25B51C4, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x143E94670
	inline bool _0x8FA3EB75D0CF4B5B( void * p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x8FA3EB75D0CF4B5B, p0, p1, p2 ) != 0; } // call 0x141B81660
	inline bool _0x05A39E4AC2EB3F37( int p0, int p1 ) { return call::Invoke<int>( 0x05A39E4AC2EB3F37, p0, p1 ) != 0; } // call 0x143E94330
	inline bool _0x34F5EF7DD059B814( int p0 ) { return call::Invoke<int>( 0x34F5EF7DD059B814, p0 ) != 0; } // call 0x143E94320
	inline void _0x5DE8427DFFAFF878() { call::InvokeVoid( 0x5DE8427DFFAFF878 ); } // call 0x143E942E0
	inline void _0x282F8C103DA27291( int p0 ) { call::InvokeVoid( 0x282F8C103DA27291, p0 ); } // call 0x141AAC6F0
	inline void UNPIN_INTERIOR( int p0 ) { call::InvokeVoid( 0x7EB09FAAF802E5F4, p0 ); } // call 0x143E942A0
	inline bool _0xE06C2F161AC98A65( int p0, void * p1 ) { return call::Invoke<int>( 0xE06C2F161AC98A65, p0, p1 ) != 0; } // call 0x143E94260
	inline Guid _0x6C2584EC05513F56( int p0, void * p1 ) { return call::Invoke<Guid>( 0x6C2584EC05513F56, p0, p1 ); } // call 0x143E940C0
	inline Guid _0xB5AD4707FB5E74A2( int p0 ) { return call::Invoke<Guid>( 0xB5AD4707FB5E74A2, p0 ); } // call 0x1420A02D0
	inline void DEACTIVATE_INTERIOR_ENTITY_SET( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xF85AE000CC47E5D3, p0, p1, p2 ); } // call 0x143E94020
	inline int _0x0278580BE56C28AC( int p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0x0278580BE56C28AC, p0, p1, p2, p3 ); } // call 0x145B91C60
	inline int GET_CURRENT_LANGUAGE() { return call::Invoke<int>( 0x397CA033246E825A ); } // call 0x143E94010
	inline int GET_INTERIOR_FROM_COLLISION( const Guid & p0 ) { return call::Invoke<int>( 0xDE705969AFAB2E5A, p0 ); } // call 0x14196E550
	inline int GET_ROOM_KEY_FOR_GAME_VIEWPORT() { return call::Invoke<int>( 0xF2EDD71C5A9AE9B1 ); } // call 0x143E93FA0
	inline void _INVERSE_KINEMATICS_SET_DISABLED_FOR_PED( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x0449C28DF1540E7D, p0, p1, p2 ); } // call 0x143E93E80
	inline bool _INVERSE_KINEMATICS_IS_ACTIVE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xAF2338BA9F67EC6E, p0, p1 ) != 0; } // call 0x143E93DA0
	inline void _INVERSE_KINEMATICS_POINT_AT( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x13AFBB72F46085FE, p0, p1 ); } // call 0x143E93CE0
	inline void _INVERSE_KINEMATICS_REQUEST_LOOK_AT( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xCBD44B3A990614BB, p0, p1 ); } // call 0x143E93B50
	inline bool IS_COLLISION_MARKED_OUTSIDE( const Guid & p0 ) { return call::Invoke<int>( 0xAE81DA4D0D6EC694, p0 ) != 0; } // call 0x143E93B20
	inline bool IS_INTERIOR_ENTITY_SET_ACTIVE( int p0, int p1 ) { return call::Invoke<int>( 0xEDA0A7BDCD7EF35D, p0, p1 ) != 0; } // call 0x143E93AB0
	inline bool _0xAB6E5C88EE520CAC( int p0, int p1 ) { return call::Invoke<int>( 0xAB6E5C88EE520CAC, p0, p1 ) != 0; } // call 0x143E939D0
	inline bool _IS_INTERIOR_ENTITY_SET_VALID( int p0, int p1 ) { return call::Invoke<int>( 0x8EF037D92A900E8F, p0, p1 ) != 0; } // call 0x143E93940
	inline bool _0xF8878CED629208B4() { return call::Invoke<int>( 0xF8878CED629208B4 ) != 0; } // call 0x143E93930
	inline void _0x7A3440DE25F038B4( int p0, int p1 ) { call::InvokeVoid( 0x7A3440DE25F038B4, p0, p1 ); } // call 0x143E936D0
	inline void * _0x972F65B47FA3C102( void * p0, void * p1 ) { return call::Invoke<void *>( 0x972F65B47FA3C102, p0, p1 ); } // call 0x140976E30
	inline void * _0x62B782D3EC007F84( void * p0, int p1 ) { return call::Invoke<void *>( 0x62B782D3EC007F84, p0, p1 ); } // call 0x140D6A0D0
	inline void _0x6F5B59BCB9B49AD4( void * p0, void * p1, void * p2, float p3 ) { call::InvokeVoid( 0x6F5B59BCB9B49AD4, p0, p1, p2, p3 ); } // call 0x143ED6FF0
	inline void _0xD66CDDD3B29DCF00( int p0, int p1, float p2, const Guid & p3, int p4, int p5, int p6, int p7, int p8, int p9 ) { call::InvokeVoid( 0xD66CDDD3B29DCF00, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x1444882B0
	inline void _0xF4F8302A9720DDC6( int p0, const Guid & p1, bool p2, bool p3 ) { call::InvokeVoid( 0xF4F8302A9720DDC6, p0, p1, p2, p3 ); } // call 0x144488250
	inline void _0xE57D5A7C8314EA1C( int p0, const Guid & p1, bool p2, bool p3, bool p4 ) { call::InvokeVoid( 0xE57D5A7C8314EA1C, p0, p1, p2, p3, p4 ); } // call 0x144488100
	inline void REQUEST_ADDITIONAL_COLLISION_AT_COORD( const Guid & p0 ) { call::InvokeVoid( 0xAF2E76B07C5728E9, p0 ); } // call 0x14446BD00
	inline void _0xC1C7C0904B53C419( const Guid & p0, int p1, const Guid & p2, int p3 ) { call::InvokeVoid( 0xC1C7C0904B53C419, p0, p1, p2, p3 ); } // call 0x144487E60
	inline void CLEAR_FOCUS() { call::InvokeVoid( 0x1B6C104179335083 ); } // call 0x144487E50
	inline void _0x67680E44A9AF860E( int p0, const Guid & p1 ) { call::InvokeVoid( 0x67680E44A9AF860E, p0, p1 ); } // call 0x144487E40
	inline void _0x060375BA5678B755( int p0 ) { call::InvokeVoid( 0x060375BA5678B755, p0 ); } // call 0x144487E30
	inline void _0xD9EAEE483BF333D0( int p0 ) { call::InvokeVoid( 0xD9EAEE483BF333D0, p0 ); } // call 0x144487E20
	inline void SET_INTERIOR_ACTIVE() { call::InvokeVoid( 0x8CD770D90B402AE8 ); } // inline
	inline void _0xFD5D0406E0A81C8A( int p0, bool p1 ) { call::InvokeVoid( 0xFD5D0406E0A81C8A, p0, p1 ); } // call 0x144487DF0
	inline void _0x0FA73EDF06E56BE5( int p0, bool p1 ) { call::InvokeVoid( 0x0FA73EDF06E56BE5, p0, p1 ); } // call 0x1458A7B50
	inline void _0x96C6E47F52783B96( int p0, int p1 ) { call::InvokeVoid( 0x96C6E47F52783B96, p0, p1 ); } // call 0x144487D10
	inline void _0x307E2A711E175731( int p0, int p1 ) { call::InvokeVoid( 0x307E2A711E175731, p0, p1 ); } // call 0x141B0BF10
	inline int _ADD_SCENARIO_BLOCKING_VOLUME( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x1A24ECD6B3C636A5, p0, p1, p2 ); } // call 0x145B66760
	inline void _0x24F432657ED52B5A( void * p0, void * p1 ) { call::InvokeVoid( 0x24F432657ED52B5A, p0, p1 ); } // call 0x144487D00
	inline void _0xC2195EB4C8D8B319( int p0, void * p1 ) { call::InvokeVoid( 0xC2195EB4C8D8B319, p0, p1 ); } // call 0x144487CF0
	inline void _0x05E8F916B13E5B9F() { call::InvokeVoid( 0x05E8F916B13E5B9F ); } // call 0x144487CD0
	inline void _CLEAR_HALT_DESCENT() { call::InvokeVoid( 0xD0C1413D14AC9171 ); } // call 0x144487CB0
	inline void _0x92EB55352A36EB37() { call::InvokeVoid( 0x92EB55352A36EB37 ); } // call 0x144487C90
	inline void _0x4820097651A478B6() { call::InvokeVoid( 0x4820097651A478B6 ); } // call 0x144487C70
	inline void _CLEAR_HALT_OUTRO() { call::InvokeVoid( 0xD40E14D34DE9A5BE ); } // call 0x144487C50
	inline void _CLEAR_HALT_PAN() { call::InvokeVoid( 0x444D4E68C11F28C9 ); } // call 0x144487C30
	inline void _0xCDF4D1D82322E8B4() { call::InvokeVoid( 0xCDF4D1D82322E8B4 ); } // call 0x144487C10
	inline bool _0x36EB3900A8A0EB2F( void * p0, void * p1, const Guid & p2, int p3, bool p4 ) { return call::Invoke<int>( 0x36EB3900A8A0EB2F, p0, p1, p2, p3, p4 ) != 0; } // call 0x144487B80
	inline bool _0x96C24F740576EE02( int p0, const Guid & p1, bool p2, void * p3 ) { return call::Invoke<int>( 0x96C24F740576EE02, p0, p1, p2, p3 ) != 0; } // call 0x144487A90
	inline void _0x56BA69A9C1652B41() { call::InvokeVoid( 0x56BA69A9C1652B41 ); } // call 0x144487A70
	inline void _0x02D2C54BC7F55EA8() { call::InvokeVoid( 0x02D2C54BC7F55EA8 ); } // call 0x144487A60
	inline void CLEAR_HD_AREA() { call::InvokeVoid( 0xB1AD8D7227C4DDBC ); } // call 0x144487A50
	inline void _0xC49EC99CF953A24B( int p0 ) { call::InvokeVoid( 0xC49EC99CF953A24B, p0 ); } // call 0x144487A10
	inline void _0xBF7F799A6B0EEE29( int p0 ) { call::InvokeVoid( 0xBF7F799A6B0EEE29, p0 ); } // call 0x14154DEC0
	inline void _0x848A876352892F16( bool p0 ) { call::InvokeVoid( 0x848A876352892F16, p0 ); } // call 0x144487A00
	inline void _0x29CCF77C6C3D946A( void * p0 ) { call::InvokeVoid( 0x29CCF77C6C3D946A, p0 ); } // call 0x1444879F0
	inline int _0x4194D89441A3EFEF( void * p0 ) { return call::Invoke<int>( 0x4194D89441A3EFEF, p0 ); } // call 0x1415A8D30
	inline bool _0x50B18F26E9C848CF( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x50B18F26E9C848CF, p0, p1, p2, p3 ) != 0; } // call 0x140350170
	inline Guid CREATE_SCENARIO_POINT_HASH_ATTACHED_TO_ENTITY( const Guid & p0, const Guid & p1, int p2, const Guid & p3, float p4, void * p5, float p6, int p7 ) { return call::Invoke<Guid>( 0x658BF9B286B54EC8, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144487630
	inline Guid CREATE_SCENARIO_POINT_HASH( const Guid & p0, int p1, const Guid & p2, float p3, void * p4, float p5, int p6 ) { return call::Invoke<Guid>( 0xBE24A75E6B48BA31, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144487310
	inline void _DELETE_SCENARIO_POINT( void * p0 ) { call::InvokeVoid( 0xB0A5FD7C7E6B7201, p0 ); } // call 0x1444872C0
	inline void _0xF59D5BEF7D6BF7CB() { call::InvokeVoid( 0xF59D5BEF7D6BF7CB ); } // call 0x1444872B0
	inline void _0x523FF6AA89343261() { call::InvokeVoid( 0x523FF6AA89343261 ); } // call 0x1444872A0
	inline void _0x3DEF4CA9E27DFDD0() { call::InvokeVoid( 0x3DEF4CA9E27DFDD0 ); } // call 0x144487290
	inline bool _0x6A8C223DC7097FB8( int p0, int p1 ) { return call::Invoke<int>( 0x6A8C223DC7097FB8, p0, p1 ) != 0; } // call 0x144487200
	inline bool _DOES_SCENARIO_GROUP_EXIST_HASH( int p0 ) { return call::Invoke<int>( 0xC965D763891674AD, p0 ) != 0; } // call 0x1444871E0
	inline void _0x1AAE83F90616AE5E() { call::InvokeVoid( 0x1AAE83F90616AE5E ); } // call 0x1444871D0
	inline bool _0xC8F712EF944356CC( int p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0xC8F712EF944356CC, p0, p1, p2 ) != 0; } // call 0x144487140
	inline void _0x6674573ADCBC327A( bool p0 ) { call::InvokeVoid( 0x6674573ADCBC327A, p0 ); } // call 0x145F18000
	inline bool _0x257073C642C90323( int p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x257073C642C90323, p0, p1, p2 ) != 0; } // call 0x1444870B0
	inline void _0x90A63DCA0338789C() { call::InvokeVoid( 0x90A63DCA0338789C ); } // call 0x1444870A0
	inline void _ENABLE_SWITCH_PAUSE_BEFORE_DESCENT() { call::InvokeVoid( 0x634900612E798E5C ); } // call 0x144487080
	inline void _0x56AB15273612967B( int p0, int p1, int p2 ) { call::InvokeVoid( 0x56AB15273612967B, p0, p1, p2 ); } // call 0x144487070
	inline void _0xEC879BE0CF4540DF( int p0, int p1, int p2 ) { call::InvokeVoid( 0xEC879BE0CF4540DF, p0, p1, p2 ); } // call 0x144487060
	inline void _0xD718021CFCC036E7() { call::InvokeVoid( 0xD718021CFCC036E7 ); } // inline
	inline bool _0x3C43E9F6C5800962( void * p0 ) { return call::Invoke<int>( 0x3C43E9F6C5800962, p0 ) != 0; } // call 0x144486E30
	inline int _0x079672557DDCDDD8( void * p0 ) { return call::Invoke<int>( 0x079672557DDCDDD8, p0 ); } // call 0x141A2E900
	inline Guid FIND_SCENARIO_OF_TYPE_HASH( const Guid & p0, int p1, float p2, int p3, int p4 ) { return call::Invoke<Guid>( 0x068F2E6F0ACC2970, p0, p1, p2, p3, p4 ); } // call 0x144486D90
	inline void _0x654F5B4D56EE660C( int p0, void * p1, int p2, bool p3, void * p4, void * p5, bool p6 ) { call::InvokeVoid( 0x654F5B4D56EE660C, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444869E0
	inline void _0xD0C86B82471DEC2F( int p0, void * p1, int p2, bool p3, void * p4, void * p5, bool p6 ) { call::InvokeVoid( 0xD0C86B82471DEC2F, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144486620
	inline void GET_STREET_NAME_AT_COORD( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x4B3E1B3FD14BEF8D, p0, p1, p2 ); } // call 0x144486500
	inline void _0xEA14A239DDF47B1B( int p0, int p1 ) { call::InvokeVoid( 0xEA14A239DDF47B1B, p0, p1 ); } // call 0x1444864F0
	inline void _0x95A9533DC8877A64( int p0, int p1 ) { call::InvokeVoid( 0x95A9533DC8877A64, p0, p1 ); } // call 0x1444864E0
	inline void _0x84A07D673D6789C5( int p0, int p1, int p2 ) { call::InvokeVoid( 0x84A07D673D6789C5, p0, p1, p2 ); } // call 0x1444864D0
	inline bool _0xB735284B7A23BA3C( int p0, bool p1 ) { return call::Invoke<int>( 0xB735284B7A23BA3C, p0, p1 ) != 0; } // call 0x1444862C0
	inline void * _0xDD2D3F7F25C4288A() { return call::Invoke<void *>( 0xDD2D3F7F25C4288A ); } // call 0x1444860B0
	inline int _0x48F99BB6E9DD9D4D( void * p0 ) { return call::Invoke<int>( 0x48F99BB6E9DD9D4D, p0 ); } // call 0x144486070
	inline bool GET_CLOSEST_ROAD( const Guid & p0, void * p1, void * p2, void * p3, void * p4, void * p5, const Guid & p6 ) { return call::Invoke<int>( 0x5A8F016DECD0AD44, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x144485E80
	inline void * _0xB444D69D74E254E2( int p0 ) { return call::Invoke<void *>( 0xB444D69D74E254E2, p0 ); } // call 0x144485D00
	inline void * _0x7D0EAC92549AC8DD() { return call::Invoke<void *>( 0x7D0EAC92549AC8DD ); } // call 0x1420F36F0
	inline bool _0xF4F166391FF105CB() { return call::Invoke<int>( 0xF4F166391FF105CB ) != 0; } // call 0x1458E78B0
	inline bool _0x6803B06A9E424E19() { return call::Invoke<int>( 0x6803B06A9E424E19 ) != 0; } // call 0x1458E7880
	inline bool _0xD095E8D9E0EB8FBE() { return call::Invoke<int>( 0xD095E8D9E0EB8FBE ) != 0; } // call 0x1458E7850
	inline void * _0xE3FF9B99DC3C21A1( int p0 ) { return call::Invoke<void *>( 0xE3FF9B99DC3C21A1, p0 ); } // call 0x144484D20
	inline Guid _0x6220A49297974C21( int p0 ) { return call::Invoke<Guid>( 0x6220A49297974C21, p0 ); } // call 0x144484CE0
	inline Guid _0x38C1AF6813EE286F( int p0 ) { return call::Invoke<Guid>( 0x38C1AF6813EE286F, p0 ); } // call 0x144484CB0
	inline int _0x1460DCEE7DFF25A3( int p0 ) { return call::Invoke<int>( 0x1460DCEE7DFF25A3, p0 ); } // call 0x144484CA0
	inline void * _0x53C4A60D683DA651( int p0 ) { return call::Invoke<void *>( 0x53C4A60D683DA651, p0 ); } // call 0x144484AF0
	inline int _0x0DA33E45F301059F() { return call::Invoke<int>( 0x0DA33E45F301059F ); } // call 0x144484AE0
	inline bool GET_GPS_BLIP_ROUTE_FOUND() { return call::Invoke<int>( 0x41605FF979625534 ) != 0; } // call 0x144484A80
	inline int GET_GPS_BLIP_ROUTE_LENGTH() { return call::Invoke<int>( 0x0A37557A444BA3C3 ); } // call 0x144484A30
	inline int GET_HASH_OF_THIS_SCRIPT_NAME() { return call::Invoke<int>( 0xA3D9B69F43D36D80 ); } // call 0x1420F36C0
	inline int GET_IDEAL_PLAYER_SWITCH_TYPE( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xD301044DAD16B74D, p0, p1 ); } // call 0x144484A00
	inline int _0xCED1E23992A1AA21() { return call::Invoke<int>( 0xCED1E23992A1AA21 ); } // call 0x1444849F0
	inline int _0x9504A68AF6E55DAB( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x9504A68AF6E55DAB, p0, p1 ); } // call 0x1444849B0
	inline bool _0x59B3347D71B7FBF2( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x59B3347D71B7FBF2, p0, p1 ) != 0; } // call 0x144484970
	inline bool _0x0D3B02C0A1B2C9A8( int p0, void * p1 ) { return call::Invoke<int>( 0x0D3B02C0A1B2C9A8, p0, p1 ) != 0; } // call 0x144484920
	inline bool _0x89DBDF4C7826D5EE( int p0, bool p1 ) { return call::Invoke<int>( 0x89DBDF4C7826D5EE, p0, p1 ) != 0; } // call 0x144484880
	inline float _GET_MAIN_TIME_WARP() { return call::Invoke<float>( 0xA2BA141A894AAF2E ); } // call 0x1444847F0
	inline bool _0xE3E90628DBA65261( void * p0 ) { return call::Invoke<int>( 0xE3E90628DBA65261, p0 ) != 0; } // call 0x1444847E0
	inline int _GET_HASH_OF_THREAD( int p0 ) { return call::Invoke<int>( 0xCA4D7C2F8DB34762, p0 ); } // call 0x145E52510
	inline bool GET_NTH_CLOSEST_VEHICLE_NODE_FAVOUR_DIRECTION( const Guid & p0, const Vec3 & p1, int p2, void * p3, const Vec3 & p4, int p5 ) { return call::Invoke<int>( 0x9F9D0EB5D053DCA5, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x1444846B0
	inline int GET_NTH_CLOSEST_VEHICLE_NODE_ID_WITH_HEADING( const Guid & p0, int p1, void * p2, void * p3, int p4 ) { return call::Invoke<int>( 0x58088992BEEB1557, p0, p1, p2, p3, p4 ); } // call 0x141810130
	inline bool _0xAEC2F0891F05374F( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0xAEC2F0891F05374F, p0, p1, p2 ) != 0; } // call 0x144484410
	inline bool _0x8CAFBB99DFF17B5F( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x8CAFBB99DFF17B5F, p0, p1, p2 ) != 0; } // call 0x144484130
	inline Guid _GET_PED_REGISTER_PROP( const Guid & p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x743FFF14B2F2D1C2, p0, p1, p2 ); } // call 0x144484040
	inline Guid _GET_PED_USING_SCENARIO_POINT( void * p0 ) { return call::Invoke<Guid>( 0xAC964F1DA459A66A, p0 ); } // call 0x144483F50
	inline void * _0xB2D3D1F420EDAE03( int p0 ) { return call::Invoke<void *>( 0xB2D3D1F420EDAE03, p0 ); } // call 0x144483DA0
	inline void * _0x8F82310ED7195F38() { return call::Invoke<void *>( 0x8F82310ED7195F38 ); } // call 0x144483B70
	inline int GET_PLAYER_SHORT_SWITCH_STATE() { return call::Invoke<int>( 0x619D2A7C39F89B95 ); } // call 0x144483B60
	inline int GET_PLAYER_SWITCH_STATE() { return call::Invoke<int>( 0xF138ABC713B17A4C ); } // call 0x144483B50
	inline int GET_PLAYER_SWITCH_TYPE() { return call::Invoke<int>( 0x749C90C786F9A031 ); } // call 0x144483B40
	inline void * _0x70B3F63F7CD86634( const Guid & p0 ) { return call::Invoke<void *>( 0x70B3F63F7CD86634, p0 ); } // call 0x1458BDD90
	inline Guid _0x7B50C4B17652077A( void * p0, void * p1, void * p2 ) { return call::Invoke<Guid>( 0x7B50C4B17652077A, p0, p1, p2 ); } // call 0x145BBD3C0
	inline void _0x34F86AE695B4F660( int p0, void * p1 ) { call::InvokeVoid( 0x34F86AE695B4F660, p0, p1 ); } // call 0x1444837B0
	inline bool GET_RANDOM_VEHICLE_NODE( const Guid & p0, float p1, void * p2, bool p3, void * p4, void * p5, void * p6 ) { return call::Invoke<int>( 0xBF48C5826C1F247B, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x141B6F7A0
	inline bool _0xA0F855F83DB2884B( const Guid & p0, float p1, void * p2, bool p3, void * p4, void * p5, void * p6 ) { return call::Invoke<int>( 0xA0F855F83DB2884B, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x1420F3660
	inline Guid _0x5113626BDE76A7FC( int p0 ) { return call::Invoke<Guid>( 0x5113626BDE76A7FC, p0 ); } // call 0x144483770
	inline Guid _0x7054A6E64AD67658( int p0 ) { return call::Invoke<Guid>( 0x7054A6E64AD67658, p0 ); } // call 0x144483730
	inline void * _0x0AA0D35B0AD89469() { return call::Invoke<void *>( 0x0AA0D35B0AD89469 ); } // call 0x1420F35B0
	inline Guid _0xD87F2B4C6BC8E907( int p0 ) { return call::Invoke<Guid>( 0xD87F2B4C6BC8E907, p0 ); } // call 0x1444836F0
	inline float _0x59394921903842F9( int p0, bool p1 ) { return call::Invoke<float>( 0x59394921903842F9, p0, p1 ); } // call 0x144483670
	inline bool _0xC4E5FA0D5FF2E6A0( int p0, void * p1 ) { return call::Invoke<int>( 0xC4E5FA0D5FF2E6A0, p0, p1 ) != 0; } // call 0x141899D90
	inline int _0x4BB3B03E90B90753( int p0 ) { return call::Invoke<int>( 0x4BB3B03E90B90753, p0 ); } // call 0x1413B7660
	inline int _0xAFE15833077E8610( void * p0 ) { return call::Invoke<int>( 0xAFE15833077E8610, p0 ); } // call 0x1420F3520
	inline bool _0x19D25903B1E4B747( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x19D25903B1E4B747, p0, p1 ) != 0; } // call 0x1420F3480
	inline int _0x100615D94FDC6AED( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x100615D94FDC6AED, p0, p1 ); } // call 0x140350170
	inline int _0xDA0E3E5D29E9B856( void * p0 ) { return call::Invoke<int>( 0xDA0E3E5D29E9B856, p0 ); } // call 0x1420F3440
	inline bool _0xCEB14B6206CCE4C5( const Guid & p0 ) { return call::Invoke<int>( 0xCEB14B6206CCE4C5, p0 ) != 0; } // call 0x1444834A0
	inline float _GET_SCENARIO_POINT_HEADING( void * p0, void * p1, bool p2 ) { return call::Invoke<float>( 0xB4557A3C46C158E7, p0, p1, p2 ); } // call 0x1420F33F0
	inline Guid _GET_SCENARIO_POINT_ENTITY( void * p0 ) { return call::Invoke<Guid>( 0x1682C3978B98E9A1, p0 ); } // call 0x145E524B0
	inline Guid _GET_SCENARIO_POINT_PED_IS_USING( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x90ADCA6520866CCA, p0, p1 ); } // call 0x145E52450
	inline float _0x4A471F8B5A8B1353( void * p0 ) { return call::Invoke<float>( 0x4A471F8B5A8B1353, p0 ); } // call 0x144483460
	inline int GET_SCENARIO_POINTS_IN_AREA( const Guid & p0, float p1, void * p2 ) { return call::Invoke<int>( 0x1421E34ACBA13C48, p0, p1, p2 ); } // call 0x1444832D0
	inline int _GET_SCENARIO_POINT_TYPE_PED_IS_USING( const Guid & p0 ) { return call::Invoke<int>( 0xAA78625DD2FA8E44, p0 ); } // call 0x144483250
	inline int _GET_SCENARIO_POINT_TYPE( void * p0 ) { return call::Invoke<int>( 0x5197855056DBAF4A, p0 ); } // call 0x145B55100
	inline Guid _0x6FBAC3921B05138F( int p0 ) { return call::Invoke<Guid>( 0x6FBAC3921B05138F, p0 ); } // call 0x1420F3370
	inline int GET_SHAPE_TEST_RESULT_INCLUDING_MATERIAL( int p0, void * p1, void * p2, void * p3, const Guid & p4 ) { return call::Invoke<int>( 0xCB8BC0376085ADD5, p0, p1, p2, p3, p4 ); } // call 0x144483120
	inline int GET_SHAPE_TEST_RESULT( int p0, void * p1, void * p2, void * p3, void * p4, bool p5 ) { return call::Invoke<int>( 0xAEF704E212175383, p0, p1, p2, p3, p4, p5 ); } // call 0x141ABA1A0
	inline bool _0x2AF962D0FF6A627F() { return call::Invoke<int>( 0x2AF962D0FF6A627F ) != 0; } // call 0x1444830F0
	inline void _GET_SPAWN_DATA_FOR_ROAD_NODE( int p0, const Guid & p1, void * p2, void * p3 ) { call::InvokeVoid( 0xA4747B395C86E46E, p0, p1, p2, p3 ); } // call 0x144483090
	inline void * _0x78C1E91A6EC215A7( int p0 ) { return call::Invoke<void *>( 0x78C1E91A6EC215A7, p0 ); } // call 0x144483080
	inline bool GET_VEHICLE_NODE_IS_GPS_ALLOWED( int p0 ) { return call::Invoke<int>( 0xB3A68B1C60FDF6F6, p0 ) != 0; } // call 0x144483000
	inline int GET_VEHICLE_NODE_IS_SWITCHED_OFF() { return call::Invoke<int>( 0x2083D368D7ACC242 ); } // inline, always 0
	inline void GET_VEHICLE_NODE_POSITION( int p0, void * p1 ) { call::InvokeVoid( 0xDB211E0471728D00, p0, p1 ); } // call 0x1420F3330
	inline bool GET_VEHICLE_NODE_PROPERTIES( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x578EFCBCA05A775E, p0, p1, p2 ) != 0; } // call 0x144482EC0
	inline bool _0xFBB64A2F78B3A94C( int p0, void * p1 ) { return call::Invoke<int>( 0xFBB64A2F78B3A94C, p0, p1 ) != 0; } // call 0x141490FA0
	inline bool _0x0D47F8294BEF4CB2( void * p0 ) { return call::Invoke<int>( 0x0D47F8294BEF4CB2, p0 ) != 0; } // call 0x144482EB0
	inline void _0xE387A5FDBE0D5C96( int p0, int p1 ) { call::InvokeVoid( 0xE387A5FDBE0D5C96, p0, p1 ); } // call 0x144482EA0
	inline bool _HAS_SCENARIO_TYPE_LOADED( int p0 ) { return call::Invoke<int>( 0xD1BF6B5B6BD836B2, p0 ) != 0; } // call 0x144482E40
	inline bool IPL_GROUP_SWAP_IS_ACTIVE() { return call::Invoke<int>( 0x0F62045B14D3B3B1 ) != 0; } // call 0x144482E30
	inline bool _0xCAF5A18E7A234107() { return call::Invoke<int>( 0xCAF5A18E7A234107 ) != 0; } // call 0x144482E20
	inline bool _0x525936EE924FE9ED( int p0, void * p1 ) { return call::Invoke<int>( 0x525936EE924FE9ED, p0, p1 ) != 0; } // call 0x144482E00
	inline bool _0x16B21D1D1304863F( void * p0 ) { return call::Invoke<int>( 0x16B21D1D1304863F, p0 ) != 0; } // call 0x144482DF0
	inline bool _0xCB82C893E35BE5B0( void * p0 ) { return call::Invoke<int>( 0xCB82C893E35BE5B0, p0 ) != 0; } // call 0x144482DE0
	inline bool IS_MODEL_VALID( void * p0 ) { return call::Invoke<int>( 0xF848F103C6D37271, p0 ) != 0; } // call 0x14166AE10
	inline bool IS_LOAD_SCENE_ACTIVE() { return call::Invoke<int>( 0x3888A0D530BA20AF ) != 0; } // call 0x1421DE620
	inline bool IS_LOAD_SCENE_LOADED() { return call::Invoke<int>( 0xA3F8F868F6F608E4 ) != 0; } // call 0x1456A2B50
	inline bool IS_PED_ACTIVE_IN_SCENARIO( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x7D37D33C55ECA06B, p0, p1 ) != 0; } // call 0x1420F32E0
	inline bool IS_PED_EXITING_SCENARIO( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xFF376882F3C34D19, p0, p1 ) != 0; } // call 0x1420F3280
	inline bool _PED_IS_IN_SCENARIO_BASE( const Guid & p0 ) { return call::Invoke<int>( 0x7648196AFD1444C6, p0 ) != 0; } // call 0x144482D60
	inline bool IS_PED_USING_ANY_SCENARIO( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x7F07AEBCA854B5CF, p0, p1 ) != 0; } // call 0x1420F3240
	inline bool IS_PED_USING_SCENARIO_HASH( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA837DD93CB2953EE, p0, p1 ) != 0; } // call 0x144482C90
	inline bool IS_PED_USING_THIS_SCENARIO( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x4994306163ABFBE4, p0, p1 ) != 0; } // call 0x144482C30
	inline bool _0x46FD9602CCD0A14E() { return call::Invoke<int>( 0x46FD9602CCD0A14E ) != 0; } // call 0x140229100
	inline bool IS_PLAYER_SWITCH_IN_PROGRESS() { return call::Invoke<int>( 0xAD6886E212DF34E0 ) != 0; } // call 0x1420F3230
	inline bool _0xEF7CC25AAD09B971( void * p0, int p1 ) { return call::Invoke<int>( 0xEF7CC25AAD09B971, p0, p1 ) != 0; } // call 0x144482C20
	inline bool _0xFB33AC25CE400982( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xFB33AC25CE400982, p0, p1 ) != 0; } // call 0x144482C00
	inline bool _0xC64DAA4BCC4151FA( int p0 ) { return call::Invoke<int>( 0xC64DAA4BCC4151FA, p0 ) != 0; } // call 0x141549D70
	inline bool _0x3F58ACB10483A19D( const Guid & p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<int>( 0x3F58ACB10483A19D, p0, p1, p2 ) != 0; } // call 0x144482AB0
	inline bool _0xF5B05E48C919637E() { return call::Invoke<int>( 0xF5B05E48C919637E ) != 0; } // call 0x141580E80
	inline bool _0x96D7EF6B315A0371( int p0 ) { return call::Invoke<int>( 0x96D7EF6B315A0371, p0 ) != 0; } // call 0x144482A70
	inline bool _IS_SCENARIO_BLOCKING_AREA_VALID( int p0 ) { return call::Invoke<int>( 0x144626C96E5A0634, p0 ) != 0; } // call 0x1417883C0
	inline bool _0xCAE602E79CABC8C5( void * p0, void * p1, int p2 ) { return call::Invoke<int>( 0xCAE602E79CABC8C5, p0, p1, p2 ) != 0; } // call 0x144482A10
	inline bool _0x33332A5EA41F82F3( void * p0, void * p1, bool p2 ) { return call::Invoke<int>( 0x33332A5EA41F82F3, p0, p1, p2 ) != 0; } // call 0x1444826E0
	inline bool _IS_SCENARIO_POINT_ACTIVE( void * p0 ) { return call::Invoke<int>( 0xA9FF9AF6F33C92BE, p0 ) != 0; } // call 0x1420F31F0
	inline bool _IS_SCENARIO_POINT_FLAG_SET( void * p0, void * p1, int p2 ) { return call::Invoke<int>( 0xD047F9AF7A963C72, p0, p1, p2 ) != 0; } // call 0x1444826A0
	inline bool _0x189AD3A2FDAB671C() { return call::Invoke<int>( 0x189AD3A2FDAB671C ) != 0; } // call 0x144482690
	inline bool _0x9BBE0965B5E99A20() { return call::Invoke<int>( 0x9BBE0965B5E99A20 ) != 0; } // call 0x144482660
	inline bool IS_SWITCH_READY_FOR_DESCENT() { return call::Invoke<int>( 0x7E8A1661E70C1641 ) != 0; } // call 0x144482640
	inline bool _0xA927CEBDEDC50CFB() { return call::Invoke<int>( 0xA927CEBDEDC50CFB ) != 0; } // call 0x144482610
	inline bool _0x2DDE16B244EC816F() { return call::Invoke<int>( 0x2DDE16B244EC816F ) != 0; } // call 0x1444825E0
	inline bool IS_MODEL_A_PED( void * p0 ) { return call::Invoke<int>( 0x292E82253C0F6216, p0 ) != 0; } // call 0x1420F31C0
	inline bool IS_MODEL_A_VEHICLE( void * p0 ) { return call::Invoke<int>( 0xD21824F5CAB09D98, p0 ) != 0; } // call 0x145E523C0
	inline bool _IS_MODEL_AN_OBJECT( void * p0 ) { return call::Invoke<int>( 0xF3059961D8B11E46, p0 ) != 0; } // call 0x144482590
	inline bool IS_THREAD_EXIT_REQUESTED() { return call::Invoke<int>( 0x1CF8044161B109EA ) != 0; } // call 0x144F61E50
	inline bool IS_VEHICLE_NODE_ID_VALID( int p0 ) { return call::Invoke<int>( 0x0B0F4C34A7D65FD5, p0 ) != 0; } // call 0x1402FAD60
	inline void * _0x87B39BF60F47B847( void * p0, void * p1 ) { return call::Invoke<void *>( 0x87B39BF60F47B847, p0, p1 ); } // call 0x145C72F10
	inline void * _0x739CE144D3B98AE5( void * p0 ) { return call::Invoke<void *>( 0x739CE144D3B98AE5, p0 ); } // call 0x141C3A1C0
	inline void SET_MODEL_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0xD742B065B5269106, p0 ); } // call 0x144482280
	inline bool NEW_LOAD_SCENE_START( const Guid & p0, const Guid & p1, float p2, int p3 ) { return call::Invoke<int>( 0x1C49648FC78528B6, p0, p1, p2, p3 ) != 0; } // call 0x145BA9640
	inline bool NEW_LOAD_SCENE_START_SPHERE( const Guid & p0, float p1, int p2 ) { return call::Invoke<int>( 0x40D0E830AEC0755A, p0, p1, p2 ) != 0; } // call 0x144482200
	inline void NEW_LOAD_SCENE_STOP() { call::InvokeVoid( 0x63C1863CA574FEE6 ); } // call 0x1444821E0
	inline void _0x0027EED4D15D9B32() { call::InvokeVoid( 0x0027EED4D15D9B32 ); } // call 0x1444821C0
	inline void SET_NO_LOADING_SCREEN( bool p0 ) { call::InvokeVoid( 0x55FC706AA347CEA9, p0 ); } // call 0x1444821B0
	inline void _0x5778DF968A72F823() { call::InvokeVoid( 0x5778DF968A72F823 ); } // call 0x144482180
	inline void _0x712B37120B6C799B( float p0, float p1 ) { call::InvokeVoid( 0x712B37120B6C799B, p0, p1 ); } // call 0x144482120
	inline void OVERRIDE_LODSCALE_THIS_FRAME( float p0 ) { call::InvokeVoid( 0x903D65451CCA559A, p0 ); } // call 0x144482110
	inline void _0xAE5F26A1F7F1B0E8( float p0, float p1 ) { call::InvokeVoid( 0xAE5F26A1F7F1B0E8, p0, p1 ); } // call 0x1444820B0
	inline void _0x76FBA45596FE5776() { call::InvokeVoid( 0x76FBA45596FE5776 ); } // call 0x1444820A0
	inline bool PED_HAS_USE_SCENARIO_TASK( const Guid & p0 ) { return call::Invoke<int>( 0x37863328D6A1C331, p0 ) != 0; } // call 0x1420F3180
	inline void _0xF9E86A6458EF1A4B( const Guid & p0 ) { call::InvokeVoid( 0xF9E86A6458EF1A4B, p0 ); } // call 0x144482070
	inline void _0xB2880CF59A968B44( void * p0 ) { call::InvokeVoid( 0xB2880CF59A968B44, p0 ); } // call 0x144481F90
	inline void _0xBAEC6F3F2E276FB6( int p0, void * p1 ) { call::InvokeVoid( 0xBAEC6F3F2E276FB6, p0, p1 ); } // call 0x144481F70
	inline void _0x0E65466DBDACA6B2( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0x0E65466DBDACA6B2, p0, p1, p2 ); } // call 0x1416F5CF0
	inline void _0x8C39ACC2F779164D( int p0 ) { call::InvokeVoid( 0x8C39ACC2F779164D, p0 ); } // call 0x144481F50
	inline void _0xBA589ECC2CCB87A6( int p0 ) { call::InvokeVoid( 0xBA589ECC2CCB87A6, p0 ); } // call 0x145E52260
	inline void _0xA60E381EC1A27E66( void * p0, void * p1 ) { call::InvokeVoid( 0xA60E381EC1A27E66, p0, p1 ); } // call 0x144481E80
	inline void _0xE42A08FE3A4C3E6A( void * p0 ) { call::InvokeVoid( 0xE42A08FE3A4C3E6A, p0 ); } // call 0x144481DC0
	inline bool _REMOVE_SCENARIO_ASSET( int p0 ) { return call::Invoke<int>( 0x35A5067AB1222616, p0 ) != 0; } // call 0x144481D90
	inline void _0xC82C0A5EEAC6E363( int p0 ) { call::InvokeVoid( 0xC82C0A5EEAC6E363, p0 ); } // call 0x144481CB0
	inline void REMOVE_SCENARIO_BLOCKING_AREA( int p0 ) { call::InvokeVoid( 0x391D6299CE2E948B, p0 ); } // call 0x1459D3FA0
	inline void REMOVE_SCENARIO_BLOCKING_AREAS() { call::InvokeVoid( 0x756D65B62C8BFE28 ); } // call 0x144481C80
	inline void _0x25568505BB137518( int p0 ) { call::InvokeVoid( 0x25568505BB137518, p0 ); } // call 0x144481C70
	inline bool _0x84760FFBBA83E5AF() { return call::Invoke<int>( 0x84760FFBBA83E5AF ) != 0; } // call 0x144481C60
	inline void * _0x8D3BF9249A7145EE( void * p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x8D3BF9249A7145EE, p0, p1, p2 ); } // call 0x144481A50
	inline void REQUEST_MODEL( void * p0 ) { call::InvokeVoid( 0x9DB903CF05D701C5, p0 ); } // call 0x1419477F0
	inline void * _0x7C6958A17E7DE0FA( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x7C6958A17E7DE0FA, p0, p1, p2 ); } // call 0x1444818E0
	inline int _0x1E5C6769E414BD3C( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x1E5C6769E414BD3C, p0, p1, p2, p3 ); } // call 0x144481840
	inline bool _0xC558FB942845F764() { return call::Invoke<int>( 0xC558FB942845F764 ) != 0; } // call 0x1444817F0
	inline void _0x27E79D1ED3E8D4CB( int p0, int p1, int p2, bool p3, bool p4 ) { call::InvokeVoid( 0x27E79D1ED3E8D4CB, p0, p1, p2, p3, p4 ); } // call 0x1444817A0
	inline void * _0xC1D326E309B1F532( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0xC1D326E309B1F532, p0, p1, p2 ); } // call 0x144481650
	inline void _REQUEST_THREAD_EXIT( int p0 ) { call::InvokeVoid( 0xA8529B93821B9BCE, p0 ); } // call 0x1444815E0
	inline bool _0x24275406D0F56DF7( int p0 ) { return call::Invoke<int>( 0x24275406D0F56DF7, p0 ) != 0; } // call 0x1444815D0
	inline void _0x6BD9D020BE9E9B7C( const Guid & p0, float p1 ) { call::InvokeVoid( 0x6BD9D020BE9E9B7C, p0, p1 ); } // call 0x1444814A0
	inline void _0x2E7A623E6370BD5A( int p0 ) { call::InvokeVoid( 0x2E7A623E6370BD5A, p0 ); } // call 0x144481440
	inline void _0xC29F49177ABF643A( int p0, int p1 ) { call::InvokeVoid( 0xC29F49177ABF643A, p0, p1 ); } // call 0x144481410
	inline void _0x9A32FF9998EAE7BC( int p0, int p1, int p2, int p3, int p4, bool p5 ) { call::InvokeVoid( 0x9A32FF9998EAE7BC, p0, p1, p2, p3, p4, p5 ); } // call 0x1444810E0
	inline bool _0xF5DC24FD0C884394( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xF5DC24FD0C884394, p0, p1, p2 ) != 0; } // call 0x144480F40
	inline Guid _0x22EEEF23623D1351( const Guid & p0, void * p1 ) { return call::Invoke<Guid>( 0x22EEEF23623D1351, p0, p1 ); } // call 0x144480E10
	inline Guid _0x30732038B243CD3B( void * p0 ) { return call::Invoke<Guid>( 0x30732038B243CD3B, p0 ); } // call 0x1444801F0
	inline void _0xCF5F787E2ABF6876( void * p0 ) { call::InvokeVoid( 0xCF5F787E2ABF6876, p0 ); } // call 0x1444801B0
	inline void _0x450A1E803F60E50E( int p0 ) { call::InvokeVoid( 0x450A1E803F60E50E, p0 ); } // call 0x144480190
	inline void _0xF656890D1D777DA0( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF656890D1D777DA0, p0, p1, p2 ); } // call 0x144480150
	inline void _0x1B6671E00CA94D27( int p0, bool p1 ) { call::InvokeVoid( 0x1B6671E00CA94D27, p0, p1 ); } // call 0x144480120
	inline Guid _0xF0458EDECC7DE566( const Guid & p0, int p1, int p2 ) { return call::Invoke<Guid>( 0xF0458EDECC7DE566, p0, p1, p2 ); } // call 0x1444800E0
	inline bool _0x772D41C89A888352( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x772D41C89A888352, p0, p1, p2 ) != 0; } // call 0x144480040
	inline Guid _0xE17F9516415B48A3( int p0, int p1 ) { return call::Invoke<Guid>( 0xE17F9516415B48A3, p0, p1 ); } // call 0x14447FFC0
	inline bool _0xDD43AF1BE485C025( int p0, void * p1 ) { return call::Invoke<int>( 0xDD43AF1BE485C025, p0, p1 ) != 0; } // call 0x14447FC10
	inline bool _0x735F65F2E91F7748( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x735F65F2E91F7748, p0, p1 ) != 0; } // call 0x14447FBA0
	inline bool _0x54AFC416209EDBEC( const Guid & p0 ) { return call::Invoke<int>( 0x54AFC416209EDBEC, p0 ) != 0; } // call 0x14447FB70
	inline void _0xDC34AEAED0861330( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xDC34AEAED0861330, p0, p1 ); } // call 0x14447FB00
	inline void _0x32B070CDF4841B3F() { call::InvokeVoid( 0x32B070CDF4841B3F ); } // call 0x14447FA80
	inline void _0x1DB5772CAD83C547( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x1DB5772CAD83C547, p0, p1 ); } // call 0x14447FA00
	inline void _0x32616B30FE2E8248( const Guid & p0, int p1 ) { call::InvokeVoid( 0x32616B30FE2E8248, p0, p1 ); } // call 0x14447F8F0
	inline void _0xB333AB9E28861EC7( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB333AB9E28861EC7, p0, p1 ); } // call 0x14447F8B0
	inline void _0x1201450B0E4B25BA( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x1201450B0E4B25BA, p0, p1, p2 ); } // call 0x14447F650
	inline Guid _0x96B4308CDB2AFE46() { return call::Invoke<Guid>( 0x96B4308CDB2AFE46 ); } // call 0x14447F600
	inline void * _0xB776F68AB1521E6B( int p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0xB776F68AB1521E6B, p0, p1, p2, p3 ); } // call 0x14447F0E0
	inline bool _0x81AEDAEBE1CCA948( int p0 ) { return call::Invoke<int>( 0x81AEDAEBE1CCA948, p0 ) != 0; } // call 0x145944C10
	inline bool _0x3CFB9100DA269303() { return call::Invoke<int>( 0x3CFB9100DA269303 ) != 0; } // call 0x14447F5E0
	inline bool _0x91C7DC428878E14F() { return call::Invoke<int>( 0x91C7DC428878E14F ) != 0; } // call 0x14447F5D0
	inline bool _0x32F9620FEFF5CD24( void * p0, void * p1 ) { return call::Invoke<int>( 0x32F9620FEFF5CD24, p0, p1 ) != 0; } // call 0x14447F570
	inline void * _0x6616897E9C93C20C( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x6616897E9C93C20C, p0, p1, p2 ); } // call 0x14447F090
	inline Vec3 _GET_SCENARIO_POINT_COORDS( void * p0, void * p1, bool p2 ) { return call::Invoke<Vec3>( 0xDE9F8FD657BAD22C, p0, p1, p2 ); } // call 0x1420F3110
	inline bool DOES_SCENARIO_POINT_EXIST( void * p0 ) { return call::Invoke<int>( 0x69186B2E7BEB8A53, p0 ) != 0; } // call 0x14074A2D0
	inline int SCRIPT_THREAD_ITERATOR_GET_NEXT_THREAD_ID() { return call::Invoke<int>( 0x817C8283C31C04E9 ); } // call 0x145A286E0
	inline void SCRIPT_THREAD_ITERATOR_RESET() { call::InvokeVoid( 0x232797B2C6C7D147 ); } // call 0x1458856B0
	inline void _0x41E264A6206A2CCB( bool p0 ) { call::InvokeVoid( 0x41E264A6206A2CCB, p0 ); } // call 0x14585DF70
	inline void _0x68679A54F36E038F( int p0, int p1, int p2 ) { call::InvokeVoid( 0x68679A54F36E038F, p0, p1, p2 ); } // call 0x14447F080
	inline void _0x576D3C5F2CD8CAE0( bool p0 ) { call::InvokeVoid( 0x576D3C5F2CD8CAE0, p0 ); } // call 0x145E51CD0
	inline void _0xC23D59A3EE379366( bool p0 ) { call::InvokeVoid( 0xC23D59A3EE379366, p0 ); } // call 0x145E51CC0
	inline void _0xA53751F6BC7AAB90( bool p0 ) { call::InvokeVoid( 0xA53751F6BC7AAB90, p0 ); } // call 0x145E51CB0
	inline void _0x2F4A88ADBC88B9E7( int p0, void * p1 ) { call::InvokeVoid( 0x2F4A88ADBC88B9E7, p0, p1 ); } // call 0x14447F060
	inline void _0x56AAA4BB12ED791B( int p0, int p1 ) { call::InvokeVoid( 0x56AAA4BB12ED791B, p0, p1 ); } // call 0x14447F050
	inline void SET_HD_AREA( const Guid & p0, float p1 ) { call::InvokeVoid( 0x05CA34B247746FA5, p0, p1 ); } // call 0x14447F030
	inline void _0x58A5FA329C21404B( const Guid & p0, float p1 ) { call::InvokeVoid( 0x58A5FA329C21404B, p0, p1 ); } // call 0x14447EFC0
	inline bool SET_PED_SHOULD_PLAY_COMBAT_SCENARIO_EXIT( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x81C4E1157FDF6D4F, p0, p1, p2 ) != 0; } // call 0x14447EF50
	inline bool SET_PED_SHOULD_PLAY_DIRECTED_NORMAL_SCENARIO_EXIT( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x1F7B846F1396CA14, p0, p1 ) != 0; } // call 0x14447EEF0
	inline bool SET_PED_SHOULD_PLAY_FLEE_SCENARIO_EXIT( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x13CCE58F11127050, p0, p1, p2 ) != 0; } // call 0x14447EE80
	inline void SET_PED_SHOULD_PLAY_IMMEDIATE_SCENARIO_EXIT( const Guid & p0 ) { call::InvokeVoid( 0xADDBC5CF0E3FC5AC, p0 ); } // call 0x14447EE60
	inline void SET_PED_SHOULD_PLAY_NORMAL_SCENARIO_EXIT( const Guid & p0 ) { call::InvokeVoid( 0xB0D524675C56D663, p0 ); } // call 0x14447EE40
	inline bool SET_PED_SHOULD_PLAY_QUICK_SCENARIO_EXIT( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x6D68EE83B9C7FCBD, p0, p1, p2 ) != 0; } // call 0x14447EDD0
	inline bool SET_PED_SHOULD_PLAY_EMOTIONAL_SCENARIO_EXIT( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0xFE2D22B89D0252A1, p0, p1, p2 ) != 0; } // call 0x14447ED60
	inline void SET_PLAYER_SHORT_SWITCH_STYLE( int p0 ) { call::InvokeVoid( 0x9F92467B100B1FDC, p0 ); } // call 0x14447ED50
	inline void SET_PLAYER_SWITCH_ESTABLISHING_SHOT( int p0 ) { call::InvokeVoid( 0x072D43FA5D8F67C2, p0 ); } // call 0x14447ED20
	inline void SET_PLAYER_SWITCH_OUTRO( const Guid & p0, const Guid & p1, float p2, float p3, int p4 ) { call::InvokeVoid( 0xC13AA2AD9E8B21B2, p0, p1, p2, p3, p4 ); } // call 0x14447EC80
	inline void _SET_SCENARIO_GROUP_ENABLED_HASH( int p0, bool p1 ) { call::InvokeVoid( 0x9154773266DA1224, p0, p1 ); } // call 0x145ABE8F0
	inline void _0x553C103F196025BF( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0x553C103F196025BF, p0, p1, p2 ); } // call 0x14447EC40
	inline void _SET_SCENARIO_POINT_ACTIVE( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0xFB06C111111B7D6C, p0, p1, p2 ); } // call 0x145E51C50
	inline void _0x43E850F1523BAFEF( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0x43E850F1523BAFEF, p0, p1, p2 ); } // call 0x14447EC00
	inline void _0x9AC9E12458B86049( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0x9AC9E12458B86049, p0, p1, p2 ); } // call 0x14447EBA0
	inline void _0xA8D808BA0CA20D9C( void * p0, void * p1, float p2 ) { call::InvokeVoid( 0xA8D808BA0CA20D9C, p0, p1, p2 ); } // call 0x14447EB50
	inline bool _0xBFA8E3D1FB55A635( int p0, int p1 ) { return call::Invoke<int>( 0xBFA8E3D1FB55A635, p0, p1 ) != 0; } // call 0x14447EB40
	inline void _0xC3DA0D0CF636657D( bool p0 ) { call::InvokeVoid( 0xC3DA0D0CF636657D, p0 ); } // call 0x14447EB10
	inline void _0xC5445812B8BAA3E4( int p0, bool p1 ) { call::InvokeVoid( 0xC5445812B8BAA3E4, p0, p1 ); } // call 0x14447EAA0
	inline void _0xD15286CB50E94803( const Guid & p0 ) { call::InvokeVoid( 0xD15286CB50E94803, p0 ); } // call 0x14447EA20
	inline void _0x288922A148E0F895( const Guid & p0, float p1 ) { call::InvokeVoid( 0x288922A148E0F895, p0, p1 ); } // call 0x14447E9E0
	inline void SHUTDOWN_LOADING_SCREEN() { call::InvokeVoid( 0x7779252003E86281 ); } // call 0x145A36890
	inline void _0x098B4FCD5AC5BBC7() { call::InvokeVoid( 0x098B4FCD5AC5BBC7 ); } // call 0x145BBEF30
	inline int _SIMULATED_ROUTE_CREATE( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x547C02B702A44CA5, p0, p1 ); } // call 0x14447E8D0
	inline void _SIMULATED_ROUTE_DELETE( int p0 ) { call::InvokeVoid( 0x04D9119AB6F82F1B, p0 ); } // call 0x14447E890
	inline bool _SIMULATED_ROUTE_EXISTS( int p0 ) { return call::Invoke<int>( 0x7280A1F49A57E694, p0 ) != 0; } // call 0x14447E700
	inline void _0xC192853F65E4A3DC( int p0, float p1, void * p2, void * p3 ) { call::InvokeVoid( 0xC192853F65E4A3DC, p0, p1, p2, p3 ); } // call 0x14447E680
	inline float SIMULATED_ROUTE_GET_ETA( int p0 ) { return call::Invoke<float>( 0x6111FBB121476EE9, p0 ); } // call 0x14447E600
	inline bool SIMULATED_ROUTE_IS_LOADED( int p0 ) { return call::Invoke<int>( 0xC3486628DBF6EAFB, p0 ) != 0; } // call 0x14447E3F0
	inline int START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE( const Guid & p0, const Guid & p1, int p2, const Guid & p3, int p4 ) { return call::Invoke<int>( 0x5CE1AA79C886F927, p0, p1, p2, p3, p4 ); } // call 0x14447E110
	inline void _0x418326E5C44A0CB2( void * p0 ) { call::InvokeVoid( 0x418326E5C44A0CB2, p0 ); } // call 0x14447E070
	inline void _0x0D8AD85198086247( void * p0 ) { call::InvokeVoid( 0x0D8AD85198086247, p0 ); } // call 0x14447E010
	inline void _0x4FE0642E29F94E2F( void * p0 ) { call::InvokeVoid( 0x4FE0642E29F94E2F, p0 ); } // call 0x14447DFA0
	inline void _0x805795B80008F164( const Guid & p0, int p1 ) { call::InvokeVoid( 0x805795B80008F164, p0, p1 ); } // call 0x14447DDE0
	inline int _0x50842C300C43409C( const Guid & p0, const Guid & p1, const Guid & p2, void * p3, int p4, int p5, int p6 ) { return call::Invoke<int>( 0x50842C300C43409C, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145E51960
	inline int START_SHAPE_TEST_BOX( const Guid & p0, const Guid & p1, const Guid & p2, int p3, int p4, const Guid & p5, int p6 ) { return call::Invoke<int>( 0x3BBFE2E701B99E9D, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14447D920
	inline int START_SHAPE_TEST_CAPSULE( const Guid & p0, const Guid & p1, float p2, int p3, const Guid & p4, int p5 ) { return call::Invoke<int>( 0x7075537FD7A862E4, p0, p1, p2, p3, p4, p5 ); } // call 0x14447D600
	inline int START_SHAPE_TEST_LOS_PROBE( const Guid & p0, const Guid & p1, int p2, const Guid & p3, int p4 ) { return call::Invoke<int>( 0xC22B06F181160A27, p0, p1, p2, p3, p4 ); } // call 0x1456C3330
	inline int START_SHAPE_TEST_SWEPT_SPHERE( const Guid & p0, const Guid & p1, float p2, int p3, const Guid & p4, int p5 ) { return call::Invoke<int>( 0xF608CDCF55A4837C, p0, p1, p2, p3, p4, p5 ); } // call 0x14447D2D0
	inline void _0xA88707D5ED8AB5BA( void * p0 ) { call::InvokeVoid( 0xA88707D5ED8AB5BA, p0 ); } // call 0x14447D230
	inline void _0x096670BC462BAF50( int p0 ) { call::InvokeVoid( 0x096670BC462BAF50, p0 ); } // call 0x14447D220
	inline void _0xD7D9EBB90AF11F8F() { call::InvokeVoid( 0xD7D9EBB90AF11F8F ); } // call 0x14447D210
	inline void _0xE5F42E6CF2823D3F( int p0, int p1, float p2 ) { call::InvokeVoid( 0xE5F42E6CF2823D3F, p0, p1, p2 ); } // call 0x14447D200
	inline void _0xBCB8D01730405DC9( const Guid & p0 ) { call::InvokeVoid( 0xBCB8D01730405DC9, p0 ); } // call 0x14447D190
	inline void _0x021990947F4E56D6( int p0, int p1 ) { call::InvokeVoid( 0x021990947F4E56D6, p0, p1 ); } // call 0x14447D180
	inline void _0xED60569A15B2AFAD() { call::InvokeVoid( 0xED60569A15B2AFAD ); } // call 0x14447D170
	inline void _0xB69A3A0D00B0BF4C( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB69A3A0D00B0BF4C, p0, p1 ); } // call 0x14447CFB0
	inline void _0xF35BC47A65EE8036( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF35BC47A65EE8036, p0, p1 ); } // call 0x14447CE50
	inline void _0x9153EDBE7629FB58( int p0 ) { call::InvokeVoid( 0x9153EDBE7629FB58, p0 ); } // call 0x14447CE40
	inline void _0x5EE48C3A7C3DDCE6( int p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x5EE48C3A7C3DDCE6, p0, p1, p2, p3 ); } // call 0x14447CE30
	inline void _0x023176B41DE41F5D( int p0 ) { call::InvokeVoid( 0x023176B41DE41F5D, p0 ); } // call 0x14447CDF0
	inline void _0x9C0B22273BD19545( int p0, int p1 ) { call::InvokeVoid( 0x9C0B22273BD19545, p0, p1 ); } // call 0x14447CDE0
	inline void _0x214712413F4F66B0( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x214712413F4F66B0, p0, p1, p2 ); } // call 0x14447CD50
	inline void _0xF43F1E4BF0A2108C( int p0, int p1, float p2 ) { call::InvokeVoid( 0xF43F1E4BF0A2108C, p0, p1, p2 ); } // call 0x14447CD40
	inline void _0x27AE1A7DF77AC763( int p0, int p1, bool p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0x27AE1A7DF77AC763, p0, p1, p2, p3, p4, p5 ); } // call 0x14447CD30
	inline void _0x488C21F73A69C576( int p0 ) { call::InvokeVoid( 0x488C21F73A69C576, p0 ); } // call 0x14447CD20
	inline void _0x0EC0B5A6047BD465( bool p0, bool p1 ) { call::InvokeVoid( 0x0EC0B5A6047BD465, p0, p1 ); } // call 0x14447CD10
	inline void _0x1EBA27D032078FA0( int p0, int p1 ) { call::InvokeVoid( 0x1EBA27D032078FA0, p0, p1 ); } // call 0x14447CD00
	inline void _0x2A136AFB59D3DF0C( int p0, float p1 ) { call::InvokeVoid( 0x2A136AFB59D3DF0C, p0, p1 ); } // call 0x14447CCF0
	inline void _0x76FB2BE168F4C794( int p0, int p1, bool p2, int p3, int p4 ) { call::InvokeVoid( 0x76FB2BE168F4C794, p0, p1, p2, p3, p4 ); } // call 0x14447CCE0
	inline void _0x85681B14BD101642( int p0 ) { call::InvokeVoid( 0x85681B14BD101642, p0 ); } // call 0x14447CCD0
	inline void _0xE5DA754A18F1D809( int p0, int p1, int p2, bool p3 ) { call::InvokeVoid( 0xE5DA754A18F1D809, p0, p1, p2, p3 ); } // call 0x14447CCC0
	inline void _0x2D863BDBD9D067A5( int p0, int p1 ) { call::InvokeVoid( 0x2D863BDBD9D067A5, p0, p1 ); } // call 0x14447CCB0
	inline void _0x9B600506AF390D26( int p0 ) { call::InvokeVoid( 0x9B600506AF390D26, p0 ); } // call 0x14447CCA0
	inline void _0xEBAF6C9480F85AE3( int p0, int p1, int p2 ) { call::InvokeVoid( 0xEBAF6C9480F85AE3, p0, p1, p2 ); } // call 0x14447CC90
	inline void _0x64582A4F8B3D4155( int p0, const Guid & p1, void * p2, int p3 ) { call::InvokeVoid( 0x64582A4F8B3D4155, p0, p1, p2, p3 ); } // call 0x14447CC30
	inline void _0x0D26F145E9363803( const Guid & p0, const Guid & p1, void * p2, int p3 ) { call::InvokeVoid( 0x0D26F145E9363803, p0, p1, p2, p3 ); } // call 0x14447CA90
	inline void _0x3AC50C3C66808414( int p0, int p1, void * p2 ) { call::InvokeVoid( 0x3AC50C3C66808414, p0, p1, p2 ); } // call 0x14447CA80
	inline bool STAT_ID_GET_BOOL( void * p0, void * p1 ) { return call::Invoke<int>( 0x518C0B70EE4A192D, p0, p1 ) != 0; } // call 0x14447C9F0
	inline bool STAT_ID_GET_DATE( void * p0, void * p1, int p2 ) { return call::Invoke<int>( 0x870F945DF6893C47, p0, p1, p2 ) != 0; } // call 0x14447C990
	inline bool STAT_ID_GET_FLOAT( void * p0, void * p1 ) { return call::Invoke<int>( 0x63953AB228519363, p0, p1 ) != 0; } // call 0x1420F30C0
	inline bool STAT_ID_GET_INT( void * p0, void * p1 ) { return call::Invoke<int>( 0x37FD10C1898043D5, p0, p1 ) != 0; } // call 0x140CA3540
	inline bool _0xA2198AE3A7ABEE4B( void * p0, void * p1 ) { return call::Invoke<int>( 0xA2198AE3A7ABEE4B, p0, p1 ) != 0; } // call 0x14447C900
	inline void _STAT_ID_INCREMENT_FLOAT( void * p0, float p1 ) { call::InvokeVoid( 0x5C29F6C6B5B81C71, p0, p1 ); } // call 0x14447C8A0
	inline void _STAT_ID_INCREMENT_INT( void * p0, int p1 ) { call::InvokeVoid( 0xFB320DA195FE7B16, p0, p1 ); } // call 0x14447C850
	inline bool STAT_ID_IS_VALID( void * p0 ) { return call::Invoke<int>( 0xE368BC003B701E68, p0 ) != 0; } // call 0x14447C820
	inline bool STAT_ID_SET_BOOL( void * p0, bool p1 ) { return call::Invoke<int>( 0xCD98285EC4AEF8CA, p0, p1 ) != 0; } // call 0x14447C790
	inline bool STAT_ID_SET_FLOAT( void * p0, float p1 ) { return call::Invoke<int>( 0xEF3A1097B7E42095, p0, p1 ) != 0; } // call 0x14447C6E0
	inline void _0xFE12A1B36E5B0A71( void * p0, int p1 ) { call::InvokeVoid( 0xFE12A1B36E5B0A71, p0, p1 ); } // call 0x14447C690
	inline bool STAT_ID_SET_INT( void * p0, int p1 ) { return call::Invoke<int>( 0x6A19A1115B220A20, p0, p1 ) != 0; } // call 0x14447C600
	inline void _0x75799611F6C92911( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x75799611F6C92911, p0, p1, p2 ); } // call 0x14447C4E0
	inline void _0x6A74796B707524B6( int p0 ) { call::InvokeVoid( 0x6A74796B707524B6, p0 ); } // call 0x14447C4D0
	inline void _0x591D551A3AEFC4CC( int p0, void * p1 ) { call::InvokeVoid( 0x591D551A3AEFC4CC, p0, p1 ); } // call 0x14447C4C0
	inline void _0x76964E85722C83E5( int p0, void * p1 ) { call::InvokeVoid( 0x76964E85722C83E5, p0, p1 ); } // call 0x14447C4B0
	inline void _0xAC5A626F2003C20A( int p0 ) { call::InvokeVoid( 0xAC5A626F2003C20A, p0 ); } // call 0x14447C4A0
	inline void _0x82858323ADB3CCB8( int p0 ) { call::InvokeVoid( 0x82858323ADB3CCB8, p0 ); } // call 0x14447C490
	inline void _0xDC31B251A004317E() { call::InvokeVoid( 0xDC31B251A004317E ); } // call 0x14447C480
	inline void _0x0A5431A08E00733E() { call::InvokeVoid( 0x0A5431A08E00733E ); } // call 0x14447C480
	inline void _0xD247C0815238CA93( int p0, int p1, int p2 ) { call::InvokeVoid( 0xD247C0815238CA93, p0, p1, p2 ); } // call 0x14447C470
	inline void _0xB3482A05B38622A2( int p0 ) { call::InvokeVoid( 0xB3482A05B38622A2, p0 ); } // call 0x14447C460
	inline void _0xC9DF3FBD9F04C379( int p0, void * p1, int p2 ) { call::InvokeVoid( 0xC9DF3FBD9F04C379, p0, p1, p2 ); } // call 0x14447C450
	inline void _0x7DD4B79896E5E480( int p0, void * p1 ) { call::InvokeVoid( 0x7DD4B79896E5E480, p0, p1 ); } // call 0x14447C440
	inline void _0x54A63D96614B0E50( int p0, void * p1 ) { call::InvokeVoid( 0x54A63D96614B0E50, p0, p1 ); } // call 0x14447C430
	inline void _0x8391FDAE5B27208F() { call::InvokeVoid( 0x8391FDAE5B27208F ); } // call 0x14447C420
	inline void _0x63EE61069DF5807A() { call::InvokeVoid( 0x63EE61069DF5807A ); } // call 0x14447C410
	inline void _0xC42F5B30F87E8D0F( int p0, bool p1, bool p2, bool p3, bool p4 ) { call::InvokeVoid( 0xC42F5B30F87E8D0F, p0, p1, p2, p3, p4 ); } // call 0x14447C3F0
	inline void _0x92401802BD470FED( int p0 ) { call::InvokeVoid( 0x92401802BD470FED, p0 ); } // call 0x14447C3E0
	inline void _0xFB870C704E8CBA5D() { call::InvokeVoid( 0xFB870C704E8CBA5D ); } // call 0x14447C3D0
	inline void _0x23F90D5DC9C26249( int p0 ) { call::InvokeVoid( 0x23F90D5DC9C26249, p0 ); } // call 0x14447C3A0
	inline void _0xDF17B6D96DBA3049( int p0, int p1, int p2, int p3, float p4 ) { call::InvokeVoid( 0xDF17B6D96DBA3049, p0, p1, p2, p3, p4 ); } // call 0x14447C390
	inline void _0xE62D59A309DD7787( int p0, int p1, bool p2, int p3, int p4 ) { call::InvokeVoid( 0xE62D59A309DD7787, p0, p1, p2, p3, p4 ); } // call 0x14447BFA0
	inline void _0x96EBBC979964A1E8( int p0 ) { call::InvokeVoid( 0x96EBBC979964A1E8, p0 ); } // call 0x14447BF90
	inline void _0x9B59BE8D75811EA2( bool p0 ) { call::InvokeVoid( 0x9B59BE8D75811EA2, p0 ); } // call 0x14447BF80
	inline void _0xA0384CDFEE91C91E( int p0 ) { call::InvokeVoid( 0xA0384CDFEE91C91E, p0 ); } // call 0x1459AE4F0
	inline void _0x382F441F14BAC41F( int p0 ) { call::InvokeVoid( 0x382F441F14BAC41F, p0 ); } // call 0x14447BF70
	inline bool _0x964673CA0A45364F( int p0 ) { return call::Invoke<int>( 0x964673CA0A45364F, p0 ) != 0; } // call 0x145E51950
	inline void STAT_SET_CHEAT_IS_ACTIVE() { call::InvokeVoid( 0xFB5814D79144F589 ); } // call 0x14447BF60
	inline void _0x22844F89B113115E() { call::InvokeVoid( 0x22844F89B113115E ); } // inline
	inline void _0x7EE09EF84C7AF587() { call::InvokeVoid( 0x7EE09EF84C7AF587 ); } // call 0x14447BF50
	inline void _0x16F835B4613DC2DA( int p0, int p1 ) { call::InvokeVoid( 0x16F835B4613DC2DA, p0, p1 ); } // call 0x14447BF40
	inline void _0xF964E54E33F24502( int p0, int p1 ) { call::InvokeVoid( 0xF964E54E33F24502, p0, p1 ); } // call 0x14447BF30
	inline void _0x185C7A594EA92E29( int p0, int p1, int p2 ) { call::InvokeVoid( 0x185C7A594EA92E29, p0, p1, p2 ); } // call 0x14447BF20
	inline void _0x98D4E85898651331( int p0, int p1, int p2 ) { call::InvokeVoid( 0x98D4E85898651331, p0, p1, p2 ); } // call 0x14447BF10
	inline void _0x02F2A0E141F18198( int p0, int p1, int p2 ) { call::InvokeVoid( 0x02F2A0E141F18198, p0, p1, p2 ); } // call 0x14447BF00
	inline void _0xE2A6E72E9658F6D8( int p0, float p1 ) { call::InvokeVoid( 0xE2A6E72E9658F6D8, p0, p1 ); } // call 0x140F96EF0
	inline void _0x0C32ECC43A566964( float p0 ) { call::InvokeVoid( 0x0C32ECC43A566964, p0 ); } // call 0x1420F30B0
	inline void _0xBF3069C76266230D() { call::InvokeVoid( 0xBF3069C76266230D ); } // call 0x14447BEF0
	inline void _0x47BE20CE2B844077( int p0 ) { call::InvokeVoid( 0x47BE20CE2B844077, p0 ); } // call 0x14447BEE0
	inline void _0xC4388B49EE7538BA( int p0 ) { call::InvokeVoid( 0xC4388B49EE7538BA, p0 ); } // call 0x14447BEB0
	inline void _0x201C89D2F95C87FB( void * p0 ) { call::InvokeVoid( 0x201C89D2F95C87FB, p0 ); } // call 0x14447BE50
	inline void _0x5A5DB0DB968C7379( void * p0 ) { call::InvokeVoid( 0x5A5DB0DB968C7379, p0 ); } // call 0x14447BDF0
	inline void _0xA515C2FD7B30A88F( int p0 ) { call::InvokeVoid( 0xA515C2FD7B30A88F, p0 ); } // call 0x145E51940
	inline void _0xB42B7EB3D84B4BCD( int p0, bool p1 ) { call::InvokeVoid( 0xB42B7EB3D84B4BCD, p0, p1 ); } // call 0x14447BDC0
	inline void STOP_PLAYER_SWITCH() { call::InvokeVoid( 0xF96536DD12A0B022 ); } // call 0x14447BDA0
	inline bool _0x376812AF05A97A81( int p0, int p1 ) { return call::Invoke<int>( 0x376812AF05A97A81, p0, p1 ) != 0; } // call 0x14447BD40
	inline void _0xF6859C24D3C8B80B() { call::InvokeVoid( 0xF6859C24D3C8B80B ); } // call 0x14447BD30
	inline void _0x9610BF2F2B098A0D( const Guid & p0, int p1, const Guid & p2, int p3, int p4 ) { call::InvokeVoid( 0x9610BF2F2B098A0D, p0, p1, p2, p3, p4 ); } // call 0x14447BC20
	inline void _0x71AFD7922C6D05A4( const Guid & p0, const Guid & p1, int p2, int p3 ) { call::InvokeVoid( 0x71AFD7922C6D05A4, p0, p1, p2, p3 ); } // call 0x14447BB30
	inline void _0xA7EBF496566D6210( const Guid & p0, int p1, int p2, int p3, int p4, const Guid & p5, const Guid & p6, int p7, float p8, int p9 ) { call::InvokeVoid( 0xA7EBF496566D6210, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x14447B930
	inline void _0xD582B233A47DC5D1( const Guid & p0, int p1, int p2, int p3, const Guid & p4, const Guid & p5 ) { call::InvokeVoid( 0xD582B233A47DC5D1, p0, p1, p2, p3, p4, p5 ); } // call 0x14447B760
	inline void _0x37B74C570D5DE885( int p0, bool p1, bool p2 ) { call::InvokeVoid( 0x37B74C570D5DE885, p0, p1, p2 ); } // call 0x14447B570
	inline void _0x9B712EB409038D31( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0x9B712EB409038D31, p0, p1, p2 ); } // call 0x14447B520
	inline void _0xE220C2324E227F3C( void * p0, void * p1 ) { call::InvokeVoid( 0xE220C2324E227F3C, p0, p1 ); } // call 0x1412CB0F0
	inline bool _0xE39FA1BCB7FD8F66( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xE39FA1BCB7FD8F66, p0, p1, p2 ) != 0; } // call 0x14447B2D0
	inline bool _0xE88811CD02DE54CE( int p0, void * p1 ) { return call::Invoke<int>( 0xE88811CD02DE54CE, p0, p1 ) != 0; } // call 0x14447B2C0
	inline bool _0x1C176B256983924E( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x1C176B256983924E, p0, p1, p2 ) != 0; } // call 0x14447B240
	inline bool _0xAC4B7EBCA298778F( void * p0, void * p1, void * p2, void * p3 ) { return call::Invoke<int>( 0xAC4B7EBCA298778F, p0, p1, p2, p3 ) != 0; } // call 0x14447B220
	inline bool _0x6A0BD979BF17687F( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6A0BD979BF17687F, p0, p1, p2 ) != 0; } // call 0x14447B210
	inline bool _0x0CD6A57D5C8BD79E( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x0CD6A57D5C8BD79E, p0, p1, p2 ) != 0; } // call 0x14447B120
	inline bool _0x9C2D28FB1F9C1F71( int p0, void * p1 ) { return call::Invoke<int>( 0x9C2D28FB1F9C1F71, p0, p1 ) != 0; } // call 0x14447B0C0
	inline bool _0xDBE365C142E3A6C4( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xDBE365C142E3A6C4, p0, p1, p2 ) != 0; } // call 0x14447B030
	inline bool _0xED88418E78E0E0C3( int p0, int p1, void * p2, void * p3 ) { return call::Invoke<int>( 0xED88418E78E0E0C3, p0, p1, p2, p3 ) != 0; } // call 0x14447AFF0
	inline bool _0x0BBFCA70F8D303A0( int p0, void * p1 ) { return call::Invoke<int>( 0x0BBFCA70F8D303A0, p0, p1 ) != 0; } // call 0x14447AFC0
	inline bool _0x6831EE4F62630BBA( void * p0, void * p1 ) { return call::Invoke<int>( 0x6831EE4F62630BBA, p0, p1 ) != 0; } // call 0x1420F3050
	inline bool _0x6E175F50E7EE34E6( void * p0, void * p1 ) { return call::Invoke<int>( 0x6E175F50E7EE34E6, p0, p1 ) != 0; } // call 0x14101C3A0
	inline bool _0x573D03D9781CE434( void * p0 ) { return call::Invoke<int>( 0x573D03D9781CE434, p0 ) != 0; } // call 0x14447AF80
	inline bool _0x921B8B8F86AFFA74( int p0, int p1 ) { return call::Invoke<int>( 0x921B8B8F86AFFA74, p0, p1 ) != 0; } // call 0x14447AF20
	inline void _0x5D7F2C20F8505C79( void * p0 ) { call::InvokeVoid( 0x5D7F2C20F8505C79, p0 ); } // call 0x14112E780
	inline bool _0x067B9E561DF371FB( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x067B9E561DF371FB, p0, p1 ) != 0; } // call 0x14447ACC0
	inline void _0x37CE04C68AA1A8A0( void * p0 ) { call::InvokeVoid( 0x37CE04C68AA1A8A0, p0 ); } // call 0x14447ACB0
	inline void * _0xDE519674CF96B70D( const Guid & p0, const Guid & p1, const Guid & p2, void * p3, int p4 ) { return call::Invoke<void *>( 0xDE519674CF96B70D, p0, p1, p2, p3, p4 ); } // call 0x14447A390
	inline void * _0xBAE974AEF471004C( const Guid & p0, const Guid & p1, const Guid & p2, void * p3, int p4 ) { return call::Invoke<void *>( 0xBAE974AEF471004C, p0, p1, p2, p3, p4 ); } // call 0x1444795E0
	inline void _0xF65641B2394B19A1( int p0, int p1, const Guid & p2, const Guid & p3 ) { call::InvokeVoid( 0xF65641B2394B19A1, p0, p1, p2, p3 ); } // call 0x141CBF390
	inline bool _0x7C576EEA9CAD3220( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x7C576EEA9CAD3220, p0, p1, p2 ) != 0; } // call 0x144479420
	inline bool _0xCF9EA4775A01F6EF( int p0, bool p1 ) { return call::Invoke<int>( 0xCF9EA4775A01F6EF, p0, p1 ) != 0; } // call 0x1413D74B0
	inline void _0x272F4B91CAB1B055( void * p0 ) { call::InvokeVoid( 0x272F4B91CAB1B055, p0 ); } // call 0x141B762B0
	inline void _0x925DAE1ED40BB5A1( void * p0 ) { call::InvokeVoid( 0x925DAE1ED40BB5A1, p0 ); } // call 0x141B760A0
	inline void _0x31D7A1B3F5B2A613( int p0 ) { call::InvokeVoid( 0x31D7A1B3F5B2A613, p0 ); } // call 0x144479260
	inline void _0xE90EF8B5663D5759( bool p0 ) { call::InvokeVoid( 0xE90EF8B5663D5759, p0 ); } // call 0x141B6C3A0
	inline void _0x8AA8F2901B2AADEC( int p0, int p1, const Guid & p2, const Guid & p3 ) { call::InvokeVoid( 0x8AA8F2901B2AADEC, p0, p1, p2, p3 ); } // call 0x144479030
	inline void _0xB8EC41AD9BE24AB8( int p0, int p1, int p2, const Guid & p3, const Guid & p4 ) { call::InvokeVoid( 0xB8EC41AD9BE24AB8, p0, p1, p2, p3, p4 ); } // call 0x144478CA0
	inline void _0x77ED75D81388E968( int p0 ) { call::InvokeVoid( 0x77ED75D81388E968, p0 ); } // call 0x144478AF0
	inline void _0x3DB3E6ECD04CD1B6( int p0, int p1, const Guid & p2, const Guid & p3 ) { call::InvokeVoid( 0x3DB3E6ECD04CD1B6, p0, p1, p2, p3 ); } // call 0x1444788D0
	inline void _0xDC8F68C62E75DBC2( int p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0xDC8F68C62E75DBC2, p0, p1, p2 ); } // call 0x144478240
	inline void _0xD5CD19991353BE92( int p0 ) { call::InvokeVoid( 0xD5CD19991353BE92, p0 ); } // call 0x145993960
	inline void _0xF94AB967EDC72EF0( bool p0, bool p1 ) { call::InvokeVoid( 0xF94AB967EDC72EF0, p0, p1 ); } // call 0x1444780A0
	inline void _0x30A139CBBDC97C89( int p0, bool p1, bool p2 ) { call::InvokeVoid( 0x30A139CBBDC97C89, p0, p1, p2 ); } // call 0x144477EF0
	inline void _0x245E17293069B62F( int p0, int p1 ) { call::InvokeVoid( 0x245E17293069B62F, p0, p1 ); } // call 0x144477D50
	inline void _0xC181F49F6446A4A6( int p0 ) { call::InvokeVoid( 0xC181F49F6446A4A6, p0 ); } // call 0x145A69620
	inline void _0xD061D7EC020433E7( bool p0 ) { call::InvokeVoid( 0xD061D7EC020433E7, p0 ); } // call 0x141B7BEC0
	inline void * _0xDC541B712B2C9D03( int p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<void *>( 0xDC541B712B2C9D03, p0, p1, p2 ); } // call 0x141C02F00
	inline bool _0xEEDDBDF1A91D70A6( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xEEDDBDF1A91D70A6, p0, p1, p2 ) != 0; } // call 0x144477A50
	inline bool _0x046647A0E676706E( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x046647A0E676706E, p0, p1, p2 ) != 0; } // call 0x144477880
	inline bool _0x52E4BD2C3639D638( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x52E4BD2C3639D638, p0, p1, p2 ) != 0; } // call 0x144477690
	inline int _0x61DE3301D84733A6( int p0, int p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0x61DE3301D84733A6, p0, p1, p2, p3 ); } // call 0x144477300
	inline int VI_GET_SCRIPT_AREA_BY_NAME( int p0 ) { return call::Invoke<int>( 0x2C024B662D58A645, p0 ); } // call 0x14169CD40
	inline int _0xBCC17A4FCD6A1581( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0xBCC17A4FCD6A1581, p0, p1, p2 ); } // call 0x1444770F0
	inline bool _0xC7B5F53167C01BB2( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0xC7B5F53167C01BB2, p0, p1, p2 ) != 0; } // call 0x144476ED0
	inline int _0x3BDA92CAF145DB56( int p0, int p1 ) { return call::Invoke<int>( 0x3BDA92CAF145DB56, p0, p1 ); } // call 0x144476D20
	inline void * _0x31CF9DDB420738AB( int p0, int p1, int p2 ) { return call::Invoke<void *>( 0x31CF9DDB420738AB, p0, p1, p2 ); } // call 0x144476A40
	inline Guid _0x7A7272897F7E8A4B( int p0, int p1 ) { return call::Invoke<Guid>( 0x7A7272897F7E8A4B, p0, p1 ); } // call 0x144476870
	inline void * _0xE24247AF5B247C26( int p0, int p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<void *>( 0xE24247AF5B247C26, p0, p1, p2, p3 ); } // call 0x1444764E0
	inline void * _0xE9E2F6F6EAE70607( int p0, int p1 ) { return call::Invoke<void *>( 0xE9E2F6F6EAE70607, p0, p1 ); } // call 0x144476300
	inline int _0x0556C8FC52328DC2( int p0 ) { return call::Invoke<int>( 0x0556C8FC52328DC2, p0 ); } // call 0x145C14080
	inline int _0x0EECA5B3CCE76195( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x0EECA5B3CCE76195, p0, p1, p2 ); } // call 0x1444760F0
	inline bool _0x6E372E2F4153D4BB( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x6E372E2F4153D4BB, p0, p1, p2 ) != 0; } // call 0x144475EE0
	inline int _0x101DC030D715D333( int p0, int p1 ) { return call::Invoke<int>( 0x101DC030D715D333, p0, p1 ); } // call 0x144475C40
	inline Guid _0x6F91CCCA2BDFBA5F( int p0 ) { return call::Invoke<Guid>( 0x6F91CCCA2BDFBA5F, p0 ); } // call 0x145BDBCA0
	inline int VI_GET_SCRIPT_ARRAY_LENGTH_BY_NAME( int p0 ) { return call::Invoke<int>( 0xD7871DF8F0309F1A, p0 ); } // call 0x144475AA0
	inline Guid _0x38FC5EA0A8D3624D( int p0 ) { return call::Invoke<Guid>( 0x38FC5EA0A8D3624D, p0 ); } // call 0x1444758D0
	inline void * VI_GET_SCRIPT_ARRAY_BY_NAME( int p0 ) { return call::Invoke<void *>( 0x131BB29DFA1DB33C, p0 ); } // call 0x1417B8EA0
	inline int VI_GET_SCRIPT_ARRAY_ELEMENT_BY_NAME( int p0, int p1 ) { return call::Invoke<int>( 0xA74F3E653F07CF97, p0, p1 ); } // call 0x144475720
	inline int _0xF6C8012824E056C7( const Guid & p0 ) { return call::Invoke<int>( 0xF6C8012824E056C7, p0 ); } // call 0x145BAD560
	inline bool _0xA84D8DCE8C50DBB3( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xA84D8DCE8C50DBB3, p0, p1, p2 ) != 0; } // call 0x14582E710
	inline int _0x9490C558468C28BD( int p0 ) { return call::Invoke<int>( 0x9490C558468C28BD, p0 ); } // call 0x144475580
	inline bool _0x93A628ADC1909628( int p0, int p1 ) { return call::Invoke<int>( 0x93A628ADC1909628, p0, p1 ) != 0; } // call 0x145C64D20
	inline bool _0x00C44276B5567FED( int p0, int p1 ) { return call::Invoke<int>( 0x00C44276B5567FED, p0, p1 ) != 0; } // call 0x145C64E10
	inline bool _0x3810B937A8A573E0( int p0, int p1 ) { return call::Invoke<int>( 0x3810B937A8A573E0, p0, p1 ) != 0; } // call 0x144475170
	inline bool _0xE0A3C79332FCC599( int p0, int p1 ) { return call::Invoke<int>( 0xE0A3C79332FCC599, p0, p1 ) != 0; } // call 0x144474F70
	inline bool _0x5716968D2FBDBE38( int p0, int p1 ) { return call::Invoke<int>( 0x5716968D2FBDBE38, p0, p1 ) != 0; } // call 0x144474710
	inline bool _0xFA02F38E107861D7( int p0, int p1 ) { return call::Invoke<int>( 0xFA02F38E107861D7, p0, p1 ) != 0; } // call 0x144474300
	inline bool _0x75E00FA63758A428( int p0, int p1 ) { return call::Invoke<int>( 0x75E00FA63758A428, p0, p1 ) != 0; } // call 0x144473CE0
	inline Guid _0xA6519DD076800888() { return call::Invoke<Guid>( 0xA6519DD076800888 ); } // call 0x144473910
	inline Guid _0xA7C8BB82E66EA20D() { return call::Invoke<Guid>( 0xA7C8BB82E66EA20D ); } // call 0x144473750
	inline bool _0x347FA2EDFFEA438B( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x347FA2EDFFEA438B, p0, p1, p2 ) != 0; } // call 0x144473560
	inline Guid VI_GET_SCRIPT_ENTITY_BY_NAME( int p0 ) { return call::Invoke<Guid>( 0x35AC71F2B30D834B, p0 ); } // call 0x140AEDBF0
	inline Guid _0x29BD103B42C45009( int p0 ) { return call::Invoke<Guid>( 0x29BD103B42C45009, p0 ); } // call 0x1444733C0
	inline Guid VI_GET_SCRIPT_PERSCHAR_BY_NAME( int p0 ) { return call::Invoke<Guid>( 0x3A50DE2EA1CAA9DD, p0 ); } // call 0x144473220
	inline bool _0x084EA65F90B3C606( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x084EA65F90B3C606, p0, p1, p2 ) != 0; } // call 0x144473030
	inline Guid _0xDBBC3614D6BAB0FA( int p0 ) { return call::Invoke<Guid>( 0xDBBC3614D6BAB0FA, p0 ); } // call 0x145C49E60
	inline Guid _0x3E87DBFD88373C07( int p0 ) { return call::Invoke<Guid>( 0x3E87DBFD88373C07, p0 ); } // call 0x145BB2B40
	inline bool _0xD8EC7AB144E0E2FC( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xD8EC7AB144E0E2FC, p0, p1, p2 ) != 0; } // call 0x144472E40
	inline Guid VI_GET_SCRIPT_PROP_BY_NAME( int p0 ) { return call::Invoke<Guid>( 0x50B831D1E99F53A5, p0 ); } // call 0x141B21CC0
	inline int _0xFD77B05549D19534( int p0 ) { return call::Invoke<int>( 0xFD77B05549D19534, p0 ); } // call 0x144472C70
	inline bool _0x03E9775F2B4218A4( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x03E9775F2B4218A4, p0, p1, p2 ) != 0; } // call 0x144472A80
	inline Guid _0x0C201D841C5F1050( int p0 ) { return call::Invoke<Guid>( 0x0C201D841C5F1050, p0 ); } // call 0x141CF5520
	inline void * _0x99933F39324E25B7( int p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<void *>( 0x99933F39324E25B7, p0, p1, p2 ); } // call 0x141C8CF00
	inline int _0xF79AD226796B2023( int p0 ) { return call::Invoke<int>( 0xF79AD226796B2023, p0 ); } // call 0x144472830
	inline int _0x5F456E2725862BDD( int p0, int p1 ) { return call::Invoke<int>( 0x5F456E2725862BDD, p0, p1 ); } // call 0x144472680
	inline Guid _0x02ABA24F57D5672D( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x02ABA24F57D5672D, p0, p1 ); } // call 0x144472470
	inline Guid _0x30C707A4C482EF90( int p0, int p1 ) { return call::Invoke<Guid>( 0x30C707A4C482EF90, p0, p1 ); } // call 0x144472290
	inline Guid _0x5A9ADD7EA74AAD19( int p0 ) { return call::Invoke<Guid>( 0x5A9ADD7EA74AAD19, p0 ); } // call 0x1444720F0
	inline bool _0x530F84B8F3334ACC( int p0, int p1, void * p2, void * p3 ) { return call::Invoke<int>( 0x530F84B8F3334ACC, p0, p1, p2, p3 ) != 0; } // call 0x141AC0B80
	inline bool _0x6D35B9EE98B2FDA3( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6D35B9EE98B2FDA3, p0, p1, p2 ) != 0; } // call 0x144471F00
	inline Guid VI_GET_SCRIPT_VEHICLE_BY_NAME( int p0 ) { return call::Invoke<Guid>( 0xEB4FCC8E8A932C82, p0 ); } // call 0x14196AEF0
	inline bool _0x92CC222DF2B386FC( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x92CC222DF2B386FC, p0, p1, p2 ) != 0; } // call 0x144471D10
	inline int VI_GET_SCRIPT_INDEX_BY_NAME( int p0 ) { return call::Invoke<int>( 0x56681708268EE031, p0 ); } // call 0x1419B3170
	inline bool _0x71F899B60AD82152( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x71F899B60AD82152, p0, p1, p2 ) != 0; } // call 0x144471B20
	inline Guid _0x478CCB452B238A2B( int p0 ) { return call::Invoke<Guid>( 0x478CCB452B238A2B, p0 ); } // call 0x141CEBC10
	inline void _0xDC67136955DC0E13() { call::InvokeVoid( 0xDC67136955DC0E13 ); } // inline
	inline bool _0xE5E82BF5CFC982B5( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xE5E82BF5CFC982B5, p0, p1, p2 ) != 0; } // call 0x144471960
	inline bool _0xF0F51573FDBB2B13( int p0, int p1 ) { return call::Invoke<int>( 0xF0F51573FDBB2B13, p0, p1 ) != 0; } // call 0x1444717B0
	inline bool _0x262848AD7AC0EF83( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x262848AD7AC0EF83, p0, p1 ) != 0; } // call 0x144471570
	inline bool _0x13EDF6655820CE6F( int p0 ) { return call::Invoke<int>( 0x13EDF6655820CE6F, p0 ) != 0; } // call 0x1418262A0
	inline bool _0xED2B2554E328B4B2( int p0 ) { return call::Invoke<int>( 0xED2B2554E328B4B2, p0 ) != 0; } // call 0x1444713D0
	inline bool _0x562C7EF61621054C( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x562C7EF61621054C, p0, p1, p2 ) != 0; } // call 0x144471150
	inline bool _0xF57E4F527589A7B8( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xF57E4F527589A7B8, p0, p1 ) != 0; } // call 0x144470F90
	inline bool VI_SET_SCRIPT_ENTITY_BY_NAME( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x9C8B8128C3FA0054, p0, p1 ) != 0; } // call 0x144470DD0
	inline bool VI_SET_SCRIPT_PROP_BY_NAME( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x81A8462CE17BB2C0, p0, p1 ) != 0; } // call 0x144470C10
	inline bool _0xBFF72BC0132D011F( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xBFF72BC0132D011F, p0, p1 ) != 0; } // call 0x144470A50
	inline bool VI_SET_SCRIPT_VEHICLE_BY_NAME( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x926D3FF8C25A2A61, p0, p1 ) != 0; } // call 0x144470890
	inline bool _0xB9CEA79AAB8FE916( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xB9CEA79AAB8FE916, p0, p1 ) != 0; } // call 0x1444706D0
	inline void _0xC18C8131B14C7EA1( int p0, int p1 ) { call::InvokeVoid( 0xC18C8131B14C7EA1, p0, p1 ); } // call 0x145A1AE10
	inline void _0x4709248C3D8E6098( int p0 ) { call::InvokeVoid( 0x4709248C3D8E6098, p0 ); } // call 0x144470530
	inline void _0xEDEF53DAB6ED3CC8( int p0 ) { call::InvokeVoid( 0xEDEF53DAB6ED3CC8, p0 ); } // call 0x144470390
	inline void _0xD8B78D35D4740BA6( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xD8B78D35D4740BA6, p0, p1, p2 ); } // call 0x141D53B00
	inline void _0xD9E372B0B61F3C45( int p0, const Guid & p1 ) { call::InvokeVoid( 0xD9E372B0B61F3C45, p0, p1 ); } // call 0x14446FF60
	inline void _0xB20705DDFA4B039A( int p0 ) { call::InvokeVoid( 0xB20705DDFA4B039A, p0 ); } // call 0x14446FB70
	inline void _0x86F40BC640AB7F07( int p0, bool p1 ) { call::InvokeVoid( 0x86F40BC640AB7F07, p0, p1 ); } // call 0x145C1B6A0
	inline void _0x994D249873256FCA( int p0, int p1 ) { call::InvokeVoid( 0x994D249873256FCA, p0, p1 ); } // call 0x14446F8B0
	inline void _0x0FEAC5B8054E4D49( int p0 ) { call::InvokeVoid( 0x0FEAC5B8054E4D49, p0 ); } // call 0x14446F710
	inline void _0x06FB542BB1BCCDC7( int p0, int p1 ) { call::InvokeVoid( 0x06FB542BB1BCCDC7, p0, p1 ); } // call 0x14446F330
	inline bool _0x0570E526EFE38435( int p0, int p1 ) { return call::Invoke<int>( 0x0570E526EFE38435, p0, p1 ) != 0; } // call 0x14446F180
	inline bool _0x8FDF54E53E8E7186( int p0, int p1 ) { return call::Invoke<int>( 0x8FDF54E53E8E7186, p0, p1 ) != 0; } // call 0x14446EFD0
	inline bool _0x425D8DB2F85D0FDD( int p0, int p1, void * p2, void * p3 ) { return call::Invoke<int>( 0x425D8DB2F85D0FDD, p0, p1, p2, p3 ) != 0; } // call 0x14446EDD0
	inline void _0x52BD1C5D435AEB45() { call::InvokeVoid( 0x52BD1C5D435AEB45 ); } // call 0x141B577A0
	inline void _0x2C29F2791C7BBDAD() { call::InvokeVoid( 0x2C29F2791C7BBDAD ); } // call 0x141B575D0
	inline void _0xCA5E5AA9990D1B5D( int p0, int p1, int p2, void * p3 ) { call::InvokeVoid( 0xCA5E5AA9990D1B5D, p0, p1, p2, p3 ); } // call 0x14446EA40
	inline void * _0x8BA8C1C246006184( int p0, int p1, int p2, const Guid & p3 ) { return call::Invoke<void *>( 0x8BA8C1C246006184, p0, p1, p2, p3 ); } // call 0x14446DA20
	inline void _0xEC0416C84F509BFF() { call::InvokeVoid( 0xEC0416C84F509BFF ); } // call 0x14446D820
	inline void _0x093061ED44F74207() { call::InvokeVoid( 0x093061ED44F74207 ); } // call 0x14446D810
	inline void _0x526951D18539A63F( int p0, void * p1 ) { call::InvokeVoid( 0x526951D18539A63F, p0, p1 ); } // call 0x14446D760
	inline bool _0xC4D52EF90A2440C4( int p0, int p1 ) { return call::Invoke<int>( 0xC4D52EF90A2440C4, p0, p1 ) != 0; } // call 0x14446D700
	inline void _SET_SCENARIO_POINT_FLAG( void * p0, void * p1, int p2, bool p3 ) { call::InvokeVoid( 0x3DEEA2CBA50E6493, p0, p1, p2, p3 ); } // call 0x1419309F0
	inline bool _0xC4D79D4D2E1E1788( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0xC4D79D4D2E1E1788, p0, p1, p2 ) != 0; } // call 0x14446D6A0
	inline bool _0x1747ECB9021335F9( const Guid & p0 ) { return call::Invoke<int>( 0x1747ECB9021335F9, p0 ) != 0; } // call 0x14446D5D0
	inline void TERMINATE_THREAD( int p0 ) { call::InvokeVoid( 0xBF15E5AD7812AD51, p0 ); } // call 0x14446D5C0
	inline void _0x7719EC1FF42C12B8( void * p0 ) { call::InvokeVoid( 0x7719EC1FF42C12B8, p0 ); } // call 0x14446BF60
	inline bool DOES_ANIM_DICT_EXIST( int p0 ) { return call::Invoke<int>( 0xF280EAF2AC80BB34, p0 ) != 0; } // call 0x14446D550
	inline bool DOES_SCRIPT_EXIST( int p0 ) { return call::Invoke<int>( 0xA30F4C78C1697E9D, p0 ) != 0; } // call 0x14446D4C0
	inline bool DOES_SCRIPT_WITH_NAME_HASH_EXIST( int p0 ) { return call::Invoke<int>( 0x609D7D7B5CB1768B, p0 ) != 0; } // call 0x14446D460
	inline void _0x34C4F8991623E404( void * p0 ) { call::InvokeVoid( 0x34C4F8991623E404, p0 ); } // call 0x14446BBF0
	inline void _0xA1CFFEF1A3F42846( int p0, int p1 ) { call::InvokeVoid( 0xA1CFFEF1A3F42846, p0, p1 ); } // call 0x14446D450
	inline void _0xEF59D745E01C1081( int p0, bool p1, bool p2, bool p3 ) { call::InvokeVoid( 0xEF59D745E01C1081, p0, p1, p2, p3 ); } // call 0x14446D430
	inline void _0x9F6BE602193BA61B( int p0, int p1, int p2, const Guid & p3, void * p4 ) { call::InvokeVoid( 0x9F6BE602193BA61B, p0, p1, p2, p3, p4 ); } // call 0x14446D250
	inline bool _0x969E32AABA75C352( int p0, int p1, int p2, const Guid & p3, void * p4 ) { return call::Invoke<int>( 0x969E32AABA75C352, p0, p1, p2, p3, p4 ) != 0; } // call 0x1417AC660
	inline int _0x6A1E5D2F30F2398B( int p0, int p1 ) { return call::Invoke<int>( 0x6A1E5D2F30F2398B, p0, p1 ); } // call 0x14194DF00
	inline bool _0x42781B0042461BAD( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x42781B0042461BAD, p0, p1 ) != 0; } // call 0x14446D080
	inline bool _0xE4F7CE1717B715B2( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xE4F7CE1717B715B2, p0, p1, p2 ) != 0; } // call 0x14190FD20
	inline int GET_ID_OF_THIS_THREAD() { return call::Invoke<int>( 0x9410969FAAADA3CB ); } // call 0x1411712A0
	inline int GET_NUMBER_OF_STREAMING_REQUESTS() { return call::Invoke<int>( 0x5E5F5D677AF55278 ); } // call 0x145F17FF0
	inline bool _0x28615A54F6695440( int p0, void * p1 ) { return call::Invoke<int>( 0x28615A54F6695440, p0, p1 ) != 0; } // call 0x145E51900
	inline bool _0x31A680B23ADA811A( int p0, void * p1 ) { return call::Invoke<int>( 0x31A680B23ADA811A, p0, p1 ) != 0; } // call 0x141C3AA10
	inline bool _0xCE1480EC0FB9D9B8( int p0, int p1, int p2, bool p3, void * p4 ) { return call::Invoke<int>( 0xCE1480EC0FB9D9B8, p0, p1, p2, p3, p4 ) != 0; } // call 0x14446CFA0
	inline int _0x9CC1940246AC4957( const Guid & p0, float p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x9CC1940246AC4957, p0, p1, p2, p3 ); } // call 0x14446CE20
	inline bool _0x46C772BF4E1AA13F( int p0, int p1 ) { return call::Invoke<int>( 0x46C772BF4E1AA13F, p0, p1 ) != 0; } // call 0x14446CD70
	inline bool _0xDDEDEFC91E014B73( const Guid & p0, float p1, void * p2, void * p3 ) { return call::Invoke<int>( 0xDDEDEFC91E014B73, p0, p1, p2, p3 ) != 0; } // call 0x141C87990
	inline bool GET_POSITION_BY_SIDE_OF_ROAD( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x737FF61BE90B904E, p0, p1, p2 ) != 0; } // call 0x141A95C40
	inline int _0x916768C5DC5526AD( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x916768C5DC5526AD, p0, p1 ); } // call 0x1416F4D30
	inline bool HAS_ANIM_DICT_LOADED( int p0 ) { return call::Invoke<int>( 0xFF64BF35D8009017, p0 ) != 0; } // call 0x14446CCC0
	inline bool _0x40685E48ED5D7DE5( const Guid & p0 ) { return call::Invoke<int>( 0x40685E48ED5D7DE5, p0 ) != 0; } // call 0x14446CC60
	inline bool HAS_CLIP_SET_LOADED( int p0 ) { return call::Invoke<int>( 0x25E33C4DE0DC2949, p0 ) != 0; } // call 0x14446CB90
	inline bool HAS_ANIM_SET_LOADED( int p0 ) { return call::Invoke<int>( 0xAA54B6477A470FBA, p0 ) != 0; } // call 0x14446CAC0
	inline bool HAS_COLLISION_FOR_MODEL_LOADED( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xAF22F749C8DEC91C, p0, p1 ) != 0; } // call 0x14446CA70
	inline bool HAS_MODEL_LOADED( void * p0 ) { return call::Invoke<int>( 0x622A2E49ED7C4747, p0 ) != 0; } // call 0x141B95E00
	inline bool HAS_NAMED_PTFX_ASSET_LOADED( int p0 ) { return call::Invoke<int>( 0x6EC70A299A448D0D, p0 ) != 0; } // call 0x14446CA30
	inline bool _0x3666A6F0D1E16AE4( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x3666A6F0D1E16AE4, p0, p1, p2 ) != 0; } // call 0x1420F2F90
	inline bool _0x6935E212F470F8EE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6935E212F470F8EE, p0, p1 ) != 0; } // call 0x14446C9B0
	inline bool _0xAE5032B6D67DF055( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xAE5032B6D67DF055, p0, p1, p2 ) != 0; } // call 0x1420F2EA0
	inline bool _0xBB37C9E0E033A2A5( int p0 ) { return call::Invoke<int>( 0xBB37C9E0E033A2A5, p0 ) != 0; } // call 0x14446C920
	inline bool _0x81BF65AC657CD72E() { return call::Invoke<int>( 0x81BF65AC657CD72E ) != 0; } // call 0x14446C910
	inline bool IS_IPL_ACTIVE_HASH( void * p0 ) { return call::Invoke<int>( 0xEF42C48328864646, p0 ) != 0; } // call 0x14243CB70
	inline bool _0x7DE5578A4424564E( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x7DE5578A4424564E, p0, p1, p2 ) != 0; } // call 0x14446C880
	inline bool IS_MODEL_IN_CDIMAGE( void * p0 ) { return call::Invoke<int>( 0x8E930071290C4928, p0 ) != 0; } // call 0x14446C870
	inline bool IS_THREAD_ACTIVE( int p0, bool p1 ) { return call::Invoke<int>( 0x27059BE8B91651C9, p0, p1 ) != 0; } // call 0x1420F2E30
	inline bool _0xC20997AF2658F6AD( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xC20997AF2658F6AD, p0, p1, p2 ) != 0; } // call 0x14446C730
	inline int _0x1BB5DAAD21AA23D1( const Guid & p0 ) { return call::Invoke<int>( 0x1BB5DAAD21AA23D1, p0 ); } // call 0x14446C6F0
	inline void _0x03ED278E087DC09F( int p0, void * p1, bool p2 ) { call::InvokeVoid( 0x03ED278E087DC09F, p0, p1, p2 ); } // call 0x14446C280
	inline void SET_SCRIPT_WITH_NAME_HASH_AS_NO_LONGER_NEEDED( int p0 ) { call::InvokeVoid( 0x9837C9E1AF8DC5EA, p0 ); } // call 0x14446C1E0
	inline void _0x7B6347106A32EFAD( void * p0 ) { call::InvokeVoid( 0x7B6347106A32EFAD, p0 ); } // call 0x14446C1D0
	inline void REMOVE_ANIM_DICT( int p0 ) { call::InvokeVoid( 0xAC5CC2B9B89CEBAF, p0 ); } // call 0x14446C130
	inline void REMOVE_CLIP_SET( int p0 ) { call::InvokeVoid( 0x1183290F7E805E4E, p0 ); } // call 0x14446C050
	inline void REMOVE_ANIM_SET( int p0 ) { call::InvokeVoid( 0x8FBDCB9F60CB7219, p0 ); } // call 0x14446BF70
	inline void REMOVE_IPL( void * p0 ) { call::InvokeVoid( 0x4BFEB469A5C1A308, p0 ); } // call 0x14446BF50
	inline void REMOVE_NAMED_PTFX_ASSET( int p0 ) { call::InvokeVoid( 0x61E37E5D0DF7997D, p0 ); } // call 0x14446BED0
	inline void REQUEST_ANIM_DICT( int p0 ) { call::InvokeVoid( 0xCDE06B4B579D5D52, p0 ); } // call 0x14446BE10
	inline void REQUEST_CLIP_SET( int p0 ) { call::InvokeVoid( 0x857DFED91089EE4A, p0 ); } // call 0x14446BD10
	inline void REQUEST_COLLISION_AT_COORD( const Guid & p0 ) { call::InvokeVoid( 0x9D5FCC36F5C8DF0E, p0 ); } // call 0x14446BD00
	inline void REQUEST_COLLISION_FOR_MODEL( int p0 ) { call::InvokeVoid( 0x8C866061FC2240D2, p0 ); } // call 0x14446BC00
	inline void REQUEST_IPL_HASH( void * p0 ) { call::InvokeVoid( 0x85651925A68983A5, p0 ); } // call 0x14446BBE0
	inline void REQUEST_NAMED_PTFX_ASSET( int p0 ) { call::InvokeVoid( 0x43F2B1700D4DCAC4, p0 ); } // call 0x14446BB40
	inline void SET_AI_WEAPON_DAMAGE_MODIFIER( const Guid & p0 ) { call::InvokeVoid( 0x102CF7460E47B459, p0 ); } // call 0x14446BAF0
	inline int _0xE1B0BCC79A07F917( int p0, int p1, void * p2, bool p3 ) { return call::Invoke<int>( 0xE1B0BCC79A07F917, p0, p1, p2, p3 ); } // call 0x14446BA00
	inline int _0x1C5FD52FA5B1E5BE( int p0, int p1, void * p2, bool p3 ) { return call::Invoke<int>( 0x1C5FD52FA5B1E5BE, p0, p1, p2, p3 ); } // call 0x14446B950
	inline bool _0xD987FDDB1BFED843( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xD987FDDB1BFED843, p0, p1 ) != 0; } // call 0x14446B7D0
	inline bool _0x2E10519A07E5E22B( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x2E10519A07E5E22B, p0, p1, p2 ) != 0; } // call 0x14446B550
	inline void SET_FOCUS_ENTITY( const Guid & p0 ) { call::InvokeVoid( 0x70B42CF66AA5122A, p0 ); } // call 0x14446B500
	inline void _0x9666E63C9AF239FB( const Guid & p0, int p1, int p2, int p3, const Guid & p4 ) { call::InvokeVoid( 0x9666E63C9AF239FB, p0, p1, p2, p3, p4 ); } // call 0x14446B430
	inline void _0xA7FDE5C56C8ECF4A( int p0, void * p1 ) { call::InvokeVoid( 0xA7FDE5C56C8ECF4A, p0, p1 ); } // call 0x14446B3B0
	inline void _0xABADDE9E489FCD2A( int p0, void * p1 ) { call::InvokeVoid( 0xABADDE9E489FCD2A, p0, p1 ); } // call 0x14446B330
	inline void _0xD5E67457C2683A11( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xD5E67457C2683A11, p0, p1 ); } // call 0x14446B2D0
	inline bool _0xCC83D880123F409D( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xCC83D880123F409D, p0, p1 ) != 0; } // call 0x14446B240
	inline void _0x4BE4B4294A8DD724( int p0, int p1 ) { call::InvokeVoid( 0x4BE4B4294A8DD724, p0, p1 ); } // call 0x14446B230
	inline int _0x6879640220779097( int p0, int p1, void * p2, bool p3 ) { return call::Invoke<int>( 0x6879640220779097, p0, p1, p2, p3 ); } // call 0x14446B150
	inline int _0x8028CA454FC6BBFA( int p0, int p1, void * p2, bool p3 ) { return call::Invoke<int>( 0x8028CA454FC6BBFA, p0, p1, p2, p3 ); } // call 0x145E51850
	inline void _0x3B9D8736CB06CE45( bool p0, const Guid & p1 ) { call::InvokeVoid( 0x3B9D8736CB06CE45, p0, p1 ); } // call 0x14446B0E0
	inline void _0xD23A06ED14825609( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD23A06ED14825609, p0, p1 ); } // call 0x14446B070
	inline void _0x7D3B78487CB9A23B( int p0, void * p1 ) { call::InvokeVoid( 0x7D3B78487CB9A23B, p0, p1 ); } // call 0x14446AC00
	inline void _0xB01C41F816321FF0( int p0 ) { call::InvokeVoid( 0xB01C41F816321FF0, p0 ); } // call 0x14446AB90
	inline void _0xDE5C317E1F242342( int p0, int p1, int p2, const Guid & p3, const Guid & p4, int p5 ) { call::InvokeVoid( 0xDE5C317E1F242342, p0, p1, p2, p3, p4, p5 ); } // call 0x14446AB40
	inline void _0x1FC70F329BB6F5B9( int p0, int p1, int p2, const Guid & p3, int p4 ) { call::InvokeVoid( 0x1FC70F329BB6F5B9, p0, p1, p2, p3, p4 ); } // call 0x14446AAC0
	inline void _0x458EBEB961382E0A( int p0, const Guid & p1 ) { call::InvokeVoid( 0x458EBEB961382E0A, p0, p1 ); } // call 0x14446AA10
	inline void _0x8540D7475BA32A23( int p0, const Guid & p1, void * p2, void * p3, int p4, float p5, int p6 ) { call::InvokeVoid( 0x8540D7475BA32A23, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14446A950
	inline bool _0x97EEEEFD6783B02A() { return call::Invoke<int>( 0x97EEEEFD6783B02A ) != 0; } // call 0x1444F9740
	inline void _0x21A883569B05C95E( int p0 ) { call::InvokeVoid( 0x21A883569B05C95E, p0 ); } // call 0x1444F9720
	inline int _DATABINDING_ADD_DATA_BOOL_BY_HASH( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0xD1358F29436A2C51, p0, p1, p2 ); } // call 0x1458F0F70
	inline int _0x7147EE9826BD19E9( void * p0, int p1, bool p2 ) { return call::Invoke<int>( 0x7147EE9826BD19E9, p0, p1, p2 ); } // call 0x1444F93B0
	inline int _DATABINDING_ADD_DATA_CONTAINER_BY_HASH( int p0, int p1 ) { return call::Invoke<int>( 0xA4497DA86744EBCB, p0, p1 ); } // call 0x1444F93A0
	inline int _DATABINDING_ADD_DATA_CONTAINER_FROM_PATH_BY_HASH( void * p0, int p1 ) { return call::Invoke<int>( 0x8717141B28246B54, p0, p1 ); } // call 0x1444F92D0
	inline int _0xC3856A76111FE6C8( int p0, int p1, float p2 ) { return call::Invoke<int>( 0xC3856A76111FE6C8, p0, p1, p2 ); } // call 0x1444F90D0
	inline int _DATABINDING_ADD_DATA_INT_BY_HASH( int p0, int p1, int p2 ) { return call::Invoke<int>( 0x0BCAF521D9806AD8, p0, p1, p2 ); } // call 0x1458AB9D0
	inline void _0xB34477990F300C57( int p0 ) { call::InvokeVoid( 0xB34477990F300C57, p0 ); } // call 0x1444F8F80
	inline int BLIP_ADD_FOR_ENTITY( int p0, const Guid & p1, int p2, int p3, const Guid & p4, int p5 ) { return call::Invoke<int>( 0x2591839EDC08B3D0, p0, p1, p2, p3, p4, p5 ); } // call 0x1444F8DE0
	inline int _0xD25677C4A0CFEB4F( int p0, int p1, const Guid & p2, bool p3, int p4 ) { return call::Invoke<int>( 0xD25677C4A0CFEB4F, p0, p1, p2, p3, p4 ); } // call 0x1444F8D40
	inline int _0xBC36B10812F5D5B8( int p0, int p1, bool p2, bool p3 ) { return call::Invoke<int>( 0xBC36B10812F5D5B8, p0, p1, p2, p3 ); } // call 0x145BB8B20
	inline int BLIP_ADD_FOR_RADIUS( int p0, const Guid & p1, float p2, bool p3 ) { return call::Invoke<int>( 0x15C345EFBC2ED6F4, p0, p1, p2, p3 ); } // call 0x1444F8C50
	inline int _BLIP_ADD_FOR_STYLE( int p0 ) { return call::Invoke<int>( 0x3D69D139C1A6C206, p0 ); } // call 0x1444F8BF0
	inline int _BLIP_ADD_FOR_VOLUME( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x5CBBC18F5910F3AB, p0, p1, p2 ); } // call 0x145B1D700
	inline bool BLIP_ADD_MODIFIER( int p0, int p1 ) { return call::Invoke<int>( 0x40E921D099D2C9B5, p0, p1 ) != 0; } // call 0x1444F8BA0
	inline bool _BLIP_ADD_STYLE( int p0, int p1 ) { return call::Invoke<int>( 0x665C250F429D2678, p0, p1 ) != 0; } // call 0x1444F8B30
	inline int _0x5733B712B1BCAFC1( int p0 ) { return call::Invoke<int>( 0x5733B712B1BCAFC1, p0 ); } // call 0x1444F8AD0
	inline bool _0xB8122E322D15FD34( int p0, bool p1, int p2 ) { return call::Invoke<int>( 0xB8122E322D15FD34, p0, p1, p2 ) != 0; } // call 0x1444F8A80
	inline bool _0x432C7F795B63E048( int p0, bool p1, bool p2 ) { return call::Invoke<int>( 0x432C7F795B63E048, p0, p1, p2 ) != 0; } // call 0x1444F8A30
	inline bool _0x054A6C54798FC8A8( int p0, bool p1, const Guid & p2 ) { return call::Invoke<int>( 0x054A6C54798FC8A8, p0, p1, p2 ) != 0; } // call 0x1444F89D0
	inline bool BLIP_REMOVE_MODIFIER( int p0, int p1 ) { return call::Invoke<int>( 0xC2873E904FA62842, p0, p1 ) != 0; } // call 0x1444F88B0
	inline int _0x62918CED7CBC0752( int p0, const Guid & p1, int p2, int p3, int p4 ) { return call::Invoke<int>( 0x62918CED7CBC0752, p0, p1, p2, p3, p4 ); } // call 0x1444F8630
	inline bool _BLIP_SET_STYLE( int p0, int p1 ) { return call::Invoke<int>( 0x67B53D6E12269B48, p0, p1 ) != 0; } // call 0x145AAC6F0
	inline void _BLIP_SET_TEXT_BY_HASH( int p0, int p1 ) { call::InvokeVoid( 0xDDBB343E2839E45E, p0, p1 ); } // call 0x1420F47F0
	inline void _0x6D506409F43F5177( int p0, void * p1 ) { call::InvokeVoid( 0x6D506409F43F5177, p0, p1 ); } // call 0x1444F85E0
	inline void _UILOG_CLEAR_CACHED_OBJECTIVE() { call::InvokeVoid( 0xD884BE07200F2BE8 ); } // call 0x145809FA0
	inline void _0xBAD6704308D2C74C() { call::InvokeVoid( 0xBAD6704308D2C74C ); } // call 0x1444F85C0
	inline void _0xACE77ABDA781F87A() { call::InvokeVoid( 0xACE77ABDA781F87A ); } // call 0x1444F85A0
	inline bool _CLOSE_ALL_UIAPPS() { return call::Invoke<int>( 0xDCF3A5ED52848F08 ) != 0; } // call 0x1444F8570
	inline void _0x0F729B8EE9DD1766( int p0, int p1 ) { call::InvokeVoid( 0x0F729B8EE9DD1766, p0, p1 ); } // call 0x1444F8520
	inline int _0x8C811EE775562FF5( int p0, const Guid & p1, float p2, int p3, int p4, int p5, int p6 ) { return call::Invoke<int>( 0x8C811EE775562FF5, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444F8460
	inline void _ADD_FLEE_TARGET_COORDS( const Guid & p0, const Vec3 & p1, float p2 ) { call::InvokeVoid( 0x312C8DA5170E5A4B, p0, p1, p2 ); } // call 0x1444F83E0
	inline void ADD_FLEE_TARGET_PED( const Guid & p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0x7DB69A82C6DC136A, p0, p1, p2 ); } // call 0x1444F8290
	inline void _ADD_PROP_TO_MINIMAP( void * p0, float p1, float p2, int p3, int p4 ) { call::InvokeVoid( 0x57744004EC6DEFA2, p0, p1, p2, p3, p4 ); } // call 0x1444F8230
	inline bool _0x616CFD8D8EC964A1( void * p0 ) { return call::Invoke<int>( 0x616CFD8D8EC964A1, p0 ) != 0; } // call 0x1444F8220
	inline void _0xA87140F904F2F433( bool p0, int p1, int p2 ) { call::InvokeVoid( 0xA87140F904F2F433, p0, p1, p2 ); } // call 0x1444F8210
	inline void _0x652BC3636B839F7A( bool p0, int p1, int p2 ) { call::InvokeVoid( 0x652BC3636B839F7A, p0, p1, p2 ); } // call 0x1444F8200
	inline void _0xD317566F3DD50699( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xD317566F3DD50699, p0, p1, p2 ); } // call 0x145806270
	inline bool _0x51410BD04F41FE3C( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x51410BD04F41FE3C, p0, p1, p2 ) != 0; } // call 0x1444F8090
	inline void BUSYSPINNER_OFF() { call::InvokeVoid( 0xF157B2F9A70BBE46 ); } // call 0x1444F8070
	inline void _BUSYSPINNER_SET_TEXT( void * p0 ) { call::InvokeVoid( 0x33BAC61B8087328A, p0 ); } // call 0x1444F8020
	inline bool CAN_START_ITEM_INTERACTION( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x09D93418D2E643B2, p0, p1 ) != 0; } // call 0x1444F7E60
	inline bool _0xD46FFD61197283D9( int p0, float p1, float p2 ) { return call::Invoke<int>( 0xD46FFD61197283D9, p0, p1, p2 ) != 0; } // call 0x1444F7E00
	inline bool SET_BLIP_SCALE( int p0, float p1 ) { return call::Invoke<int>( 0x84D05DA82C78BBE9, p0, p1 ) != 0; } // call 0x1444F7DB0
	inline bool _0xFE7761FB8EF77B8C( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xFE7761FB8EF77B8C, p0, p1 ) != 0; } // call 0x1444F7C20
	inline bool _CLEAR_BLIP( int p0 ) { return call::Invoke<int>( 0xD1E674FEFE46D735, p0 ) != 0; } // call 0x1444F7BF0
	inline void _0xB07552FE99D2DBBD( int p0 ) { call::InvokeVoid( 0xB07552FE99D2DBBD, p0 ); } // call 0x1444F7BD0
	inline void _0x5B5F6F49EEC1A08B( int p0 ) { call::InvokeVoid( 0x5B5F6F49EEC1A08B, p0 ); } // call 0x1444F7BB0
	inline void _0xD462AAF772414BFB( int p0 ) { call::InvokeVoid( 0xD462AAF772414BFB, p0 ); } // call 0x1444F7B90
	inline void _0x0261F9CB4CC307DC( const Guid & p0 ) { call::InvokeVoid( 0x0261F9CB4CC307DC, p0 ); } // call 0x1444F7B10
	inline void _0x3A3FE635D3778266() { call::InvokeVoid( 0x3A3FE635D3778266 ); } // call 0x1444F7AF0
	inline void _0x559F02CA6A239557( const Guid & p0 ) { call::InvokeVoid( 0x559F02CA6A239557, p0 ); } // call 0x1444F7A60
	inline Guid _0xB35C06B9018A1F95( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<Guid>( 0xB35C06B9018A1F95, p0, p1, p2 ); } // call 0x1444F79C0
	inline Guid _0x32E3EBB80583BA39( const Guid & p0, bool p1, bool p2, int p3 ) { return call::Invoke<Guid>( 0x32E3EBB80583BA39, p0, p1, p2, p3 ); } // call 0x1444F7900
	inline void _0x868B9264EC2C9BAA() { call::InvokeVoid( 0x868B9264EC2C9BAA ); } // call 0x1444F78E0
	inline void TASK_CLEAR_LOOK_AT( const Guid & p0 ) { call::InvokeVoid( 0x4E646976F07FB0E2, p0 ); } // call 0x1444F7770
	inline void _0x028F05B3DB4CB0FA( int p0, int p1 ) { call::InvokeVoid( 0x028F05B3DB4CB0FA, p0, p1 ); } // call 0x1444F7740
	inline void _CLEAR_PAUSEMAP_COORDS() { call::InvokeVoid( 0xBFD357D58360B320 ); } // call 0x1444F7720
	inline void _0xE0B32438927A18FF( const Guid & p0 ) { call::InvokeVoid( 0xE0B32438927A18FF, p0 ); } // call 0x1444F76E0
	inline void _0xA3AE83F2BD1CAD11( const Guid & p0 ) { call::InvokeVoid( 0xA3AE83F2BD1CAD11, p0 ); } // call 0x1444F7690
	inline void _0xE4F44DDCE5829C34( const Guid & p0 ) { call::InvokeVoid( 0xE4F44DDCE5829C34, p0 ); } // call 0x1444F7620
	inline void CLEAR_PED_SECONDARY_TASK( const Guid & p0 ) { call::InvokeVoid( 0x06DF28F8E8931309, p0 ); } // call 0x1444F75D0
	inline void _0x73B08EDD443F0130( const Guid & p0, bool p1, void * p2, bool p3, bool p4, int p5 ) { call::InvokeVoid( 0x73B08EDD443F0130, p0, p1, p2, p3, p4, p5 ); } // call 0x1444F74C0
	inline void CLEAR_PED_TASKS_IMMEDIATELY( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x834CDF67555CB075, p0, p1, p2 ); } // call 0x141C97670
	inline void CLEAR_PED_TASKS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE9500D321E10C3ED, p0, p1 ); } // call 0x1444F7490
	inline void _0xA270090D76B26A72( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xA270090D76B26A72, p0, p1, p2 ); } // call 0x1444F7310
	inline void CLEAR_SEQUENCE_TASK( void * p0 ) { call::InvokeVoid( 0x63B77273C7BEBDD1, p0 ); } // call 0x1444F72C0
	inline void _0x8D9A217ED906DA86( const Guid & p0 ) { call::InvokeVoid( 0x8D9A217ED906DA86, p0 ); } // call 0x1444F7260
	inline void _CLEAR_VEHICLE_TASKS( const Guid & p0 ) { call::InvokeVoid( 0x7283AAD6EBE439B3, p0 ); } // call 0x145E538A0
	inline void _CLEAR_VEHICLE_TASKS_SECONDARY( const Guid & p0 ) { call::InvokeVoid( 0xF5A0B2E8145DF7E1, p0 ); } // call 0x1444F7210
	inline void _0x6C140CF048131153( const Guid & p0 ) { call::InvokeVoid( 0x6C140CF048131153, p0 ); } // call 0x145E53820
	inline void _0x147BAA06E0592E15() { call::InvokeVoid( 0x147BAA06E0592E15 ); } // call 0x1444F71F0
	inline void CLOSE_SEQUENCE_TASK( int p0 ) { call::InvokeVoid( 0x619C9F34C618D436, p0 ); } // call 0x145E537C0
	inline void _0x08C4045CB9167622( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x08C4045CB9167622, p0, p1, p2 ); } // call 0x145806260
	inline void CUFF_PED( const Guid & p0 ) { call::InvokeVoid( 0x69182E8B867EFC85, p0 ); } // call 0x1444F71C0
	inline bool _0x4EDCD7C29AFBD6F0( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x4EDCD7C29AFBD6F0, p0, p1 ) != 0; } // call 0x1444F7160
	inline void _0xDCDA5E7A5BF07361( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDCDA5E7A5BF07361, p0, p1 ); } // call 0x1444F70A0
	inline bool DOES_BLIP_EXIST( int p0 ) { return call::Invoke<int>( 0xBF7F4C4E327D05E8, p0 ) != 0; } // call 0x1420F47A0
	inline bool DOES_STREAMED_TXD_EXIST( void * p0 ) { return call::Invoke<int>( 0x883D2D2F45FE9C4D, p0 ) != 0; } // call 0x1444F7040
	inline bool _0xCF71285B5BAF0D63( int p0 ) { return call::Invoke<int>( 0xCF71285B5BAF0D63, p0 ) != 0; } // call 0x1444F7030
	inline bool _0x8BA6C1B45C849525( int p0 ) { return call::Invoke<int>( 0x8BA6C1B45C849525, p0 ) != 0; } // call 0x1444F7020
	inline bool _0xD1ACB47F05307118( void * p0 ) { return call::Invoke<int>( 0xD1ACB47F05307118, p0 ) != 0; } // call 0x1444F7000
	inline void _0xED711D804A7D349C( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xED711D804A7D349C, p0, p1 ); } // call 0x1444F6FB0
	inline void _0x105C32C8D8DF39C0() { call::InvokeVoid( 0x105C32C8D8DF39C0 ); } // call 0x145F183D0
	inline void _0xBFB78EEC4A400596( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBFB78EEC4A400596, p0, p1 ); } // call 0x1444F6F20
	inline void _0x6F9534D741E19A55( const Guid & p0, bool p1, const Guid & p2 ) { call::InvokeVoid( 0x6F9534D741E19A55, p0, p1, p2 ); } // call 0x145E536B0
	inline void _0xB9045DB19E7155F4( int p0, void * p1, int p2, bool p3, const Guid & p4 ) { call::InvokeVoid( 0xB9045DB19E7155F4, p0, p1, p2, p3, p4 ); } // call 0x1444F6EA0
	inline void _0x926CFE74D7BCB3C4( int p0, int p1, int p2, int p3, const Guid & p4 ) { call::InvokeVoid( 0x926CFE74D7BCB3C4, p0, p1, p2, p3, p4 ); } // call 0x1444F6E70
	inline void _0x55339FB1850FFF68( int p0, int p1, int p2, int p3, const Guid & p4 ) { call::InvokeVoid( 0x55339FB1850FFF68, p0, p1, p2, p3, p4 ); } // call 0x1444F6E40
	inline void _0xE16D7CEF323886E4( int p0, int p1, int p2, int p3, const Guid & p4 ) { call::InvokeVoid( 0xE16D7CEF323886E4, p0, p1, p2, p3, p4 ); } // call 0x1444F6E10
	inline void _0x17CA47EA4F65C03E( int p0, int p1, int p2, int p3, const Guid & p4 ) { call::InvokeVoid( 0x17CA47EA4F65C03E, p0, p1, p2, p3, p4 ); } // call 0x1444F6DE0
	inline void _0xD4675837367FB7A5( int p0, int p1, int p2, int p3, const Guid & p4 ) { call::InvokeVoid( 0xD4675837367FB7A5, p0, p1, p2, p3, p4 ); } // call 0x1444F6CE0
	inline void _0x7615D0A185F4B2AC( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x7615D0A185F4B2AC, p0, p1 ); } // call 0x1444F6BA0
	inline void _0xAE525813EE9C9927( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xAE525813EE9C9927, p0, p1 ); } // call 0x1444F6A50
	inline void _0x6BE8C71E50E68923( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x6BE8C71E50E68923, p0, p1 ); } // call 0x1444F6910
	inline void _0xEDAA64445FAD9F75( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xEDAA64445FAD9F75, p0, p1 ); } // call 0x1444F67C0
	inline bool _0x7AE4A5CBB10B55CC( const Guid & p0 ) { return call::Invoke<int>( 0x7AE4A5CBB10B55CC, p0 ) != 0; } // call 0x1444F6750
	inline bool _0x424322D68CD4480D( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x424322D68CD4480D, p0, p1 ) != 0; } // call 0x1444F66C0
	inline void _0x17B3E5EBDB922FB6( int p0, void * p1, const Guid & p2, void * p3, int p4, void * p5, int p6, void * p7, int p8, const Guid & p9, int p10 ) { call::InvokeVoid( 0x17B3E5EBDB922FB6, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x1444F6650
	inline int GET_ACTIVE_VEHICLE_MISSION_TYPE( const Guid & p0 ) { return call::Invoke<int>( 0x1A12B354ACB51459, p0 ); } // call 0x1444F6480
	inline Vec3 _GET_WAYPOINT_COORDS() { return call::Invoke<Vec3>( 0x3C0878C4D64CF2F8 ); } // call 0x1444F6450
	inline void * _0x5448A7292CE1DA13() { return call::Invoke<void *>( 0x5448A7292CE1DA13 ); } // call 0x1420F4640
	inline int _0x3675FB4DB9B0380F( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x3675FB4DB9B0380F, p0, p1, p2 ); } // call 0x1444F63C0
	inline Vec3 GET_BLIP_COORDS( int p0 ) { return call::Invoke<Vec3>( 0x684259FCDFE3CE68, p0 ); } // call 0x145E53670
	inline int _0xC6FC12853E50A12C( const Guid & p0 ) { return call::Invoke<int>( 0xC6FC12853E50A12C, p0 ); } // call 0x1444F6330
	inline void _GET_COLOR_FROM_NAME( int p0, void * p1, void * p2, void * p3, void * p4 ) { call::InvokeVoid( 0x05064E36467E22D2, p0, p1, p2, p3, p4 ); } // call 0x1444F62B0
	inline int _0x3CC4FD795B03AF0A( const Guid & p0 ) { return call::Invoke<int>( 0x3CC4FD795B03AF0A, p0 ); } // call 0x1444F6250
	inline int _GET_HOLD_TO_REEL_SETTING_ENABLED() { return call::Invoke<int>( 0x705AD601A6AD205C ); } // call 0x1444F6240
	inline bool _0xC0DFB7B3685F237B( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xC0DFB7B3685F237B, p0, p1 ) != 0; } // call 0x1444F61E0
	inline int GET_HUD_SCREEN_POSITION_FROM_WORLD_POSITION( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x710EF4BD4C637E9D, p0, p1, p2 ); } // call 0x141A4B760
	inline int _0x083361F73537FD2C( const Guid & p0 ) { return call::Invoke<int>( 0x083361F73537FD2C, p0 ); } // call 0x1444F6190
	inline bool _0x3822B391DCEA772F( const Guid & p0, const Guid & p1, bool p2 ) { return call::Invoke<int>( 0x3822B391DCEA772F, p0, p1, p2 ) != 0; } // call 0x1444F6110
	inline bool GET_IS_CARRIABLE_ENTITY( const Guid & p0 ) { return call::Invoke<int>( 0xBC363069F33018D4, p0 ) != 0; } // call 0x1444F60D0
	inline bool _0xAF1BDB6B235E0019() { return call::Invoke<int>( 0xAF1BDB6B235E0019 ) != 0; } // call 0x145E53650
	inline bool _0xBF5E0AC0FB7E20F1( const Guid & p0 ) { return call::Invoke<int>( 0xBF5E0AC0FB7E20F1, p0 ) != 0; } // call 0x1444F6070
	inline bool _0x4D0BFDB9EB2EF3F4() { return call::Invoke<int>( 0x4D0BFDB9EB2EF3F4 ) != 0; } // call 0x1444F6040
	inline bool _0xBFCFFA7EB291CB6F() { return call::Invoke<int>( 0xBFCFFA7EB291CB6F ) != 0; } // call 0x1444F6020
	inline bool _0x4DD86ACDC0807F1A() { return call::Invoke<int>( 0x4DD86ACDC0807F1A ) != 0; } // call 0x1444F5FF0
	inline bool _0xA190A50FF5C54423() { return call::Invoke<int>( 0xA190A50FF5C54423 ) != 0; } // call 0x1444F5FC0
	inline bool _0xD6634C05C27530A1() { return call::Invoke<int>( 0xD6634C05C27530A1 ) != 0; } // call 0x1444F5F90
	inline bool _0x142630B569C4048E() { return call::Invoke<int>( 0x142630B569C4048E ) != 0; } // call 0x1444F5F70
	inline bool _0x11C1D3EABE30EAC3() { return call::Invoke<int>( 0x11C1D3EABE30EAC3 ) != 0; } // call 0x1444F5F50
	inline bool GET_IS_TASK_ACTIVE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x3855BEAA4F89FCCE, p0, p1 ) != 0; } // call 0x1420F4600
	inline bool _0xADC73992A7F4D4D9() { return call::Invoke<int>( 0xADC73992A7F4D4D9 ) != 0; } // call 0x1444F5F30
	inline bool _0xD3F95347D3DD9734( int p0 ) { return call::Invoke<int>( 0xD3F95347D3DD9734, p0 ) != 0; } // call 0x1444F5F00
	inline int _0x8E62ADF720093A6E( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x8E62ADF720093A6E, p0, p1 ); } // call 0x1444F5E60
	inline int GET_ITEM_INTERACTION_ITEM_ID( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x442FF77C7FBBDA3B, p0, p1 ); } // call 0x145E535C0
	inline int _0x31226DE2E6DC2476( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x31226DE2E6DC2476, p0, p1 ); } // call 0x1444F5DC0
	inline Guid _GET_ITEM_INTERACTION_ENTITY_FROM_PED( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x58EB2497FA5FEFF1, p0, p1 ); } // call 0x1444F5C60
	inline int GET_ITEM_INTERACTION_STATE( const Guid & p0 ) { return call::Invoke<int>( 0x390A1492955C235D, p0 ); } // call 0x1444F5BC0
	inline bool _0x5680856F01EE7C7F( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x5680856F01EE7C7F, p0, p1 ) != 0; } // call 0x1444F5AF0
	inline int _0x7B1CA18912F391E0( const Guid & p0 ) { return call::Invoke<int>( 0x7B1CA18912F391E0, p0 ); } // call 0x1444F5A50
	inline int _0x333B03B7D4BE2E66( int p0, int p1 ) { return call::Invoke<int>( 0x333B03B7D4BE2E66, p0, p1 ); } // call 0x1413905E0
	inline int GET_NAVMESH_ROUTE_DISTANCE_REMAINING( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x238B29D2390A3F43, p0, p1, p2 ); } // call 0x1444F5990
	inline int GET_NAVMESH_ROUTE_RESULT( const Guid & p0 ) { return call::Invoke<int>( 0xC7D5F0579CD17CE0, p0 ); } // call 0x1444F5920
	inline int _0x5EBD4F93250CD485( const Guid & p0 ) { return call::Invoke<int>( 0x5EBD4F93250CD485, p0 ); } // call 0x1420F45B0
	inline void * _0xD74DEAB640ACE9DC( const Guid & p0 ) { return call::Invoke<void *>( 0xD74DEAB640ACE9DC, p0 ); } // call 0x1444F58D0
	inline Guid _0x20B4D7A044EE231D( const Guid & p0 ) { return call::Invoke<Guid>( 0x20B4D7A044EE231D, p0 ); } // call 0x141288090
	inline float GET_PED_DESIRED_MOVE_BLEND_RATIO( const Guid & p0 ) { return call::Invoke<float>( 0x357AEC127AE82B59, p0 ); } // call 0x1444F5840
	inline Guid _0xBE6D5ABED21E81D5( const Guid & p0, bool p1 ) { return call::Invoke<Guid>( 0xBE6D5ABED21E81D5, p0, p1 ); } // call 0x1444F56F0
	inline void _0x85C1827BF34DD7A0( void * p0, void * p1, void * p2, void * p3, const Guid & p4, const Guid & p5 ) { call::InvokeVoid( 0x85C1827BF34DD7A0, p0, p1, p2, p3, p4, p5 ); } // call 0x1444F5130
	inline int GET_SCRIPT_TASK_STATUS( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x79CD772A880E4147, p0, p1 ); } // call 0x1444F5070
	inline Vec3 GET_SCRIPTED_COVER_POINT_COORDS( int p0 ) { return call::Invoke<Vec3>( 0x03D5C17AA6B5EFD7, p0 ); } // call 0x1444F5020
	inline int _0xC76D69C0D24A8814( int p0 ) { return call::Invoke<int>( 0xC76D69C0D24A8814, p0 ); } // call 0x1444F4F90
	inline int GET_SEQUENCE_PROGRESS( const Guid & p0 ) { return call::Invoke<int>( 0x01E1CACCFF56FEF3, p0 ); } // call 0x1444F4F10
	inline int _0xF5680C120E9A5A0A( int p0 ) { return call::Invoke<int>( 0xF5680C120E9A5A0A, p0 ); } // call 0x1444F4F00
	inline void * _0x6F0BCBDE39C5E783( int p0, int p1, int p2 ) { return call::Invoke<void *>( 0x6F0BCBDE39C5E783, p0, p1, p2 ); } // call 0x1444F4EE0
	inline bool _GET_TASK_COMBAT_READY_TO_SHOOT( const Guid & p0 ) { return call::Invoke<int>( 0xE26C9985A159AA0F, p0 ) != 0; } // call 0x1444F4E40
	inline int _0x4A9663B789EF56CA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x4A9663B789EF56CA, p0, p1 ); } // call 0x1444F4DC0
	inline void _0x24871E0CADE84849( const Guid & p0, int p1, int p2, int p3, float p4 ) { call::InvokeVoid( 0x24871E0CADE84849, p0, p1, p2, p3, p4 ); } // call 0x1444F4C80
	inline void _0x4FC294013F87E677( const Guid & p0, void * p1, void * p2, int p3 ) { call::InvokeVoid( 0x4FC294013F87E677, p0, p1, p2, p3 ); } // call 0x1444F4B60
	inline bool _HAS_REQUESTED_CARRIABLE_CONFIG_LOADED( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x7B5833A6470AD5C0, p0, p1 ) != 0; } // call 0x1444F4AD0
	inline bool _0xEBE966D91E204ECA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xEBE966D91E204ECA, p0, p1 ) != 0; } // call 0x1444F4A60
	inline bool _0x1D6795A831C2BBC8( const Guid & p0, void * p1, void * p2, int p3 ) { return call::Invoke<int>( 0x1D6795A831C2BBC8, p0, p1, p2, p3 ) != 0; } // call 0x1444F4A00
	inline bool _0xB178F8B7600A064D( const Guid & p0 ) { return call::Invoke<int>( 0xB178F8B7600A064D, p0 ) != 0; } // call 0x14192B180
	inline bool HAS_STREAMED_TXD_LOADED( void * p0 ) { return call::Invoke<int>( 0xEAF6001B418DA6E2, p0 ) != 0; } // call 0x1444F4960
	inline bool _HAS_THIS_CUTSCENE_LOADED( void * p0 ) { return call::Invoke<int>( 0xCBEFB608075B7A5B, p0 ) != 0; } // call 0x1444F4950
	inline void _0xD508CB8181F36F94( void * p0, void * p1, int p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0xD508CB8181F36F94, p0, p1, p2, p3, p4, p5 ); } // call 0x1444F48C0
	inline void _0x3D12B03B73A11760( void * p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x3D12B03B73A11760, p0, p1, p2, p3, p4 ); } // call 0x1444F4860
	inline bool _IS_BLIP_ATTACHED_TO_ANY_ENTITY( int p0 ) { return call::Invoke<int>( 0x7072A1E116098987, p0 ) != 0; } // call 0x1444F4820
	inline bool _0xB3B4C0C5D125F2C1( const Guid & p0 ) { return call::Invoke<int>( 0xB3B4C0C5D125F2C1, p0 ) != 0; } // call 0x1444F4790
	inline bool _0xAE3B9966F92561B0( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xAE3B9966F92561B0, p0, p1, p2 ) != 0; } // call 0x1444F4770
	inline bool _0x1232269F0A2039BD( const Guid & p0 ) { return call::Invoke<int>( 0x1232269F0A2039BD, p0 ) != 0; } // call 0x1444F46F0
	inline bool _0x28F0B909D4C23165( const Guid & p0 ) { return call::Invoke<int>( 0x28F0B909D4C23165, p0 ) != 0; } // call 0x1444F4670
	inline bool _0x850F4949D168964B( const Guid & p0 ) { return call::Invoke<int>( 0x850F4949D168964B, p0 ) != 0; } // call 0x1444F45F0
	inline bool BUSYSPINNER_IS_ON() { return call::Invoke<int>( 0x209EC5DE7DC4084E ) != 0; } // call 0x1444F45D0
	inline bool _IS_LOCATION_REVEALED_IN_FOW_AREA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x7F9AA9034D23A7FB, p0, p1 ) != 0; } // call 0x141713380
	inline bool _0xE990B8F8DBC86F4F( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xE990B8F8DBC86F4F, p0, p1 ) != 0; } // call 0x1444F44A0
	inline bool _0xDDA4BF37298E2A5D( const Guid & p0 ) { return call::Invoke<int>( 0xDDA4BF37298E2A5D, p0 ) != 0; } // call 0x1444F4420
	inline bool _0xCB6DC38CD04024A4( const Guid & p0 ) { return call::Invoke<int>( 0xCB6DC38CD04024A4, p0 ) != 0; } // call 0x1444F4380
	inline bool _0xDEE7A3A2EA5A5AD9( const Guid & p0 ) { return call::Invoke<int>( 0xDEE7A3A2EA5A5AD9, p0 ) != 0; } // call 0x1444F4310
	inline bool _0xFC24FC11F934CD75() { return call::Invoke<int>( 0xFC24FC11F934CD75 ) != 0; } // call 0x1420F4590
	inline bool _0xAE84EAB9CE6D3355( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xAE84EAB9CE6D3355, p0, p1 ) != 0; } // call 0x1444F42A0
	inline bool _0xB9F2DF547214DCD0( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xB9F2DF547214DCD0, p0, p1 ) != 0; } // call 0x1444F4230
	inline bool IS_MOVE_BLEND_RATIO_RUNNING( float p0 ) { return call::Invoke<int>( 0xFE6656C62B279C93, p0 ) != 0; } // call 0x140B8DFA0
	inline bool IS_MOVE_BLEND_RATIO_SPRINTING( float p0 ) { return call::Invoke<int>( 0x0567EB1DDB5D528B, p0 ) != 0; } // call 0x1401EE770
	inline bool _IS_PED_ARRESTING_ANY_PED( const Guid & p0 ) { return call::Invoke<int>( 0x2AD242DA563387A9, p0 ) != 0; } // call 0x1444F41F0
	inline int IS_PED_BEING_ARRESTED( const Guid & p0 ) { return call::Invoke<int>( 0xBA0129776F5F60C5, p0 ); } // inline, always 0
	inline int _0x72E5B1FD17513080( const Guid & p0 ) { return call::Invoke<int>( 0x72E5B1FD17513080, p0 ); } // inline, always 0
	inline bool IS_PED_CUFFED( const Guid & p0 ) { return call::Invoke<int>( 0x436EF97A8B1AA64C, p0 ) != 0; } // call 0x1444F41C0
	inline bool IS_PED_GETTING_UP( const Guid & p0 ) { return call::Invoke<int>( 0x0D0FF113D58B1E2A, p0 ) != 0; } // call 0x145E53590
	inline bool IS_PED_IN_WRITHE( const Guid & p0 ) { return call::Invoke<int>( 0xD91829BF21492ADE, p0 ) != 0; } // call 0x1444F4190
	inline bool _IS_PED_LOOKING_AT_COORD( const Guid & p0, const Vec3 & p1, float p2 ) { return call::Invoke<int>( 0x1C090F3BAF70AFAC, p0, p1, p2 ) != 0; } // call 0x1444F40E0
	inline bool _0x715BFA1C508041A0( const Guid & p0 ) { return call::Invoke<int>( 0x715BFA1C508041A0, p0 ) != 0; } // call 0x145E53540
	inline bool _0xB5664A396CABC709( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xB5664A396CABC709, p0, p1 ) != 0; } // call 0x1444F4010
	inline bool IS_PED_RUNNING_TASK_ITEM_INTERACTION( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x0742F4121381B7F0, p0, p1 ) != 0; } // call 0x1420F44F0
	inline bool IS_PED_STILL( const Guid & p0 ) { return call::Invoke<int>( 0x1070FE7F53D6DAC1, p0 ) != 0; } // call 0x14173AA90
	inline bool IS_PED_WALKING( const Guid & p0 ) { return call::Invoke<int>( 0xD464F8E521B3E7B4, p0 ) != 0; } // call 0x1420F44C0
	inline bool _0xB8E5B1CB4CD9C024( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xB8E5B1CB4CD9C024, p0, p1, p2 ) != 0; } // call 0x145E533A0
	inline bool _0x9F0E5AAAC37EC2B4( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<int>( 0x9F0E5AAAC37EC2B4, p0, p1, p2 ) != 0; } // call 0x1444F3EF0
	inline bool _0x3F6D1CC3BE72B720() { return call::Invoke<int>( 0x3F6D1CC3BE72B720 ) != 0; } // call 0x14183FAB0
	inline bool _0xFC1AC7DA6AC6BC36() { return call::Invoke<int>( 0xFC1AC7DA6AC6BC36 ) != 0; } // call 0x145E53370
	inline bool _0xB574C7AA735A086D( const Guid & p0 ) { return call::Invoke<int>( 0xB574C7AA735A086D, p0 ) != 0; } // call 0x1444F3E60
	inline bool _0x43C713462465671F( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x43C713462465671F, p0, p1 ) != 0; } // call 0x1444F3C60
	inline bool _0x684CDB00D4E6FA8F( const Guid & p0 ) { return call::Invoke<int>( 0x684CDB00D4E6FA8F, p0 ) != 0; } // call 0x1444F3B90
	inline bool _0x3A8E5347150E48E1( const Guid & p0 ) { return call::Invoke<int>( 0x3A8E5347150E48E1, p0 ) != 0; } // call 0x1444F3B00
	inline bool _0x12AA8DACC19C47DC( const Guid & p0 ) { return call::Invoke<int>( 0x12AA8DACC19C47DC, p0 ) != 0; } // call 0x1444F3A90
	inline bool IS_WAYPOINT_ACTIVE() { return call::Invoke<int>( 0x3954A11BDFD4E440 ) != 0; } // call 0x140D8A740
	inline bool _0xF8BC94CEA4A8CD35( const Guid & p0 ) { return call::Invoke<int>( 0xF8BC94CEA4A8CD35, p0 ) != 0; } // call 0x1444F3A40
	inline bool _0x744F16C49CD74411( const Guid & p0 ) { return call::Invoke<int>( 0x744F16C49CD74411, p0 ) != 0; } // call 0x1444F39F0
	inline bool _0x9F46BFABE7E1C7B9( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x9F46BFABE7E1C7B9, p0, p1 ) != 0; } // call 0x1444F3930
	inline bool _0xEBAC5302B9E1929D( const Guid & p0 ) { return call::Invoke<int>( 0xEBAC5302B9E1929D, p0 ) != 0; } // call 0x1444F38F0
	inline bool _0x5697258FFD8CB9AF( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x5697258FFD8CB9AF, p0, p1 ) != 0; } // call 0x1444F3870
	inline bool _0x7CB0E71ADB135764( const Guid & p0 ) { return call::Invoke<int>( 0x7CB0E71ADB135764, p0 ) != 0; } // call 0x1444F3810
	inline void _0xB6B00B5C2A0CCECA( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB6B00B5C2A0CCECA, p0, p1 ); } // call 0x1444F37A0
	inline int _0x5D521227FB0FD2B6( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x5D521227FB0FD2B6, p0, p1, p2, p3 ); } // call 0x1444F3640
	inline void _0x95FBCAB45144FE29( const Guid & p0 ) { call::InvokeVoid( 0x95FBCAB45144FE29, p0 ); } // call 0x1444F35D0
	inline void MAKE_OBJECT_NOT_CARRIABLE( const Guid & p0 ) { call::InvokeVoid( 0xD6F67CB29840312D, p0 ); } // call 0x1444F3570
	inline void SET_STREAMED_TXD_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0x089D534D7DCD0C82, p0 ); } // call 0x1444F34E0
	inline void _0x22A0B8AD97FCFB23( void * p0 ) { call::InvokeVoid( 0x22A0B8AD97FCFB23, p0 ); } // call 0x1444F2EE0
	inline void _0xAD4B41008393E020( int p0 ) { call::InvokeVoid( 0xAD4B41008393E020, p0 ); } // call 0x1458485B0
	inline void _0x99E3B31A96BBCDB7( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x99E3B31A96BBCDB7, p0, p1, p2 ); } // call 0x1444F2E80
	inline void OPEN_SEQUENCE_TASK( void * p0 ) { call::InvokeVoid( 0xD9461ED4177AB5BC, p0 ); } // call 0x145B6DB80
	inline void _0xF121C1B254B9E9A0( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF121C1B254B9E9A0, p0, p1 ); } // call 0x1444F2E00
	inline bool IS_PED_RUNNING( const Guid & p0 ) { return call::Invoke<int>( 0xE890D75D3AD79003, p0 ) != 0; } // call 0x1420F4490
	inline bool IS_PED_SPRINTING( const Guid & p0 ) { return call::Invoke<int>( 0xD3F03E97A81BA832, p0 ) != 0; } // call 0x1420F4420
	inline bool IS_PED_STRAFING( const Guid & p0 ) { return call::Invoke<int>( 0xD21B81F61BA480DD, p0 ) != 0; } // call 0x1420F43F0
	inline void PLAY_ENTITY_SCRIPTED_ANIM( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xB818030E885E113A, p0, p1 ); } // call 0x1444F2930
	inline int _0xC3D88B09FDB62E69( void * p0 ) { return call::Invoke<int>( 0xC3D88B09FDB62E69, p0 ); } // call 0x1444F2860
	inline int _0xE03ED5F3CF89BE78( void * p0 ) { return call::Invoke<int>( 0xE03ED5F3CF89BE78, p0 ); } // call 0x1444F2790
	inline int _0x9E6D7DBA958A3325( void * p0 ) { return call::Invoke<int>( 0x9E6D7DBA958A3325, p0 ); } // call 0x1444F2720
	inline int _0x4D217EB6E757EA26( void * p0 ) { return call::Invoke<int>( 0x4D217EB6E757EA26, p0 ); } // call 0x1444F2650
	inline int _0x808D0C83BECE7ACE( void * p0 ) { return call::Invoke<int>( 0x808D0C83BECE7ACE, p0 ); } // call 0x145A40EF0
	inline int _0x8087DCA1216118D5( void * p0 ) { return call::Invoke<int>( 0x8087DCA1216118D5, p0 ); } // call 0x1444F2580
	inline int _0x5E66DD02E54CC35C( void * p0 ) { return call::Invoke<int>( 0x5E66DD02E54CC35C, p0 ); } // call 0x1444F24B0
	inline int _0x980649006A81A193( void * p0 ) { return call::Invoke<int>( 0x980649006A81A193, p0 ); } // call 0x1444F23E0
	inline int _0xBA7724030088670D( void * p0 ) { return call::Invoke<int>( 0xBA7724030088670D, p0 ); } // call 0x145A50840
	inline int _0xDEC439A6D9502CAB( void * p0 ) { return call::Invoke<int>( 0xDEC439A6D9502CAB, p0 ); } // call 0x1444F2310
	inline void _0x2DD645A598C57886( const Guid & p0, const Guid & p1, void * p2, bool p3 ) { call::InvokeVoid( 0x2DD645A598C57886, p0, p1, p2, p3 ); } // call 0x1444F22A0
	inline void _0xCB94482DD1E29278( const Guid & p0, const Guid & p1, void * p2, bool p3 ) { call::InvokeVoid( 0xCB94482DD1E29278, p0, p1, p2, p3 ); } // call 0x1444F20F0
	inline void _0x14EE85DCABFB012E( void * p0, int p1 ) { call::InvokeVoid( 0x14EE85DCABFB012E, p0, p1 ); } // call 0x141B91CA0
	inline void _CLEAR_PED_TASKS_IMMEDIATELY( const Guid & p0 ) { call::InvokeVoid( 0x8A0947B3918CD635, p0 ); } // call 0x1444F2040
	inline void _0x586E9365017189CF( int p0, void * p1 ) { call::InvokeVoid( 0x586E9365017189CF, p0, p1 ); } // call 0x145AFA270
	inline void _0xC1E34A625065B4E0( void * p0, void * p1 ) { call::InvokeVoid( 0xC1E34A625065B4E0, p0, p1 ); } // call 0x1444F1FF0
	inline void REMOVE_BLIP( void * p0 ) { call::InvokeVoid( 0xB8555AB50D3C3625, p0 ); } // call 0x145E53300
	inline void REMOVE_COVER_POINT( int p0 ) { call::InvokeVoid( 0xC276E8EA51D7836D, p0 ); } // call 0x1444F1FC0
	inline void _0x88FE6F8BBBDA6E46( int p0 ) { call::InvokeVoid( 0x88FE6F8BBBDA6E46, p0 ); } // call 0x1444F1FA0
	inline void _REMOVE_PROP_FROM_MINIMAP( void * p0 ) { call::InvokeVoid( 0x5DD14C111FA80156, p0 ); } // call 0x1444F1F70
	inline void _0x754907DB6142CB6A( const Guid & p0 ) { call::InvokeVoid( 0x754907DB6142CB6A, p0 ); } // call 0x1444F1F30
	inline void _0x568CC7DB2DA2B00B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x568CC7DB2DA2B00B, p0, p1 ); } // call 0x1444F1EE0
	inline void _0x56E97964CDFBF2A6( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x56E97964CDFBF2A6, p0, p1 ); } // call 0x1444F1E50
	inline void _REQUEST_CARRIABLE_CONFIG( int p0, const Guid & p1 ) { call::InvokeVoid( 0xB91E61D3008BA4FC, p0, p1 ); } // call 0x1444F1DD0
	inline void _0x7732FA1794976637( const Guid & p0, const Guid & p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x7732FA1794976637, p0, p1, p2, p3, p4 ); } // call 0x1444F1D40
	inline void _0x8618285D86AEC909( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8618285D86AEC909, p0, p1 ); } // call 0x1444F1CE0
	inline void REQUEST_STREAMED_TXD( void * p0 ) { call::InvokeVoid( 0x4B9BA7B224E42F80, p0 ); } // call 0x145B97940
	inline bool _0x12066AC5987D965F( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x12066AC5987D965F, p0, p1, p2 ) != 0; } // call 0x1444F1BB0
	inline void * _0xBD5AB7AE2F0DABE6( void * p0, void * p1, int p2 ) { return call::Invoke<void *>( 0xBD5AB7AE2F0DABE6, p0, p1, p2 ); } // call 0x1444F14C0
	inline void _0x753BCCE42C0D4080() { call::InvokeVoid( 0x753BCCE42C0D4080 ); } // call 0x1444F14A0
	inline void _0xA880E58B7A250B3F() { call::InvokeVoid( 0xA880E58B7A250B3F ); } // call 0x1444F1440
	inline void RESET_MINIMAP_FOW( int p0 ) { call::InvokeVoid( 0x9388A28D14C34CC7, p0 ); } // call 0x1444F1420
	inline void _0x4670BDA1B8A2937B() { call::InvokeVoid( 0x4670BDA1B8A2937B ); } // call 0x1444F1400
	inline bool _0xFC28595CA0088AF6( const Guid & p0, const Guid & p1, void * p2 ) { return call::Invoke<int>( 0xFC28595CA0088AF6, p0, p1, p2 ) != 0; } // call 0x1444EF440
	inline void SET_MINIMAP_FOW_REVEAL_COORDINATE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA99134918CCB7BFD, p0, p1 ); } // call 0x1444EF400
	inline void _0xD914996C71387FF6( int p0, int p1 ) { call::InvokeVoid( 0xD914996C71387FF6, p0, p1 ); } // call 0x1444EF3C0
	inline void _0x5A802FD298FC7A2C( int p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x5A802FD298FC7A2C, p0, p1, p2, p3 ); } // call 0x1444EF360
	inline void _0xF55FE44ED5868091( float p0 ) { call::InvokeVoid( 0xF55FE44ED5868091, p0 ); } // call 0x1444EF330
	inline void _0x1B95E258670B3C14( bool p0 ) { call::InvokeVoid( 0x1B95E258670B3C14, p0 ); } // call 0x1444EF310
	inline void _0xC153EA3E71DE8BD8( bool p0 ) { call::InvokeVoid( 0xC153EA3E71DE8BD8, p0 ); } // call 0x1458FB030
	inline void _0x2DC925CBECF754D5( int p0 ) { call::InvokeVoid( 0x2DC925CBECF754D5, p0 ); } // call 0x1444EF280
	inline void SET_BLIP_NAME_TO_PLAYER_NAME( int p0, void * p1 ) { call::InvokeVoid( 0xE43D4BA6F6C22A5C, p0, p1 ); } // call 0x1444EF1C0
	inline void SET_BLIP_SPRITE( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xF812ADA38B08B2CD, p0, p1, p2 ); } // call 0x141544690
	inline void _0xB055034BCD00FCF6( int p0, bool p1 ) { call::InvokeVoid( 0xB055034BCD00FCF6, p0, p1 ); } // call 0x141A1B420
	inline void _0x81713D36EB4F689D( int p0 ) { call::InvokeVoid( 0x81713D36EB4F689D, p0 ); } // call 0x1444EF1A0
	inline void _0xD06D42772CD2D365( int p0 ) { call::InvokeVoid( 0xD06D42772CD2D365, p0 ); } // call 0x1444EF180
	inline void _0x100DBD1AE690A29E( const Guid & p0, float p1 ) { call::InvokeVoid( 0x100DBD1AE690A29E, p0, p1 ); } // call 0x1444EF130
	inline void _SET_BLIP_TYPE_ENABLED( int p0, bool p1 ) { call::InvokeVoid( 0xF2E464A4CC623307, p0, p1 ); } // call 0x1444EF100
	inline void _0x32EE013EC1515AEE() { call::InvokeVoid( 0x32EE013EC1515AEE ); } // inline
	inline void _SET_MINIMAP_ZONE( int p0 ) { call::InvokeVoid( 0x439336FF59A81362, p0 ); } // call 0x1444EF0A0
	inline void _0x9477CE7F7543E254( int p0 ) { call::InvokeVoid( 0x9477CE7F7543E254, p0 ); } // call 0x1444EF080
	inline void _0x4CEC6D72819958AA( int p0 ) { call::InvokeVoid( 0x4CEC6D72819958AA, p0 ); } // call 0x1444EF060
	inline void _0x40E8B892FB88FC97( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x40E8B892FB88FC97, p0, p1, p2 ); } // call 0x1444EEFF0
	inline void SET_DRIVE_TASK_CRUISE_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0x82CE26F7A3647B42, p0, p1 ); } // call 0x1444EEF40
	inline void SET_DRIVE_TASK_DRIVING_STYLE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x827750982531E41C, p0, p1 ); } // call 0x1420F4370
	inline void SET_DRIVE_TASK_MAX_CRUISE_SPEED( const Guid & p0 ) { call::InvokeVoid( 0x460F48B9BFB5A556, p0 ); } // inline
	inline void _0x4CA70A8B038A94FB( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x4CA70A8B038A94FB, p0, p1 ); } // call 0x1444EEEB0
	inline void _0x85DB40816CF87C8E( void * p0 ) { call::InvokeVoid( 0x85DB40816CF87C8E, p0 ); } // call 0x1444EEE80
	inline void _0x21B3BCF476A90367( const Guid & p0, int p1 ) { call::InvokeVoid( 0x21B3BCF476A90367, p0, p1 ); } // call 0x1444EED30
	inline void _0x2C6E0E183E98C78F( int p0 ) { call::InvokeVoid( 0x2C6E0E183E98C78F, p0 ); } // call 0x1444EED10
	inline void _0x738FA490DB1C35C1( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x738FA490DB1C35C1, p0, p1 ); } // call 0x1444EEB20
	inline void _0xC2E08EC7A087E958( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xC2E08EC7A087E958, p0, p1 ); } // call 0x1420F42E0
	inline void _0xAD1D7BF5EC838174( bool p0 ) { call::InvokeVoid( 0xAD1D7BF5EC838174, p0 ); } // call 0x145F183B0
	inline void _0xA0F0F71565FF603E( void * p0 ) { call::InvokeVoid( 0xA0F0F71565FF603E, p0 ); } // call 0x1444EEB00
	inline void _0x54D905CE96338FCF( const Guid & p0, bool p1, float p2, const Guid & p3, const Guid & p4, float p5, float p6 ) { call::InvokeVoid( 0x54D905CE96338FCF, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444EE800
	inline void _0xC4FFB93352332618( const Guid & p0, float p1 ) { call::InvokeVoid( 0xC4FFB93352332618, p0, p1 ); } // call 0x1444EE7A0
	inline void _0xE94D8ED728CDA515( const Guid & p0, float p1 ) { call::InvokeVoid( 0xE94D8ED728CDA515, p0, p1 ); } // call 0x1444EE660
	inline void _0x1003CB0EF3DBFA1A( const Guid & p0, float p1 ) { call::InvokeVoid( 0x1003CB0EF3DBFA1A, p0, p1 ); } // call 0x1444EE5C0
	inline void _0x004EEA922F2370BD( const Guid & p0, float p1 ) { call::InvokeVoid( 0x004EEA922F2370BD, p0, p1 ); } // call 0x1444EE4F0
	inline void _0xE7F6642277E42D09( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE7F6642277E42D09, p0, p1 ); } // call 0x1444EE3B0
	inline void _0x44726F38EDF74992( const Guid & p0, int p1 ) { call::InvokeVoid( 0x44726F38EDF74992, p0, p1 ); } // call 0x145E53200
	inline void _0x95D7E0D259589299( const Guid & p0, int p1 ) { call::InvokeVoid( 0x95D7E0D259589299, p0, p1 ); } // call 0x1444EE2F0
	inline void _0x76399274BA3EB397( int p0, bool p1, bool p2 ) { call::InvokeVoid( 0x76399274BA3EB397, p0, p1, p2 ); } // call 0x1444EE250
	inline void _0x63FDF019F2DF4564( int p0 ) { call::InvokeVoid( 0x63FDF019F2DF4564, p0 ); } // call 0x1444EE230
	inline void _0x5CDA93460596EBD1( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5CDA93460596EBD1, p0, p1 ); } // call 0x1444EE0F0
	inline void _0xF658A1A982B7210A( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF658A1A982B7210A, p0, p1 ); } // call 0x1444EE090
	inline void _0xE9ED1A8859FB5412( const Guid & p0 ) { call::InvokeVoid( 0xE9ED1A8859FB5412, p0 ); } // call 0x1444EDFB0
	inline void _SET_ITEM_INTERACTION_STATE( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xCAC66A344CAC8F2A, p0, p1, p2 ); } // call 0x1444EDEF0
	inline void _SET_MINIMAP_FOW_SHOULD_UPDATE( bool p0, int p1 ) { call::InvokeVoid( 0x0815AC2C9CD55EF4, p0, p1 ); } // call 0x1444EDEB0
	inline void _0x43D5F41AED047FF0( float p0, float p1, float p2, int p3 ) { call::InvokeVoid( 0x43D5F41AED047FF0, p0, p1, p2, p3 ); } // call 0x1444EDDA0
	inline bool _0x08D576189DCC9F68( int p0, bool p1 ) { return call::Invoke<int>( 0x08D576189DCC9F68, p0, p1 ) != 0; } // call 0x1444EDD50
	inline void _0x6670D09317835129( const Guid & p0, float p1 ) { call::InvokeVoid( 0x6670D09317835129, p0, p1 ); } // call 0x1444EDCB0
	inline void _SET_PAUSEMAP_COORDS_WITH_RADIUS( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0xB8D738A41F77B3E7, p0, p1, p2 ); } // call 0x1444EDC60
	inline void _0x93987664031AED3F( bool p0 ) { call::InvokeVoid( 0x93987664031AED3F, p0 ); } // call 0x1444EDC40
	inline void SET_PED_DESIRED_MOVE_BLEND_RATIO( const Guid & p0, float p1 ) { call::InvokeVoid( 0x8E96ED3AE167D537, p0, p1 ); } // call 0x1444EDB50
	inline void _0x62B93B18D3732493( const Guid & p0, void * p1, bool p2, bool p3 ) { call::InvokeVoid( 0x62B93B18D3732493, p0, p1, p2, p3 ); } // call 0x1444EDAB0
	inline void _0xACD35AD2F75B0765( bool p0 ) { call::InvokeVoid( 0xACD35AD2F75B0765, p0 ); } // call 0x1444EDA90
	inline void _0xC86FEA3B3089418C( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC86FEA3B3089418C, p0, p1 ); } // call 0x1444EDA30
	inline void _0xD62F05CC9AB7E9A5( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD62F05CC9AB7E9A5, p0, p1 ); } // call 0x1444ED9B0
	inline void _0x6E0415B22141DB98( int p0 ) { call::InvokeVoid( 0x6E0415B22141DB98, p0 ); } // call 0x1444ED990
	inline void _0x43ACC5F135472E82( int p0 ) { call::InvokeVoid( 0x43ACC5F135472E82, p0 ); } // call 0x1444ED970
	inline void _0x80F03F9F84F9BF26( float p0, bool p1 ) { call::InvokeVoid( 0x80F03F9F84F9BF26, p0, p1 ); } // call 0x1444ED960
	inline void _0xA012FE5FF833DC7F( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xA012FE5FF833DC7F, p0, p1, p2 ); } // call 0x1444ED8D0
	inline void SET_SEQUENCE_TO_REPEAT( int p0, int p1 ) { call::InvokeVoid( 0x5BE1B518A738F30C, p0, p1 ); } // call 0x1444ED870
	inline void _0xA1EA197B49682366( bool p0 ) { call::InvokeVoid( 0xA1EA197B49682366, p0 ); } // call 0x1444ED850
	inline void SET_TASK_VEHICLE_CHASE_BEHAVIOR_FLAG( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xC9F2CE183399A553, p0, p1, p2 ); } // call 0x1444ED800
	inline void SET_TASK_VEHICLE_CHASE_IDEAL_PURSUIT_DISTANCE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5341B1229C649BD0, p0, p1 ); } // call 0x1444ED7A0
	inline void _0xDCBB31CE88D92416( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDCBB31CE88D92416, p0, p1 ); } // call 0x1444ED700
	inline void _0xA0B7BC9237C2D41B( const Guid & p0, bool p1, int p2, float p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xA0B7BC9237C2D41B, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444ED670
	inline void SET_TEXT_RENDER_ID( int p0 ) { call::InvokeVoid( 0xD72A98A81AAF321E, p0 ); } // call 0x1444ED660
	inline bool _0xB4FE99E6417FB9C0( int p0, bool p1 ) { return call::Invoke<int>( 0xB4FE99E6417FB9C0, p0, p1 ) != 0; } // call 0x1444ED610
	inline void _0xEA9D86AA43C6E811( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEA9D86AA43C6E811, p0, p1 ); } // call 0x1444ED520
	inline void SET_WAYPOINT_OFF() { call::InvokeVoid( 0xFDF2CBC60573BE17 ); } // call 0x1436BFF20
	inline void _0xB8FF9C2BD602D457() { call::InvokeVoid( 0xB8FF9C2BD602D457 ); } // call 0x1444ED4F0
	inline bool _0xABA16E88DDC31078( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xABA16E88DDC31078, p0, p1 ) != 0; } // call 0x1444EC7D0
	inline void STOP_ANIM_PLAYBACK( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0x2DC73A2E11F7366D, p0, p1, p2 ); } // call 0x1444EC740
	inline void STOP_ANIM_TASK( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x2BF15FF56800C95E, p0, p1, p2, p3 ); } // call 0x1444EC5A0
	inline void _0xC5915E096167EC72( const Guid & p0 ) { call::InvokeVoid( 0xC5915E096167EC72, p0 ); } // call 0x1444EC530
	inline Guid _0xF7643302E64BE4F1( const Guid & p0, bool p1 ) { return call::Invoke<Guid>( 0xF7643302E64BE4F1, p0, p1 ); } // call 0x1444EC490
	inline void TASK_ACHIEVE_HEADING( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x6780E0C26C46C5C8, p0, p1, p2 ); } // call 0x145E53090
	inline void TASK_ANIMAL_ALERTED( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xD0373A9A68626CC8, p0, p1, p2 ); } // call 0x1444EC280
	inline void TASK_ARREST_PED( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xE87A8D4E0C465875, p0, p1 ); } // call 0x1444EC0C0
	inline void TASK_BARK( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xC94D0C0D7C403E07, p0, p1, p2 ); } // call 0x1444EBFC0
	inline void TASK_BOAT_MISSION( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, int p5, float p6, int p7, float p8, int p9 ) { call::InvokeVoid( 0xED8319C0EA379FEC, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x145E52E10
	inline void TASK_CARRIABLE( const Guid & p0, int p1, const Guid & p2, int p3, int p4 ) { call::InvokeVoid( 0x0CA3380A0F4B08A6, p0, p1, p2, p3, p4 ); } // call 0x1444EB8B0
	inline void TASK_CLEAR_DEFENSIVE_AREA( const Guid & p0 ) { call::InvokeVoid( 0xCE2E6E826A593B95, p0 ); } // call 0x1444EB670
	inline void TASK_CLIMB_LADDER( const Guid & p0, float p1, bool p2, bool p3, float p4, bool p5, const Guid & p6 ) { call::InvokeVoid( 0xD7A5C7EB49367806, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444EB3A0
	inline void TASK_CLIMB( const Guid & p0 ) { call::InvokeVoid( 0xBCAEED0E7626033D, p0 ); } // call 0x1444EB1D0
	inline void TASK_COMBAT_ANIMAL_CHARGE_PED( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x30660C9711C55BEB, p0, p1 ); } // call 0x1444EB070
	inline void TASK_COMBAT_ANIMAL_WARN( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x8499F169069F0C2A, p0, p1, p2 ); } // call 0x1444EAF80
	inline void TASK_COMBAT_HATED_TARGETS( const Guid & p0, const Guid & p1, float p2, int p3, int p4, int p5, int p6, float p7 ) { call::InvokeVoid( 0x5D642A687E7D4A9E, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444EAD90
	inline void _0xA7C52ECA04D493C8( const Guid & p0 ) { call::InvokeVoid( 0xA7C52ECA04D493C8, p0 ); } // call 0x1444EABB0
	inline void TASK_COMBAT_PED( const Guid & p0, const Guid & p1, int p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0xF8453B7B0E991B7B, p0, p1, p2, p3, p4, p5 ); } // call 0x1444EA980
	inline bool TASK_CONFRONT( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x20A33A96C5D5DF8E, p0, p1 ) != 0; } // call 0x145E52C50
	inline void TASK_COWER( const Guid & p0, int p1, const Guid & p2, int p3 ) { call::InvokeVoid( 0x716F71EAC14E0161, p0, p1, p2, p3 ); } // call 0x1444EA840
	inline void _0x204C99396C7344D9( const Guid & p0, const Guid & p1, int p2, float p3, float p4, float p5 ) { call::InvokeVoid( 0x204C99396C7344D9, p0, p1, p2, p3, p4, p5 ); } // call 0x1444EA700
	inline void _0x3DDECB7038C26DBE( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x3DDECB7038C26DBE, p0, p1 ); } // call 0x1444E9C40
	inline void TASK_DUCK( const Guid & p0, int p1 ) { call::InvokeVoid( 0x679453DC5EB4A040, p0, p1 ); } // call 0x1444E9AD0
	inline void * TASK_ENTER_ANIM_SCENE( const Guid & p0, void * p1 ) { return call::Invoke<void *>( 0xF9BD99BB3DCD64FD, p0, p1 ); } // call 0x1444E98B0
	inline bool _0xCEEFB77101293046( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xCEEFB77101293046, p0, p1 ) != 0; } // call 0x1444E9860
	inline void TASK_EVERYONE_LEAVE_VEHICLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4B46DD8D806C96E5, p0, p1 ); } // call 0x1444E96D0
	inline void _0xE66892DEEDA3D25F( const Guid & p0, const Guid & p1, int p2, void * p3, float p4, int p5, const Guid & p6 ) { call::InvokeVoid( 0xE66892DEEDA3D25F, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145B4DAC0
	inline void _0x1DA56D83E2C2BCFF( const Guid & p0, const Guid & p1, int p2, const Guid & p3, void * p4, float p5, int p6, const Guid & p7 ) { call::InvokeVoid( 0x1DA56D83E2C2BCFF, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444E95E0
	inline void TASK_FLEE_COORD_VIA( const Guid & p0, const Vec3 & p1, const Vec3 & p2, int p3, void * p4 ) { call::InvokeVoid( 0x82DA150AC6F1F496, p0, p1, p2, p3, p4 ); } // call 0x1444E9510
	inline void TASK_FLEE_COORD( const Guid & p0, const Vec3 & p1, int p2, void * p3 ) { call::InvokeVoid( 0x40B49B1BA7BD7DB7, p0, p1, p2, p3 ); } // call 0x1444E9440
	inline void _0xEEA36FAE7FABEB0A( const Guid & p0, const Guid & p1, int p2, void * p3, float p4, int p5, const Guid & p6 ) { call::InvokeVoid( 0xEEA36FAE7FABEB0A, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444E9250
	inline void _0x6387B378476E7A0A( const Guid & p0, const Guid & p1, int p2, const Guid & p3, void * p4, float p5, int p6, const Guid & p7 ) { call::InvokeVoid( 0x6387B378476E7A0A, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444E9070
	inline void TASK_FLEE_PED_VIA( const Guid & p0, const Guid & p1, const Guid & p2, int p3, void * p4 ) { call::InvokeVoid( 0xEF1B30E2A7FD1F06, p0, p1, p2, p3, p4 ); } // call 0x1444E8EC0
	inline void TASK_FLEE_PED( const Guid & p0, const Guid & p1, int p2, void * p3 ) { call::InvokeVoid( 0x9202831602BAE8A5, p0, p1, p2, p3 ); } // call 0x1444E8D00
	inline void TASK_FLY_AWAY( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xA5C3D6831795AC84, p0, p1 ); } // call 0x140350170
	inline void TASK_FLY_TO_COORD( const Guid & p0, float p1, const Vec3 & p2, bool p3, int p4 ) { call::InvokeVoid( 0x6258DFBD29303D2A, p0, p1, p2, p3, p4 ); } // call 0x1444E8AC0
	inline void TASK_FLYING_CIRCLE( const Guid & p0, float p1, const Guid & p2, float p3, float p4 ) { call::InvokeVoid( 0x404713338D66876C, p0, p1, p2, p3, p4 ); } // call 0x1444E8930
	inline void _0x18C6D4AAB7600333( const Guid & p0, const Guid & p1, void * p2, void * p3, float p4, float p5, void * p6, float p7, float p8, float p9, float p10, int p11, const Guid & p12 ) { call::InvokeVoid( 0x18C6D4AAB7600333, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12 ); } // call 0x1444E8880
	inline void _0xEBD307C0D2ACD155( const Guid & p0, const Guid & p1, void * p2, void * p3, int p4, int p5, float p6, float p7, int p8 ) { call::InvokeVoid( 0xEBD307C0D2ACD155, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x140350170
	inline void TASK_FOLLOW_NAV_MESH_TO_COORD( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xB1BB46ECEA2C5862, p0, p1 ); } // call 0x1456DCF50
	inline void TASK_FOLLOW_PAVEMENT_TO_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2 ) { call::InvokeVoid( 0xB18F2271E4EB8ABE, p0, p1, p2 ); } // call 0x1444E80A0
	inline void TASK_FOLLOW_POINT_ROUTE( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4 ) { call::InvokeVoid( 0x11DECFABEA00D8D0, p0, p1, p2, p3, p4 ); } // call 0x1444E8010
	inline void TASK_FOLLOW_TO_OFFSET_OF_ENTITY( const Guid & p0, const Vec3 & p1, const Vec3 & p2, float p3, int p4, float p5, void * p6, void * p7, int p8, void * p9, int p10 ) { call::InvokeVoid( 0xCA847381CFB51BD1, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x1444E7D90
	inline void TASK_FORCE_MOTION_STATE( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x0010E854B0FA91E5, p0, p1, p2 ); } // call 0x1444E7AC0
	inline void _0xF3B516B4BECDC0B1( const Guid & p0, const Guid & p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0xF3B516B4BECDC0B1, p0, p1, p2, p3, p4 ); } // call 0x1444E7950
	inline void _TASK_FORCE_FIRE_AT_ENTITY_WHILE_AIMING( const Guid & p0, void * p1, void * p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0xCE08AD99DBE913D0, p0, p1, p2, p3, p4, p5 ); } // call 0x140350170
	inline void TASK_GO_STRAIGHT_TO_COORD_RELATIVE_TO_ENTITY( const Guid & p0, const Vec3 & p1, const Vec3 & p2, float p3, int p4, int p5 ) { call::InvokeVoid( 0x1FBF2ED19E1C9F48, p0, p1, p2, p3, p4, p5 ); } // call 0x140350170
	inline void TASK_GO_STRAIGHT_TO_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2, const Vec3 & p3, const Vec3 & p4, const Vec3 & p5 ) { call::InvokeVoid( 0xB0E190742894A84B, p0, p1, p2, p3, p4, p5 ); } // call 0x1444E7260
	inline void TASK_GO_TO_COORD_AND_AIM_AT_HATED_ENTITIES_NEAR_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2, float p3, float p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0xE14CCE035AAAB87F, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444E7090
	inline void TASK_GO_TO_COORD_ANY_MEANS_EXTRA_PARAMS_WITH_CRUISE_SPEED( const Guid & p0, const Vec3 & p1, float p2, const Vec3 & p3, void * p4, int p5, float p6, float p7, float p8, int p9, float p10, float p11, void * p12 ) { call::InvokeVoid( 0xACE584FD471329E0, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12 ); } // call 0x1444E6CE0
	inline void TASK_GO_TO_COORD_ANY_MEANS_EXTRA_PARAMS( const Guid & p0, const Vec3 & p1, float p2, const Vec3 & p3, void * p4, int p5, float p6, float p7, float p8, int p9, float p10 ) { call::InvokeVoid( 0x3024E436E22BA061, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x1444E6980
	inline void TASK_GO_TO_COORD_ANY_MEANS( const Guid & p0, const Vec3 & p1, float p2, const Vec3 & p3, void * p4, int p5, float p6 ) { call::InvokeVoid( 0x8705C177A43BB734, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444E6760
	inline void TASK_GO_TO_COORD_WHILE_AIMING_AT_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2, float p3, float p4, int p5, int p6, int p7, const Vec3 & p8 ) { call::InvokeVoid( 0xC7A4753FEECEA54C, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x1444E65E0
	inline void TASK_GO_TO_COORD_WHILE_AIMING_AT_ENTITY( const Guid & p0, const Guid & p1, const Guid & p2, float p3, float p4, int p5, int p6, int p7, const Guid & p8 ) { call::InvokeVoid( 0x152651B84D5E9BBB, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x140350170
	inline void _0x2532048ECA2A8720( const Guid & p0, const Guid & p1, const Guid & p2, float p3, float p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0x2532048ECA2A8720, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x140350170
	inline void TASK_GO_TO_ENTITY_WHILE_AIMING_AT_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2, float p3, float p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0x48C6231AFB8FE7CD, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x140350170
	inline void TASK_GO_TO_ENTITY_WHILE_AIMING_AT_ENTITY( const Guid & p0, const Guid & p1, void * p2, void * p3, float p4, float p5, int p6, int p7, int p8 ) { call::InvokeVoid( 0x2CADEF1668B9A779, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x140350170
	inline void TASK_GO_TO_ENTITY( const Guid & p0, const Guid & p1, int p2, float p3, float p4 ) { call::InvokeVoid( 0x14F2E77D95F8EDBA, p0, p1, p2, p3, p4 ); } // call 0x140350170
	inline void _0x7BBFF09D6FE42966( const Guid & p0, const Guid & p1, int p2, int p3, float p4, float p5, float p6, float p7, int p8 ) { call::InvokeVoid( 0x7BBFF09D6FE42966, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x140350170
	inline void TASK_GOTO_ENTITY_OFFSET_XY( const Guid & p0, const Guid & p1, int p2, float p3, float p4, float p5, float p6, int p7 ) { call::InvokeVoid( 0xD49F6A56CC71810A, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x140350170
	inline void TASK_GOTO_ENTITY_OFFSET( const Guid & p0, const Vec3 & p1, int p2, float p3, float p4, float p5, int p6 ) { call::InvokeVoid( 0x021421D81C64B00B, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x140350170
	inline int TASK_GRAPPLE( void * p0 ) { return call::Invoke<int>( 0x310515848865D005, p0 ); } // call 0x1444E5030, always 1
	inline void TASK_GUARD_ASSIGNED_DEFENSIVE_AREA( const Guid & p0, const Guid & p1, float p2, float p3, int p4 ) { call::InvokeVoid( 0x420677642D5DF811, p0, p1, p2, p3, p4 ); } // call 0x1444E4E90
	inline void TASK_GUARD_CURRENT_POSITION( const Guid & p0, float p1, float p2, bool p3 ) { call::InvokeVoid( 0x8D1C034BB5A75B85, p0, p1, p2, p3 ); } // call 0x1444E4CC0
	inline void _TASK_GUARD_DEFENSIVE_AREA( const Guid & p0, int p1, const Guid & p2, float p3, float p4, int p5 ) { call::InvokeVoid( 0x89453293E0364CC6, p0, p1, p2, p3, p4, p5 ); } // call 0x1444E4AD0
	inline bool _0x7446FD70077FF260( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x7446FD70077FF260, p0, p1 ) != 0; } // call 0x1444E4A40
	inline void TASK_HANDS_UP( const Guid & p0, int p1, const Guid & p2, int p3, int p4 ) { call::InvokeVoid( 0x865806EF0D154CE6, p0, p1, p2, p3, p4 ); } // call 0x1444E4910
	inline void TASK_HELI_CHASE( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0xC72F525F537C4E24, p0, p1, p2 ); } // call 0x140350170
	inline void _0x7A6DF518FE8F00DA( const Guid & p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0x7A6DF518FE8F00DA, p0, p1, p2 ); } // call 0x1444E40E0
	inline void TASK_HELI_MISSION( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, int p5, float p6, float p7, float p8, int p9, float p10, int p11, const Guid & p12, const Guid & p13 ) { call::InvokeVoid( 0x785D414B252FD61E, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13 ); } // call 0x145A3D7A0
	inline bool _TASK_INTIMIDATED_2( const Guid & p0, const Guid & p1, int p2, bool p3, int p4, int p5, int p6, int p7 ) { return call::Invoke<int>( 0xE88E5D776CC533E5, p0, p1, p2, p3, p4, p5, p6, p7 ) != 0; } // call 0x1444E3D10
	inline void TASK_INVESTIGATE( const Guid & p0, const Guid & p1, void * p2, int p3 ) { call::InvokeVoid( 0xF2D80404A37AEBAB, p0, p1, p2, p3 ); } // call 0x1444E3B90
	inline void _0x1787362C8E3DD9D5( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x1787362C8E3DD9D5, p0, p1 ); } // call 0x1444E3710
	inline void _TASK_JUMP_2( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0xEC828DAB6EF7CEFC, p0, p1, p2 ); } // call 0x140350170
	inline void TASK_JUMP( const Guid & p0 ) { call::InvokeVoid( 0xFB1F984EF51BF79E, p0 ); } // call 0x1444E3330
	inline void _TASK_KNOCKED_OUT_SET_TUNING( const Guid & p0, float p1 ) { call::InvokeVoid( 0x3CE6C12574E0209C, p0, p1 ); } // call 0x1444E32D0
	inline void _TASK_KNOCKED_OUT_SET_DURATION( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1E908484004ADF5C, p0, p1 ); } // call 0x1444E3260
	inline void TASK_KNOCKED_OUT( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF5B6A5D706FBD80F, p0, p1, p2 ); } // call 0x1444E3090
	inline void _0xCC398F7355E68EE2( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7, const Guid & p8, const Guid & p9, int p10, float p11, float p12, float p13, float p14, float p15 ) { call::InvokeVoid( 0xCC398F7355E68EE2, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15 ); } // call 0x1444E2BF0
	inline void _0x593B20376E51EA4A( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7, const Guid & p8, const Guid & p9, const Guid & p10, void * p11, void * p12 ) { call::InvokeVoid( 0x593B20376E51EA4A, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12 ); } // call 0x1444E2B00
	inline void _0xC16F576B054990AC( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7, const Guid & p8, const Guid & p9, const Guid & p10, void * p11 ) { call::InvokeVoid( 0xC16F576B054990AC, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ); } // call 0x1444E2380
	inline void TASK_LEAVE_ANY_VEHICLE( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xC090DDB8AFB2AB20, p0, p1, p2 ); } // call 0x1444E2330
	inline void TASK_LEAVE_VEHICLE( const Guid & p0, const Guid & p1, int p2, const Guid & p3, void * p4, int p5 ) { call::InvokeVoid( 0x5B6F41FD2C24319E, p0, p1, p2, p3, p4, p5 ); } // call 0x1444E1EA0
	inline void _0x794E332BFAC1C285( const Guid & p0, void * p1, void * p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0x794E332BFAC1C285, p0, p1, p2, p3, p4, p5 ); } // call 0x1444E1620
	inline int TASK_MELEE( void * p0 ) { return call::Invoke<int>( 0x4C72E4F5B7D3662F, p0 ); } // call 0x1444E1560, always 1
	inline void TASK_PARACHUTE( const Guid & p0 ) { call::InvokeVoid( 0x68117E542D0E3AC3, p0 ); } // call 0x1444E14B0
	inline void TASK_PAUSE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x4F356FBD18C5D992, p0, p1 ); } // call 0x1444E13D0
	inline void _TASK_PERFORM_SEQUENCE_2( const Guid & p0, int p1, float p2, float p3 ) { call::InvokeVoid( 0x6291CF62B03F5079, p0, p1, p2, p3 ); } // call 0x1444E1290
	inline void TASK_PERFORM_SEQUENCE_FROM_PROGRESS( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x8CFDCB0F76DDE4E9, p0, p1, p2, p3 ); } // call 0x1444E1140
	inline void TASK_PERFORM_SEQUENCE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x26F275C4A545C679, p0, p1 ); } // call 0x145B26E40
	inline void TASK_PERSISTENT_CHARACTER( const Guid & p0 ) { call::InvokeVoid( 0x42763C27BC6E8FF3, p0 ); } // call 0x1444E10B0
	inline void _0x1379A0B8ED06694C( const Guid & p0, const Guid & p1, int p2, float p3 ) { call::InvokeVoid( 0x1379A0B8ED06694C, p0, p1, p2, p3 ); } // call 0x1444E0F40
	inline void TASK_PLANE_MISSION( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, int p5, float p6, float p7, float p8, int p9, const Guid & p10, const Guid & p11 ) { call::InvokeVoid( 0xAB17C477DC8FC32E, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ); } // call 0x1444E0C00
	inline void TASK_PLANE_TAXI( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, float p4 ) { call::InvokeVoid( 0xBF6EE7295731A94A, p0, p1, p2, p3, p4 ); } // call 0x1444E09D0
	inline void TASK_PLANT_BOMB( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x77F8B2C300962D33, p0, p1, p2 ); } // call 0x1444E0830
	inline void TASK_EVASIVE_ANIM( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xE43164F7A0DD6D91, p0, p1, p2 ); } // call 0x1444E06A0
	inline void _0xD55E176AFBCE32A7( const Guid & p0 ) { call::InvokeVoid( 0xD55E176AFBCE32A7, p0 ); } // call 0x1444E05D0
	inline void _TASK_PUT_PED_DIRECTLY_INTO_COVER_FROM_COORDS( const Guid & p0, const Vec3 & p1, const Vec3 & p2, const Vec3 & p3, const Vec3 & p4, int p5, int p6, void * p7, void * p8, void * p9, int p10, void * p11, int p12 ) { call::InvokeVoid( 0x460656842075A7AA, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12 ); } // call 0x1444E0340
	inline void TASK_PUT_PED_DIRECTLY_INTO_COVER( const Guid & p0, const Guid & p1, int p2, bool p3, void * p4, void * p5, void * p6, int p7, void * p8, int p9 ) { call::InvokeVoid( 0x941E0131BE8DC6C1, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x1444E0110
	inline void TASK_PUT_PED_DIRECTLY_INTO_GRAPPLE( void * p0 ) { call::InvokeVoid( 0x776285A45FA0C0DF, p0 ); } // call 0x1444E0090
	inline void TASK_PUT_PED_DIRECTLY_INTO_MELEE( void * p0 ) { call::InvokeVoid( 0x789001C6E3932EB5, p0 ); } // call 0x1444DFC50
	inline void _0x8F32D78F7BC2CA1D( const Guid & p0, void * p1, void * p2, void * p3, void * p4, void * p5, const Guid & p6 ) { call::InvokeVoid( 0x8F32D78F7BC2CA1D, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444DFB60
	inline void TASK_RAPPEL_FROM_HELI( const Guid & p0, float p1 ) { call::InvokeVoid( 0xED06E9B6F696C4FC, p0, p1 ); } // call 0x1444DFA60
	inline void TASK_REACT( const Guid & p0, const Guid & p1, const Guid & p2, int p3, float p4, float p5, int p6 ) { call::InvokeVoid( 0x6DF1E48F3B3CD3CE, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444DF710
	inline void TASK_RELOAD_WEAPON( const Guid & p0 ) { call::InvokeVoid( 0xA94632D29D2D6E90, p0 ); } // call 0x1444DF610
	inline void TASK_SEEK_CLEAR_LOS_TO_ENTITY( const Guid & p0, const Guid & p1, float p2, float p3, float p4 ) { call::InvokeVoid( 0x9773DF5B7280D59C, p0, p1, p2, p3, p4 ); } // call 0x140350170
	inline void TASK_SET_BLOCKING_OF_NON_TEMPORARY_EVENTS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x677CE2966F2DEA9E, p0, p1 ); } // call 0x1444DF260
	inline void _0x19790927DA74AB5D( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x19790927DA74AB5D, p0, p1, p2 ); } // call 0x1444DF180
	inline void TASK_SET_SPHERE_DEFENSIVE_AREA( const Guid & p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0x74AD565B6CC3F9AE, p0, p1, p2 ); } // call 0x1444DEAF0
	inline void _0x590A808DDABEEE4A( const Guid & p0, const Guid & p1, int p2, float p3 ) { call::InvokeVoid( 0x590A808DDABEEE4A, p0, p1, p2, p3 ); } // call 0x1444DE860
	inline void _0xE2890029CD45BC3A( const Guid & p0, const Guid & p1, float p2, float p3 ) { call::InvokeVoid( 0xE2890029CD45BC3A, p0, p1, p2, p3 ); } // call 0x1444DE6F0
	inline void _0x42DF04CF8F2D2B40( const Guid & p0, const Guid & p1, float p2, float p3 ) { call::InvokeVoid( 0x42DF04CF8F2D2B40, p0, p1, p2, p3 ); } // call 0x1444DE580
	inline void TASK_SHOCKING_EVENT_REACT( const Guid & p0, int p1 ) { call::InvokeVoid( 0x27C7F9A4BADBE634, p0, p1 ); } // call 0x1444DE2B0
	inline void TASK_SHUFFLE_TO_NEXT_VEHICLE_SEAT( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x4259BC148557FDF6, p0, p1, p2 ); } // call 0x1444DE150
	inline void TASK_SKY_DIVE( const Guid & p0 ) { call::InvokeVoid( 0x1AC94F5F9FE8C930, p0 ); } // call 0x1444DE0F0
	inline void TASK_STAND_STILL( const Guid & p0, int p1 ) { call::InvokeVoid( 0x126CE6A66E641EC1, p0, p1 ); } // call 0x145E52B90
	inline void TASK_START_SCENARIO_AT_POSITION( const Guid & p0, int p1, const Vec3 & p2, float p3, int p4, int p5, int p6, int p7, float p8, int p9 ) { call::InvokeVoid( 0xCB50C32EB2E09E03, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x1444DDB80
	inline void TASK_START_SCENARIO_IN_PLACE_HASH( const Guid & p0, int p1, int p2, bool p3, int p4, float p5, int p6 ) { call::InvokeVoid( 0xEDD6EAB0ADB4ABC9, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145E528C0
	inline void _TASK_START_SCENARIO_IN_PLACE_2( const Guid & p0, void * p1, void * p2, void * p3, int p4, int p5, float p6, int p7 ) { call::InvokeVoid( 0xD3102DEA56E81C60, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444DD820
	inline void TASK_SWAP_FISHING_BAIT( const Guid & p0, int p1, void * p2 ) { call::InvokeVoid( 0x58D8DD25D3D753CF, p0, p1, p2 ); } // call 0x1444DD740
	inline void TASK_TURN_PED_TO_FACE_COORD( const Guid & p0, const Vec3 & p1, int p2 ) { call::InvokeVoid( 0xF53C7A8EE2256CF5, p0, p1, p2 ); } // call 0x1444DD610
	inline void TASK_TURN_PED_TO_FACE_ENTITY( const Guid & p0, const Guid & p1, int p2, void * p3, float p4 ) { call::InvokeVoid( 0xEEACAC53A52DC2BF, p0, p1, p2, p3, p4 ); } // call 0x141A5F380
	inline void TASK_TURN_TO_FACE_CLOSEST_PED( const Guid & p0, float p1, float p2, int p3 ) { call::InvokeVoid( 0x2422C90D7BE86BE6, p0, p1, p2, p3 ); } // call 0x1444DD510
	inline void TASK_ANIMAL_UNALERTED( const Guid & p0, int p1, int p2, bool p3, int p4 ) { call::InvokeVoid( 0xA301E31ADE02065D, p0, p1, p2, p3, p4 ); } // call 0x1444DD3E0
	inline void _0x5A6D974A56FD1096( const Guid & p0 ) { call::InvokeVoid( 0x5A6D974A56FD1096, p0 ); } // call 0x1444DD300
	inline void TASK_USE_NEAREST_SCENARIO_CHAIN_TO_COORD( const Guid & p0, const Vec3 & p1, float p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x818FD74C6025E4C2, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444DD190
	inline void TASK_USE_NEAREST_SCENARIO_TO_COORD_WARP( const Guid & p0, const Vec3 & p1, float p2, int p3, int p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0xC094893CA71D1F0D, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444DD010
	inline void TASK_USE_NEAREST_SCENARIO_TO_COORD( const Guid & p0, const Vec3 & p1, float p2, int p3, int p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0x9991D4F1CDD40215, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444DCE90
	inline void TASK_USE_SCENARIO_POINT( const Guid & p0, void * p1, void * p2, int p3, int p4, int p5, int p6, int p7, int p8, float p9, int p10, int p11 ) { call::InvokeVoid( 0xB4957DE3332519CD, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ); } // call 0x1444DC850
	inline void _0x7BB997E1B75ED3F8( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7BB997E1B75ED3F8, p0, p1 ); } // call 0x1444DC6A0
	inline void _0x71D00491649F6893( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x71D00491649F6893, p0, p1, p2 ); } // call 0x1444DC4B0
	inline void TASK_SHOOT_WITH_WEAPON( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xD675188DF7556A17, p0, p1 ); } // call 0x1444DBE60
	inline void _TASK_VEHICLE_ADD_NEXT_DESTINATION( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x143AE814E2EDA7EB, p0, p1 ); } // call 0x1444DBDC0
	inline void _0x49303FCBD8C84B2C( const Guid & p0, const Guid & p1, float p2, int p3, int p4, float p5 ) { call::InvokeVoid( 0x49303FCBD8C84B2C, p0, p1, p2, p3, p4, p5 ); } // call 0x1444DBD50
	inline void _0xA295A3E7493C5D63( const Guid & p0, const Guid & p1, float p2, int p3, int p4, float p5 ) { call::InvokeVoid( 0xA295A3E7493C5D63, p0, p1, p2, p3, p4, p5 ); } // call 0x1444DB940
	inline void _0xB79C24D385DE0363( const Guid & p0, int p1, const Guid & p2, float p3, int p4 ) { call::InvokeVoid( 0xB79C24D385DE0363, p0, p1, p2, p3, p4 ); } // call 0x1444DB290
	inline void TASK_VEHICLE_CHASE( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xFC9C4CACC3F7571C, p0, p1, p2 ); } // call 0x1444DB120
	inline bool _0xCA3844AB49934A59( const Guid & p0, int p1, float p2, int p3 ) { return call::Invoke<int>( 0xCA3844AB49934A59, p0, p1, p2, p3 ) != 0; } // call 0x1444DAE40
	inline bool _0x36B0DA5231CFE40B( const Guid & p0, void * p1, int p2, bool p3 ) { return call::Invoke<int>( 0x36B0DA5231CFE40B, p0, p1, p2, p3 ) != 0; } // call 0x1444DAB90
	inline void _TASK_VEHICLE_DRIVE_TO_COORD_2( const Guid & p0, const Vec3 & p1, float p2, int p3, int p4, float p5, float p6 ) { call::InvokeVoid( 0x04EFA25D0FEF70FE, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444DAB10
	inline void TASK_VEHICLE_DRIVE_TO_COORD( const Guid & p0, const Vec3 & p1, const Vec3 & p2, float p3, int p4, void * p5, int p6, float p7, float p8 ) { call::InvokeVoid( 0x9A6288581D5D55D0, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x1444DA7D0
	inline void _TASK_VEHICLE_DRIVE_TO_DESTINATION_2( const Guid & p0, const Guid & p1, float p2, int p3, int p4, float p5, float p6 ) { call::InvokeVoid( 0x2C331D45C6EF8C46, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444DA740
	inline void TASK_VEHICLE_DRIVE_TO_DESTINATION( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5, float p6, float p7, int p8, int p9 ) { call::InvokeVoid( 0xEBCABA7C80DBE5F2, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x145C3A530
	inline void _TASK_VEHICLE_DRIVE_TO_POINT_2( const Guid & p0, const Guid & p1, float p2, float p3, int p4 ) { call::InvokeVoid( 0xE17418369ADB5767, p0, p1, p2, p3, p4 ); } // call 0x1444DA6E0
	inline void TASK_VEHICLE_DRIVE_STRAIGHT_TO_POINT( const Guid & p0, const Guid & p1, const Guid & p2, float p3, float p4, int p5, int p6 ) { call::InvokeVoid( 0x69A0F5D6F7600D04, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444DA330
	inline void TASK_VEHICLE_DRIVE_WANDER( const Guid & p0, const Guid & p1, float p2, int p3, int p4 ) { call::InvokeVoid( 0x62CC82FFB7FEBD6A, p0, p1, p2, p3, p4 ); } // call 0x141B7E0E0
	inline bool _0xF0472BBAAAD07D6D( const Guid & p0, void * p1, int p2, bool p3 ) { return call::Invoke<int>( 0xF0472BBAAAD07D6D, p0, p1, p2, p3 ) != 0; } // call 0x1444DA000
	inline void TASK_VEHICLE_ESCORT( const Guid & p0, const Guid & p1, const Guid & p2, int p3, float p4, int p5, float p6 ) { call::InvokeVoid( 0xA0CFDBFFF0591B48, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444D9C20
	inline void TASK_VEHICLE_FOLLOW( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xF9D91C4903ABA560, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444D9870
	inline void _0x6031E80E0CB40FCC( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, float p5 ) { call::InvokeVoid( 0x6031E80E0CB40FCC, p0, p1, p2, p3, p4, p5 ); } // call 0x1444D94E0
	inline void _0xFC3DA909062674AE( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4 ) { call::InvokeVoid( 0xFC3DA909062674AE, p0, p1, p2, p3, p4 ); } // call 0x1444D9430
	inline void _0xD580563EA0D2737B( const Guid & p0, const Guid & p1, const Guid & p2, int p3 ) { call::InvokeVoid( 0xD580563EA0D2737B, p0, p1, p2, p3 ); } // call 0x1444D93B0
	inline void _0xA6DB2A5168DC59AD( const Guid & p0, const Guid & p1, const Guid & p2, int p3 ) { call::InvokeVoid( 0xA6DB2A5168DC59AD, p0, p1, p2, p3 ); } // call 0x1444D9330
	inline void TASK_VEHICLE_GOTO_NAVMESH( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, float p5 ) { call::InvokeVoid( 0xC3101D11E6A5114E, p0, p1, p2, p3, p4, p5 ); } // call 0x1444D8FA0
	inline bool _0xBCC93DCE29E0A883( const Guid & p0 ) { return call::Invoke<int>( 0xBCC93DCE29E0A883, p0 ) != 0; } // call 0x1444D8F20
	inline bool _0xB3BF6B4F52778969( const Guid & p0 ) { return call::Invoke<int>( 0xB3BF6B4F52778969, p0 ) != 0; } // call 0x1444D8EA0
	inline void TASK_VEHICLE_MISSION_COORS_TARGET( const Guid & p0, const Guid & p1, const Guid & p2, int p3, float p4, int p5, float p6, float p7, int p8 ) { call::InvokeVoid( 0x88CE073C0F50DF55, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x1444D8E00
	inline void TASK_VEHICLE_MISSION_PED_TARGET( const Guid & p0, const Guid & p1, const Guid & p2, int p3, float p4, int p5, float p6, float p7, int p8 ) { call::InvokeVoid( 0x0EA29A856BABAD72, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x1444D8AF0
	inline void TASK_VEHICLE_MISSION( const Guid & p0, const Guid & p1, const Guid & p2, int p3, float p4, int p5, float p6, float p7, int p8 ) { call::InvokeVoid( 0x10C943219A6BD81F, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x1444D8A40
	inline void TASK_VEHICLE_PARK( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, float p5, int p6 ) { call::InvokeVoid( 0x9715C8B1F0C1CB16, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444D8670
	inline void _0x02E327438D4413F4( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, float p4, int p5, int p6, int p7, int p8, const Guid & p9 ) { call::InvokeVoid( 0x02E327438D4413F4, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x1444D84E0
	inline void _0x8D23E81F25D0258C( const Guid & p0, const Guid & p1, const Guid & p2, int p3, int p4, int p5, float p6, float p7 ) { call::InvokeVoid( 0x8D23E81F25D0258C, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x1444D80E0
	inline void _0x5BECFEAEC355D2C9( const Guid & p0, const Guid & p1, bool p2, float p3 ) { call::InvokeVoid( 0x5BECFEAEC355D2C9, p0, p1, p2, p3 ); } // call 0x1444D7F20
	inline void _0xCAB5B4FC7CB24446( const Guid & p0, const Guid & p1, const Guid & p2, int p3, int p4 ) { call::InvokeVoid( 0xCAB5B4FC7CB24446, p0, p1, p2, p3, p4 ); } // call 0x1444D7BB0
	inline void _0xC794B27456A4CCE0( const Guid & p0, const Guid & p1, float p2, int p3, float p4, float p5 ) { call::InvokeVoid( 0xC794B27456A4CCE0, p0, p1, p2, p3, p4, p5 ); } // call 0x1444D7830
	inline void _0xB885A724498124A9( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, float p5, int p6 ) { call::InvokeVoid( 0xB885A724498124A9, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444D7470
	inline void _0x8BE4B2446849EF14( const Guid & p0, const Guid & p1, float p2, int p3, const Guid & p4, const Guid & p5, int p6 ) { call::InvokeVoid( 0x8BE4B2446849EF14, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x1444D7060
	inline void _0x45F6FB2EF464C2C6( const Guid & p0, const Guid & p1, float p2, int p3, const Guid & p4, const Guid & p5, float p6, float p7, float p8, float p9, int p10 ) { call::InvokeVoid( 0x45F6FB2EF464C2C6, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x1444D6C20
	inline void _0xA7AB46F8C7289882( const Guid & p0, const Guid & p1, float p2, int p3, int p4, float p5, float p6, float p7, float p8, float p9, int p10 ) { call::InvokeVoid( 0xA7AB46F8C7289882, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x1444D65D0
	inline bool _0x485347F7F7732E64( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x485347F7F7732E64, p0, p1 ) != 0; } // call 0x1444D64C0
	inline void _0x393BD1B3CEC6C703( const Guid & p0, const Guid & p1, int p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0x393BD1B3CEC6C703, p0, p1, p2, p3, p4, p5 ); } // call 0x1444D6470
	inline void _0x54FFAD20089058F9( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x54FFAD20089058F9, p0, p1, p2 ); } // call 0x1444D6430
	inline void TASK_VEHICLE_TEMP_ACTION( const Guid & p0, const Guid & p1, int p2, int p3 ) { call::InvokeVoid( 0x4CC61ED63BD62311, p0, p1, p2, p3 ); } // call 0x1444D61F0
	inline bool _0x26DCE7A7FFB4EFE4( const Guid & p0, void * p1, int p2, void * p3, void * p4 ) { return call::Invoke<int>( 0x26DCE7A7FFB4EFE4, p0, p1, p2, p3, p4 ) != 0; } // call 0x1444D58C0
	inline void TASK_WALK_AWAY( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xE197A706FB530538, p0, p1 ); } // call 0x140350170
	inline void TASK_WANDER_AND_CONVERSE_WITH_PED( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xF78CE8CD753892EB, p0, p1 ); } // call 0x1444D4A90
	inline void TASK_WANDER_IN_AREA( const Guid & p0, const Guid & p1, float p2, float p3, float p4, int p5 ) { call::InvokeVoid( 0x5C5F0CEA1FABCB93, p0, p1, p2, p3, p4, p5 ); } // call 0x1444D5570
	inline void _0xDC0D9CA87A56EFA0( const Guid & p0, int p1, float p2, float p3, int p4 ) { call::InvokeVoid( 0xDC0D9CA87A56EFA0, p0, p1, p2, p3, p4 ); } // call 0x1444D5390
	inline void TASK_WANDER_IN_VOLUME( const Guid & p0, int p1, float p2, float p3, int p4 ) { call::InvokeVoid( 0x884D7BDB6025E978, p0, p1, p2, p3, p4 ); } // call 0x1444D51B0
	inline void TASK_WANDER_STANDARD( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0xD8B095E444631F88, p0, p1, p2 ); } // call 0x145E52770
	inline void TASK_WANDER_SWIM( const Guid & p0, float p1 ) { call::InvokeVoid( 0x74380FC4AD815C24, p0, p1 ); } // call 0x1444D50D0
	inline void _0x503859E25F493741( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x503859E25F493741, p0, p1, p2 ); } // call 0x1444D4DC0
	inline void _0x315D07B534D88A3C( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x315D07B534D88A3C, p0, p1 ); } // call 0x1444D4A90
	inline void _0x4ADD532BD741B248( const Guid & p0, void * p1, float p2, int p3 ) { call::InvokeVoid( 0x4ADD532BD741B248, p0, p1, p2, p3 ); } // call 0x1444D48B0
	inline void _0x07B8F9CD43E93C89( const Guid & p0 ) { call::InvokeVoid( 0x07B8F9CD43E93C89, p0 ); } // call 0x1444D48A0
	inline void _0x5CA901F4BD03036E( int p0 ) { call::InvokeVoid( 0x5CA901F4BD03036E, p0 ); } // call 0x1444D4890
	inline int _0x2538D1A96F333EA8() { return call::Invoke<int>( 0x2538D1A96F333EA8 ); } // call 0x1414EAB50
	inline void * _0x7BF16C28C4E2235D( int p0 ) { return call::Invoke<void *>( 0x7BF16C28C4E2235D, p0 ); } // call 0x141993FD0
	inline int _0x4B199C58F61C802A( int p0 ) { return call::Invoke<int>( 0x4B199C58F61C802A, p0 ); } // call 0x141AABA70
	inline void _0x92F2DD116F2B61B8( int p0 ) { call::InvokeVoid( 0x92F2DD116F2B61B8, p0 ); } // call 0x14194CF40
	inline void _0x629D2BBBEED19861( int p0, bool p1 ) { call::InvokeVoid( 0x629D2BBBEED19861, p0, p1 ); } // call 0x145B83CC0
	inline void _0x75302E20B47E958F( int p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x75302E20B47E958F, p0, p1, p2 ); } // call 0x141843790
	inline void _0xBA779A3EF147D6B7( int p0, int p1, void * p2 ) { call::InvokeVoid( 0xBA779A3EF147D6B7, p0, p1, p2 ); } // call 0x141730B90
	inline void _0xC654E46B745EB5EB( int p0, int p1, int p2 ) { call::InvokeVoid( 0xC654E46B745EB5EB, p0, p1, p2 ); } // call 0x1444D4880
	inline void _0x8BEF648E427E71EE( int p0, int p1, int p2 ) { call::InvokeVoid( 0x8BEF648E427E71EE, p0, p1, p2 ); } // call 0x1414D8810
	inline void _0x316D9E331851B805( void * p0, int p1 ) { call::InvokeVoid( 0x316D9E331851B805, p0, p1 ); } // call 0x1444D4850
	inline void _0xD6AF14D882D375C4( int p0, bool p1 ) { call::InvokeVoid( 0xD6AF14D882D375C4, p0, p1 ); } // call 0x1444D4780
	inline void _0xB5B47C81DEFFDD2D( int p0, int p1 ) { call::InvokeVoid( 0xB5B47C81DEFFDD2D, p0, p1 ); } // call 0x1444D4760
	inline void _0x8AD855D3DD3A1589( int p0 ) { call::InvokeVoid( 0x8AD855D3DD3A1589, p0 ); } // call 0x1444D4750
	inline void _0xB925DED879B99E58( int p0 ) { call::InvokeVoid( 0xB925DED879B99E58, p0 ); } // call 0x1444D4740
	inline void _0x823DB679CC044A99( int p0 ) { call::InvokeVoid( 0x823DB679CC044A99, p0 ); } // call 0x14591B8D0
	inline void _0xF307B174AC56920D( int p0 ) { call::InvokeVoid( 0xF307B174AC56920D, p0 ); } // call 0x141564B80
	inline void _0x4A08B8D89855593D( int p0, const Guid & p1 ) { call::InvokeVoid( 0x4A08B8D89855593D, p0, p1 ); } // call 0x1444D4710
	inline void _0xD7E9B1D714DD08B9() { call::InvokeVoid( 0xD7E9B1D714DD08B9 ); } // call 0x1444D4700
	inline void _0xC6FD3C19A4EC27C8( const Guid & p0 ) { call::InvokeVoid( 0xC6FD3C19A4EC27C8, p0 ); } // call 0x1444D46F0
	inline void _0x7880016D630AF556( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7880016D630AF556, p0, p1 ); } // call 0x1444D4690
	inline void _0xEF80ED90D5803629( const Guid & p0 ) { call::InvokeVoid( 0xEF80ED90D5803629, p0 ); } // call 0x1444D4680
	inline void _0x2976017DD7C00020( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2976017DD7C00020, p0, p1 ); } // call 0x1444D4670
	inline void _0x807374B2B1D90EDE( const Guid & p0 ) { call::InvokeVoid( 0x807374B2B1D90EDE, p0 ); } // call 0x145B492C0
	inline void _0x9904591EFCC89B2E( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x9904591EFCC89B2E, p0, p1 ); } // call 0x1459B7200
	inline void _0xCFA56EAFB3B46504( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xCFA56EAFB3B46504, p0, p1, p2 ); } // call 0x1444D4490
	inline void _0xB256518B77DAB261( int p0 ) { call::InvokeVoid( 0xB256518B77DAB261, p0 ); } // call 0x1444D4450
	inline bool _0xDBAB40D05DCF1C47( int p0 ) { return call::Invoke<int>( 0xDBAB40D05DCF1C47, p0 ) != 0; } // call 0x1444D4440
	inline bool _0x7DA0B9A687078D28( int p0 ) { return call::Invoke<int>( 0x7DA0B9A687078D28, p0 ) != 0; } // call 0x1444D4430
	inline void * _0x42687BA33EC86A16( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x42687BA33EC86A16, p0, p1, p2 ); } // call 0x1444D4300
	inline bool _0x0AEFBBF666EBA88C( int p0 ) { return call::Invoke<int>( 0x0AEFBBF666EBA88C, p0 ) != 0; } // call 0x1444D4270
	inline void _TRIGGER_SONAR_BLIP_ON_ENTITY( void * p0, const Guid & p1 ) { call::InvokeVoid( 0x5A3B2836F385DD76, p0, p1 ); } // call 0x1444D4230
	inline void TRIGGER_SONAR_BLIP() { call::InvokeVoid( 0xC3203F118D22BCD0 ); } // call 0x1427D31D0
	inline bool _0x8459F1A210ACB326( int p0, void * p1 ) { return call::Invoke<int>( 0x8459F1A210ACB326, p0, p1 ) != 0; } // call 0x1444D2890
	inline void _0xEDF5173E2EC6C616( const Guid & p0 ) { call::InvokeVoid( 0xEDF5173E2EC6C616, p0 ); } // call 0x1444D26E0
	inline void UNCUFF_PED( const Guid & p0 ) { call::InvokeVoid( 0x707803B098BF90D3, p0 ); } // call 0x1444D26B0
	inline void _0x73B63EE760593425( int p0 ) { call::InvokeVoid( 0x73B63EE760593425, p0 ); } // call 0x1444D2670
	inline void _0x93245F0797E99747( const Guid & p0, int p1 ) { call::InvokeVoid( 0x93245F0797E99747, p0, p1 ); } // call 0x1444D2600
	inline bool _UNLOCK_IS_LOOTABLE( int p0, int p1 ) { return call::Invoke<int>( 0xF99FAF219940E681, p0, p1 ) != 0; } // call 0x1444D25B0
	inline bool _UNLOCK_IS_NEW( int p0, int p1 ) { return call::Invoke<int>( 0x855B62159BBE9945, p0, p1 ) != 0; } // call 0x1444D2560
	inline bool _0xF79734D90E203BC7( int p0, int p1 ) { return call::Invoke<int>( 0xF79734D90E203BC7, p0, p1 ) != 0; } // call 0x1420F4290
	inline bool UNLOCK_IS_UNLOCKED( int p0, int p1 ) { return call::Invoke<int>( 0x49FBF18A3B499F38, p0, p1 ) != 0; } // call 0x141500390
	inline bool _0xA690DB2A8556E584( int p0, int p1 ) { return call::Invoke<int>( 0xA690DB2A8556E584, p0, p1 ) != 0; } // call 0x1420F4270
	inline bool UNLOCK_IS_VISIBLE( int p0, int p1 ) { return call::Invoke<int>( 0x8A50F6947A775EB4, p0, p1 ) != 0; } // call 0x1444D2510
	inline void UNLOCK_MINIMAP_ANGLE() { call::InvokeVoid( 0xE8643D5FAC8C2171 ); } // call 0x1444D24F0
	inline void _0x8BC6A2173E689D38( int p0, bool p1, int p2 ) { call::InvokeVoid( 0x8BC6A2173E689D38, p0, p1, p2 ); } // call 0x1444D24A0
	inline void _0x42233A4468AF2D55( void * p0, int p1 ) { call::InvokeVoid( 0x42233A4468AF2D55, p0, p1 ); } // call 0x1444D2460
	inline void _0x9D63480FCE794239( bool p0, int p1 ) { call::InvokeVoid( 0x9D63480FCE794239, p0, p1 ); } // call 0x1444D2430
	inline void _0x0F8F552D681885A3( void * p0, int p1 ) { call::InvokeVoid( 0x0F8F552D681885A3, p0, p1 ); } // call 0x1444D23F0
	inline void _0x23484B47EED61BC4( const Guid & p0, float p1 ) { call::InvokeVoid( 0x23484B47EED61BC4, p0, p1 ); } // call 0x1444D22F0
	inline void _0x7E9A4699512D1E93( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x7E9A4699512D1E93, p0, p1, p2 ); } // call 0x140350170
	inline void _0x8852786E0E699005( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x8852786E0E699005, p0, p1 ); } // call 0x1444D2180
	inline void UPDATE_TASK_HANDS_UP_DURATION( const Guid & p0, int p1 ) { call::InvokeVoid( 0x876C37CB56703502, p0, p1 ); } // call 0x1444D2130
	inline void _0xC554E190C71CC675( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7, const Guid & p8, bool p9 ) { call::InvokeVoid( 0xC554E190C71CC675, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x1444D1DA0
	inline void _0xA15B990021F374EB( const Guid & p0, float p1, float p2, float p3, float p4, float p5 ) { call::InvokeVoid( 0xA15B990021F374EB, p0, p1, p2, p3, p4, p5 ); } // call 0x1444D1CF0
	inline void TASK_VEHICLE_AIM_AT_COORD( const Guid & p0, const Vec3 & p1 ) { call::InvokeVoid( 0x07BB43F0BB83E161, p0, p1 ); } // call 0x1444D1BF0
	inline void TASK_VEHICLE_AIM_AT_PED( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xD4F74F681BE77AA6, p0, p1 ); } // call 0x1444D1AC0
	inline void TASK_VEHICLE_SHOOT_AT_COORD( const Guid & p0, const Vec3 & p1, float p2 ) { call::InvokeVoid( 0x2C636492AE6F8691, p0, p1, p2 ); } // call 0x1444D19B0
	inline void TASK_VEHICLE_SHOOT_AT_PED( const Guid & p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0x778DEB27EF54EF84, p0, p1, p2 ); } // call 0x1444D1870
	inline float _GET_SCRIPT_TASK_ACTION_TIME( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xDA0746BD58EF23A2, p0, p1 ); } // call 0x1444D1800
	inline int _0x54F7DAE69D416CF8( const Guid & p0 ) { return call::Invoke<int>( 0x54F7DAE69D416CF8, p0 ); } // call 0x1444D17B0
	inline void * _0xB89BC0616F45DACC() { return call::Invoke<void *>( 0xB89BC0616F45DACC ); } // call 0x145BDCBC0
	inline void OPEN_REPORTUGC_MENU() { call::InvokeVoid( 0x450048896ACC781D ); } // call 0x1444D1790
	inline bool _0xD89EAB9077B010AB( int p0 ) { return call::Invoke<int>( 0xD89EAB9077B010AB, p0 ) != 0; } // call 0x1444D1700
	inline int GET_BLIP_FROM_ENTITY( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x4292902F92D3BE57, p0, p1 ); } // call 0x1444D1690
	inline bool _0x2500C6A2BC6DF401() { return call::Invoke<int>( 0x2500C6A2BC6DF401 ) != 0; } // call 0x1444D1670
	inline bool _0x606094A750936A9A() { return call::Invoke<int>( 0x606094A750936A9A ) != 0; } // call 0x1444D1650
	inline bool _0x908357481A817D45( int p0 ) { return call::Invoke<int>( 0x908357481A817D45, p0 ) != 0; } // call 0x1444D1630
	inline bool _0xBC8E9CF06B508AA4( int p0 ) { return call::Invoke<int>( 0xBC8E9CF06B508AA4, p0 ) != 0; } // call 0x1444D15F0
	inline bool _0x0621945AFE1CE937( int p0 ) { return call::Invoke<int>( 0x0621945AFE1CE937, p0 ) != 0; } // call 0x1444D15C0
	inline bool _0xAD391AC84969651A() { return call::Invoke<int>( 0xAD391AC84969651A ) != 0; } // call 0x1444D15A0
	inline bool EVENTS_UI_IS_PENDING( int p0 ) { return call::Invoke<int>( 0x9C0D08DD9812A586, p0 ) != 0; } // call 0x1444D1580
	inline bool _0x1F7F71FFDCAB856A( int p0 ) { return call::Invoke<int>( 0x1F7F71FFDCAB856A, p0 ) != 0; } // call 0x1444D1550
	inline void _0x8B6E7A69382F1CE0( void * p0, int p1 ) { call::InvokeVoid( 0x8B6E7A69382F1CE0, p0, p1 ); } // call 0x145915100
	inline void _0x320756966C76D04C( int p0, void * p1 ) { call::InvokeVoid( 0x320756966C76D04C, p0, p1 ); } // call 0x1444D14C0
	inline void _0x3E9C0A165D5D2381( void * p0 ) { call::InvokeVoid( 0x3E9C0A165D5D2381, p0 ); } // call 0x1444D1430
	inline void _0x11C13DD5C42EF056( int p0, void * p1 ) { call::InvokeVoid( 0x11C13DD5C42EF056, p0, p1 ); } // call 0x1444D13A0
	inline void _0xBDA2D65CB47B15BE( void * p0 ) { call::InvokeVoid( 0xBDA2D65CB47B15BE, p0 ); } // call 0x1444D1310
	inline void _0x94A25E5BB1EDF88E( int p0, void * p1 ) { call::InvokeVoid( 0x94A25E5BB1EDF88E, p0, p1 ); } // call 0x1444D12C0
	inline void _0xE8F92156D811AA3F( void * p0 ) { call::InvokeVoid( 0xE8F92156D811AA3F, p0 ); } // call 0x145A74BB0
	inline void _0x48F7582B86E94FA9( int p0, void * p1, int p2 ) { call::InvokeVoid( 0x48F7582B86E94FA9, p0, p1, p2 ); } // call 0x1444D1230
	inline void _0xB780F85471953647( void * p0, int p1 ) { call::InvokeVoid( 0xB780F85471953647, p0, p1 ); } // call 0x145E526E0
	inline void _0x329EE9EE5730DA8C( int p0, void * p1 ) { call::InvokeVoid( 0x329EE9EE5730DA8C, p0, p1 ); } // call 0x1444D1200
	inline void _0x635B9DBEC306DF1D( void * p0 ) { call::InvokeVoid( 0x635B9DBEC306DF1D, p0 ); } // call 0x141517F10
	inline void _0x73E57080F44AEB90( int p0, void * p1 ) { call::InvokeVoid( 0x73E57080F44AEB90, p0, p1 ); } // call 0x1444D11D0
	inline void _0x507C851CDE6B95C6( void * p0 ) { call::InvokeVoid( 0x507C851CDE6B95C6, p0 ); } // call 0x1444D1190
	inline void _0xAA84235DDC85AA11() { call::InvokeVoid( 0xAA84235DDC85AA11 ); } // call 0x1444D1170
	inline bool EVENTS_UI_PEEK_MESSAGE( int p0, void * p1 ) { return call::Invoke<int>( 0x0D8086C86FDC8EFC, p0, p1 ) != 0; } // call 0x1444D1130
	inline void EVENTS_UI_POP_MESSAGE( int p0 ) { call::InvokeVoid( 0x0B7137C67175DC96, p0 ); } // call 0x1444D1100
	inline void _0xE20766938C210BCF( int p0, int p1, int p2 ) { call::InvokeVoid( 0xE20766938C210BCF, p0, p1, p2 ); } // call 0x1444D10D0
	inline void _UILOG_PRINT_CACHED_OBJECTIVE( int p0 ) { call::InvokeVoid( 0x2138E9FF1666FAAD, p0 ); } // call 0x1444D10B0
	inline void * _0x60C8B2411C930723( const Guid & p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0x60C8B2411C930723, p0, p1, p2, p3 ); } // call 0x1444D0FC0
	inline bool _0xFA1DBFBD03C82A74( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xFA1DBFBD03C82A74, p0, p1 ) != 0; } // call 0x1444D0F90
	inline bool _DATABINDING_READ_DATA_BOOL( int p0 ) { return call::Invoke<int>( 0x92832914A11042B4, p0 ) != 0; } // call 0x145808EE0
	inline int DATABINDING_READ_INT( int p0 ) { return call::Invoke<int>( 0x7DA68AEDA8F87B28, p0 ); } // call 0x145B69D50
	inline void _0x2FF1727E1E30FCCF( void * p0 ) { call::InvokeVoid( 0x2FF1727E1E30FCCF, p0 ); } // call 0x1444D0F70
	inline void _0xA6F162820AC173A1( int p0, void * p1 ) { call::InvokeVoid( 0xA6F162820AC173A1, p0, p1 ); } // call 0x1459D4340
	inline void _0x6798EC4CB000A1CB( int p0, void * p1 ) { call::InvokeVoid( 0x6798EC4CB000A1CB, p0, p1 ); } // call 0x145BEFFC0
	inline void _0x81C0D8996594720F( void * p0 ) { call::InvokeVoid( 0x81C0D8996594720F, p0 ); } // call 0x141501670
	inline void _0xFC60D4FAC8B8742B( void * p0 ) { call::InvokeVoid( 0xFC60D4FAC8B8742B, p0 ); } // call 0x141867CC0
	inline void _0x471E04DBEAF88D46( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0x471E04DBEAF88D46, p0, p1, p2 ); } // call 0x14133BC10
	inline bool _0x5AF1636DA00F3260( void * p0 ) { return call::Invoke<int>( 0x5AF1636DA00F3260, p0 ) != 0; } // call 0x1420F41D0
	inline void _0x5CD6498ACC3ED36E( int p0, int p1, void * p2 ) { call::InvokeVoid( 0x5CD6498ACC3ED36E, p0, p1, p2 ); } // call 0x1444D0F10
	inline void _0xD4B70328274D099E( int p0 ) { call::InvokeVoid( 0xD4B70328274D099E, p0 ); } // call 0x1444D0EF0
	inline bool _0x65093F2D88251388( int p0 ) { return call::Invoke<int>( 0x65093F2D88251388, p0 ) != 0; } // call 0x1444D0E60
	inline void _DATABINDING_REMOVE_DATA_ENTRY( int p0 ) { call::InvokeVoid( 0xFABE0D25F5166C72, p0 ); } // call 0x1444D0E50
	inline bool _0xCC7D7FF6B1E2AA87( int p0, bool p1 ) { return call::Invoke<int>( 0xCC7D7FF6B1E2AA87, p0, p1 ) != 0; } // call 0x1444D0D80
	inline void * _0x89ED4E3CEB6ADDBD( int p0 ) { return call::Invoke<void *>( 0x89ED4E3CEB6ADDBD, p0 ); } // call 0x145C1C9B0
	inline void * _0x38BD81969E74099C() { return call::Invoke<void *>( 0x38BD81969E74099C ); } // call 0x1444CF580
	inline void _0xBC671A895B9B396C( int p0 ) { call::InvokeVoid( 0xBC671A895B9B396C, p0 ); } // call 0x1444CF560
	inline void _0xDF8AF69AD9259531( int p0, int p1 ) { call::InvokeVoid( 0xDF8AF69AD9259531, p0, p1 ); } // call 0x1444CF530
	inline void _0xBB8C275AF34A2E1E( void * p0 ) { call::InvokeVoid( 0xBB8C275AF34A2E1E, p0 ); } // call 0x1444CF500
	inline void _0xE0C9334B1869D755( bool p0 ) { call::InvokeVoid( 0xE0C9334B1869D755, p0 ); } // call 0x1444CF4E0
	inline void _0x07ADF76021B07857( bool p0 ) { call::InvokeVoid( 0x07ADF76021B07857, p0 ); } // call 0x1444CF4C0
	inline void _0xA3F41E9C9B19696D( bool p0 ) { call::InvokeVoid( 0xA3F41E9C9B19696D, p0 ); } // call 0x1444CF4A0
	inline void _0x2393355D4F340732( float p0 ) { call::InvokeVoid( 0x2393355D4F340732, p0 ); } // call 0x1444CF480
	inline void _0x0A0B3C3BB7F62F27( bool p0 ) { call::InvokeVoid( 0x0A0B3C3BB7F62F27, p0 ); } // call 0x1444CF460
	inline void _0xAB3E6B51C60B5BE5( int p0 ) { call::InvokeVoid( 0xAB3E6B51C60B5BE5, p0 ); } // call 0x1444CF440
	inline void _0xF9C7B0603C5413B9( int p0 ) { call::InvokeVoid( 0xF9C7B0603C5413B9, p0 ); } // call 0x1444CF420
	inline void _0xFFA7F63EF8C094CD( bool p0 ) { call::InvokeVoid( 0xFFA7F63EF8C094CD, p0 ); } // call 0x1444CF400
	inline void _0xB819FB65FCC30E80( bool p0 ) { call::InvokeVoid( 0xB819FB65FCC30E80, p0 ); } // call 0x1444CF3E0
	inline void _0x85F3D981AA4FEC6E( void * p0 ) { call::InvokeVoid( 0x85F3D981AA4FEC6E, p0 ); } // call 0x1444CF3C0
	inline void _0x4A35BECC7F043BEC( bool p0 ) { call::InvokeVoid( 0x4A35BECC7F043BEC, p0 ); } // call 0x1444CF3A0
	inline void _0x42E150EA5A2EFDD7( void * p0 ) { call::InvokeVoid( 0x42E150EA5A2EFDD7, p0 ); } // call 0x1444CF360
	inline void _0xF485F847455766CC( int p0 ) { call::InvokeVoid( 0xF485F847455766CC, p0 ); } // call 0x1444CF340
	inline void _0x496DE455D1CA1F5A( int p0 ) { call::InvokeVoid( 0x496DE455D1CA1F5A, p0 ); } // call 0x1444CF320
	inline void _0x47BEEDF1889C9B01( int p0 ) { call::InvokeVoid( 0x47BEEDF1889C9B01, p0 ); } // call 0x1444CF300
	inline void _0xE7D98FE45D1F8AA9( bool p0 ) { call::InvokeVoid( 0xE7D98FE45D1F8AA9, p0 ); } // call 0x1444CF2E0
	inline void _0x17C0A88F751A05B8( bool p0 ) { call::InvokeVoid( 0x17C0A88F751A05B8, p0 ); } // call 0x1444CF2C0
	inline void _0x5759F88045FD963B( int p0 ) { call::InvokeVoid( 0x5759F88045FD963B, p0 ); } // call 0x1444CF2A0
	inline void _0x63DCA37ACEEB4F2E( bool p0 ) { call::InvokeVoid( 0x63DCA37ACEEB4F2E, p0 ); } // call 0x1444CF280
	inline void _0xCFD6BFD1A35A78BB( bool p0 ) { call::InvokeVoid( 0xCFD6BFD1A35A78BB, p0 ); } // call 0x1444CF260
	inline bool _0x5E846A0948D8F87E( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x5E846A0948D8F87E, p0, p1 ) != 0; } // call 0x1444CF1F0
	inline void _0x5D7C108BC74F3DF9( int p0 ) { call::InvokeVoid( 0x5D7C108BC74F3DF9, p0 ); } // call 0x1444CF1D0
	inline void _0xA13EF22DF0391F39( int p0 ) { call::InvokeVoid( 0xA13EF22DF0391F39, p0 ); } // call 0x1444CF1B0
	inline void _0xAFF208DDC8B4C431( bool p0 ) { call::InvokeVoid( 0xAFF208DDC8B4C431, p0 ); } // call 0x1444CF190
	inline void _0x857775369522F3A0( bool p0 ) { call::InvokeVoid( 0x857775369522F3A0, p0 ); } // call 0x1444CF170
	inline void _0xA863083947C9A379( bool p0 ) { call::InvokeVoid( 0xA863083947C9A379, p0 ); } // call 0x1444CF150
	inline void _0x3762FC4AB11922A4( bool p0 ) { call::InvokeVoid( 0x3762FC4AB11922A4, p0 ); } // call 0x1444CF130
	inline void _0x5CDF5DE5F3CFF660( bool p0 ) { call::InvokeVoid( 0x5CDF5DE5F3CFF660, p0 ); } // call 0x1444CF110
	inline void _0xAC9301077972357B( int p0 ) { call::InvokeVoid( 0xAC9301077972357B, p0 ); } // call 0x1444CF0F0
	inline void _0x0FEB1DD85C7F7C88( bool p0 ) { call::InvokeVoid( 0x0FEB1DD85C7F7C88, p0 ); } // call 0x1444CF0D0
	inline void _0xA99153DE76E59E09( int p0 ) { call::InvokeVoid( 0xA99153DE76E59E09, p0 ); } // call 0x1444CF0B0
	inline void _0x9C03F8DA7678F4D7( bool p0 ) { call::InvokeVoid( 0x9C03F8DA7678F4D7, p0 ); } // call 0x1444CF090
	inline void _0x59C0A44CFA888289( bool p0 ) { call::InvokeVoid( 0x59C0A44CFA888289, p0 ); } // call 0x1444CF070
	inline void _0x878D83ABCF43CA9F( int p0 ) { call::InvokeVoid( 0x878D83ABCF43CA9F, p0 ); } // call 0x1444CF050
	inline void _0xBE8B351153531D78( int p0 ) { call::InvokeVoid( 0xBE8B351153531D78, p0 ); } // call 0x1444CF030
	inline void _0xFACDF60F3AFA851B( bool p0 ) { call::InvokeVoid( 0xFACDF60F3AFA851B, p0 ); } // call 0x1444CF010
	inline void _0x3588A5F8928F688C( int p0 ) { call::InvokeVoid( 0x3588A5F8928F688C, p0 ); } // call 0x1444CEFF0
	inline void _0x2BD60A8B614B9930( int p0 ) { call::InvokeVoid( 0x2BD60A8B614B9930, p0 ); } // call 0x1444CEFD0
	inline void _0xE315A1D13DBC3C79( bool p0 ) { call::InvokeVoid( 0xE315A1D13DBC3C79, p0 ); } // call 0x1444CEFB0
	inline void _0x839E2CE34F6E837D( void * p0 ) { call::InvokeVoid( 0x839E2CE34F6E837D, p0 ); } // call 0x1444CEF80
	inline void * _0x8D57FCA15522B1C4( int p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0x8D57FCA15522B1C4, p0, p1, p2, p3 ); } // call 0x1444CEE80
	inline bool _0xC05AC6E32BFBAC7F( int p0 ) { return call::Invoke<int>( 0xC05AC6E32BFBAC7F, p0 ) != 0; } // call 0x1444CEE30
	inline bool _0xD37D3779046E96A2( int p0 ) { return call::Invoke<int>( 0xD37D3779046E96A2, p0 ) != 0; } // call 0x1444CED90
	inline void _0xEB1A870A7237E037( int p0 ) { call::InvokeVoid( 0xEB1A870A7237E037, p0 ); } // call 0x1444CEC20
	inline void _0x74EC2C525D399F5C( void * p0 ) { call::InvokeVoid( 0x74EC2C525D399F5C, p0 ); } // call 0x141A1B1C0
	inline void _0xEA985A67AAF84F7A( int p0 ) { call::InvokeVoid( 0xEA985A67AAF84F7A, p0 ); } // call 0x14591E9B0
	inline void _0x373CB2F4F4390173( int p0 ) { call::InvokeVoid( 0x373CB2F4F4390173, p0 ); } // call 0x14591E9A0
	inline void _0x9C29E2041DC3644D( int p0, int p1 ) { call::InvokeVoid( 0x9C29E2041DC3644D, p0, p1 ); } // call 0x1444CE820
	inline void _DATABINDING_WRITE_DATA_BOOL( int p0, bool p1 ) { call::InvokeVoid( 0x6EFB988F547774B4, p0, p1 ); } // call 0x14193CF40
	inline void _DATABINDING_WRITE_DATA_FLOAT( int p0, float p1 ) { call::InvokeVoid( 0x14EA256C20AFB413, p0, p1 ); } // call 0x1444CE6F0
	inline void _DATABINDING_WRITE_DATA_INT( int p0, int p1 ) { call::InvokeVoid( 0xC8994726CCA3C094, p0, p1 ); } // call 0x141A5E1E0
	inline void _0x4D57816AC4DF0CF7() { call::InvokeVoid( 0x4D57816AC4DF0CF7 ); } // call 0x14588CF90
	inline void _0x503AFB4257B7612A() { call::InvokeVoid( 0x503AFB4257B7612A ); } // call 0x1457D1970
	inline bool _0x29C54BAFD6B2D9CC() { return call::Invoke<int>( 0x29C54BAFD6B2D9CC ) != 0; } // call 0x14136BBE0
	inline int _UI_PROMPT_REGISTER_BEGIN() { return call::Invoke<int>( 0xA5AE6BE6FB06821B ); } // call 0x14451D0A0
	inline void _UI_PROMPT_CLEAR_HORIZONTAL_ORIENTATION( int p0 ) { call::InvokeVoid( 0xBEBD6CD59F6ACA73, p0 ); } // call 0x14451D070
	inline void ACTIVATE_PHYSICS( const Guid & p0 ) { call::InvokeVoid( 0x0F1DF8CF8EFCEE52, p0 ); } // call 0x145E54090
	inline void _0x8A1A5522F534D835() { call::InvokeVoid( 0x8A1A5522F534D835 ); } // call 0x14451D040
	inline void _0xB3396977EDBC959E( const Guid & p0, float p1 ) { call::InvokeVoid( 0xB3396977EDBC959E, p0, p1 ); } // call 0x14451D020
	inline void _0x041DB127F268CA75( int p0, int p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x041DB127F268CA75, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x141C29100
	inline void _ADD_AMBIENT_AVOIDANCE_RESTRICTION( int p0, int p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x6B1BD1794A92BE59, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x145C038F0
	inline bool _0x9280FD4026166EFA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x9280FD4026166EFA, p0, p1 ) != 0; } // call 0x140350170
	inline void _0x916477ADD9DAFE41( int p0, int p1 ) { call::InvokeVoid( 0x916477ADD9DAFE41, p0, p1 ); } // call 0x14451CFD0
	inline bool _0x0B4FE790A3F92FF0( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x0B4FE790A3F92FF0, p0, p1 ) != 0; } // call 0x14451CF80
	inline int _0x11368BCD95E31E73() { return call::Invoke<int>( 0x11368BCD95E31E73 ); } // call 0x14451CF70
	inline void _0x029900C58121D059( void * p0 ) { call::InvokeVoid( 0x029900C58121D059, p0 ); } // call 0x1417B81E0
	inline void _0xCD4EDA6803090AFB( int p0, int p1 ) { call::InvokeVoid( 0xCD4EDA6803090AFB, p0, p1 ); } // call 0x14451CF30
	inline void _0x48226A6B6C29437C( int p0, int p1 ) { call::InvokeVoid( 0x48226A6B6C29437C, p0, p1 ); } // call 0x14451CEF0
	inline int _0xA484B343073ABC02( int p0, int p1 ) { return call::Invoke<int>( 0xA484B343073ABC02, p0, p1 ); } // call 0x1416F7D10
	inline void _ADD_PROP_SET_FOR_VEHICLE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x65D1A91527F0506E, p0, p1 ); } // call 0x14451CEA0
	inline void _0x93E73E756813D1D1( int p0 ) { call::InvokeVoid( 0x93E73E756813D1D1, p0 ); } // call 0x140DE89E0
	inline void _0x7242767019B55A14( int p0 ) { call::InvokeVoid( 0x7242767019B55A14, p0 ); } // call 0x14451CE90
	inline void _0x47843B2F01E68D8C( int p0, int p1 ) { call::InvokeVoid( 0x47843B2F01E68D8C, p0, p1 ); } // call 0x14451CE80
	inline void _0x4049F64BD9922282( int p0, int p1, float p2 ) { call::InvokeVoid( 0x4049F64BD9922282, p0, p1, p2 ); } // call 0x14451CE40
	inline void _0x708516B9C4A33070( int p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x708516B9C4A33070, p0, p1, p2 ); } // call 0x14451CE00
	inline void _0xF7C6A5E3507AB2AC( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0xF7C6A5E3507AB2AC, p0, p1, p2 ); } // call 0x14451CDC0
	inline void _0xB18B4F1089F9F7DD( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0xB18B4F1089F9F7DD, p0, p1, p2 ); } // call 0x14451CD80
	inline void _0xD8FF533273B5F9E3( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD8FF533273B5F9E3, p0, p1 ); } // call 0x14451CD50
	inline void _0xB15D6906AA057EBD( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0xB15D6906AA057EBD, p0, p1, p2 ); } // call 0x14451CCC0
	inline void _0xAE27153E35C785F7( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0xAE27153E35C785F7, p0, p1, p2 ); } // call 0x14451CC30
	inline void _0x00E281C3F67257A4( const Guid & p0, const Guid & p1, const Guid & p2, int p3 ) { call::InvokeVoid( 0x00E281C3F67257A4, p0, p1, p2, p3 ); } // call 0x14451CB90
	inline void _0x9CC36EC490BF8052( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0x9CC36EC490BF8052, p0, p1, p2 ); } // call 0x14451CB00
	inline void _0xBFA8DF38322848BE( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0xBFA8DF38322848BE, p0, p1, p2 ); } // call 0x14451CA70
	inline void _0x68F80E1C8592CDC2( const Guid & p0, const Guid & p1, const Guid & p2, void * p3, int p4 ) { call::InvokeVoid( 0x68F80E1C8592CDC2, p0, p1, p2, p3, p4 ); } // call 0x14451C9B0
	inline void _0x1371DE4D38730410( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { call::InvokeVoid( 0x1371DE4D38730410, p0, p1, p2, p3 ); } // call 0x14451C950
	inline void _0x8E837F46F857E020( const Guid & p0, const Guid & p1, const Guid & p2, int p3, bool p4 ) { call::InvokeVoid( 0x8E837F46F857E020, p0, p1, p2, p3, p4 ); } // call 0x14451C8A0
	inline void _0xA752236B2DB6B400( const Guid & p0, const Guid & p1, const Guid & p2, void * p3 ) { call::InvokeVoid( 0xA752236B2DB6B400, p0, p1, p2, p3 ); } // call 0x14451C7C0
	inline void _0x4A38EC146ADCB8B0( const Guid & p0, const Guid & p1, const Guid & p2, void * p3 ) { call::InvokeVoid( 0x4A38EC146ADCB8B0, p0, p1, p2, p3 ); } // call 0x14451C6E0
	inline void _0x88DEDACFB3A4908C( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6 ) { call::InvokeVoid( 0x88DEDACFB3A4908C, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14451C2D0
	inline bool _0xCE3B788D5B3C6F40( void * p0 ) { return call::Invoke<int>( 0xCE3B788D5B3C6F40, p0 ) != 0; } // call 0x1419DB3F0
	inline bool _0xBEC8F63383D6598D( const Guid & p0 ) { return call::Invoke<int>( 0xBEC8F63383D6598D, p0 ) != 0; } // call 0x14451C130
	inline int _0x8D79ED3867FA90AD( void * p0 ) { return call::Invoke<int>( 0x8D79ED3867FA90AD, p0 ); } // call 0x14451C0E0
	inline bool _0x16D2DC408C14D10D() { return call::Invoke<int>( 0x16D2DC408C14D10D ) != 0; } // call 0x14451C080
	inline void _0x438462BABCECC757() { call::InvokeVoid( 0x438462BABCECC757 ); } // call 0x14451C050
	inline void _0x6E60F4ABE40C58FF() { call::InvokeVoid( 0x6E60F4ABE40C58FF ); } // call 0x14451C020
	inline void _0x99B14885FE70BBDB( float p0 ) { call::InvokeVoid( 0x99B14885FE70BBDB, p0 ); } // call 0x14451BFD0
	inline bool _0x0BA06E2224DE73DF( float p0, float p1 ) { return call::Invoke<int>( 0x0BA06E2224DE73DF, p0, p1 ) != 0; } // call 0x14451BEF0
	inline void _0xD53B89EF900F8F54( int p0, int p1 ) { call::InvokeVoid( 0xD53B89EF900F8F54, p0, p1 ); } // call 0x14451BEB0
	inline void _0xCB97AF87361838B0( int p0 ) { call::InvokeVoid( 0xCB97AF87361838B0, p0 ); } // call 0x14451BEA0
	inline void VI_CHARGE_SPECIAL_ABILITY( const Guid & p0, int p1, float p2, int p3, int p4 ) { call::InvokeVoid( 0x8C63A2329E25363C, p0, p1, p2, p3, p4 ); } // call 0x145AB51B0
	inline bool _0xEC17F3A2877D9F8F() { return call::Invoke<int>( 0xEC17F3A2877D9F8F ) != 0; } // call 0x14451BE20
	inline bool _0xC5764EFA71F1EF0D( int p0 ) { return call::Invoke<int>( 0xC5764EFA71F1EF0D, p0 ) != 0; } // call 0x141642A70
	inline void _0x39409F8B32EAC52D() { call::InvokeVoid( 0x39409F8B32EAC52D ); } // call 0x14451BE10
	inline void _0x96291E167A78F88C() { call::InvokeVoid( 0x96291E167A78F88C ); } // call 0x14451BE00
	inline void SET_PLAYER_MODEL( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0x895CEAF912BFC7FF, p0, p1, p2 ); } // call 0x14451BDA0
	inline bool _0xA0A1CFBB9A79C349( int p0, bool p1, bool p2, bool p3, void * p4, int p5 ) { return call::Invoke<int>( 0xA0A1CFBB9A79C349, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x14451BCD0
	inline bool CHANGE_PLAYER_PED( void * p0, const Guid & p1, bool p2, bool p3, int p4 ) { return call::Invoke<int>( 0x0AB768C90340657C, p0, p1, p2, p3, p4 ) != 0; } // call 0x14451BC50
	inline void _0x70FC2BB90F213B00( int p0 ) { call::InvokeVoid( 0x70FC2BB90F213B00, p0 ); } // call 0x14451BC10
	inline void _0x7AF79158288C46A1( int p0 ) { call::InvokeVoid( 0x7AF79158288C46A1, p0 ); } // call 0x14451BBF0
	inline void _0xF4FB321CE3D5FBE7() { call::InvokeVoid( 0xF4FB321CE3D5FBE7 ); } // call 0x14451BBE0
	inline void _0x1AA6FC204BED798C() { call::InvokeVoid( 0x1AA6FC204BED798C ); } // call 0x14451BBD0
	inline void _0x110A18B434463D0D( int p0 ) { call::InvokeVoid( 0x110A18B434463D0D, p0 ); } // call 0x14451BBC0
	inline void _0xAA022C2DAAC91D0E() { call::InvokeVoid( 0xAA022C2DAAC91D0E ); } // call 0x14451BBA0
	inline void _0x1C8DAE92414C774E( const Guid & p0 ) { call::InvokeVoid( 0x1C8DAE92414C774E, p0 ); } // call 0x14451BB50
	inline void _0xE79FE3E332369F3B( int p0 ) { call::InvokeVoid( 0xE79FE3E332369F3B, p0 ); } // call 0x14451BB20
	inline void _0x485EF7B40D5F9D9C( int p0 ) { call::InvokeVoid( 0x485EF7B40D5F9D9C, p0 ); } // call 0x14451BB00
	inline void _0x39D4C7A1A4BE6172( void * p0 ) { call::InvokeVoid( 0x39D4C7A1A4BE6172, p0 ); } // call 0x14451BAD0
	inline void _0xB9A521A73F697B8F( int p0 ) { call::InvokeVoid( 0xB9A521A73F697B8F, p0 ); } // call 0x14451BAA0
	inline void _0xEB7B262E17C63AED( int p0 ) { call::InvokeVoid( 0xEB7B262E17C63AED, p0 ); } // call 0x14451BA70
	inline void _0xF93FE5615A3D1926( int p0 ) { call::InvokeVoid( 0xF93FE5615A3D1926, p0 ); } // call 0x14451BA40
	inline void _0x6AF9F7BD3763C8DE( int p0 ) { call::InvokeVoid( 0x6AF9F7BD3763C8DE, p0 ); } // call 0x14451BA10
	inline void _0xD918A29DFF970F1C( int p0 ) { call::InvokeVoid( 0xD918A29DFF970F1C, p0 ); } // call 0x14451B9E0
	inline void _0xE395CAB147DE2867( int p0 ) { call::InvokeVoid( 0xE395CAB147DE2867, p0 ); } // call 0x14451B990
	inline void _0xFD4934121AAD0D2C( int p0 ) { call::InvokeVoid( 0xFD4934121AAD0D2C, p0 ); } // call 0x14451B970
	inline void _0x9D88EF5E0845B08C( int p0 ) { call::InvokeVoid( 0x9D88EF5E0845B08C, p0 ); } // call 0x14451B940
	inline void _0xBF64780B15DB456B( int p0 ) { call::InvokeVoid( 0xBF64780B15DB456B, p0 ); } // call 0x14451B910
	inline void _0x9DBF793AA7A8D112( int p0, const Guid & p1 ) { call::InvokeVoid( 0x9DBF793AA7A8D112, p0, p1 ); } // call 0x14451B8E0
	inline void _0xA3F8F2105652CAD0( int p0, const Guid & p1 ) { call::InvokeVoid( 0xA3F8F2105652CAD0, p0, p1 ); } // call 0x14451B870
	inline void _0xCC6B9B7C4603EBF7() { call::InvokeVoid( 0xCC6B9B7C4603EBF7 ); } // call 0x14451B850
	inline void _0x2B3D885A120B181C() { call::InvokeVoid( 0x2B3D885A120B181C ); } // call 0x14451B830
	inline void _0x7BAA80094083D246( int p0, int p1 ) { call::InvokeVoid( 0x7BAA80094083D246, p0, p1 ); } // call 0x14451B820
	inline void _0xCCFB5B184D9361EA( int p0, int p1, int p2 ) { call::InvokeVoid( 0xCCFB5B184D9361EA, p0, p1, p2 ); } // call 0x14451B7E0
	inline void _0x7AB3709D6F72B48D( void * p0 ) { call::InvokeVoid( 0x7AB3709D6F72B48D, p0 ); } // call 0x14451B790
	inline void _0xA029F63007796864( void * p0, bool p1 ) { call::InvokeVoid( 0xA029F63007796864, p0, p1 ); } // call 0x14451B700
	inline void _0xA0AE833CB17398C0( void * p0 ) { call::InvokeVoid( 0xA0AE833CB17398C0, p0 ); } // call 0x14451B6C0
	inline void _0xEE562930C77C6B6D() { call::InvokeVoid( 0xEE562930C77C6B6D ); } // call 0x14451B690
	inline void _0x415CCE4D7FD22084() { call::InvokeVoid( 0x415CCE4D7FD22084 ); } // call 0x14451B680
	inline void _0x1801667A89FC9FD1() { call::InvokeVoid( 0x1801667A89FC9FD1 ); } // call 0x14451B670
	inline void _0xFCD4AB663A57F260() { call::InvokeVoid( 0xFCD4AB663A57F260 ); } // call 0x14451B660
	inline void _0x9873BFAF9451F639( int p0, int p1, int p2 ) { call::InvokeVoid( 0x9873BFAF9451F639, p0, p1, p2 ); } // call 0x14451B600
	inline void _0xD4FAA52DC6CF1944( int p0, int p1 ) { call::InvokeVoid( 0xD4FAA52DC6CF1944, p0, p1 ); } // call 0x14451B5A0
	inline void _0x8C2CE1A84EECE381( int p0 ) { call::InvokeVoid( 0x8C2CE1A84EECE381, p0 ); } // call 0x145F18570
	inline void _0x8362737567DEB4D1( void * p0 ) { call::InvokeVoid( 0x8362737567DEB4D1, p0 ); } // call 0x14451B560
	inline void _0xC1414CDE12049AED( bool p0, int p1 ) { call::InvokeVoid( 0xC1414CDE12049AED, p0, p1 ); } // call 0x14451B530
	inline void _0x1F402CF6851761F3( void * p0, const Guid & p1, int p2, void * p3, void * p4, const Guid & p5, const Guid & p6, int p7, float p8 ) { call::InvokeVoid( 0x1F402CF6851761F3, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x14451B3A0
	inline void _0x1C4C804DE367770C( void * p0, const Guid & p1, int p2, void * p3, void * p4, int p5, const Guid & p6, const Guid & p7, int p8, float p9, const Guid & p10 ) { call::InvokeVoid( 0x1C4C804DE367770C, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x14451B1D0
	inline void _0xB7A6FCE3C95BF442( void * p0, const Guid & p1, int p2, void * p3, void * p4, const Guid & p5, const Guid & p6, int p7, float p8 ) { call::InvokeVoid( 0xB7A6FCE3C95BF442, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x14451B040
	inline void _0x53B7109E57A7520A( void * p0, const Guid & p1, int p2, void * p3, void * p4, int p5, const Guid & p6, const Guid & p7, int p8, float p9, const Guid & p10 ) { call::InvokeVoid( 0x53B7109E57A7520A, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x14451AB20
	inline void _0xB2320252A44A6C95( void * p0, const Guid & p1, int p2, const Guid & p3, const Guid & p4, int p5, float p6 ) { call::InvokeVoid( 0xB2320252A44A6C95, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14451A930
	inline void _0x1D5E427E8092F3F2( void * p0, const Guid & p1, int p2, const Guid & p3, const Guid & p4, int p5 ) { call::InvokeVoid( 0x1D5E427E8092F3F2, p0, p1, p2, p3, p4, p5 ); } // call 0x14451A620
	inline void _0x901C13EBF2873B42() { call::InvokeVoid( 0x901C13EBF2873B42 ); } // call 0x14451A5F0
	inline void _DELETE_PROP_SET( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xAA26284BA753E8C5, p0, p1 ); } // call 0x14451A550
	inline void DISABLE_AMBIENT_ROAD_POPULATION( bool p0, bool p1 ) { call::InvokeVoid( 0x577DA37A39233D5C, p0, p1 ); } // call 0x14451A520
	inline void _0xE9017602FFA7F6F6( const Guid & p0 ) { call::InvokeVoid( 0xE9017602FFA7F6F6, p0 ); } // call 0x14451A4D0
	inline void _0x4B82B05DFBDE3A99( const Guid & p0, int p1 ) { call::InvokeVoid( 0x4B82B05DFBDE3A99, p0, p1 ); } // call 0x1420F4F40
	inline void _0xC42B2DC782D405C1( void * p0 ) { call::InvokeVoid( 0xC42B2DC782D405C1, p0 ); } // call 0x14451A4C0
	inline void DISABLE_PLAYER_FIRING() { call::InvokeVoid( 0x2A060376D68F6D60 ); } // call 0x14451A430
	inline void _DISABLE_PLAYER_INTERACTIVE_FOCUS_PRESET( void * p0, int p1 ) { call::InvokeVoid( 0xBDA0EE0E3985B6EF, p0, p1 ); } // call 0x14451A3D0
	inline bool _0xE46A622DC81984BA( const Guid & p0 ) { return call::Invoke<int>( 0xE46A622DC81984BA, p0 ) != 0; } // call 0x14451A380
	inline bool _IS_ENTITY_AN_OBJECT( const Guid & p0 ) { return call::Invoke<int>( 0x59E344EF18B41429, p0 ) != 0; } // call 0x14451A340
	inline bool _0x2C9322C3CB89E22B() { return call::Invoke<int>( 0x2C9322C3CB89E22B ) != 0; } // call 0x14451A300
	inline bool _0xCDF221B2A7A3610B() { return call::Invoke<int>( 0xCDF221B2A7A3610B ) != 0; } // call 0x14451A2C0
	inline bool _0x9552894B7CC68A7F( int p0 ) { return call::Invoke<int>( 0x9552894B7CC68A7F, p0 ) != 0; } // call 0x140EA6C20
	inline void _0xBEF170AE2373F20A( bool p0, int p1 ) { call::InvokeVoid( 0xBEF170AE2373F20A, p0, p1 ); } // call 0x145F18500
	inline void ENABLE_AMBIENT_ROAD_POPULATION() { call::InvokeVoid( 0x1ADD715E436F420B ); } // call 0x14451A2A0
	inline void _0xC69645F312B47851( const Guid & p0 ) { call::InvokeVoid( 0xC69645F312B47851, p0 ); } // call 0x14451A250
	inline void _0x340CF0692023033A( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x340CF0692023033A, p0, p1 ); } // call 0x14451A220
	inline void BREAK_ENTITY_GLASS( const Guid & p0, const Guid & p1, float p2, const Guid & p3, void * p4, int p5, int p6 ) { call::InvokeVoid( 0x091CF70CD19B72E9, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14451A100
	inline int _0xE8A7CD184204D724( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xE8A7CD184204D724, p0, p1 ); } // call 0x1420F4F00
	inline int _0xA329CEFA3BB3FA7B( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0xA329CEFA3BB3FA7B, p0, p1, p2 ); } // call 0x14451A090
	inline int _0xA3C873D702F76FFD( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA3C873D702F76FFD, p0, p1 ); } // call 0x145E53FE0
	inline bool _0xEAF13A1328424614( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xEAF13A1328424614, p0, p1 ) != 0; } // call 0x14451A030
	inline int _0x521CC3260FDCB250( const Guid & p0, float p1, bool p2 ) { return call::Invoke<int>( 0x521CC3260FDCB250, p0, p1, p2 ); } // call 0x145BEF220
	inline void _0xDC6C6D4CFDF3DA2C( int p0, int p1, const Guid & p2, void * p3 ) { call::InvokeVoid( 0xDC6C6D4CFDF3DA2C, p0, p1, p2, p3 ); } // call 0x1416B7710
	inline int _0x8EF2A9CC2B86553B( int p0 ) { return call::Invoke<int>( 0x8EF2A9CC2B86553B, p0 ); } // call 0x141232B50
	inline int _0xD833EE07CA6271BA( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xD833EE07CA6271BA, p0, p1, p2 ); } // call 0x1420F4E80
	inline int _0xCF43114C7FD28FEB( int p0, void * p1 ) { return call::Invoke<int>( 0xCF43114C7FD28FEB, p0, p1 ); } // call 0x141456410
	inline void SET_AIR_DRAG_MULTIPLIER_FOR_PLAYERS_VEHICLE( void * p0, float p1 ) { call::InvokeVoid( 0x17B625E9A259AFF0, p0, p1 ); } // call 0x144519FE0
	inline void _0xA5DA8EB6B033F543( int p0 ) { call::InvokeVoid( 0xA5DA8EB6B033F543, p0 ); } // call 0x144519FA0
	inline void _0xBDC33D7F6BA9DD3A( int p0, int p1 ) { call::InvokeVoid( 0xBDC33D7F6BA9DD3A, p0, p1 ); } // call 0x144519F50
	inline Vec3 GET_CGOFFSET( const Guid & p0 ) { return call::Invoke<Vec3>( 0x585CC9ED7DEB5B4A, p0 ); } // call 0x144519EE0
	inline bool _0x1F6B8D1CC1523151() { return call::Invoke<int>( 0x1F6B8D1CC1523151 ) != 0; } // call 0x141642A60
	inline Guid _0x86E980AF00D63A34( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x86E980AF00D63A34, p0, p1, p2 ); } // call 0x144519E30
	inline Guid _0xFDE11307F8943145( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0xFDE11307F8943145, p0, p1, p2 ); } // call 0x144519D20
	inline bool _0x9DD1D317E14F1501( void * p0 ) { return call::Invoke<int>( 0x9DD1D317E14F1501, p0 ) != 0; } // call 0x144519CB0
	inline bool _0xA427E8865CE9C046( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xA427E8865CE9C046, p0, p1, p2 ) != 0; } // call 0x144518B00
	inline float _0x2E1C42EE7BB4BCA2( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x2E1C42EE7BB4BCA2, p0, p1 ); } // call 0x144518AA0
	inline int _0x726FFB7950D1EB82() { return call::Invoke<int>( 0x726FFB7950D1EB82 ); } // call 0x1420F4E60
	inline bool _0x4C4D76F1366EEE3A( void * p0, int p1 ) { return call::Invoke<int>( 0x4C4D76F1366EEE3A, p0, p1 ) != 0; } // call 0x1413BE360
	inline float _0xF7ADED1969731342( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xF7ADED1969731342, p0, p1 ); } // call 0x144518A40
	inline float _0x1BBAD5B14554E7F0( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x1BBAD5B14554E7F0, p0, p1 ); } // call 0x1445189E0
	inline int _GET_ENTITIES_FROM_PROP_SET( const Guid & p0, int p1, void * p2, bool p3, int p4 ) { return call::Invoke<int>( 0x9F01F96A8C7D8E49, p0, p1, p2, p3, p4 ); } // call 0x144518940
	inline bool GET_ENTITY_PLAYER_IS_FREE_AIMING_AT( void * p0, void * p1 ) { return call::Invoke<int>( 0xF47CF152597E83EE, p0, p1 ) != 0; } // call 0x1445188C0
	inline Guid _0x2BFC148BF0492F25( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x2BFC148BF0492F25, p0, p1, p2 ); } // call 0x1445187B0
	inline Guid _0x2785B3FB4295D0FA( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x2785B3FB4295D0FA, p0, p1, p2 ); } // call 0x1445186A0
	inline Guid _0x85AE99BD03132B2C( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x85AE99BD03132B2C, p0, p1, p2 ); } // call 0x144518590
	inline Guid _0x2C9486A292777E21( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x2C9486A292777E21, p0, p1, p2 ); } // call 0x144518480
	inline Guid _0xD708C40729D70744( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0xD708C40729D70744, p0, p1, p2 ); } // call 0x144518370
	inline int _0x655434928AD8173A() { return call::Invoke<int>( 0x655434928AD8173A ); } // call 0x144518350
	inline Guid _0x924D50736A78FDA3( int p0, int p1 ) { return call::Invoke<Guid>( 0x924D50736A78FDA3, p0, p1 ); } // call 0x144518250
	inline Guid _0x7EE9354ECFC00A3E( int p0, int p1 ) { return call::Invoke<Guid>( 0x7EE9354ECFC00A3E, p0, p1 ); } // call 0x144518150
	inline Guid _0x81117D3AD6C08F2B( int p0, int p1 ) { return call::Invoke<Guid>( 0x81117D3AD6C08F2B, p0, p1 ); } // call 0x144518050
	inline Guid _0x0CA73D1CBCB7EB67( int p0, int p1 ) { return call::Invoke<Guid>( 0x0CA73D1CBCB7EB67, p0, p1 ); } // call 0x144517F50
	inline Guid _0x094D350D658FC9FF( int p0, int p1 ) { return call::Invoke<Guid>( 0x094D350D658FC9FF, p0, p1 ); } // call 0x144517E50
	inline int _0xD55730B001DAFE90() { return call::Invoke<int>( 0xD55730B001DAFE90 ); } // call 0x145925FC0
	inline bool _0xBBCAC00C33D6CC3C( int p0 ) { return call::Invoke<int>( 0xBBCAC00C33D6CC3C, p0 ) != 0; } // call 0x144517E20
	inline bool _GET_HAS_PLAYER_DISCOVERED_CHARACTER_NAME_SP( void * p0, int p1, int p2 ) { return call::Invoke<int>( 0x84F88E65F88D0782, p0, p1, p2 ) != 0; } // call 0x1420F4E20
	inline bool _0xD77E69A98E3441C5( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0xD77E69A98E3441C5, p0, p1 ) != 0; } // call 0x140D35050
	inline bool _0x17E941E849DD4541( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x17E941E849DD4541, p0, p1 ) != 0; } // call 0x140350170
	inline bool _0x5592CCAF054A92DA( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x5592CCAF054A92DA, p0, p1 ) != 0; } // call 0x140350170
	inline bool _0xA76AA64F6CC38FB0( void * p0, int p1, int p2 ) { return call::Invoke<int>( 0xA76AA64F6CC38FB0, p0, p1, p2 ) != 0; } // call 0x144517D60
	inline bool _0xA7C0B864E78AE16B( int p0, int p1 ) { return call::Invoke<int>( 0xA7C0B864E78AE16B, p0, p1 ) != 0; } // call 0x1420F4E10
	inline int _0xECFE09382F8125E7() { return call::Invoke<int>( 0xECFE09382F8125E7 ); } // call 0x144517D40
	inline int _0x9914C97A3B571487() { return call::Invoke<int>( 0x9914C97A3B571487 ); } // call 0x144517D20
	inline int _0x9021C1961FBF4B10() { return call::Invoke<int>( 0x9021C1961FBF4B10 ); } // call 0x145E53F60
	inline int _0x7B0EB0FC814EBD45() { return call::Invoke<int>( 0x7B0EB0FC814EBD45 ); } // call 0x145804C50
	inline float _0x78981250A8645F75( int p0 ) { return call::Invoke<float>( 0x78981250A8645F75, p0 ); } // call 0x144516F10
	inline int _0x70F28D9770A7C5A7( const Guid & p0 ) { return call::Invoke<int>( 0x70F28D9770A7C5A7, p0 ); } // call 0x144517CA0
	inline bool _0xD23AE8BF4D6DF467( int p0, void * p1 ) { return call::Invoke<int>( 0xD23AE8BF4D6DF467, p0, p1 ) != 0; } // call 0x144517C70
	inline int _0x53D9A003883D029E( int p0 ) { return call::Invoke<int>( 0x53D9A003883D029E, p0 ); } // call 0x144517C10
	inline bool _0xDFE5F354C7FB0E05( int p0 ) { return call::Invoke<int>( 0xDFE5F354C7FB0E05, p0 ) != 0; } // call 0x144517C00
	inline bool _0xAD3F87AD7F34AACB( int p0 ) { return call::Invoke<int>( 0xAD3F87AD7F34AACB, p0 ) != 0; } // call 0x144517AD0
	inline bool _0xC1E644041A135A95( int p0 ) { return call::Invoke<int>( 0xC1E644041A135A95, p0 ) != 0; } // call 0x145E53F00
	inline bool _0xE3CE3A8A20411C7B( void * p0 ) { return call::Invoke<int>( 0xE3CE3A8A20411C7B, p0 ) != 0; } // call 0x144517AA0
	inline bool _0xBD8101C828AA9FE6( void * p0, void * p1 ) { return call::Invoke<int>( 0xBD8101C828AA9FE6, p0, p1 ) != 0; } // call 0x144517960
	inline float _0xCDAED99FBCB2B2F2( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xCDAED99FBCB2B2F2, p0, p1 ); } // call 0x144517900
	inline int _0x1E2C169EA3892D5A( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x1E2C169EA3892D5A, p0, p1 ); } // call 0x1445178A0
	inline void * _0x3531BD2E5850AD1F() { return call::Invoke<void *>( 0x3531BD2E5850AD1F ); } // call 0x144517860
	inline float _0x0C1B0CE52D9F9DE1( int p0 ) { return call::Invoke<float>( 0x0C1B0CE52D9F9DE1, p0 ); } // call 0x144517840
	inline float _0xB2CAE6886EA68034( int p0 ) { return call::Invoke<float>( 0xB2CAE6886EA68034, p0 ); } // call 0x144517820
	inline Guid _0xE8F471CCECC1DDA3( int p0 ) { return call::Invoke<Guid>( 0xE8F471CCECC1DDA3, p0 ); } // call 0x1445177E0
	inline int _0x5C24185C34EB3087() { return call::Invoke<int>( 0x5C24185C34EB3087 ); } // call 0x1445177C0
	inline float _0x67EC1C807B7699DB( int p0 ) { return call::Invoke<float>( 0x67EC1C807B7699DB, p0 ); } // call 0x1445177A0
	inline bool _0xC9FF06A12F33D1D1( int p0 ) { return call::Invoke<int>( 0xC9FF06A12F33D1D1, p0 ) != 0; } // call 0x144517780
	inline Guid _0x37BAD22ED3EDE178( int p0 ) { return call::Invoke<Guid>( 0x37BAD22ED3EDE178, p0 ); } // call 0x144517760
	inline int _0x93E605BB2CA1AE3F() { return call::Invoke<int>( 0x93E605BB2CA1AE3F ); } // call 0x144517750
	inline void * _0x7ED12AA35AEFA0C9( void * p0 ) { return call::Invoke<void *>( 0x7ED12AA35AEFA0C9, p0 ); } // call 0x144517720
	inline int _0x97A19F4DC914609B( void * p0 ) { return call::Invoke<int>( 0x97A19F4DC914609B, p0 ); } // call 0x1445176F0
	inline float _0xF4B208C4B724634B( void * p0 ) { return call::Invoke<float>( 0xF4B208C4B724634B, p0 ); } // call 0x1445176C0
	inline int _0xFBA93D8672D24441( void * p0 ) { return call::Invoke<int>( 0xFBA93D8672D24441, p0 ); } // call 0x144517690
	inline int _0x8869149D210074DD( void * p0 ) { return call::Invoke<int>( 0x8869149D210074DD, p0 ); } // call 0x144517660
	inline bool _0xA5D62948F380AB65( int p0 ) { return call::Invoke<int>( 0xA5D62948F380AB65, p0 ) != 0; } // call 0x144517640
	inline bool _0x56FE0B2B53CD3EE7( int p0 ) { return call::Invoke<int>( 0x56FE0B2B53CD3EE7, p0 ) != 0; } // call 0x144517620
	inline bool _0x9C19A5E2E977D6C3( int p0 ) { return call::Invoke<int>( 0x9C19A5E2E977D6C3, p0 ) != 0; } // call 0x144517600
	inline float _0x1B7E4CAC5E23FB0F( int p0 ) { return call::Invoke<float>( 0x1B7E4CAC5E23FB0F, p0 ); } // call 0x144516E20
	inline float _0x5EB85DCA9490F214() { return call::Invoke<float>( 0x5EB85DCA9490F214 ); } // call 0x1445175F0
	inline int _0xCE7040474F13BC24() { return call::Invoke<int>( 0xCE7040474F13BC24 ); } // call 0x1445175E0
	inline int _0x9385820775FF5704( int p0, int p1 ) { return call::Invoke<int>( 0x9385820775FF5704, p0, p1 ); } // call 0x1445175B0
	inline int _0xE0746C9CC3C338A1( int p0, int p1 ) { return call::Invoke<int>( 0xE0746C9CC3C338A1, p0, p1 ); } // call 0x144517580
	inline Guid _0x11B15EEA1371A386( int p0 ) { return call::Invoke<Guid>( 0x11B15EEA1371A386, p0 ); } // call 0x144517540
	inline int _0x62AEE2205EAFFC15( int p0 ) { return call::Invoke<int>( 0x62AEE2205EAFFC15, p0 ); } // call 0x144517520
	inline int GET_NUM_MODELS_IN_POPULATION_SET( int p0 ) { return call::Invoke<int>( 0x2F1B8A9B5E1CE8E1, p0 ); } // call 0x14581F010
	inline int _0xA95B3C2418E398C3( const Guid & p0 ) { return call::Invoke<int>( 0xA95B3C2418E398C3, p0 ); } // call 0x1445174D0
	inline Guid VI_GET_SECONDARY_PLAYER_PED() { return call::Invoke<Guid>( 0xDA47D31E9BE29968 ); } // call 0x1420F4DB0
	inline int _0xD619914E19AA62DD() { return call::Invoke<int>( 0xD619914E19AA62DD ); } // call 0x1445174B0
	inline void * GET_PED_MODEL_NAME_IN_POPULATION_SET( int p0, int p1 ) { return call::Invoke<void *>( 0xCC48EC61C1505E3A, p0, p1 ); } // call 0x145E53EC0
	inline int VI_GET_PLAYER_CHARACTER_HASH( void * p0 ) { return call::Invoke<int>( 0x6BB683FC651CCE47, p0 ); } // call 0x1420F4D80
	inline bool _0xC60B3730990C83E4( void * p0, void * p1 ) { return call::Invoke<int>( 0xC60B3730990C83E4, p0, p1 ) != 0; } // call 0x1445173D0
	inline bool _0xB845C964C7984C2E( void * p0, void * p1 ) { return call::Invoke<int>( 0xB845C964C7984C2E, p0, p1 ) != 0; } // call 0x144517360
	inline bool _0x27CA06ED6F004954( void * p0 ) { return call::Invoke<int>( 0x27CA06ED6F004954, p0 ) != 0; } // call 0x144517320
	inline bool _0xB012E921F1238E28( void * p0 ) { return call::Invoke<int>( 0xB012E921F1238E28, p0 ) != 0; } // call 0x1445172D0
	inline void * _0x55413AD8FBD994C2( int p0, int p1, int p2, void * p3 ) { return call::Invoke<void *>( 0x55413AD8FBD994C2, p0, p1, p2, p3 ); } // call 0x1445172A0
	inline int _0x5E40D52A15D002D1( int p0, void * p1 ) { return call::Invoke<int>( 0x5E40D52A15D002D1, p0, p1 ); } // call 0x144517270
	inline void * _0xA55825FFCF7E16EF( void * p0 ) { return call::Invoke<void *>( 0xA55825FFCF7E16EF, p0 ); } // call 0x140930000
	inline void * _0x27BFC989DE9F7B5B( int p0, int p1, void * p2 ) { return call::Invoke<void *>( 0x27BFC989DE9F7B5B, p0, p1, p2 ); } // call 0x144517240
	inline void * _0x2F989D7004B07C3F( int p0, int p1, int p2, void * p3 ) { return call::Invoke<void *>( 0x2F989D7004B07C3F, p0, p1, p2, p3 ); } // call 0x144517210
	inline int _0x446DD3A2601305CF( int p0 ) { return call::Invoke<int>( 0x446DD3A2601305CF, p0 ); } // call 0x1445171F0
	inline int _0xE6BEECFBD2FD1986( int p0, int p1 ) { return call::Invoke<int>( 0xE6BEECFBD2FD1986, p0, p1 ); } // call 0x14186DB90
	inline int _0xBBCCC7479BF59946( int p0, int p1 ) { return call::Invoke<int>( 0xBBCCC7479BF59946, p0, p1 ); } // call 0x1445171B0
	inline int _0xCA41C9B9C49CCCF3( int p0, int p1 ) { return call::Invoke<int>( 0xCA41C9B9C49CCCF3, p0, p1 ); } // call 0x144517120
	inline int _0xCF9B81F4F8A39054( int p0 ) { return call::Invoke<int>( 0xCF9B81F4F8A39054, p0 ); } // call 0x1445170F0
	inline float _0xADD262B0CC2E22FE( int p0 ) { return call::Invoke<float>( 0xADD262B0CC2E22FE, p0 ); } // call 0x144517060
	inline float _0xEDC25D1410AB9091( int p0, int p1 ) { return call::Invoke<float>( 0xEDC25D1410AB9091, p0, p1 ); } // call 0x144516FA0
	inline float _0xBF38FE57EEE3BFBE( int p0 ) { return call::Invoke<float>( 0xBF38FE57EEE3BFBE, p0 ); } // call 0x144516DD0
	inline int _0x2169896E21509C68( const Guid & p0 ) { return call::Invoke<int>( 0x2169896E21509C68, p0 ); } // call 0x144516DA0
	inline int _0x0CDE8ACB5D22736D( int p0 ) { return call::Invoke<int>( 0x0CDE8ACB5D22736D, p0 ); } // call 0x144516D70
	inline bool _0x71A21D7AE3FF7F6C( void * p0, void * p1 ) { return call::Invoke<int>( 0x71A21D7AE3FF7F6C, p0, p1 ) != 0; } // call 0x144516D00
	inline bool _GET_PLAYER_FREE_AIM_CLOSEST_ENTITY( void * p0, void * p1 ) { return call::Invoke<int>( 0x13EB5E998516C3BA, p0, p1 ) != 0; } // call 0x144516C90
	inline int GET_PLAYER_INDEX() { return call::Invoke<int>( 0x26A8372BB81C7A4F ); } // inline, always 0
	inline bool GET_PLAYER_INTERACTION_TARGET_ENTITY( void * p0, void * p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x3CD0DB1EC11E0857, p0, p1, p2, p3 ) != 0; } // call 0x1420F4C30
	inline Guid GET_PLAYER_PED( void * p0 ) { return call::Invoke<Guid>( 0x2DFE46C8D8A0DAA1, p0 ); } // call 0x1404B02E0
	inline float VI_GET_PLAYER_SPECIAL_ABILITY_AMOUNT( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xCB46515410D66217, p0, p1 ); } // call 0x144516C50
	inline bool GET_PLAYER_TARGET_ENTITY( void * p0, void * p1 ) { return call::Invoke<int>( 0x6637598F5199C222, p0, p1 ) != 0; } // call 0x1420F4BB0
	inline Guid GET_PLAYERS_LAST_VEHICLE() { return call::Invoke<Guid>( 0xF4F4E615D069188D ); } // call 0x1420F4B40
	inline int _0x57CE93EFA49B9295( int p0, int p1 ) { return call::Invoke<int>( 0x57CE93EFA49B9295, p0, p1 ); } // call 0x145E53E70
	inline void _0xCAD84A37FF790367( void * p0, void * p1 ) { call::InvokeVoid( 0xCAD84A37FF790367, p0, p1 ); } // call 0x144516A90
	inline bool _0x4433B5071F5FDAB2( int p0 ) { return call::Invoke<int>( 0x4433B5071F5FDAB2, p0 ) != 0; } // call 0x144516A70
	inline bool _0xE8EB16D7A1645CA2() { return call::Invoke<int>( 0xE8EB16D7A1645CA2 ) != 0; } // call 0x144516A10
	inline float _0xEF7E0783BE5A240B( int p0 ) { return call::Invoke<float>( 0xEF7E0783BE5A240B, p0 ); } // call 0x1445169E0
	inline float _0x4A845CCF34305926( int p0 ) { return call::Invoke<float>( 0x4A845CCF34305926, p0 ); } // call 0x1445169B0
	inline int _0x3BD829C2732F126A( int p0 ) { return call::Invoke<int>( 0x3BD829C2732F126A, p0 ); } // call 0x1445169A0
	inline int _0x079CC8ACD422F8FD() { return call::Invoke<int>( 0x079CC8ACD422F8FD ); } // call 0x145F184E0
	inline int _0x1042FF45EADB37E1() { return call::Invoke<int>( 0x1042FF45EADB37E1 ); } // call 0x145F184B0
	inline float _0x90E741FD01D39097() { return call::Invoke<float>( 0x90E741FD01D39097 ); } // call 0x145F18490
	inline int _0xEA6D2F94BF0EA4A4( int p0 ) { return call::Invoke<int>( 0xEA6D2F94BF0EA4A4, p0 ); } // call 0x144516960
	inline int _0xC1C129DDC33173A2( int p0 ) { return call::Invoke<int>( 0xC1C129DDC33173A2, p0 ); } // call 0x144516940
	inline int _0x96151F28F799DF19( int p0, int p1 ) { return call::Invoke<int>( 0x96151F28F799DF19, p0, p1 ); } // call 0x144516910
	inline Guid _0x7BD20023EF9828A2( int p0, int p1, int p2 ) { return call::Invoke<Guid>( 0x7BD20023EF9828A2, p0, p1, p2 ); } // call 0x1445168A0
	inline Guid _0x310E70095B7F69CA( int p0, int p1 ) { return call::Invoke<Guid>( 0x310E70095B7F69CA, p0, p1 ); } // call 0x144516850
	inline Guid _0xAFEFEECB03608D2A( int p0, int p1 ) { return call::Invoke<Guid>( 0xAFEFEECB03608D2A, p0, p1 ); } // call 0x144516800
	inline Guid _0x4F82B1292711B1BA( int p0, int p1 ) { return call::Invoke<Guid>( 0x4F82B1292711B1BA, p0, p1 ); } // call 0x1445167B0
	inline int _0x1686F04F5757B0FB() { return call::Invoke<int>( 0x1686F04F5757B0FB ); } // call 0x144516790
	inline int _0x77F6F7E56E58787C() { return call::Invoke<int>( 0x77F6F7E56E58787C ); } // call 0x144516770
	inline void _0x5E217FC139B197E3( int p0, void * p1 ) { call::InvokeVoid( 0x5E217FC139B197E3, p0, p1 ); } // call 0x144516640
	inline int _0xDAE6089FC1D93D22( int p0 ) { return call::Invoke<int>( 0xDAE6089FC1D93D22, p0 ); } // call 0x145A12400
	inline float _0x31E7474CF5A25DAC( int p0 ) { return call::Invoke<float>( 0x31E7474CF5A25DAC, p0 ); } // call 0x144516610
	inline float _0xFCF65A8A1F781AF0( int p0 ) { return call::Invoke<float>( 0xFCF65A8A1F781AF0, p0 ); } // call 0x1445165E0
	inline Guid _0x5C2CB31B3FF34ADB() { return call::Invoke<Guid>( 0x5C2CB31B3FF34ADB ); } // call 0x144516560
	inline int _0xCE0179A02562841D( void * p0, int p1, int p2 ) { return call::Invoke<int>( 0xCE0179A02562841D, p0, p1, p2 ); } // call 0x144516470
	inline float _0x3667B44F0B027E92( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x3667B44F0B027E92, p0, p1 ); } // call 0x144516410
	inline Guid _0xD17899AA468EB30F() { return call::Invoke<Guid>( 0xD17899AA468EB30F ); } // call 0x144516310
	inline int _0x8E7E5529D775CC9F( int p0 ) { return call::Invoke<int>( 0x8E7E5529D775CC9F, p0 ); } // call 0x1445162F0
	inline int _0x6FD083FFCF8D1155( int p0 ) { return call::Invoke<int>( 0x6FD083FFCF8D1155, p0 ); } // call 0x1445162C0
	inline float _0xDBC5FD94E329B1B7( int p0 ) { return call::Invoke<float>( 0xDBC5FD94E329B1B7, p0 ); } // call 0x144516290
	inline float _0x54EB353FB695866D( const Guid & p0 ) { return call::Invoke<float>( 0x54EB353FB695866D, p0 ); } // call 0x144516250
	inline int GET_TIME_SINCE_LAST_DEATH() { return call::Invoke<int>( 0xC8DE3428BE5FEAE4 ); } // call 0x144516230
	inline int GET_TIME_SINCE_PLAYER_DROVE_AGAINST_TRAFFIC( void * p0 ) { return call::Invoke<int>( 0x2914A92283CD0C67, p0 ); } // call 0x1445161F0
	inline int _0x7BEA0023BBB4007C( void * p0 ) { return call::Invoke<int>( 0x7BEA0023BBB4007C, p0 ); } // call 0x1445161B0
	inline int _0x67F00F0822E9711A( void * p0 ) { return call::Invoke<int>( 0x67F00F0822E9711A, p0 ); } // call 0x144516170
	inline int GET_TIME_SINCE_PLAYER_HIT_PED( void * p0 ) { return call::Invoke<int>( 0xA165B007F6008060, p0 ); } // call 0x144516130
	inline int GET_TIME_SINCE_PLAYER_HIT_VEHICLE( void * p0 ) { return call::Invoke<int>( 0x344BA8917949F47F, p0 ); } // call 0x1445160F0
	inline int _0x1AD78A0216DC5A93( void * p0 ) { return call::Invoke<int>( 0x1AD78A0216DC5A93, p0 ); } // call 0x1445160B0
	inline Guid _GET_VEHICLE_PROP_SET( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x9FD7FC1A31D53290, p0, p1 ); } // call 0x144515FE0
	inline float _0x3D2CC1941DB023F0( void * p0 ) { return call::Invoke<float>( 0x3D2CC1941DB023F0, p0 ); } // call 0x144515F80
	inline void _0xBB8CF52675D3F118( int p0 ) { call::InvokeVoid( 0xBB8CF52675D3F118, p0 ); } // call 0x144515F70
	inline void _0x2BE0C75F0255927C( int p0 ) { call::InvokeVoid( 0x2BE0C75F0255927C, p0 ); } // call 0x1420F4B20
	inline void _0x1E2183CFA8476A5B( int p0 ) { call::InvokeVoid( 0x1E2183CFA8476A5B, p0 ); } // call 0x1420F4B00
	inline void _0xEE180F2C60D99935( int p0 ) { call::InvokeVoid( 0xEE180F2C60D99935, p0 ); } // call 0x145E53E50
	inline void _0xE269CCAD7058F5EE( int p0 ) { call::InvokeVoid( 0xE269CCAD7058F5EE, p0 ); } // call 0x1420F4AE0
	inline bool _0xF1249BCCAA424A1E() { return call::Invoke<int>( 0xF1249BCCAA424A1E ) != 0; } // call 0x145F18480
	inline bool _0x36281907A619C964( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x36281907A619C964, p0, p1 ) != 0; } // call 0x144515EE0
	inline bool _0x28C9D763666638E0( int p0 ) { return call::Invoke<int>( 0x28C9D763666638E0, p0 ) != 0; } // call 0x144515E80
	inline bool _0x822CE9FAF9E9B7DE( bool p0 ) { return call::Invoke<int>( 0x822CE9FAF9E9B7DE, p0 ) != 0; } // call 0x144515E70
	inline bool _HAS_PROP_SET_LOADED_2( int p0 ) { return call::Invoke<int>( 0xB29582692F6F5410, p0 ) != 0; } // call 0x144515DF0
	inline void _0xD54B365970D5FA20( int p0 ) { call::InvokeVoid( 0xD54B365970D5FA20, p0 ); } // call 0x145E53E30
	inline void _0x5CFF2D77BF7C43F5( int p0 ) { call::InvokeVoid( 0x5CFF2D77BF7C43F5, p0 ); } // call 0x145E53E10
	inline void _0xAE493F570ABD521B( void * p0 ) { call::InvokeVoid( 0xAE493F570ABD521B, p0 ); } // call 0x144515DC0
	inline void _0xD3A9B7AF2AB611C6( int p0 ) { call::InvokeVoid( 0xD3A9B7AF2AB611C6, p0 ); } // call 0x144515DA0
	inline void _0x9D6986B2C94D16FD( int p0 ) { call::InvokeVoid( 0x9D6986B2C94D16FD, p0 ); } // call 0x145E53DF0
	inline void _0xE8BB5A4A12A329E1( int p0 ) { call::InvokeVoid( 0xE8BB5A4A12A329E1, p0 ); } // call 0x1420F4AC0
	inline void _0x5960D85E51D7D4E1( int p0 ) { call::InvokeVoid( 0x5960D85E51D7D4E1, p0 ); } // call 0x1420F4AA0
	inline void _0x4541F51EECC19AE1( int p0 ) { call::InvokeVoid( 0x4541F51EECC19AE1, p0 ); } // call 0x144515D60
	inline bool _0x481800777FFB3580( const Guid & p0 ) { return call::Invoke<int>( 0x481800777FFB3580, p0 ) != 0; } // call 0x145E53DA0
	inline bool _0xF43518F1377A2AB1() { return call::Invoke<int>( 0xF43518F1377A2AB1 ) != 0; } // call 0x142065360
	inline bool _0x379D9C2ABBEBA368() { return call::Invoke<int>( 0x379D9C2ABBEBA368 ) != 0; } // call 0x144515D40
	inline bool _0x98DD4F2C716723DD( int p0, int p1 ) { return call::Invoke<int>( 0x98DD4F2C716723DD, p0, p1 ) != 0; } // call 0x144515CF0
	inline bool _0x81CF99FFBB51FFFD() { return call::Invoke<int>( 0x81CF99FFBB51FFFD ) != 0; } // call 0x144515CE0
	inline bool IS_PLAYER_BEING_ARRESTED_C7F3() { return call::Invoke<int>( 0xC7F3EAEFAB7558ED ) != 0; } // call 0x144515C90
	inline bool _0x6289CDECA0F87635( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6289CDECA0F87635, p0, p1 ) != 0; } // call 0x144515C30
	inline bool _0xC7AE675388554FF1( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC7AE675388554FF1, p0, p1 ) != 0; } // call 0x144515BD0
	inline bool _0xE05F82BA56E21D23( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xE05F82BA56E21D23, p0, p1 ) != 0; } // call 0x144515BB0
	inline bool _0xBEBA30120A24985E( int p0 ) { return call::Invoke<int>( 0xBEBA30120A24985E, p0 ) != 0; } // call 0x144515B90
	inline bool _0xFB7F68BFFB948678( const Guid & p0 ) { return call::Invoke<int>( 0xFB7F68BFFB948678, p0 ) != 0; } // call 0x144515B70
	inline bool _0x8BA5CC8DCA89ED52( int p0 ) { return call::Invoke<int>( 0x8BA5CC8DCA89ED52, p0 ) != 0; } // call 0x144515B50
	inline bool _0x930F936E10AE013E( int p0 ) { return call::Invoke<int>( 0x930F936E10AE013E, p0 ) != 0; } // call 0x140FE7210
	inline bool _0x3960C73EA0A64600( int p0 ) { return call::Invoke<int>( 0x3960C73EA0A64600, p0 ) != 0; } // call 0x144515B20
	inline bool _0x127634E91716C1A1( int p0, bool p1 ) { return call::Invoke<int>( 0x127634E91716C1A1, p0, p1 ) != 0; } // call 0x1420F4A70
	inline bool _0xBF3072E0CFFAE89E( int p0 ) { return call::Invoke<int>( 0xBF3072E0CFFAE89E, p0 ) != 0; } // call 0x1409E4C10
	inline bool IS_PLAYER_DEAD( void * p0 ) { return call::Invoke<int>( 0x98670C68D163C034, p0 ) != 0; } // call 0x144515AF0
	inline bool IS_PLAYER_FREE_AIMING_AT_ENTITY( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x978EC2DA73983EE3, p0, p1 ) != 0; } // call 0x140350170
	inline bool IS_PLAYER_FREE_AIMING( void * p0 ) { return call::Invoke<int>( 0xB41E31626C906982, p0 ) != 0; } // call 0x144515A10
	inline bool IS_PLAYER_FREE_FOR_AMBIENT_TASK( void * p0 ) { return call::Invoke<int>( 0xA490FD69BDBE9F54, p0 ) != 0; } // call 0x1420F49B0
	inline bool _0x07A98578D6B1A671( void * p0 ) { return call::Invoke<int>( 0x07A98578D6B1A671, p0 ) != 0; } // call 0x1445159E0
	inline bool IS_PLAYER_ONLINE() { return call::Invoke<int>( 0xBD224F14ACBC17C1 ) != 0; } // call 0x144515980
	inline bool _IS_PLAYER_FREE_FOCUSING( void * p0 ) { return call::Invoke<int>( 0xF8F71B7DE5AE4019, p0 ) != 0; } // call 0x144515940
	inline bool IS_PLAYER_PLAYING( void * p0 ) { return call::Invoke<int>( 0x93551A734004CA67, p0 ) != 0; } // call 0x144515910
	inline bool IS_PLAYER_TARGETTING_ANYTHING( void * p0 ) { return call::Invoke<int>( 0xF06CA07CB9FA3991, p0 ) != 0; } // call 0x1445158C0
	inline bool IS_PLAYER_TARGETTING_ENTITY( void * p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0xE9977585D8076023, p0, p1, p2 ) != 0; } // call 0x140350170
	inline bool IS_PLAYER_TELEPORT_ACTIVE() { return call::Invoke<int>( 0x787C014AF7A11514 ) != 0; } // call 0x1420F49A0
	inline bool _0xFC9DAA97C5BAA3B1() { return call::Invoke<int>( 0xFC9DAA97C5BAA3B1 ) != 0; } // call 0x144515790
	inline bool _0x61A08CBC8E835091( void * p0, int p1 ) { return call::Invoke<int>( 0x61A08CBC8E835091, p0, p1 ) != 0; } // call 0x145E53D50
	inline bool _0x317FC19343F91A7B( const Guid & p0 ) { return call::Invoke<int>( 0x317FC19343F91A7B, p0 ) != 0; } // call 0x144515750
	inline bool _0xBFAB5EA7388E1A98() { return call::Invoke<int>( 0xBFAB5EA7388E1A98 ) != 0; } // call 0x144515730
	inline bool _0x40077D8A2516D4DC() { return call::Invoke<int>( 0x40077D8A2516D4DC ) != 0; } // call 0x144515710
	inline bool _0x618C23260BB535A9() { return call::Invoke<int>( 0x618C23260BB535A9 ) != 0; } // call 0x144515710
	inline bool _0x7FDE211BF54D8DD8() { return call::Invoke<int>( 0x7FDE211BF54D8DD8 ) != 0; } // call 0x1445156F0
	inline bool _0x760409C0C75079C0() { return call::Invoke<int>( 0x760409C0C75079C0 ) != 0; } // call 0x145F18460
	inline bool _0x0250A25D02FF11AC() { return call::Invoke<int>( 0x0250A25D02FF11AC ) != 0; } // call 0x1445156D0
	inline bool _0x2B97DF47AF6EA711() { return call::Invoke<int>( 0x2B97DF47AF6EA711 ) != 0; } // call 0x1445156B0
	inline bool _0xA4C7A256FEF781ED() { return call::Invoke<int>( 0xA4C7A256FEF781ED ) != 0; } // call 0x144515690
	inline bool _0xD91F18C8268DCF73() { return call::Invoke<int>( 0xD91F18C8268DCF73 ) != 0; } // call 0x144515670
	inline bool _0x66290311F0CBB909() { return call::Invoke<int>( 0x66290311F0CBB909 ) != 0; } // call 0x144515660
	inline bool IS_SPECIAL_ABILITY_ACTIVE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x82569A0F4E9DDC34, p0, p1 ) != 0; } // call 0x145E53D10
	inline bool IS_SPECIAL_ABILITY_ENABLED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA062B76B21937A68, p0, p1 ) != 0; } // call 0x144515620
	inline bool _0x8F65275C99A73674( int p0, int p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x8F65275C99A73674, p0, p1, p2, p3 ) != 0; } // call 0x1445155B0
	inline bool _0x78E472443269B83F( int p0, const Guid & p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x78E472443269B83F, p0, p1, p2, p3 ) != 0; } // call 0x144515530
	inline bool _0x80DAB6C990766F75( int p0 ) { return call::Invoke<int>( 0x80DAB6C990766F75, p0 ) != 0; } // call 0x144515500
	inline bool _0x4C95611645602345( int p0 ) { return call::Invoke<int>( 0x4C95611645602345, p0 ) != 0; } // call 0x1445154D0
	inline bool _0x6CCA5195C8F61FA8( int p0 ) { return call::Invoke<int>( 0x6CCA5195C8F61FA8, p0 ) != 0; } // call 0x144515480
	inline bool _0xCEB79E5C9BB2370A( int p0 ) { return call::Invoke<int>( 0xCEB79E5C9BB2370A, p0 ) != 0; } // call 0x144515460
	inline bool _0xAAA541CDE20D92EE() { return call::Invoke<int>( 0xAAA541CDE20D92EE ) != 0; } // call 0x144515450
	inline bool _0x4C2A12F35187DD87( const Guid & p0 ) { return call::Invoke<int>( 0x4C2A12F35187DD87, p0 ) != 0; } // call 0x1445153C0
	inline bool _0xF7EA3C00D74A1F86( const Guid & p0 ) { return call::Invoke<int>( 0xF7EA3C00D74A1F86, p0 ) != 0; } // call 0x145E53CC0
	inline bool _0x11826210DD9800F0() { return call::Invoke<int>( 0x11826210DD9800F0 ) != 0; } // call 0x1443EFC20
	inline void _0x5C99C16D0BAD88EF( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5C99C16D0BAD88EF, p0, p1 ); } // call 0x144515360
	inline void * _0x9F27CDC3B3F9CCBF( void * p0, int p1 ) { return call::Invoke<void *>( 0x9F27CDC3B3F9CCBF, p0, p1 ); } // call 0x144515250
	inline void _0x792FBBF0DA35D0F9() { call::InvokeVoid( 0x792FBBF0DA35D0F9 ); } // call 0x144515230
	inline void _0x99F1DCCA3222B48B( void * p0, int p1, int p2 ) { call::InvokeVoid( 0x99F1DCCA3222B48B, p0, p1, p2 ); } // call 0x1445151F0
	inline void _0xC4ED6B529523720E( void * p0, int p1, int p2 ) { call::InvokeVoid( 0xC4ED6B529523720E, p0, p1, p2 ); } // call 0x1445151A0
	inline void _MODIFY_INFINITE_TRAIL_VISION( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x4FA3C27CD75EC409, p0, p1, p2 ); } // call 0x144515150
	inline void _0x91076E7ED67819C1( int p0 ) { call::InvokeVoid( 0x91076E7ED67819C1, p0 ); } // call 0x144515000
	inline void _MODIFY_PLAYER_UI_PROMPT_FOR_PED( void * p0, const Guid & p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x0658B9CA5C24C812, p0, p1, p2, p3, p4 ); } // call 0x144514F70
	inline void _MODIFY_PLAYER_UI_PROMPT( void * p0, int p1, int p2, bool p3 ) { call::InvokeVoid( 0x0F91BE31F8AE2B9E, p0, p1, p2, p3 ); } // call 0x144514F20
	inline void _0xC8CDC967C4EE1412( const Guid & p0, bool p1, float p2, int p3 ) { call::InvokeVoid( 0xC8CDC967C4EE1412, p0, p1, p2, p3 ); } // call 0x144514EC0
	inline void _0xEE600F22A0657B1F( void * p0, int p1 ) { call::InvokeVoid( 0xEE600F22A0657B1F, p0, p1 ); } // call 0x144514E70
	inline void _0x0CF3C62C507E765A( bool p0, int p1 ) { call::InvokeVoid( 0x0CF3C62C507E765A, p0, p1 ); } // call 0x144514E60
	inline void _0x924B1FEF0B26A913( bool p0, int p1 ) { call::InvokeVoid( 0x924B1FEF0B26A913, p0, p1 ); } // call 0x144514E50
	inline void _0xFB9613A8A15AECAF( void * p0, int p1 ) { call::InvokeVoid( 0xFB9613A8A15AECAF, p0, p1 ); } // call 0x144514E20
	inline void _SET_PLAYER_DEAD_EYE_AURA_BY_HASH( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xD7A5B49889717E51, p0, p1, p2 ); } // call 0x144514DF0
	inline void _0xD552A25ECFC8B5DD( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD552A25ECFC8B5DD, p0, p1 ); } // call 0x144514DC0
	inline void _0x5D4685E6C5EFEE4F() { call::InvokeVoid( 0x5D4685E6C5EFEE4F ); } // call 0x144514DA0
	inline void _0x0CC0B6F6B3F609C7( int p0, int p1 ) { call::InvokeVoid( 0x0CC0B6F6B3F609C7, p0, p1 ); } // call 0x144514C60
	inline void _0x6D028598F91FEBEC( int p0, const Guid & p1 ) { call::InvokeVoid( 0x6D028598F91FEBEC, p0, p1 ); } // call 0x144514BA0
	inline void _0x33C12DA87A6E1196( void * p0, bool p1 ) { call::InvokeVoid( 0x33C12DA87A6E1196, p0, p1 ); } // call 0x144514B60
	inline void _0x16CA1E254AE061BD( void * p0, float p1 ) { call::InvokeVoid( 0x16CA1E254AE061BD, p0, p1 ); } // call 0x144514AE0
	inline void _0xF646A4510EBC893F( void * p0, bool p1 ) { call::InvokeVoid( 0xF646A4510EBC893F, p0, p1 ); } // call 0x144514AB0
	inline void * _0xB330F335BBABBCF7( int p0 ) { return call::Invoke<void *>( 0xB330F335BBABBCF7, p0 ); } // call 0x144514A20
	inline void _0xA0FF88CCEB14A8C0( int p0, void * p1 ) { call::InvokeVoid( 0xA0FF88CCEB14A8C0, p0, p1 ); } // call 0x144514990
	inline bool _0x6123E19EF13A5583( int p0 ) { return call::Invoke<int>( 0x6123E19EF13A5583, p0 ) != 0; } // call 0x144514960
	inline bool _0xD4CB61185D342A33( int p0, int p1 ) { return call::Invoke<int>( 0xD4CB61185D342A33, p0, p1 ) != 0; } // call 0x144514930
	inline bool _0xB48A4EDED52CC46D( int p0 ) { return call::Invoke<int>( 0xB48A4EDED52CC46D, p0 ) != 0; } // call 0x14166ADE0
	inline void _0xFA3EA7E79BDE845D( int p0 ) { call::InvokeVoid( 0xFA3EA7E79BDE845D, p0 ); } // call 0x144514910
	inline void _0xDF53BC95D788C9F5( int p0 ) { call::InvokeVoid( 0xDF53BC95D788C9F5, p0 ); } // call 0x1445148F0
	inline void _0xD8D8F1CE7E5BC02B( const Guid & p0 ) { call::InvokeVoid( 0xD8D8F1CE7E5BC02B, p0 ); } // call 0x1445148B0
	inline bool _0x10117A64433BD4FA( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x10117A64433BD4FA, p0, p1, p2 ) != 0; } // call 0x144514850
	inline void _0xB448D91A495F1B5F() { call::InvokeVoid( 0xB448D91A495F1B5F ); } // call 0x144514840
	inline void _0xE63049942B4F0B55( int p0, bool p1 ) { call::InvokeVoid( 0xE63049942B4F0B55, p0, p1 ); } // call 0x144514810
	inline int _0x11FC6C41BCF22916( void * p0 ) { return call::Invoke<int>( 0x11FC6C41BCF22916, p0 ); } // call 0x145E53BB0
	inline int _0x43248C3614268FBD( void * p0, void * p1 ) { return call::Invoke<int>( 0x43248C3614268FBD, p0, p1 ); } // call 0x145BEE080
	inline int _0xB25C555AF7717B77( const Guid & p0 ) { return call::Invoke<int>( 0xB25C555AF7717B77, p0 ); } // call 0x140350170
	inline int _0x2C9D74213EE6EBC6( void * p0 ) { return call::Invoke<int>( 0x2C9D74213EE6EBC6, p0 ); } // call 0x141BE4E80
	inline void _0xCE0D593AE3BF0383() { call::InvokeVoid( 0xCE0D593AE3BF0383 ); } // inline
	inline bool _0x45CF7A3B32D3D988( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x45CF7A3B32D3D988, p0, p1 ) != 0; } // call 0x140350170
	inline void _0x8A98AA610C184525( int p0, void * p1 ) { call::InvokeVoid( 0x8A98AA610C184525, p0, p1 ); } // call 0x141914D40
	inline void _0x3E19E6E89A725429( int p0, void * p1 ) { call::InvokeVoid( 0x3E19E6E89A725429, p0, p1 ); } // call 0x144514750
	inline void _0xFFE8FBF09FF2555D( void * p0, int p1 ) { call::InvokeVoid( 0xFFE8FBF09FF2555D, p0, p1 ); } // call 0x14450D1B0
	inline void _0x40CFD84F380A3AC0( int p0, void * p1 ) { call::InvokeVoid( 0x40CFD84F380A3AC0, p0, p1 ); } // call 0x1445146E0
	inline int _0x4C941FA2C85614FE( int p0, const Guid & p1, const Guid & p2, const Guid & p3, int p4, int p5, int p6, int p7, int p8 ) { return call::Invoke<int>( 0x4C941FA2C85614FE, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x144513DD0
	inline void _0x19FD7C058006B8CD( int p0, void * p1 ) { call::InvokeVoid( 0x19FD7C058006B8CD, p0, p1 ); } // call 0x141834AE0
	inline void _0x9F9B421BBF06A4A4( int p0, void * p1 ) { call::InvokeVoid( 0x9F9B421BBF06A4A4, p0, p1 ); } // call 0x144513D60
	inline void _0x738CECCD5D3E098C( int p0, void * p1 ) { call::InvokeVoid( 0x738CECCD5D3E098C, p0, p1 ); } // call 0x1459939B0
	inline void _0x5223E33416987939( int p0, void * p1 ) { call::InvokeVoid( 0x5223E33416987939, p0, p1 ); } // call 0x144513CF0
	inline int _0x2B0F9CBA8D1367CD( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7, const Guid & p8, const Guid & p9, void * p10, int p11 ) { return call::Invoke<int>( 0x2B0F9CBA8D1367CD, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ); } // call 0x144513AD0
	inline int _0x80354D9FD1E3C19F( int p0, const Guid & p1, const Guid & p2, const Guid & p3, int p4, int p5, int p6, int p7 ) { return call::Invoke<int>( 0x80354D9FD1E3C19F, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144513750
	inline void _0x1B4FFB599E891ED5( int p0, int p1, void * p2 ) { call::InvokeVoid( 0x1B4FFB599E891ED5, p0, p1, p2 ); } // call 0x14196F130
	inline void * _0xAA91E3E128F036AA() { return call::Invoke<void *>( 0xAA91E3E128F036AA ); } // call 0x141AA66F0
	inline void _0xEE97F74570FB187B( int p0, int p1 ) { call::InvokeVoid( 0xEE97F74570FB187B, p0, p1 ); } // call 0x141731E00
	inline int _0x0E602F844822A017( void * p0 ) { return call::Invoke<int>( 0x0E602F844822A017, p0 ); } // call 0x145A7D590
	inline void _0x52BAA7CC38F38D5B() { call::InvokeVoid( 0x52BAA7CC38F38D5B ); } // inline
	inline void _0xC450180DA3DD9F1F() { call::InvokeVoid( 0xC450180DA3DD9F1F ); } // call 0x144513740
	inline void _0x0BEF45D465F8523F( const Guid & p0, float p1 ) { call::InvokeVoid( 0x0BEF45D465F8523F, p0, p1 ); } // call 0x144513720
	inline void _0x58ECF63BF0556EC8( int p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0x58ECF63BF0556EC8, p0, p1, p2 ); } // call 0x141AF1DD0
	inline void _0x33E6427C2AD626D6( int p0 ) { call::InvokeVoid( 0x33E6427C2AD626D6, p0 ); } // call 0x144513630
	inline void _REMOVE_AMBIENT_AVOIDANCE_RESTRICTION( int p0 ) { call::InvokeVoid( 0xF4D6BEFD8B3D4C23, p0 ); } // call 0x145E53B90
	inline void _0xCEB595D07A05F84F() { call::InvokeVoid( 0xCEB595D07A05F84F ); } // call 0x144513620
	inline void _0x9CDD08BFDE9ED873( int p0, int p1, int p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0x9CDD08BFDE9ED873, p0, p1, p2, p3, p4, p5 ); } // call 0x144513280
	inline bool _0xEA6D46237CA963C7( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xEA6D46237CA963C7, p0, p1 ) != 0; } // call 0x140350170
	inline void _0x985271180EE35A67( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0x985271180EE35A67, p0, p1, p2 ); } // call 0x144513230
	inline void _0xEEDC4C8A4BC07989( void * p0, void * p1, int p2 ) { call::InvokeVoid( 0xEEDC4C8A4BC07989, p0, p1, p2 ); } // call 0x1445131F0
	inline void _0x19029EC4DFC9512D( int p0, int p1 ) { call::InvokeVoid( 0x19029EC4DFC9512D, p0, p1 ); } // call 0x1445131B0
	inline int _0xF29380B47E3A6801( int p0 ) { return call::Invoke<int>( 0xF29380B47E3A6801, p0 ); } // call 0x144513180
	inline void _0xE41ABC868C0EEA17( void * p0 ) { call::InvokeVoid( 0xE41ABC868C0EEA17, p0 ); } // call 0x141626650
	inline void _0x3F46B351D9994B21( int p0, int p1 ) { call::InvokeVoid( 0x3F46B351D9994B21, p0, p1 ); } // call 0x144513150
	inline void _0xF0A78BF97A818BD1( int p0, int p1 ) { call::InvokeVoid( 0xF0A78BF97A818BD1, p0, p1 ); } // call 0x144513110
	inline void _0xCFA33217B89C90E4( int p0, int p1 ) { call::InvokeVoid( 0xCFA33217B89C90E4, p0, p1 ); } // call 0x1445130D0
	inline void _0x43DE909335093488( int p0 ) { call::InvokeVoid( 0x43DE909335093488, p0 ); } // call 0x140E067E0
	inline void _0xD19125F05C349A7D( int p0 ) { call::InvokeVoid( 0xD19125F05C349A7D, p0 ); } // call 0x1445130A0
	inline bool _REQUEST_PROP_SET_2( int p0 ) { return call::Invoke<int>( 0xA70C535418D0A6E6, p0 ) != 0; } // call 0x144513070
	inline void _0xA99AE56F6F8C13AB( void * p0, const Guid & p1 ) { call::InvokeVoid( 0xA99AE56F6F8C13AB, p0, p1 ); } // call 0x144513000
	inline void _0x86172DA55B3ACE36( const Guid & p0 ) { call::InvokeVoid( 0x86172DA55B3ACE36, p0 ); } // call 0x144512FA0
	inline void _0xCBF2E7041A83E514( int p0 ) { call::InvokeVoid( 0xCBF2E7041A83E514, p0 ); } // call 0x144512F80
	inline void _0x05A8BB5E53B65B80( void * p0 ) { call::InvokeVoid( 0x05A8BB5E53B65B80, p0 ); } // call 0x144512F40
	inline void _0xEB7F0F5F5731E5B8() { call::InvokeVoid( 0xEB7F0F5F5731E5B8 ); } // call 0x144512F20
	inline void _0xB7B70316C9EB9659( void * p0 ) { call::InvokeVoid( 0xB7B70316C9EB9659, p0 ); } // call 0x144512F00
	inline void RESET_PLAYER_INPUT_GAIT( void * p0 ) { call::InvokeVoid( 0x4D8B7D649E5D1135, p0 ); } // call 0x144512EC0
	inline void VI_FILL_PLAYER_SPECIAL_ABILITY_PART( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xFBAEC2554BC03245, p0, p1, p2 ); } // call 0x144512E80
	inline void VI_RESET_PLAYER_SPECIAL_ABILITY( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5C6F8422C801AE63, p0, p1 ); } // call 0x144512E50
	inline void _0xEE166C178BAE6C3F( void * p0 ) { call::InvokeVoid( 0xEE166C178BAE6C3F, p0 ); } // call 0x144512E10
	inline void _0xE5D63792B56C6889( void * p0 ) { call::InvokeVoid( 0xE5D63792B56C6889, p0 ); } // call 0x144512DD0
	inline void _0xA124491FF5466661() { call::InvokeVoid( 0xA124491FF5466661 ); } // call 0x144512DC0
	inline void _0x5F097CD78E049BE2() { call::InvokeVoid( 0x5F097CD78E049BE2 ); } // call 0x144512DB0
	inline void _0xDAAF288E4A0E2383( void * p0 ) { call::InvokeVoid( 0xDAAF288E4A0E2383, p0 ); } // call 0x144512D80
	inline void _0x1F8E421B2B0BE4E2( int p0 ) { call::InvokeVoid( 0x1F8E421B2B0BE4E2, p0 ); } // call 0x144512D40
	inline void _SET_AI_PLAYER_DEFENSE_MODIFIER_AGAINST_AI( void * p0, float p1 ) { call::InvokeVoid( 0x6C50D96D6EBF8E00, p0, p1 ); } // call 0x144512CF0
	inline void _0xF4450B5400C2BB2D( int p0 ) { call::InvokeVoid( 0xF4450B5400C2BB2D, p0 ); } // call 0x144512CE0
	inline void _0xFF04DAC2F12D72B5( int p0, int p1, int p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0xFF04DAC2F12D72B5, p0, p1, p2, p3, p4, p5 ); } // call 0x144512AB0
	inline void _0xFB6FD02E5B5417ED( const Guid & p0, float p1 ) { call::InvokeVoid( 0xFB6FD02E5B5417ED, p0, p1 ); } // call 0x144512A60
	inline void _0xC049EED3DA515380( int p0, bool p1 ) { call::InvokeVoid( 0xC049EED3DA515380, p0, p1 ); } // call 0x144512A50
	inline void _0x3EE8264B24D69DA8( int p0, float p1 ) { call::InvokeVoid( 0x3EE8264B24D69DA8, p0, p1 ); } // call 0x144512A20
	inline void _0x9A558B3E4F762C70( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x9A558B3E4F762C70, p0, p1, p2 ); } // call 0x145E53B40
	inline void _0x9BC489587F2FAA6A( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0x9BC489587F2FAA6A, p0, p1, p2 ); } // call 0x145E53B10
	inline void _0x120682EEA28614CE( void * p0 ) { call::InvokeVoid( 0x120682EEA28614CE, p0 ); } // call 0x1445129C0
	inline void SET_DISABLE_AMBIENT_MELEE_MOVE( void * p0, bool p1 ) { call::InvokeVoid( 0x8157FC4FAB4EF884, p0, p1 ); } // call 0x144512980
	inline void _0xE51744387071BD00( bool p0 ) { call::InvokeVoid( 0xE51744387071BD00, p0 ); } // call 0x144512970
	inline void _0xA9E47CBABF8E33DD( bool p0 ) { call::InvokeVoid( 0xA9E47CBABF8E33DD, p0 ); } // call 0x144512960
	inline void _0x8D5494F147225499( int p0, bool p1 ) { call::InvokeVoid( 0x8D5494F147225499, p0, p1 ); } // call 0x144512950
	inline void _0xEDDAD55304277265( int p0 ) { call::InvokeVoid( 0xEDDAD55304277265, p0 ); } // call 0x144512930
	inline void _0x34F56E76DC3AA7C8( bool p0 ) { call::InvokeVoid( 0x34F56E76DC3AA7C8, p0 ); } // call 0x144512910
	inline void _0xB75562FC1AFDD722( void * p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xB75562FC1AFDD722, p0, p1, p2 ); } // call 0x140350170
	inline void _0x4FBF328F0E1881D9( void * p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x4FBF328F0E1881D9, p0, p1, p2 ); } // call 0x140350170
	inline void _0x6FA839AEDCE7E1F0( bool p0 ) { call::InvokeVoid( 0x6FA839AEDCE7E1F0, p0 ); } // call 0x144512900
	inline void _0x9A6A856B3A41D3AB( bool p0 ) { call::InvokeVoid( 0x9A6A856B3A41D3AB, p0 ); } // call 0x1445128E0
	inline void _0x2DE77B7763A8DBB0( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x2DE77B7763A8DBB0, p0, p1, p2 ); } // call 0x144512850
	inline void _0x4EC4A0C4EDAF53C4( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x4EC4A0C4EDAF53C4, p0, p1, p2 ); } // call 0x1445127C0
	inline void _0xF5D69687CA910266( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xF5D69687CA910266, p0, p1, p2 ); } // call 0x144512730
	inline void _0x1A909A105245CF7D( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1A909A105245CF7D, p0, p1 ); } // call 0x1445126D0
	inline void _0x40BAB5B3BF4A5426( const Guid & p0, bool p1, int p2, float p3, float p4 ) { call::InvokeVoid( 0x40BAB5B3BF4A5426, p0, p1, p2, p3, p4 ); } // call 0x144512600
	inline void _0xD83F573FD2C90F1C( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xD83F573FD2C90F1C, p0, p1, p2 ); } // call 0x144512550
	inline void _0x96E1A749575028DD( int p0, float p1 ) { call::InvokeVoid( 0x96E1A749575028DD, p0, p1 ); } // call 0x144512520
	inline void _0xF01696A418381024( int p0, float p1 ) { call::InvokeVoid( 0xF01696A418381024, p0, p1 ); } // call 0x1445124F0
	inline void _0x35C71FAC24C9D519( int p0, const Guid & p1 ) { call::InvokeVoid( 0x35C71FAC24C9D519, p0, p1 ); } // call 0x144512480
	inline void _0xC0BACCE30B51C3D2( int p0, const Guid & p1 ) { call::InvokeVoid( 0xC0BACCE30B51C3D2, p0, p1 ); } // call 0x144512450
	inline void _0x7EB0DE33FDE2E64E( int p0, float p1 ) { call::InvokeVoid( 0x7EB0DE33FDE2E64E, p0, p1 ); } // call 0x144512420
	inline void _0x30C8ED8D2018A988( int p0, float p1 ) { call::InvokeVoid( 0x30C8ED8D2018A988, p0, p1 ); } // call 0x1445123F0
	inline void _0x8472E3D7B337BF50( int p0, bool p1 ) { call::InvokeVoid( 0x8472E3D7B337BF50, p0, p1 ); } // call 0x1445123C0
	inline void _0x6DE1B7DFF88BCCBE( int p0, const Guid & p1 ) { call::InvokeVoid( 0x6DE1B7DFF88BCCBE, p0, p1 ); } // call 0x144512390
	inline void _0xFD87F42BFDE69021( int p0, bool p1 ) { call::InvokeVoid( 0xFD87F42BFDE69021, p0, p1 ); } // call 0x144512360
	inline void _0x36689205015F57C6( int p0, const Guid & p1 ) { call::InvokeVoid( 0x36689205015F57C6, p0, p1 ); } // call 0x144512330
	inline void _0x878AF648126F5AA0( int p0, void * p1 ) { call::InvokeVoid( 0x878AF648126F5AA0, p0, p1 ); } // call 0x144512300
	inline void _0xE998671F8936516F( int p0, bool p1 ) { call::InvokeVoid( 0xE998671F8936516F, p0, p1 ); } // call 0x1445122D0
	inline void _0xE0550C30FFE276C6( void * p0, void * p1, bool p2 ) { call::InvokeVoid( 0xE0550C30FFE276C6, p0, p1, p2 ); } // call 0x144512270
	inline void _0x370CEFE995818886( float p0 ) { call::InvokeVoid( 0x370CEFE995818886, p0 ); } // call 0x144512260
	inline void _0x78EDA3613BACC1C1( float p0 ) { call::InvokeVoid( 0x78EDA3613BACC1C1, p0 ); } // call 0x144512250
	inline void _0x5C14911DCD0BCDF9( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5C14911DCD0BCDF9, p0, p1 ); } // call 0x1445121E0
	inline void _0xBC6E96708F707FD3( int p0 ) { call::InvokeVoid( 0xBC6E96708F707FD3, p0 ); } // call 0x1445121A0
	inline void _0xC38B72A5450365B5( int p0, int p1 ) { call::InvokeVoid( 0xC38B72A5450365B5, p0, p1 ); } // call 0x144511EE0
	inline void _0x23B6603D00ED49EC( void * p0 ) { call::InvokeVoid( 0x23B6603D00ED49EC, p0 ); } // call 0x144511C60
	inline void _0xBFECBD7BB26944AA( void * p0, float p1 ) { call::InvokeVoid( 0xBFECBD7BB26944AA, p0, p1 ); } // call 0x144511C00
	inline void _0x4D5F7DEC800379F1( void * p0, const Guid & p1 ) { call::InvokeVoid( 0x4D5F7DEC800379F1, p0, p1 ); } // call 0x140350170
	inline void _0xABFD1F427D5D3214( int p0 ) { call::InvokeVoid( 0xABFD1F427D5D3214, p0 ); } // call 0x145F18440
	inline void _0x105DBD64EA6217F7( const Guid & p0 ) { call::InvokeVoid( 0x105DBD64EA6217F7, p0 ); } // call 0x144511AB0
	inline void _SET_PED_SHOULD_IGNORE_AVOIDANCE_VOLUMES( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBFE6D77B08B1ECB0, p0, p1 ); } // call 0x144511A80
	inline void _0x33D253FD995F1CE2( int p0, int p1 ) { call::InvokeVoid( 0x33D253FD995F1CE2, p0, p1 ); } // call 0x144511A70
	inline void _0xE7F3E8D743D569FC( void * p0, int p1 ) { call::InvokeVoid( 0xE7F3E8D743D569FC, p0, p1 ); } // call 0x144511A20
	inline void _0xE7AB508CEB716DB9( int p0, int p1 ) { call::InvokeVoid( 0xE7AB508CEB716DB9, p0, p1 ); } // call 0x14581D190
	inline void _0xD05CADA973CF184D( int p0, int p1 ) { call::InvokeVoid( 0xD05CADA973CF184D, p0, p1 ); } // call 0x1445119C0
	inline void _0x1932244C80CF42D2( int p0, void * p1, int p2, int p3 ) { call::InvokeVoid( 0x1932244C80CF42D2, p0, p1, p2, p3 ); } // call 0x1445118B0
	inline void _0xF4E59044312A85F6( int p0 ) { call::InvokeVoid( 0xF4E59044312A85F6, p0 ); } // call 0x144511890
	inline void _0x15233839FD942F2F( int p0, bool p1 ) { call::InvokeVoid( 0x15233839FD942F2F, p0, p1 ); } // call 0x145E53AE0
	inline void _0x476D759F624BD885( int p0, int p1 ) { call::InvokeVoid( 0x476D759F624BD885, p0, p1 ); } // call 0x144511820
	inline void _0xA8EB713BC9EADFD5( int p0, int p1 ) { call::InvokeVoid( 0xA8EB713BC9EADFD5, p0, p1 ); } // call 0x1445117B0
	inline void _0x9D082B7562BFD308( int p0, void * p1 ) { call::InvokeVoid( 0x9D082B7562BFD308, p0, p1 ); } // call 0x1445116D0
	inline void _0x095E71ED26659C90( int p0, int p1 ) { call::InvokeVoid( 0x095E71ED26659C90, p0, p1 ); } // call 0x144511660
	inline void _0x500B1E24F3ADC6D1( int p0, int p1, int p2 ) { call::InvokeVoid( 0x500B1E24F3ADC6D1, p0, p1, p2 ); } // call 0x1445115F0
	inline void _0x5A42A88C8E7AD8BB( int p0, int p1, int p2 ) { call::InvokeVoid( 0x5A42A88C8E7AD8BB, p0, p1, p2 ); } // call 0x144511580
	inline void _0xF634C00BC3BB6355( int p0, int p1 ) { call::InvokeVoid( 0xF634C00BC3BB6355, p0, p1 ); } // call 0x144511510
	inline void _0xFFF1E79D2F051FFC( int p0, float p1 ) { call::InvokeVoid( 0xFFF1E79D2F051FFC, p0, p1 ); } // call 0x14186A4F0
	inline void _0x5A8ADE4B0F7A70F5( int p0, int p1 ) { call::InvokeVoid( 0x5A8ADE4B0F7A70F5, p0, p1 ); } // call 0x144511490
	inline void _0xD5BE0FA996E3E704( int p0, int p1, float p2, float p3, int p4, float p5 ) { call::InvokeVoid( 0xD5BE0FA996E3E704, p0, p1, p2, p3, p4, p5 ); } // call 0x1445113B0
	inline void _0x8858FA4DABAF01CF( int p0, int p1, float p2, float p3 ) { call::InvokeVoid( 0x8858FA4DABAF01CF, p0, p1, p2, p3 ); } // call 0x144511300
	inline void _0x35C0E668B47569B5( int p0 ) { call::InvokeVoid( 0x35C0E668B47569B5, p0 ); } // call 0x1445112E0
	inline void _0xDA932CAEE92F54FB( int p0, void * p1 ) { call::InvokeVoid( 0xDA932CAEE92F54FB, p0, p1 ); } // call 0x1445112C0
	inline void _0x6377BDA09140EF83( int p0, int p1 ) { call::InvokeVoid( 0x6377BDA09140EF83, p0, p1 ); } // call 0x144511250
	inline void _0xD4F9C2B334B25C21( int p0, int p1 ) { call::InvokeVoid( 0xD4F9C2B334B25C21, p0, p1 ); } // call 0x1420F4870
	inline void _0x0F8559501E73048A( int p0, int p1 ) { call::InvokeVoid( 0x0F8559501E73048A, p0, p1 ); } // call 0x1445111E0
	inline void _0xD27A4E61E75152D3( int p0, void * p1 ) { call::InvokeVoid( 0xD27A4E61E75152D3, p0, p1 ); } // call 0x144511180
	inline void _0x45D685814FA02FEC( int p0, float p1 ) { call::InvokeVoid( 0x45D685814FA02FEC, p0, p1 ); } // call 0x144511120
	inline void _0x6835F9ADE2D4DF71( int p0, bool p1, float p2, bool p3, float p4 ) { call::InvokeVoid( 0x6835F9ADE2D4DF71, p0, p1, p2, p3, p4 ); } // call 0x1445110B0
	inline void _0x9716FF6D86EA6F24( int p0, float p1 ) { call::InvokeVoid( 0x9716FF6D86EA6F24, p0, p1 ); } // call 0x144511040
	inline void _0x948B0AEE2B0AB789( int p0, int p1, int p2 ) { call::InvokeVoid( 0x948B0AEE2B0AB789, p0, p1, p2 ); } // call 0x144511010
	inline void _0x6176263D9ADFEB38( int p0, const Guid & p1, void * p2 ) { call::InvokeVoid( 0x6176263D9ADFEB38, p0, p1, p2 ); } // call 0x144510FD0
	inline void _0x6462C1BE6BD5B700( int p0, const Guid & p1, void * p2 ) { call::InvokeVoid( 0x6462C1BE6BD5B700, p0, p1, p2 ); } // call 0x144510F50
	inline void _0xDE8BEF85898FC871( bool p0, bool p1 ) { call::InvokeVoid( 0xDE8BEF85898FC871, p0, p1 ); } // call 0x144510EC0
	inline void _0x6BE770A989A03770() { call::InvokeVoid( 0x6BE770A989A03770 ); } // call 0x144510EA0
	inline void _0x54A7A9BEF9C3D1B2( void * p0, bool p1 ) { call::InvokeVoid( 0x54A7A9BEF9C3D1B2, p0, p1 ); } // call 0x144510E30
	inline void SET_PLAYER_CAN_LEAVE_PARACHUTE_SMOKE_TRAIL( void * p0, bool p1 ) { call::InvokeVoid( 0x7C0C547C04BDE545, p0, p1 ); } // call 0x144510DF0
	inline void _SET_PLAYER_CAN_PICKUP_HAT( void * p0, bool p1 ) { call::InvokeVoid( 0x109F8E3B535BA223, p0, p1 ); } // call 0x144510DB0
	inline void _0xD9EE36D7A7D55161( int p0, int p1, int p2 ) { call::InvokeVoid( 0xD9EE36D7A7D55161, p0, p1, p2 ); } // call 0x144510D70
	inline void _SET_PLAYER_DEFENSE_TYPE_MODIFIER( void * p0, int p1, float p2 ) { call::InvokeVoid( 0x1AC032FA6C0B6635, p0, p1, p2 ); } // call 0x144510D10
	inline void _0x255C369E30953857( void * p0, const Guid & p1, bool p2, bool p3 ) { call::InvokeVoid( 0x255C369E30953857, p0, p1, p2, p3 ); } // call 0x144510C60
	inline void SET_PLAYER_FORCED_AIM( void * p0, bool p1, const Guid & p2, int p3, int p4, bool p5 ) { call::InvokeVoid( 0x514D02F02A033E99, p0, p1, p2, p3, p4, p5 ); } // call 0x144510B10
	inline void _SET_PLAYER_HAS_DISCOVERED_CHARACTER_NAME_SP( void * p0, int p1, int p2, bool p3, bool p4 ) { call::InvokeVoid( 0x920468BD6B92B932, p0, p1, p2, p3, p4 ); } // call 0x14161FCF0
	inline void _0xB47AFE1F79A7F3AB( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xB47AFE1F79A7F3AB, p0, p1, p2 ); } // call 0x144510A60
	inline void SET_PLAYER_HEALTH_RECHARGE_MULTIPLIER( void * p0, float p1 ) { call::InvokeVoid( 0x14308F2177663DBB, p0, p1 ); } // call 0x144510A20
	inline void _0x7FB384F8DD8F14DF( void * p0, bool p1 ) { call::InvokeVoid( 0x7FB384F8DD8F14DF, p0, p1 ); } // call 0x1445109E0
	inline void _0xAC416AA38CE5CC87( void * p0, const Guid & p1, void * p2 ) { call::InvokeVoid( 0xAC416AA38CE5CC87, p0, p1, p2 ); } // call 0x1445108A0
	inline void _0x77F2547ADB18F370( void * p0, float p1 ) { call::InvokeVoid( 0x77F2547ADB18F370, p0, p1 ); } // call 0x144510840
	inline void SET_PLAYER_PARACHUTE_SMOKE_TRAIL_COLOR( void * p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x2DF725BF818561D3, p0, p1, p2, p3 ); } // call 0x1445107B0
	inline bool _0x653DF80E741CFB2E( void * p0, const Guid & p1, const Guid & p2, float p3, float p4 ) { return call::Invoke<int>( 0x653DF80E741CFB2E, p0, p1, p2, p3, p4 ) != 0; } // call 0x1445105A0
	inline void _SET_PLAYER_LOCAL_ACCURACY_FLOOR_MODIFIER( void * p0, float p1 ) { call::InvokeVoid( 0x04319582B1596E77, p0, p1 ); } // call 0x144510550
	inline void SET_PLAYER_SIMULATE_AIMING( void * p0, bool p1 ) { call::InvokeVoid( 0x7E33202D1FBB8210, p0, p1 ); } // call 0x144510500
	inline void _0x21568C7116B0B85B( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x21568C7116B0B85B, p0, p1, p2 ); } // call 0x1445103C0
	inline void _0x74C5D2DAF356C98E( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x74C5D2DAF356C98E, p0, p1, p2 ); } // call 0x144510370
	inline void _0xF6D6BFE6D03EA251( const Guid & p0, int p1, void * p2 ) { call::InvokeVoid( 0xF6D6BFE6D03EA251, p0, p1, p2 ); } // call 0x144510330
	inline void _0x5C7300FDB87C96D6( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x5C7300FDB87C96D6, p0, p1, p2 ); } // call 0x144510230
	inline void _0x6880512C68E877A4( void * p0, int p1, int p2 ) { call::InvokeVoid( 0x6880512C68E877A4, p0, p1, p2 ); } // call 0x1445101D0
	inline void _0xE62D59D72E80E65E( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE62D59D72E80E65E, p0, p1 ); } // call 0x140350170
	inline void SET_PLAYER_TARGETING_MODE( int p0, bool p1 ) { call::InvokeVoid( 0xBFE18CFD29956BE0, p0, p1 ); } // call 0x1445101A0
	inline void SET_PLAYER_VEHICLE_DAMAGE_MODIFIER( void * p0, float p1 ) { call::InvokeVoid( 0x3D243633C505CAE3, p0, p1 ); } // call 0x144510150
	inline void _0xAE02983B35A67F71( void * p0, const Guid & p1, void * p2 ) { call::InvokeVoid( 0xAE02983B35A67F71, p0, p1, p2 ); } // call 0x14450FFD0
	inline void _0xDE0658B8A0336CC0( int p0, void * p1 ) { call::InvokeVoid( 0xDE0658B8A0336CC0, p0, p1 ); } // call 0x14450FEE0
	inline void _0x0321DB0FF7E8A7FE( int p0, void * p1 ) { call::InvokeVoid( 0x0321DB0FF7E8A7FE, p0, p1 ); } // call 0x14450FEA0
	inline void _0x68AB1A770D784686( int p0, float p1 ) { call::InvokeVoid( 0x68AB1A770D784686, p0, p1 ); } // call 0x14450FE70
	inline void _0xBC6DD5B70B37AD93( int p0, float p1 ) { call::InvokeVoid( 0xBC6DD5B70B37AD93, p0, p1 ); } // call 0x14450FE40
	inline void _0x83F2E001054E1B01( int p0, float p1 ) { call::InvokeVoid( 0x83F2E001054E1B01, p0, p1 ); } // call 0x14450FE10
	inline void _0xDCB62106D19F9F6E( int p0, float p1 ) { call::InvokeVoid( 0xDCB62106D19F9F6E, p0, p1 ); } // call 0x14450FDE0
	inline void _0x3F29BC097139E9E0( int p0 ) { call::InvokeVoid( 0x3F29BC097139E9E0, p0 ); } // call 0x14450FDD0
	inline void _0x2A5FB5EBF1CD7145( int p0 ) { call::InvokeVoid( 0x2A5FB5EBF1CD7145, p0 ); } // call 0x145F18420
	inline void _0xB73A05ABFF4ED420( int p0 ) { call::InvokeVoid( 0xB73A05ABFF4ED420, p0 ); } // call 0x145F18400
	inline void _0xE511D254B392363D( int p0, int p1 ) { call::InvokeVoid( 0xE511D254B392363D, p0, p1 ); } // call 0x14450FDC0
	inline void _0xF876C0378780331F( void * p0, float p1, float p2 ) { call::InvokeVoid( 0xF876C0378780331F, p0, p1, p2 ); } // call 0x14450FD60
	inline void _0x3AF152C8B50EC629( void * p0, float p1 ) { call::InvokeVoid( 0x3AF152C8B50EC629, p0, p1 ); } // call 0x14450FD00
	inline void _0x7CFBFA5CE1F132D0( float p0 ) { call::InvokeVoid( 0x7CFBFA5CE1F132D0, p0 ); } // call 0x14450FCF0
	inline void _0x52D6F505B13A14A4( int p0 ) { call::InvokeVoid( 0x52D6F505B13A14A4, p0 ); } // call 0x14450FCE0
	inline void _SET_SHOW_INFO_CARD( void * p0, bool p1 ) { call::InvokeVoid( 0x4C0C8FDC23977D64, p0, p1 ); } // call 0x14450FCB0
	inline void _SET_SPECIAL_ABILITY_TYPE( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x5FA523DCFF45CCC2, p0, p1, p2 ); } // call 0x14450FC60
	inline void _0x58ED5B3D7759DB80( int p0, float p1 ) { call::InvokeVoid( 0x58ED5B3D7759DB80, p0, p1 ); } // call 0x14450FC30
	inline void _0x7F915646B0FA53CA( int p0, float p1 ) { call::InvokeVoid( 0x7F915646B0FA53CA, p0, p1 ); } // call 0x14450FC00
	inline void _0xB99BA0E3611EFFBB( int p0, int p1 ) { call::InvokeVoid( 0xB99BA0E3611EFFBB, p0, p1 ); } // call 0x14450FBE0
	inline void _0x87AEEACD9CD27646( int p0, int p1 ) { call::InvokeVoid( 0x87AEEACD9CD27646, p0, p1 ); } // call 0x14450FBC0
	inline void _0x7EC277E8679C958F( int p0, bool p1 ) { call::InvokeVoid( 0x7EC277E8679C958F, p0, p1 ); } // call 0x14450FBA0
	inline void _0x4FA3A918D3A62600( int p0, float p1 ) { call::InvokeVoid( 0x4FA3A918D3A62600, p0, p1 ); } // call 0x14450FB70
	inline void _0x57B35A271FB52BD2( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0x57B35A271FB52BD2, p0, p1, p2 ); } // call 0x14450FAE0
	inline void _0x30E8571B2AD85E6A( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0x30E8571B2AD85E6A, p0, p1, p2 ); } // call 0x14450FA70
	inline void _0xB99A6A1A02BBBC84( bool p0 ) { call::InvokeVoid( 0xB99A6A1A02BBBC84, p0 ); } // call 0x14450FA60
	inline void _0x5B05B42C8B16249B( bool p0 ) { call::InvokeVoid( 0x5B05B42C8B16249B, p0 ); } // call 0x145F183E0
	inline void _0x37108DFD10146EFA( bool p0 ) { call::InvokeVoid( 0x37108DFD10146EFA, p0 ); } // call 0x14450FA50
	inline void _0xB38E458478468B1A( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB38E458478468B1A, p0, p1 ); } // call 0x145E539C0
	inline void _0xDB92BB9C153F1B6B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xDB92BB9C153F1B6B, p0, p1 ); } // call 0x14450FA00
	inline void _0x6A9862855B3B2CB4( void * p0 ) { call::InvokeVoid( 0x6A9862855B3B2CB4, p0 ); } // call 0x14450F8E0
	inline void _0xB916583434FD0762( void * p0, float p1 ) { call::InvokeVoid( 0xB916583434FD0762, p0, p1 ); } // call 0x14450F890
	inline void _0xF48DDC9DEA4ABEAA( int p0, void * p1 ) { call::InvokeVoid( 0xF48DDC9DEA4ABEAA, p0, p1 ); } // call 0x14450F860
	inline void SIMULATE_PLAYER_INPUT_GAIT( void * p0, float p1, int p2, float p3, bool p4, bool p5 ) { call::InvokeVoid( 0xBDD3BCAA05F3F9C3, p0, p1, p2, p3, p4, p5 ); } // call 0x14450F7D0
	inline void _0xE0D1FF3D2AB4AA5C( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xE0D1FF3D2AB4AA5C, p0, p1, p2 ); } // call 0x14450F720
	inline void _SPECIAL_ABILITY_SET_ACTIVATE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD4EA5753445EBFF9, p0, p1 ); } // call 0x14450F6E0
	inline void _SPECIAL_ABILITY_SET_DISABLED( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x10FE878A519C8447, p0, p1, p2 ); } // call 0x14450F690
	inline bool _0x0C6D702E1CFE82CE( void * p0 ) { return call::Invoke<int>( 0x0C6D702E1CFE82CE, p0 ) != 0; } // call 0x14450F5E0
	inline void START_PLAYER_TELEPORT( void * p0, const Guid & p1, float p2, bool p3, int p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0xA12259A42077DD3A, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x141C2D220
	inline void STOP_PLAYER_TELEPORT() { call::InvokeVoid( 0xB99FE417F7A7479E ); } // call 0x14450F5D0
	inline void _0x1FA587E85DE97A2A( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1FA587E85DE97A2A, p0, p1 ); } // call 0x14450F5C0
	inline void _0xC6BE24CDE9C138D4( int p0 ) { call::InvokeVoid( 0xC6BE24CDE9C138D4, p0 ); } // call 0x14450F5B0
	inline void _0x644F42ECD6C19481( bool p0 ) { call::InvokeVoid( 0x644F42ECD6C19481, p0 ); } // call 0x14450F5A0
	inline bool _0x16C336425232BA14( void * p0 ) { return call::Invoke<int>( 0x16C336425232BA14, p0 ) != 0; } // call 0x14450F560
	inline bool _0xDEDAFF13C9A5FF1F( int p0, void * p1 ) { return call::Invoke<int>( 0xDEDAFF13C9A5FF1F, p0, p1 ) != 0; } // call 0x14450F210
	inline bool _0x484BDE13288DF543( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x484BDE13288DF543, p0, p1, p2, p3 ) != 0; } // call 0x14450F110
	inline bool _0x6A6B0A7AC35D2D29( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x6A6B0A7AC35D2D29, p0, p1, p2, p3 ) != 0; } // call 0x14450F020
	inline bool _0x2082B2A2816D154D( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x2082B2A2816D154D, p0, p1, p2, p3 ) != 0; } // call 0x14450EF20
	inline bool _0xD4A05A2A942363DA( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xD4A05A2A942363DA, p0, p1, p2, p3 ) != 0; } // call 0x14450EE20
	inline bool _0xBECF73D91A46571D( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xBECF73D91A46571D, p0, p1, p2, p3 ) != 0; } // call 0x14450ED30
	inline bool _0xEDA1A08A5A88D791( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0xEDA1A08A5A88D791, p0, p1, p2, p3 ) != 0; } // call 0x14450EC40
	inline bool _0x7C8D371B53AD0347( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x7C8D371B53AD0347, p0, p1, p2, p3 ) != 0; } // call 0x14450EB40
	inline bool _0x8C7E3B143C915291( int p0, void * p1 ) { return call::Invoke<int>( 0x8C7E3B143C915291, p0, p1 ) != 0; } // call 0x14450EB10
	inline bool _0x6537F43C1BA186C5( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x6537F43C1BA186C5, p0, p1, p2 ) != 0; } // call 0x14450EA20
	inline bool _0xB0376315DFDECD2D( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xB0376315DFDECD2D, p0, p1, p2 ) != 0; } // call 0x14450E940
	inline bool _0x3485F4AEA9569DED( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x3485F4AEA9569DED, p0, p1, p2 ) != 0; } // call 0x14450E860
	inline bool _0xE039897F40DCC014( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xE039897F40DCC014, p0, p1, p2 ) != 0; } // call 0x14450E770
	inline bool _0x838FC95D5910AAFA( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x838FC95D5910AAFA, p0, p1, p2 ) != 0; } // call 0x14450E690
	inline bool _0xC6396759E4A85D45( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xC6396759E4A85D45, p0, p1, p2 ) != 0; } // call 0x14450E5B0
	inline bool _0x4E2819059500D803( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x4E2819059500D803, p0, p1, p2 ) != 0; } // call 0x14450E4C0
	inline bool _0xBB8624235B4B2E37( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xBB8624235B4B2E37, p0, p1, p2 ) != 0; } // call 0x14450E3D0
	inline bool _0x382E44B1F99F91B5( int p0, void * p1 ) { return call::Invoke<int>( 0x382E44B1F99F91B5, p0, p1 ) != 0; } // call 0x14450E260
	inline bool _0x6C86541175C8A400( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x6C86541175C8A400, p0, p1, p2 ) != 0; } // call 0x14450DFF0
	inline bool _0x4DE9EE52F9F0508C( int p0, void * p1 ) { return call::Invoke<int>( 0x4DE9EE52F9F0508C, p0, p1 ) != 0; } // call 0x14450DDF0
	inline bool _0x45E7400267E0181B( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x45E7400267E0181B, p0, p1, p2, p3 ) != 0; } // call 0x14450DDA0
	inline bool _0x65C66DBA6C3C6A4B( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x65C66DBA6C3C6A4B, p0, p1, p2, p3 ) != 0; } // call 0x14450DD50
	inline int _0x5200D00C0C67AB21( int p0 ) { return call::Invoke<int>( 0x5200D00C0C67AB21, p0 ); } // call 0x145AF6930
	inline bool _0xA879DC766CAD02DF( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xA879DC766CAD02DF, p0, p1, p2 ) != 0; } // call 0x14450DD20
	inline bool _0x6AB115D955C103DB( int p0, void * p1 ) { return call::Invoke<int>( 0x6AB115D955C103DB, p0, p1 ) != 0; } // call 0x14450DCF0
	inline bool _0xA04DB08D465E063D( int p0, void * p1 ) { return call::Invoke<int>( 0xA04DB08D465E063D, p0, p1 ) != 0; } // call 0x14450DCB0
	inline bool _0x1D3E605C8C266E8F( int p0, void * p1 ) { return call::Invoke<int>( 0x1D3E605C8C266E8F, p0, p1 ) != 0; } // call 0x14450DC80
	inline bool _0x452DF102B925F743( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x452DF102B925F743, p0, p1, p2 ) != 0; } // call 0x14450DC20
	inline bool _0x48C6960883FA7617( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x48C6960883FA7617, p0, p1, p2 ) != 0; } // call 0x14450DBC0
	inline bool _0x4120447EF3E09F9E( int p0, void * p1 ) { return call::Invoke<int>( 0x4120447EF3E09F9E, p0, p1 ) != 0; } // call 0x14450DB90
	inline bool _0x67EA04702D722FD5( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x67EA04702D722FD5, p0, p1, p2 ) != 0; } // call 0x14450DB50
	inline bool _0x0872A3BC859C70FC( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x0872A3BC859C70FC, p0, p1, p2 ) != 0; } // call 0x14450DB10
	inline bool _0x1F92EB6E86D71533( int p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x1F92EB6E86D71533, p0, p1, p2, p3 ) != 0; } // call 0x14450DAA0
	inline bool _0xCD925ECB4523357F( int p0, void * p1 ) { return call::Invoke<int>( 0xCD925ECB4523357F, p0, p1 ) != 0; } // call 0x14450D930
	inline bool _0xBA435D08165B8026( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xBA435D08165B8026, p0, p1, p2 ) != 0; } // call 0x14450D6E0
	inline bool _0x0272DACEE5EA99AD( int p0, void * p1 ) { return call::Invoke<int>( 0x0272DACEE5EA99AD, p0, p1 ) != 0; } // call 0x14450D4E0
	inline void _0xF9576EEE796A546A( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF9576EEE796A546A, p0, p1 ); } // call 0x14450D3B0
	inline void _0xD5763288B2950DA6( int p0 ) { call::InvokeVoid( 0xD5763288B2950DA6, p0 ); } // call 0x145E539A0
	inline void _0x0F47A25C1177B3F4( void * p0 ) { call::InvokeVoid( 0x0F47A25C1177B3F4, p0 ); } // call 0x1420F4860
	inline void _0x4A921D6297615511( int p0 ) { call::InvokeVoid( 0x4A921D6297615511, p0 ); } // call 0x145E53990
	inline void _0x6FB943AA32795E6E( int p0, int p1 ) { call::InvokeVoid( 0x6FB943AA32795E6E, p0, p1 ); } // call 0x14450D370
	inline void _0xC0A47B91D6754971( int p0 ) { call::InvokeVoid( 0xC0A47B91D6754971, p0 ); } // call 0x14450D360
	inline void _0xEEBFB3D7E307FE5E() { call::InvokeVoid( 0xEEBFB3D7E307FE5E ); } // call 0x14450D350
	inline void _0x5FA7F3EA1E9AB816( void * p0 ) { call::InvokeVoid( 0x5FA7F3EA1E9AB816, p0 ); } // call 0x14450D340
	inline bool _0x68BFF247DAC48441( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0x68BFF247DAC48441, p0, p1 ) != 0; } // call 0x140350170
	inline void _0xC0AA44A215CB8933( int p0, void * p1 ) { call::InvokeVoid( 0xC0AA44A215CB8933, p0, p1 ); } // call 0x1419E7150
	inline bool _0x4940038CC22DA48C( const Guid & p0 ) { return call::Invoke<int>( 0x4940038CC22DA48C, p0 ) != 0; } // call 0x14450D220
	inline void _0x1398B9B9FEC0649D( int p0, void * p1 ) { call::InvokeVoid( 0x1398B9B9FEC0649D, p0, p1 ); } // call 0x14450D1F0
	inline void _0xA39FA4DD3F91F338( int p0 ) { call::InvokeVoid( 0xA39FA4DD3F91F338, p0 ); } // call 0x14450D1B0
	inline void _0xD00BBC05BA38C563( int p0 ) { call::InvokeVoid( 0xD00BBC05BA38C563, p0 ); } // call 0x141761000
	inline void _0x9AFBCFD872BA77EC( int p0, void * p1 ) { call::InvokeVoid( 0x9AFBCFD872BA77EC, p0, p1 ); } // call 0x14199BF30
	inline void _0x9CC6DDA5C7E2C82E( int p0, void * p1 ) { call::InvokeVoid( 0x9CC6DDA5C7E2C82E, p0, p1 ); } // call 0x145B058F0
	inline void _0x85D46A373AFC11FC( int p0, void * p1 ) { call::InvokeVoid( 0x85D46A373AFC11FC, p0, p1 ); } // call 0x145A6EF50
	inline void _0x49C4F0018C4927CC( int p0, void * p1 ) { call::InvokeVoid( 0x49C4F0018C4927CC, p0, p1 ); } // call 0x14450D180
	inline void _0x00F6E2618E1D85F7( int p0 ) { call::InvokeVoid( 0x00F6E2618E1D85F7, p0 ); } // call 0x1414F49F0
	inline void _0x3DF5AF260BEF017B( int p0, int p1 ) { call::InvokeVoid( 0x3DF5AF260BEF017B, p0, p1 ); } // call 0x14450D150
	inline void _0x49FA947272EDF6CF( void * p0 ) { call::InvokeVoid( 0x49FA947272EDF6CF, p0 ); } // call 0x141AB27D0
	inline void _0x3CEB6BF68C309CC0( int p0, int p1 ) { call::InvokeVoid( 0x3CEB6BF68C309CC0, p0, p1 ); } // call 0x1415A8310
	inline void _0xF707E2C0E9A5A84B( const Guid & p0 ) { call::InvokeVoid( 0xF707E2C0E9A5A84B, p0 ); } // call 0x14450D130
	inline void _0x1347937AA833A71A( void * p0, const Guid & p1, const Guid & p2, bool p3, int p4, float p5, const Guid & p6 ) { call::InvokeVoid( 0x1347937AA833A71A, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x14450CF80
	inline void _0xB4C04754C63F26C5( void * p0, const Guid & p1, const Guid & p2, int p3 ) { call::InvokeVoid( 0xB4C04754C63F26C5, p0, p1, p2, p3 ); } // call 0x14450CD70
	inline bool UPDATE_PLAYER_TELEPORT( void * p0 ) { return call::Invoke<int>( 0x8D34043E3C6231B9, p0 ) != 0; } // call 0x140B17160
	inline void _0x81B7D300CAD6E34D( int p0, bool p1 ) { call::InvokeVoid( 0x81B7D300CAD6E34D, p0, p1 ); } // call 0x14450CD20
	inline void _UI_PROMPT_CONTEXT_SET_VOLUME( int p0, const Guid & p1 ) { call::InvokeVoid( 0x998BDC41B2EF8BF9, p0, p1 ); } // call 0x14450CC50
	inline void _UI_PROMPT_CONTEXT_SET_POINT( int p0, const Guid & p1 ) { call::InvokeVoid( 0xD3C7B04C517B3A11, p0, p1 ); } // call 0x14450CC10
	inline void _UI_PROMPT_CONTEXT_SET_RADIUS( int p0, float p1 ) { call::InvokeVoid( 0x48835B97F38E7FFE, p0, p1 ); } // call 0x14450CBE0
	inline void _0x6E28700287481862( int p0, int p1 ) { call::InvokeVoid( 0x6E28700287481862, p0, p1 ); } // call 0x14450CB90
	inline void _UI_PROMPT_DELETE( int p0 ) { call::InvokeVoid( 0xB2EC30A6FF121772, p0 ); } // call 0x14450CB80
	inline void _UI_PROMPT_REGISTER_END( int p0 ) { call::InvokeVoid( 0x5DD527460855D969, p0 ); } // call 0x14450CB50
	inline void * _0x3F87DCBC45A6BB22() { return call::Invoke<void *>( 0x3F87DCBC45A6BB22 ); } // call 0x14450CAD0
	inline bool _UI_PROMPT_HAS_HOLD_MODE_COMPLETED( int p0 ) { return call::Invoke<int>( 0xBF10F9E81F09A0F9, p0 ) != 0; } // call 0x14450CA80
	inline bool _UI_PROMPT_IS_JUST_PRESSED( int p0 ) { return call::Invoke<int>( 0xE2C0533AD878339E, p0 ) != 0; } // call 0x14450C9F0
	inline bool _UI_PROMPT_IS_PRESSED( int p0 ) { return call::Invoke<int>( 0xFF799680DE19F1DC, p0 ) != 0; } // call 0x14450C960
	inline bool _UI_PROMPT_IS_ENABLED( int p0 ) { return call::Invoke<int>( 0x4A7480D7F2FF1220, p0 ) != 0; } // call 0x14450C940
	inline bool _UI_PROMPT_IS_VALID( int p0 ) { return call::Invoke<int>( 0x22EA7656CB8B9604, p0 ) != 0; } // call 0x14450C920
	inline void _0x23C6CA4EAF1F38F6( void * p0, void * p1, void * p2 ) { call::InvokeVoid( 0x23C6CA4EAF1F38F6, p0, p1, p2 ); } // call 0x145E53930
	inline void _0x06553FFF8EA70F66( void * p0, int p1 ) { call::InvokeVoid( 0x06553FFF8EA70F66, p0, p1 ); } // call 0x145867060
	inline void _0x10440F8E0FE74B32( void * p0, void * p1, int p2, void * p3 ) { call::InvokeVoid( 0x10440F8E0FE74B32, p0, p1, p2, p3 ); } // call 0x1417B6790
	inline void _0x4EA87858C27B335A( void * p0, void * p1, int p2, void * p3 ) { call::InvokeVoid( 0x4EA87858C27B335A, p0, p1, p2, p3 ); } // call 0x1420F4840
	inline void _0x27700F1680C9B2A3() { call::InvokeVoid( 0x27700F1680C9B2A3 ); } // call 0x145B4AFB0
	inline void _0x85A10BF3EBDBDE7A() { call::InvokeVoid( 0x85A10BF3EBDBDE7A ); } // call 0x14582E9D0
	inline void _UI_PROMPT_SET_ALLOWED_ACTION( int p0, int p1 ) { call::InvokeVoid( 0x7C34F150A9A3E31E, p0, p1 ); } // call 0x14450C8E0
	inline void _UI_PROMPT_SET_ATTRIBUTE( int p0, int p1, bool p2 ) { call::InvokeVoid( 0x1D1E7FC0A9F1892A, p0, p1, p2 ); } // call 0x14450C8B0
	inline int _UI_PROMPT_SET_CONTROL_ACTION( int p0, int p1 ) { return call::Invoke<int>( 0x6B5F7DA74ACAD48B, p0, p1 ); } // call 0x14450C860
	inline void SET_DISABLE_BREAKING( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9DF182A4A313E57B, p0, p1 ); } // call 0x14450C800
	inline void SET_DISABLE_FRAG_DAMAGE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xDE3E9304FE45C512, p0, p1 ); } // call 0x14450C7A0
	inline void _UI_PROMPT_SET_ENABLED( int p0, bool p1 ) { call::InvokeVoid( 0xC59CF2DE75F04B2F, p0, p1 ); } // call 0x14450C770
	inline void _UI_PROMPT_SET_HOLD_AUTO_FILL_MODE( int p0, int p1, int p2 ) { call::InvokeVoid( 0xC83EBA29C316CD18, p0, p1, p2 ); } // call 0x14450C730
	inline void _UI_PROMPT_SET_HOLD_INDEFINITELY_MODE( int p0 ) { call::InvokeVoid( 0x14D07D2E15A330B1, p0 ); } // call 0x14450C710
	inline void _0x8790E747CED66069( int p0, int p1 ) { call::InvokeVoid( 0x8790E747CED66069, p0, p1 ); } // call 0x14450C6E0
	inline void _0xE5F7625EAC31B93F( int p0, bool p1 ) { call::InvokeVoid( 0xE5F7625EAC31B93F, p0, p1 ); } // call 0x14450C690
	inline void _UI_PROMPT_SET_MASH_AUTO_FILL_MODE( int p0, int p1, int p2 ) { call::InvokeVoid( 0x833997FE93C6A782, p0, p1, p2 ); } // call 0x14450C650
	inline void _UI_PROMPT_SET_MASH_INDEFINITELY_MODE( int p0 ) { call::InvokeVoid( 0xED8D8D8B8499176C, p0 ); } // call 0x14450C630
	inline void _UI_PROMPT_SET_MASH_MANUAL_MODE_DECAY_SPEED( int p0, float p1 ) { call::InvokeVoid( 0x80464BCE82C6C3DB, p0, p1 ); } // call 0x14450C5F0
	inline void _UI_PROMPT_SET_MASH_MANUAL_MODE_INCREASE_PER_PRESS( int p0, float p1 ) { call::InvokeVoid( 0x9FC957AA5F2E2863, p0, p1 ); } // call 0x14450C5B0
	inline void _UI_PROMPT_SET_MASH_MANUAL_MODE_PRESSED_GROWTH_SPEED( int p0, float p1 ) { call::InvokeVoid( 0x67A7D3D6A9244D90, p0, p1 ); } // call 0x14450C570
	inline void _UI_PROMPT_SET_MASH_MANUAL_MODE( int p0, float p1, float p2, float p3, float p4 ) { call::InvokeVoid( 0x742C3E39CD208D62, p0, p1, p2, p3, p4 ); } // call 0x14450C500
	inline void _UI_PROMPT_SET_MASH_MODE( int p0, int p1 ) { call::InvokeVoid( 0xF8E3808E209BDC40, p0, p1 ); } // call 0x14450C4D0
	inline void _UI_PROMPT_SET_MASH_WITH_RESISTANCE_MODE( int p0, int p1, float p2, float p3 ) { call::InvokeVoid( 0xA105860A32E4200E, p0, p1, p2, p3 ); } // call 0x14450C450
	inline void _0xFBF3B1BC86379A34( void * p0, bool p1 ) { call::InvokeVoid( 0xFBF3B1BC86379A34, p0, p1 ); } // call 0x14450C3D0
	inline void _UI_PROMPT_SET_PRESSED_TIMED_MODE( int p0, int p1 ) { call::InvokeVoid( 0xAE2ABD89EB8C2C50, p0, p1 ); } // call 0x14450C3A0
	inline void _UI_PROMPT_SET_PRIORITY( int p0, int p1 ) { call::InvokeVoid( 0x2F2E9D7635DB0AD7, p0, p1 ); } // call 0x14450C350
	inline int _UI_PROMPT_SET_REGISTER_HORIZONTAL_ORIENTATION() { return call::Invoke<int>( 0x14DD376A26BA6EA8 ); } // call 0x14450C330
	inline void _UI_PROMPT_SET_ROTATE_MODE( int p0, float p1, int p2 ) { call::InvokeVoid( 0x04C2DA7E85418F6A, p0, p1, p2 ); } // call 0x14450C2E0
	inline void _UI_PROMPT_SET_STANDARD_MODE( int p0, int p1 ) { call::InvokeVoid( 0x66888BE43399A986, p0, p1 ); } // call 0x14450C2B0
	inline void _0x97EAFF1094810C75( int p0, int p1 ) { call::InvokeVoid( 0x97EAFF1094810C75, p0, p1 ); } // call 0x14450C270
	inline void _0xD1E3705136AD7FE8( int p0, void * p1 ) { call::InvokeVoid( 0xD1E3705136AD7FE8, p0, p1 ); } // call 0x14450C240
	inline void _0x62CFE87AB90C8339( int p0, int p1 ) { call::InvokeVoid( 0x62CFE87AB90C8339, p0, p1 ); } // call 0x14450C210
	inline void _UI_PROMPT_SET_TRANSPORT_MODE( int p0, int p1 ) { call::InvokeVoid( 0x38C599AA7891B5CA, p0, p1 ); } // call 0x14450C1D0
	inline void _UI_PROMPT_SET_TYPE( int p0, int p1 ) { call::InvokeVoid( 0x6406DC4E0B5A3BAF, p0, p1 ); } // call 0x14450C1A0
	inline void _UI_PROMPT_SET_URGENT_PULSING_ENABLED( int p0, bool p1 ) { call::InvokeVoid( 0xF70580D33A0BD711, p0, p1 ); } // call 0x14450C170
	inline void _UI_PROMPT_SET_VISIBLE( int p0, bool p1 ) { call::InvokeVoid( 0x021F8A118EDEA533, p0, p1 ); } // call 0x14450C140
	inline void * _0xCF03D2E7BBA90DD6( void * p0 ) { return call::Invoke<void *>( 0xCF03D2E7BBA90DD6, p0 ); } // call 0x144953240
	inline int _0x3CF3A8C6822394F8( int p0, const Guid & p1, int p2, int p3, int p4, int p5, float p6, void * p7, int p8, int p9, int p10, int p11, int p12, int p13, int p14, int p15, void * p16, int p17 ) { return call::Invoke<int>( 0x3CF3A8C6822394F8, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17 ); } // call 0x145B55270
	inline bool _0xA811ABDA63DACBFC( int p0, void * p1, void * p2, void * p3, const Guid & p4, void * p5 ) { return call::Invoke<int>( 0xA811ABDA63DACBFC, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x14584C1B0
	inline bool _0x80376182069907CD( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x80376182069907CD, p0, p1, p2 ) != 0; } // call 0x145947240
	inline int _0xC2A6ED8C4CBB1F64( int p0 ) { return call::Invoke<int>( 0xC2A6ED8C4CBB1F64, p0 ); } // call 0x145E86940
	inline int _0x2EBDAACF261592AA( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x2EBDAACF261592AA, p0, p1 ); } // call 0x145820430, always 1
	inline void * _0x6E04B883D77C49A1() { return call::Invoke<void *>( 0x6E04B883D77C49A1 ); } // call 0x1458EE3D0
	inline bool _0xBEE6BB07F211EB2A( int p0, float p1, int p2, int p3, int p4, bool p5 ) { return call::Invoke<int>( 0xBEE6BB07F211EB2A, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x14172C8A0
	inline bool _0x2D63BC57552DFC2E( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x2D63BC57552DFC2E, p0, p1, p2 ) != 0; } // call 0x145B17990
	inline float _0xE977B07DE268D581( int p0, void * p1, int p2, int p3, float p4, int p5, int p6, int p7, const Guid & p8, const Guid & p9, bool p10 ) { return call::Invoke<float>( 0xE977B07DE268D581, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ); } // call 0x145E86770
	inline void * _0xE977B07BE268D581( int p0, void * p1, int p2, int p3, float p4, int p5, int p6, int p7, const Guid & p8, const Guid & p9, float p10, float p11, int p12, int p13, void * p14, void * p15, void * p16, bool p17 ) { return call::Invoke<void *>( 0xE977B07BE268D581, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17 ); } // call 0x145E864B0
	inline bool _0xF4D1B81FBD5CBDE4( int p0, float p1, int p2, bool p3, bool p4, int p5 ) { return call::Invoke<int>( 0xF4D1B81FBD5CBDE4, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x141D005A0
	inline bool _0x483A2F32B3F2EC02( const Guid & p0, const Guid & p1, float p2, float p3, int p4 ) { return call::Invoke<int>( 0x483A2F32B3F2EC02, p0, p1, p2, p3, p4 ) != 0; } // call 0x142130D70
	inline int _0x883D8E165F579543() { return call::Invoke<int>( 0x883D8E165F579543 ); } // call 0x144953216, always 0 / 1
	inline int _0x883D8E185F579543() { return call::Invoke<int>( 0x883D8E185F579543 ); } // call 0x1403DC2F0, always 1
	inline void _SET_VEHICLE_EXTRA( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xADABD80B915ED8C2, p0, p1, p2 ); } // call 0x144ABE190
	inline void _0xEAB275276BE6456D( int p0 ) { call::InvokeVoid( 0xEAB275276BE6456D, p0 ); } // call 0x144ABE130
	inline void _0x8800EF23D36DDD49() { call::InvokeVoid( 0x8800EF23D36DDD49 ); } // inline
	inline void SET_SPECIAL_FLIGHT_MODE_RATIO( const Guid & p0, float p1 ) { call::InvokeVoid( 0x097595D7B800F25D, p0, p1 ); } // call 0x144ABE0C0
	inline int _0x0DFE90FD03F21411( int p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0x0DFE90FD03F21411, p0, p1, p2, p3 ); } // call 0x144ABE050
	inline void _ADD_VEHICLE_RECIPE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF8D9720AB9633C40, p0, p1 ); } // call 0x144ABE000
	inline void _0xE37599FCCF24AC1C() { call::InvokeVoid( 0xE37599FCCF24AC1C ); } // inline
	inline void _0xE620810A20AB3B7E( const Guid & p0 ) { call::InvokeVoid( 0xE620810A20AB3B7E, p0 ); } // call 0x144ABDFB0
	inline void _0xB32331A3C746CB20( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xB32331A3C746CB20, p0, p1 ); } // call 0x144ABDF20
	inline void _ADD_BOUNDS_TO_AGGREGATE_VOLUME( int p0, int p1 ) { call::InvokeVoid( 0x7D72588C91F2C3C0, p0, p1 ); } // call 0x144ABDE80
	inline void _0x655B8E304F96F85F( int p0, void * p1 ) { call::InvokeVoid( 0x655B8E304F96F85F, p0, p1 ); } // call 0x144ABDD50
	inline bool _0x4EFAAA8B00E43911( int p0, void * p1 ) { return call::Invoke<int>( 0x4EFAAA8B00E43911, p0, p1 ) != 0; } // call 0x144ABDD40
	inline void ADD_VEHICLE_STUCK_CHECK_WITH_WARP( const Guid & p0, float p1, int p2, bool p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xF68C07BB40B1A8E9, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144ABDCA0
	inline int _0xB06B500DCD937238( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xB06B500DCD937238, p0, p1 ); } // call 0x144ABDC30
	inline int _0x7C4A420DE0927E91( const Guid & p0 ) { return call::Invoke<int>( 0x7C4A420DE0927E91, p0 ); } // call 0x144ABDBB0
	inline void ADD_VEHICLE_UPSIDEDOWN_CHECK( const Guid & p0 ) { call::InvokeVoid( 0x3A60943E38F056FC, p0 ); } // call 0x144ABDB60
	inline bool _0x7EB4D8252084C7E1( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x7EB4D8252084C7E1, p0, p1 ) != 0; } // call 0x144ABDAB0
	inline void _0x07E9C92EEC14D8A4( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x07E9C92EEC14D8A4, p0, p1 ); } // call 0x144ABDA50
	inline void _0x6442E99B24BDFAB4( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x6442E99B24BDFAB4, p0, p1 ); } // call 0x144ABD990
	inline void _0x11ECF43F24F334C0( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x11ECF43F24F334C0, p0, p1 ); } // call 0x144ABD930
	inline void _0x6641A3E95C5A9BCF( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6641A3E95C5A9BCF, p0, p1 ); } // call 0x144ABD8E0
	inline bool _0xF775565A7369F548( const Guid & p0 ) { return call::Invoke<int>( 0xF775565A7369F548, p0 ) != 0; } // call 0x144ABD890
	inline bool _0x1D91856CFCC36D71( const Guid & p0 ) { return call::Invoke<int>( 0x1D91856CFCC36D71, p0 ) != 0; } // call 0x144ABD840
	inline bool _0x79CE36F6A8616FA2( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x79CE36F6A8616FA2, p0, p1 ) != 0; } // call 0x144ABD7D0
	inline bool _0x5BC35F59B5296BF2( const Guid & p0 ) { return call::Invoke<int>( 0x5BC35F59B5296BF2, p0 ) != 0; } // call 0x144ABD780
	inline bool ARE_ALL_VEHICLE_WINDOWS_INTACT( const Guid & p0 ) { return call::Invoke<int>( 0x21198AC5880B28AC, p0 ) != 0; } // call 0x144ABD740
	inline bool _0x203C27638DCA7EED( const Guid & p0 ) { return call::Invoke<int>( 0x203C27638DCA7EED, p0 ) != 0; } // call 0x144ABD6F0
	inline bool ARE_ANY_VEHICLE_SEATS_FREE( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xA5E49BD65F5BDBAF, p0, p1 ) != 0; } // call 0x144ABD680
	inline bool ARE_PLANE_CONTROL_PANELS_INTACT( const Guid & p0 ) { return call::Invoke<int>( 0x5D6E3ED8190FB1A0, p0 ) != 0; } // call 0x144ABD630
	inline bool ARE_WINGS_OF_PLANE_INTACT( const Guid & p0 ) { return call::Invoke<int>( 0x4563A26F481C4259, p0 ) != 0; } // call 0x144ABD5E0
	inline void _0x4544C83986B3008B( int p0, float p1, int p2 ) { call::InvokeVoid( 0x4544C83986B3008B, p0, p1, p2 ); } // call 0x144ABD4A0
	inline void ASSISTED_MOVEMENT_SET_ROUTE_PROPERTIES( int p0, int p1 ) { call::InvokeVoid( 0x48E9D1E42AFFD287, p0, p1 ); } // call 0x144ABD420
	inline void ATTACH_CONTAINER_TO_HANDLER_FRAME_WHEN_LINED_UP( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x3834F382E4AF4596, p0, p1 ); } // call 0x140350170
	inline void _0xEFC0EC16E9C3227D( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xEFC0EC16E9C3227D, p0, p1 ); } // call 0x140350170
	inline void _0xDF5BB823580520A2( const Guid & p0, const Guid & p1, bool p2, int p3, int p4 ) { call::InvokeVoid( 0xDF5BB823580520A2, p0, p1, p2, p3, p4 ); } // call 0x144ABD150
	inline void _0x239E7047ECACEBD3( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x239E7047ECACEBD3, p0, p1, p2 ); } // call 0x144ABD0C0
	inline void ATTACH_VEHICLE_TO_TOW_TRUCK( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x0E6ECF1C245613A7, p0, p1 ); } // call 0x144ABD040
	inline void ATTACH_VEHICLE_TO_TRAILER( const Guid & p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0x7423906E9A963923, p0, p1, p2 ); } // call 0x144ABCF70
	inline void _0x46D70CF796A253D2( int p0, const Guid & p1 ) { call::InvokeVoid( 0x46D70CF796A253D2, p0, p1 ); } // call 0x140350170
	inline int _0x07F708582FFBA237( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x07F708582FFBA237, p0, p1, p2 ); } // call 0x144ABCD10
	inline int _0xECAB6CD21D966CC2( int p0 ) { return call::Invoke<int>( 0xECAB6CD21D966CC2, p0 ); } // call 0x144ABCCC0
	inline void _0x73BC36E97F8814A2( const Guid & p0 ) { call::InvokeVoid( 0x73BC36E97F8814A2, p0 ); } // call 0x144ABCC80
	inline void _0x12F6388599A76A09( const Guid & p0, const Guid & p1, float p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0x12F6388599A76A09, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144ABCB40
	inline void _0xCC88631CFFBC6758( const Guid & p0, float p1, int p2, bool p3, bool p4 ) { call::InvokeVoid( 0xCC88631CFFBC6758, p0, p1, p2, p3, p4 ); } // call 0x144ABCA60
	inline void BRING_VEHICLE_TO_HALT( const Guid & p0, float p1, int p2, bool p3, bool p4 ) { call::InvokeVoid( 0x61CD95DFD9F4170F, p0, p1, p2, p3, p4 ); } // call 0x144ABC990
	inline void _0x2BAF357063FBEB02( const Guid & p0 ) { call::InvokeVoid( 0x2BAF357063FBEB02, p0 ); } // call 0x144ABC880
	inline void _0x1DAF9AF03C1C9880( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x1DAF9AF03C1C9880, p0, p1 ); } // call 0x144ABC1C0
	inline bool _0x17BBFE4ACBF7D4FB( const Guid & p0 ) { return call::Invoke<int>( 0x17BBFE4ACBF7D4FB, p0 ) != 0; } // call 0x144ABC180
	inline bool _0x0BE9ACFC940DE496( const Guid & p0 ) { return call::Invoke<int>( 0x0BE9ACFC940DE496, p0 ) != 0; } // call 0x144ABC0C0
	inline bool _0x78E8893BD9BFBF72( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x78E8893BD9BFBF72, p0, p1, p2 ) != 0; } // call 0x144ABC020
	inline bool _0xF6534AAD44D4B5D5( const Guid & p0 ) { return call::Invoke<int>( 0xF6534AAD44D4B5D5, p0 ) != 0; } // call 0x145E8C340
	inline bool _0xC19A80D20BE2AE9D( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xC19A80D20BE2AE9D, p0, p1 ) != 0; } // call 0x144ABBE40
	inline bool _0x080ED752EDC9FB6E( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x080ED752EDC9FB6E, p0, p1 ) != 0; } // call 0x144ABBDB0
	inline bool _0xA8D6909BDF987ECD( int p0 ) { return call::Invoke<int>( 0xA8D6909BDF987ECD, p0 ) != 0; } // call 0x144ABBD10
	inline bool _0xD7FA81D97726E299( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xD7FA81D97726E299, p0, p1, p2 ) != 0; } // call 0x144ABBC80
	inline void _0xEFD6DB54B79843AA( const Guid & p0 ) { call::InvokeVoid( 0xEFD6DB54B79843AA, p0 ); } // call 0x144ABBC30
	inline void _0xCB47A028930DA6E8( int p0 ) { call::InvokeVoid( 0xCB47A028930DA6E8, p0 ); } // call 0x144ABBC20
	inline void _0xBFF4BED033D87F63( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBFF4BED033D87F63, p0, p1 ); } // call 0x144ABBBB0
	inline void _0xC94FBBCAD4B9A1F2( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC94FBBCAD4B9A1F2, p0, p1 ); } // call 0x144ABBB20
	inline void _0x3210EACB106ACAB4() { call::InvokeVoid( 0x3210EACB106ACAB4 ); } // call 0x144ABBB10
	inline void _0x573F8825B35ADF1C( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x573F8825B35ADF1C, p0, p1 ); } // call 0x144ABBA30
	inline void _0xBF4D48DAFE1A0EC1( const Guid & p0 ) { call::InvokeVoid( 0xBF4D48DAFE1A0EC1, p0 ); } // call 0x144ABB9E0
	inline void _0x07D64BA4BED55C55( const Guid & p0 ) { call::InvokeVoid( 0x07D64BA4BED55C55, p0 ); } // call 0x144ABB9B0
	inline void _0x1C20467F01ED5D89( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x1C20467F01ED5D89, p0, p1, p2 ); } // call 0x144ABB950
	inline void _0x8220BB95272A44A8() { call::InvokeVoid( 0x8220BB95272A44A8 ); } // call 0x144ABB940
	inline void _0x7DA10FE89C13A666( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x7DA10FE89C13A666, p0, p1, p2, p3 ); } // call 0x144ABB890
	inline void _0xEDDCDDDD92A5C845() { call::InvokeVoid( 0xEDDCDDDD92A5C845 ); } // call 0x144ABB880
	inline void CLEAR_PED_LAST_WEAPON_DAMAGE( const Guid & p0 ) { call::InvokeVoid( 0x39A0971BF78270B4, p0 ); } // call 0x144ABB830
	inline void _0x99C31C733F25BFC5( const Guid & p0 ) { call::InvokeVoid( 0x99C31C733F25BFC5, p0 ); } // call 0x144ABB7D0
	inline void _0xC4AD19D8F7614287() { call::InvokeVoid( 0xC4AD19D8F7614287 ); } // call 0x144ABB7A0
	inline void _0xD7D7C7A6864E6652( const Guid & p0 ) { call::InvokeVoid( 0xD7D7C7A6864E6652, p0 ); } // call 0x144ABB750
	inline void _0xD7BA8774BEA96B8F( const Guid & p0 ) { call::InvokeVoid( 0xD7BA8774BEA96B8F, p0 ); } // call 0x144ABB710
	inline void _0x4DE55F6043573D55( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4DE55F6043573D55, p0, p1 ); } // call 0x144ABB6A0
	inline void _0x45E4187C92A06196( int p0 ) { call::InvokeVoid( 0x45E4187C92A06196, p0 ); } // call 0x144ABB680
	inline void _0x0FFFA09603F21411() { call::InvokeVoid( 0x0FFFA09603F21411 ); } // call 0x144ABB670
	inline void _0x4EE5B0CDE747CC22( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4EE5B0CDE747CC22, p0, p1 ); } // call 0x144ABB5D0
	inline void _0x18F2B7D8F3B285A6( int p0, int p1, float p2 ) { call::InvokeVoid( 0x18F2B7D8F3B285A6, p0, p1, p2 ); } // call 0x144ABB4F0
	inline void _0x161F03958F48C2E0( int p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x161F03958F48C2E0, p0, p1, p2, p3, p4 ); } // call 0x144ABA910
	inline void _0x62DA3479F92C2A34( int p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x62DA3479F92C2A34, p0, p1, p2, p3, p4 ); } // call 0x144AB9F10
	inline void CONTROL_LANDING_GEAR( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEA900015AEBAFFA7, p0, p1 ); } // call 0x144AB9EB0
	inline int _GET_TRAIN_CARRIAGE_TRAILER_NUMBER( const Guid & p0 ) { return call::Invoke<int>( 0x3CED96829F482E23, p0 ); } // call 0x144AB9E60
	inline int _CREATE_ANTI_GRIEF_VOLUME( int p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0xEA99CA4EF14873D4, p0, p1, p2, p3 ); } // call 0x144AB9DC0
	inline void CREATE_PICK_UP_ROPE_FOR_CARGOBOB( const Guid & p0 ) { call::InvokeVoid( 0x47C77FC1BD0B5A74, p0 ); } // call 0x144AB9D60
	inline int _CREATE_SPEED_VOLUME() { return call::Invoke<int>( 0x51891F834418971C ); } // call 0x1422106E0, always 18446744073709551615
	inline void * _CREATE_TRAIN_ASYNC( const Guid & p0, const Guid & p1, const Guid & p2, void * p3, int p4 ) { return call::Invoke<void *>( 0xD726B338CE1546BF, p0, p1, p2, p3, p4 ); } // call 0x144AB94C0
	inline void * VI_CREATE_VEHICLE_ASYNC( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, void * p6, int p7 ) { return call::Invoke<void *>( 0xE964952958DEF7B3, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144AB82C0
	inline int CREATE_VOLUME_AGGREGATE() { return call::Invoke<int>( 0x2ED60EF9A6090A3E ); } // call 0x144AB8260
	inline int _CREATE_VOLUME_BY_HASH( int p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0xE5062379AFDFDD05, p0, p1, p2, p3 ); } // call 0x141B9DBF0
	inline void * VI_CREATE_WORLD_ITEM_ASYNC( void * p0, void * p1, void * p2, void * p3, void * p4, void * p5, void * p6, void * p7, void * p8, void * p9, void * p10, void * p11, void * p12, void * p13, void * p14, void * p15, void * p16, void * p17, void * p18, int p19 ) { return call::Invoke<void *>( 0x369B62E9F091CA37, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17, p18, p19 ); } // call 0x145F40560
	inline void _0x6619251BCEC81237( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6619251BCEC81237, p0, p1 ); } // call 0x144AB71E0
	inline void DELETE_ALL_TRAINS() { call::InvokeVoid( 0x7A0E80085CEDF5EC ); } // call 0x144AB71D0
	inline void DELETE_MISSION_TRAIN( void * p0 ) { call::InvokeVoid( 0xF8174A8FF2C9CF04, p0 ); } // call 0x144AB7140
	inline void DELETE_VEHICLE( void * p0 ) { call::InvokeVoid( 0x73B58F071DF56F62, p0 ); } // call 0x144AB70F0
	inline void DELETE_VOLUME( int p0 ) { call::InvokeVoid( 0xA3B9C5ACBC079810, p0 ); } // call 0x140BD3120
	inline void _0x527947B6825C609A( int p0 ) { call::InvokeVoid( 0x527947B6825C609A, p0 ); } // call 0x141A385B0
	inline void _0x91753F641F5D1848( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x91753F641F5D1848, p0, p1 ); } // call 0x144AB7050
	inline bool _0xFDC3FF6D4426BD55( const Guid & p0 ) { return call::Invoke<int>( 0xFDC3FF6D4426BD55, p0 ) != 0; } // call 0x144AB6FF0
	inline void _0xC6FD67CD328ED51C( const Guid & p0 ) { call::InvokeVoid( 0xC6FD67CD328ED51C, p0 ); } // call 0x144AB6FB0
	inline int DETACH_VEHICLE_FROM_ANY_TOW_TRUCK() { return call::Invoke<int>( 0x2A6CF278FD7300BD ); } // inline, always 0
	inline void DETACH_VEHICLE_FROM_TOW_TRUCK( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x52217E13FD005437, p0, p1 ); } // call 0x144AB6F30
	inline void DETACH_VEHICLE_FROM_TRAILER( const Guid & p0 ) { call::InvokeVoid( 0xC2AA01AE86445C34, p0 ); } // call 0x144AB6EF0
	inline void SET_DISABLE_VEHICLE_ENGINE_FIRES( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xD4F946A12EB911A0, p0, p1 ); } // call 0x144AB6E90
	inline void SET_DISABLE_VEHICLE_PETROL_TANK_DAMAGE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5DFFE3EBA86A0418, p0, p1 ); } // call 0x144AB6E30
	inline void SET_DISABLE_VEHICLE_PETROL_TANK_FIRES( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE64FB50048F67954, p0, p1 ); } // call 0x144AB6DD0
	inline void _0xA27BA470752F9564( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA27BA470752F9564, p0, p1 ); } // call 0x144AB6D40
	inline void _0x5301BE5AE8740118( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5301BE5AE8740118, p0, p1 ); } // call 0x144AB6CE0
	inline void _0x3DC6DBB87789B026( const Guid & p0, float p1 ) { call::InvokeVoid( 0x3DC6DBB87789B026, p0, p1 ); } // call 0x144AB6C70
	inline void _0x2028E822EB5D2B44( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2028E822EB5D2B44, p0, p1 ); } // call 0x144AB6BE0
	inline void _0x91C88489A4B3C205( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x91C88489A4B3C205, p0, p1, p2 ); } // call 0x144AB6BB0
	inline bool _0xFA8A33A686CE9E58( const Guid & p0 ) { return call::Invoke<int>( 0xFA8A33A686CE9E58, p0 ) != 0; } // call 0x144AB6B40
	inline bool _0x9CF6E8769F46145F() { return call::Invoke<int>( 0x9CF6E8769F46145F ) != 0; } // call 0x144AB69B0
	inline bool _0xE5FF2A5FBF08962C( int p0, int p1 ) { return call::Invoke<int>( 0xE5FF2A5FBF08962C, p0, p1 ) != 0; } // call 0x144AB6960
	inline bool _0x038E89DC55611D55( const Guid & p0, bool p1, int p2, int p3 ) { return call::Invoke<int>( 0x038E89DC55611D55, p0, p1, p2, p3 ) != 0; } // call 0x145E8C260
	inline bool _0xE72C15645374D90C( const Guid & p0 ) { return call::Invoke<int>( 0xE72C15645374D90C, p0 ) != 0; } // call 0x144AB6920
	inline bool _0xE92BFD6718D9FDC2( const Guid & p0 ) { return call::Invoke<int>( 0xE92BFD6718D9FDC2, p0 ) != 0; } // call 0x144AB68C0
	inline bool _0x3FAFC54A40461B2E( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x3FAFC54A40461B2E, p0, p1 ) != 0; } // call 0x145A30550
	inline bool _0x1A15286F2D390FFA( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x1A15286F2D390FFA, p0, p1 ) != 0; } // call 0x14213D4D0
	inline bool _IS_VEHICLE_DAMAGED( const Guid & p0 ) { return call::Invoke<int>( 0xEF99580478F91280, p0 ) != 0; } // call 0x144AB6830
	inline bool _0x668E1BDBC2DA5019( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x668E1BDBC2DA5019, p0, p1 ) != 0; } // call 0x144AB67D0
	inline bool DOES_VEHICLE_HAVE_ROOF( const Guid & p0 ) { return call::Invoke<int>( 0x1D786AA96BCE2FAF, p0 ) != 0; } // call 0x14213D490
	inline bool DOES_VEHICLE_HAVE_STUCK_VEHICLE_CHECK( const Guid & p0 ) { return call::Invoke<int>( 0x8D195A833E7B9681, p0 ) != 0; } // call 0x144AB6760
	inline bool DOES_VEHICLE_HAVE_WEAPONS( const Guid & p0 ) { return call::Invoke<int>( 0x73ECAFC5B85FCEBB, p0 ) != 0; } // call 0x144AB66F0
	inline bool _0x59FFCC19B9968A8C( void * p0, void * p1 ) { return call::Invoke<int>( 0x59FFCC19B9968A8C, p0, p1 ) != 0; } // call 0x14213D330
	inline bool _0xEE98B7EB81B808CC( void * p0, void * p1 ) { return call::Invoke<int>( 0xEE98B7EB81B808CC, p0, p1 ) != 0; } // call 0x14213D1E0
	inline bool _0xE9287C410F231E23( const Guid & p0, float p1, void * p2 ) { return call::Invoke<int>( 0xE9287C410F231E23, p0, p1, p2 ) != 0; } // call 0x141A20EA0
	inline bool DOES_VOLUME_EXIST( int p0 ) { return call::Invoke<int>( 0x124CCD5C6D5872F4, p0 ) != 0; } // call 0x140C9DA40
	inline bool _0x5E4F8A54789BD137( void * p0, bool p1 ) { return call::Invoke<int>( 0x5E4F8A54789BD137, p0, p1 ) != 0; } // call 0x144AB6670
	inline bool _0xC1250C5A07910E4B( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0xC1250C5A07910E4B, p0, p1, p2 ) != 0; } // call 0x144AB6580
	inline bool _0x053DFCF9204C3328( int p0, void * p1, int p2 ) { return call::Invoke<int>( 0x053DFCF9204C3328, p0, p1, p2 ) != 0; } // call 0x144AB6500
	inline void _0x68DE53D66EC185BE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x68DE53D66EC185BE, p0, p1 ); } // call 0x144AB6480
	inline void _0x12200912444685B0( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x12200912444685B0, p0, p1 ); } // call 0x144AB63F0
	inline void _0x5EACBDEB0F91A9D4( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x5EACBDEB0F91A9D4, p0, p1, p2 ); } // call 0x144AB6360
	inline void _0xF3EC1BE581569450( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF3EC1BE581569450, p0, p1 ); } // call 0x144AB60D0
	inline bool _0x0BD67FB8D7739376( const Guid & p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x0BD67FB8D7739376, p0, p1, p2, p3 ) != 0; } // call 0x144AB6070
	inline bool _0x0C9944B00BBAAA5B( const Guid & p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x0C9944B00BBAAA5B, p0, p1, p2, p3 ) != 0; } // call 0x144AB6010
	inline void _0x2A22DD533106013E( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2A22DD533106013E, p0, p1 ); } // call 0x144AB5F80
	inline void EXPLODE_VEHICLE( const Guid & p0, void * p1, bool p2, const Guid & p3 ) { call::InvokeVoid( 0x13A896288A231261, p0, p1, p2, p3 ); } // call 0x144AB5E70
	inline void _0x696CF6284BD35199( void * p0 ) { call::InvokeVoid( 0x696CF6284BD35199, p0 ); } // call 0x144AB5E20
	inline void * _0x8D383C0A47FA2ECC( const Guid & p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0x8D383C0A47FA2ECC, p0, p1, p2, p3 ); } // call 0x144AB5D70
	inline void _0x8935AEE02C9B7EE4( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8935AEE02C9B7EE4, p0, p1 ); } // call 0x144AB5D10
	inline void * _0xAACEC5D9D51B3526( int p0, void * p1, int p2 ) { return call::Invoke<void *>( 0xAACEC5D9D51B3526, p0, p1, p2 ); } // call 0x144AB5C70
	inline void _0x8E7C399BC0AADA18( int p0 ) { call::InvokeVoid( 0x8E7C399BC0AADA18, p0 ); } // call 0x144AB5C20
	inline void _0x6C3A3CC588007F74( const Guid & p0 ) { call::InvokeVoid( 0x6C3A3CC588007F74, p0 ); } // call 0x144AB5BD0
	inline void _0x480A9699F266E31D( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x480A9699F266E31D, p0, p1 ); } // call 0x144AB5B70
	inline void _0xDC987046E61C3B9E( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xDC987046E61C3B9E, p0, p1 ); } // call 0x144AB5B10
	inline void _0x9057E2A16DD88D98( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9057E2A16DD88D98, p0, p1 ); } // call 0x144AB5AB0
	inline void _0x2CC5F65D18384C09( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x2CC5F65D18384C09, p0, p1, p2 ); } // call 0x144AB5A20
	inline void _0xB9CC3597CC6ED20C( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB9CC3597CC6ED20C, p0, p1 ); } // call 0x144AB59C0
	inline bool _0x5EDFE108B19BE3E9( const Guid & p0 ) { return call::Invoke<int>( 0x5EDFE108B19BE3E9, p0 ) != 0; } // call 0x14213D100
	inline bool _0x4F7A7C3A9D5F296E( void * p0, void * p1 ) { return call::Invoke<int>( 0x4F7A7C3A9D5F296E, p0, p1 ) != 0; } // call 0x145B22430
	inline void _0xFDD11D31045E5532( void * p0, bool p1 ) { call::InvokeVoid( 0xFDD11D31045E5532, p0, p1 ); } // call 0x144AB5700
	inline void _0x9069370E191C5863( void * p0, void * p1 ) { call::InvokeVoid( 0x9069370E191C5863, p0, p1 ); } // call 0x144AB5510
	inline void _0x6701043B76F92249( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x6701043B76F92249, p0, p1 ); } // call 0x144AB5390
	inline int _GET_AMMO_IN_PED_WEAPON_FROM_GUID( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xDE0AE69BB7DC0EC5, p0, p1 ); } // call 0x1412E8440
	inline bool _GET_AMMO_IN_CLIP_BY_INVENTORY_UID( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x767F0AE99870FF7A, p0, p1, p2 ) != 0; } // call 0x144AB5220
	inline void * _0x71442C4A7E303719( const Guid & p0 ) { return call::Invoke<void *>( 0x71442C4A7E303719, p0 ); } // call 0x144AB49F0
	inline bool _0xCAFAF0FE05C5742D( int p0, void * p1 ) { return call::Invoke<int>( 0xCAFAF0FE05C5742D, p0, p1 ) != 0; } // call 0x144AB4890
	inline bool _0x0333B71EC5ECD7C7( int p0, void * p1 ) { return call::Invoke<int>( 0x0333B71EC5ECD7C7, p0, p1 ) != 0; } // call 0x144AB4650
	inline bool _0x7F0389929C8724FE( const Guid & p0, const Guid & p1, void * p2 ) { return call::Invoke<int>( 0x7F0389929C8724FE, p0, p1, p2 ) != 0; } // call 0x144AB4450
	inline bool _0xF15B520E5BC58EDA( const Guid & p0 ) { return call::Invoke<int>( 0xF15B520E5BC58EDA, p0 ) != 0; } // call 0x144AB43E0
	inline void GET_BEST_PED_SHORTARM_GUID( const Guid & p0, void * p1, int p2, int p3 ) { call::InvokeVoid( 0xB83308C90AD426B4, p0, p1, p2, p3 ); } // call 0x144AB4300
	inline int _GET_BEST_PED_WEAPON_IN_GROUP( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0x6718391760986D62, p0, p1, p2, p3 ); } // call 0x144AB4270
	inline void _GIVE_WEAPON_COMPONENT_TO_PED( const Guid & p0, void * p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x5BA70317CD6A8746, p0, p1, p2, p3, p4 ); } // call 0x144AB41D0
	inline void _GET_BEST_PED_WEAPON_IN_INVENTORY( const Guid & p0, int p1, void * p2, int p3 ) { call::InvokeVoid( 0xEB3717478467AFF9, p0, p1, p2, p3 ); } // call 0x144AB40F0
	inline int GET_BEST_PED_WEAPON( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x7477751D7B7C1671, p0, p1, p2 ); } // call 0x145E8C190
	inline bool _0x96F1441FCF093B9A( const Guid & p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0x96F1441FCF093B9A, p0, p1, p2 ) != 0; } // call 0x144AB40A0
	inline bool _0x0C76704333786CA0( const Guid & p0 ) { return call::Invoke<int>( 0x0C76704333786CA0, p0 ) != 0; } // call 0x144AB4030
	inline bool _0x0CB72C05680C2188( const Guid & p0 ) { return call::Invoke<int>( 0x0CB72C05680C2188, p0 ) != 0; } // call 0x144AB3FF0
	inline void * _GET_TRAIN_MODEL_FROM_TRAIN_CONFIG_BY_CAR_INDEX( int p0, int p1 ) { return call::Invoke<void *>( 0x60660F2A720A095E, p0, p1 ); } // call 0x144AB3FB0
	inline Guid _0x46BF6C6691559A1D( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x46BF6C6691559A1D, p0, p1 ); } // call 0x144AB3F20
	inline void * _0xD809B4AB263B9F59( const Guid & p0 ) { return call::Invoke<void *>( 0xD809B4AB263B9F59, p0 ); } // call 0x144AB38E0
	inline int _0xC2FB115B1654CE7E( const Guid & p0 ) { return call::Invoke<int>( 0xC2FB115B1654CE7E, p0 ); } // call 0x14213D020
	inline int GET_CONVERTIBLE_ROOF_STATE( const Guid & p0 ) { return call::Invoke<int>( 0xB0FD0B996326BA85, p0 ); } // call 0x144AB3730
	inline int _GET_CURRENT_AMMO_TYPE_FROM_GUID( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xA9A929595062E985, p0, p1 ); } // call 0x14213CF20
	inline int _GET_CURRENT_PED_WEAPON_AMMO_TYPE( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xCAA011EC8184E65B, p0, p1 ); } // call 0x144AB3690
	inline int _0x635344FA7BEFA8BF( const Guid & p0 ) { return call::Invoke<int>( 0x635344FA7BEFA8BF, p0 ); } // call 0x144AB3640
	inline int _0xE7792AAFEEF5A851( const Guid & p0 ) { return call::Invoke<int>( 0xE7792AAFEEF5A851, p0 ); } // call 0x14133BB70
	inline int _0x5F92584040AFFA8B( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x5F92584040AFFA8B, p0, p1 ); } // call 0x144AB35E0
	inline bool GET_CURRENT_PED_VEHICLE_WEAPON( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x32C7CD23EFE8A7D4, p0, p1 ) != 0; } // call 0x144AB3570
	inline Guid GET_CURRENT_PED_WEAPON_ENTITY_INDEX( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x650F4A03C4C6F56C, p0, p1 ); } // call 0x14213CE40
	inline bool _GET_PED_CURRENT_WEAPON_AMMO_GUID( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xC498B5E24B6DE1D7, p0, p1 ) != 0; } // call 0x145E8C0F0
	inline int _GET_VEHICLE_LOOK_SET_HASH( const Guid & p0 ) { return call::Invoke<int>( 0xDE8970004F3DF5DE, p0 ); } // call 0x144AB3520
	inline Guid _0x4B9A8E71926063E3( const Guid & p0 ) { return call::Invoke<Guid>( 0x4B9A8E71926063E3, p0 ); } // call 0x144AB3490
	inline int _0x2E5B68EBD9A750A6( int p0 ) { return call::Invoke<int>( 0x2E5B68EBD9A750A6, p0 ); } // call 0x144AB3470
	inline bool _0x9149E478C9BDF1F4( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x9149E478C9BDF1F4, p0, p1, p2 ) != 0; } // call 0x144AB33E0
	inline bool _0x27977681D72C2E0B( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x27977681D72C2E0B, p0, p1 ) != 0; } // call 0x144AB32D0
	inline int _0x040A2DCCD0A3E2E6( int p0, void * p1 ) { return call::Invoke<int>( 0x040A2DCCD0A3E2E6, p0, p1 ); } // call 0x144AB2F40
	inline int _GET_AMMO_RECOMMENDED_TYPE_FOR_WEAPON( int p0 ) { return call::Invoke<int>( 0x70CEED7D1368EFE5, p0 ); } // call 0x144AB2EC0
	inline int _GET_DEFAULT_UNARMED_WEAPON_HASH( const Guid & p0 ) { return call::Invoke<int>( 0x12D191DEF700EF66, p0 ); } // call 0x14213CCB0
	inline float _0xC2C6F549CEA56D14( const Guid & p0, const Guid & p1, const Guid & p2, bool p3 ) { return call::Invoke<float>( 0xC2C6F549CEA56D14, p0, p1, p2, p3 ); } // call 0x144AB2AB0
	inline int _GET_DISPLAY_NAME_FROM_VEHICLE_MODEL( void * p0 ) { return call::Invoke<int>( 0x18E48FD30685E9FA, p0 ); } // call 0x144AB2A70
	inline float _0x3FCAEFF921DFB6A6( const Guid & p0 ) { return call::Invoke<float>( 0x3FCAEFF921DFB6A6, p0 ); } // call 0x144AB2A00
	inline Guid GET_DRIVER_OF_VEHICLE( const Guid & p0 ) { return call::Invoke<Guid>( 0x9C8175D8D69C4A3E, p0 ); } // call 0x14213CC40
	inline void * _GET_VEHICLE_INTERIOR_LAYOUT_HASH( const Guid & p0 ) { return call::Invoke<void *>( 0x88F0FDBEF5048BA8, p0 ); } // call 0x144AB2920
	inline Guid GET_ENTITY_ATTACHED_TO_CARGOBOB( const Guid & p0 ) { return call::Invoke<Guid>( 0x6F01E9E1DD20E629, p0 ); } // call 0x145E8C060
	inline Guid GET_ENTITY_ATTACHED_TO_TOW_TRUCK( const Guid & p0 ) { return call::Invoke<Guid>( 0xC0A55E5736330E13, p0 ); } // call 0x144AB2880
	inline Guid _GET_VEHICLE_LAYOUT_INFO_GUID( const Guid & p0 ) { return call::Invoke<Guid>( 0x482590AB1FA75036, p0 ); } // call 0x144AB2740
	inline int GET_VEHICLE_NUMBER_OF_PASSENGERS( const Guid & p0 ) { return call::Invoke<int>( 0x8832864DA60C0E9A, p0 ); } // call 0x144AB26E0
	inline bool _0xE0F77EF5F108143D( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xE0F77EF5F108143D, p0, p1 ) != 0; } // call 0x144AB2670
	inline bool _0x790A5E6474E3089F( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x790A5E6474E3089F, p0, p1 ) != 0; } // call 0x144AB25F0
	inline bool _0xE18BBEDBDDCB13CC( const Guid & p0 ) { return call::Invoke<int>( 0xE18BBEDBDDCB13CC, p0 ) != 0; } // call 0x144AB25C0
	inline Guid _0x516CCA3A3FB37DC3( const Guid & p0 ) { return call::Invoke<Guid>( 0x516CCA3A3FB37DC3, p0 ); } // call 0x144AB2470
	inline Guid _0x73F8039A431D57CB( int p0 ) { return call::Invoke<Guid>( 0x73F8039A431D57CB, p0 ); } // call 0x144AB2420
	inline bool _0xD682BA28A7788719( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xD682BA28A7788719, p0, p1 ) != 0; } // call 0x144AB23C0
	inline int _0x869C1F4818C690F1( const Guid & p0 ) { return call::Invoke<int>( 0x869C1F4818C690F1, p0 ); } // call 0x144AB2360
	inline float GET_HELI_TAIL_ROTOR_HEALTH( const Guid & p0 ) { return call::Invoke<float>( 0xD47F7ED518D78418, p0 ); } // call 0x144AB2300
	inline Guid _0x2C6B60F41C27E554( int p0 ) { return call::Invoke<Guid>( 0x2C6B60F41C27E554, p0 ); } // call 0x144AB2230
	inline Guid _0xCF9E785D13044A44( int p0 ) { return call::Invoke<Guid>( 0xCF9E785D13044A44, p0 ); } // call 0x144AB21E0
	inline int _0xD5EB6B16E95E5493( int p0 ) { return call::Invoke<int>( 0xD5EB6B16E95E5493, p0 ); } // call 0x144AB2190
	inline bool _0xAABEA727DE03C1ED( int p0 ) { return call::Invoke<int>( 0xAABEA727DE03C1ED, p0 ) != 0; } // call 0x144AB2020
	inline int _0x15A1B2441A62C3A7( int p0 ) { return call::Invoke<int>( 0x15A1B2441A62C3A7, p0 ); } // call 0x144AB1FE0
	inline int _0xC61CC6A37AB3C49F( int p0 ) { return call::Invoke<int>( 0xC61CC6A37AB3C49F, p0 ); } // call 0x144AB1FA0
	inline bool _0xD9BCAEDBF52DD574( int p0 ) { return call::Invoke<int>( 0xD9BCAEDBF52DD574, p0 ) != 0; } // call 0x144AB1F60
	inline bool _0x898283EB3310D61C( int p0 ) { return call::Invoke<int>( 0x898283EB3310D61C, p0 ) != 0; } // call 0x14182A220
	inline void * _0xAE754FE0CAE78C11() { return call::Invoke<void *>( 0xAE754FE0CAE78C11 ); } // call 0x14213CB00
	inline float _0x5F025CB9FDEB6D7D( const Guid & p0 ) { return call::Invoke<float>( 0x5F025CB9FDEB6D7D, p0 ); } // call 0x144AB1F00
	inline void _0x1AAE56AB524CF015( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x1AAE56AB524CF015, p0, p1 ); } // call 0x144AB1D70
	inline bool _0xE309996C4B25D9CB( const Guid & p0 ) { return call::Invoke<int>( 0xE309996C4B25D9CB, p0 ) != 0; } // call 0x144AB1CC0
	inline bool _0xEE4205B1CDCE0A87( const Guid & p0 ) { return call::Invoke<int>( 0xEE4205B1CDCE0A87, p0 ) != 0; } // call 0x144AB1C70
	inline bool GET_IS_LEFT_VEHICLE_HEADLIGHT_DAMAGED( const Guid & p0 ) { return call::Invoke<int>( 0x91C3DD274DB23C2B, p0 ) != 0; } // call 0x144AB1AE0
	inline bool GET_IS_RIGHT_VEHICLE_HEADLIGHT_DAMAGED( const Guid & p0 ) { return call::Invoke<int>( 0xBC956B2BF73179A5, p0 ) != 0; } // call 0x144AB1950
	inline bool _0x4EF42D5028285F5F( const Guid & p0 ) { return call::Invoke<int>( 0x4EF42D5028285F5F, p0 ) != 0; } // call 0x14213C9F0
	inline bool GET_IS_VEHICLE_ENGINE_RUNNING( const Guid & p0 ) { return call::Invoke<int>( 0xD33613CFE552CF8A, p0 ) != 0; } // call 0x144AB1900
	inline bool _0x27E7B33B0CC9215F( const Guid & p0 ) { return call::Invoke<int>( 0x27E7B33B0CC9215F, p0 ) != 0; } // call 0x144AB18C0
	inline bool _0x55884961C95B8932( const Guid & p0 ) { return call::Invoke<int>( 0x55884961C95B8932, p0 ) != 0; } // call 0x144AB1870
	inline bool _0x37092468DD860B52( const Guid & p0 ) { return call::Invoke<int>( 0x37092468DD860B52, p0 ) != 0; } // call 0x144AB1810
	inline bool _0x2FB2FA06BE5442A1( const Guid & p0 ) { return call::Invoke<int>( 0x2FB2FA06BE5442A1, p0 ) != 0; } // call 0x144AB17C0
	inline int _0x0F6BB7512E461A16() { return call::Invoke<int>( 0x0F6BB7512E461A16 ); } // inline, always 0
	inline bool GET_IS_WAYPOINT_RECORDING_LOADED( int p0 ) { return call::Invoke<int>( 0x5FF9C3A234B17417, p0 ) != 0; } // call 0x144AB17B0
	inline int _0x84DF289BC5755C43( int p0 ) { return call::Invoke<int>( 0x84DF289BC5755C43, p0 ); } // call 0x145E8C010
	inline int _0xE3D22B2FE484F784( int p0 ) { return call::Invoke<int>( 0xE3D22B2FE484F784, p0 ); } // call 0x144AB16D0
	inline int _0x3B68CCEB6494CEB8( int p0 ) { return call::Invoke<int>( 0x3B68CCEB6494CEB8, p0 ); } // call 0x14213C900
	inline int GET_LANDING_GEAR_STATE( const Guid & p0 ) { return call::Invoke<int>( 0xE0A329F24C24000F, p0 ); } // call 0x144AB1680
	inline float _0x0576C0D444F18393( const Guid & p0, int p1, int p2 ) { return call::Invoke<float>( 0x0576C0D444F18393, p0, p1, p2 ); } // call 0x145A79980
	inline Guid VI_GET_PLAYERS_LAST_VEHICLE_B() { return call::Invoke<Guid>( 0x4696A1E656B0C1F5 ); } // call 0x144AB1610
	inline Guid GET_LAST_PED_IN_VEHICLE_SEAT( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x011502588BA7C4E6, p0, p1 ); } // call 0x144AB1580
	inline bool _0x4D649D5A69C1BD17( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x4D649D5A69C1BD17, p0, p1 ) != 0; } // call 0x144AB1520
	inline bool _0x67AB7A0838693A63( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x67AB7A0838693A63, p0, p1 ) != 0; } // call 0x144AB14C0
	inline void * _0x0ED48AFE8A2DE9E3( void * p0 ) { return call::Invoke<void *>( 0x0ED48AFE8A2DE9E3, p0 ); } // call 0x144AB1440
	inline int _0xC4A38EA3C3ACF553( int p0 ) { return call::Invoke<int>( 0xC4A38EA3C3ACF553, p0 ); } // call 0x144AB1400
	inline bool _0x8CB2BC12796D1755( const Guid & p0, void * p1, int p2 ) { return call::Invoke<int>( 0x8CB2BC12796D1755, p0, p1, p2 ) != 0; } // call 0x144AB12B0
	inline int _0x8110F5FB7875F2D7( int p0, void * p1 ) { return call::Invoke<int>( 0x8110F5FB7875F2D7, p0, p1 ); } // call 0x144AB11B0
	inline int _0xA5B2BE144B19336C( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA5B2BE144B19336C, p0, p1 ); } // call 0x144AB1050
	inline bool _0x27D6B757C9F687D8( int p0, void * p1 ) { return call::Invoke<int>( 0x27D6B757C9F687D8, p0, p1 ) != 0; } // call 0x144AB0F00
	inline int _0xFE41ADD8B7FECF66( int p0, void * p1 ) { return call::Invoke<int>( 0xFE41ADD8B7FECF66, p0, p1 ); } // call 0x144AB0DB0
	inline bool GET_MAX_AMMO( const Guid & p0, void * p1, int p2 ) { return call::Invoke<int>( 0x85DF36CC23E9EDD3, p0, p1, p2 ) != 0; } // call 0x14149E3F0
	inline int GET_VEHICLE_MAX_NUMBER_OF_PASSENGERS( const Guid & p0 ) { return call::Invoke<int>( 0xEA19D1F9563AA0E3, p0 ); } // call 0x14213C8A0
	inline bool _0x59D18972BBE09530( int p0, void * p1 ) { return call::Invoke<int>( 0x59D18972BBE09530, p0, p1 ) != 0; } // call 0x144AB0A20
	inline void _0x0E0FD900737C79F8( const Guid & p0, int p1, void * p2, void * p3 ) { call::InvokeVoid( 0x0E0FD900737C79F8, p0, p1, p2, p3 ); } // call 0x144AB0790
	inline void _0xE51D7285C47A12D1( const Guid & p0, int p1, void * p2 ) { call::InvokeVoid( 0xE51D7285C47A12D1, p0, p1, p2 ); } // call 0x144AB0620
	inline void _0xA94B764BC661FD57( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xA94B764BC661FD57, p0, p1 ); } // call 0x144AB04A0
	inline bool _0x16622DEA083F0D14( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x16622DEA083F0D14, p0, p1 ) != 0; } // call 0x144AB00A0
	inline void _0x2E5604C482904422( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x2E5604C482904422, p0, p1 ); } // call 0x144AAFF30
	inline void _0x4FB74118B6329EAD( void * p0, void * p1 ) { call::InvokeVoid( 0x4FB74118B6329EAD, p0, p1 ); } // call 0x144AAFC20
	inline void _0x0681EF3CF8D7BDD6( void * p0, void * p1 ) { call::InvokeVoid( 0x0681EF3CF8D7BDD6, p0, p1 ); } // call 0x144AAF920
	inline Guid _0xC2CD1FDE5F355294( void * p0, int p1 ) { return call::Invoke<Guid>( 0xC2CD1FDE5F355294, p0, p1 ); } // call 0x144AAF910
	inline float _0x464CBA94B8F82BF2( void * p0 ) { return call::Invoke<float>( 0x464CBA94B8F82BF2, p0 ); } // call 0x144AAF900
	inline Guid _0x2A34841C4E7BC6BE( int p0 ) { return call::Invoke<Guid>( 0x2A34841C4E7BC6BE, p0 ); } // call 0x144AAF800
	inline bool _0xEA6BBD45D8A1E164( int p0, void * p1 ) { return call::Invoke<int>( 0xEA6BBD45D8A1E164, p0, p1 ) != 0; } // call 0x144AAF690
	inline bool _0x8C34ACCDBCC0A7F5( int p0, void * p1 ) { return call::Invoke<int>( 0x8C34ACCDBCC0A7F5, p0, p1 ) != 0; } // call 0x144AAF4A0
	inline bool _0xA090BB4E508ADB54( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xA090BB4E508ADB54, p0, p1 ) != 0; } // call 0x144AAF1D0
	inline bool _0x63D7BB8E3FF9C42E( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x63D7BB8E3FF9C42E, p0, p1, p2 ) != 0; } // call 0x144AAF0E0
	inline bool _0x505F442D9B201ACE( int p0, void * p1 ) { return call::Invoke<int>( 0x505F442D9B201ACE, p0, p1 ) != 0; } // call 0x144AAEEF0
	inline float _0x0A701377E82B5CF3( const Guid & p0 ) { return call::Invoke<float>( 0x0A701377E82B5CF3, p0 ); } // call 0x144AAEEA0
	inline int _0xFDE509DAE3D96C66( const Guid & p0 ) { return call::Invoke<int>( 0xFDE509DAE3D96C66, p0 ); } // call 0x144AAEDB0
	inline float _0x46E82A5954F3ADAE( const Guid & p0 ) { return call::Invoke<float>( 0x46E82A5954F3ADAE, p0 ); } // call 0x144AAED60
	inline Guid _0xCD28527820488E8B( const Guid & p0, float p1 ) { return call::Invoke<Guid>( 0xCD28527820488E8B, p0, p1 ); } // call 0x145B06CC0
	inline int _0x480901571F47CE59( const Guid & p0 ) { return call::Invoke<int>( 0x480901571F47CE59, p0 ); } // call 0x144AAECE0
	inline int _0x44A2FA4AF7437839( const Guid & p0 ) { return call::Invoke<int>( 0x44A2FA4AF7437839, p0 ); } // call 0x144AAEC60
	inline int _0x5480F51BCA4DD119( const Guid & p0 ) { return call::Invoke<int>( 0x5480F51BCA4DD119, p0 ); } // call 0x144AAEC10
	inline int _0xD592797508A108A0( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xD592797508A108A0, p0, p1 ); } // call 0x141B99FF0
	inline int GET_NUMBER_OF_VEHICLE_COLOURS( const Guid & p0 ) { return call::Invoke<int>( 0xED2A9000E44053EB, p0 ); } // call 0x144AAEBD0
	inline int _GET_NUM_CARS_FROM_TRAIN_CONFIG( int p0 ) { return call::Invoke<int>( 0xA357B0379CABDC2A, p0 ); } // call 0x144AAEBB0
	inline int GET_NUMBER_OF_VEHICLE_DOORS( const Guid & p0 ) { return call::Invoke<int>( 0x187C68171888220C, p0 ); } // call 0x144AAEB60
	inline int _0x6B577B79D6CBA4DA( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x6B577B79D6CBA4DA, p0, p1, p2 ); } // call 0x144AAEA40
	inline int _0xAE0CB4A1F40EDF81( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0xAE0CB4A1F40EDF81, p0, p1 ); } // call 0x1416F4860
	inline int GET_PED_AMMO_BY_TYPE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xAA86B93EC62DDFCE, p0, p1 ); } // call 0x145E8BEC0
	inline int GET_PED_AMMO_TYPE_FROM_WEAPON( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xCD94608B80152C74, p0, p1 ); } // call 0x145A8C8D0
	inline void _0x4507AB24F1A1BD0E( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x4507AB24F1A1BD0E, p0, p1 ); } // call 0x14213C840
	inline bool _0xD1850149DD0BAE01( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xD1850149DD0BAE01, p0, p1 ) != 0; } // call 0x144AAE990
	inline Guid GET_PED_IN_VEHICLE_SEAT( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x8F49AC9944BF22DD, p0, p1 ); } // call 0x144AAE900
	inline bool _0x6C87037D8038A882( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6C87037D8038A882, p0, p1 ) != 0; } // call 0x1414F1FB0
	inline bool _0xBA8D5AFA8221D032( const Guid & p0 ) { return call::Invoke<int>( 0xBA8D5AFA8221D032, p0 ) != 0; } // call 0x144AAE8A0
	inline bool _0xA4B340BDB0255DE6( const Guid & p0 ) { return call::Invoke<int>( 0xA4B340BDB0255DE6, p0 ) != 0; } // call 0x14213C7D0
	inline int _0xF380A6478D1C5B1B( const Guid & p0 ) { return call::Invoke<int>( 0xF380A6478D1C5B1B, p0 ); } // call 0x144AAE860
	inline int _0x63A9D53D4780C66D( const Guid & p0 ) { return call::Invoke<int>( 0x63A9D53D4780C66D, p0 ); } // call 0x144AAE810
	inline int GET_PED_WAYPOINT_PROGRESS( const Guid & p0 ) { return call::Invoke<int>( 0xAFFE1F6BD8DF5558, p0 ); } // call 0x144AAE7F0
	inline bool GET_PED_WEAPON_GUID_AT_ATTACH_POINT( const Guid & p0, void * p1, int p2, int p3 ) { return call::Invoke<int>( 0xA71ADD9A96D61DDE, p0, p1, p2, p3 ) != 0; } // call 0x141079670
	inline int _0x12BD107A5DF6EB7D( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x12BD107A5DF6EB7D, p0, p1 ); } // call 0x144AAE770
	inline Guid _0xFE34BDA9FCF6B6B6( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0xFE34BDA9FCF6B6B6, p0, p1 ); } // call 0x144AAE6D0
	inline bool _0x996762451A138FFA( int p0, float p1, void * p2, void * p3 ) { return call::Invoke<int>( 0x996762451A138FFA, p0, p1, p2, p3 ) != 0; } // call 0x144AAE630
	inline void _0x5E7295BC62A9C0D7( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0x5E7295BC62A9C0D7, p0, p1, p2 ); } // call 0x144AAE220
	inline void _0xC16C62D9131B10A7( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xC16C62D9131B10A7, p0, p1 ); } // call 0x144AAC8C0
	inline int _GET_VEHICLE_LOOK_1( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x30781299D6C7DCAA, p0, p1 ); } // call 0x144AAE1A0
	inline void _0x790B3ACEB11C5D0E( int p0, void * p1 ) { call::InvokeVoid( 0x790B3ACEB11C5D0E, p0, p1 ); } // call 0x144AADF40
	inline void _0x9BAAB367846C7BE1( const Guid & p0, void * p1, int p2, int p3 ) { call::InvokeVoid( 0x9BAAB367846C7BE1, p0, p1, p2, p3 ); } // call 0x144AADE80
	inline Guid _0x45C31B9F8782A497( const Guid & p0 ) { return call::Invoke<Guid>( 0x45C31B9F8782A497, p0 ); } // call 0x144AADE40
	inline bool _0x1D4245553D40C914( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x1D4245553D40C914, p0, p1 ) != 0; } // call 0x144AADDA0
	inline bool _0xCC9674C536710C5C( int p0, void * p1, void * p2, void * p3 ) { return call::Invoke<int>( 0xCC9674C536710C5C, p0, p1, p2, p3 ) != 0; } // call 0x144AADA80
	inline Guid GET_RANDOM_VEHICLE_BACK_BUMPER_IN_SPHERE( const Guid & p0, float p1, void * p2, int p3, const Guid & p4 ) { return call::Invoke<Guid>( 0xCAC92F6C14265773, p0, p1, p2, p3, p4 ); } // call 0x144AADA30
	inline Guid GET_RANDOM_VEHICLE_FRONT_BUMPER_IN_SPHERE( const Guid & p0, float p1, void * p2, int p3, const Guid & p4 ) { return call::Invoke<Guid>( 0x067936C0C47A72C9, p0, p1, p2, p3, p4 ); } // call 0x144AAD9E0
	inline Guid GET_RANDOM_VEHICLE_IN_SPHERE( const Guid & p0, float p1, void * p2, int p3 ) { return call::Invoke<Guid>( 0x9BF5426069120B2A, p0, p1, p2, p3 ); } // call 0x144AAD620
	inline Guid _0x0655B748BDA840CC( float p0, float p1, float p2, float p3, void * p4 ) { return call::Invoke<Guid>( 0x0655B748BDA840CC, p0, p1, p2, p3, p4 ); } // call 0x144AAD180
	inline bool _0xD4FDD90280068F62( const Guid & p0, int p1, bool p2, bool p3, void * p4, int p5 ) { return call::Invoke<int>( 0xD4FDD90280068F62, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x144AACF80
	inline float _0x0E2EAF351DD42328( const Guid & p0, bool p1 ) { return call::Invoke<float>( 0x0E2EAF351DD42328, p0, p1 ); } // call 0x144AACE10
	inline int _GET_PED_CURRENT_HELD_WEAPON( const Guid & p0 ) { return call::Invoke<int>( 0xA8FED2547BDA3A0F, p0 ); } // call 0x14213C790
	inline void _0xEDF4BCCE7422ED10( int p0, void * p1 ) { call::InvokeVoid( 0xEDF4BCCE7422ED10, p0, p1 ); } // call 0x144AACC20
	inline void _0xE9DBC6AEE3CA9477( int p0, void * p1 ) { call::InvokeVoid( 0xE9DBC6AEE3CA9477, p0, p1 ); } // call 0x144AACA30
	inline void _0xF8E8A410C61F68B1( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xF8E8A410C61F68B1, p0, p1 ); } // call 0x144AAC8C0
	inline void _0x05EEB529A39B2789( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x05EEB529A39B2789, p0, p1 ); } // call 0x144AAC860
	inline bool _0xBC06F313686F26B2( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xBC06F313686F26B2, p0, p1 ) != 0; } // call 0x144AAC810
	inline bool _0xD5388D88F2465FEB( int p0 ) { return call::Invoke<int>( 0xD5388D88F2465FEB, p0 ) != 0; } // call 0x144AAC800
	inline Guid _GET_TRAIN_CAR( const Guid & p0 ) { return call::Invoke<Guid>( 0x5E32AF5A98E5F836, p0 ); } // call 0x144AAC790
	inline Guid GET_TRAIN_CARRIAGE( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0xB3246CD32F04F6C5, p0, p1 ); } // call 0x144AAC710
	inline Guid _GET_TRAIN_VEHICLE_FROM_INDEX( const Guid & p0 ) { return call::Invoke<Guid>( 0x80FEFC7717285E68, p0 ); } // call 0x14213C6A0
	inline void * _0x5339989DC27B1523( int p0 ) { return call::Invoke<void *>( 0x5339989DC27B1523, p0 ); } // call 0x144AAC670
	inline Guid GET_VEHICLE_ATTACHED_TO_CARGOBOB( const Guid & p0 ) { return call::Invoke<Guid>( 0xA6C187F86AE53D5F, p0 ); } // call 0x144AAC5C0
	inline float GET_VEHICLE_ACCELERATION( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xD4D958DC886674C1, p0, p1 ); } // call 0x144AAC4F0
	inline float GET_VEHICLE_BODY_HEALTH( const Guid & p0 ) { return call::Invoke<float>( 0x81CC3E91BDEEC47A, p0 ); } // call 0x141A9C9C0
	inline int GET_VEHICLE_CAUSE_OF_DESTRUCTION( const Guid & p0 ) { return call::Invoke<int>( 0x0B586D9EFBE0BE69, p0 ); } // call 0x144AAC480
	inline bool _0xA10B60B3B7652E54( int p0, void * p1 ) { return call::Invoke<int>( 0xA10B60B3B7652E54, p0, p1 ) != 0; } // call 0x144AAC270
	inline int GET_VEHICLE_CLASS_FROM_NAME( void * p0 ) { return call::Invoke<int>( 0x295D8BE7A3545C70, p0 ); } // call 0x144AAC230
	inline int GET_VEHICLE_CLASS( const Guid & p0 ) { return call::Invoke<int>( 0xB9A1D69F41F0839E, p0 ); } // call 0x144AAC1F0
	inline void GET_VEHICLE_COLOURS( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x9CD285459F2C40F9, p0, p1, p2 ); } // call 0x144AAC130
	inline float GET_VEHICLE_DIRT_LEVEL( const Guid & p0 ) { return call::Invoke<float>( 0x08DEC77710F86AAA, p0 ); } // call 0x144AAC0E0
	inline float GET_VEHICLE_DOOR_ANGLE_RATIO( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x098A5D55219FEBD4, p0, p1 ); } // call 0x144AAC040
	inline int GET_VEHICLE_DOOR_LOCK_STATUS( const Guid & p0 ) { return call::Invoke<int>( 0xB0DB962C379802EB, p0 ); } // call 0x144AABFF0
	inline bool GET_VEHICLE_DOORS_LOCKED_FOR_PLAYER( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xBE533EC3A71E2B6E, p0, p1 ) != 0; } // call 0x144AABF50
	inline Guid _0x81289C2011ED8A5D( const Guid & p0, bool p1 ) { return call::Invoke<Guid>( 0x81289C2011ED8A5D, p0, p1 ); } // call 0x144AABEF0
	inline float GET_VEHICLE_ENGINE_HEALTH( const Guid & p0 ) { return call::Invoke<float>( 0xBC4DDF7E6F240053, p0 ); } // call 0x141733D60
	inline float GET_VEHICLE_ENVEFF_SCALE( const Guid & p0 ) { return call::Invoke<float>( 0xC69FD0AC27EBDCDC, p0 ); } // call 0x144AABE50
	inline float GET_VEHICLE_ESTIMATED_MAX_SPEED( const Guid & p0 ) { return call::Invoke<float>( 0x6EAD60F401AD0CBB, p0 ); } // call 0x144AABD90
	inline int _0xC5FDA9F7CD48D9FF( const Guid & p0 ) { return call::Invoke<int>( 0xC5FDA9F7CD48D9FF, p0 ); } // call 0x144AABD10
	inline int GET_VEHICLE_INDIVIDUAL_DOOR_LOCK_STATUS( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xE972168150B97EF6, p0, p1 ); } // call 0x144AABCA0
	inline int GET_VEHICLE_LAYOUT_HASH( const Guid & p0 ) { return call::Invoke<int>( 0xB9DE77E58B70307F, p0 ); } // call 0x144AABC50
	inline void * _0x23ABD12A62A2B452( void * p0 ) { return call::Invoke<void *>( 0x23ABD12A62A2B452, p0 ); } // call 0x144AABA80
	inline int _0xC25D404CF77FA2CD( void * p0 ) { return call::Invoke<int>( 0xC25D404CF77FA2CD, p0 ); } // call 0x144AAB990
	inline int _0xB64AF11F02C23FA3( const Guid & p0 ) { return call::Invoke<int>( 0xB64AF11F02C23FA3, p0 ); } // call 0x144AAB940
	inline void * _0x9226881282A84EA0( void * p0 ) { return call::Invoke<void *>( 0x9226881282A84EA0, p0 ); } // call 0x144AAB770
	inline bool _0x71BAF6DA5F71A88F( void * p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x71BAF6DA5F71A88F, p0, p1, p2 ) != 0; } // call 0x144AAB580
	inline void * _0xF5794C05D9290ABC( const Guid & p0 ) { return call::Invoke<void *>( 0xF5794C05D9290ABC, p0 ); } // call 0x144AAB310
	inline void * _0x925CCED065F1D275( void * p0 ) { return call::Invoke<void *>( 0x925CCED065F1D275, p0 ); } // call 0x144AAB140
	inline int _0x7279FD16F3057A70( void * p0 ) { return call::Invoke<int>( 0x7279FD16F3057A70, p0 ); } // call 0x144AAB050
	inline int _0x8EA42ED715E314E3( void * p0 ) { return call::Invoke<int>( 0x8EA42ED715E314E3, p0 ); } // call 0x144AAAF60
	inline int _0x40A1B1F0CA052032( int p0 ) { return call::Invoke<int>( 0x40A1B1F0CA052032, p0 ); } // call 0x144AAAE80
	inline bool _IS_VEHICLE_RECIPE_BIT_SET( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x49332DB0E89E355E, p0, p1 ) != 0; } // call 0x144AAAE20
	inline int _0xAC7E989CA0303B7A( int p0 ) { return call::Invoke<int>( 0xAC7E989CA0303B7A, p0 ); } // call 0x144AAADF0
	inline void * _0x745232A5EAF4CDBF( int p0 ) { return call::Invoke<void *>( 0x745232A5EAF4CDBF, p0 ); } // call 0x144AAAD00
	inline int GET_VEHICLE_MODEL_NUMBER_OF_SEATS( void * p0 ) { return call::Invoke<int>( 0x00C5E83C65A878C9, p0 ); } // call 0x145E8BE60
	inline bool _0xC08ADF8833F50C7F( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xC08ADF8833F50C7F, p0, p1, p2 ) != 0; } // call 0x144AAAB00
	inline int _0xA81D93C14400F82A( int p0 ) { return call::Invoke<int>( 0xA81D93C14400F82A, p0 ); } // call 0x14213C540
	inline int _GET_VEHICLE_LOOK_2( const Guid & p0 ) { return call::Invoke<int>( 0x987CB4E695EEC1BF, p0 ); } // call 0x144AAA8C0
	inline bool _0x1A7C08EC2F2AD549( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x1A7C08EC2F2AD549, p0, p1 ) != 0; } // call 0x14213C4B0
	inline float _0x1721E2C44D50D142( const Guid & p0, bool p1 ) { return call::Invoke<float>( 0x1721E2C44D50D142, p0, p1 ); } // call 0x145B94DF0
	inline float _0x67DBA2EBEC606795( const Guid & p0 ) { return call::Invoke<float>( 0x67DBA2EBEC606795, p0 ); } // call 0x145E8BE10
	inline void _0x9D3825FF88C2ACF0( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x9D3825FF88C2ACF0, p0, p1, p2 ); } // call 0x14213C420
	inline float GET_VEHICLE_PETROL_TANK_HEALTH( const Guid & p0 ) { return call::Invoke<float>( 0x92AF6741E1A564CA, p0 ); } // call 0x144AAA890
	inline int GET_VEHICLE_PLATE_TYPE( const Guid & p0 ) { return call::Invoke<int>( 0x326D86CE4371B078, p0 ); } // call 0x144AAA7A0
	inline int _0xB5F440FBEDEBC47E( int p0 ) { return call::Invoke<int>( 0xB5F440FBEDEBC47E, p0 ); } // call 0x144AAA790
	inline float _0x44C7D18B3358FD04( const Guid & p0 ) { return call::Invoke<float>( 0x44C7D18B3358FD04, p0 ); } // call 0x144AAA740
	inline bool _0x4A445400B6B64704( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x4A445400B6B64704, p0, p1 ) != 0; } // call 0x145E8BDA0
	inline bool GET_VEHICLE_TRAILER_VEHICLE( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x613CF8BE307985DC, p0, p1 ) != 0; } // call 0x145E8BD40
	inline bool GET_VEHICLE_TYRES_CAN_BURST( const Guid & p0 ) { return call::Invoke<int>( 0x04A118052839F2CC, p0 ) != 0; } // call 0x144AAA6F0
	inline float _0x6BC62C6CCDC75E99( const Guid & p0 ) { return call::Invoke<float>( 0x6BC62C6CCDC75E99, p0 ); } // call 0x144AAA6C0
	inline int GET_VEHICLE_WAYPOINT_PROGRESS( const Guid & p0 ) { return call::Invoke<int>( 0x03991EA667DB3007, p0 ); } // call 0x144AAA690
	inline int GET_VEHICLE_WAYPOINT_TARGET_POINT( const Guid & p0 ) { return call::Invoke<int>( 0x7461A442BE949D53, p0 ); } // call 0x144AAA5E0
	inline int _0x3FFEBA819F9FD60A( const Guid & p0 ) { return call::Invoke<int>( 0x3FFEBA819F9FD60A, p0 ); } // call 0x144AAA590
	inline bool _0xB2A7B40FB307E3DD( const Guid & p0 ) { return call::Invoke<int>( 0xB2A7B40FB307E3DD, p0 ) != 0; } // call 0x144AAA540
	inline int GET_VEHICLE_WINDOW_TINT( const Guid & p0 ) { return call::Invoke<int>( 0x7B4F18B61EF608EC, p0 ); } // call 0x144AAA4C0
	inline int _0xE88BDD93351703EB( void * p0 ) { return call::Invoke<int>( 0xE88BDD93351703EB, p0 ); } // call 0x144AAA3F0
	inline void _GET_VOLUME_BOUNDS( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0x0D239F60A8C8E665, p0, p1, p2 ); } // call 0x144AAA3A0
	inline Vec3 GET_VOLUME_COORDS( int p0 ) { return call::Invoke<Vec3>( 0xC59D079908F0FFFE, p0 ); } // call 0x14213C3D0
	inline int _0x48D47A74CAE28E47( int p0 ) { return call::Invoke<int>( 0x48D47A74CAE28E47, p0 ); } // call 0x14213C3B0
	inline int _0xBE72557D090ABB82( const Guid & p0 ) { return call::Invoke<int>( 0xBE72557D090ABB82, p0 ); } // call 0x140350170
	inline int GET_VOLUME_LOCK_REQUEST_STATUS( int p0 ) { return call::Invoke<int>( 0xBA0A7DFD4CC59FBC, p0 ); } // call 0x140E1F5E0
	inline Guid _0xF3A2846480287202( int p0 ) { return call::Invoke<Guid>( 0xF3A2846480287202, p0 ); } // call 0x144AAA350
	inline Vec3 GET_VOLUME_ROTATION( int p0 ) { return call::Invoke<Vec3>( 0xEB76EEDDE798A436, p0 ); } // call 0x144AAA050
	inline Guid GET_VOLUME_SCALE( int p0 ) { return call::Invoke<Guid>( 0xBE922981C1D5DA4D, p0 ); } // call 0x14213C340
	inline int _0x842F0FB46148CDC9( int p0 ) { return call::Invoke<int>( 0x842F0FB46148CDC9, p0 ); } // call 0x144AA9FE0
	inline bool GET_WATER_HEIGHT_NO_WAVES( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x5D9D3FC0230C96F5, p0, p1 ) != 0; } // call 0x144AA9EF0
	inline bool GET_WATER_HEIGHT( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xD77EC09603574DC0, p0, p1 ) != 0; } // call 0x144AA9E00
	inline float GET_WAYPOINT_DISTANCE_ALONG_ROUTE( int p0, int p1 ) { return call::Invoke<float>( 0x789C1B685A4896FA, p0, p1 ); } // call 0x144AA9DC0
	inline int _0x9A7476CB0B95515E( int p0, void * p1 ) { return call::Invoke<int>( 0x9A7476CB0B95515E, p0, p1 ); } // call 0x144AA9CA0
	inline void _0xC09B62A1DA9B69FB( int p0, void * p1 ) { call::InvokeVoid( 0xC09B62A1DA9B69FB, p0, p1 ); } // call 0x144AA9C50
	inline void _0x5908565E92A7BEBF( int p0, void * p1 ) { call::InvokeVoid( 0x5908565E92A7BEBF, p0, p1 ); } // call 0x144AA9B00
	inline Guid GET_WEAPON_OBJECT_FROM_PED( const Guid & p0 ) { return call::Invoke<Guid>( 0x4BFA2EE339598764, p0 ); } // call 0x144AA9990
	inline int GET_WEAPON_OBJECT_TINT_INDEX( const Guid & p0 ) { return call::Invoke<int>( 0xCBF8B37FBB89EB79, p0 ); } // call 0x144AA9930
	inline int GET_WEAPONTYPE_GROUP( int p0 ) { return call::Invoke<int>( 0xAE6600DA1235EB35, p0 ); } // call 0x14213C320
	inline int _0xDCE05283B904C370( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xDCE05283B904C370, p0, p1 ); } // call 0x1410FF6F0
	inline bool _0x5B532239C068DB3A( const Guid & p0 ) { return call::Invoke<int>( 0x5B532239C068DB3A, p0 ) != 0; } // call 0x144AA98E0
	inline int _0x16960EE3286DA07D( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x16960EE3286DA07D, p0, p1 ); } // call 0x144AA9850
	inline void * _0xCAC8B3FE410DB19E( const Guid & p0, int p1, int p2, void * p3, int p4 ) { return call::Invoke<void *>( 0xCAC8B3FE410DB19E, p0, p1, p2, p3, p4 ); } // call 0x144AA9650
	inline void _GIVE_WEAPON_COLLECTION_TO_PED( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x338DA2FB7665FB50, p0, p1, p2 ); } // call 0x14213C2C0
	inline void * VI_GIVE_ITEM_TO_PED_ASYNC( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, void * p4, int p5 ) { return call::Invoke<void *>( 0xF6B90B9A3B4F8493, p0, p1, p2, p3, p4, p5 ); } // call 0x14192CE10
	inline bool _0x3090BE32D0316550( const Guid & p0 ) { return call::Invoke<int>( 0x3090BE32D0316550, p0 ) != 0; } // call 0x144AA95E0
	inline bool _0x2406FA358778EF86( const Guid & p0 ) { return call::Invoke<int>( 0x2406FA358778EF86, p0 ) != 0; } // call 0x144AA95A0
	inline bool HAS_INSTANT_FILL_VEHICLE_POPULATION_FINISHED() { return call::Invoke<int>( 0xA1E703CED8FE2FE2 ) != 0; } // call 0x144AA9590
	inline bool _0xDE48D6CE4243AB4E( const Guid & p0 ) { return call::Invoke<int>( 0xDE48D6CE4243AB4E, p0 ) != 0; } // call 0x14213C110
	inline bool _0xFC9D0AD97D30A03C( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xFC9D0AD97D30A03C, p0, p1 ) != 0; } // call 0x144AA9530
	inline bool _0xCAC43A3DF62352DD( const Guid & p0 ) { return call::Invoke<int>( 0xCAC43A3DF62352DD, p0 ) != 0; } // call 0x144AA94D0
	inline bool HAS_PED_GOT_WEAPON( const Guid & p0, int p1, int p2, bool p3 ) { return call::Invoke<int>( 0x770BD74372134FD0, p0, p1, p2, p3 ) != 0; } // call 0x141AEE780
	inline bool _0x48218A70BA2B8590( int p0 ) { return call::Invoke<int>( 0x48218A70BA2B8590, p0 ) != 0; } // call 0x142E10DD0
	inline bool _0x65EB595747E04F8D( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x65EB595747E04F8D, p0, p1 ) != 0; } // call 0x144AA9430
	inline bool _0x45D0C48719C61BB6( int p0 ) { return call::Invoke<int>( 0x45D0C48719C61BB6, p0 ) != 0; } // call 0x144AA9400
	inline bool _HAS_TRAIN_LOADED( const Guid & p0 ) { return call::Invoke<int>( 0x2AF6DFA142C3B5D1, p0 ) != 0; } // call 0x144AA93A0
	inline bool HAS_VEHICLE_ASSET_LOADED( void * p0 ) { return call::Invoke<int>( 0xB436EC3746CA0CEA, p0 ) != 0; } // call 0x144AA9310
	inline bool HAS_VEHICLE_GOT_PROJECTILE_ATTACHED( const Guid & p0, const Guid & p1, int p2, int p3 ) { return call::Invoke<int>( 0xB82FF7B0B35A7223, p0, p1, p2, p3 ) != 0; } // call 0x144AA9200
	inline bool _0x13D369A3CA56FC2B( const Guid & p0 ) { return call::Invoke<int>( 0x13D369A3CA56FC2B, p0 ) != 0; } // call 0x144AA91B0
	inline bool _0xB242861C8F623782( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xB242861C8F623782, p0, p1 ) != 0; } // call 0x144AA90F0
	inline void _HIDE_PED_WEAPONS( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0x21C39C1303337791, p0, p1, p2 ); } // call 0x145E8BCA0
	inline void HIDE_PED_WEAPON_FOR_SCRIPTED_CUTSCENE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x68F53F867A8BBED0, p0, p1 ); } // call 0x144AA9090
	inline void INSTANTLY_FILL_VEHICLE_POPULATION() { call::InvokeVoid( 0xCFD94ED0E00FF24B ); } // call 0x145A74100
	inline bool _0xA2E21E7BB392A436( int p0 ) { return call::Invoke<int>( 0xA2E21E7BB392A436, p0 ) != 0; } // call 0x144AA8FC0
	inline bool _0x22DE892D5313DC2E( const Guid & p0 ) { return call::Invoke<int>( 0x22DE892D5313DC2E, p0 ) != 0; } // call 0x144AA8F70
	inline bool _0x07B4887FF02E094C( const Guid & p0 ) { return call::Invoke<int>( 0x07B4887FF02E094C, p0 ) != 0; } // call 0x144AA8F20
	inline bool IS_ANY_PED_RAPPELLING_FROM_HELI( const Guid & p0 ) { return call::Invoke<int>( 0x3C606152DC93FBC2, p0 ) != 0; } // call 0x144AA8D10
	inline bool _0x8753EB13DE77F4FC( const Guid & p0 ) { return call::Invoke<int>( 0x8753EB13DE77F4FC, p0 ) != 0; } // call 0x144AA8CC0
	inline bool _0xBA26F0546829725B( const Guid & p0 ) { return call::Invoke<int>( 0xBA26F0546829725B, p0 ) != 0; } // call 0x144AA8C70
	inline bool _0x7B709051A1569264( const Guid & p0 ) { return call::Invoke<int>( 0x7B709051A1569264, p0 ) != 0; } // call 0x144AA8C20
	inline bool IS_BIG_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0x3B8DE6D73078E050, p0 ) != 0; } // call 0x144AA8BD0
	inline bool _0x9189233313C710AC( const Guid & p0 ) { return call::Invoke<int>( 0x9189233313C710AC, p0 ) != 0; } // call 0x144AA8B50
	inline bool _0x4F69C0F97CCD0A35( const Guid & p0 ) { return call::Invoke<int>( 0x4F69C0F97CCD0A35, p0 ) != 0; } // call 0x144AA8AD0
	inline bool _IS_BOAT_GROUNDED( const Guid & p0, float p1, float p2 ) { return call::Invoke<int>( 0x89DD2F14CF2794D4, p0, p1, p2 ) != 0; } // call 0x144AA8A30
	inline bool _0x6CD4873A6CEDFAC5( const Guid & p0 ) { return call::Invoke<int>( 0x6CD4873A6CEDFAC5, p0 ) != 0; } // call 0x144AA89D0
	inline bool _0x6740619AD7787698( const Guid & p0 ) { return call::Invoke<int>( 0x6740619AD7787698, p0 ) != 0; } // call 0x144AA8990
	inline bool _0xC981A23D29869D65( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC981A23D29869D65, p0, p1 ) != 0; } // call 0x144AA8940
	inline bool _0x15E60C8CAACBDB32( int p0 ) { return call::Invoke<int>( 0x15E60C8CAACBDB32, p0 ) != 0; } // call 0x1418AB5F0
	inline bool _0x4CA90C91B5999C20( const Guid & p0 ) { return call::Invoke<int>( 0x4CA90C91B5999C20, p0 ) != 0; } // call 0x144AA8860
	inline bool IS_ENTITY_ATTACHED_TO_HANDLER_FRAME( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x1248DF544D54C642, p0, p1 ) != 0; } // call 0x144AA87D0
	inline bool IS_ENTRY_POINT_FOR_SEAT_CLEAR( const Guid & p0, const Guid & p1, int p2, int p3, int p4 ) { return call::Invoke<int>( 0x0B5C14A87F22334D, p0, p1, p2, p3, p4 ) != 0; } // call 0x144AA8700
	inline bool _0x3E044C412BDF60C5() { return call::Invoke<int>( 0x3E044C412BDF60C5 ) != 0; } // call 0x144AA86F0
	inline bool _0x338BA50A44ED0EE7( const Guid & p0 ) { return call::Invoke<int>( 0x338BA50A44ED0EE7, p0 ) != 0; } // call 0x144AA8680
	inline bool _0x0EDAF24C4F42011D( const Guid & p0 ) { return call::Invoke<int>( 0x0EDAF24C4F42011D, p0 ) != 0; } // call 0x144AA8610
	inline bool IS_HELI_PART_BROKEN( const Guid & p0, bool p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x573F05454566636A, p0, p1, p2, p3 ) != 0; } // call 0x144AA8570
	inline bool _0x7C9005E835A5EA6D( int p0 ) { return call::Invoke<int>( 0x7C9005E835A5EA6D, p0 ) != 0; } // call 0x144AA8530
	inline bool _IS_LANDING_GEAR_INTACT( const Guid & p0 ) { return call::Invoke<int>( 0xB3E191FB51F0E95F, p0 ) != 0; } // call 0x144AA84E0
	inline bool _0x1A222320871FDED3( const Guid & p0 ) { return call::Invoke<int>( 0x1A222320871FDED3, p0 ) != 0; } // call 0x144AA8490
	inline bool _IS_RECIPE_AVAILABLE_FOR_VEHICLE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2A3EF9B7C56C783A, p0, p1 ) != 0; } // call 0x144AA8440
	inline bool _0x6926DC255AACE5BE( int p0 ) { return call::Invoke<int>( 0x6926DC255AACE5BE, p0 ) != 0; } // call 0x144AA8370
	inline bool _0x6A3A984C13B3B0E7( const Guid & p0 ) { return call::Invoke<int>( 0x6A3A984C13B3B0E7, p0 ) != 0; } // call 0x144AA8320
	inline bool _0xEADD6B39D749F8B8( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0xEADD6B39D749F8B8, p0, p1, p2 ) != 0; } // call 0x144AA81B0
	inline bool _0xE540D30EBBB22BDE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xE540D30EBBB22BDE, p0, p1 ) != 0; } // call 0x14213BFA0
	inline bool IS_PED_ARMED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xF5C1568E3496F097, p0, p1 ) != 0; } // call 0x144AA7FF0
	inline bool IS_PED_CARRYING_WEAPON( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2BD74AAD0D65E791, p0, p1 ) != 0; } // call 0x144AA7F90
	inline bool _IS_PED_CURRENT_WEAPON_HOLSTERED( const Guid & p0 ) { return call::Invoke<int>( 0x272EFAD142263DCA, p0 ) != 0; } // call 0x144AA7F40
	inline bool _IS_PED_WEAPON_VALID_FOR_PED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xF7B925104D03C73F, p0, p1 ) != 0; } // call 0x14213BF50
	inline bool _IS_PED_WEAPON_READY_TO_SHOOT_B( const Guid & p0 ) { return call::Invoke<int>( 0xF73BB8B4588F1292, p0 ) != 0; } // call 0x14213BF40
	inline bool IS_PED_WEAPON_READY_TO_SHOOT( const Guid & p0 ) { return call::Invoke<int>( 0x0D0D98B647F35D6B, p0 ) != 0; } // call 0x144AA7ED0
	inline bool _0xE78CFDF3E21262AF( const Guid & p0 ) { return call::Invoke<int>( 0xE78CFDF3E21262AF, p0 ) != 0; } // call 0x144AA7E60
	inline bool IS_POINT_IN_VOLUME( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xEF3A3F140DA958AD, p0, p1 ) != 0; } // call 0x140E49D70
	inline bool _0x4697374685BC247D( const Guid & p0 ) { return call::Invoke<int>( 0x4697374685BC247D, p0 ) != 0; } // call 0x144AA7E40
	inline bool _0xD8BAC4EDE0891D4C( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xD8BAC4EDE0891D4C, p0, p1, p2 ) != 0; } // call 0x144AA7DC0
	inline int _0xBF689561B112C108( int p0 ) { return call::Invoke<int>( 0xBF689561B112C108, p0 ); } // call 0x14213BED0
	inline bool _IS_VEHICLE_SEAT_FREE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xB24186B0315E971B, p0, p1 ) != 0; } // call 0x144AA7D70
	inline bool IS_THIS_MODEL_A_BICYCLE( void * p0 ) { return call::Invoke<int>( 0xD7CA5AE9D45F5198, p0 ) != 0; } // call 0x14213BE90
	inline bool IS_THIS_MODEL_A_BIKE( void * p0 ) { return call::Invoke<int>( 0xDEDA33888CCE42E0, p0 ) != 0; } // call 0x14213BE40
	inline bool IS_THIS_MODEL_A_BOAT( void * p0 ) { return call::Invoke<int>( 0xA48BC4EA86630383, p0 ) != 0; } // call 0x14213BDF0
	inline bool IS_THIS_MODEL_A_CAR( void * p0 ) { return call::Invoke<int>( 0x53852E42645E00E9, p0 ) != 0; } // call 0x14213BDB0
	inline bool IS_THIS_MODEL_A_HELI( void * p0 ) { return call::Invoke<int>( 0x6241EB3F464A92E9, p0 ) != 0; } // call 0x14213BD70
	inline bool _IS_THIS_MODEL_A_SUBMERSIBLE( void * p0 ) { return call::Invoke<int>( 0xB9874E62FB539C94, p0 ) != 0; } // call 0x14213BD20
	inline bool IS_THIS_MODEL_A_PLANE( void * p0 ) { return call::Invoke<int>( 0x535078529427C5E3, p0 ) != 0; } // call 0x14213BCE0
	inline bool IS_THIS_MODEL_A_QUADBIKE( void * p0 ) { return call::Invoke<int>( 0xEAFCEB0E8164EABF, p0 ) != 0; } // call 0x14213BCA0
	inline bool IS_THIS_MODEL_A_TRAIN( void * p0 ) { return call::Invoke<int>( 0x3E120E8B03F73707, p0 ) != 0; } // call 0x14213BC50
	inline bool _0x1595C752D7F33290( const Guid & p0 ) { return call::Invoke<int>( 0x1595C752D7F33290, p0 ) != 0; } // call 0x144AA7D30
	inline bool _IS_TURRET_SEAT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x8E42F445123DFA25, p0, p1 ) != 0; } // call 0x144AA7CD0
	inline bool _0x0FD8AD026B6D9320( const Guid & p0 ) { return call::Invoke<int>( 0x0FD8AD026B6D9320, p0 ) != 0; } // call 0x14213BB90
	inline bool IS_VEHICLE_DRIVEABLE( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<int>( 0xF09D8C864792D64E, p0, p1, p2 ) != 0; } // call 0x144AA7C20
	inline bool IS_VEHICLE_A_CONVERTIBLE( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x4393C2F18484220C, p0, p1 ) != 0; } // call 0x14213BB30
	inline bool IS_VEHICLE_ALARM_ACTIVATED( const Guid & p0 ) { return call::Invoke<int>( 0xBADBA0A62170658B, p0 ) != 0; } // call 0x145E8BC60
	inline bool _0xF6EEA69D3C3FC26A( const Guid & p0 ) { return call::Invoke<int>( 0xF6EEA69D3C3FC26A, p0 ) != 0; } // call 0x144AA7BB0
	inline bool IS_VEHICLE_ATTACHED_TO_TRAILER( const Guid & p0 ) { return call::Invoke<int>( 0xC427798F0A4DD78D, p0 ) != 0; } // call 0x145E8BC10
	inline bool _0x9A0C5429826FCC3C( const Guid & p0 ) { return call::Invoke<int>( 0x9A0C5429826FCC3C, p0 ) != 0; } // call 0x144AA7B60
	inline bool _IS_VEHICLE_BROUGHT_TO_HALT( const Guid & p0 ) { return call::Invoke<int>( 0xFC25F193BFBAD843, p0 ) != 0; } // call 0x144AA7AE0
	inline bool _0x3C78FFBE0EB10A9B( const Guid & p0 ) { return call::Invoke<int>( 0x3C78FFBE0EB10A9B, p0 ) != 0; } // call 0x144AA7AA0
	inline bool _IS_VEHICLE_DOOR_BROKEN( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xFD52CBFD168644A9, p0, p1 ) != 0; } // call 0x144AA7A30
	inline bool IS_VEHICLE_DOOR_DAMAGED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x1CCF9BB8A9653CFA, p0, p1 ) != 0; } // call 0x144AA79A0
	inline bool IS_VEHICLE_DOOR_FULLY_OPEN( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC3856EF8851E6EEB, p0, p1 ) != 0; } // call 0x144AA78D0
	inline bool IS_VEHICLE_EXTRA_TURNED_ON( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xDAE82BAE3137EEBD, p0, p1 ) != 0; } // call 0x144AA7860
	inline bool _0x065EEE33E7F82B83( const Guid & p0 ) { return call::Invoke<int>( 0x065EEE33E7F82B83, p0 ) != 0; } // call 0x144AA7820
	inline bool _0x070E39257F4E0EF0( const Guid & p0 ) { return call::Invoke<int>( 0x070E39257F4E0EF0, p0 ) != 0; } // call 0x144AA7790
	inline bool _0x2BDACD959D4223F0( const Guid & p0 ) { return call::Invoke<int>( 0x2BDACD959D4223F0, p0 ) != 0; } // call 0x144AA7740
	inline bool IS_VEHICLE_HIGH_DETAIL( const Guid & p0 ) { return call::Invoke<int>( 0x219079AB3CB207EC, p0 ) != 0; } // call 0x144AA76F0
	inline bool IS_VEHICLE_IN_BURNOUT( const Guid & p0 ) { return call::Invoke<int>( 0x03F9F3B7C0AFD657, p0 ) != 0; } // call 0x144AA76A0
	inline bool _0x72108D977846C5D0( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x72108D977846C5D0, p0, p1 ) != 0; } // call 0x144AA7640
	inline bool IS_VEHICLE_MODEL( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x385DDBAAFFBA5AB1, p0, p1 ) != 0; } // call 0x144AA75A0
	inline bool _0xC6283BF84E39FF5B( const Guid & p0 ) { return call::Invoke<int>( 0xC6283BF84E39FF5B, p0 ) != 0; } // call 0x144AA7560
	inline bool _0x9C80E5122448EE26( const Guid & p0 ) { return call::Invoke<int>( 0x9C80E5122448EE26, p0 ) != 0; } // call 0x144AA7510
	inline bool IS_VEHICLE_ON_ALL_WHEELS( const Guid & p0 ) { return call::Invoke<int>( 0xD69AB11FF2A2EE6A, p0 ) != 0; } // call 0x144AA74A0
	inline bool _0x698DDFF64BCF35EE( const Guid & p0 ) { return call::Invoke<int>( 0x698DDFF64BCF35EE, p0 ) != 0; } // call 0x144AA7340
	inline bool _0x68495DFA15517D68( void * p0, int p1 ) { return call::Invoke<int>( 0x68495DFA15517D68, p0, p1 ) != 0; } // call 0x144AA7270
	inline bool _0x2A7DC0588CE58015( const Guid & p0 ) { return call::Invoke<int>( 0x2A7DC0588CE58015, p0 ) != 0; } // call 0x144AA7190
	inline bool _0xD6AEBF3B054E328C( void * p0, int p1 ) { return call::Invoke<int>( 0xD6AEBF3B054E328C, p0, p1 ) != 0; } // call 0x144AA70A0
	inline bool _0xE8C4A6C5DC9806C9( const Guid & p0 ) { return call::Invoke<int>( 0xE8C4A6C5DC9806C9, p0 ) != 0; } // call 0x144AA7040
	inline bool _0xA6F550B006AEC831( const Guid & p0 ) { return call::Invoke<int>( 0xA6F550B006AEC831, p0 ) != 0; } // call 0x144AA6FC0
	inline bool IS_VEHICLE_SEARCHLIGHT_ON( const Guid & p0 ) { return call::Invoke<int>( 0x75184D8663916D1F, p0 ) != 0; } // call 0x144AA6F20
	inline bool IS_VEHICLE_SEAT_FREE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x355B131B1FAD3E4E, p0, p1 ) != 0; } // call 0x145E8BB50
	inline bool IS_VEHICLE_SIREN_AUDIO_ON( const Guid & p0 ) { return call::Invoke<int>( 0xC32047AEEAF9E21B, p0 ) != 0; } // call 0x144AA6EC0
	inline bool IS_VEHICLE_SIREN_ON( const Guid & p0 ) { return call::Invoke<int>( 0x2BD8340A7E0612F6, p0 ) != 0; } // call 0x144AA6E70
	inline bool IS_VEHICLE_SPRAYABLE( const Guid & p0 ) { return call::Invoke<int>( 0x72A056E47F0055EC, p0 ) != 0; } // call 0x144AA6E30
	inline bool IS_VEHICLE_STOLEN( const Guid & p0 ) { return call::Invoke<int>( 0x14E9193CDDCCA2CF, p0 ) != 0; } // call 0x144AA6DE0
	inline bool IS_VEHICLE_STOPPED_AT_TRAFFIC_LIGHTS( const Guid & p0 ) { return call::Invoke<int>( 0xA6F8F9EADD35F464, p0 ) != 0; } // call 0x144AA6D90
	inline bool IS_VEHICLE_STOPPED( const Guid & p0 ) { return call::Invoke<int>( 0x8CECADBE873CCEE5, p0 ) != 0; } // call 0x144AA6D50
	inline bool IS_VEHICLE_STUCK_ON_ROOF( const Guid & p0 ) { return call::Invoke<int>( 0x7A7FC329F4A12926, p0 ) != 0; } // call 0x144AA6D00
	inline bool IS_VEHICLE_STUCK_TIMER_UP( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x6C6AFC3AE54568AC, p0, p1, p2 ) != 0; } // call 0x144AA6C80
	inline bool IS_VEHICLE_WEAPON_DISABLED( const Guid & p0 ) { return call::Invoke<int>( 0x8153E3B13D5ED0D2, p0 ) != 0; } // call 0x144AA6C40
	inline bool IS_VEHICLE_TYRE_BURST( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x0522993D57192214, p0, p1, p2 ) != 0; } // call 0x144AA6B90
	inline bool _0xD1B461FC37233075( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xD1B461FC37233075, p0, p1 ) != 0; } // call 0x1411CF470
	inline bool IS_VEHICLE_WINDOW_INTACT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC1FA4ED3F186EF59, p0, p1 ) != 0; } // call 0x144AA6B30
	inline bool _IS_VOLUME_LOCK_REQUEST_VALID_2( int p0 ) { return call::Invoke<int>( 0x594E7932095759AD, p0 ) != 0; } // call 0x140D5CEA0
	inline bool IS_VEHICLE_WRECKED( const Guid & p0 ) { return call::Invoke<int>( 0x3F617F44825B0699, p0 ) != 0; } // call 0x145E8BB00
	inline bool IS_WAYPOINT_PLAYBACK_GOING_ON_FOR_PED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC23A649B1FC4C0D2, p0, p1 ) != 0; } // call 0x144AA6AD0
	inline bool IS_WAYPOINT_PLAYBACK_GOING_ON_FOR_VEHICLE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x15D679730AECB6BC, p0, p1 ) != 0; } // call 0x144AA6A70
	inline bool _0x1BBEF7CF5A536B85( int p0 ) { return call::Invoke<int>( 0x1BBEF7CF5A536B85, p0 ) != 0; } // call 0x14213BB00
	inline bool IS_WEAPON_A_GUN( int p0 ) { return call::Invoke<int>( 0x114246A28FA41D68, p0 ) != 0; } // call 0x14213BAD0
	inline bool _IS_WEAPON_HEAVY( int p0 ) { return call::Invoke<int>( 0xDCA728E5A6798C28, p0 ) != 0; } // call 0x14213BA90
	inline bool _IS_WEAPON_GUN_NOT_HEAVY( int p0 ) { return call::Invoke<int>( 0x0F57373710CB6546, p0 ) != 0; } // call 0x145E8BAC0
	inline bool _IS_WEAPON_BOW( int p0 ) { return call::Invoke<int>( 0xB83C8C83636098C5, p0 ) != 0; } // call 0x144AA6A40
	inline bool _IS_WEAPON_BINOCULARS( int p0 ) { return call::Invoke<int>( 0x895EAD2037ACDCF1, p0 ) != 0; } // call 0x144AA6A10
	inline bool _IS_WEAPON_LASSO( int p0 ) { return call::Invoke<int>( 0x23E46AC6F4B2895F, p0 ) != 0; } // call 0x144AA69E0
	inline bool _IS_WEAPON_TORCH( int p0 ) { return call::Invoke<int>( 0x86E1DE5EAF482B6F, p0 ) != 0; } // call 0x144AA69B0
	inline bool _IS_WEAPON_THROWN( int p0 ) { return call::Invoke<int>( 0x0D4F891477B49152, p0 ) != 0; } // call 0x144AA6980
	inline bool _IS_WEAPON_MELEE_BLADE( int p0 ) { return call::Invoke<int>( 0xC0BFA362BBC41735, p0 ) != 0; } // call 0x144AA6950
	inline bool _IS_WEAPON_KNIFE( int p0 ) { return call::Invoke<int>( 0x936EE6A686D1C108, p0 ) != 0; } // call 0x144AA6920
	inline bool _IS_WEAPON_MELEE( int p0 ) { return call::Invoke<int>( 0xC6F47CEF4B193234, p0 ) != 0; } // call 0x14213BA80
	inline bool IS_WEAPON_MELEE_WEAPON( int p0 ) { return call::Invoke<int>( 0x2BDFBF256A6C7C23, p0 ) != 0; } // call 0x145E8BAB0
	inline bool _HAS_PED_GOT_WEAPON_COMPONENT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x0BBE7D0D80981DB3, p0, p1 ) != 0; } // call 0x144AA68C0
	inline bool _IS_WEAPON_LANTERN( int p0 ) { return call::Invoke<int>( 0x62B352DAB29E44CC, p0 ) != 0; } // call 0x144AA6890
	inline bool _IS_WEAPON_KIT( int p0 ) { return call::Invoke<int>( 0x57AB07049545284F, p0 ) != 0; } // call 0x144AA6860
	inline bool _IS_WEAPON_TORCH_LIT( int p0 ) { return call::Invoke<int>( 0xFE84299D7CB33EB1, p0 ) != 0; } // call 0x144AA6810
	inline bool _IS_WEAPON_GUN_2H( int p0 ) { return call::Invoke<int>( 0xD1DAA875D0BA4118, p0 ) != 0; } // call 0x14213BA50
	inline bool _IS_WEAPON_KIT_2( int p0 ) { return call::Invoke<int>( 0x6B750F9DB61BFB7C, p0 ) != 0; } // call 0x144AA67E0
	inline bool _IS_WEAPON_ONE_HANDED( int p0 ) { return call::Invoke<int>( 0x478505F826AA011B, p0 ) != 0; } // call 0x144AA67B0
	inline bool IS_WEAPON_PISTOL( int p0 ) { return call::Invoke<int>( 0xCE1125492239B0A1, p0 ) != 0; } // call 0x144AA67A0
	inline bool IS_WEAPON_REPEATER( int p0 ) { return call::Invoke<int>( 0x4FF564622CF523FA, p0 ) != 0; } // call 0x144AA6760
	inline bool IS_WEAPON_REVOLVER( int p0 ) { return call::Invoke<int>( 0xA57DCD443DED0E2F, p0 ) != 0; } // call 0x144AA6750
	inline bool IS_WEAPON_RIFLE( int p0 ) { return call::Invoke<int>( 0x81403BDFF57DCE84, p0 ) != 0; } // call 0x144AA6740
	inline bool _IS_WEAPON_PISTOL( int p0 ) { return call::Invoke<int>( 0xA3A19F618E10F58D, p0 ) != 0; } // call 0x144AA6730
	inline bool _CAN_PED_USE_WEAPON( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x1DCC2C16FEAFF6BF, p0, p1 ) != 0; } // call 0x144AA66C0
	inline bool IS_WEAPON_SHOTGUN( int p0 ) { return call::Invoke<int>( 0xB1316A2A38AC79E8, p0 ) != 0; } // call 0x145E8BAA0
	inline bool _IS_WEAPON_SILENT( int p0 ) { return call::Invoke<int>( 0xF5C837D4A7F62435, p0 ) != 0; } // call 0x144AA6690
	inline bool _IS_WEAPON_SNIPER( int p0 ) { return call::Invoke<int>( 0x7BFB8D1A95299AB7, p0 ) != 0; } // call 0x144AA6680
	inline bool _IS_WEAPON_REPEATER( int p0 ) { return call::Invoke<int>( 0x265C17461535BA26, p0 ) != 0; } // call 0x144AA6650
	inline bool _IS_WEAPON_RIFLE_SCOPE( int p0 ) { return call::Invoke<int>( 0xC76FC0DF746C020C, p0 ) != 0; } // call 0x14213BA20
	inline bool _IS_WEAPON_UNARMED_HASH( int p0 ) { return call::Invoke<int>( 0xDC355DE13BB7DFB8, p0 ) != 0; } // call 0x144AA6620
	inline bool _IS_WEAPON_THROWABLE( int p0 ) { return call::Invoke<int>( 0xED257DEECF183E94, p0 ) != 0; } // call 0x140FA3030
	inline bool _IS_WEAPON_TWO_HANDED( int p0 ) { return call::Invoke<int>( 0x130C62FEFAA9162D, p0 ) != 0; } // call 0x14213B9F0
	inline bool IS_WEAPON_VALID( int p0 ) { return call::Invoke<int>( 0xA30CCB4C6C838EE9, p0 ) != 0; } // call 0x141D3ED50
	inline void LOWER_CONVERTIBLE_ROOF( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2B04D92D74EB602D, p0, p1 ); } // call 0x145AD67A0
	inline void LOWER_FORKLIFT_FORKS( const Guid & p0 ) { call::InvokeVoid( 0x5B0D1BD10525D76C, p0 ); } // call 0x144AA6580
	inline void _SET_PED_CURRENT_WEAPON_VISIBLE_FLAGS( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x1ACCEB7BC3D619F5, p0, p1, p2 ); } // call 0x144AA64F0
	inline Guid _GET_PED_WEAPON_ATTACHMENT_GUID( const Guid & p0, void * p1, int p2, int p3 ) { return call::Invoke<Guid>( 0x857FC6ADF8EBF50C, p0, p1, p2, p3 ); } // call 0x144AA6440
	inline Guid MAKE_PED_DROP_WEAPON( const Guid & p0, int p1, int p2, int p3, int p4 ) { return call::Invoke<Guid>( 0x1AFD2C98310B39A2, p0, p1, p2, p3, p4 ); } // call 0x144AA61C0
	inline bool MAKE_PED_RELOAD( const Guid & p0 ) { return call::Invoke<int>( 0x008104EC861E1AEE, p0 ) != 0; } // call 0x144AA6150
	inline void MODIFY_VEHICLE_TOP_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0x8B353295CA526C73, p0, p1 ); } // call 0x144AA60F0
	inline void _0xB6BD7F776A5B4AEC( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB6BD7F776A5B4AEC, p0, p1 ); } // call 0x145F33DC0
	inline void _MODIFY_VOLUME_LOCK_LOCATION( int p0, const Guid & p1 ) { call::InvokeVoid( 0x48F1C0CF13BC3D00, p0, p1 ); } // call 0x144AA60C0
	inline int _0xD7510256C5C1AE15( int p0, void * p1 ) { return call::Invoke<int>( 0xD7510256C5C1AE15, p0, p1 ); } // call 0x1457C19A0
	inline int _0x3785B81DE362C478( int p0, void * p1 ) { return call::Invoke<int>( 0x3785B81DE362C478, p0, p1 ); } // call 0x144AA6030
	inline int _0x462AB879AFF3BBB1( int p0, void * p1 ) { return call::Invoke<int>( 0x462AB879AFF3BBB1, p0, p1 ); } // call 0x144AA5F50
	inline void _0xEA2BB98924C11E6C( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEA2BB98924C11E6C, p0, p1 ); } // call 0x144AA5F00
	inline void _0xECA8AB6AC51AEF1F( const Guid & p0 ) { call::InvokeVoid( 0xECA8AB6AC51AEF1F, p0 ); } // call 0x144AA5EF0
	inline void _0xF695BB46F6B5FD33( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF695BB46F6B5FD33, p0, p1 ); } // call 0x144AA5E90
	inline void _0xCCCFF4730001EA4B( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xCCCFF4730001EA4B, p0, p1, p2 ); } // call 0x144AA5DA0
	inline void _0x6DE2136BE44ECB8C( int p0 ) { call::InvokeVoid( 0x6DE2136BE44ECB8C, p0 ); } // call 0x144AA5C70
	inline void _0x975A19DEEE7F7124( const Guid & p0, float p1 ) { call::InvokeVoid( 0x975A19DEEE7F7124, p0, p1 ); } // call 0x144AA5C10
	inline void _0xDC7C7DA891F2910A( const Guid & p0, float p1 ) { call::InvokeVoid( 0xDC7C7DA891F2910A, p0, p1 ); } // call 0x144AA5BB0
	inline void _0x20040CD6E8318D64( const Guid & p0, float p1 ) { call::InvokeVoid( 0x20040CD6E8318D64, p0, p1 ); } // call 0x144AA5B50
	inline void _0x077EC09603F21411( int p0, bool p1 ) { call::InvokeVoid( 0x077EC09603F21411, p0, p1 ); } // call 0x144AA5B40
	inline void _0xA647587907CCC565( const Guid & p0, float p1 ) { call::InvokeVoid( 0xA647587907CCC565, p0, p1 ); } // call 0x144AA5AD0
	inline void _0x3D3EFDBC5EF45AE0( const Guid & p0, float p1 ) { call::InvokeVoid( 0x3D3EFDBC5EF45AE0, p0, p1 ); } // call 0x144AA5A70
	inline void SET_PED_DROPS_INVENTORY_WEAPON( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFF803F19DF75E777, p0, p1 ); } // call 0x144AA5990
	inline void _0x132937CB80C520A3( int p0, void * p1, void * p2 ) { call::InvokeVoid( 0x132937CB80C520A3, p0, p1, p2 ); } // call 0x14213B970
	inline void _0x73018455AC002583( const Guid & p0, int p1 ) { call::InvokeVoid( 0x73018455AC002583, p0, p1 ); } // call 0x144AA5940
	inline void _0x78E49D9AE5D899D9( const Guid & p0, int p1 ) { call::InvokeVoid( 0x78E49D9AE5D899D9, p0, p1 ); } // call 0x144AA5880
	inline void _0x813BB26FB97959B2( int p0 ) { call::InvokeVoid( 0x813BB26FB97959B2, p0 ); } // call 0x144AA5870
	inline void _0x06F21BD7CCDA4770( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x06F21BD7CCDA4770, p0, p1 ); } // call 0x14213B910
	inline void _0x211100CAE409CC8F( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x211100CAE409CC8F, p0, p1 ); } // call 0x144AA5820
	inline void _0x23A7A4429A41EACE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x23A7A4429A41EACE, p0, p1 ); } // call 0x144AA5820
	inline void _0x3D56226E656A4724( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x3D56226E656A4724, p0, p1 ); } // call 0x144AA57A0
	inline void _0xED60C59FF0F96510( const Guid & p0, int p1 ) { call::InvokeVoid( 0xED60C59FF0F96510, p0, p1 ); } // call 0x144AA5710
	inline void _0xFDDB022B453E91AD() { call::InvokeVoid( 0xFDDB022B453E91AD ); } // call 0x144AA5700
	inline void _0xF79B7B595908D70B( float p0, float p1 ) { call::InvokeVoid( 0xF79B7B595908D70B, p0, p1 ); } // call 0x144AA56F0
	inline void RAISE_CONVERTIBLE_ROOF( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7B979FB614C5499E, p0, p1 ); } // call 0x144AA5680
	inline void _0x0E0890576740DC77( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0E0890576740DC77, p0, p1 ); } // call 0x144AA5590
	inline void _0xDC95BE71AF6F1D75( int p0, int p1 ) { call::InvokeVoid( 0xDC95BE71AF6F1D75, p0, p1 ); } // call 0x144AA5580
	inline void _0xB485741871C710D6( int p0, int p1 ) { call::InvokeVoid( 0xB485741871C710D6, p0, p1 ); } // call 0x145A901F0
	inline bool _REFILL_AMMO_IN_CURRENT_PED_WEAPON( const Guid & p0 ) { return call::Invoke<int>( 0x543FAA0BF5D54848, p0 ) != 0; } // call 0x144AA5560
	inline void _0xC602C2023F669712( int p0, bool p1 ) { call::InvokeVoid( 0xC602C2023F669712, p0, p1 ); } // call 0x141338700
	inline void _0x399E0CA5841E1407( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x399E0CA5841E1407, p0, p1 ); } // call 0x145E8BA40
	inline void _0x1AD3930C68CFA872( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x1AD3930C68CFA872, p0, p1, p2 ); } // call 0x145E8B9E0
	inline void _0xC75AFFF3EE78692B( int p0 ) { call::InvokeVoid( 0xC75AFFF3EE78692B, p0 ); } // call 0x144AA5550
	inline void _0x18E5C2204FFA7A1F( int p0 ) { call::InvokeVoid( 0x18E5C2204FFA7A1F, p0 ); } // call 0x144AA5540
	inline bool _0xFF3177629E5EACA0( int p0, int p1 ) { return call::Invoke<int>( 0xFF3177629E5EACA0, p0, p1 ) != 0; } // call 0x14159FDA0
	inline void _RELEASE_LOCK_VOLUME( int p0, int p1 ) { call::InvokeVoid( 0x1BB6E1EE02013391, p0, p1 ); } // call 0x14186A0C0
	inline bool _0xBAC7810A17F0FD26( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xBAC7810A17F0FD26, p0, p1 ) != 0; } // call 0x144AA5530
	inline void _REMOVE_ALL_PED_AMMO( const Guid & p0 ) { call::InvokeVoid( 0x14344DEBE47C3F21, p0 ); } // call 0x144AA54E0
	inline void _0x2E5EA8FE0EB8929E( int p0, bool p1 ) { call::InvokeVoid( 0x2E5EA8FE0EB8929E, p0, p1 ); } // call 0x144AA5470
	inline void _0xBB479BFA6AEB504A( int p0 ) { call::InvokeVoid( 0xBB479BFA6AEB504A, p0 ); } // call 0x144AA5430
	inline void _0x5A75DDC1186C4668( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5A75DDC1186C4668, p0, p1 ); } // call 0x144AA53C0
	inline void _0x0DFE70EE03F21411( int p0 ) { call::InvokeVoid( 0x0DFE70EE03F21411, p0 ); } // call 0x144AA53B0
	inline void _REMOVE_VEHICLE_RECIPE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBAF45734DD937C4E, p0, p1 ); } // call 0x144AA5360
	inline void REMOVE_PICK_UP_ROPE_FOR_CARGOBOB( const Guid & p0 ) { call::InvokeVoid( 0xB556764C21EF8306, p0 ); } // call 0x144AA52F0
	inline void _0xA8BD90BA1AD47A73( const Guid & p0 ) { call::InvokeVoid( 0xA8BD90BA1AD47A73, p0 ); } // call 0x144AA5280
	inline void _0x8FED2AE3D1F94C3E( int p0 ) { call::InvokeVoid( 0x8FED2AE3D1F94C3E, p0 ); } // call 0x144AA5270
	inline void _0xF5297C699B69D355( const Guid & p0 ) { call::InvokeVoid( 0xF5297C699B69D355, p0 ); } // call 0x144AA5220
	inline void REMOVE_VEHICLE_ASSET( void * p0 ) { call::InvokeVoid( 0xA4C70A527775B198, p0 ); } // call 0x144AA51B0
	inline void REMOVE_VEHICLE_COMBAT_AVOIDANCE_AREA( int p0 ) { call::InvokeVoid( 0xBCFFB9AACDAD9EAE, p0 ); } // call 0x144AA51A0
	inline bool _0x4AF6ED37F0E84EF1( int p0 ) { return call::Invoke<int>( 0x4AF6ED37F0E84EF1, p0 ) != 0; } // call 0x144AA5190
	inline void REMOVE_VEHICLE_STUCK_CHECK( const Guid & p0 ) { call::InvokeVoid( 0x52D51748927C61DD, p0 ); } // call 0x144AA5140
	inline void REMOVE_VEHICLE_UPSIDEDOWN_CHECK( const Guid & p0 ) { call::InvokeVoid( 0x90DCE48DDC4A0657, p0 ); } // call 0x144AA50F0
	inline void REMOVE_VEHICLE_WINDOW( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEA0D220E8BA0EA5D, p0, p1 ); } // call 0x144AA5090
	inline void _0xAFF59058E3078CB7( int p0 ) { call::InvokeVoid( 0xAFF59058E3078CB7, p0 ); } // call 0x144AA5070
	inline void REMOVE_WAYPOINT_RECORDING( int p0 ) { call::InvokeVoid( 0x5E3DA23700E474B5, p0 ); } // call 0x144AA5040
	inline int _REMOVE_WEAPON_FROM_PED_BY_GUID( const Guid & p0, void * p1, int p2 ) { return call::Invoke<int>( 0x6E7EEB7AAE3C48EA, p0, p1, p2 ); } // call 0x144AA4F90
	inline bool _0x097C22FBD51D88D4( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x097C22FBD51D88D4, p0, p1 ) != 0; } // call 0x144AA4F10
	inline bool _0x6F96CA1470CDD36D( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x6F96CA1470CDD36D, p0, p1 ) != 0; } // call 0x144AA4E60
	inline void _0x0FD5071A3B9FCF98( const Guid & p0 ) { call::InvokeVoid( 0x0FD5071A3B9FCF98, p0 ); } // call 0x144AA4E00
	inline void _0xBC9EDC58F7E8F587( const Guid & p0 ) { call::InvokeVoid( 0xBC9EDC58F7E8F587, p0 ); } // call 0x144AA4D90
	inline void _0x4A65139BDC9381C0( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x4A65139BDC9381C0, p0, p1, p2 ); } // call 0x144AA4D30
	inline void REQUEST_VEHICLE_ASSET( void * p0, int p1 ) { call::InvokeVoid( 0xB9F054C57E5EA7EE, p0, p1 ); } // call 0x144AA4CC0
	inline void REQUEST_VEHICLE_HIGH_DETAIL_MODEL( const Guid & p0 ) { call::InvokeVoid( 0x742DDCA87B47E108, p0 ); } // call 0x144AA4C80
	inline int _0xABC5EDE96572F653( void * p0 ) { return call::Invoke<int>( 0xABC5EDE96572F653, p0 ); } // call 0x141907F60
	inline void REQUEST_WAYPOINT_RECORDING( int p0 ) { call::InvokeVoid( 0x4D84A86D611049D1, p0 ); } // call 0x144AA4C50
	inline void _0x64F3F1110638A77E( const Guid & p0 ) { call::InvokeVoid( 0x64F3F1110638A77E, p0 ); } // call 0x144AA4B50
	inline void _0x0E67C0FE03F21411() { call::InvokeVoid( 0x0E67C0FE03F21411 ); } // call 0x144AA4B40
	inline bool _0xE099B0504524EC04( int p0 ) { return call::Invoke<int>( 0xE099B0504524EC04, p0 ) != 0; } // call 0x144AA4B00
	inline void _0x627BE048D91DF1C7( const Guid & p0 ) { call::InvokeVoid( 0x627BE048D91DF1C7, p0 ); } // call 0x144AA4AB0
	inline void RESET_VEHICLE_STUCK_TIMER( const Guid & p0, int p1 ) { call::InvokeVoid( 0x70827749DCD674B9, p0, p1 ); } // call 0x144AA4A50
	inline void RESET_VEHICLE_WHEELS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2D591A002FDD2F1D, p0, p1 ); } // call 0x144AA4A00
	inline void _0x0FFFB09603F21411() { call::InvokeVoid( 0x0FFFB09603F21411 ); } // call 0x144AA49E0
	inline bool _0x14E5F2782BB15189( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x14E5F2782BB15189, p0, p1, p2 ) != 0; } // call 0x144AA4990
	inline void ROLL_DOWN_WINDOW( const Guid & p0, int p1 ) { call::InvokeVoid( 0x295C2A6C00FD3840, p0, p1 ); } // call 0x145AAC740
	inline void ROLL_DOWN_WINDOWS( const Guid & p0 ) { call::InvokeVoid( 0x96BAA334B9DDFC73, p0 ); } // call 0x14576A680
	inline void ROLL_UP_WINDOW( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDA11EA31D6B94BA3, p0, p1 ); } // call 0x144AA4950
	inline void * _0xDA34BB10F77B476C( void * p0, void * p1, int p2 ) { return call::Invoke<void *>( 0xDA34BB10F77B476C, p0, p1, p2 ); } // call 0x144AA47C0
	inline void _0x13BA7A0C119878CD( const Guid & p0, const Guid & p1, float p2, float p3 ) { call::InvokeVoid( 0x13BA7A0C119878CD, p0, p1, p2, p3 ); } // call 0x144AA46F0
	inline void _0x266536A8D986F4B2( void * p0 ) { call::InvokeVoid( 0x266536A8D986F4B2, p0 ); } // call 0x145B675C0
	inline void _0xE92A63AAFC1B8176( void * p0, bool p1 ) { call::InvokeVoid( 0xE92A63AAFC1B8176, p0, p1 ); } // call 0x145C491B0
	inline void _0x2B88CDD863B13AF6( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2B88CDD863B13AF6, p0, p1 ); } // call 0x144AA4680
	inline void _0x15A8D414E7A35DC4( const Guid & p0, float p1 ) { call::InvokeVoid( 0x15A8D414E7A35DC4, p0, p1 ); } // call 0x144AA4610
	inline void SET_ALL_VEHICLE_GENERATORS_ACTIVE_IN_AREA( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x62AF3F33444ECB04, p0, p1, p2 ); } // call 0x144AA45B0
	inline void _0x72BB4D8B509D51E6( int p0, bool p1, void * p2, bool p3 ) { call::InvokeVoid( 0x72BB4D8B509D51E6, p0, p1, p2, p3 ); } // call 0x144AA4570
	inline void _SET_ALL_VEHICLE_GENERATORS_DISABLED_FOR_VOLUME( int p0, bool p1, bool p2 ) { call::InvokeVoid( 0x0F2D2B4ABDB00346, p0, p1, p2 ); } // call 0x144AA4530
	inline void SET_ALL_VEHICLE_GENERATORS_ACTIVE() { call::InvokeVoid( 0x775FD3DBC2A69191 ); } // call 0x144AA4520
	inline void SET_ALLOW_ANY_WEAPON_DROP( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9827464987FCF387, p0, p1 ); } // call 0x144AA44C0
	inline void SET_ALLOW_VEHICLE_EXPLODES_ON_CONTACT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x12821C6072CDCF5F, p0, p1 ); } // call 0x144AA4470
	inline void _0x230E8BDB5C8E9588( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x230E8BDB5C8E9588, p0, p1, p2 ); } // call 0x144AA4200
	inline void _0xAA47986C76046EAA( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAA47986C76046EAA, p0, p1 ); } // call 0x144AA4190
	inline void _0x9329D1192BF3BB2D( const Guid & p0, int p1 ) { call::InvokeVoid( 0x9329D1192BF3BB2D, p0, p1 ); } // call 0x141755CC0
	inline void SET_AMBIENT_VEHICLE_RANGE_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0xFA3FF61B2CBDA50C, p0 ); } // call 0x144AA4180
	inline void _0x1EEE791FC7DFAD5E( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x1EEE791FC7DFAD5E, p0, p1, p2 ); } // call 0x144AA3E00
	inline void _SET_AMMO_TYPE_FOR_PED_WEAPON( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xADC7CC1D3363BC6C, p0, p1, p2 ); } // call 0x144AA3CB0
	inline void _0xF226BDE7A9A50C8F( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF226BDE7A9A50C8F, p0, p1 ); } // call 0x14597D260
	inline void _0x80EDDF9E68B3948F( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x80EDDF9E68B3948F, p0, p1 ); } // call 0x144AA3C20
	inline void _0x54C380911DBA2857( const Guid & p0, int p1 ) { call::InvokeVoid( 0x54C380911DBA2857, p0, p1 ); } // call 0x145E8B980
	inline void _0xBA00E44BE991C666( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBA00E44BE991C666, p0, p1 ); } // call 0x144AA3BB0
	inline void _0xBDCF7852670F10D8( const Guid & p0, float p1 ) { call::InvokeVoid( 0xBDCF7852670F10D8, p0, p1 ); } // call 0x144AA3B30
	inline void _0x4BC5A54C77EE34E7( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4BC5A54C77EE34E7, p0, p1 ); } // call 0x144AA3AC0
	inline void SET_BIKE_ON_STAND( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0x796B354617DD1CEB, p0, p1, p2 ); } // call 0x144AA3A30
	inline void _0xC5C952003FAF24C7( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xC5C952003FAF24C7, p0, p1 ); } // call 0x144AA39F0
	inline void SET_BOAT_ANCHOR( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFA46D9A65154FBB0, p0, p1 ); } // call 0x145E8B8E0
	inline void SET_BOAT_DISABLE_AVOIDANCE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xC680D1B468E61AB3, p0, p1 ); } // call 0x144AA3980
	inline void SET_BOAT_IGNORE_LAND_PROBES( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5CFCF7E3AD0088ED, p0, p1 ); } // call 0x144AA38F0
	inline void SET_BOAT_LOW_LOD_ANCHOR_DISTANCE( const Guid & p0, float p1 ) { call::InvokeVoid( 0xAAF295601CD9EACD, p0, p1 ); } // call 0x144AA3890
	inline void SET_BOAT_REMAINS_ANCHORED_WHILE_PLAYER_IS_DRIVER( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xFA65C858D7988E0C, p0, p1, p2 ); } // call 0x144AA37E0
	inline void SET_BOAT_SINKS_WHEN_WRECKED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5FEE15E29D592CE8, p0, p1 ); } // call 0x144AA3760
	inline void SET_CALMED_WAVE_HEIGHT_SCALER( float p0 ) { call::InvokeVoid( 0x72311B09CC69CACF, p0 ); } // call 0x144AA3740
	inline void SET_CAN_ADJUST_GROUND_CLEARANCE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x12BF570B582320B2, p0, p1 ); } // call 0x144AA36F0
	inline void _0xCFFBC2925714DF35( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xCFFBC2925714DF35, p0, p1 ); } // call 0x144AA3650
	inline void SET_CAN_RESPRAY_VEHICLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x83EC5DAEB55542D8, p0, p1 ); } // call 0x144AA35F0
	inline void _0xD1CDEF5332C972AB( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0xD1CDEF5332C972AB, p0, p1, p2 ); } // call 0x144AA3480
	inline void _SET_CARGO_COMPARTMENT_OPEN( const Guid & p0, bool p1, bool p2, int p3 ) { call::InvokeVoid( 0x962F0852091C2C77, p0, p1, p2, p3 ); } // call 0x144AA3270
	inline void SET_CONVERTIBLE_ROOF( const Guid & p0 ) { call::InvokeVoid( 0x46E0930180CA6E6F, p0 ); } // call 0x144A9D780
	inline void _0x558F3B7015323155( int p0, int p1 ) { call::InvokeVoid( 0x558F3B7015323155, p0, p1 ); } // call 0x144AA3260
	inline bool SET_CURRENT_PED_VEHICLE_WEAPON( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x3D3C62558A3AA67C, p0, p1 ) != 0; } // call 0x144AA3250
	inline void SET_CURRENT_PED_WEAPON_BY_GUID( const Guid & p0, void * p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xC2A86DC7ED046A01, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144AA3160
	inline void SET_CURRENT_PED_WEAPON( const Guid & p0, int p1, int p2, int p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xAB6883F352096D4D, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144AA2E50
	inline void _0x1B9C1D158B720C17( const Guid & p0, float p1, float p2, float p3 ) { call::InvokeVoid( 0x1B9C1D158B720C17, p0, p1, p2, p3 ); } // call 0x144AA2DC0
	inline bool _0x2EC787B5B6839B3A( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2EC787B5B6839B3A, p0, p1 ) != 0; } // call 0x144AA2D60
	inline bool _0xDE70272384A816A7( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xDE70272384A816A7, p0, p1 ) != 0; } // call 0x144AA2CF0
	inline bool _0xBEDBDBFD91A69E2E( int p0, bool p1 ) { return call::Invoke<int>( 0xBEDBDBFD91A69E2E, p0, p1 ) != 0; } // call 0x144AA2C60
	inline void _0xE92DAF88603C3425( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE92DAF88603C3425, p0, p1 ); } // call 0x144AA2C00
	inline void _0xBAFAA7F73ED6833B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBAFAA7F73ED6833B, p0, p1 ); } // call 0x144AA2B70
	inline void SET_DISABLE_RANDOM_TRAINS_THIS_FRAME() { call::InvokeVoid( 0x178990082BD779FC ); } // inline
	inline void SET_DISABLE_SUPERDUMMY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2646BDFDE8E92878, p0, p1 ); } // call 0x144AA2B10
	inline void SET_DONT_ALLOW_PLAYER_TO_ENTER_VEHICLE_IF_LOCKED_FOR_PLAYER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x36FC48F69C23E0DD, p0, p1 ); } // call 0x144AA2AC0
	inline void _0x4B9F42360C260690( bool p0 ) { call::InvokeVoid( 0x4B9F42360C260690, p0 ); } // call 0x144AA2990
	inline void SET_DOOR_ALLOWED_TO_BE_BROKEN_OFF( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xBDD07FB3F7E04629, p0, p1, p2 ); } // call 0x144AA2920
	inline void _0x93B934401587D3FF( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x93B934401587D3FF, p0, p1, p2 ); } // call 0x144AA28B0
	inline void _0x6B7AB5B6B0A7B729( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x6B7AB5B6B0A7B729, p0, p1, p2 ); } // call 0x144AA2870
	inline void _0x545A532061BB3115( const Guid & p0, float p1 ) { call::InvokeVoid( 0x545A532061BB3115, p0, p1 ); } // call 0x144AA27C0
	inline void _0xE692876F0EBD24C2( const Guid & p0, float p1 ) { call::InvokeVoid( 0xE692876F0EBD24C2, p0, p1 ); } // call 0x144AA2760
	inline void _0x2476D3254738006C( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2476D3254738006C, p0, p1 ); } // call 0x144AA2720
	inline void _0x23E82748BCEE97B8( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x23E82748BCEE97B8, p0, p1, p2, p3 ); } // call 0x144AA26A0
	inline void _0xFA465116B7A4FA10( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFA465116B7A4FA10, p0, p1 ); } // call 0x144AA2640
	inline void SET_ENABLE_VEHICLE_SLIPSTREAMING( bool p0 ) { call::InvokeVoid( 0x20D901CF8C0E1B09, p0 ); } // call 0x144AA2630
	inline bool _SET_FISHING_BAIT( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x9C1989D664F3805F, p0, p1, p2 ) != 0; } // call 0x144AA25C0
	inline bool _0x8CFC4B146284F076( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x8CFC4B146284F076, p0, p1 ) != 0; } // call 0x144AA2560
	inline void _0x778A1EDA835E6355( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x778A1EDA835E6355, p0, p1 ); } // call 0x144AA24F0
	inline void _0x73406ED11F4030B6( const Guid & p0, float p1 ) { call::InvokeVoid( 0x73406ED11F4030B6, p0, p1 ); } // call 0x144AA2480
	inline void _0x0F456975F69039B3( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x0F456975F69039B3, p0, p1, p2 ); } // call 0x144AA22D0
	inline void _0xEE1A7C2D94AC0B47( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xEE1A7C2D94AC0B47, p0, p1 ); } // call 0x144AA21E0
	inline void _0xF293FF178DF6CD4B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF293FF178DF6CD4B, p0, p1 ); } // call 0x144AA2170
	inline void _0xE01AA75E6EB59490( const Guid & p0, float p1 ) { call::InvokeVoid( 0xE01AA75E6EB59490, p0, p1 ); } // call 0x144AA2100
	inline void SET_FORCE_HD_VEHICLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xEDCA3A43F7A24C2B, p0, p1 ); } // call 0x144AA20A0
	inline void SET_FORCE_VEHICLE_ENGINE_DAMAGE_BY_BULLET( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE1E235938071D4EC, p0, p1 ); } // call 0x144AA2050
	inline void _0x2190BED3ECEB9AE7( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0x2190BED3ECEB9AE7, p0, p1, p2 ); } // call 0x144AA1FF0
	inline void _0x6A27F4C73C40C1A5( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x6A27F4C73C40C1A5, p0, p1 ); } // call 0x144AA1F90
	inline void _0x1782B2A3176DB5F1( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x1782B2A3176DB5F1, p0, p1 ); } // call 0x144AA1F10
	inline void SET_FORKLIFT_FORK_HEIGHT( const Guid & p0, float p1 ) { call::InvokeVoid( 0xA44FA5AF6C1D21B8, p0, p1 ); } // call 0x144AA1E20
	inline void _0xB45E11C68DBF9030( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB45E11C68DBF9030, p0, p1 ); } // call 0x144AA1DC0
	inline void _0x2C292C22B1BE19CE( int p0 ) { call::InvokeVoid( 0x2C292C22B1BE19CE, p0 ); } // call 0x144AA1DB0
	inline void _0xCFC712C3B62452DB( bool p0 ) { call::InvokeVoid( 0xCFC712C3B62452DB, p0 ); } // call 0x144AA1DA0
	inline void _0x0E6AB09603F21411( float p0 ) { call::InvokeVoid( 0x0E6AB09603F21411, p0 ); } // call 0x144AA1D90
	inline void _0x4F5D183C846CFE99( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x4F5D183C846CFE99, p0, p1, p2, p3 ); } // call 0x145E8B870
	inline void _0x214452E3787C9FCD( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x214452E3787C9FCD, p0, p1 ); } // call 0x144AA1D00
	inline void SET_HELI_BLADES_FULL_SPEED( const Guid & p0 ) { call::InvokeVoid( 0xEF04CB3267A60B06, p0 ); } // call 0x145A529F0
	inline void SET_HELI_BLADES_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0xA8495F4E84092CC4, p0, p1 ); } // call 0x144AA1CE0
	inline void _0xC29302BCC12E9057( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xC29302BCC12E9057, p0, p1 ); } // call 0x144AA1B90
	inline void _0xFED1D54B28B0B6C3( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFED1D54B28B0B6C3, p0, p1 ); } // call 0x145E8B810
	inline void _0x4234BF4A3F9303AB( int p0, int p1 ) { call::InvokeVoid( 0x4234BF4A3F9303AB, p0, p1 ); } // call 0x144AA1B40
	inline void _0x5860304CCB943C5F( void * p0 ) { call::InvokeVoid( 0x5860304CCB943C5F, p0 ); } // call 0x145B6F980
	inline void _0x82C5FC3BCF4C3D2F( int p0, bool p1 ) { call::InvokeVoid( 0x82C5FC3BCF4C3D2F, p0, p1 ); } // call 0x1415A47D0
	inline void _0x9EBFC4FFDE6EFF9F( int p0 ) { call::InvokeVoid( 0x9EBFC4FFDE6EFF9F, p0 ); } // call 0x1418A2D30
	inline void _0x76FFD428E41FDC9E( int p0, bool p1 ) { call::InvokeVoid( 0x76FFD428E41FDC9E, p0, p1 ); } // call 0x144AA1B00
	inline void _0xB720A727ED600671( int p0, int p1 ) { call::InvokeVoid( 0xB720A727ED600671, p0, p1 ); } // call 0x144AA1AD0
	inline void _0xDC187D6CAD049810( int p0, int p1 ) { call::InvokeVoid( 0xDC187D6CAD049810, p0, p1 ); } // call 0x14173CD90
	inline void _SET_ENTITY_MATERIAL_TINT_RGB( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0xF572D40E6E37C972, p0, p1, p2, p3 ); } // call 0x144AA19C0
	inline void _0x5575CDEB38C8B5A0( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5575CDEB38C8B5A0, p0, p1 ); } // call 0x144AA1930
	inline void _0x9C072E35609D58C4( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9C072E35609D58C4, p0, p1 ); } // call 0x144AA18A0
	inline void _0xC4988093EB9C438F( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC4988093EB9C438F, p0, p1 ); } // call 0x144AA1870
	inline void _0xA8021EF79500BB16( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA8021EF79500BB16, p0, p1 ); } // call 0x144AA17E0
	inline void _0xE80895E54AD301C5( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE80895E54AD301C5, p0, p1 ); } // call 0x144AA1750
	inline void _0x40522ACF0F6C96B9( bool p0 ) { call::InvokeVoid( 0x40522ACF0F6C96B9, p0 ); } // call 0x144AA1740
	inline void _0x5FC35E2C773B430B( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x5FC35E2C773B430B, p0, p1 ); } // call 0x144AA16B0
	inline void _0x322DBCF7D628E999( const Guid & p0, int p1, bool p2, int p3, int p4 ) { call::InvokeVoid( 0x322DBCF7D628E999, p0, p1, p2, p3, p4 ); } // call 0x144AA1640
	inline void _0xE4DD7ADCA161102B( const Guid & p0, int p1, bool p2, int p3, int p4 ) { call::InvokeVoid( 0xE4DD7ADCA161102B, p0, p1, p2, p3, p4 ); } // call 0x144AA1500
	inline void _0x2FD5AD18F566B6A4( int p0, void * p1, int p2 ) { call::InvokeVoid( 0x2FD5AD18F566B6A4, p0, p1, p2 ); } // call 0x144AA14D0
	inline void _0x664FF060F67AC7ED( int p0, void * p1, int p2 ) { call::InvokeVoid( 0x664FF060F67AC7ED, p0, p1, p2 ); } // call 0x144AA14A0
	inline bool _0x8534B36C6846E0EF( int p0, int p1 ) { return call::Invoke<int>( 0x8534B36C6846E0EF, p0, p1 ) != 0; } // call 0x144AA1460
	inline void _0x13F607AA1635F0E1( const Guid & p0, float p1 ) { call::InvokeVoid( 0x13F607AA1635F0E1, p0, p1 ); } // call 0x144AA1400
	inline void _SET_PLANE_MIN_HEIGHT_ABOVE_TERRAIN( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1B34698A7F7E8794, p0, p1 ); } // call 0x144AA13A0
	inline void _0x6B5AE56CDDA2D72A( const Guid & p0, float p1 ) { call::InvokeVoid( 0x6B5AE56CDDA2D72A, p0, p1 ); } // call 0x144AA1320
	inline void SET_MISSION_TRAIN_AS_NO_LONGER_NEEDED( void * p0 ) { call::InvokeVoid( 0xB64B641744189B7C, p0 ); } // call 0x144AA1290
	inline void SET_MISSION_TRAIN_COORDS( const Guid & p0, const Vec3 & p1, float p2 ) { call::InvokeVoid( 0xADCBB200795B4854, p0, p1, p2 ); } // call 0x144AA10A0
	inline void _SET_VEHICLE_MUD_LEVEL( const Guid & p0, float p1 ) { call::InvokeVoid( 0x9B34CD75B2EA1B68, p0, p1 ); } // call 0x144AA1020
	inline bool _0x9399B76927E69743( const Guid & p0, bool p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0x9399B76927E69743, p0, p1, p2, p3 ) != 0; } // call 0x144AA0F70
	inline void SET_NEXT_DESIRED_MOVE_STATE( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF8608BD96BB7A1E7, p0, p1 ); } // call 0x144AA0F10
	inline void _0x7A846B2858D4E40C( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7A846B2858D4E40C, p0, p1 ); } // call 0x144AA0EA0
	inline void _0xE0650B81A99AC517( float p0 ) { call::InvokeVoid( 0xE0650B81A99AC517, p0 ); } // call 0x144AA0E90
	inline void SET_PARKED_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0xC729E2B501205689, p0 ); } // call 0x144AA0E80
	inline void SET_PED_AMMO_BY_TYPE( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0xEE189281A02E1E0F, p0, p1, p2, p3 ); } // call 0x145BEBE90
	inline void SET_PED_CHANCE_OF_FIRING_BLANKS( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0x6DD4FCE4589628AC, p0, p1, p2 ); } // call 0x144AA0E20
	inline void SET_PED_CURRENT_WEAPON_VISIBLE( const Guid & p0, bool p1, bool p2, bool p3 ) { call::InvokeVoid( 0x0212658FF8DA5B33, p0, p1, p2, p3 ); } // call 0x144AA0AC0
	inline void _CLEAR_PED_WEAPON_DAMAGE_MODIFIER( const Guid & p0 ) { call::InvokeVoid( 0x2D1DB6A23A7663B3, p0 ); } // call 0x144AA0A90
	inline void _SET_PED_WEAPON_DAMAGE_MODIFIER_FLAG( const Guid & p0, int p1 ) { call::InvokeVoid( 0x74A4D9418BADF123, p0, p1 ); } // call 0x144AA0A60
	inline void _SET_PED_AMMO_TYPE_FOR_WEAPON_INVENTORY( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x293DE5FCF74F740B, p0, p1, p2 ); } // call 0x144AA08E0
	inline void _SET_PED_AMMO_TYPE_FOR_CURRENT_WEAPON( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB97496400434A90C, p0, p1 ); } // call 0x144AA0880
	inline void SET_PED_INFINITE_AMMO_CLIP( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x494358BE0455E1F9, p0, p1 ); } // call 0x144AA0800
	inline void _SET_PED_WEAPON_ATTACH_POINT_VISIBILITY( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xA3F368F3981DE533, p0, p1, p2 ); } // call 0x144AA0760
	inline void SET_PED_DROPS_WEAPONS_WHEN_DEAD( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xE2E62E57B89518D3, p0, p1, p2 ); } // call 0x144AA0710
	inline void _0x27AF2B2CB362AC7B( const Guid & p0, float p1 ) { call::InvokeVoid( 0x27AF2B2CB362AC7B, p0, p1 ); } // call 0x145929C50
	inline void SET_PICKUP_ROPE_LENGTH_FOR_CARGOBOB( const Guid & p0, float p1, float p2, bool p3 ) { call::InvokeVoid( 0xB4CE654F54B6E26B, p0, p1, p2, p3 ); } // call 0x144AA0670
	inline void _0x6491AA8BD4A69DB8( const Guid & p0, float p1, float p2, bool p3, int p4 ) { call::InvokeVoid( 0x6491AA8BD4A69DB8, p0, p1, p2, p3, p4 ); } // call 0x144AA05F0
	inline void _0x7BD652D27F35005D( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0x7BD652D27F35005D, p0, p1, p2 ); } // call 0x144AA0550
	inline void SET_RANDOM_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0x6F1E15F3E06E2BBB, p0 ); } // call 0x144AA0520
	inline void _0x92D2F165D48A28BA( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x92D2F165D48A28BA, p0, p1 ); } // call 0x144AA0470
	inline bool _0xADDC96400AE6FA7A( int p0, int p1 ) { return call::Invoke<int>( 0xADDC96400AE6FA7A, p0, p1 ) != 0; } // call 0x144AA0430
	inline bool _0xFC851E041F21E0DA( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6 ) { return call::Invoke<int>( 0xFC851E041F21E0DA, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x144AA03C0
	inline void _0xB4856771BA4C94BC( int p0, bool p1 ) { call::InvokeVoid( 0xB4856771BA4C94BC, p0, p1 ); } // call 0x144AA0390
	inline void _0xEEDDB7D504899937( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xEEDDB7D504899937, p0, p1, p2 ); } // call 0x144AA0260
	inline void _0x22975C2F98FC759A( int p0, void * p1 ) { call::InvokeVoid( 0x22975C2F98FC759A, p0, p1 ); } // call 0x144AA0250
	inline void _0x587DBD5A922CB14D( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x587DBD5A922CB14D, p0, p1 ); } // call 0x144AA0160
	inline void _0xD5DF19643D726C73( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xD5DF19643D726C73, p0, p1 ); } // call 0x144AA00D0
	inline void _0x9E756C70052AED9B( const Guid & p0, bool p1, float p2 ) { call::InvokeVoid( 0x9E756C70052AED9B, p0, p1, p2 ); } // call 0x144AA0020
	inline void _0x96FB48A4A6113751( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x96FB48A4A6113751, p0, p1 ); } // call 0x144A9FFC0
	inline void _0xFFE64C367C8FF442( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFFE64C367C8FF442, p0, p1 ); } // call 0x144A9FD50
	inline void _0xE56DFA02B0C7B1A4( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xE56DFA02B0C7B1A4, p0, p1, p2 ); } // call 0x144A9FCF0
	inline void _0x9FD6C1648663E139( bool p0 ) { call::InvokeVoid( 0x9FD6C1648663E139, p0 ); } // call 0x144A9FCE0
	inline void _0x05FF605F3F8037EC( int p0 ) { call::InvokeVoid( 0x05FF605F3F8037EC, p0 ); } // call 0x144A9FCD0
	inline void SET_TAXI_LIGHTS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x79C3A6DD968D5E7B, p0, p1 ); } // call 0x144A9FC50
	inline void SET_TRAILER_LEGS_RAISED( const Guid & p0 ) { call::InvokeVoid( 0x2CA2B25AA4F2F072, p0 ); } // call 0x144A9FC10
	inline void SET_TRAIN_CRUISE_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0x169486C3FEFDE14D, p0, p1 ); } // call 0x144A9FB80
	inline void _SET_TRAIN_DESTRUCTION_ENABLED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x866F7F5FF81D1DE1, p0, p1 ); } // call 0x144A9FB30
	inline void SET_TRAIN_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0x0833504420459440, p0, p1 ); } // call 0x144A9FAB0
	inline void _0x1440C81C22EFF31E( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1440C81C22EFF31E, p0, p1 ); } // call 0x144A9FA40
	inline void SET_TRAIN_STOPS_FOR_STATIONS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x55E0FF6EBE7D3FC8, p0, p1 ); } // call 0x144A9F9D0
	inline void SET_TRANSFORM_RATE_FOR_ANIMATION( const Guid & p0, float p1 ) { call::InvokeVoid( 0x99464807E038E5FF, p0, p1 ); } // call 0x144A9F940
	inline void _0x26C8AB6462ED073B( const Guid & p0, int p1 ) { call::InvokeVoid( 0x26C8AB6462ED073B, p0, p1 ); } // call 0x144A9F860
	inline void _0x7467DC6EF5A16C74( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7467DC6EF5A16C74, p0, p1 ); } // call 0x145AAB2C0
	inline void _0xA6EC0A6FABFA920B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA6EC0A6FABFA920B, p0, p1 ); } // call 0x144A9F800
	inline void _0xF93F240A8AF21800( int p0, int p1 ) { call::InvokeVoid( 0xF93F240A8AF21800, p0, p1 ); } // call 0x144A9F7D0
	inline void SET_VEHICLE_AI_CAN_USE_EXCLUSIVE_SEATS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0598EEF1F76C2504, p0, p1 ); } // call 0x144A9F780
	inline void SET_VEHICLE_ACT_AS_IF_HAS_SIREN_ON( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x313396396BBC68B5, p0, p1 ); } // call 0x144A9F730
	inline void SET_VEHICLE_ACT_AS_IF_HIGH_SPEED_FOR_FRAG_SMASHING( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x17DF6BE4854EEE0A, p0, p1 ); } // call 0x144A9F6D0
	inline void SET_VEHICLE_ACTIVE_DURING_PLAYBACK( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xCEE10C4718B0D4AD, p0, p1 ); } // call 0x144A9F680
	inline void SET_VEHICLE_ACTIVE_FOR_PED_NAVIGATION( const Guid & p0, int p1 ) { call::InvokeVoid( 0x10F7701F2CDFDC59, p0, p1 ); } // call 0x144A9F630
	inline void SET_VEHICLE_ALARM( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xAF1B44ADE11A2AB3, p0, p1 ); } // call 0x1417471E0
	inline void SET_VEHICLE_ALLOW_HOMING_MISSLE_LOCKON_SYNCED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x330984446DA4D737, p0, p1 ); } // call 0x145BB29F0
	inline void SET_VEHICLE_ALLOW_HOMING_MISSLE_LOCKON( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x957CF746EDBF17A6, p0, p1 ); } // call 0x144A9F510
	inline void _0xBD1954EDD1219FC6( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBD1954EDD1219FC6, p0, p1 ); } // call 0x144A9F3F0
	inline void _0x94B68849B4AE98AD( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x94B68849B4AE98AD, p0, p1 ); } // call 0x144A9F2A0
	inline void _0xC8BFEBB65D78B4E6( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xC8BFEBB65D78B4E6, p0, p1, p2 ); } // call 0x144A9F1F0
	inline void _0xE385B1084ABE6B63( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xE385B1084ABE6B63, p0, p1, p2 ); } // call 0x144A9F140
	inline void _0xE6589CA2122D5D42( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE6589CA2122D5D42, p0, p1 ); } // call 0x144A9F0B0
	inline void _0x44910DF88ADCA835( const Guid & p0, int p1, float p2, float p3 ) { call::InvokeVoid( 0x44910DF88ADCA835, p0, p1, p2, p3 ); } // call 0x144A9EFC0
	inline void _0x2EC822AA99C53D68( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x2EC822AA99C53D68, p0, p1, p2 ); } // call 0x144A9EF20
	inline void SET_VEHICLE_AUTOMATICALLY_ATTACHES( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xE326BD21AFECAB6A, p0, p1, p2 ); } // call 0x144A9EE70
	inline void SET_VEHICLE_BODY_HEALTH( const Guid & p0, float p1 ) { call::InvokeVoid( 0x0D73985FAA33551B, p0, p1 ); } // call 0x144A9EE20
	inline void SET_VEHICLE_BRAKE_LIGHTS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x50DA6AD7E0691AF6, p0, p1 ); } // call 0x145A17BC0
	inline void _0xA1F1DEE0AEDBD5CF( const Guid & p0, float p1 ) { call::InvokeVoid( 0xA1F1DEE0AEDBD5CF, p0, p1 ); } // call 0x144A9EDB0
	inline void SET_VEHICLE_BURNOUT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7DC679BC88D6D0F1, p0, p1 ); } // call 0x144A9ED50
	inline void _SET_VEHICLE_CAN_BE_COMMANDEERED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x59D3075D3CDA5945, p0, p1 ); } // call 0x144A9ED00
	inline void SET_VEHICLE_CAN_BE_TARGETTED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4BB523E9FADAB45F, p0, p1 ); } // call 0x144A9EC00
	inline void SET_VEHICLE_CAN_BE_USED_BY_FLEEING_PEDS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1BB2A2C634077DA9, p0, p1 ); } // call 0x144A9EBA0
	inline void SET_VEHICLE_CAN_BREAK( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4B9B99EE3A1262A6, p0, p1 ); } // call 0x144A9EAF0
	inline void SET_VEHICLE_CAN_DEFORM_WHEELS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x62DC67671EB57C32, p0, p1 ); } // call 0x144A9EA90
	inline void _SET_VEHICLE_CAN_ENGINE_MISSFIRE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBC58A442E1F84703, p0, p1 ); } // call 0x144A9E9F0
	inline void SET_VEHICLE_CAN_LEAK_OIL( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x00D76C63BC94B752, p0, p1 ); } // call 0x144A9E970
	inline void SET_VEHICLE_CAN_LEAK_PETROL( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0FF237CD046BCD0F, p0, p1 ); } // call 0x144A9E8F0
	inline void _0x1AE2DB228675D0A9( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1AE2DB228675D0A9, p0, p1 ); } // call 0x144A9E8A0
	inline void _0x644FAD83099BCA80( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x644FAD83099BCA80, p0, p1 ); } // call 0x144A9E810
	inline void _SET_VEHICLE_CAN_START_ENGINE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x04EAE2A0D72C38BF, p0, p1 ); } // call 0x144A9E7C0
	inline void _0x50A8695BA4DD157D( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x50A8695BA4DD157D, p0, p1 ); } // call 0x144A9E6B0
	inline void SET_VEHICLE_CHEAT_POWER_INCREASE( const Guid & p0, float p1 ) { call::InvokeVoid( 0xAD41E5E73182066B, p0, p1 ); } // call 0x144A9E620
	inline void _0x7B82813A5F4CB43F( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7B82813A5F4CB43F, p0, p1 ); } // call 0x144A9E5C0
	inline void _0x09BC1070B32D8BD9( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x09BC1070B32D8BD9, p0, p1 ); } // call 0x144A9E550
	inline void _0xF1A556FF345A1F7A( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF1A556FF345A1F7A, p0, p1 ); } // call 0x144A9E4E0
	inline void _0x10BB3CFC3250A9D5( const Guid & p0, bool p1, bool p2, bool p3, int p4 ) { call::InvokeVoid( 0x10BB3CFC3250A9D5, p0, p1, p2, p3, p4 ); } // call 0x144A9E430
	inline void _0xDD0FC4180A6C4582( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xDD0FC4180A6C4582, p0, p1 ); } // call 0x144A9E3D0
	inline void _0x900563B76B45FEF7( const Guid & p0, float p1 ) { call::InvokeVoid( 0x900563B76B45FEF7, p0, p1 ); } // call 0x145E8B790
	inline void _0x5500241FDEFFE663( float p0 ) { call::InvokeVoid( 0x5500241FDEFFE663, p0 ); } // call 0x144A9E3A0
	inline void _0x48E24B3273B0167D( float p0 ) { call::InvokeVoid( 0x48E24B3273B0167D, p0 ); } // call 0x144A9E390
	inline void SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0x03D84ECC9F9C8B14, p0 ); } // call 0x144A9E360
	inline void _0x0EF09C0BCE05C4AD( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0EF09C0BCE05C4AD, p0, p1 ); } // call 0x144A9E300
	inline void _0xD1C9210493224FBF( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD1C9210493224FBF, p0, p1 ); } // call 0x144A9E230
	inline void SET_VEHICLE_DIRT_LEVEL( const Guid & p0, float p1 ) { call::InvokeVoid( 0x116EA2F58A73CB9F, p0, p1 ); } // call 0x145E8B700
	inline void SET_VEHICLE_DISABLE_HEIGHT_MAP_AVOIDANCE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4BBD850EEB898E4A, p0, p1 ); } // call 0x144A9E1B0
	inline void SET_VEHICLE_DISABLE_TOWING( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x3D4DCE627CB666A2, p0, p1 ); } // call 0x144A9E130
	inline void SET_VEHICLE_DOOR_BROKEN( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x5E39287F699930DF, p0, p1, p2 ); } // call 0x144A9E090
	inline void SET_VEHICLE_DOOR_CONTROL( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x457EB1302A80EF14, p0, p1, p2, p3 ); } // call 0x144A9DF90
	inline void _0xF130C437FD58B580( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF130C437FD58B580, p0, p1, p2 ); } // call 0x144A9DEE0
	inline void _0x148D253A58F70D6A( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x148D253A58F70D6A, p0, p1, p2 ); } // call 0x144A9DE30
	inline void SET_VEHICLE_DOOR_LATCHED( const Guid & p0, int p1, bool p2, bool p3, int p4 ) { call::InvokeVoid( 0x14CED5C3F9075DFD, p0, p1, p2, p3, p4 ); } // call 0x144A9DD60
	inline void _0x039B66B0C22181AA( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x039B66B0C22181AA, p0, p1, p2 ); } // call 0x144A9DC10
	inline void SET_VEHICLE_DOOR_OPEN( const Guid & p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0x5B98DBEDAAF31C6D, p0, p1, p2, p3 ); } // call 0x144A9DAD0
	inline void SET_VEHICLE_DOOR_SHUT( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xE02F15F695C3DB46, p0, p1, p2 ); } // call 0x144A9D9C0
	inline void SET_VEHICLE_DOORS_LOCKED_FOR_ALL_PLAYERS() { call::InvokeVoid( 0x56B70723DC7E6882 ); } // inline
	inline void _0x88EA2F09E464074E( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x88EA2F09E464074E, p0, p1, p2 ); } // call 0x145B355A0
	inline void SET_VEHICLE_DOORS_LOCKED_FOR_PLAYER() { call::InvokeVoid( 0x047290F0CA65715E ); } // inline
	inline void SET_VEHICLE_DOORS_LOCKED( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF8A2AA2669087595, p0, p1 ); } // call 0x140FC4FD0
	inline void SET_VEHICLE_DOORS_SHUT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA4EE0DA55B00329B, p0, p1 ); } // call 0x141ABA3B0
	inline void SET_VEHICLE_ENGINE_CAN_DEGRADE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x58E3D977B71B3EC8, p0, p1 ); } // call 0x144A9D950
	inline void SET_VEHICLE_ENGINE_HEALTH( const Guid & p0, float p1 ) { call::InvokeVoid( 0x74B9AB107423A466, p0, p1 ); } // call 0x144A9D900
	inline void SET_VEHICLE_ENGINE_ON( const Guid & p0, bool p1, bool p2, bool p3 ) { call::InvokeVoid( 0x3465D18749B305EB, p0, p1, p2, p3 ); } // call 0x141B8A8E0
	inline void SET_VEHICLE_EXCLUSIVE_DRIVER( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xC46B9C49394640ED, p0, p1, p2 ); } // call 0x144A9D860
	inline void SET_VEHICLE_EXPLODES_ON_HIGH_EXPLOSION_DAMAGE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x989E1E5C5BFD6C63, p0, p1 ); } // call 0x144A9D810
	inline void SET_VEHICLE_EXTENDED_REMOVAL_RANGE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDC8C912209CD9763, p0, p1 ); } // call 0x144A9D7C0
	inline void _0xE58DF7C6A242574A( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE58DF7C6A242574A, p0, p1 ); } // call 0x144A9D720
	inline void SET_VEHICLE_FRICTION_OVERRIDE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x080B82B65DBB2DCF, p0, p1 ); } // call 0x144A9D6C0
	inline void SET_VEHICLE_FULLBEAM( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9408EC238C9C66B2, p0, p1 ); } // call 0x144A9D610
	inline void SET_VEHICLE_GRAVITY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x588ADBCC60B33179, p0, p1 ); } // call 0x144A9D5B0
	inline void SET_VEHICLE_HANDBRAKE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x3B1668EF6E41AE51, p0, p1 ); } // call 0x145E8B6B0
	inline void SET_VEHICLE_HAS_BEEN_OWNED_BY_PLAYER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x12C6863A44A5C057, p0, p1 ); } // call 0x14213B6F0
	inline void SET_VEHICLE_HAS_MUTED_SIRENS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA8F21F3C1960BF50, p0, p1 ); } // call 0x14213B6B0
	inline void SET_VEH_HAS_NORMAL_RADIO( const Guid & p0 ) { call::InvokeVoid( 0xF407B85AD006F6F0, p0 ); } // call 0x144A9D4E0
	inline void SET_VEHICLE_HAS_UNBREAKABLE_LIGHTS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFD75FA0D36FC7AA1, p0, p1 ); } // call 0x144A9D490
	inline void _0x88638E3B8C6873BA( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x88638E3B8C6873BA, p0, p1 ); } // call 0x14591B980
	inline void _0x815106AA134B48C1( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x815106AA134B48C1, p0, p1 ); } // call 0x144A9D440
	inline void _0x251E01C350C5B397( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x251E01C350C5B397, p0, p1 ); } // call 0x144A9D3E0
	inline void SET_VEHICLE_INDICATOR_LIGHTS( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x1561A233A564614A, p0, p1, p2 ); } // call 0x144A9D340
	inline void SET_VEHICLE_INDIVIDUAL_DOORS_LOCKED( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x6A33BF09560E28AE, p0, p1, p2 ); } // call 0x145E8B5C0
	inline void SET_VEHICLE_INFLUENCES_WANTED_LEVEL( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x02AFE25D3E7BD0BF, p0, p1 ); } // call 0x14213B5B0
	inline void SET_VEHICLE_INTERIORLIGHT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0A0EB658A09199B2, p0, p1 ); } // call 0x144A9D290
	inline void SET_VEHICLE_IS_CONSIDERED_BY_PLAYER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x93A7DA1AAB7FF2C7, p0, p1 ); } // call 0x144A9D230
	inline void SET_VEHICLE_IS_RACING( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x8B9E8081D61EC556, p0, p1 ); } // call 0x144A9D1A0
	inline void SET_VEHICLE_IS_STOLEN( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x200DA36593CD037E, p0, p1 ); } // call 0x144A9CFF0
	inline void SET_VEHICLE_KEEP_ENGINE_ON_WHEN_ABANDONED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x17C5DC7CEAB64580, p0, p1 ); } // call 0x144A9CF60
	inline void SET_VEHICLE_LIGHT_MULTIPLIER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xD5CB7CBD91099B78, p0, p1 ); } // call 0x144A9CEF0
	inline void SET_VEHICLE_LIGHTS( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6AD351829D60F5F1, p0, p1 ); } // call 0x1458E01F0
	inline void SET_VEHICLE_LIMIT_SPEED_WHEN_PLAYER_INACTIVE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x79114035708A6BE3, p0, p1 ); } // call 0x144A9CE80
	inline void SET_VEHICLE_LOD_MULTIPLIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0x615133F0A0A1D4E4, p0, p1 ); } // call 0x144A9CE30
	inline void SET_VEHICLE_MAX_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD264EE6C33562751, p0, p1 ); } // call 0x144A9CDC0
	inline void _0xAD1695F626AD9EE8( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xAD1695F626AD9EE8, p0, p1, p2 ); } // call 0x144A9CD60
	inline void SET_VEHICLE_MOD_KIT( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3A33F4F946FA55EE, p0, p1 ); } // call 0x144A9CCF0
	inline void SET_VEHICLE_MODEL_IS_SUPPRESSED( void * p0, bool p1 ) { call::InvokeVoid( 0x7991D342A806DA20, p0, p1 ); } // call 0x144A9CCA0
	inline void _0xE0EF4FFB6A7C23C7( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE0EF4FFB6A7C23C7, p0, p1 ); } // call 0x145E8B530
	inline void SET_VEHICLE_NEEDS_TO_BE_HOTWIRED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xEF7185CF3B34C7C6, p0, p1 ); } // call 0x145E8B4A0
	inline void SET_VEHICLE_NO_EXPLOSION_DAMAGE_FROM_DRIVER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB7820AED37E20D40, p0, p1 ); } // call 0x144A9CC40
	inline void SET_VEHICLE_NOT_STEALABLE_AMBIENTLY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xA654094DF6368F51, p0, p1 ); } // call 0x144A9CB40
	inline bool SET_VEHICLE_ON_GROUND_PROPERLY( const Guid & p0, bool p1, int p2, bool p3 ) { return call::Invoke<int>( 0xFE1F80AD8D9CCCDA, p0, p1, p2, p3 ) != 0; } // call 0x140F26720
	inline void SET_VEHICLE_OUT_OF_CONTROL( const Guid & p0, bool p1, bool p2, const Guid & p3 ) { call::InvokeVoid( 0x6F3C6EA75E7D4D13, p0, p1, p2, p3 ); } // call 0x144A9CA90
	inline void _0x25E1A7CCE49C0CF5( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x25E1A7CCE49C0CF5, p0, p1 ); } // call 0x145E8B450
	inline void SET_VEHICLE_PETROL_TANK_HEALTH( const Guid & p0, float p1 ) { call::InvokeVoid( 0x1C4136B3954D6E71, p0, p1 ); } // call 0x144A9CA40
	inline void _0x5B8FBCE89C08F648( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x5B8FBCE89C08F648, p0, p1 ); } // call 0x144A9C9D0
	inline void _0x112FE25D2FF11EC7( const Guid & p0, float p1 ) { call::InvokeVoid( 0x112FE25D2FF11EC7, p0, p1 ); } // call 0x144A9C970
	inline void SET_VEHICLE_PROVIDES_COVER( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x70E8DE0B9AD8EDB8, p0, p1, p2 ); } // call 0x145E8B3B0
	inline void _0xD377B03B40FA2AC5( bool p0 ) { call::InvokeVoid( 0xD377B03B40FA2AC5, p0 ); } // call 0x144A9C8F0
	inline void SET_VEHICLE_REDUCE_GRIP( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x119635536CC86D8E, p0, p1 ); } // call 0x144A9C890
	inline void _0x045FA25F3C663376( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x045FA25F3C663376, p0, p1 ); } // call 0x145E8B360
	inline void _SET_VEHICLE_ROAD_LINK_FORCED( const Guid & p0, const Guid & p1, const Guid & p2 ) { call::InvokeVoid( 0x29FD7AC33D19D987, p0, p1, p2 ); } // call 0x144A9C810
	inline void _0x67096786675FFCB9( const Guid & p0, float p1 ) { call::InvokeVoid( 0x67096786675FFCB9, p0, p1 ); } // call 0x144A9C7B0
	inline void SET_VEHICLE_SEARCHLIGHT( const Guid & p0, bool p1, bool p2, bool p3 ) { call::InvokeVoid( 0x656F4E4D7BF52DB0, p0, p1, p2, p3 ); } // call 0x144A9C690
	inline void _0xFA91C563F03ADBB8( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFA91C563F03ADBB8, p0, p1 ); } // call 0x1418B4C30
	inline void SET_VEHICLE_SHOOT_AT_TARGET( const Guid & p0, const Guid & p1, const Guid & p2, int p3, int p4 ) { call::InvokeVoid( 0x99A4C19248641873, p0, p1, p2, p3, p4 ); } // call 0x144A9C5A0
	inline void _0xBF8DB1700AE93DC1( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBF8DB1700AE93DC1, p0, p1 ); } // call 0x144A9C510
	inline void _0x93B1AD06A957D264( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x93B1AD06A957D264, p0, p1 ); } // call 0x144A9C480
	inline void _0x8604DA1A956F997C( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x8604DA1A956F997C, p0, p1 ); } // call 0x144A9C3F0
	inline void SET_VEHICLE_SIREN( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1B9107B9A2DDFF65, p0, p1 ); } // call 0x145A26520
	inline void _0x3DF58423E9949391( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x3DF58423E9949391, p0, p1 ); } // call 0x144A9C360
	inline void _0x422CD0CBFB0FA862( const Guid & p0 ) { call::InvokeVoid( 0x422CD0CBFB0FA862, p0 ); } // call 0x144A9C310
	inline void SET_VEHICLE_STAYS_FROZEN_WHEN_CLEANED_UP( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1F7F88DEDC5C5479, p0, p1 ); } // call 0x144A9C2B0
	inline void SET_VEHICLE_STEER_BIAS( const Guid & p0, float p1 ) { call::InvokeVoid( 0x1611B03C7B2551EE, p0, p1 ); } // call 0x144A9C210
	inline void SET_VEHICLE_STOP_INSTANTLY_WHEN_PLAYER_INACTIVE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB7AF8A9837B1EC7B, p0, p1 ); } // call 0x144A9C1B0
	inline void SET_VEHICLE_STRONG( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x36077FC254CEAAEA, p0, p1 ); } // call 0x141B2C450
	inline void _0xBF127666B81CD656( const Guid & p0, int p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0xBF127666B81CD656, p0, p1, p2, p3, p4 ); } // call 0x144A9C140
	inline void SET_VEHICLE_TOW_TRUCK_ARM_POSITION( const Guid & p0, float p1 ) { call::InvokeVoid( 0x175210AED6D16017, p0, p1 ); } // call 0x144A9C0E0
	inline void _0x965BAB901B3D392E( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x965BAB901B3D392E, p0, p1 ); } // call 0x144A9C040
	inline void _0xB355AA74DF65D1B5( const Guid & p0 ) { call::InvokeVoid( 0xB355AA74DF65D1B5, p0 ); } // call 0x143C29630
	inline void SET_VEHICLE_TURRET_SPEED_THIS_FRAME( const Guid & p0, float p1 ) { call::InvokeVoid( 0x9D56A17DE82BD0C7, p0, p1 ); } // call 0x144A9BF60
	inline void _0x066BB7701A1F08A3( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x066BB7701A1F08A3, p0, p1, p2 ); } // call 0x144A9BEF0
	inline void SET_VEHICLE_TYRE_BURST( const Guid & p0, int p1, bool p2, float p3 ) { call::InvokeVoid( 0x7EBEF0D1E7E88C8D, p0, p1, p2, p3 ); } // call 0x144A9BDF0
	inline void SET_VEHICLE_TYRE_FIXED( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE96DF8FD94B93678, p0, p1 ); } // call 0x144A9BD80
	inline void SET_VEHICLE_UNDRIVEABLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x8EC5D56B9177B454, p0, p1 ); } // call 0x1458F61C0
	inline void _0xA7EA74E43F9AD851( const Guid & p0, int p1, int p2, const Guid & p3, int p4, int p5, int p6 ) { call::InvokeVoid( 0xA7EA74E43F9AD851, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144A9B810
	inline void _SET_VEHICLE_WET_LEVEL( const Guid & p0, float p1 ) { call::InvokeVoid( 0x9042E078A5544F60, p0, p1 ); } // call 0x144A9B7B0
	inline void SET_VEHICLE_WHEELS_CAN_BREAK_OFF_WHEN_BLOW_UP( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x8654434E3B9D386C, p0, p1 ); } // call 0x144A9B710
	inline void SET_VEHICLE_WILL_FORCE_OTHER_VEHICLES_TO_STOP( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x45EDAF98C943DDED, p0, p1 ); } // call 0x144A9B5E0
	inline void _0xF912E34CC5C474BD( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF912E34CC5C474BD, p0, p1 ); } // call 0x144A9B580
	inline void _0x653CCE72EB25BF95( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x653CCE72EB25BF95, p0, p1 ); } // call 0x144A9B520
	inline bool SET_VOLUME_COORDS( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x9EA3CC21ABE47A89, p0, p1 ) != 0; } // call 0x145E8B310
	inline void _0xD9EA41BA8BC5573A( int p0, int p1 ) { call::InvokeVoid( 0xD9EA41BA8BC5573A, p0, p1 ); } // call 0x141333CB0
	inline void _0xAA1583712AD20CFC( int p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xAA1583712AD20CFC, p0, p1, p2 ); } // call 0x144A9B4C0
	inline bool SET_VOLUME_ROTATION( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xE4A90FBE5F830E4D, p0, p1 ) != 0; } // call 0x144A9B2C0
	inline bool SET_VOLUME_SCALE( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x3BF81DC25B916742, p0, p1 ) != 0; } // call 0x14213B560
	inline void _0x0FFFC09603F21411( void * p0 ) { call::InvokeVoid( 0x0FFFC09603F21411, p0 ); } // call 0x144A9B290
	inline void _0x0FFFD09603F21411( const Guid & p0 ) { call::InvokeVoid( 0x0FFFD09603F21411, p0 ); } // call 0x144A9B250
	inline bool _0xF6BA60FB7DFB224A( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xF6BA60FB7DFB224A, p0, p1 ) != 0; } // call 0x144A9B1D0
	inline void _0xF1D3C794F879B039( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF1D3C794F879B039, p0, p1 ); } // call 0x144A9B1B0
	inline void SET_WHEELIE_ENABLED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x8FB505306D7A104C, p0, p1 ); } // call 0x144A9B150
	inline void _0x05ACF97CB2FF90DC( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x05ACF97CB2FF90DC, p0, p1 ); } // call 0x144A9B010
	inline void SKIP_TIME_IN_PLAYBACK_RECORDED_VEHICLE( const Guid & p0, float p1 ) { call::InvokeVoid( 0xAB0EAE71BC5183FC, p0, p1 ); } // call 0x144A9AF90
	inline void _0x77C9FD563BA89632( const Guid & p0 ) { call::InvokeVoid( 0x77C9FD563BA89632, p0 ); } // call 0x144A9AEA0
	inline bool _0x9AC287AEF48E7994( int p0 ) { return call::Invoke<int>( 0x9AC287AEF48E7994, p0 ) != 0; } // call 0x14213B530
	inline void _0x6333D8C15BF7E81A() { call::InvokeVoid( 0x6333D8C15BF7E81A ); } // call 0x144A9AC30
	inline void SMASH_VEHICLE_WINDOW( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6E20D1C36CF323AE, p0, p1 ); } // call 0x144A9ABB0
	inline void _0xBD344EA606A608E5( const Guid & p0, const Guid & p1, float p2, float p3, float p4, float p5, float p6, float p7, float p8, float p9, float p10, int p11, int p12, int p13 ) { call::InvokeVoid( 0xBD344EA606A608E5, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13 ); } // call 0x144A9AA20
	inline void _SET_PED_INFINITE_AMMO( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x0C193C41D7E53FD3, p0, p1, p2 ); } // call 0x144A9A9C0
	inline void START_VEHICLE_ALARM( const Guid & p0 ) { call::InvokeVoid( 0x8CE5AE8F25EDCFF7, p0 ); } // call 0x144A9A930
	inline void STOP_BRINGING_VEHICLE_TO_HALT( const Guid & p0 ) { call::InvokeVoid( 0x0225E7D183F9CCF4, p0 ); } // call 0x144A9A8B0
	inline void STOP_PLAYBACK_RECORDED_VEHICLE( const Guid & p0 ) { call::InvokeVoid( 0x528B413D75A2E3E8, p0 ); } // call 0x144A9A850
	inline void _0x16CFD25ABCDDB94E( const Guid & p0 ) { call::InvokeVoid( 0x16CFD25ABCDDB94E, p0 ); } // call 0x144A9A800
	inline void SUPPRESS_NEONS_ON_VEHICLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2D3301DFFC5A2B99, p0, p1 ); } // call 0x144A9A7B0
	inline void _0xF11E7CCD193A47CC( const Guid & p0 ) { call::InvokeVoid( 0xF11E7CCD193A47CC, p0 ); } // call 0x144A9A770
	inline int _0x22F74E670A7452D6( const Guid & p0 ) { return call::Invoke<int>( 0x22F74E670A7452D6, p0 ); } // call 0x144A9A720
	inline bool _0xD7975CEE62DF45D9( const Guid & p0 ) { return call::Invoke<int>( 0xD7975CEE62DF45D9, p0 ) != 0; } // call 0x144A9A6D0
	inline void TASK_FOLLOW_WAYPOINT_RECORDING_ADVANCED( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6 ) { call::InvokeVoid( 0x3E6435ADF303EC14, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144A9A220
	inline void _0x34E64E76400AF82E( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7 ) { call::InvokeVoid( 0x34E64E76400AF82E, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144A9A1E0
	inline void _0x1DDE51CFFBE2E856( const Guid & p0, int p1, int p2, int p3, int p4, int p5, float p6, int p7, float p8, int p9, int p10, float p11, int p12, const Guid & p13, void * p14, int p15, float p16, int p17, float p18, float p19, int p20 ) { call::InvokeVoid( 0x1DDE51CFFBE2E856, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17, p18, p19, p20 ); } // call 0x144A9A090
	inline void TASK_VEHICLE_FOLLOW_WAYPOINT_RECORDING( const Guid & p0, const Guid & p1, int p2, int p3, int p4, int p5, int p6, float p7, int p8, float p9, int p10, int p11, float p12, int p13, const Guid & p14, void * p15, int p16, float p17, int p18, float p19, float p20 ) { call::InvokeVoid( 0x24E30812CEDC0559, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11, p12, p13, p14, p15, p16, p17, p18, p19, p20 ); } // call 0x144A99F10
	inline void _0x1F53806E0A62C08E( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1F53806E0A62C08E, p0, p1 ); } // call 0x144A99CC0
	inline int TEST_VERTICAL_PROBE_AGAINST_ALL_WATER( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0xE1CEBD1DD4CBAE05, p0, p1, p2 ); } // call 0x144A99AA0
	inline void _0xD323463F4E179BC7( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xD323463F4E179BC7, p0, p1 ); } // call 0x144A998D0
	inline bool _0xC678A20EF67E4205( int p0 ) { return call::Invoke<int>( 0xC678A20EF67E4205, p0 ) != 0; } // call 0x142E10EF0
	inline bool _0xCF75935A65004674( int p0, void * p1 ) { return call::Invoke<int>( 0xCF75935A65004674, p0, p1 ) != 0; } // call 0x142E10F90
	inline bool _0x8C17104C8C667C32( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x8C17104C8C667C32, p0, p1, p2 ) != 0; } // call 0x142E111F0
	inline bool _0xEC73002D7CE1E4F7( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xEC73002D7CE1E4F7, p0, p1, p2 ) != 0; } // call 0x142E11050
	inline bool _0x8C3B1C2AAB1A95DF( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x8C3B1C2AAB1A95DF, p0, p1, p2 ) != 0; } // call 0x142E11120
	inline void _0xB48B18AC6B115480( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xB48B18AC6B115480, p0, p1 ); } // call 0x144A99870
	inline void _SET_TRAIN_LEAVE_STATION( const Guid & p0 ) { call::InvokeVoid( 0x88B978908781BCB8, p0 ); } // call 0x144A997F0
	inline void TRACK_VEHICLE_VISIBILITY( const Guid & p0 ) { call::InvokeVoid( 0x868063AAEC38E430, p0 ); } // call 0x144A997A0
	inline void _0xB9B374CC2F030170( const Guid & p0, const Guid & p1, float p2, bool p3 ) { call::InvokeVoid( 0xB9B374CC2F030170, p0, p1, p2, p3 ); } // call 0x144A99720
	inline void _0x45CA593B91381B6F( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x45CA593B91381B6F, p0, p1, p2 ); } // call 0x144A99690
	inline void _0xDC8C88C37BC1E494( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xDC8C88C37BC1E494, p0, p1 ); } // call 0x144A99610
	inline void _TRIGGER_TRAIN_WHISTLE( const Guid & p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0x9CA33D4D301EDD13, p0, p1, p2, p3 ); } // call 0x144A99580
	inline bool _0xCC7409CF0061A380( void * p0 ) { return call::Invoke<int>( 0xCC7409CF0061A380, p0 ) != 0; } // call 0x144A99470
	inline int _0x03029916C19AE4B1( const Guid & p0, void * p1, void * p2, int p3, int p4 ) { return call::Invoke<int>( 0x03029916C19AE4B1, p0, p1, p2, p3, p4 ); } // call 0x141B9B970
	inline bool _0x14DE7FE35905C6C5( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x14DE7FE35905C6C5, p0, p1 ) != 0; } // call 0x145B49A80
	inline bool _0x264BF4E193553E32( const Guid & p0, int p1, bool p2, void * p3 ) { return call::Invoke<int>( 0x264BF4E193553E32, p0, p1, p2, p3 ) != 0; } // call 0x141A5FDD0
	inline bool _0xF26BBB12D65832CF( int p0, void * p1 ) { return call::Invoke<int>( 0xF26BBB12D65832CF, p0, p1 ) != 0; } // call 0x144A993C0
	inline bool _0x2F6D5909FD4B7B21( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x2F6D5909FD4B7B21, p0, p1 ) != 0; } // call 0x1457B88E0
	inline bool _0x21B255C247FD2A6A( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x21B255C247FD2A6A, p0, p1 ) != 0; } // call 0x14213B410
	inline bool _0xEAD93914F4F2AE6F( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xEAD93914F4F2AE6F, p0, p1 ) != 0; } // call 0x144A99350
	inline bool _0x50C39669FE3B360B( int p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x50C39669FE3B360B, p0, p1, p2 ) != 0; } // call 0x144A99310
	inline bool _0xBDC5878F83A3A124( const Guid & p0, int p1, void * p2, void * p3, void * p4 ) { return call::Invoke<int>( 0xBDC5878F83A3A124, p0, p1, p2, p3, p4 ) != 0; } // call 0x144A99170
	inline bool _0x0D46664DF32F38CB( const Guid & p0, void * p1, void * p2, void * p3 ) { return call::Invoke<int>( 0x0D46664DF32F38CB, p0, p1, p2, p3 ) != 0; } // call 0x144A99060
	inline bool _0xF99B968CFED35C94( int p0, int p1 ) { return call::Invoke<int>( 0xF99B968CFED35C94, p0, p1 ) != 0; } // call 0x144A98F80
	inline void _0x658EC017F69F28BD( const Guid & p0 ) { call::InvokeVoid( 0x658EC017F69F28BD, p0 ); } // call 0x144A98F30
	inline void _0x3662484A019EC053( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3662484A019EC053, p0, p1 ); } // call 0x144A98EE0
	inline void _0xD24BF2C8F2E87588( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD24BF2C8F2E87588, p0, p1 ); } // call 0x144A98E70
	inline void _0x13271B19192BEE83( const Guid & p0, float p1 ) { call::InvokeVoid( 0x13271B19192BEE83, p0, p1 ); } // call 0x144A98D90
	inline bool _0x2D38D84FA78DE555( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x2D38D84FA78DE555, p0, p1, p2 ) != 0; } // call 0x144A98D00
	inline void UPDATE_TASK_SWEEP_AIM_POSITION( const Guid & p0, const Vec3 & p1 ) { call::InvokeVoid( 0x2018D503E01EC7B9, p0, p1 ); } // call 0x145B3B7C0
	inline void USE_WAYPOINT_RECORDING_AS_ASSISTED_MOVEMENT_ROUTE( int p0, bool p1, float p2, float p3, int p4, int p5, bool p6 ) { call::InvokeVoid( 0x94EF6A4AA5CAC471, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144A98BF0
	inline bool _0x4ED3FB8C7EAA94AF( const Guid & p0 ) { return call::Invoke<int>( 0x4ED3FB8C7EAA94AF, p0 ) != 0; } // call 0x145E8B2C0
	inline bool _0xD972C27B2C02FCC7( const Guid & p0 ) { return call::Invoke<int>( 0xD972C27B2C02FCC7, p0 ) != 0; } // call 0x144A98BB0
	inline bool GET_VEHICLE_IS_DUMMY( void * p0 ) { return call::Invoke<int>( 0x34EC359184E16AE4, p0 ) != 0; } // call 0x144A98B80
	inline bool VEHICLE_WAYPOINT_PLAYBACK_GET_IS_PAUSED( const Guid & p0 ) { return call::Invoke<int>( 0xE74F4F76B292CF54, p0 ) != 0; } // call 0x144A98B50
	inline void _0x20A01C981840D3DE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x20A01C981840D3DE, p0, p1 ); } // call 0x144A98AD0
	inline void VEHICLE_WAYPOINT_PLAYBACK_OVERRIDE_SPEED( const Guid & p0, float p1 ) { call::InvokeVoid( 0x1F5BCE28EDE0FA6C, p0, p1 ); } // call 0x144A98A10
	inline void VEHICLE_WAYPOINT_PLAYBACK_PAUSE( const Guid & p0 ) { call::InvokeVoid( 0x8C99943A75B1953C, p0 ); } // call 0x144A989D0
	inline void VEHICLE_WAYPOINT_PLAYBACK_RESUME( const Guid & p0 ) { call::InvokeVoid( 0x87C62B6D23FB0355, p0 ); } // call 0x144A98990
	inline void _0xEF7C1021FB479A54( const Guid & p0 ) { call::InvokeVoid( 0xEF7C1021FB479A54, p0 ); } // call 0x144A98950
	inline void VEHICLE_WAYPOINT_PLAYBACK_USE_DEFAULT_SPEED( const Guid & p0 ) { call::InvokeVoid( 0x2D7B769CA314DA58, p0 ); } // call 0x144A98910
	inline void _0xB453528FA42C4386( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xB453528FA42C4386, p0, p1, p2 ); } // call 0x144A988A0
	inline void _0xBCAEA8542F700DA7( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBCAEA8542F700DA7, p0, p1 ); } // call 0x144A987D0
	inline int _0x0550D1281090D5CA() { return call::Invoke<int>( 0x0550D1281090D5CA ); } // inline, always 0
	inline bool WAYPOINT_PLAYBACK_GET_IS_AIMING( const Guid & p0 ) { return call::Invoke<int>( 0xF2C2773992B8F9D5, p0 ) != 0; } // call 0x144A987B0
	inline bool WAYPOINT_PLAYBACK_GET_IS_PAUSED( const Guid & p0 ) { return call::Invoke<int>( 0x2BC0FE348FEC8A58, p0 ) != 0; } // call 0x144A98780
	inline void WAYPOINT_PLAYBACK_OVERRIDE_SPEED( const Guid & p0, float p1, int p2, float p3, int p4 ) { call::InvokeVoid( 0x0587717A8282D4B8, p0, p1, p2, p3, p4 ); } // call 0x144A986B0
	inline void WAYPOINT_PLAYBACK_PAUSE( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x55F9012AF0CBDAB9, p0, p1, p2, p3 ); } // call 0x144A985E0
	inline void WAYPOINT_PLAYBACK_RESUME( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0xB3AB82D2DBB08F37, p0, p1, p2, p3 ); } // call 0x144A985A0
	inline void WAYPOINT_PLAYBACK_START_AIMING_AT_PED( const Guid & p0, void * p1, void * p2, int p3, float p4 ) { call::InvokeVoid( 0x83C662D6DF1CCF6C, p0, p1, p2, p3, p4 ); } // call 0x144A98540
	inline void WAYPOINT_PLAYBACK_START_SHOOTING_AT_COORD( const Guid & p0, const Vec3 & p1, int p2, int p3, float p4 ) { call::InvokeVoid( 0x3362498EFA85DA30, p0, p1, p2, p3, p4 ); } // call 0x144A98470
	inline void WAYPOINT_PLAYBACK_START_SHOOTING_AT_ENTITY( const Guid & p0, const Guid & p1, int p2, int p3, float p4 ) { call::InvokeVoid( 0xE3EE692DB50BA708, p0, p1, p2, p3, p4 ); } // call 0x144A98390
	inline void WAYPOINT_PLAYBACK_START_SHOOTING_AT_PED( const Guid & p0, void * p1, void * p2, int p3, int p4, float p5 ) { call::InvokeVoid( 0xF07C6F2318F45846, p0, p1, p2, p3, p4, p5 ); } // call 0x144A982D0
	inline void WAYPOINT_PLAYBACK_STOP_AIMING_OR_SHOOTING( const Guid & p0 ) { call::InvokeVoid( 0x14471D15B8105FBF, p0 ); } // call 0x144A982B0
	inline void WAYPOINT_PLAYBACK_USE_DEFAULT_SPEED( const Guid & p0 ) { call::InvokeVoid( 0x4ED2F7FF9A6627CB, p0 ); } // call 0x144A98290
	inline bool WAYPOINT_RECORDING_GET_CLOSEST_WAYPOINT( int p0, const Guid & p1, void * p2, int p3, int p4 ) { return call::Invoke<int>( 0xF7E0789049D65D67, p0, p1, p2, p3, p4 ) != 0; } // call 0x144A98200
	inline bool WAYPOINT_RECORDING_GET_COORD( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xA36F4C9ED04768BF, p0, p1, p2 ) != 0; } // call 0x144A981A0
	inline bool WAYPOINT_RECORDING_GET_NUM_POINTS( int p0, void * p1 ) { return call::Invoke<int>( 0xFE5F8DCBACBCACD3, p0, p1 ) != 0; } // call 0x144A98160
	inline float WAYPOINT_RECORDING_GET_SPEED_AT_POINT( int p0, int p1 ) { return call::Invoke<float>( 0x43CC5356FFA9DD51, p0, p1 ); } // call 0x144A98110
	inline void _0x6C780BC5BBF8C1C0( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6C780BC5BBF8C1C0, p0, p1 ); } // call 0x144A98090
	inline int _0x9816D9FFE7914407() { return call::Invoke<int>( 0x9816D9FFE7914407 ); } // call 0x144A98080
	inline bool _0x29F5E41241BF2B67() { return call::Invoke<int>( 0x29F5E41241BF2B67 ) != 0; } // call 0x144A97E70
	inline float GET_VEHICLE_NUM_OF_BROKEN_LOOSEN_PARTS( const Guid & p0 ) { return call::Invoke<float>( 0x44D7211106D733B8, p0 ); } // call 0x144A97E30
	inline void _0x263FB676CF507EBB( float p0 ) { call::InvokeVoid( 0x263FB676CF507EBB, p0 ); } // call 0x144A97E20
	inline bool ARE_PLANE_PROPELLERS_INTACT( const Guid & p0 ) { return call::Invoke<int>( 0xDB6F2B9CDDEE9300, p0 ) != 0; } // call 0x144A97DA0
	inline int GET_VEHICLE_NUM_OF_BROKEN_OFF_PARTS( const Guid & p0 ) { return call::Invoke<int>( 0x0C94A506AA60A6C2, p0 ); } // call 0x144A97D30
	inline void * _0xD0524070845C8EA8( const Guid & p0, int p1, void * p2 ) { return call::Invoke<void *>( 0xD0524070845C8EA8, p0, p1, p2 ); } // call 0x144BEF9A0
	inline bool _0xDE33FBD1D032C36C( int p0, int p1 ) { return call::Invoke<int>( 0xDE33FBD1D032C36C, p0, p1 ) != 0; } // call 0x144BEF8A0
	inline int ADD_NAVMESH_BLOCKING_OBJECT( const Guid & p0, const Guid & p1, float p2, void * p3, int p4 ) { return call::Invoke<int>( 0x91AFD0A5032A371F, p0, p1, p2, p3, p4 ); } // call 0x145E8F620
	inline bool _ADD_NAVMESH_BLOCKING_VOLUME( int p0, int p1 ) { return call::Invoke<int>( 0xD0DD7829E638A982, p0, p1 ) != 0; } // call 0x144BEF860
	inline void ADD_NAVMESH_REQUIRED_REGION( float p0, float p1, float p2 ) { call::InvokeVoid( 0x3C5403F730DEC5A0, p0, p1, p2 ); } // call 0x144BEF800
	inline void _0xD7FEAF17C2AFD118( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0xD7FEAF17C2AFD118, p0, p1, p2 ); } // call 0x144BEF7E0
	inline int _0x439346CDFF90167A( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x439346CDFF90167A, p0, p1 ); } // call 0x144BEF7A0, always 0
	inline int _ADD_PED_STAY_OUT_VOLUME( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x84CC840F164E97AD, p0, p1 ); } // call 0x145B6C7B0, always 0
	inline void _0x3CA1D725E547A8A6( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3CA1D725E547A8A6, p0, p1 ); } // call 0x144BEF760
	inline int _0xA9B6118CA4C44E16( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<int>( 0xA9B6118CA4C44E16, p0, p1, p2, p3 ); } // call 0x144BEF750
	inline bool ADD_RELATIONSHIP_GROUP( int p0, void * p1 ) { return call::Invoke<int>( 0xD6A6DBC9C781CF9A, p0, p1 ) != 0; } // call 0x144BEF710
	inline void _0xC6A930DA49A1808C( const Guid & p0 ) { call::InvokeVoid( 0xC6A930DA49A1808C, p0 ); } // call 0x145E8F5A0
	inline void _0xE0D39E36D16A8557() { call::InvokeVoid( 0xE0D39E36D16A8557 ); } // call 0x144BEF700
	inline void _0x22C463A247D0F0B6( int p0 ) { call::InvokeVoid( 0x22C463A247D0F0B6, p0 ); } // call 0x144BEF6D0
	inline void _0xBF1073DBCB86FCB9( int p0 ) { call::InvokeVoid( 0xBF1073DBCB86FCB9, p0 ); } // call 0x144BEF6A0
	inline void _0x21705E64B07E152E( const Guid & p0 ) { call::InvokeVoid( 0x21705E64B07E152E, p0 ); } // call 0x14589D4B0
	inline bool _0x7CF9727F0F8AE43A( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x7CF9727F0F8AE43A, p0, p1 ) != 0; } // call 0x144BEF650
	inline void APPLY_PED_BLOOD_DAMAGE_BY_ZONE( const Guid & p0, float p1, float p2, float p3, float p4 ) { call::InvokeVoid( 0x4D5D9DF525455468, p0, p1, p2, p3, p4 ); } // call 0x144BEF5D0
	inline void APPLY_PED_DAMAGE_PACK( const Guid & p0, int p1, float p2, float p3 ) { call::InvokeVoid( 0x7734F6C0B9206E78, p0, p1, p2, p3 ); } // call 0x144BEF5A0
	inline bool ARE_ALL_NAVMESH_REGIONS_LOADED() { return call::Invoke<int>( 0xE6B5C5157BEA26A4 ) != 0; } // call 0x144BEF590
	inline bool _ARE_ALL_AMBIENT_PED_RESERVATIONS_READY() { return call::Invoke<int>( 0x6C11AB8DA1BDF00D ) != 0; } // call 0x144BEF520
	inline bool _0xAB7822DC01A10F2D( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xAB7822DC01A10F2D, p0, p1, p2 ) != 0; } // call 0x144BEF510
	inline bool _0xEB9DFBFC193F747E( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xEB9DFBFC193F747E, p0, p1 ) != 0; } // call 0x142145DD0
	inline bool _0x184592ADA7D46AFB( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x184592ADA7D46AFB, p0, p1 ) != 0; } // call 0x144BEF450
	inline bool _0x6598E15722018E76( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x6598E15722018E76, p0, p1 ) != 0; } // call 0x144BEF3D0
	inline void _ATTACH_VOLUME_TO_ENTITY( int p0, const Guid & p1, const Guid & p2, const Guid & p3, int p4, int p5 ) { call::InvokeVoid( 0x7587D23F83FF303B, p0, p1, p2, p3, p4, p5 ); } // call 0x1458C4630
	inline void _0x6B50ABCAE5A23505( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6B50ABCAE5A23505, p0, p1 ); } // call 0x140350170
	inline void _0x3D9517BF6567B0CD( bool p0 ) { call::InvokeVoid( 0x3D9517BF6567B0CD, p0 ); } // call 0x144BEF390
	inline void _0xF9F92877E2DC2C08( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF9F92877E2DC2C08, p0, p1 ); } // call 0x145E8F540
	inline void _0xC3085EDD7CED87A3( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC3085EDD7CED87A3, p0, p1 ); } // call 0x144BEF370
	inline void _0xCB3636BCC4F7AAC1( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0xCB3636BCC4F7AAC1, p0, p1, p2 ); } // call 0x144BEF330
	inline void _0x00D2F92BE706DCA6( const Guid & p0 ) { call::InvokeVoid( 0x00D2F92BE706DCA6, p0 ); } // call 0x144BEF300
	inline void _0x8453F121B238CB53( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x8453F121B238CB53, p0, p1, p2 ); } // call 0x144BEF2C0
	inline bool _CAN_PED_HEAR_TARGET_PED( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x5C4FE9FEF1561534, p0, p1 ) != 0; } // call 0x144BEF220
	inline bool CAN_PED_IN_COMBAT_SEE_TARGET( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x9EF2F8DE152BD21C, p0, p1, p2 ) != 0; } // call 0x144BEF1D0
	inline bool _0xFA97E4101A5D2F1E( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xFA97E4101A5D2F1E, p0, p1 ) != 0; } // call 0x144BEF070
	inline bool _0x249E9AA3C3874C8E( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x249E9AA3C3874C8E, p0, p1 ) != 0; } // call 0x144BEF020
	inline bool _0x886750AC410F0141( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x886750AC410F0141, p0, p1 ) != 0; } // call 0x144BEEEF0
	inline int CAN_PED_SEE_PED_CACHED( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x7D27C5CF626B8C34, p0, p1 ); } // call 0x144BEEE20
	inline bool _0x421D6E6469061F64( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x421D6E6469061F64, p0, p1 ) != 0; } // call 0x144BEEDA0
	inline bool _0xCFA7227120B4BF6D( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xCFA7227120B4BF6D, p0, p1 ) != 0; } // call 0x142145D90
	inline void _0x6ABA2E98BEFAF6EC() { call::InvokeVoid( 0x6ABA2E98BEFAF6EC ); } // call 0x144BEED90
	inline void _CHANGE_PED_MODEL( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x86791FDDB8F1D6FA, p0, p1, p2 ); } // call 0x144BEED80
	inline bool _CHANGE_PED_STAMINA( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x3F1794613C2B48AB, p0, p1 ) != 0; } // call 0x144BEED10
	inline bool _0x6428F39CE8F198F5( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6428F39CE8F198F5, p0, p1 ) != 0; } // call 0x144BEECF0
	inline void _0x3F2BDF2ECE34FAD6( const Guid & p0 ) { call::InvokeVoid( 0x3F2BDF2ECE34FAD6, p0 ); } // call 0x144BEEC70
	inline void _0x61911F28A157AEF7( bool p0, bool p1, bool p2 ) { call::InvokeVoid( 0x61911F28A157AEF7, p0, p1, p2 ); } // call 0x144BEEC60
	inline void _0xBE805B0AA4322FE8( const Guid & p0 ) { call::InvokeVoid( 0xBE805B0AA4322FE8, p0 ); } // call 0x145BC35D0
	inline void _0x13EF4B1E67AE2185( const Guid & p0, float p1, bool p2, bool p3, int p4 ) { call::InvokeVoid( 0x13EF4B1E67AE2185, p0, p1, p2, p3, p4 ); } // call 0x145B84430
	inline void _0xAB23D30A68850FA4( const Guid & p0 ) { call::InvokeVoid( 0xAB23D30A68850FA4, p0 ); } // call 0x144BEEC30
	inline void _0x7C2F08A9C0A19B60( const Guid & p0 ) { call::InvokeVoid( 0x7C2F08A9C0A19B60, p0 ); } // call 0x144BEEC00
	inline void _0x0CB02CC860BE597F( const Guid & p0 ) { call::InvokeVoid( 0x0CB02CC860BE597F, p0 ); } // call 0x144BEEBB0
	inline void _0x25AB50A437E9F166( const Guid & p0 ) { call::InvokeVoid( 0x25AB50A437E9F166, p0 ); } // call 0x144BEEB60
	inline void CLEAR_FACIAL_IDLE_ANIM_OVERRIDE( const Guid & p0 ) { call::InvokeVoid( 0xE114E7D08D9DA933, p0 ); } // call 0x144BEEB10
	inline void _0xB43236C66B9511CB( int p0, int p1 ) { call::InvokeVoid( 0xB43236C66B9511CB, p0, p1 ); } // call 0x144BEEA00
	inline void _0x3CF6F9E680CEF858( int p0 ) { call::InvokeVoid( 0x3CF6F9E680CEF858, p0 ); } // call 0x144BEE920
	inline void _0x6652173C0D388D13( const Guid & p0 ) { call::InvokeVoid( 0x6652173C0D388D13, p0 ); } // call 0x144BEE8A0
	inline void _0x38CE207FD2689242( const Guid & p0 ) { call::InvokeVoid( 0x38CE207FD2689242, p0 ); } // call 0x144BEE870
	inline void _0x3C57127C15FAD15A( int p0 ) { call::InvokeVoid( 0x3C57127C15FAD15A, p0 ); } // call 0x144BEE7F0
	inline void CLEAR_PED_BLOOD_DAMAGE_BY_ZONE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xABF7260BA91C4873, p0, p1 ); } // call 0x144BEE7B0
	inline void CLEAR_PED_BLOOD_DAMAGE( const Guid & p0 ) { call::InvokeVoid( 0x5A5BA7E8701DD98A, p0 ); } // call 0x145E8F500
	inline void CLEAR_PED_DAMAGE_DECAL_BY_ZONE( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x1033B5D5ADC38651, p0, p1, p2 ); } // call 0x144BEE760
	inline void _0x2B125D88CA7D6825( const Guid & p0 ) { call::InvokeVoid( 0x2B125D88CA7D6825, p0 ); } // call 0x14586CE10
	inline void _CLEAR_PED_DESIRED_LOCO_MOTION_TYPE( const Guid & p0 ) { call::InvokeVoid( 0x2705DD77A70824A4, p0 ); } // call 0x144BEE720
	inline void CLEAR_PED_ENV_DIRT( const Guid & p0 ) { call::InvokeVoid( 0x597BAD5A9A7A26AA, p0 ); } // call 0x14583C730
	inline void _0x213B0A1D34B279B2( const Guid & p0 ) { call::InvokeVoid( 0x213B0A1D34B279B2, p0 ); } // call 0x144BEE6F0
	inline void _0x5117488EEC420EA9( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5117488EEC420EA9, p0, p1 ); } // call 0x144BEE6A0
	inline void _0x9DE5C2D4763927E9( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x9DE5C2D4763927E9, p0, p1 ); } // call 0x144BEE650
	inline bool _0x759F299DA10575C2( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x759F299DA10575C2, p0, p1 ) != 0; } // call 0x144BEE5E0
	inline void _0x30C33E1C061B4932( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x30C33E1C061B4932, p0, p1, p2 ); } // call 0x144BEE580
	inline void _0xCF589DFC76C97EBE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xCF589DFC76C97EBE, p0, p1 ); } // call 0x144BEE530
	inline void _0xF2E666008D26ABD8( const Guid & p0 ) { call::InvokeVoid( 0xF2E666008D26ABD8, p0 ); } // call 0x144BEE500
	inline void _0xE15FC0E50D632A34( const Guid & p0 ) { call::InvokeVoid( 0xE15FC0E50D632A34, p0 ); } // call 0x144BEE4D0
	inline void _0xA61F8F084BE6748A( const Guid & p0 ) { call::InvokeVoid( 0xA61F8F084BE6748A, p0 ); } // call 0x144BEE4A0
	inline void _0x778EAF02CB3EEEEB( const Guid & p0, int p1 ) { call::InvokeVoid( 0x778EAF02CB3EEEEB, p0, p1 ); } // call 0x145E8F4B0
	inline void _0x67CE305FCA5A9DD2( const Guid & p0 ) { call::InvokeVoid( 0x67CE305FCA5A9DD2, p0 ); } // call 0x144BEE450
	inline void _0xD34A375954DCB0DA( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xD34A375954DCB0DA, p0, p1, p2 ); } // call 0x144BEE440
	inline void _0xEBD9415696ACCF5C( const Guid & p0 ) { call::InvokeVoid( 0xEBD9415696ACCF5C, p0 ); } // call 0x145E8F480
	inline void _0xE938BD84E5FBA373( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE938BD84E5FBA373, p0, p1 ); } // call 0x144BEE3F0
	inline void _0x0C6A7F2CD96BA89A( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x0C6A7F2CD96BA89A, p0, p1 ); } // call 0x144BEE3A0
	inline void _0xBA5FD42BD0178906( const Guid & p0 ) { call::InvokeVoid( 0xBA5FD42BD0178906, p0 ); } // call 0x144BEE330
	inline void _0xFDF5C2281251A7EC( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFDF5C2281251A7EC, p0, p1 ); } // call 0x144BEE2E0
	inline void CLEAR_PED_WETNESS( const Guid & p0 ) { call::InvokeVoid( 0x255BC181638DF889, p0 ); } // call 0x1458BE3B0
	inline void _0xB80152FBA17FCA26( const Guid & p0 ) { call::InvokeVoid( 0xB80152FBA17FCA26, p0 ); } // call 0x144BEE270
	inline void _0x2D409706ACA59955( int p0, int p1 ) { call::InvokeVoid( 0x2D409706ACA59955, p0, p1 ); } // call 0x145884700
	inline void _0xCFD4D778F92C407C( const Guid & p0 ) { call::InvokeVoid( 0xCFD4D778F92C407C, p0 ); } // call 0x144BEE1C0
	inline void _0x3063EDA694C26A7B() { call::InvokeVoid( 0x3063EDA694C26A7B ); } // call 0x144BEE1B0
	inline void _0x02A77F5F1904E205() { call::InvokeVoid( 0x02A77F5F1904E205 ); } // call 0x144BEE1A0
	inline void CLEAR_RAGDOLL_BLOCKING_FLAGS( const Guid & p0, int p1 ) { call::InvokeVoid( 0x302FF5B42792EFE0, p0, p1 ); } // call 0x144BEE130
	inline void _0xEB0E902B3EDC3D5C( const Guid & p0 ) { call::InvokeVoid( 0xEB0E902B3EDC3D5C, p0 ); } // call 0x144BEE110
	inline void _0x08584BD1E6D5028F( const Guid & p0 ) { call::InvokeVoid( 0x08584BD1E6D5028F, p0 ); } // call 0x144BEE0E0
	inline bool CLONE_PED( const Guid & p0, bool p1, bool p2, void * p3, bool p4, void * p5, int p6 ) { return call::Invoke<int>( 0xF6BF758C39719D5A, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x144BEDF60
	inline bool _0x8028290CFD9E5C58( const Guid & p0, bool p1, bool p2, void * p3, bool p4, void * p5, int p6 ) { return call::Invoke<int>( 0x8028290CFD9E5C58, p0, p1, p2, p3, p4, p5, p6 ) != 0; } // call 0x144BEDDE0
	inline int GET_CONTROL_HOW_LONG_AGO( int p0 ) { return call::Invoke<int>( 0x6D512745282DD0AA, p0 ); } // call 0x144BEDDC0
	inline int _0x620D66EB6419777A( int p0, const Guid & p1, float p2, bool p3 ) { return call::Invoke<int>( 0x620D66EB6419777A, p0, p1, p2, p3 ); } // call 0x141B7E7E0
	inline int _0x4717A06054BEA8CB( int p0, const Guid & p1, float p2, bool p3 ) { return call::Invoke<int>( 0x4717A06054BEA8CB, p0, p1, p2, p3 ); } // call 0x144BEDD50
	inline Guid CREATE_GROUP() { return call::Invoke<Guid>( 0xF011E5C26FC8F141 ); } // call 0x144BEDC80
	inline Guid _0xA43BF4BA172830DA( void * p0, int p1 ) { return call::Invoke<Guid>( 0xA43BF4BA172830DA, p0, p1 ); } // call 0x144BEDB60
	inline bool VI_CREATE_PED_ASYNC( void * p0, const Guid & p1, float p2, bool p3, int p4, int p5, void * p6, void * p7, int p8, int p9, const Guid & p10, int p11 ) { return call::Invoke<int>( 0x84FAC91ED5FE7B56, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ) != 0; } // call 0x144BEDAB0
	inline bool CREATE_PED( void * p0, const Guid & p1, float p2, bool p3, int p4, void * p5, void * p6, int p7, int p8, const Guid & p9, int p10 ) { return call::Invoke<int>( 0xC3A8018F37C83A00, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ) != 0; } // call 0x142145CF0
	inline bool _0x2871A7B6560A108E( int p0, const Guid & p1, float p2, bool p3, int p4, int p5, void * p6, int p7, void * p8, void * p9, int p10 ) { return call::Invoke<int>( 0x2871A7B6560A108E, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ) != 0; } // call 0x14115AA20
	inline bool _0xCF902F3C2A90438D( int p0, const Guid & p1, float p2, bool p3, int p4, int p5, void * p6, int p7, void * p8, void * p9, int p10 ) { return call::Invoke<int>( 0xCF902F3C2A90438D, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ) != 0; } // call 0x144BEDA10
	inline bool _0x0565F19B487129C6( int p0, const Guid & p1, float p2, bool p3, int p4, int p5, void * p6, int p7, void * p8, void * p9, int p10 ) { return call::Invoke<int>( 0x0565F19B487129C6, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10 ) != 0; } // call 0x14115AB20
	inline Guid _CREATE_PERSISTENT_CHARACTER( int p0 ) { return call::Invoke<Guid>( 0x9A7C26AEB0891C98, p0 ); } // call 0x1458F67F0
	inline bool _0xB02B860C01D73770( int p0 ) { return call::Invoke<int>( 0xB02B860C01D73770, p0 ) != 0; } // call 0x1406CCEF0
	inline void _0x4ED9C8D299271553( int p0, int p1 ) { call::InvokeVoid( 0x4ED9C8D299271553, p0, p1 ); } // call 0x144BED5A0
	inline void DISABLE_ALL_CONTROL_ACTIONS( int p0, int p1 ) { call::InvokeVoid( 0xDD8467BEF78551EA, p0, p1 ); } // call 0x144BED550
	inline void DELETE_PED( void * p0 ) { call::InvokeVoid( 0x066C9A3A33F10EBF, p0 ); } // call 0x141A232E0
	inline void _DELETE_PERSCHAR( const Guid & p0 ) { call::InvokeVoid( 0xB2A0083F03883A4B, p0 ); } // call 0x144BED4B0
	inline void DETACH_CARRIABLE_ENTITY( const Guid & p0, void * p1, bool p2 ) { call::InvokeVoid( 0x7E308D8712FF28D0, p0, p1, p2 ); } // call 0x144BED430
	inline void _DETACH_VOLUME_FROM_ENTITY( int p0, const Guid & p1 ) { call::InvokeVoid( 0xE41AC3D7E6368A47, p0, p1 ); } // call 0x144BED3D0
	inline bool _0x8E92571EF628502C( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x8E92571EF628502C, p0, p1 ) != 0; } // call 0x144BED380
	inline void _0x5885467E66E0494D( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5885467E66E0494D, p0, p1 ); } // call 0x144BED320
	inline void DISABLE_CONTROL_ACTION( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xF863094301664992, p0, p1, p2 ); } // call 0x144BED290
	inline void _0xEF835089D65467A5( int p0 ) { call::InvokeVoid( 0xEF835089D65467A5, p0 ); } // call 0x144BED200
	inline void _0x1A5345CF00FBC741( int p0, int p1 ) { call::InvokeVoid( 0x1A5345CF00FBC741, p0, p1 ); } // call 0x144BED1D0
	inline void DISABLE_PED_HEATSCALE_OVERRIDE( const Guid & p0 ) { call::InvokeVoid( 0xD23837F020F51507, p0 ); } // call 0x144BED150
	inline void DISABLE_PED_INJURED_ON_GROUND_BEHAVIOUR( const Guid & p0 ) { call::InvokeVoid( 0x31DD415D8CC3782B, p0 ); } // call 0x144BED120
	inline void _0x06270AD55E098FD2( int p0 ) { call::InvokeVoid( 0x06270AD55E098FD2, p0 ); } // call 0x144BED0F0
	inline bool _0xCAFD8DEBD7A755B7( int p0 ) { return call::Invoke<int>( 0xCAFD8DEBD7A755B7, p0 ) != 0; } // call 0x144BED0D0
	inline bool DOES_GROUP_EXIST( const Guid & p0 ) { return call::Invoke<int>( 0x060BF4418394F3DD, p0 ) != 0; } // call 0x144BE7B90
	inline bool DOES_LATEST_BRIEF_STRING_EXIST( int p0 ) { return call::Invoke<int>( 0x9A14672A29C1B934, p0 ) != 0; } // call 0x144BED0B0
	inline bool DOES_NAVMESH_BLOCKING_OBJECT_EXIST( int p0 ) { return call::Invoke<int>( 0xB4ECDC66F1514F24, p0 ) != 0; } // call 0x14127E0D0
	inline bool _0x9AD9ECF1F2C77EED( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x9AD9ECF1F2C77EED, p0, p1, p2 ) != 0; } // call 0x141310340
	inline bool _0xE69C8C59E50E965F( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xE69C8C59E50E965F, p0, p1 ) != 0; } // call 0x144BED010
	inline bool _0x648EE3CB2A7716DB( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x648EE3CB2A7716DB, p0, p1 ) != 0; } // call 0x144BECCC0
	inline void _0x20C9AE54C0C7B553( int p0 ) { call::InvokeVoid( 0x20C9AE54C0C7B553, p0 ); } // call 0x144BECBB0
	inline void _0x3E8F3BB39AFBBFDF( int p0, int p1 ) { call::InvokeVoid( 0x3E8F3BB39AFBBFDF, p0, p1 ); } // call 0x144BECB80
	inline void _0x3329A2F9532FE6AC( int p0 ) { call::InvokeVoid( 0x3329A2F9532FE6AC, p0 ); } // call 0x144BECB50
	inline void _0xEDFA1696DFAA29EF( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xEDFA1696DFAA29EF, p0, p1, p2 ); } // call 0x14178F660
	inline void _FAKE_SET_PED_LOCO_INJURED( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xA7167B7E74C34F7E, p0, p1, p2 ); } // call 0x144BECAA0
	inline void FIND_ALL_ATTACHED_CARRIABLE_ENTITIES( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC5BC713F4A53174D, p0, p1 ); } // call 0x142145C70
	inline Guid _0x46B2A15AF2D22DCF( const Guid & p0, float p1, int p2 ) { return call::Invoke<Guid>( 0x46B2A15AF2D22DCF, p0, p1, p2 ); } // call 0x144BEC9D0
	inline void _FORCE_DESPAWN_PERSCHAR( const Guid & p0 ) { call::InvokeVoid( 0x093C2D7884DFB077, p0 ); } // call 0x144BEC9A0
	inline void SET_FORCE_FOOTSTEP_UPDATE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8132D53686975CF3, p0, p1 ); } // call 0x144BEC960
	inline bool _0xCE9DC6B2D62696E0( const Guid & p0 ) { return call::Invoke<int>( 0xCE9DC6B2D62696E0, p0 ) != 0; } // call 0x144BEC910
	inline void _0x4E2FDF60E29312C1( const Guid & p0 ) { call::InvokeVoid( 0x4E2FDF60E29312C1, p0 ); } // call 0x144BEC890
	inline void FORCE_INSTANT_LEG_IK_SETUP( const Guid & p0 ) { call::InvokeVoid( 0x0592F83B12C38952, p0 ); } // call 0x144BEC820
	inline void FORCE_PED_AI_AND_ANIMATION_UPDATE( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xEDB7D5E5DDF7BC7F, p0, p1, p2 ); } // call 0x144BEC7B0
	inline void _FORCE_PED_DEATH( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xA2BACC75E3178AAF, p0, p1, p2 ); } // call 0x144BEC6F0
	inline bool FORCE_PED_MOTION_STATE( const Guid & p0, int p1, void * p2, int p3, int p4 ) { return call::Invoke<int>( 0xB0A8F2350D769A2F, p0, p1, p2, p3, p4 ) != 0; } // call 0x144BEC560
	inline void FORCE_PED_TO_OPEN_PARACHUTE( const Guid & p0 ) { call::InvokeVoid( 0xF4B8DDDEE91BD17F, p0 ); } // call 0x144BEC550
	inline void _0xD4074D363491668F( const Guid & p0, float p1, int p2, int p3 ) { call::InvokeVoid( 0xD4074D363491668F, p0, p1, p2, p3 ); } // call 0x144BE2490
	inline void * _0x6938061DC7C7076C( const Guid & p0, void * p1, int p2 ) { return call::Invoke<void *>( 0x6938061DC7C7076C, p0, p1, p2 ); } // call 0x144BEC250
	inline Guid _FORCE_SPAWN_PERSCHAR( const Guid & p0 ) { return call::Invoke<Guid>( 0x88668B8DF3523C56, p0 ); } // call 0x1416C3EC0
	inline void _0xFC813BA1F986431C( int p0 ) { call::InvokeVoid( 0xFC813BA1F986431C, p0 ); } // call 0x144BEC220
	inline int _0x2242CB248FB41555( const Guid & p0 ) { return call::Invoke<int>( 0x2242CB248FB41555, p0 ); } // call 0x144BEC1D0
	inline float _GET_ACCURACY_AGAINST_LOCAL_PLAYER_MODIFIER( const Guid & p0 ) { return call::Invoke<float>( 0xA68945DD236D8C26, p0 ); } // call 0x144BEC190
	inline void _0xE3BB330878F7692A( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0xE3BB330878F7692A, p0, p1, p2 ); } // call 0x140350170
	inline void _0x5741C9BD35C97D02( const Guid & p0, int p1, void * p2 ) { call::InvokeVoid( 0x5741C9BD35C97D02, p0, p1, p2 ); } // call 0x144BEBE60
	inline float GET_APPROX_FLOOR_FOR_POINT( float p0, float p1 ) { return call::Invoke<float>( 0xB0D1AE7ACC9AEE5C, p0, p1 ); } // call 0x144BEBE50
	inline float GET_APPROX_HEIGHT_FOR_POINT( float p0, float p1 ) { return call::Invoke<float>( 0x12754704D63DB404, p0, p1 ); } // call 0x144BEBE40
	inline bool _GET_BLOCKING_OF_NON_TEMPORARY_EVENTS( const Guid & p0 ) { return call::Invoke<int>( 0x0FCD5772D974C514, p0 ) != 0; } // call 0x144BEBDE0
	inline Guid _0x697685707DB9A009( const Guid & p0 ) { return call::Invoke<Guid>( 0x697685707DB9A009, p0 ); } // call 0x142145BA0
	inline int _0xABF64623D443A26C( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xABF64623D443A26C, p0, p1 ); } // call 0x142145B10
	inline Guid _GET_CARRIER_AS_HUMAN( const Guid & p0 ) { return call::Invoke<Guid>( 0x3720BA1186BBC2A9, p0 ); } // call 0x144BEBCA0
	inline Guid _GET_CARRIER_AS_PED( const Guid & p0 ) { return call::Invoke<Guid>( 0x21FFB32BF647C197, p0 ); } // call 0x144BEBC20
	inline bool GET_CLOSEST_PED( const Guid & p0, float p1, bool p2, bool p3, void * p4, int p5, int p6, int p7, int p8 ) { return call::Invoke<int>( 0x58807E9B3CC54789, p0, p1, p2, p3, p4, p5, p6, p7, p8 ) != 0; } // call 0x144BEB910
	inline float GET_CONTROL_NORMAL( int p0, int p1 ) { return call::Invoke<float>( 0xACD84A9C13C36472, p0, p1 ); } // call 0x140A33560
	inline float GET_CONTROL_UNBOUND_NORMAL( int p0, int p1 ) { return call::Invoke<float>( 0x13ADF63AA47B2F63, p0, p1 ); } // call 0x144BEB8A0
	inline int GET_CONTROL_VALUE( int p0, int p1 ) { return call::Invoke<int>( 0x9792D3D826A18617, p0, p1 ); } // call 0x144BEB800
	inline float _0xF5F81D30CBD8EC18( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xF5F81D30CBD8EC18, p0, p1 ); } // call 0x144BEB7D0
	inline bool _0xF2068B9D18FB0D3D( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xF2068B9D18FB0D3D, p0, p1 ) != 0; } // call 0x144BEB790
	inline Guid _0x060CE1CFB5EC3AE0( const Guid & p0 ) { return call::Invoke<Guid>( 0x060CE1CFB5EC3AE0, p0 ); } // call 0x144BEB6D0
	inline int _0x181FBBDEB92ED425() { return call::Invoke<int>( 0x181FBBDEB92ED425 ); } // call 0x144BEB660
	inline bool _0x165C0B56704F11C7( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x165C0B56704F11C7, p0, p1 ) != 0; } // call 0x144BEB610
	inline Guid _GET_FIRST_ENTITY_PED_IS_CARRYING( const Guid & p0 ) { return call::Invoke<Guid>( 0xB0D3D66927F932D5, p0 ); } // call 0x144BEB5A0
	inline void * _0xBB1B5FAE4489DB07( int p0 ) { return call::Invoke<void *>( 0xBB1B5FAE4489DB07, p0 ); } // call 0x142145B00
	inline int _GET_GROUP_FORMATION( const Guid & p0 ) { return call::Invoke<int>( 0xFF836F94EC5E4F9E, p0 ); } // call 0x144BEB560
	inline void GET_GROUP_SIZE( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0xA35F65BA7219601C, p0, p1, p2 ); } // call 0x144BEB500
	inline bool _0x6A3DF5ED54C0F230( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x6A3DF5ED54C0F230, p0, p1, p2 ) != 0; } // call 0x140350170
	inline bool _0x9F5C423BCDBE8347( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x9F5C423BCDBE8347, p0, p1 ) != 0; } // call 0x144BEB470
	inline bool _0x07451A88ADFCFC70( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x07451A88ADFCFC70, p0, p1, p2 ) != 0; } // call 0x142145AA0
	inline bool _0x516A49E480F6F6A7( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x516A49E480F6F6A7, p0, p1 ) != 0; } // call 0x144BEB420
	inline void * _0xA1607A446D5B2865( int p0 ) { return call::Invoke<void *>( 0xA1607A446D5B2865, p0 ); } // call 0x145BDC690
	inline bool _0xFD2A24DE2B008690( const Guid & p0 ) { return call::Invoke<int>( 0xFD2A24DE2B008690, p0 ) != 0; } // call 0x144BEB3E0
	inline bool IS_PED_HELMET_VISOR_UP( const Guid & p0 ) { return call::Invoke<int>( 0x9E8C9020C250ADBF, p0 ) != 0; } // call 0x144BEB390
	inline bool _GET_IS_PED_IN_DISPUTE_WITH_PED( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xEDFEB46DCCEAAF4D, p0, p1 ) != 0; } // call 0x1421459E0
	inline bool GET_IS_PED_RESPONDING_TO_NEGATIVE_INTERACTION( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x1991F7DB3CDE4539, p0, p1, p2 ) != 0; } // call 0x144BEB320
	inline bool GET_IS_PED_RESPONDING_TO_POSITIVE_INTERACTION( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x14C1554868ED714E, p0, p1, p2 ) != 0; } // call 0x144BEB2B0
	inline Guid GET_JACK_TARGET( const Guid & p0 ) { return call::Invoke<Guid>( 0x6042CBD2AB795862, p0 ); } // call 0x144BEB240
	inline Guid GET_LOOTING_PICKUP_TARGET_ENTITY( const Guid & p0 ) { return call::Invoke<Guid>( 0x1BAF6545A8D34CFD, p0 ); } // call 0x142145990
	inline Guid GET_MELEE_TARGET_FOR_PED( const Guid & p0 ) { return call::Invoke<Guid>( 0xED6802C6E75C1611, p0 ); } // call 0x144BEB080
	inline void GET_PED_NEARBY_PEDS( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x8173B594DC070A03, p0, p1, p2 ); } // call 0x144BEAD50
	inline void GET_PED_NEARBY_VEHICLES( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x05DEF27D30079634, p0, p1 ); } // call 0x144BEAA60
	inline int _GET_NUM_FREE_SLOTS_IN_PED_POOL() { return call::Invoke<int>( 0x356EA71DCEC88712 ); } // call 0x14057A860
	inline int _GET_NUM_RESERVED_AMBIENT_PEDS_DESIRED() { return call::Invoke<int>( 0x9E355B979D21B90F ); } // call 0x144BEAA10
	inline int _GET_NUM_RESERVED_AMBIENT_PEDS_READY() { return call::Invoke<int>( 0x887E6440A3E97AAD ); } // call 0x144BEA9C0
	inline float _0x42FC214F767259A1( const Guid & p0 ) { return call::Invoke<float>( 0x42FC214F767259A1, p0 ); } // call 0x144BEA970
	inline bool _0xC50B713D7C403882( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xC50B713D7C403882, p0, p1, p2 ) != 0; } // call 0x141310390
	inline int GET_PED_ACCURACY( const Guid & p0 ) { return call::Invoke<int>( 0x1343F329C80B52A9, p0 ); } // call 0x144BEA930
	inline float VI_GET_PED_VITAL( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x8A0D044446E8FB87, p0, p1 ); } // call 0x144BEA900
	inline Guid GET_PED_AS_GROUP_LEADER( const Guid & p0 ) { return call::Invoke<Guid>( 0x2A016C13A3319724, p0 ); } // call 0x144BEA870
	inline Guid GET_PED_AS_GROUP_MEMBER( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x30DC1268AEBAAB7C, p0, p1 ); } // call 0x144BEA7D0
	inline bool _0x3807D83E3CB68889( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x3807D83E3CB68889, p0, p1 ) != 0; } // call 0x144BEA770
	inline int _0xE8C86614412E22BD( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xE8C86614412E22BD, p0, p1 ); } // call 0x144BEA700
	inline bool _GET_PED_BLACKBOARD_BOOL( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x67D296BAB670D188, p0, p1 ) != 0; } // call 0x144BEA6A0
	inline float _GET_PED_BLACKBOARD_FLOAT( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xEE704BA1A91A72B2, p0, p1 ); } // call 0x144BEA640
	inline int _GET_PED_BLACKBOARD_HASH( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x4406F5C340A186E4, p0, p1 ); } // call 0x144BEA5D0
	inline int _0xEA39920003C072AF( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xEA39920003C072AF, p0, p1 ); } // call 0x144BEA570
	inline bool GET_PED_BLACKBOARD_SCRIPT_BOOL( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6D246732B6ED201B, p0, p1 ) != 0; } // call 0x144BEA510
	inline float GET_PED_BLACKBOARD_SCRIPT_FLOAT( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xBACEE1485D602FF2, p0, p1 ); } // call 0x144BEA4A0
	inline int _0x6816C417B7191100( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6816C417B7191100, p0, p1 ); } // call 0x144BEA430
	inline int GET_PED_BLACKBOARD_SCRIPT_INT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x67070F9848E46E4C, p0, p1 ); } // call 0x144BEA3D0
	inline int _0x4DDFB6DC7BD01457( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x4DDFB6DC7BD01457, p0, p1 ); } // call 0x144BEA360
	inline Vec3 GET_PED_BONE_COORDS( const Guid & p0, int p1, const Vec3 & p2 ) { return call::Invoke<Vec3>( 0xBF1794B1E83F8039, p0, p1, p2 ); } // call 0x144BEA2A0
	inline int GET_PED_BONE_INDEX( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x41A551CEC0BD72F7, p0, p1 ); } // call 0x144BEA240
	inline int _GET_PED_BRAWLING_STYLE( const Guid & p0 ) { return call::Invoke<int>( 0xBBA013AE1394A641, p0 ); } // call 0x144BEA210
	inline int GET_PED_CAUSE_OF_DEATH( const Guid & p0 ) { return call::Invoke<int>( 0x4D2D23A6E9001BD5, p0 ); } // call 0x144BEA1B0
	inline bool GET_PED_CONFIG_FLAG( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x376D4AEC811ACEE7, p0, p1 ) != 0; } // call 0x142145910
	inline int GET_PED_CROUCH_MOVEMENT( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x294D59B6750719B8, p0, p1 ); } // call 0x144BEA070
	inline bool GET_PED_CURRENT_MOVE_BLEND_RATIO( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0x2D3AC8F409FE9A1E, p0, p1, p2 ) != 0; } // call 0x144BE9FE0
	inline float _0x239BA7AE13BF1BFB( const Guid & p0 ) { return call::Invoke<float>( 0x239BA7AE13BF1BFB, p0 ); } // call 0x144BE9FA0
	inline int _GET_PED_DAMAGE_CLEANLINESS( const Guid & p0 ) { return call::Invoke<int>( 0x0174F4B57710012A, p0 ); } // call 0x144BE9F30
	inline float _0x5F561C8939A0B416( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x5F561C8939A0B416, p0, p1 ); } // call 0x144BE9F10
	inline float _0x14F8F79AA4FE3262( const Guid & p0 ) { return call::Invoke<float>( 0x14F8F79AA4FE3262, p0 ); } // call 0x144BE9EF0
	inline float _0xE9FD50E9639E69CC( const Guid & p0 ) { return call::Invoke<float>( 0xE9FD50E9639E69CC, p0 ); } // call 0x144BE9EB0
	inline int _0xBC408BA01CA9B0AA( const Guid & p0 ) { return call::Invoke<int>( 0xBC408BA01CA9B0AA, p0 ); } // call 0x144BE9E70
	inline float _0xB91B80B6976DC1F1( const Guid & p0 ) { return call::Invoke<float>( 0xB91B80B6976DC1F1, p0 ); } // call 0x144BE9E20
	inline bool _0x25561F473062A7F5( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x25561F473062A7F5, p0, p1 ) != 0; } // call 0x144BE9DC0
	inline bool _0xA037B6BDB9712179( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA037B6BDB9712179, p0, p1 ) != 0; } // call 0x144BE9D60
	inline int _GET_PED_GRAPPLE_STYLE( const Guid & p0 ) { return call::Invoke<int>( 0xF0290C1C8AC4EA52, p0 ); } // call 0x144BE9C70
	inline int GET_PED_GRAPPLE_STATE( const Guid & p0 ) { return call::Invoke<int>( 0x68E5597FDCEE0EA2, p0 ); } // call 0x144BE9B80
	inline Guid _GET_PED_GRAPPLER( const Guid & p0 ) { return call::Invoke<Guid>( 0x9DD62CE82F48514A, p0 ); } // call 0x142145860
	inline Guid GET_PED_GROUP_INDEX( const Guid & p0 ) { return call::Invoke<Guid>( 0x4B18598A0E9D1ECC, p0 ); } // call 0x145E8F3B0
	inline bool _0x80307B0A1C8EFD21( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x80307B0A1C8EFD21, p0, p1 ) != 0; } // call 0x144BE9B30
	inline bool _0x9B018BA07C9BDEA3( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x9B018BA07C9BDEA3, p0, p1 ) != 0; } // call 0x144BE9AE0
	inline bool _0x8576510E08CD8533( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x8576510E08CD8533, p0, p1, p2 ) != 0; } // call 0x144BE9A90
	inline bool _GET_PED_HAS_INTERACTED_WITH_PLAYER( const Guid & p0, int p1, int p2, int p3 ) { return call::Invoke<int>( 0xBB4954CB6B81BC0A, p0, p1, p2, p3 ) != 0; } // call 0x142145800
	inline bool _GET_PED_HAS_SIMPLE_PLAYER_MEMORY_CHANGED( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x90E268493C66A2C6, p0, p1, p2 ) != 0; } // call 0x1421457B0
	inline float _0x69E888B9B88DD7CB( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x69E888B9B88DD7CB, p0, p1 ); } // call 0x144BE9A70
	inline int _0x7B4746AD264EF619( const Guid & p0 ) { return call::Invoke<int>( 0x7B4746AD264EF619, p0 ); } // call 0x144BE9A50
	inline float _GET_PED_HEIGHT( const Guid & p0 ) { return call::Invoke<float>( 0x8DEE048BE2B6E330, p0 ); } // call 0x145E8F3A0
	inline int _GET_PED_INTERACTION_PERSONALITY( const Guid & p0 ) { return call::Invoke<int>( 0x4507736D2852C381, p0 ); } // call 0x142145770
	inline bool GET_PED_IS_BEING_GRAPPLED( const Guid & p0 ) { return call::Invoke<int>( 0x4A74FBEAC42030DA, p0 ) != 0; } // call 0x144BE9A10
	inline bool GET_PED_IS_DOING_COMBAT_ROLL( const Guid & p0 ) { return call::Invoke<int>( 0x1106790C0F3A8B35, p0 ) != 0; } // call 0x142145730
	inline Guid _0x73E621B80D6D9247( const Guid & p0 ) { return call::Invoke<Guid>( 0x73E621B80D6D9247, p0 ); } // call 0x144BE9980
	inline bool GET_PED_IS_GRAPPLING( const Guid & p0 ) { return call::Invoke<int>( 0xEE449C98F1661C40, p0 ) != 0; } // call 0x1421456D0
	inline bool _0xCA018921C3D2107A( const Guid & p0 ) { return call::Invoke<int>( 0xCA018921C3D2107A, p0 ) != 0; } // call 0x145876EA0
	inline Guid _0x1A1EA23ED253F291( const Guid & p0, void * p1 ) { return call::Invoke<Guid>( 0x1A1EA23ED253F291, p0, p1 ); } // call 0x140350170
	inline Guid _GET_PED_LAST_DROPPED_HAT( const Guid & p0 ) { return call::Invoke<Guid>( 0x625203BDE08EB185, p0 ); } // call 0x144BE9760
	inline void * _0xF70DA920004908BA( const Guid & p0 ) { return call::Invoke<void *>( 0xF70DA920004908BA, p0 ); } // call 0x142145610
	inline float VI_GET_PED_VITAL_MAX( const Guid & p0, int p1 ) { return call::Invoke<float>( 0x9B2B5774602469A3, p0, p1 ); } // call 0x144BE9730
	inline int _0xD02624B2F79FC723( const Guid & p0 ) { return call::Invoke<int>( 0xD02624B2F79FC723, p0 ); } // call 0x144BE9710
	inline int GET_PED_MAX_HEALTH( const Guid & p0 ) { return call::Invoke<int>( 0x17CDB10CB8FF5BE9, p0 ); } // call 0x145E8F380
	inline float _GET_PED_MAX_STAMINA( const Guid & p0 ) { return call::Invoke<float>( 0x49EC11AA34BD501D, p0 ); } // call 0x144BE96B0
	inline int _0xC70D608404473FE8( const Guid & p0 ) { return call::Invoke<int>( 0xC70D608404473FE8, p0 ); } // call 0x1421455E0
	inline int GET_PED_MONEY( const Guid & p0 ) { return call::Invoke<int>( 0x45784518C096EBA4, p0 ); } // call 0x144BE9680
	inline int GET_PED_PARACHUTE_STATE( const Guid & p0 ) { return call::Invoke<int>( 0x833686498630267D, p0 ); } // call 0x142145540
	inline int _0xD7A983AE08CAD2D6( const Guid & p0 ) { return call::Invoke<int>( 0xD7A983AE08CAD2D6, p0 ); } // call 0x1413DF7B0
	inline int _0x0A6AED2813CDC146( const Guid & p0 ) { return call::Invoke<int>( 0x0A6AED2813CDC146, p0 ); } // call 0x142145500
	inline int GET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH( const Guid & p0 ) { return call::Invoke<int>( 0xE84E1C71BD022F0F, p0 ); } // call 0x144BE9630
	inline int GET_PED_RELATIONSHIP_GROUP_HASH( const Guid & p0 ) { return call::Invoke<int>( 0x9D26A0FB82422FB7, p0 ); } // call 0x1421454B0
	inline int _0xD2089D29DD0ED348( const Guid & p0 ) { return call::Invoke<int>( 0xD2089D29DD0ED348, p0 ); } // call 0x144BE9600
	inline int _0x8D4CF3094A393F5F( const Guid & p0 ) { return call::Invoke<int>( 0x8D4CF3094A393F5F, p0 ); } // call 0x142145460
	inline float _GET_PED_SEEING_RANGE( const Guid & p0 ) { return call::Invoke<float>( 0x9D606DF3D4562840, p0 ); } // call 0x144BE95C0
	inline Guid GET_PED_SOURCE_OF_DEATH( const Guid & p0 ) { return call::Invoke<Guid>( 0x147B8D736C3749B2, p0 ); } // call 0x144BE9540
	inline float _GET_PED_STAMINA( const Guid & p0 ) { return call::Invoke<float>( 0x76C5574A88A5E358, p0 ); } // call 0x145E8F300
	inline float _0x3EBFABE9D5A7677E( const Guid & p0 ) { return call::Invoke<float>( 0x3EBFABE9D5A7677E, p0 ); } // call 0x142145420
	inline int GET_PED_TIME_OF_DEATH( const Guid & p0 ) { return call::Invoke<int>( 0xCEE51675E1677E84, p0 ); } // call 0x144BE9500
	inline float GET_PED_TO_PLAYER_WEAPON_DAMAGE_MODIFIER( const Guid & p0 ) { return call::Invoke<float>( 0x6FC6758E4241EB7C, p0 ); } // call 0x145E8F2C0
	inline float _0x086F818A033CB95F( const Guid & p0 ) { return call::Invoke<float>( 0x086F818A033CB95F, p0 ); } // call 0x1421453E0
	inline float _0x25E96F6F9C85BA19( const Guid & p0 ) { return call::Invoke<float>( 0x25E96F6F9C85BA19, p0 ); } // call 0x145E8F270
	inline float _0x4C68AA237855126A( const Guid & p0 ) { return call::Invoke<float>( 0x4C68AA237855126A, p0 ); } // call 0x142145390
	inline float _0x0D0B08D30A857C71( const Guid & p0 ) { return call::Invoke<float>( 0x0D0B08D30A857C71, p0 ); } // call 0x145E8F230
	inline Guid GET_PEDS_JACKER( const Guid & p0 ) { return call::Invoke<Guid>( 0x93E1FB3064ED723C, p0 ); } // call 0x144BE94B0
	inline void * _0xDA5A36CE85898F68( int p0 ) { return call::Invoke<void *>( 0xDA5A36CE85898F68, p0 ); } // call 0x144BE9490
	inline Guid _GET_PERSCHAR_INDEX_FROM_PED_INDEX( const Guid & p0 ) { return call::Invoke<Guid>( 0xC2AFEF69CD5E1C47, p0 ); } // call 0x1406AFCB0
	inline int VI_GET_PERSCHAR_CHARACTER_HASH( const Guid & p0 ) { return call::Invoke<int>( 0xE14D40F7F7B2B95D, p0 ); } // call 0x142145360
	inline float _0x48DD2B067C5F1F11( const Guid & p0 ) { return call::Invoke<float>( 0x48DD2B067C5F1F11, p0 ); } // call 0x144BE9450
	inline void * _0x3879AA499D7513C7( int p0 ) { return call::Invoke<void *>( 0x3879AA499D7513C7, p0 ); } // call 0x144BE9430
	inline void * _GET_PERSCHAR_MODEL_NAME( int p0 ) { return call::Invoke<void *>( 0x39FE8C2E5FF208F9, p0 ); } // call 0x145887170
	inline int _0x45651669594B90BA( int p0 ) { return call::Invoke<int>( 0x45651669594B90BA, p0 ); } // call 0x145E8F210
	inline int _GET_PERSCHAR_OUTFIT( int p0 ) { return call::Invoke<int>( 0x8213FCAC2369AA2B, p0 ); } // call 0x144BE9410
	inline Guid _GET_PERSCHAR_PED_INDEX( const Guid & p0 ) { return call::Invoke<Guid>( 0x9351E011CE38F58E, p0 ); } // call 0x140445590
	inline Guid _0x637CD35DA1190333( const Guid & p0 ) { return call::Invoke<Guid>( 0x637CD35DA1190333, p0 ); } // call 0x145E8F1C0
	inline int _0x71BFC8A6314BF498( int p0 ) { return call::Invoke<int>( 0x71BFC8A6314BF498, p0 ); } // call 0x1421452E0
	inline int _0x383FE10E9DA2DA5C( int p0 ) { return call::Invoke<int>( 0x383FE10E9DA2DA5C, p0 ); } // call 0x144BE93F0
	inline Guid _0x082EBA7007218EAB( const Guid & p0 ) { return call::Invoke<Guid>( 0x082EBA7007218EAB, p0 ); } // call 0x144BE9380
	inline void _0xDECA532CA1D5FD7E( int p0 ) { call::InvokeVoid( 0xDECA532CA1D5FD7E, p0 ); } // call 0x144BE92E0
	inline bool _0xEC17EE9CC45CD0F3( const Guid & p0, void * p1, bool p2 ) { return call::Invoke<int>( 0xEC17EE9CC45CD0F3, p0, p1, p2 ) != 0; } // call 0x144BE9210
	inline Guid _0xEF631C3EEEA7FB66( const Guid & p0, float p1 ) { return call::Invoke<Guid>( 0xEF631C3EEEA7FB66, p0, p1 ); } // call 0x1421451C0
	inline Guid _0x23E1FA79050558B9() { return call::Invoke<Guid>( 0x23E1FA79050558B9 ); } // call 0x144BE9180
	inline Guid _0x3F087225A764EE54( bool p0, bool p1 ) { return call::Invoke<Guid>( 0x3F087225A764EE54, p0, p1 ); } // call 0x144BE9110
	inline int GET_RELATIONSHIP_BETWEEN_PEDS( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xF1508EDE145A52C5, p0, p1, p2 ); } // call 0x142145170
	inline int _0x21C0E8FEBFE08354( const Guid & p0 ) { return call::Invoke<int>( 0x21C0E8FEBFE08354, p0 ); } // call 0x142145130
	inline bool GET_SAFE_COORD_FOR_PED( const Guid & p0, bool p1, void * p2, int p3 ) { return call::Invoke<int>( 0x75BE663549E37178, p0, p1, p2, p3 ) != 0; } // call 0x144BE9040
	inline bool _0x50D6F38557EDF141( const Guid & p0 ) { return call::Invoke<int>( 0x50D6F38557EDF141, p0 ) != 0; } // call 0x144BE8FF0
	inline int _0xCBF4A825090C5505( const Guid & p0 ) { return call::Invoke<int>( 0xCBF4A825090C5505, p0 ); } // call 0x144BE8FC0
	inline int _0x36D5CFBB96879B6A( const Guid & p0 ) { return call::Invoke<int>( 0x36D5CFBB96879B6A, p0 ); } // call 0x144BE8F80
	inline bool _0x11246020E3745561( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x11246020E3745561, p0, p1 ) != 0; } // call 0x144BE8F10
	inline Guid _0x55F1D23C9ED49CB5( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x55F1D23C9ED49CB5, p0, p1 ); } // call 0x144BE8DF0
	inline int _0x5026F2526045E63E( const Guid & p0 ) { return call::Invoke<int>( 0x5026F2526045E63E, p0 ); } // call 0x144BE8DB0
	inline int GET_SEAT_PED_IS_TRYING_TO_ENTER( const Guid & p0 ) { return call::Invoke<int>( 0x29BE432D90B37A53, p0 ); } // call 0x144BE8D40
	inline bool _0xFDAB495C21F6C315( const Guid & p0, int p1, float p2 ) { return call::Invoke<int>( 0xFDAB495C21F6C315, p0, p1, p2 ) != 0; } // call 0x144BE8CB0
	inline float _GET_STAMINA_DEPLETION_MULTIPLIER( const Guid & p0 ) { return call::Invoke<float>( 0xA65F76A47DA0922A, p0 ); } // call 0x144BE8C40
	inline float _GET_STAMINA_RECHARGE_MULTIPLIER( const Guid & p0 ) { return call::Invoke<float>( 0x09CB540F1897814D, p0 ); } // call 0x144BE8BD0
	inline float _0xF377EDDFD1720842( const Guid & p0, int p1 ) { return call::Invoke<float>( 0xF377EDDFD1720842, p0, p1 ); } // call 0x144BE8BB0
	inline int _0x722A762503ED00B8( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x722A762503ED00B8, p0, p1 ); } // call 0x144BE8B60
	inline void _0xECDECAA4EBA97F19( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xECDECAA4EBA97F19, p0, p1, p2 ); } // call 0x144BE8B40
	inline void _0xBA8FE47081B718C3( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xBA8FE47081B718C3, p0, p1, p2 ); } // call 0x144BE8AF0
	inline bool _0xB35BDC5ED8786CF9( const Guid & p0 ) { return call::Invoke<int>( 0xB35BDC5ED8786CF9, p0 ) != 0; } // call 0x1421450E0
	inline bool _0xA82B4234B92EEF97( const Guid & p0, void * p1, void * p2, int p3, float p4 ) { return call::Invoke<int>( 0xA82B4234B92EEF97, p0, p1, p2, p3, p4 ) != 0; } // call 0x140350170
	inline bool _HAS_PED_EMOTIONAL_PRESET_LOADED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xD96A260621C6FB4D, p0, p1 ) != 0; } // call 0x144BE8A10
	inline bool HAS_MOTION_TYPE_ASSET_LOADED( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x5E332FCB7AB4364E, p0, p1 ) != 0; } // call 0x144BE8930
	inline bool _0x57EBCFE1329660B8( const Guid & p0 ) { return call::Invoke<int>( 0x57EBCFE1329660B8, p0 ) != 0; } // call 0x144BE8900
	inline bool _HAS_PED_BEEN_SHOVED_RECENTLY( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x9EC01035D60317DA, p0, p1 ) != 0; } // call 0x144BE8860
	inline bool _HAS_PED_SHOT_RECENTLY( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x94781DCF48244D67, p0, p1 ) != 0; } // call 0x144BE8810
	inline bool _0x04446F6A2A65B4B4( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x04446F6A2A65B4B4, p0, p1 ) != 0; } // call 0x144BE87A0
	inline float _GET_PED_DRUNKNESS( const Guid & p0 ) { return call::Invoke<float>( 0xB965429790489BBD, p0 ); } // call 0x145E8F180
	inline bool _0xD9AFB32292EBFD3B( const Guid & p0 ) { return call::Invoke<int>( 0xD9AFB32292EBFD3B, p0 ) != 0; } // call 0x144BE8760
	inline void EXPLODE_PED_HEAD( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5C72F0C5D2FA312C, p0, p1 ); } // call 0x144BE85F0
	inline void INSTANTLY_FILL_PED_POPULATION() { call::InvokeVoid( 0xF06B837EB8A6338C ); } // call 0x1459A1450
	inline void _0x0B8F0D65765931F0( int p0 ) { call::InvokeVoid( 0x0B8F0D65765931F0, p0 ); } // call 0x144BE85B0
	inline void _0x72B00F2F7F2ACB0B( int p0 ) { call::InvokeVoid( 0x72B00F2F7F2ACB0B, p0 ); } // call 0x144BE8580
	inline bool _0xA5A0127C4208D043( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xA5A0127C4208D043, p0, p1 ) != 0; } // call 0x144BE84E0
	inline bool _0x941D764977A4B9B6( int p0 ) { return call::Invoke<int>( 0x941D764977A4B9B6, p0 ) != 0; } // call 0x144BE84C0
	inline bool _0xDC5C6EEADB8B5D41( int p0 ) { return call::Invoke<int>( 0xDC5C6EEADB8B5D41, p0 ) != 0; } // call 0x144BE84A0
	inline bool _0x388DC74CB5038D77( const Guid & p0 ) { return call::Invoke<int>( 0x388DC74CB5038D77, p0 ) != 0; } // call 0x144BE8430
	inline bool IS_ANY_HOSTILE_PED_NEAR_POINT( const Guid & p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0x4DAD90609788D24D, p0, p1, p2 ) != 0; } // call 0x144BE8310
	inline bool _IS_ANIMAL_SKINNED( const Guid & p0 ) { return call::Invoke<int>( 0xE63EAC6E775AA9B4, p0 ) != 0; } // call 0x144BE8300
	inline bool IS_CONTROL_JUST_PRESSED( int p0, int p1 ) { return call::Invoke<int>( 0xE224B6D0A7FBE8EF, p0, p1 ) != 0; } // call 0x144BE8280
	inline bool IS_CONTROL_JUST_RELEASED( int p0, int p1 ) { return call::Invoke<int>( 0x62C7BE19AF06BFDA, p0, p1 ) != 0; } // call 0x144BE8200
	inline bool IS_CONTROL_PRESSED( int p0, int p1 ) { return call::Invoke<int>( 0x6A8DA5B50C5DE432, p0, p1 ) != 0; } // call 0x140B1AFB0
	inline bool IS_CONTROL_RELEASED( int p0, int p1 ) { return call::Invoke<int>( 0x0C7788229B711C18, p0, p1 ) != 0; } // call 0x144BE8180
	inline bool IS_CONVERSATION_PED_DEAD( const Guid & p0 ) { return call::Invoke<int>( 0x97604F3347D5F23A, p0 ) != 0; } // call 0x144BE8170
	inline bool _0x948B09AA2AC2853C( int p0 ) { return call::Invoke<int>( 0x948B09AA2AC2853C, p0 ) != 0; } // call 0x1421450B0
	inline bool _0x3FC6097E26843D85( const Guid & p0, void * p1, void * p2, int p3, int p4 ) { return call::Invoke<int>( 0x3FC6097E26843D85, p0, p1, p2, p3, p4 ) != 0; } // call 0x144BE8140
	inline bool _0x8DB981B67C2A6B29( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x8DB981B67C2A6B29, p0, p1, p2 ) != 0; } // call 0x144BE8120
	inline bool IS_INSTANTLY_FILL_PED_POPULATION_FINISHED() { return call::Invoke<int>( 0x01333AB0F11C0F28 ) != 0; } // call 0x144BE8110
	inline int _0x4B0F7F64F0F68A14( const Guid & p0 ) { return call::Invoke<int>( 0x4B0F7F64F0F68A14, p0 ); } // inline, always 0
	inline bool IS_LOOK_INVERTED() { return call::Invoke<int>( 0xED7FFEF28849EDAC ) != 0; } // call 0x144BE80E0
	inline bool _0xA0CB60782A68AC03() { return call::Invoke<int>( 0xA0CB60782A68AC03 ) != 0; } // call 0x1436E89E0
	inline bool _0x20FE5344A5BD5052( const Guid & p0 ) { return call::Invoke<int>( 0x20FE5344A5BD5052, p0 ) != 0; } // call 0x144BE80D0
	inline bool IS_NAVMESH_LOADED_IN_AREA( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xC06F9D5A07EC3819, p0, p1 ) != 0; } // call 0x144BE80A0
	inline bool IS_PED_A_PLAYER( const Guid & p0 ) { return call::Invoke<int>( 0x73934974EDACB3CB, p0 ) != 0; } // call 0x142145070
	inline bool VI_IS_PED_USABLE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2E7315027B8AAD03, p0, p1 ) != 0; } // call 0x140437210
	inline int IS_PED_AIMING_FROM_COVER() { return call::Invoke<int>( 0x95CCFF1AC6674ED8 ); } // inline, always 0
	inline bool _0x4A3021953243129D( const Guid & p0 ) { return call::Invoke<int>( 0x4A3021953243129D, p0 ) != 0; } // call 0x144BE8050
	inline bool IS_PED_BEING_JACKED( const Guid & p0 ) { return call::Invoke<int>( 0x20E676EC65B6801D, p0 ) != 0; } // call 0x142145040
	inline bool IS_PED_BEING_STEALTH_KILLED( const Guid & p0 ) { return call::Invoke<int>( 0x2163A20D79C4DC10, p0 ) != 0; } // call 0x144BE8030
	inline bool IS_PED_BEING_STUNNED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x4BEC7117B045331C, p0, p1 ) != 0; } // call 0x144BE7EE0
	inline bool IS_PED_CARRYING_SOMETHING( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x77EB5C9408E69D2F, p0, p1 ) != 0; } // call 0x142144FD0
	inline bool _IS_PED_CLIMBING_LADDER( const Guid & p0 ) { return call::Invoke<int>( 0x4972AD4AA69BCBDB, p0 ) != 0; } // call 0x142144FA0
	inline bool IS_PED_CLIMBING( const Guid & p0 ) { return call::Invoke<int>( 0xB74019DCAC1734B0, p0 ) != 0; } // call 0x142144F70
	inline int _IS_PED_COWERING( const Guid & p0 ) { return call::Invoke<int>( 0x0A8FE2EB4F79373F, p0 ); } // inline, always 0
	inline bool IS_PED_DEAD_OR_DYING( const Guid & p0 ) { return call::Invoke<int>( 0x7736AFC7CCE82124, p0 ) != 0; } // call 0x142144F30
	inline bool IS_PED_DIVING( const Guid & p0 ) { return call::Invoke<int>( 0x901064EEAAD847DB, p0 ) != 0; } // call 0x142144F00
	inline bool IS_PED_DOING_DRIVEBY( const Guid & p0 ) { return call::Invoke<int>( 0xE4070D404D3F7933, p0 ) != 0; } // call 0x144BE7E70
	inline int _0xD694CD2B5ED980B4( const Guid & p0 ) { return call::Invoke<int>( 0xD694CD2B5ED980B4, p0 ); } // inline, always 0
	inline bool _0x8056C6514B649B62( const Guid & p0 ) { return call::Invoke<int>( 0x8056C6514B649B62, p0 ) != 0; } // call 0x142144EC0
	inline bool IS_PED_DUCKING( const Guid & p0 ) { return call::Invoke<int>( 0x4A3A181499F79EF6, p0 ) != 0; } // call 0x144BE7E30
	inline bool _IS_PED_DRUNK( const Guid & p0 ) { return call::Invoke<int>( 0x10E774DDAF0EDB19, p0 ) != 0; } // call 0x142144E80
	inline bool IS_PED_EVASIVE_DIVING( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x91EFA767BEB9BE3D, p0, p1 ) != 0; } // call 0x144BE7D70
	inline bool IS_PED_FACING_PED( const Guid & p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0xF5ABA55C28E9B624, p0, p1, p2 ) != 0; } // call 0x144BE7BE0
	inline bool IS_PED_FALLING_OVER( const Guid & p0 ) { return call::Invoke<int>( 0x79213F09C1A6D2FB, p0 ) != 0; } // call 0x142144E70
	inline bool IS_PED_FALLING( const Guid & p0 ) { return call::Invoke<int>( 0x0E3B205C046D5EFD, p0 ) != 0; } // call 0x142144E40
	inline bool IS_PED_FATALLY_INJURED( const Guid & p0 ) { return call::Invoke<int>( 0xA912A57F27C6BAF8, p0 ) != 0; } // call 0x142144E00
	inline bool IS_PED_FLEEING( const Guid & p0 ) { return call::Invoke<int>( 0xC7E07B7D44331FF4, p0 ) != 0; } // call 0x142144D90
	inline bool _0x4983A0AA5394A213( const Guid & p0 ) { return call::Invoke<int>( 0x4983A0AA5394A213, p0 ) != 0; } // call 0x144BE7BC0
	inline int IS_PED_GOING_INTO_COVER( const Guid & p0 ) { return call::Invoke<int>( 0xC81A652A609A243A, p0 ); } // inline, always 0
	inline bool _0xDC00F71BFBAAAB90( const Guid & p0 ) { return call::Invoke<int>( 0xDC00F71BFBAAAB90, p0 ) != 0; } // call 0x144BE7B90
	inline bool IS_PED_GROUP_LEADER( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xF3E3D5CA78749769, p0, p1 ) != 0; } // call 0x144BE7B40
	inline bool IS_PED_GROUP_MEMBER( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0xCB98EE6E644FE1C7, p0, p1, p2 ) != 0; } // call 0x144BE7A90
	inline bool IS_PED_HEADING_TOWARDS_POSITION( const Guid & p0, const Vec3 & p1, float p2 ) { return call::Invoke<int>( 0x8346923F030C85BA, p0, p1, p2 ) != 0; } // call 0x144BE77F0
	inline bool _0xD90C8057DCE6B7D1( const Guid & p0 ) { return call::Invoke<int>( 0xD90C8057DCE6B7D1, p0 ) != 0; } // call 0x142144D70
	inline bool IS_PED_HUMAN( const Guid & p0 ) { return call::Invoke<int>( 0x566D8862467FF9E2, p0 ) != 0; } // call 0x142144D20
	inline bool IS_PED_IN_GROUP( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2B53008BA76E353A, p0, p1 ) != 0; } // call 0x144BE7780
	inline bool IS_PED_IN_MELEE_COMBAT( const Guid & p0 ) { return call::Invoke<int>( 0xE152AEA6B1DF64D3, p0 ) != 0; } // call 0x142144CD0
	inline bool _IS_PED_IN_NAVIGABLE_WATER( const Guid & p0 ) { return call::Invoke<int>( 0xE6F8F3C623772F98, p0 ) != 0; } // call 0x145E8F150
	inline bool IS_PED_IN_PARACHUTE_FREE_FALL( const Guid & p0 ) { return call::Invoke<int>( 0xF0E3EDFF82317425, p0 ) != 0; } // call 0x142144CC0
	inline bool _IS_PED_IN_POINT( const Guid & p0, const Guid & p1, float p2, int p3 ) { return call::Invoke<int>( 0xAF04EE80F87F8954, p0, p1, p2, p3 ) != 0; } // call 0x144BE76A0
	inline bool _IS_PED_INTIMIDATED( const Guid & p0 ) { return call::Invoke<int>( 0x47C1D415A88864AA, p0 ) != 0; } // call 0x145E8F0E0
	inline bool IS_PED_INVESTIGATING( const Guid & p0 ) { return call::Invoke<int>( 0xADB747C08A7C562C, p0 ) != 0; } // call 0x142144C50
	inline bool IS_PED_JACKING( const Guid & p0 ) { return call::Invoke<int>( 0xE2049E25B51B006E, p0 ) != 0; } // call 0x142144C20
	inline bool IS_PED_JUMPING( const Guid & p0 ) { return call::Invoke<int>( 0xFF5F4068312543A6, p0 ) != 0; } // call 0x144BE7660
	inline bool _0x809AA2B646E54C41( const Guid & p0 ) { return call::Invoke<int>( 0x809AA2B646E54C41, p0 ) != 0; } // call 0x145E8F0B0
	inline bool _IS_PED_LEADING_ANY_GROUP( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x185F1F0E6E889F30, p0, p1 ) != 0; } // call 0x144BE75B0
	inline bool _0xDD4463DDB0170BA1( const Guid & p0 ) { return call::Invoke<int>( 0xDD4463DDB0170BA1, p0 ) != 0; } // call 0x144BE7570
	inline bool IS_PED_MALE( const Guid & p0 ) { return call::Invoke<int>( 0x8B7745B99260A055, p0 ) != 0; } // call 0x142144BF0
	inline bool _0x103436A0113B31BA( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x103436A0113B31BA, p0, p1 ) != 0; } // call 0x144BE7530
	inline bool IS_PED_MODEL( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xCA75A408362AA4E5, p0, p1 ) != 0; } // call 0x144BE74D0
	inline bool IS_PED_ON_ANY_BIKE( const Guid & p0 ) { return call::Invoke<int>( 0x94C74948338D2A83, p0 ) != 0; } // call 0x142144BA0
	inline bool IS_PED_ON_FOOT( const Guid & p0 ) { return call::Invoke<int>( 0x4C80A64DFE011982, p0 ) != 0; } // call 0x142144AF0
	inline bool IS_PED_PERFORMING_MELEE_ACTION( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x0667F0282335E6E2, p0, p1, p2 ) != 0; } // call 0x144BE73C0
	inline bool _0x379EC409C764E2E7( const Guid & p0 ) { return call::Invoke<int>( 0x379EC409C764E2E7, p0 ) != 0; } // call 0x144BE7370
	inline bool IS_PED_RAGDOLL( const Guid & p0 ) { return call::Invoke<int>( 0xA7E3A4AAB81B1688, p0 ) != 0; } // call 0x142144A90
	inline bool _0xE635BEA1F614CD7F( const Guid & p0 ) { return call::Invoke<int>( 0xE635BEA1F614CD7F, p0 ) != 0; } // call 0x144BE72C0
	inline bool IS_PED_READY_TO_RENDER( const Guid & p0 ) { return call::Invoke<int>( 0x273014C35F437051, p0 ) != 0; } // call 0x144BE7270
	inline bool IS_PED_RELOADING( const Guid & p0 ) { return call::Invoke<int>( 0x739BA6AEDB4EFF39, p0 ) != 0; } // call 0x142144A40
	inline bool _0x0743EC0CBF36EAA5( const Guid & p0 ) { return call::Invoke<int>( 0x0743EC0CBF36EAA5, p0 ) != 0; } // call 0x144BE71C0
	inline bool IS_PED_RESPONDING_TO_EVENT( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x8A378F979DA488B2, p0, p1 ) != 0; } // call 0x144BE7180
	inline bool IS_PED_RESPONDING_TO_THREAT( const Guid & p0 ) { return call::Invoke<int>( 0xBCC0D32988ADA440, p0 ) != 0; } // call 0x14150B3A0
	inline bool _0x10D1FB2EFD7EC52E( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x10D1FB2EFD7EC52E, p0, p1 ) != 0; } // call 0x1421449E0
	inline bool _0x5342057DE5A227FD( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x5342057DE5A227FD, p0, p1 ) != 0; } // call 0x144BE7120
	inline bool IS_PED_RUNNING_MELEE_TASK( const Guid & p0 ) { return call::Invoke<int>( 0x72CA8A3B6BECD283, p0 ) != 0; } // call 0x1421449B0
	inline bool IS_PED_RUNNING_MOBILE_PHONE_TASK( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x7D0DA88AD501AD08, p0, p1 ) != 0; } // call 0x142144990
	inline bool IS_PED_SHOOTING( const Guid & p0 ) { return call::Invoke<int>( 0x32F80E5ECB9E97D7, p0 ) != 0; } // call 0x142144960
	inline bool IS_PED_STOPPED( const Guid & p0 ) { return call::Invoke<int>( 0x0B475DEBACF6BB09, p0 ) != 0; } // call 0x142144950
	inline bool IS_PED_SWIMMING_UNDER_WATER( const Guid & p0 ) { return call::Invoke<int>( 0xAC66D0CB3FDB7965, p0 ) != 0; } // call 0x142144910
	inline bool IS_PED_SWIMMING( const Guid & p0 ) { return call::Invoke<int>( 0xED6A4B3D621CD89C, p0 ) != 0; } // call 0x1421448F0
	inline bool _0x15E6BC7F1F299128( const Guid & p0 ) { return call::Invoke<int>( 0x15E6BC7F1F299128, p0 ) != 0; } // call 0x144BE7040
	inline bool _0x85BB783A449A3082( const Guid & p0, void * p1, void * p2, int p3 ) { return call::Invoke<int>( 0x85BB783A449A3082, p0, p1, p2, p3 ) != 0; } // call 0x140350170
	inline bool IS_PED_USING_ACTION_MODE( const Guid & p0 ) { return call::Invoke<int>( 0x2F7A08BAFF18CB97, p0 ) != 0; } // call 0x144BE6E30
	inline bool IS_PED_VAULTING( const Guid & p0 ) { return call::Invoke<int>( 0x0A8CF4A1EE838F2E, p0 ) != 0; } // call 0x140FC4250
	inline bool _IS_PED_VISIBILITY_TRACKED( const Guid & p0 ) { return call::Invoke<int>( 0x17786714AEFDCF83, p0 ) != 0; } // call 0x144BE6DF0
	inline bool _IS_PED_USING_ACTION_MODE_2( const Guid & p0 ) { return call::Invoke<int>( 0x518ED3FC144DF729, p0 ) != 0; } // call 0x144BE6DB0
	inline bool _IS_PERSISTENT_CHARACTER_DEAD( const Guid & p0 ) { return call::Invoke<int>( 0x59F8BD2814674C73, p0 ) != 0; } // call 0x145E8F070
	inline bool _0xCD0642905E055F22( int p0 ) { return call::Invoke<int>( 0xCD0642905E055F22, p0 ) != 0; } // call 0x144BE6D70
	inline bool _0x16DF3E8BC4D96160( int p0 ) { return call::Invoke<int>( 0x16DF3E8BC4D96160, p0 ) != 0; } // call 0x144BE6D40
	inline bool _0x39740738427EBD93( const Guid & p0 ) { return call::Invoke<int>( 0x39740738427EBD93, p0 ) != 0; } // call 0x144BE6D00
	inline bool _IS_PERSISTENT_CHARACTER_VALID( const Guid & p0 ) { return call::Invoke<int>( 0x6ECCAA0C7FF20C03, p0 ) != 0; } // call 0x1421448C0
	inline bool _0x6261B91049114534( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x6261B91049114534, p0, p1 ) != 0; } // call 0x141419310
	inline bool _0x65E43BCA5614451F( const Guid & p0 ) { return call::Invoke<int>( 0x65E43BCA5614451F, p0 ) != 0; } // call 0x144BE6CE0
	inline bool _0x3A69476C51AFF0C9( int p0 ) { return call::Invoke<int>( 0x3A69476C51AFF0C9, p0 ) != 0; } // call 0x144BE6CA0
	inline bool _IS_GUARD_PED_INVESTIGATING( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC0B8505228BC3BD6, p0, p1 ) != 0; } // call 0x141AACD30
	inline bool _0xC74F6C5C007FC0BC( int p0 ) { return call::Invoke<int>( 0xC74F6C5C007FC0BC, p0 ) != 0; } // call 0x144BE6CA0
	inline bool _0xC7365979F2453563( int p0 ) { return call::Invoke<int>( 0xC7365979F2453563, p0 ) != 0; } // call 0x144BE6C50
	inline bool _0x6048892F1BEB51B4( const Guid & p0 ) { return call::Invoke<int>( 0x6048892F1BEB51B4, p0 ) != 0; } // call 0x1421448A0
	inline bool _0xD9B76CBFB7A7D4EB( const Guid & p0 ) { return call::Invoke<int>( 0xD9B76CBFB7A7D4EB, p0 ) != 0; } // call 0x144BE6C20
	inline bool _0x6B0928717A6B6325( const Guid & p0 ) { return call::Invoke<int>( 0x6B0928717A6B6325, p0 ) != 0; } // call 0x142144870
	inline bool _0xC5A271146D698CDF( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC5A271146D698CDF, p0, p1 ) != 0; } // call 0x141523D60
	inline bool _0x36BEC24606253710( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x36BEC24606253710, p0, p1, p2 ) != 0; } // call 0x144BE6B20
	inline int IS_USING_KEYBOARD_AND_MOUSE() { return call::Invoke<int>( 0xD81D48E75A8E2B98 ); } // inline, always 0
	inline bool _0x03F6C255F1B3A65F( const Guid & p0 ) { return call::Invoke<int>( 0x03F6C255F1B3A65F, p0 ) != 0; } // call 0x144BE6AF0
	inline void KNOCK_OFF_PED_PROP( const Guid & p0, void * p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0xC99EA0B790287E95, p0, p1, p2, p3, p4 ); } // call 0x144BE69B0
	inline void _0x75136DAA2702537E( const Guid & p0 ) { call::InvokeVoid( 0x75136DAA2702537E, p0 ); } // call 0x144BE69A0
	inline bool _NAVMESH_CLEAR_REQUESTED_PATH( int p0 ) { return call::Invoke<int>( 0x00888BD299E44E1E, p0 ) != 0; } // call 0x144BE6980
	inline int NAVMESH_REQUEST_PATH( const Guid & p0, const Guid & p1, const Guid & p2, int p3 ) { return call::Invoke<int>( 0x5DBFBFC6CB70DEE3, p0, p1, p2, p3 ); } // call 0x144BE68D0
	inline int _NAVMESH_REQUESTED_PATH_NUM_WAYPOINTS( int p0 ) { return call::Invoke<int>( 0xF8FC2DD02B8F8DA1, p0 ); } // call 0x144BE68B0
	inline Guid _NAVMESH_REQUESTED_PATH_WAYPOINT_BY_INDEX( int p0, int p1 ) { return call::Invoke<Guid>( 0x51A93756BCF07CE6, p0, p1 ); } // call 0x144BE6880
	inline bool _NAVMESH_REQUESTED_PATH_WAYPOINTS_FOUND( int p0 ) { return call::Invoke<int>( 0xBEF1499677FF8891, p0 ) != 0; } // call 0x144BE6860
	inline int _NAVMESH_REQUESTED_PATH_WAYPOINTS_TERRAIN( int p0 ) { return call::Invoke<int>( 0x549D840509E30121, p0 ); } // call 0x144BE6840
	inline int _NAVMESH_REQUESTED_PATH_QUERY_STATUS( int p0 ) { return call::Invoke<int>( 0x11DD6E37C5F07D09, p0 ); } // call 0x144BE6820
	inline int _NAVMESH_ACTIVATE_SWAP( void * p0 ) { return call::Invoke<int>( 0x26DEA6ED83CCB00B, p0 ); } // call 0x144BE6810, always 1
	inline int _NAVMESH_DEACTIVATE_SWAP( void * p0 ) { return call::Invoke<int>( 0xFC4479F9AD84683D, p0 ); } // call 0x144BE6800, always 1
	inline bool _NAVMESH_IS_SWAP_ACTIVE( void * p0 ) { return call::Invoke<int>( 0xEA91A0BBA53F6BB3, p0 ) != 0; } // call 0x144BE67F0
	inline bool _0xD43C85B2C1B32EA3( void * p0, const Guid & p1 ) { return call::Invoke<int>( 0xD43C85B2C1B32EA3, p0, p1 ) != 0; } // call 0x144BE67C0
	inline void _0x89D1EBF498A64119( const Guid & p0 ) { call::InvokeVoid( 0x89D1EBF498A64119, p0 ); } // call 0x1457EFDD0
	inline void _0xF1F46645103A3998() { call::InvokeVoid( 0xF1F46645103A3998 ); } // call 0x144BE67B0
	inline void _0x42C4796C12979D28( int p0 ) { call::InvokeVoid( 0x42C4796C12979D28, p0 ); } // call 0x144BE6780
	inline void _0x5B6ECB8753541626( int p0 ) { call::InvokeVoid( 0x5B6ECB8753541626, p0 ); } // call 0x144BE6750
	inline void _0x418F643703392472( const Guid & p0 ) { call::InvokeVoid( 0x418F643703392472, p0 ); } // call 0x144BE6710
	inline void _0xE90E5163FC1F8EA4( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xE90E5163FC1F8EA4, p0, p1, p2 ); } // call 0x144BE6600
	inline void _0x192B8E7233431AB2( const Guid & p0, int p1 ) { call::InvokeVoid( 0x192B8E7233431AB2, p0, p1 ); } // call 0x144BE64F0
	inline bool _PED_APPLY_SPEECH_RELATIONSHIP( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x87B5595CE1FE8BFB, p0, p1 ) != 0; } // call 0x144BE64B0
	inline void _0xAEAA97FF9C8439D2( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAEAA97FF9C8439D2, p0, p1 ); } // call 0x144BE6440
	inline void _0x302FF9A2AA99315B( const Guid & p0, int p1 ) { call::InvokeVoid( 0x302FF9A2AA99315B, p0, p1 ); } // call 0x144BE6400
	inline void _PED_EMOTIONAL_PRESET_LOCO_MOTION( const Guid & p0, int p1, const Guid & p2, int p3, int p4 ) { call::InvokeVoid( 0xB74A8687554FAF25, p0, p1, p2, p3, p4 ); } // call 0x144BE62B0
	inline void _PED_CLEAR_LOCO_MOTION( const Guid & p0 ) { call::InvokeVoid( 0xD45080B26CA3091B, p0 ); } // call 0x144BE6270
	inline float _COMPUTE_PED_MOVE_BLEND_RATIO_FOR_MAX_SPEED( const Guid & p0, float p1 ) { return call::Invoke<float>( 0xF9862919B940D57E, p0, p1 ); } // call 0x144BE6210
	inline void _0xCA84E292EA0B8CD3( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xCA84E292EA0B8CD3, p0, p1, p2 ); } // call 0x144BE61C0
	inline void _0xFE37866B9CC07C4C( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFE37866B9CC07C4C, p0, p1 ); } // call 0x144BE6180
	inline void _PED_SET_SIMPLE_PLAYER_MEMORY( const Guid & p0, int p1 ) { call::InvokeVoid( 0xCBD9917D3B6B3895, p0, p1 ); } // call 0x144BE6140
	inline void _0xF686A9B23F1B97C5( const Guid & p0 ) { call::InvokeVoid( 0xF686A9B23F1B97C5, p0 ); } // call 0x1458BDCB0
	inline void _PED_REMOVE_SPEECH_RELATIONSHIP( const Guid & p0, int p1 ) { call::InvokeVoid( 0x21F60CB9D4B31E8F, p0, p1 ); } // call 0x144BE6100
	inline bool _PED_WAS_KILLED_BY_HEADSHOT( const Guid & p0 ) { return call::Invoke<int>( 0xCA87839BF9056B37, p0 ) != 0; } // call 0x144BE60B0
	inline void _0xFDDFBFA4BF97F79E( const Guid & p0 ) { call::InvokeVoid( 0xFDDFBFA4BF97F79E, p0 ); } // call 0x14594AFF0
	inline void _0x2C6092785D4E7007( const Guid & p0 ) { call::InvokeVoid( 0x2C6092785D4E7007, p0 ); } // call 0x144BE6080
	inline bool _0x47923DFE602C8727( const Guid & p0 ) { return call::Invoke<int>( 0x47923DFE602C8727, p0 ) != 0; } // call 0x144BE6010
	inline void PLAY_FACIAL_ANIM( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x5363FF121E19A357, p0, p1, p2 ); } // call 0x144BE5F00
	inline Guid _0x42FA75E5B4CCD887( void * p0 ) { return call::Invoke<Guid>( 0x42FA75E5B4CCD887, p0 ); } // call 0x144BE5EF0
	inline Guid _0x09A6B5209290F4AF( void * p0 ) { return call::Invoke<Guid>( 0x09A6B5209290F4AF, p0 ); } // call 0x144BE5EE0
	inline void _0x5CC0CC02DE7DCDBB() { call::InvokeVoid( 0x5CC0CC02DE7DCDBB ); } // call 0x144BE5ED0
	inline Guid _0xD067A1AF27B1112F( void * p0 ) { return call::Invoke<Guid>( 0xD067A1AF27B1112F, p0 ); } // call 0x144BE5EC0
	inline Guid _0x1BA2B3436D1E15B6() { return call::Invoke<Guid>( 0x1BA2B3436D1E15B6 ); } // call 0x144BE5E60
	inline int _0x3C60D2EF44883225() { return call::Invoke<int>( 0x3C60D2EF44883225 ); } // inline, always 0
	inline bool _0x5079DD0EC2ECD28B() { return call::Invoke<int>( 0x5079DD0EC2ECD28B ) != 0; } // call 0x144BE5E50
	inline bool _0x856018E0E00F1318() { return call::Invoke<int>( 0x856018E0E00F1318 ) != 0; } // call 0x144BE5E40
	inline bool _0xBAC8226ED3D4F272( void * p0 ) { return call::Invoke<int>( 0xBAC8226ED3D4F272, p0 ) != 0; } // call 0x144BE5E10
	inline bool _0x37CC393D1535153C( const Guid & p0 ) { return call::Invoke<int>( 0x37CC393D1535153C, p0 ) != 0; } // call 0x144BE5DE0
	inline void _0xC5F52DB2A1AC9E26() { call::InvokeVoid( 0xC5F52DB2A1AC9E26 ); } // call 0x144BE5DD0
	inline void _0x710D79102609B4E2( float p0 ) { call::InvokeVoid( 0x710D79102609B4E2, p0 ); } // call 0x144BE5DB0
	inline bool _0x306AFA331466B2DB() { return call::Invoke<int>( 0x306AFA331466B2DB ) != 0; } // call 0x144BE5DA0
	inline bool _0xCD6103EB2469194B() { return call::Invoke<int>( 0xCD6103EB2469194B ) != 0; } // call 0x144BE5D90
	inline void _0x5002B783FE5F3AED( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5002B783FE5F3AED, p0, p1 ); } // call 0x145E8F060
	inline void _0x516322E6F37A93FD( const Guid & p0, int p1 ) { call::InvokeVoid( 0x516322E6F37A93FD, p0, p1 ); } // call 0x144BE5D80
	inline Guid VI_GET_PERSISTENT_CHARACTER( int p0 ) { return call::Invoke<Guid>( 0xCFF4391AEED220A9, p0 ); } // call 0x144BE5C70
	inline void _0x5EBF4ADCC6B66A5A( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0x5EBF4ADCC6B66A5A, p0, p1, p2 ); } // call 0x140350170
	inline void _0x2769FFACB6A9A4A5( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x2769FFACB6A9A4A5, p0, p1, p2, p3 ); } // call 0x144BE5C20
	inline void _0xB31DFDF237EA0F9A( const Guid & p0, int p1, void * p2 ) { call::InvokeVoid( 0xB31DFDF237EA0F9A, p0, p1, p2 ); } // call 0x144BE5BA0
	inline bool _0x56F4844DF08DFD65( const Guid & p0, int p1, void * p2, int p3, void * p4 ) { return call::Invoke<int>( 0x56F4844DF08DFD65, p0, p1, p2, p3, p4 ) != 0; } // call 0x145750B40
	inline void _REMOVE_PED_EMOTIONAL_PRESET( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFE57DAA503C454E7, p0, p1 ); } // call 0x144BE5B40
	inline void _0xF3043095112DFF9F( const Guid & p0, void * p1, void * p2, int p3, int p4 ) { call::InvokeVoid( 0xF3043095112DFF9F, p0, p1, p2, p3, p4 ); } // call 0x144BE5A90
	inline void _0x30F42CC01F24E325( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x30F42CC01F24E325, p0, p1 ); } // call 0x141BED850
	inline void REMOVE_GROUP( const Guid & p0 ) { call::InvokeVoid( 0x89508FAC714D096F, p0 ); } // call 0x145E8EF70
	inline void _0x604D19A4CFF22B27( const Guid & p0 ) { call::InvokeVoid( 0x604D19A4CFF22B27, p0 ); } // call 0x144BE5A30
	inline void _0x8D7996B61B2A921B( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8D7996B61B2A921B, p0, p1 ); } // call 0x144BE5A20
	inline void _REMOVE_MOTION_TYPE_ASSET( int p0, const Guid & p1 ) { call::InvokeVoid( 0xBB6F93202184D4BE, p0, p1 ); } // call 0x144BE5970
	inline void _0x289C5B70BC28D030( int p0 ) { call::InvokeVoid( 0x289C5B70BC28D030, p0 ); } // call 0x144BE58D0
	inline void REMOVE_NAVMESH_BLOCKING_OBJECT( void * p0 ) { call::InvokeVoid( 0x6A6A83F1B9C66587, p0 ); } // call 0x144BE5890
	inline void _REMOVE_NAVMESH_BLOCKING_VOLUME( int p0 ) { call::InvokeVoid( 0x3846911DD3783C1E, p0 ); } // call 0x145A2C3E0
	inline void _0x85733301156C236F( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x85733301156C236F, p0, p1, p2 ); } // call 0x144BE5870
	inline void _REMOVE_PED_BLACKBOARD_BOOL( const Guid & p0, int p1 ) { call::InvokeVoid( 0xACC865CD59098413, p0, p1 ); } // call 0x144BE5810
	inline void _REMOVE_PED_BLACKBOARD_FLOAT( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE47FDF45BEEE761A, p0, p1 ); } // call 0x144BE57B0
	inline void _REMOVE_PED_BLACKBOARD_HASH( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBDEA986FF1E8C879, p0, p1 ); } // call 0x144BE57B0
	inline void _REMOVE_PED_BLACKBOARD_INT( const Guid & p0, int p1 ) { call::InvokeVoid( 0x587EC1987E48ABD7, p0, p1 ); } // call 0x144BE57B0
	inline void _0x8AC5E6383DD0BCAC( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8AC5E6383DD0BCAC, p0, p1 ); } // call 0x144BE5750
	inline void REMOVE_PED_FROM_GROUP( const Guid & p0 ) { call::InvokeVoid( 0x04EB943D128BFF80, p0 ); } // call 0x144BE5690
	inline void REMOVE_PED_FROM_MOUNT( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x3AE77C56ACC848DE, p0, p1, p2 ); } // call 0x144BE55B0
	inline void _0x6210BAEAC5E57E0E( const Guid & p0 ) { call::InvokeVoid( 0x6210BAEAC5E57E0E, p0 ); } // inline
	inline bool _0x55F58B62FE399A9B( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x55F58B62FE399A9B, p0, p1 ) != 0; } // call 0x144BE5570
	inline bool _REMOVE_PED_STAY_OUT_VOLUME( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2D24BE0AF354BFB3, p0, p1 ) != 0; } // call 0x144BE5520
	inline void _0x2FCC5740A93ADE31( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2FCC5740A93ADE31, p0, p1 ); } // call 0x144BE54E0
	inline void _0xB7E47CDFD0425CF1( int p0 ) { call::InvokeVoid( 0xB7E47CDFD0425CF1, p0 ); } // call 0x144BE54D0
	inline void REMOVE_RELATIONSHIP_GROUP( int p0 ) { call::InvokeVoid( 0x54C6C25D4945DBBB, p0 ); } // call 0x145E8EF20
	inline void _0xDB77266A4B13AB46( const Guid & p0, int p1 ) { call::InvokeVoid( 0xDB77266A4B13AB46, p0, p1 ); } // call 0x144BE54C0
	inline void _REQUEST_PED_EMOTIONAL_PRESET( const Guid & p0, int p1 ) { call::InvokeVoid( 0x52E66EA0A3C3AA15, p0, p1 ); } // call 0x144BE53F0
	inline void _0x13CB5954F167AFCE( const Guid & p0, int p1, const Guid & p2, float p3 ) { call::InvokeVoid( 0x13CB5954F167AFCE, p0, p1, p2, p3 ); } // call 0x144BE50F0
	inline void _0x545B9DF63BF0C37A( const Guid & p0, int p1 ) { call::InvokeVoid( 0x545B9DF63BF0C37A, p0, p1 ); } // call 0x144BE5090
	inline void _REQUEST_MOTION_TYPE_ASSET( int p0, const Guid & p1 ) { call::InvokeVoid( 0x656E61FC0815DAF4, p0, p1 ); } // call 0x144BE4FE0
	inline void _0x67DFC8F39FF4422D( const Guid & p0 ) { call::InvokeVoid( 0x67DFC8F39FF4422D, p0 ); } // inline
	inline bool _0x54B629567F80CD9A( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x54B629567F80CD9A, p0, p1 ) != 0; } // call 0x144BE4600
	inline void _RESERVE_AMBIENT_PEDS( int p0 ) { call::InvokeVoid( 0x2570FD4B126A7D4C, p0 ); } // call 0x144BE45A0
	inline void _RESERVE_AMBIENT_PEDS_TOTAL( int p0 ) { call::InvokeVoid( 0xE01E29BB0FF71F45, p0 ); } // call 0x144BE4540
	inline void _0x45B71D2E50847A12( const Guid & p0 ) { call::InvokeVoid( 0x45B71D2E50847A12, p0 ); } // call 0x144BE4530
	inline void _0x93FD186DEF384C9D( const Guid & p0, int p1 ) { call::InvokeVoid( 0x93FD186DEF384C9D, p0, p1 ); } // call 0x144BE4500
	inline void _0x6A46AA81E4012DFB( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6A46AA81E4012DFB, p0, p1 ); } // call 0x145E8EEE0
	inline void _0x17E214FB5D7EA2AD( const Guid & p0 ) { call::InvokeVoid( 0x17E214FB5D7EA2AD, p0 ); } // call 0x144BE44F0
	inline void _0x1634B203627201D2( const Guid & p0 ) { call::InvokeVoid( 0x1634B203627201D2, p0 ); } // call 0x144BE44A0
	inline void _0x11F9F41C1A1C8E20( const Guid & p0 ) { call::InvokeVoid( 0x11F9F41C1A1C8E20, p0 ); } // call 0x145E8EEC0
	inline void _0xA87E58867CC7A463( const Guid & p0 ) { call::InvokeVoid( 0xA87E58867CC7A463, p0 ); } // call 0x144BE4460
	inline void _0x82BB5D1CB8C31D00( const Guid & p0 ) { call::InvokeVoid( 0x82BB5D1CB8C31D00, p0 ); } // call 0x144BE4440
	inline void _0xB1F8CF64CD9B6CBB( const Guid & p0 ) { call::InvokeVoid( 0xB1F8CF64CD9B6CBB, p0 ); } // call 0x144BE4410
	inline void _0x2DBA2FFFBC28D8D8( const Guid & p0 ) { call::InvokeVoid( 0x2DBA2FFFBC28D8D8, p0 ); } // call 0x144BE4400
	inline void _0xB81803F7C1D71069( const Guid & p0 ) { call::InvokeVoid( 0xB81803F7C1D71069, p0 ); } // call 0x144BE43F0
	inline void _0x70B54640DE6D2450( const Guid & p0 ) { call::InvokeVoid( 0x70B54640DE6D2450, p0 ); } // call 0x144BE43B0
	inline void _0x54D7E080B8E64ED9( const Guid & p0 ) { call::InvokeVoid( 0x54D7E080B8E64ED9, p0 ); } // call 0x144BE43A0
	inline void _0xF83F8C7E731618B1( const Guid & p0 ) { call::InvokeVoid( 0xF83F8C7E731618B1, p0 ); } // call 0x145E8EE90
	inline void _0x48726646BBCF10AC( const Guid & p0 ) { call::InvokeVoid( 0x48726646BBCF10AC, p0 ); } // call 0x144BE4370
	inline void _RESET_PED_STAMINA( const Guid & p0 ) { call::InvokeVoid( 0x38FC39F2C9AEC500, p0 ); } // call 0x144BE4340
	inline void _0xD3D194E53D8A2876( const Guid & p0 ) { call::InvokeVoid( 0xD3D194E53D8A2876, p0 ); } // call 0x144BE4300
	inline void _0x0AAD7B58C8BA092A( int p0 ) { call::InvokeVoid( 0x0AAD7B58C8BA092A, p0 ); } // call 0x144BE42F0
	inline void _0xF7502F4A60B3D0A0( int p0 ) { call::InvokeVoid( 0xF7502F4A60B3D0A0, p0 ); } // call 0x144BE42E0
	inline void _0x26786801348803FD() { call::InvokeVoid( 0x26786801348803FD ); } // call 0x144BE42D0
	inline void _0x2EE5142344976F73( const Guid & p0 ) { call::InvokeVoid( 0x2EE5142344976F73, p0 ); } // call 0x1458DA3B0
	inline void _RESET_PERSCHAR_SCHEDULE( int p0 ) { call::InvokeVoid( 0x6D32BF9374BBD8C5, p0 ); } // call 0x144BE42B0
	inline void _0x76C62781469099DD( const Guid & p0 ) { call::InvokeVoid( 0x76C62781469099DD, p0 ); } // call 0x144BE4290
	inline void _0xFE4BBB412D32DD2E() { call::InvokeVoid( 0xFE4BBB412D32DD2E ); } // call 0x141D6C090
	inline void _RESTORE_PED_STAMINA( const Guid & p0, float p1 ) { call::InvokeVoid( 0x76405DE098A97F2F, p0, p1 ); } // call 0x145B7EF60
	inline void RESURRECT_PED( const Guid & p0 ) { call::InvokeVoid( 0x74639FCA8E43717C, p0 ); } // call 0x144BE41A0
	inline void _RETASK_PERSISTENT_CHARACTER( const Guid & p0 ) { call::InvokeVoid( 0x8023FCE99CE32D28, p0 ); } // call 0x144BE3F70
	inline void _0x645D354421E46E97( const Guid & p0 ) { call::InvokeVoid( 0x645D354421E46E97, p0 ); } // call 0x144BE3F60
	inline void REVIVE_INJURED_PED( const Guid & p0 ) { call::InvokeVoid( 0x773266317275327C, p0 ); } // call 0x144BE3EC0
	inline bool _REVIVE_PERSCHAR( const Guid & p0 ) { return call::Invoke<int>( 0x687EADEAB6573D32, p0 ) != 0; } // call 0x144BE3E70
	inline void _0x0A7E1E76CA3769B7( int p0 ) { call::InvokeVoid( 0x0A7E1E76CA3769B7, p0 ); } // call 0x144BE3E30
	inline void _0xB715BE854CEFEE53( int p0 ) { call::InvokeVoid( 0xB715BE854CEFEE53, p0 ); } // call 0x144BE3E00
	inline void _0x78C7A7C05A6882F3( const Guid & p0, int p1 ) { call::InvokeVoid( 0x78C7A7C05A6882F3, p0, p1 ); } // call 0x144BE3CE0
	inline void _SET_ACCURACY_AGAINST_LOCAL_PLAYER_MODIFIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xE899752C3DD99559, p0, p1 ); } // call 0x144BE3C90
	inline void _0x67530AF895703165( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x67530AF895703165, p0, p1 ); } // call 0x145E8EE30
	inline void _0xEA1AD9F269938B4E( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEA1AD9F269938B4E, p0, p1 ); } // call 0x144BE3C50
	inline void _0xC9B528B5CB1222A6( const Guid & p0, void * p1 ) { call::InvokeVoid( 0xC9B528B5CB1222A6, p0, p1 ); } // call 0x144BE3B50
	inline void _SET_PED_ACTIVATE_WOUND_EFFECT( const Guid & p0, int p1, int p2, const Guid & p3, const Guid & p4, float p5 ) { call::InvokeVoid( 0x18E46995002AB260, p0, p1, p2, p3, p4, p5 ); } // call 0x144BE3AB0
	inline void _0xC753288C9B024633( const Guid & p0, void * p1, void * p2, int p3, int p4 ) { call::InvokeVoid( 0xC753288C9B024633, p0, p1, p2, p3, p4 ); } // call 0x144BE3A00
	inline void _0xB60F8316E79B116D( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB60F8316E79B116D, p0, p1 ); } // call 0x144BE39C0
	inline void SET_BLOCKING_OF_NON_TEMPORARY_EVENTS_FOR_AMBIENT_PEDS_THIS_FRAME( bool p0 ) { call::InvokeVoid( 0xBB7A09AC66EE0B5D, p0 ); } // call 0x144BE39B0
	inline void SET_BLOCKING_OF_NON_TEMPORARY_EVENTS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9268240B607556B2, p0, p1 ); } // call 0x1413CE0A0
	inline void _0x6D1F986F8011C5A2( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6D1F986F8011C5A2, p0, p1 ); } // call 0x144BE3990
	inline int _SET_BREAKOUT_ARCHETYPE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x9AA2150E664D5D1C, p0, p1 ); } // call 0x144BE3900
	inline void _0x13066B13F0A0EA11( const Guid & p0, int p1 ) { call::InvokeVoid( 0x13066B13F0A0EA11, p0, p1 ); } // call 0x144BE38C0
	inline bool SET_CONTROL_VALUE_NEXT_FRAME( int p0, int p1, float p2 ) { return call::Invoke<int>( 0x045C4FA1175DA798, p0, p1, p2 ) != 0; } // call 0x144BE3840
	inline void SET_CORPSE_RAGDOLL_FRICTION( const Guid & p0, float p1 ) { call::InvokeVoid( 0x8794E410D8CADCC5, p0, p1 ); } // call 0x144BE3800
	inline void _0x382010F8E2E729CB( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x382010F8E2E729CB, p0, p1, p2 ); } // call 0x144BE37B0
	inline void _0x4D29D2CF663C93A0( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x4D29D2CF663C93A0, p0, p1, p2 ); } // call 0x144BE3770
	inline void _0x8260873322470EBB( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x8260873322470EBB, p0, p1, p2 ); } // call 0x144BE3710
	inline void _0xE25769A7AD5DB275( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xE25769A7AD5DB275, p0, p1, p2 ); } // call 0x144BE36E0
	inline void _0x2C5522121E4C41F8( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x2C5522121E4C41F8, p0, p1, p2 ); } // call 0x144BE36B0
	inline void _0xBB571B3FB0D89FC1( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xBB571B3FB0D89FC1, p0, p1, p2 ); } // call 0x144BE3680
	inline void _0x3E81CFC1C0233E07( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x3E81CFC1C0233E07, p0, p1, p2 ); } // call 0x144BE3640
	inline void SET_PED_MOVE_RATE_OVERRIDE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5AF5C62EF7A407F0, p0, p1 ); } // call 0x144BE35C0
	inline void _0xF9FD66AF8509B6C3( float p0 ) { call::InvokeVoid( 0xF9FD66AF8509B6C3, p0 ); } // call 0x144BE35B0
	inline void _0x4B7555797DC86C67( float p0 ) { call::InvokeVoid( 0x4B7555797DC86C67, p0 ); } // call 0x144BE35A0
	inline void _0x281F2AEA2300C516( float p0 ) { call::InvokeVoid( 0x281F2AEA2300C516, p0 ); } // call 0x144BE3590
	inline void _0x2FA6155207FE6D2E( float p0 ) { call::InvokeVoid( 0x2FA6155207FE6D2E, p0 ); } // call 0x144BE3580
	inline void _0x68EF9B06B8871B09( float p0 ) { call::InvokeVoid( 0x68EF9B06B8871B09, p0 ); } // call 0x144BE3570
	inline void _0x99493085D9FE3483( float p0 ) { call::InvokeVoid( 0x99493085D9FE3483, p0 ); } // call 0x144BE3560
	inline void _0x519147A7E5AB0182( const Guid & p0, int p1 ) { call::InvokeVoid( 0x519147A7E5AB0182, p0, p1 ); } // call 0x144BE3530
	inline void _0xD5EB02416EA6AA82( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD5EB02416EA6AA82, p0, p1 ); } // call 0x144BE3500
	inline void _0xBF02DDDA499ADDB5( const Guid & p0, float p1 ) { call::InvokeVoid( 0xBF02DDDA499ADDB5, p0, p1 ); } // call 0x144BE3480
	inline void SET_DRIVER_ABILITY( const Guid & p0, float p1 ) { call::InvokeVoid( 0xFBD03A3C4E6A0057, p0, p1 ); } // call 0x144BE3430
	inline void SET_DRIVER_AGGRESSIVENESS( const Guid & p0, float p1 ) { call::InvokeVoid( 0x35EFB1C358CE09F7, p0, p1 ); } // call 0x144BE33E0
	inline void SET_DRIVER_RACING_MODIFIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF15B4D68212A50A5, p0, p1 ); } // call 0x144BE3390
	inline void _0x4BAA8037E4C3064B( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x4BAA8037E4C3064B, p0, p1, p2 ); } // call 0x144BE3330
	inline void SET_ENABLE_BOUND_ANKLES( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA3A703D13AD1F07A, p0, p1 ); } // call 0x144BE32C0
	inline void _0xBF113FA5B6CEF325( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBF113FA5B6CEF325, p0, p1 ); } // call 0x144BE3280
	inline void _0x4E6F915D5756A313( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4E6F915D5756A313, p0, p1 ); } // call 0x144BE3240
	inline void SET_ENABLE_HANDCUFFS( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x2A9ABD0520E5074A, p0, p1, p2 ); } // call 0x144BE31D0
	inline void SET_ENABLE_PED_ENVEFF_SCALE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x59A52021D56E49E8, p0, p1 ); } // call 0x144BE3170
	inline void _0x42048AA32DF5BD8A( const Guid & p0, int p1 ) { call::InvokeVoid( 0x42048AA32DF5BD8A, p0, p1 ); } // call 0x144BE3140
	inline void _0x9BA014F6206A6627( const Guid & p0, int p1 ) { call::InvokeVoid( 0x9BA014F6206A6627, p0, p1 ); } // call 0x144BE3110
	inline void _0x08ADEC6B6C8DF312( const Guid & p0, int p1 ) { call::InvokeVoid( 0x08ADEC6B6C8DF312, p0, p1 ); } // call 0x144BE30E0
	inline void _0xB9779FC2E144E599( int p0, bool p1 ) { call::InvokeVoid( 0xB9779FC2E144E599, p0, p1 ); } // call 0x144BE3090
	inline void _0x2A14D691EE772826( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2A14D691EE772826, p0, p1 ); } // call 0x144BE3070
	inline void _SET_FORMATION_AUTO_ASSIGN_POSITION( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xDFBB931DB8709466, p0, p1 ); } // call 0x144BE3030
	inline void _0x868F9DEF81AE7A46( const Guid & p0, int p1 ) { call::InvokeVoid( 0x868F9DEF81AE7A46, p0, p1 ); } // call 0x144BE2FD0
	inline void _0x90274C7480ABFF2E( bool p0 ) { call::InvokeVoid( 0x90274C7480ABFF2E, p0 ); } // call 0x144BE2FC0
	inline void _0xE949B37B74251850( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE949B37B74251850, p0, p1 ); } // call 0x144BE2F80
	inline void SET_GROUP_FORMATION_SPACING( const Guid & p0, float p1, float p2, float p3 ) { call::InvokeVoid( 0xB3D736E9E262BAFF, p0, p1, p2, p3 ); } // call 0x144BE2EE0
	inline void SET_GROUP_FORMATION( const Guid & p0, int p1 ) { call::InvokeVoid( 0x508173E131D0A03C, p0, p1 ); } // call 0x144BE2E90
	inline void SET_GROUP_SEPARATION_RANGE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x73011B1BBEFD387A, p0, p1 ); } // call 0x144BE2E40
	inline void _0x851C5AEB9521BC54( const Guid & p0 ) { call::InvokeVoid( 0x851C5AEB9521BC54, p0 ); } // call 0x144BE2E00
	inline void _0xEFD72B9234D304F3( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEFD72B9234D304F3, p0, p1 ); } // call 0x144BE2D90
	inline void _SET_HEALTH_RECHARGE_MULTIPLIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0x57C5EAAF21E4E6F8, p0, p1 ); } // call 0x145B12AF0
	inline void SET_IK_TARGET( const Guid & p0, int p1, const Guid & p2, int p3, const Guid & p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0x903113263CD8863E, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144BE2A80
	inline void SET_INPUT_EXCLUSIVE( int p0, int p1 ) { call::InvokeVoid( 0x11D6124E121B891A, p0, p1 ); } // call 0x144BE2A30
	inline void _0x72E02A6409A77DFF( const Guid & p0 ) { call::InvokeVoid( 0x72E02A6409A77DFF, p0 ); } // inline
	inline void _0xB6F2FCB5C3519AD7( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xB6F2FCB5C3519AD7, p0, p1, p2 ); } // call 0x144BE29E0
	inline void _0x01FA1D628C520E9D( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x01FA1D628C520E9D, p0, p1, p2 ); } // call 0x144BE2880
	inline void _0xDAF07979EB8FCFB3( const Guid & p0, float p1 ) { call::InvokeVoid( 0xDAF07979EB8FCFB3, p0, p1 ); } // call 0x144BE2830
	inline void _0xB51AA43C1C6F19CA( int p0 ) { call::InvokeVoid( 0xB51AA43C1C6F19CA, p0 ); } // call 0x144BE27B0
	inline void _0x93CA7214A2F6FBF2( const Guid & p0, float p1 ) { call::InvokeVoid( 0x93CA7214A2F6FBF2, p0, p1 ); } // call 0x144BE2760
	inline void _0xF035151831499B64( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF035151831499B64, p0, p1 ); } // call 0x144BE2720
	inline void _0xCB20DACD0159ED93( const Guid & p0, int p1 ) { call::InvokeVoid( 0xCB20DACD0159ED93, p0, p1 ); } // call 0x144BE2700
	inline void _0x2BDC2796D016ECAD( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2BDC2796D016ECAD, p0, p1 ); } // call 0x144BE26E0
	inline void _0x5E0E983A5EDC26DE( int p0, int p1 ) { call::InvokeVoid( 0x5E0E983A5EDC26DE, p0, p1 ); } // call 0x144BE2660
	inline bool _0x4526E32722845699( const Guid & p0, void * p1, void * p2, int p3 ) { return call::Invoke<int>( 0x4526E32722845699, p0, p1, p2, p3 ) != 0; } // call 0x144BE2610
	inline void _SET_PED_ACTIVE_PLAYER_TYPE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x378F4D204D7A52F1, p0, p1 ); } // call 0x144BE25F0
	inline void SET_PED_ACCURACY( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE2B62149851047A3, p0, p1 ); } // call 0x145E8EDD0
	inline void _0x3A50383585BB93AA( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3A50383585BB93AA, p0, p1 ); } // call 0x144BE2560
	inline void VI_SET_PED_VITAL( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0xC3357AF4A6E5DEC9, p0, p1, p2 ); } // call 0x144BE2480
	inline void _0x344739AAF8F29535( const Guid & p0, int p1 ) { call::InvokeVoid( 0x344739AAF8F29535, p0, p1 ); } // call 0x144BE2430
	inline void SET_PED_AS_GROUP_LEADER( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xAB9A0431D587E69F, p0, p1, p2 ); } // call 0x1459283F0
	inline void SET_PED_AS_GROUP_MEMBER( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x9A24CE4A60CB7F01, p0, p1 ); } // call 0x144BE21E0
	inline void _SET_PED_BLACKBOARD_BOOL( const Guid & p0, int p1, bool p2, int p3 ) { call::InvokeVoid( 0xE734F08A346BFE06, p0, p1, p2, p3 ); } // call 0x144BE2170
	inline void _SET_PED_BLACKBOARD_FLOAT( const Guid & p0, int p1, float p2, int p3 ) { call::InvokeVoid( 0xB0141D42BC83F724, p0, p1, p2, p3 ); } // call 0x144BE2100
	inline void _SET_PED_BLACKBOARD_HASH( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x30E9A1F2589D3629, p0, p1, p2, p3 ); } // call 0x144BE2090
	inline void _SET_PED_BLACKBOARD_INT( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0xB3C09450A0ACFEF3, p0, p1, p2, p3 ); } // call 0x144BE2090
	inline void _0xA65DE3A60F3447F0( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xA65DE3A60F3447F0, p0, p1, p2 ); } // call 0x144BE2030
	inline void SET_PED_BOUNDS_ORIENTATION( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF7BC525D02CEA2CF, p0, p1 ); } // call 0x144BE1FE0
	inline void _SET_PED_BRAWLING_STYLE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD7732A927457C33B, p0, p1 ); } // call 0x1458A90C0
	inline void SET_PED_CAN_ARM_IK( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEC4B37BE93C4B292, p0, p1 ); } // call 0x144BE1FA0
	inline void _0x2753BEA2BB08AA07( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2753BEA2BB08AA07, p0, p1 ); } // call 0x144BE1F90
	inline void _SET_PED_CAN_BE_LASSOED( const Guid & p0, int p1 ) { call::InvokeVoid( 0x20881BB60296BC49, p0, p1 ); } // call 0x144BE1F20
	inline void _0x7407071E26401238( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7407071E26401238, p0, p1 ); } // call 0x144BE1EB0
	inline void SET_PED_CAN_BE_TARGETED_WHEN_INJURED( const Guid & p0, int p1 ) { call::InvokeVoid( 0x067870A89C73FC4F, p0, p1 ); } // call 0x144BE1E80
	inline void SET_PED_CAN_HEAD_IK( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD3AACF233EE3E7F6, p0, p1 ); } // call 0x144BE1E40
	inline void SET_PED_CAN_PLAY_AMBIENT_ANIMS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x66DA58F19C8C2ECB, p0, p1 ); } // call 0x142144800
	inline void SET_PED_CAN_PLAY_AMBIENT_BASE_ANIMS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xEADAB8BFF14FA7A2, p0, p1 ); } // call 0x144BE1DD0
	inline void SET_PED_CAN_PLAY_GESTURE_ANIMS( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xCDFA7FDB450DF3AB, p0, p1, p2 ); } // call 0x144BE1C20
	inline void SET_PED_CAN_RAGDOLL_FROM_PLAYER_IMPACT( const Guid & p0, int p1 ) { call::InvokeVoid( 0x16F545DA2066C11A, p0, p1 ); } // call 0x144BE1BE0
	inline void SET_PED_CAN_RAGDOLL( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA95AB1D54ED7C88F, p0, p1 ); } // call 0x144BE1B40
	inline void SET_PED_CAN_TELEPORT_TO_GROUP_LEADER( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0x4C0DB9B8D1D0BDBF, p0, p1, p2 ); } // call 0x144BE1A70
	inline void SET_PED_CAN_USE_AUTO_CONVERSATION_LOOKAT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF9BCB98713B97913, p0, p1 ); } // call 0x144BE1A20
	inline void _0xB296653CEE857CE8( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB296653CEE857CE8, p0, p1 ); } // call 0x144BE19E0
	inline void SET_PED_CAPSULE( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x137CC21DC9B20A99, p0, p1, p2 ); } // call 0x144BE1990
	inline void _0x5024FE6DF99FBFD5( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5024FE6DF99FBFD5, p0, p1 ); } // call 0x144BE1930
	inline void SET_PED_CONFIG_FLAG( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x40BE3B9CE6EC01B3, p0, p1, p2 ); } // call 0x141267310
	inline void _SET_PED_DAMAGE_CLEANLINESS( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFE57F85A8AD78DFE, p0, p1 ); } // call 0x144BE1880
	inline void _0xC1ADE66288E969C9( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC1ADE66288E969C9, p0, p1 ); } // call 0x144BE1870
	inline void _0xAFD758C5B0C02604( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAFD758C5B0C02604, p0, p1 ); } // call 0x144BE1830
	inline void _0x762C1D88D60CAC6E( const Guid & p0, int p1 ) { call::InvokeVoid( 0x762C1D88D60CAC6E, p0, p1 ); } // call 0x144BE17A0
	inline void APPLY_DAMAGE_TO_PED( const Guid & p0, int p1, int p2, const Guid & p3, int p4, int p5 ) { call::InvokeVoid( 0x29C0E72B968EA831, p0, p1, p2, p3, p4, p5 ); } // call 0x144BE15B0
	inline void SET_PED_DENSITY_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0x20E10293D13ADD21, p0 ); } // call 0x144BE15A0
	inline void SET_PED_DESIRED_HEADING( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD557018F55A58131, p0, p1 ); } // call 0x144BE1470
	inline void _SET_PED_DESIRED_LOCO_MOTION_TYPE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x13334B63760A1852, p0, p1 ); } // call 0x144BE1420
	inline void _0x3AF3ADE13DC2D490( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3AF3ADE13DC2D490, p0, p1 ); } // call 0x144BE13E0
	inline void _SET_PED_INCAPACITATION_FLAGS( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x307E45B8298490C4, p0, p1, p2 ); } // call 0x144BE13D0
	inline void _SET_PED_DESIRES_GROUP( const Guid & p0, int p1 ) { call::InvokeVoid( 0x9985AF28452D5CEE, p0, p1 ); } // call 0x144BE12D0
	inline void _SET_PED_DRUNKNESS( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0xA4FB052CBF9330AA, p0, p1, p2 ); } // call 0x145E8EDB0
	inline void SET_PED_EMISSIVE_SCALE( const Guid & p0, float p1 ) { call::InvokeVoid( 0x904A2993EA9F3327, p0, p1 ); } // call 0x144BE12A0
	inline void SET_PED_FLEE_ATTRIBUTES( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x837128368F5D2EEC, p0, p1, p2 ); } // call 0x142144740
	inline void _0x5B0D5C1759968CEC( const Guid & p0, int p1 ) { call::InvokeVoid( 0x5B0D5C1759968CEC, p0, p1 ); } // call 0x144BE1260
	inline void _0x1EA21DD31BB8EA95( const Guid & p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0x1EA21DD31BB8EA95, p0, p1, p2, p3 ); } // call 0x1421446D0
	inline void _0x1E9DC3DD4AF70C88( const Guid & p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0x1E9DC3DD4AF70C88, p0, p1, p2, p3 ); } // call 0x144BE11F0
	inline void SET_PED_GRAVITY( const Guid & p0, int p1 ) { call::InvokeVoid( 0x495269F5600BB849, p0, p1 ); } // call 0x144BE1190
	inline void _0x1CE39AED1B36A1F5( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x1CE39AED1B36A1F5, p0, p1 ); } // call 0x144BE1080
	inline void _0x10128FD6A87EE4A5( const Guid & p0, float p1 ) { call::InvokeVoid( 0x10128FD6A87EE4A5, p0, p1 ); } // call 0x145E8ED30
	inline void _SET_PED_HEADSHOT_DAMAGE_MULTIPLIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xDC4745A9D456E737, p0, p1 ); } // call 0x144BE1050
	inline void _SET_PED_HEALTH_CONFIG( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFC4BC5C80947D031, p0, p1 ); } // call 0x144BE1040
	inline void _0x07C52E35B40B2BFB( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x07C52E35B40B2BFB, p0, p1, p2 ); } // call 0x144BE0F90
	inline void _0xEA8C9C6AE5A5C392( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xEA8C9C6AE5A5C392, p0, p1, p2 ); } // call 0x144BE0ED0
	inline void _0xA2EC0942BAD52D3C( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA2EC0942BAD52D3C, p0, p1 ); } // call 0x144BE0E90
	inline void SET_PED_IS_IGNORED_BY_AUTO_OPEN_DOORS( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2291AF73CC59F274, p0, p1 ); } // call 0x144BE0E50
	inline void _0xF06F288995004337( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF06F288995004337, p0, p1 ); } // call 0x144BE0E10
	inline void _0xA65A49DF750B91AE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA65A49DF750B91AE, p0, p1 ); } // call 0x144BE0DC0
	inline void _SET_PED_INTERACTION_PERSONALITY( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF8EFA055DB37D109, p0, p1 ); } // call 0x144BE0D90
	inline void _0xBFAF3D9680FAF84A( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBFAF3D9680FAF84A, p0, p1 ); } // call 0x144BE0D50
	inline void SET_PED_KEEP_TASK( const Guid & p0, int p1 ) { call::InvokeVoid( 0xF043FD1068E2C789, p0, p1 ); } // call 0x142144690
	inline void _0xEBAC1F71D1A4A2E0( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEBAC1F71D1A4A2E0, p0, p1 ); } // call 0x144BE0D30
	inline void SET_PED_LASSO_HOGTIE_FLAG( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xF3E72068519FFBED, p0, p1, p2 ); } // call 0x144BE0CB0
	inline void SET_PED_LEG_IK_MODE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x900601423C690A47, p0, p1 ); } // call 0x144BE0C50
	inline void _0x438EF01B6A17C8D7( const Guid & p0, float p1, int p2 ) { call::InvokeVoid( 0x438EF01B6A17C8D7, p0, p1, p2 ); } // call 0x144BE0C40
	inline void SET_PED_MAX_HEALTH( const Guid & p0, int p1 ) { call::InvokeVoid( 0xB0CBE62C0A09C873, p0, p1 ); } // call 0x141A448E0
	inline void _0xFACA287A3CDA126B( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFACA287A3CDA126B, p0, p1 ); } // call 0x144BE0C30
	inline void SET_PED_MAX_MOVE_BLEND_RATIO( const Guid & p0, float p1 ) { call::InvokeVoid( 0xBD882D146BFE0D2D, p0, p1 ); } // call 0x144BE0BD0
	inline void SET_PED_MAX_TIME_IN_WATER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF99DEEC2BC37AE96, p0, p1 ); } // call 0x144BE0B80
	inline void SET_PED_MAX_TIME_UNDERWATER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD7261ADD945BD73A, p0, p1 ); } // call 0x144BE0B70
	inline void _0x0B0B2E48F90A640D( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0B0B2E48F90A640D, p0, p1 ); } // call 0x144BE0AF0
	inline void _0x934298353F8068EE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x934298353F8068EE, p0, p1 ); } // call 0x141B2D760
	inline void _0x4370DDF79A0D1F61( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x4370DDF79A0D1F61, p0, p1 ); } // call 0x144BE0900
	inline bool _SET_PED_MELEE_ACTION( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC8E38BF83B750BDF, p0, p1 ) != 0; } // call 0x144BE07A0
	inline void _0xD97D0242193AB931( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0xD97D0242193AB931, p0, p1, p2 ); } // call 0x144BE06F0
	inline void _0x68915BF02FAFDE5E( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x68915BF02FAFDE5E, p0, p1, p2 ); } // call 0x144BE0680
	inline void _0x00B9ADCF9CDA1D8F( const Guid & p0, int p1 ) { call::InvokeVoid( 0x00B9ADCF9CDA1D8F, p0, p1 ); } // call 0x144BE0610
	inline void _0xA57AD1B55EB4E1D8( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA57AD1B55EB4E1D8, p0, p1 ); } // call 0x144BE05C0
	inline void _0x3C237D14184A9CF6( const Guid & p0, float p1 ) { call::InvokeVoid( 0x3C237D14184A9CF6, p0, p1 ); } // call 0x144BE0560
	inline void _0x49BF8B0B044F142F( const Guid & p0, float p1 ) { call::InvokeVoid( 0x49BF8B0B044F142F, p0, p1 ); } // call 0x144BE0520
	inline void _0xD4284D0DB6C62766( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD4284D0DB6C62766, p0, p1 ); } // call 0x144BE0510
	inline void _0x966C42A658E1B4E8( const Guid & p0, float p1 ) { call::InvokeVoid( 0x966C42A658E1B4E8, p0, p1 ); } // call 0x144BE04B0
	inline void _0xD1E1C64DF6DEA04F( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xD1E1C64DF6DEA04F, p0, p1, p2 ); } // call 0x144BE0420
	inline void SET_PED_MONEY( const Guid & p0, int p1 ) { call::InvokeVoid( 0x797B3E4A563769F1, p0, p1 ); } // call 0x144BE03F0
	inline void _0xB666544A553F11C4( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xB666544A553F11C4, p0, p1 ); } // call 0x144BE0370
	inline void _0x6D678B0C53CF4581( const Guid & p0 ) { call::InvokeVoid( 0x6D678B0C53CF4581, p0 ); } // inline
	inline void _0xEE6A12B8EBB94842( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEE6A12B8EBB94842, p0, p1 ); } // call 0x144BE0310
	inline void _0x6B61356A2F44E035( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6B61356A2F44E035, p0, p1 ); } // call 0x145A17CB0
	inline void _SET_PED_PERSONALITY( const Guid & p0, int p1 ) { call::InvokeVoid( 0x52D2DBC84749BCF1, p0, p1 ); } // call 0x145E8ECE0
	inline void SET_PED_PLAYS_HEAD_ON_HORN_ANIM_WHEN_DIES_IN_VEHICLE( const Guid & p0 ) { call::InvokeVoid( 0x58A512C26B26B40E, p0 ); } // inline
	inline void _0x12D28EC456982957( const Guid & p0, int p1 ) { call::InvokeVoid( 0x12D28EC456982957, p0, p1 ); } // call 0x144BE02D0
	inline void _SET_PED_RAGDOLL_BONE_SCALE( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x703C39E53E856B33, p0, p1, p2 ); } // call 0x144BE0290
	inline void SET_PED_RELATIONSHIP_GROUP_DEFAULT_HASH( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAE786617524C0DF9, p0, p1 ); } // call 0x1421445D0
	inline void SET_PED_RELATIONSHIP_GROUP_HASH( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7D62226D37F58B53, p0, p1 ); } // call 0x141742A40
	inline void _0x575318448FBD32EA( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x575318448FBD32EA, p0, p1, p2 ); } // call 0x142144540
	inline void _0x98BD55FC51470162( const Guid & p0, int p1 ) { call::InvokeVoid( 0x98BD55FC51470162, p0, p1 ); } // call 0x144BE0250
	inline void _0x220270C5B0DFC3A8( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x220270C5B0DFC3A8, p0, p1 ); } // call 0x144BE01F0
	inline void SET_PED_SWEAT( const Guid & p0, float p1 ) { call::InvokeVoid( 0xA69C82E0D84FBFA0, p0, p1 ); } // call 0x1421444F0
	inline void _0x66E4AFB22913D6D9( const Guid & p0, int p1 ) { call::InvokeVoid( 0x66E4AFB22913D6D9, p0, p1 ); } // call 0x141A0D2E0
	inline void _0x75691FE93672D757( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x75691FE93672D757, p0, p1 ); } // call 0x144BE00D0
	inline void SET_PED_UPPER_BODY_DAMAGE_ONLY( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAA6EFD3E734DAAC3, p0, p1 ); } // call 0x144BE0090
	inline void SET_PED_USING_ACTION_MODE( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x1F04AC9828A5330A, p0, p1, p2 ); } // call 0x144BDFF80
	inline void _0x150500A642E44E63( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0x150500A642E44E63, p0, p1, p2 ); } // call 0x144BDFF30
	inline void _0x8FF7D24E3A0C8899( const Guid & p0, int p1 ) { call::InvokeVoid( 0x8FF7D24E3A0C8899, p0, p1 ); } // call 0x144BDFEB0
	inline void _SET_PED_WETNESS_AMOUNT( const Guid & p0, float p1 ) { call::InvokeVoid( 0x8F175D3406300A44, p0, p1 ); } // call 0x144BDFE50
	inline void SET_PED_WETNESS_ENABLED_THIS_FRAME( const Guid & p0 ) { call::InvokeVoid( 0xF84ACFE64AB7A1B6, p0 ); } // inline
	inline void _0xFD9C071918446FC4( const Guid & p0, float p1 ) { call::InvokeVoid( 0xFD9C071918446FC4, p0, p1 ); } // call 0x144BDFE10
	inline void SET_PED_WETNESS_HEIGHT( const Guid & p0, float p1 ) { call::InvokeVoid( 0x2DA8E55FBB349BB8, p0, p1 ); } // call 0x144BDFDD0
	inline void _0x74F8B4CEE63F4C87( int p0, bool p1 ) { call::InvokeVoid( 0x74F8B4CEE63F4C87, p0, p1 ); } // call 0x144BDFC80
	inline void _0x28F4896160DE2579( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x28F4896160DE2579, p0, p1 ); } // call 0x144BDFC10
	inline void _0x98EC55ADF4C56654( const Guid & p0 ) { call::InvokeVoid( 0x98EC55ADF4C56654, p0 ); } // call 0x144BDFBD0
	inline void _SET_PERSCHAR_MODEL_NAME( int p0, void * p1 ) { call::InvokeVoid( 0xB5A5A173743AAAFC, p0, p1 ); } // call 0x144BDFB80
	inline void _SET_PERSCHAR_OUTFIT( int p0, int p1 ) { call::InvokeVoid( 0x12E2F421D207632D, p0, p1 ); } // call 0x144BDFAD0
	inline void _0x4B39FA852F2923A8( int p0 ) { call::InvokeVoid( 0x4B39FA852F2923A8, p0 ); } // call 0x144BDFAA0
	inline void _0xA21A9B863500F9D0( const Guid & p0 ) { call::InvokeVoid( 0xA21A9B863500F9D0, p0 ); } // call 0x144BDFA60
	inline void _0x15D53BB6A6385290( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0x15D53BB6A6385290, p0, p1 ); } // call 0x141843D60
	inline void _SET_PERSCHAR_SCHEDULE( int p0, int p1 ) { call::InvokeVoid( 0x513A2986E7829A0C, p0, p1 ); } // call 0x145A2EC90
	inline void _0x6878AF0098D7DBAE( int p0, int p1 ) { call::InvokeVoid( 0x6878AF0098D7DBAE, p0, p1 ); } // call 0x145926120
	inline void _SET_PERSCHAR_VEHICLE_MODEL_NAME( int p0, void * p1 ) { call::InvokeVoid( 0xB8BE88D853EF6F30, p0, p1 ); } // call 0x144BDFA10
	inline void _0xF390851D9963DA7B( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xF390851D9963DA7B, p0, p1 ); } // call 0x140D35050
	inline void _0x59791CA11BEAE9E6( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x59791CA11BEAE9E6, p0, p1, p2 ); } // call 0x144BDF8E0
	inline void _SET_PLAYER_GREET_DISABLED_FOR_PED( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xEAC984ABE6E8C3C0, p0, p1, p2 ); } // call 0x144BDF870
	inline void _0x30C5016110C16335( int p0, int p1, int p2 ) { call::InvokeVoid( 0x30C5016110C16335, p0, p1, p2 ); } // call 0x144BDF840
	inline void _0xB9C4B7B3F8775C43( int p0 ) { call::InvokeVoid( 0xB9C4B7B3F8775C43, p0 ); } // call 0x144BDF830
	inline bool _0x047A20AA90AD25A6( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x047A20AA90AD25A6, p0, p1 ) != 0; } // call 0x144BDF7D0
	inline void _0x70D4F90A3421A63B( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x70D4F90A3421A63B, p0, p1, p2 ); } // call 0x144BDF760
	inline void SET_RAGDOLL_BLOCKING_FLAGS( const Guid & p0, int p1 ) { call::InvokeVoid( 0x988D727BD996A138, p0, p1 ); } // call 0x144BDF6B0
	inline void SET_RELATIONSHIP_BETWEEN_GROUPS( int p0, int p1, int p2 ) { call::InvokeVoid( 0xC8A5C85240DA1476, p0, p1, p2 ); } // call 0x145E8EC60
	inline void _SET_REMOVE_PED_NETWORKED( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0AA5AD4EC65D03A5, p0, p1 ); } // call 0x14190E9E0
	inline void SET_RELATIONSHIP_GROUP_AFFECTS_WANTED_LEVEL( int p0, bool p1 ) { call::InvokeVoid( 0x72B764C3DFEE0542, p0, p1 ); } // call 0x144BDF660
	inline void _0x33850F3023300CD0( int p0, float p1 ) { call::InvokeVoid( 0x33850F3023300CD0, p0, p1 ); } // call 0x144BDF610
	inline void _0x0309AB028BDB9FDC( const Guid & p0, int p1 ) { call::InvokeVoid( 0x0309AB028BDB9FDC, p0, p1 ); } // call 0x144BDF5C0
	inline void SET_SCENARIO_PED_DENSITY_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0x5E3FC76785AA9EBC, p0 ); } // call 0x144BDF5B0
	inline void _0x3AC3AA15CAAC2F42( const Guid & p0 ) { call::InvokeVoid( 0x3AC3AA15CAAC2F42, p0 ); } // call 0x144BDF570
	inline void _0x8CABC09D884F1D98( int p0, void * p1 ) { call::InvokeVoid( 0x8CABC09D884F1D98, p0, p1 ); } // call 0x141907520
	inline bool _0x44BEF7812CAA1D0E( const Guid & p0, float p1 ) { return call::Invoke<int>( 0x44BEF7812CAA1D0E, p0, p1 ) != 0; } // call 0x144BDF510
	inline void _0xD4CD8999683B8ADE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xD4CD8999683B8ADE, p0, p1 ); } // call 0x144BDF4A0
	inline void _0x560614D4B5362510( const Guid & p0, int p1 ) { call::InvokeVoid( 0x560614D4B5362510, p0, p1 ); } // call 0x141A47840
	inline void _SET_STAMINA_DEPLETION_MULTIPLIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0x7A276DB410A5C2DD, p0, p1 ); } // call 0x144BDF440
	inline void _SET_STAMINA_RECHARGE_MULTIPLIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xC5754B5BCBA36066, p0, p1 ); } // call 0x145E8EC00
	inline void SET_SCRIPTED_ANIM_SEAT_OFFSET( const Guid & p0, float p1 ) { call::InvokeVoid( 0xD9020AF1FD9C13AF, p0, p1 ); } // call 0x144BDF400
	inline void _0x7D90D2B4E5F7B682( const Guid & p0, int p1 ) { call::InvokeVoid( 0x7D90D2B4E5F7B682, p0, p1 ); } // call 0x144BDF3C0
	inline void _SET_STAGED_PED_FLAG( const Guid & p0 ) { call::InvokeVoid( 0x45F42D03FD7184C4, p0 ); } // call 0x144BDF370
	inline void _0x295DD86469A6A4C9( const Guid & p0, int p1 ) { call::InvokeVoid( 0x295DD86469A6A4C9, p0, p1 ); } // call 0x144BDF340
	inline void _SET_PED_VOICE_VOLUME( const Guid & p0, float p1 ) { call::InvokeVoid( 0xDBD39D942FA529E0, p0, p1 ); } // call 0x144BDF2B0
	inline void SET_POP_CONTROL_SPHERE_THIS_FRAME( const Guid & p0, float p1 ) { call::InvokeVoid( 0xC8DA141170B917D8, p0, p1 ); } // call 0x144BDF280
	inline void _0xF14EF1058EFF53D6( const Guid & p0, float p1 ) { call::InvokeVoid( 0xF14EF1058EFF53D6, p0, p1 ); } // call 0x144BDF250
	inline void _0x5360C148C87FE2BC( const Guid & p0, void * p1, void * p2, const Guid & p3 ) { call::InvokeVoid( 0x5360C148C87FE2BC, p0, p1, p2, p3 ); } // call 0x144BDF090
	inline void _SET_AMBIENT_PED_DENSITY_MULTIPLIER_THIS_FRAME( float p0 ) { call::InvokeVoid( 0x1DF591DA54F2AAC0, p0 ); } // call 0x144BDF080
	inline void _0x5A3D1D7221172CF5( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x5A3D1D7221172CF5, p0, p1, p2 ); } // call 0x144BDF050
	inline void SET_CONTROL_SHAKE( int p0, int p1, int p2 ) { call::InvokeVoid( 0xECA72F2AB74C7793, p0, p1, p2 ); } // call 0x144BDF010
	inline Vec3 _SHOOT_TRIGGER_AT_COORDS( const Guid & p0, const Vec3 & p1, int p2, float p3, int p4, float p5 ) { return call::Invoke<Vec3>( 0xEAAB194FB3A80D82, p0, p1, p2, p3, p4, p5 ); } // call 0x144BDE9F0
	inline bool _0x62F1DE37E51C3AF3( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x62F1DE37E51C3AF3, p0, p1 ) != 0; } // call 0x1421444B0
	inline bool _0x1EACA8EBBB21066A( int p0, int p1 ) { return call::Invoke<int>( 0x1EACA8EBBB21066A, p0, p1 ) != 0; } // call 0x144BDE9B0
	inline void _0xBCFB5D1318C82A0E( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xBCFB5D1318C82A0E, p0, p1, p2 ); } // call 0x144BDE970
	inline void SPAWNPOINTS_GET_SEARCH_RESULT( int p0, void * p1, void * p2, void * p3 ) { call::InvokeVoid( 0x380A916FD7F381C5, p0, p1, p2, p3 ); } // call 0x144BDE920
	inline void SPAWNPOINTS_CANCEL_SEARCH() { call::InvokeVoid( 0x6B8D5607011B5ABA ); } // call 0x144BDE910
	inline int SPAWNPOINTS_GET_NUM_SEARCH_RESULTS() { return call::Invoke<int>( 0x73BB503D59CA3EE4 ); } // call 0x144BDE900
	inline bool SPAWNPOINTS_IS_SEARCH_ACTIVE() { return call::Invoke<int>( 0x69FFE0A1C398AF96 ) != 0; } // call 0x144BDE8F0
	inline bool SPAWNPOINTS_IS_SEARCH_COMPLETE() { return call::Invoke<int>( 0xCD5AC2445A790414 ) != 0; } // call 0x144BDE8E0
	inline bool SPAWNPOINTS_IS_SEARCH_FAILED() { return call::Invoke<int>( 0x57F5E86D0BBA2172 ) != 0; } // call 0x144BDE8D0
	inline void SPAWNPOINTS_START_SEARCH( const Guid & p0, float p1, float p2, int p3, float p4, int p5, float p6, float p7 ) { call::InvokeVoid( 0x6F52AD9BD206FC73, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144BDE870
	inline void _0x44AA727631184CF8( const Guid & p0 ) { call::InvokeVoid( 0x44AA727631184CF8, p0 ); } // call 0x144BDE840
	inline void STOP_CONTROL_SHAKE( int p0 ) { call::InvokeVoid( 0xA1732372C73E95CF, p0 ); } // call 0x144BDE810
	inline void _0x5D6B73FD4A1FFE7F( const Guid & p0 ) { call::InvokeVoid( 0x5D6B73FD4A1FFE7F, p0 ); } // call 0x144BDE7F0
	inline void _0x485DD97F8E207DDE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x485DD97F8E207DDE, p0, p1 ); } // call 0x144BDE780
	inline void _0xEB91589DF2AD15B8( const Guid & p0, int p1 ) { call::InvokeVoid( 0xEB91589DF2AD15B8, p0, p1 ); } // call 0x144BDE6F0
	inline void _0x109B805CBD34042B( int p0, int p1, float p2 ) { call::InvokeVoid( 0x109B805CBD34042B, p0, p1, p2 ); } // call 0x144BDE1D0
	inline float TIME_SINCE_PED_LAST_SHOT( const Guid & p0 ) { return call::Invoke<float>( 0x38D4FA96D7A2C93A, p0 ); } // call 0x142144450
	inline void _TOGGLE_PLAYER_PED_FLINCH( const Guid & p0, const Guid & p1, float p2 ) { call::InvokeVoid( 0xD4EBCC4AF61C873A, p0, p1, p2 ); } // call 0x144BDE000
	inline void _0x7021A23EF6E8E590( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x7021A23EF6E8E590, p0, p1, p2 ); } // call 0x144BDDD80
	inline bool _CREATE_GUARD_ZONE_FOR_ENTITY( int p0, const Guid & p1 ) { return call::Invoke<int>( 0x9DB8A12CF2B48817, p0, p1 ) != 0; } // call 0x144BDDCD0
	inline bool _0x57C323B6CFB9608F( const Guid & p0, int p1, void * p2 ) { return call::Invoke<int>( 0x57C323B6CFB9608F, p0, p1, p2 ) != 0; } // call 0x144BDDBD0
	inline void _0x79532B92071E7FE2( const Guid & p0, int p1 ) { call::InvokeVoid( 0x79532B92071E7FE2, p0, p1 ); } // call 0x144BDDB60
	inline void _0x14D76F7A8AFEFF04( const Guid & p0, int p1 ) { call::InvokeVoid( 0x14D76F7A8AFEFF04, p0, p1 ); } // call 0x144BDDAD0
	inline void _0x6D7347397E589D74( const Guid & p0 ) { call::InvokeVoid( 0x6D7347397E589D74, p0 ); } // call 0x144BDDAB0
	inline void _0xF2BC1ABE7FE3E12A( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0xF2BC1ABE7FE3E12A, p0, p1, p2 ); } // call 0x140350170
	inline void _0xA695E3A53E47CFC5( const Guid & p0, int p1 ) { call::InvokeVoid( 0xA695E3A53E47CFC5, p0, p1 ); } // call 0x144BDDA40
	inline void _UNRESERVE_AMBIENT_PEDS( int p0 ) { call::InvokeVoid( 0x859AE38E82B18F59, p0 ); } // call 0x144BDD9D0
	inline void _UPDATE_PED_WOUND_EFFECT( const Guid & p0, float p1 ) { call::InvokeVoid( 0x726EE0B6994E3488, p0, p1 ); } // call 0x144BDD960
	inline void _0xCFAD082CABF447A9( const Guid & p0, void * p1, void * p2 ) { call::InvokeVoid( 0xCFAD082CABF447A9, p0, p1, p2 ); } // call 0x140350170
	inline void UPDATE_NAVMESH_BLOCKING_OBJECT( int p0, const Guid & p1, const Guid & p2, float p3, int p4 ) { call::InvokeVoid( 0xC0D6F978EF6166C8, p0, p1, p2, p3, p4 ); } // call 0x1417872D0
	inline void _0xE651EE13D1357758( bool p0 ) { call::InvokeVoid( 0xE651EE13D1357758, p0 ); } // call 0x144BDD900
	inline void _0x6432F9AB2B49EBE8( const Guid & p0 ) { call::InvokeVoid( 0x6432F9AB2B49EBE8, p0 ); } // call 0x1459D8980
	inline bool _0x705DA09365327E60( const Guid & p0 ) { return call::Invoke<int>( 0x705DA09365327E60, p0 ) != 0; } // call 0x144BDD8D0
	inline bool WAS_PED_KILLED_BY_STEALTH( const Guid & p0 ) { return call::Invoke<int>( 0x588E4FFF067FF55E, p0 ) != 0; } // call 0x144BDD8A0
	inline bool WAS_PED_KILLED_BY_TAKEDOWN( const Guid & p0 ) { return call::Invoke<int>( 0xC638CB8380F71D9F, p0 ) != 0; } // call 0x144BDD870
	inline bool WAS_PED_KNOCKED_OUT( const Guid & p0 ) { return call::Invoke<int>( 0x153112DE9E89808C, p0 ) != 0; } // call 0x140437440
	inline bool WAS_PED_SKELETON_UPDATED( const Guid & p0 ) { return call::Invoke<int>( 0x1F007AA6EE4B663E, p0 ) != 0; } // call 0x140299090
	inline float _0x28911C5889C05756( const Guid & p0 ) { return call::Invoke<float>( 0x28911C5889C05756, p0 ); } // call 0x144BDD840
	inline bool GET_PED_LAST_DAMAGE_BONE( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x42615B6328A69F09, p0, p1 ) != 0; } // call 0x144BDD7A0
	inline float GET_PED_TO_PLAYER_WEAPON_DAMAGE_MODIFIER_F51D( const Guid & p0 ) { return call::Invoke<float>( 0xF51D11EB6C918352, p0 ); } // call 0x144BDD770
	inline float _GET_TOTAL_PED_DAMAGE_FROM_AI( const Guid & p0 ) { return call::Invoke<float>( 0xD60941296D371535, p0 ); } // call 0x144BDD740
	inline void RESET_AI_MELEE_WEAPON_DAMAGE_MODIFIER() { call::InvokeVoid( 0x2E29C3C0B91A9583 ); } // call 0x144BDD730
	inline void RESET_AI_WEAPON_DAMAGE_MODIFIER( const Guid & p0 ) { call::InvokeVoid( 0xE6FAEF125DAE0161, p0 ); } // call 0x144BDD6E0
	inline void SET_AI_MELEE_WEAPON_DAMAGE_MODIFIER( float p0 ) { call::InvokeVoid( 0x22BE8DAB99B9F212, p0 ); } // call 0x144BDD6D0
	inline void _0x88C196C67D49FB05( const Guid & p0, int p1 ) { call::InvokeVoid( 0x88C196C67D49FB05, p0, p1 ); } // call 0x144BDD6B0
	inline void _0x97A08EC5E58CA267( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x97A08EC5E58CA267, p0, p1, p2 ); } // call 0x144BDD660
	inline void _SET_CURRENT_DEFENSE_AGAINST_PLAYERS_MODIFIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0x02B214F5F961220E, p0, p1 ); } // call 0x144BDD630
	inline void _0x84A34B66F4F04D1E( const Guid & p0, int p1 ) { call::InvokeVoid( 0x84A34B66F4F04D1E, p0, p1 ); } // call 0x144BDD610
	inline void SET_PED_TO_PLAYER_WEAPON_DAMAGE_MODIFIER( const Guid & p0, float p1 ) { call::InvokeVoid( 0xEE484EF528851B79, p0, p1 ); } // call 0x144BDD5E0
	inline void _SET_TOTAL_PED_DAMAGE_FROM_AI( const Guid & p0, float p1 ) { call::InvokeVoid( 0x46EC379F8C4906F8, p0, p1 ); } // call 0x144BDD580
	inline void _STOP_ALL_SCRIPTED_CONVERSIONS( bool p0, bool p1, bool p2 ) { call::InvokeVoid( 0x4877AC4CC9AA6EB7, p0, p1, p2 ); } // call 0x144C10CA0
	inline int STOP_SCRIPTED_CONVERSATION( int p0, bool p1, bool p2 ) { return call::Invoke<int>( 0xACBAA14528621104, p0, p1, p2 ); } // call 0x144C10C50
	inline void ACTIVATE_AUDIO_SLOWMO_MODE( int p0 ) { call::InvokeVoid( 0x45D148872FEFFA2D, p0 ); } // call 0x144C10C20
	inline void _0xBC148C5D06C16D55( int p0, int p1, int p2 ) { call::InvokeVoid( 0xBC148C5D06C16D55, p0, p1, p2 ); } // call 0x144C10C10
	inline void _0xF03D6B0B7AB5351B( int p0, int p1, void * p2 ) { call::InvokeVoid( 0xF03D6B0B7AB5351B, p0, p1, p2 ); } // call 0x144C109D0
	inline void _0xED6B56790E9B61F3( int p0, int p1, int p2 ) { call::InvokeVoid( 0xED6B56790E9B61F3, p0, p1, p2 ); } // call 0x144C109C0
	inline int _0x44B99A791D87CAFE( int p0, void * p1 ) { return call::Invoke<int>( 0x44B99A791D87CAFE, p0, p1 ); } // call 0x144C108B0
	inline bool _0x6AF65AE9540919BE( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x6AF65AE9540919BE, p0, p1, p2 ) != 0; } // call 0x144C107E0
	inline bool _0xBF04DDD5E14CFA08( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0xBF04DDD5E14CFA08, p0, p1, p2 ) != 0; } // call 0x144C10710
	inline void ADD_ENTITY_TO_AUDIO_MIX_GROUP( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x6601767FEAC68C54, p0, p1, p2 ); } // call 0x144C10620
	inline void _0xEC9C32E731043EA8( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0xEC9C32E731043EA8, p0, p1, p2 ); } // call 0x14599A920
	inline void _0x4ADBA08B32C26691( const Guid & p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x4ADBA08B32C26691, p0, p1, p2 ); } // call 0x145B930B0
	inline void ADD_PED_TO_CONVERSATION( int p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xBBC6A9186A260B43, p0, p1, p2 ); } // call 0x144C10590
	inline int _0x11D6D35159CBF789( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x11D6D35159CBF789, p0, p1 ); } // call 0x144C10510
	inline int _0x162F83ECA6218A46( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x162F83ECA6218A46, p0, p1 ); } // call 0x145E90170
	inline int _0x0EBE4BD680AD8903( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x0EBE4BD680AD8903, p0, p1 ); } // call 0x14591AD50
	inline int _0x091882DE52B6EA54( void * p0 ) { return call::Invoke<int>( 0x091882DE52B6EA54, p0 ); } // call 0x144C10420
	inline void _0xB48309D0B2155BB0( int p0, int p1, bool p2, bool p3 ) { call::InvokeVoid( 0xB48309D0B2155BB0, p0, p1, p2, p3 ); } // call 0x144C10370
	inline int _0x363FB0C93D3B5E5D( int p0, void * p1 ) { return call::Invoke<int>( 0x363FB0C93D3B5E5D, p0, p1 ); } // call 0x144C10280
	inline int _0xFDA0BC869A81E87B( int p0, void * p1 ) { return call::Invoke<int>( 0xFDA0BC869A81E87B, p0, p1 ); } // call 0x144C10120
	inline bool _0x8E9AFE80626AEE27( const Guid & p0, int p1, const Guid & p2, int p3, int p4, int p5 ) { return call::Invoke<int>( 0x8E9AFE80626AEE27, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x144C0FFF0
	inline bool _0xFCBF9A1833FF0D29( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0xFCBF9A1833FF0D29, p0, p1, p2 ) != 0; } // call 0x144C0FED0
	inline void _0x4AE59B3EDA5FC337() { call::InvokeVoid( 0x4AE59B3EDA5FC337 ); } // call 0x144C0FEC0
	inline void _0x783FA32D64D39358() { call::InvokeVoid( 0x783FA32D64D39358 ); } // call 0x144C0FEC0
	inline void _0xE7DBA8155338C1E0() { call::InvokeVoid( 0xE7DBA8155338C1E0 ); } // call 0x144C0FEC0
	inline void _0x5DCA2E8855A8FBAB() { call::InvokeVoid( 0x5DCA2E8855A8FBAB ); } // call 0x144C0FEC0
	inline void _0x4FFB01E04EA762C6( int p0 ) { call::InvokeVoid( 0x4FFB01E04EA762C6, p0 ); } // call 0x1415183A0
	inline int _0x9A1EC039FD93F37D( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x9A1EC039FD93F37D, p0, p1, p2 ); } // call 0x144C0FAE0
	inline bool _0xDD2C81B69A33AB27( int p0 ) { return call::Invoke<int>( 0xDD2C81B69A33AB27, p0 ) != 0; } // call 0x144C0FAA0
	inline void _0x79D1FF578D38C62B( int p0, const Guid & p1 ) { call::InvokeVoid( 0x79D1FF578D38C62B, p0, p1 ); } // call 0x140350170
	inline void _0xD248BA70D9C37382( int p0 ) { call::InvokeVoid( 0xD248BA70D9C37382, p0 ); } // call 0x1458C4430
	inline void _0xEC81D1643DB667B2( int p0, const Guid & p1 ) { call::InvokeVoid( 0xEC81D1643DB667B2, p0, p1 ); } // call 0x145B38540
	inline void _0xEF18DF7F60B7E66F( int p0 ) { call::InvokeVoid( 0xEF18DF7F60B7E66F, p0 ); } // call 0x1421468B0
	inline int _0x67CFF02EF5DC43A0( int p0, int p1, bool p2, bool p3 ) { return call::Invoke<int>( 0x67CFF02EF5DC43A0, p0, p1, p2, p3 ); } // call 0x144C0FA40
	inline bool _0x454D276746C6CF29( int p0 ) { return call::Invoke<int>( 0x454D276746C6CF29, p0 ) != 0; } // call 0x144C0F9F0
	inline bool _0x18FA57490F9BD54C( int p0 ) { return call::Invoke<int>( 0x18FA57490F9BD54C, p0 ) != 0; } // call 0x145E90120
	inline void _0xAC83B9026F5A7956( int p0 ) { call::InvokeVoid( 0xAC83B9026F5A7956, p0 ); } // call 0x144C0F9A0
	inline void _0xCF10B9349B27F688( int p0, const Guid & p1 ) { call::InvokeVoid( 0xCF10B9349B27F688, p0, p1 ); } // call 0x140350170
	inline void _0xF3129B08E12A6992( int p0 ) { call::InvokeVoid( 0xF3129B08E12A6992, p0 ); } // call 0x145870F70
	inline void _0x5BCDDC748EB011D2( int p0, const Guid & p1 ) { call::InvokeVoid( 0x5BCDDC748EB011D2, p0, p1 ); } // call 0x145B34BF0
	inline void _0x28BB7619BA205458( int p0, int p1, float p2 ) { call::InvokeVoid( 0x28BB7619BA205458, p0, p1, p2 ); } // call 0x144C0F940
	inline void _0x3E1B167E817C02B3( int p0, int p1, int p2 ) { call::InvokeVoid( 0x3E1B167E817C02B3, p0, p1, p2 ); } // call 0x144C0F8E0
	inline void _0x6ABE55C01B13BF23( int p0, const Guid & p1 ) { call::InvokeVoid( 0x6ABE55C01B13BF23, p0, p1 ); } // call 0x140350170
	inline void _0x1D7887320A03644B( int p0 ) { call::InvokeVoid( 0x1D7887320A03644B, p0 ); } // call 0x144C0F850
	inline void _0x1D7161413525F8A0( int p0, const Guid & p1 ) { call::InvokeVoid( 0x1D7161413525F8A0, p0, p1 ); } // call 0x144C0F7F0
	inline void _0xDD9CFCED8AC3AD81( int p0 ) { call::InvokeVoid( 0xDD9CFCED8AC3AD81, p0 ); } // call 0x145E900D0
	inline int _0x4B41572D497CC750( int p0 ) { return call::Invoke<int>( 0x4B41572D497CC750, p0 ); } // call 0x144C0F6E0
	inline void _0x753E0E179AB2FF0F( int p0, int p1 ) { call::InvokeVoid( 0x753E0E179AB2FF0F, p0, p1 ); } // call 0x144C0F690
	inline void _0xEA1371159A8FA03D( int p0 ) { call::InvokeVoid( 0xEA1371159A8FA03D, p0 ); } // call 0x144C0F650
	inline int _0x89D2DB8B713E6164( int p0, int p1 ) { return call::Invoke<int>( 0x89D2DB8B713E6164, p0, p1 ); } // call 0x144C0F600
	inline void _0x313C58355FADCAEA( int p0 ) { call::InvokeVoid( 0x313C58355FADCAEA, p0 ); } // call 0x144C0F5C0
	inline void _0x5B7B50A4B51DBB0F( int p0, const Guid & p1 ) { call::InvokeVoid( 0x5B7B50A4B51DBB0F, p0, p1 ); } // call 0x140350170
	inline void _0x76135DBC8D4B5FD5( int p0, const Guid & p1 ) { call::InvokeVoid( 0x76135DBC8D4B5FD5, p0, p1 ); } // call 0x140350170
	inline void _0x6DFA31CE5F28660F( int p0, int p1, float p2 ) { call::InvokeVoid( 0x6DFA31CE5F28660F, p0, p1, p2 ); } // call 0x144C0F4C0
	inline void _0xEDE015BFB4DBF0BE( int p0, int p1, int p2 ) { call::InvokeVoid( 0xEDE015BFB4DBF0BE, p0, p1, p2 ); } // call 0x144C0F470
	inline void _0x536AF9217F976D97( int p0 ) { call::InvokeVoid( 0x536AF9217F976D97, p0 ); } // call 0x144C0F430
	inline bool _0xD98399CEB2DD4D4B( int p0, int p1 ) { return call::Invoke<int>( 0xD98399CEB2DD4D4B, p0, p1 ) != 0; } // call 0x144C0F3E0
	inline void _0x8CEF1452C8BFAFA2( int p0 ) { call::InvokeVoid( 0x8CEF1452C8BFAFA2, p0 ); } // call 0x142146870
	inline int _0x75974C32670BA685( int p0, bool p1 ) { return call::Invoke<int>( 0x75974C32670BA685, p0, p1 ); } // call 0x144C0EA10
	inline bool _0x89AAC13D88289B4E( int p0 ) { return call::Invoke<int>( 0x89AAC13D88289B4E, p0 ) != 0; } // call 0x145E90090
	inline void _0xA8423A60990371F0( int p0 ) { call::InvokeVoid( 0xA8423A60990371F0, p0 ); } // call 0x145E90050
	inline void _0x06400395719392FD( int p0 ) { call::InvokeVoid( 0x06400395719392FD, p0 ); } // call 0x145E90000
	inline int _0xEA8BDD2E7DA931BA( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xEA8BDD2E7DA931BA, p0, p1, p2 ); } // call 0x144C0E9C0
	inline bool _0xCC76678D9B79D22D( int p0 ) { return call::Invoke<int>( 0xCC76678D9B79D22D, p0 ) != 0; } // call 0x144C0E980
	inline bool _0xF705EC66ECA84EBE( int p0 ) { return call::Invoke<int>( 0xF705EC66ECA84EBE, p0 ) != 0; } // call 0x144C0E930
	inline void _0x8EC3AB43B3C128B2( int p0, void * p1 ) { call::InvokeVoid( 0x8EC3AB43B3C128B2, p0, p1 ); } // call 0x1458624F0
	inline void _0x7D02B81E75B54F63( int p0 ) { call::InvokeVoid( 0x7D02B81E75B54F63, p0 ); } // call 0x144C0E8F0
	inline void _0xB05553D0CDF5D425( int p0, const Guid & p1 ) { call::InvokeVoid( 0xB05553D0CDF5D425, p0, p1 ); } // call 0x144C0E890
	inline void _0xEF0DACEE0FEC2E10( int p0, int p1, float p2 ) { call::InvokeVoid( 0xEF0DACEE0FEC2E10, p0, p1, p2 ); } // call 0x144C0E830
	inline void _0xEBD41FA0EF27A74F( int p0, int p1, int p2 ) { call::InvokeVoid( 0xEBD41FA0EF27A74F, p0, p1, p2 ); } // call 0x144C0E7E0
	inline void _0x39C7B1995522E6E6( int p0, int p1 ) { call::InvokeVoid( 0x39C7B1995522E6E6, p0, p1 ); } // call 0x144C0E790
	inline bool _0xC8579021B51E200C( int p0, int p1 ) { return call::Invoke<int>( 0xC8579021B51E200C, p0, p1 ) != 0; } // call 0x144C0E750
	inline void _0xBE7D321792EBCE8B( int p0 ) { call::InvokeVoid( 0xBE7D321792EBCE8B, p0 ); } // call 0x144C0E740
	inline int _0x6D452DECAA3BF48A( int p0, int p1 ) { return call::Invoke<int>( 0x6D452DECAA3BF48A, p0, p1 ); } // call 0x144C0E6F0
	inline int _0xFBC5DA887D632DD1( int p0 ) { return call::Invoke<int>( 0xFBC5DA887D632DD1, p0 ); } // call 0x144C0E6E0
	inline bool _0x39CE54E0DDC713C1() { return call::Invoke<int>( 0x39CE54E0DDC713C1 ) != 0; } // call 0x144C0E6B0
	inline void _0x05E7E4A941827EB3() { call::InvokeVoid( 0x05E7E4A941827EB3 ); } // call 0x144C0E6A0
	inline void _0xC4758A2FB7A7EB71() { call::InvokeVoid( 0xC4758A2FB7A7EB71 ); } // call 0x144C0E670
	inline void _0xB233F62AD14982A9( int p0 ) { call::InvokeVoid( 0xB233F62AD14982A9, p0 ); } // call 0x144C0E660
	inline void _0x6ECB2086C9366752() { call::InvokeVoid( 0x6ECB2086C9366752 ); } // call 0x144C0E650
	inline bool _0xEE566962A01B2640( int p0 ) { return call::Invoke<int>( 0xEE566962A01B2640, p0 ) != 0; } // call 0x144C0E630
	inline void CANCEL_ALL_POLICE_REPORTS() { call::InvokeVoid( 0x898F4E904B06F050 ); } // call 0x144C0E620
	inline bool _0x07A9CA3BC0D587C8( int p0 ) { return call::Invoke<int>( 0x07A9CA3BC0D587C8, p0 ) != 0; } // call 0x144C0E600
	inline bool _0xF5FA75CD1DB37E7D( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0xF5FA75CD1DB37E7D, p0, p1, p2 ) != 0; } // call 0x144C0E530
	inline bool _0xBB4785FF35F169D8( const Guid & p0, int p1, bool p2, bool p3 ) { return call::Invoke<int>( 0xBB4785FF35F169D8, p0, p1, p2, p3 ) != 0; } // call 0x144C0E3F0
	inline bool _0x63864FBF4E83982E( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x63864FBF4E83982E, p0, p1 ) != 0; } // call 0x144C0E320
	inline void _CLEAR_ALL_SEAT_PREFERENCE_SLOTS( const Guid & p0 ) { call::InvokeVoid( 0x6DD87725A9C60415, p0 ); } // call 0x14596B040
	inline void CLEAR_CONVERSATION_HISTORY() { call::InvokeVoid( 0xE34E91B0CC2AE07F ); } // call 0x141A76160
	inline void _CLEAR_CONVERSATION_HISTORY_FOR_SCRIPTED_CONVERSATION( int p0 ) { call::InvokeVoid( 0xCADBD4B810AEDBD1, p0 ); } // call 0x144C0E300
	inline bool _0xBEFA10375C914966( const Guid & p0 ) { return call::Invoke<int>( 0xBEFA10375C914966, p0 ) != 0; } // call 0x144C0E270
	inline void _0x812D762A67DFAAF8( int p0 ) { call::InvokeVoid( 0x812D762A67DFAAF8, p0 ); } // call 0x144C0E250
	inline void _0xBD6EFF58FEBCBE8E( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBD6EFF58FEBCBE8E, p0, p1 ); } // call 0x145E8FFB0
	inline void _0x114F718A70422197( const Guid & p0 ) { call::InvokeVoid( 0x114F718A70422197, p0 ); } // call 0x140D35050
	inline void _0xBB80969118514B90( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xBB80969118514B90, p0, p1 ); } // call 0x144C0E180
	inline void _0x6EDC1C472F721353( int p0 ) { call::InvokeVoid( 0x6EDC1C472F721353, p0 ); } // call 0x144C0E150
	inline void _0xECE8CF69D3B02227() { call::InvokeVoid( 0xECE8CF69D3B02227 ); } // call 0x144C0E140
	inline void _0x29BCE81127E769D6( const Guid & p0 ) { call::InvokeVoid( 0x29BCE81127E769D6, p0 ); } // call 0x144C0E0C0
	inline void _0xF71B58FBDB6F515E( const Guid & p0 ) { call::InvokeVoid( 0xF71B58FBDB6F515E, p0 ); } // call 0x144C0E040
	inline int _0xE70B727DD6A7A614( int p0 ) { return call::Invoke<int>( 0xE70B727DD6A7A614, p0 ); } // call 0x144C0E010
	inline int _0x2B5C25E06CA24269( int p0, int p1 ) { return call::Invoke<int>( 0x2B5C25E06CA24269, p0, p1 ); } // call 0x144C0DFD0
	inline bool _0xEF211A4EE7D4075D( void * p0, int p1 ) { return call::Invoke<int>( 0xEF211A4EE7D4075D, p0, p1 ) != 0; } // call 0x144C0DB40
	inline void PLAY_PAIN( const Guid & p0, int p1, float p2, bool p3 ) { call::InvokeVoid( 0xFC75A31343651E99, p0, p1, p2, p3 ); } // call 0x144C0DA60
	inline bool _0x752A35F2866CD4A8( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x752A35F2866CD4A8, p0, p1 ) != 0; } // call 0x144C0D940
	inline bool PLAY_AMBIENT_SPEECH_FROM_POSITION_NATIVE( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x12CC81BA129BFFE8, p0, p1 ) != 0; } // call 0x144C0D8C0
	inline bool PLAY_PED_AMBIENT_SPEECH_NATIVE( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0xD72BDB9D71FB0122, p0, p1 ) != 0; } // call 0x144C0D280
	inline bool _0x6E60C14FB1196778( int p0, void * p1, int p2, int p3, bool p4 ) { return call::Invoke<int>( 0x6E60C14FB1196778, p0, p1, p2, p3, p4 ) != 0; } // call 0x144C0D080
	inline bool _0xC66E5C39D8F38065( const Guid & p0, int p1, int p2, bool p3, int p4, int p5, void * p6, int p7 ) { return call::Invoke<int>( 0xC66E5C39D8F38065, p0, p1, p2, p3, p4, p5, p6, p7 ) != 0; } // call 0x144C0C590
	inline Guid _0x9E922CE01563A2C8() { return call::Invoke<Guid>( 0x9E922CE01563A2C8 ); } // call 0x1458742C0
	inline bool _0x584C4944E94361AA( int p0, int p1 ) { return call::Invoke<int>( 0x584C4944E94361AA, p0, p1 ) != 0; } // call 0x144C0C580
	inline bool _0x424921CA61574C02( int p0, int p1 ) { return call::Invoke<int>( 0x424921CA61574C02, p0, p1 ) != 0; } // call 0x144C0C4B0
	inline bool CREATE_NEW_SCRIPTED_CONVERSATION( int p0 ) { return call::Invoke<int>( 0xA8D551A92D36E5F4, p0 ) != 0; } // call 0x144C0C4A0
	inline int _CREATE_NEW_SCRIPTED_PED_AMBIENT_SPEECH( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x9C643B9A8D1B2E3B, p0, p1 ); } // call 0x144C0C480
	inline void DEACTIVATE_AUDIO_SLOWMO_MODE( int p0 ) { call::InvokeVoid( 0x4CD9D3A92239CA2A, p0 ); } // call 0x144C0C450
	inline void _0x5228E1BFB8B1B049( bool p0 ) { call::InvokeVoid( 0x5228E1BFB8B1B049, p0 ); } // call 0x144C0C3E0
	inline void _0xEB9443B72FDDEC28( void * p0, bool p1 ) { call::InvokeVoid( 0xEB9443B72FDDEC28, p0, p1 ); } // call 0x1458061D0
	inline bool DOES_CONTEXT_EXIST_FOR_THIS_PED( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x686575CC36EAAA0C, p0, p1, p2 ) != 0; } // call 0x144C0C390
	inline bool DOES_PLAYER_VEH_HAVE_RADIO() { return call::Invoke<int>( 0x0045375EEF69681D ) != 0; } // call 0x144C0C360
	inline bool DOES_SCRIPTED_COVER_POINT_EXIST_AT_COORDS( const Guid & p0, const Vec3 & p1, int p2, int p3 ) { return call::Invoke<int>( 0xAAE34B2F8AF34C8E, p0, p1, p2, p3 ) != 0; } // call 0x144C0C2E0
	inline void SET_VEHICLE_CONVERSATIONS_PERSIST( bool p0, bool p1, bool p2 ) { call::InvokeVoid( 0x13832A0BA744C884, p0, p1, p2 ); } // call 0x144C0C2D0
	inline void DROP_AMBIENT_PROP( const Guid & p0 ) { call::InvokeVoid( 0x16949799D9A3FD3A, p0 ); } // call 0x144C0C290
	inline bool _0xE986E78B94B9F40F( const Guid & p0 ) { return call::Invoke<int>( 0xE986E78B94B9F40F, p0 ) != 0; } // call 0x144C0C1C0
	inline void _0xD7E6EB2F7F2ABEB3( const Guid & p0, int p1 ) { call::InvokeVoid( 0xD7E6EB2F7F2ABEB3, p0, p1 ); } // call 0x144C0C180
	inline void ENABLE_STALL_WARNING_SOUNDS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9808304D3EA6F829, p0, p1 ); } // call 0x144C0C120
	inline Guid _0x13B739484ECAD9A9( const Guid & p0, bool p1 ) { return call::Invoke<Guid>( 0x13B739484ECAD9A9, p0, p1 ); } // call 0x144C0BE30
	inline int _0x4561E0BA4D1CE9CA( const Guid & p0 ) { return call::Invoke<int>( 0x4561E0BA4D1CE9CA, p0 ); } // call 0x144C0BD00
	inline int _0x2698153DBC2B0B9A( const Guid & p0 ) { return call::Invoke<int>( 0x2698153DBC2B0B9A, p0 ); } // call 0x144C0BBD0
	inline void * _0x9537FF710F2109A1( const Guid & p0 ) { return call::Invoke<void *>( 0x9537FF710F2109A1, p0 ); } // call 0x144C0BB50
	inline void _0x998A94AA11CD5714( int p0, int p1 ) { call::InvokeVoid( 0x998A94AA11CD5714, p0, p1 ); } // call 0x144C0BB20
	inline void _0xEC7A2C2F79854901( int p0 ) { call::InvokeVoid( 0xEC7A2C2F79854901, p0 ); } // call 0x144C0BAE0
	inline void * GET_AMBIENT_VOICE_NAME_HASH( const Guid & p0 ) { return call::Invoke<void *>( 0xAB0564C417F0A05F, p0 ); } // call 0x145B6A230
	inline int GET_ATTRIBUTE_RANK( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xD6FBF21F5B371DC1, p0, p1 ); } // call 0x14594F070
	inline int _0x5BEA2E0B99571F5A( int p0, int p1 ) { return call::Invoke<int>( 0x5BEA2E0B99571F5A, p0, p1 ); } // call 0x144C08FC0
	inline float _0xBD161DCEA2827A85( int p0 ) { return call::Invoke<float>( 0xBD161DCEA2827A85, p0 ); } // call 0x144C08F70
	inline int _0x82C12348BE8EF532( int p0 ) { return call::Invoke<int>( 0x82C12348BE8EF532, p0 ); } // call 0x144C08F20
	inline float _0xC5B48E0FBDE625BF( int p0 ) { return call::Invoke<float>( 0xC5B48E0FBDE625BF, p0 ); } // call 0x144C08ED0
	inline float _0x9F04FC8DDB7DC4CA( int p0 ) { return call::Invoke<float>( 0x9F04FC8DDB7DC4CA, p0 ); } // call 0x144C08E80
	inline bool _0xD41444646B7800A2( const Guid & p0, int p1, void * p2, void * p3 ) { return call::Invoke<int>( 0xD41444646B7800A2, p0, p1, p2, p3 ) != 0; } // call 0x144C08A50
	inline int _0xBAA8C2B9A8A70C35( const Guid & p0 ) { return call::Invoke<int>( 0xBAA8C2B9A8A70C35, p0 ); } // call 0x144C089E0
	inline int _0x6CAB093019D8AB2F( const Guid & p0 ) { return call::Invoke<int>( 0x6CAB093019D8AB2F, p0 ); } // call 0x144C08990
	inline int _0x4566140E698983A5( const Guid & p0 ) { return call::Invoke<int>( 0x4566140E698983A5, p0 ); } // call 0x144C088C0
	inline bool _0x2D6C7D8A73506B74( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x2D6C7D8A73506B74, p0, p1 ) != 0; } // call 0x1458CBD30
	inline float _0x93D7D93C96518E53( const Guid & p0 ) { return call::Invoke<float>( 0x93D7D93C96518E53, p0 ); } // call 0x144C08830
	inline int _0x383462BD52AD0E50( const Guid & p0 ) { return call::Invoke<int>( 0x383462BD52AD0E50, p0 ); } // call 0x144C08790
	inline int _0x54A9D57ABE784094( const Guid & p0 ) { return call::Invoke<int>( 0x54A9D57ABE784094, p0 ); } // call 0x144C08720
	inline Guid _0xBB2C8FCDBC316DF1( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<Guid>( 0xBB2C8FCDBC316DF1, p0, p1, p2 ); } // call 0x144C08610
	inline bool _0xEE2CB9F59BC22092( const Guid & p0, bool p1, bool p2, void * p3, const Guid & p4, void * p5 ) { return call::Invoke<int>( 0xEE2CB9F59BC22092, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x144C08520
	inline bool IS_AMBIENT_SPEECH_DISABLED( const Guid & p0 ) { return call::Invoke<int>( 0x95D3C0006CD3D2F6, p0 ) != 0; } // call 0x145E8FF80
	inline bool _0xB2170824FAB89C21( const Guid & p0 ) { return call::Invoke<int>( 0xB2170824FAB89C21, p0 ) != 0; } // call 0x144C084C0
	inline bool _0xC02AB9DC172DC0E7( const Guid & p0 ) { return call::Invoke<int>( 0xC02AB9DC172DC0E7, p0 ) != 0; } // call 0x144C08490
	inline bool _0xD7F9C3F341479E19( const Guid & p0 ) { return call::Invoke<int>( 0xD7F9C3F341479E19, p0 ) != 0; } // call 0x144C08460
	inline int _GET_LAST_PLAYED_SPEECH_FOR_PED( const Guid & p0 ) { return call::Invoke<int>( 0x897996699400483D, p0 ); } // call 0x145E8FF40
	inline Guid _0x9170E0AFEAD12E4A( int p0, int p1 ) { return call::Invoke<Guid>( 0x9170E0AFEAD12E4A, p0, p1 ); } // call 0x144C083F0
	inline bool _0x5B3F2FC4B516FABC() { return call::Invoke<int>( 0x5B3F2FC4B516FABC ) != 0; } // call 0x144C083B0
	inline int GET_MUSIC_PLAYTIME() { return call::Invoke<int>( 0x3BEBAF84185F2DC2 ); } // call 0x144C083A0
	inline int GET_NUM_UNLOCKED_RADIO_STATIONS() { return call::Invoke<int>( 0xAF1FE2180E9DF134 ); } // call 0x144C08390
	inline bool _0xD081442414BA38CE( int p0, void * p1 ) { return call::Invoke<int>( 0xD081442414BA38CE, p0, p1 ) != 0; } // call 0x144C07FF0
	inline Guid _GET_PED_IN_TRANSPORT_SEAT( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0xE5C12AEA0013B4F5, p0, p1 ); } // call 0x144C07FC0
	inline Guid _0x9272C400555EBD7D( const Guid & p0 ) { return call::Invoke<Guid>( 0x9272C400555EBD7D, p0 ); } // call 0x145E8FEE0
	inline int _0x16DB948F087643BE() { return call::Invoke<int>( 0x16DB948F087643BE ); } // call 0x144C07FB0
	inline int _0x94CF96E6CE45C1FD() { return call::Invoke<int>( 0x94CF96E6CE45C1FD ); } // call 0x144C07F70
	inline bool _0x53342055DCF38688( bool p0 ) { return call::Invoke<int>( 0x53342055DCF38688, p0 ) != 0; } // call 0x144C07F20
	inline int GET_PLAYER_RADIO_STATION_INDEX() { return call::Invoke<int>( 0x3F95236C1750883B ); } // call 0x144C07EA0
	inline int _0x56C92433B5671DD7( const Guid & p0 ) { return call::Invoke<int>( 0x56C92433B5671DD7, p0 ); } // call 0x144C07E40
	inline void _0x677FF584DDFB6EF5( int p0, void * p1 ) { call::InvokeVoid( 0x677FF584DDFB6EF5, p0, p1 ); } // call 0x144C07E20
	inline int GET_RADIO_STATION_NAME( int p0 ) { return call::Invoke<int>( 0xFB9357464D7135EA, p0 ); } // call 0x144C07DD0
	inline int GET_CURRENT_SCRIPTED_CONVERSATION_LINE( int p0 ) { return call::Invoke<int>( 0x76F3D6A5B7FCA811, p0 ); } // call 0x144C07D80
	inline bool _0x26235DCA888C4321( int p0 ) { return call::Invoke<int>( 0x26235DCA888C4321, p0 ) != 0; } // call 0x144C07D20
	inline int _0x51CEE2CDCBA34CD2( int p0 ) { return call::Invoke<int>( 0x51CEE2CDCBA34CD2, p0 ); } // call 0x144C07CE0
	inline int _0x70389ECAE656117C( int p0 ) { return call::Invoke<int>( 0x70389ECAE656117C, p0 ); } // call 0x144C07CB0
	inline int _0xEABE5875CDD97EE6( int p0 ) { return call::Invoke<int>( 0xEABE5875CDD97EE6, p0 ); } // call 0x144C07C70
	inline int _0x61728345F34C2E6E( int p0 ) { return call::Invoke<int>( 0x61728345F34C2E6E, p0 ); } // call 0x144C07C40
	inline int GET_SEAT_PED_IS_USING( const Guid & p0 ) { return call::Invoke<int>( 0xDDD5FF1AB18934A8, p0 ); } // call 0x142146820
	inline Guid _0x169B4BAFDAB4FDBE( int p0, int p1 ) { return call::Invoke<Guid>( 0x169B4BAFDAB4FDBE, p0, p1 ); } // call 0x144C07BD0
	inline int _0x0982690E6B551B14( int p0, int p1 ) { return call::Invoke<int>( 0x0982690E6B551B14, p0, p1 ); } // call 0x144C07B80
	inline int _0xEB2F15F6F8C0A648( int p0 ) { return call::Invoke<int>( 0xEB2F15F6F8C0A648, p0 ); } // call 0x144C07B70
	inline int _0x9818AC1135F0161E( int p0 ) { return call::Invoke<int>( 0x9818AC1135F0161E, p0 ); } // call 0x144C07B60
	inline void _0xCA9809B20288AFF2( const Guid & p0, int p1, void * p2, void * p3 ) { call::InvokeVoid( 0xCA9809B20288AFF2, p0, p1, p2, p3 ); } // call 0x144C07AE0
	inline bool GET_TRANSPORT_CONFIG_FLAG( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x33E332430C7D36D3, p0, p1 ) != 0; } // call 0x145E8FE70
	inline Guid GET_VEHICLE_PED_IS_ENTERING( const Guid & p0, int p1 ) { return call::Invoke<Guid>( 0x27C85A0306D96E51, p0, p1 ); } // call 0x142146630
	inline int _0x33D8038EC5429B60( const Guid & p0 ) { return call::Invoke<int>( 0x33D8038EC5429B60, p0 ); } // call 0x1417F1F60
	inline void INTERRUPT_CONVERSATION( int p0, const Guid & p1, int p2, int p3, int p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0xA3A3D0595FE75ED1, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144C07A50
	inline bool _0x5CA5CEF4405ADB37( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x5CA5CEF4405ADB37, p0, p1 ) != 0; } // call 0x144C079F0
	inline bool IS_AMBIENT_SPEECH_PLAYING( const Guid & p0 ) { return call::Invoke<int>( 0x66F840526F8D374B, p0 ) != 0; } // call 0x144C079B0
	inline bool _0x900CAA52D9109732( int p0 ) { return call::Invoke<int>( 0x900CAA52D9109732, p0 ) != 0; } // call 0x144C07980
	inline bool _0x09AEDBC5D4EFE526() { return call::Invoke<int>( 0x09AEDBC5D4EFE526 ) != 0; } // call 0x144C07970
	inline bool _0xF9B42C6F01A39E88( bool p0 ) { return call::Invoke<int>( 0xF9B42C6F01A39E88, p0 ) != 0; } // call 0x144C07940
	inline bool _0xA284EF8E7B88B751( bool p0 ) { return call::Invoke<int>( 0xA284EF8E7B88B751, p0 ) != 0; } // call 0x144C07910
	inline bool _0x6BB86CE0A5ECA795( bool p0 ) { return call::Invoke<int>( 0x6BB86CE0A5ECA795, p0 ) != 0; } // call 0x144C078E0
	inline bool _0x52E7C592801CC7D8( bool p0 ) { return call::Invoke<int>( 0x52E7C592801CC7D8, p0 ) != 0; } // call 0x144C078B0
	inline bool _IS_ANY_CONVERSATION_PLAYING( bool p0 ) { return call::Invoke<int>( 0x0FE6A1905D353621, p0 ) != 0; } // call 0x1421467E0
	inline bool IS_ANY_SPEECH_PLAYING( const Guid & p0 ) { return call::Invoke<int>( 0xA05C61368D6F8DCA, p0 ) != 0; } // call 0x1421467B0
	inline bool _0xBF3948AADF480964( int p0 ) { return call::Invoke<int>( 0xBF3948AADF480964, p0 ) != 0; } // call 0x144C078A0
	inline bool _0xBE5C23272279A9D1( int p0 ) { return call::Invoke<int>( 0xBE5C23272279A9D1, p0 ) != 0; } // call 0x144C07890
	inline bool _0x5729033625EDA6F2() { return call::Invoke<int>( 0x5729033625EDA6F2 ) != 0; } // call 0x141D7B350
	inline bool _0x74C4241B2912BA19( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x74C4241B2912BA19, p0, p1 ) != 0; } // call 0x144C07840
	inline bool _0x58F42912BE725C5A( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x58F42912BE725C5A, p0, p1 ) != 0; } // call 0x144C077E0
	inline bool _0x16F651EFEC6190D0( int p0 ) { return call::Invoke<int>( 0x16F651EFEC6190D0, p0 ) != 0; } // call 0x144C077B0
	inline bool _0x89839F28C39A7645() { return call::Invoke<int>( 0x89839F28C39A7645 ) != 0; } // call 0x144C07790
	inline bool AUDIO_IS_MUSIC_PLAYING() { return call::Invoke<int>( 0xB01105C17BA003C5 ) != 0; } // call 0x144C07780
	inline bool _0xAB5BBB5919FF09E0() { return call::Invoke<int>( 0xAB5BBB5919FF09E0 ) != 0; } // call 0x144C07780
	inline bool IS_MISSION_NEWS_STORY_UNLOCKED( int p0 ) { return call::Invoke<int>( 0xA4B4E78B991B640A, p0 ) != 0; } // call 0x1417A8BC0
	inline bool _0x2C947385734B6018( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x2C947385734B6018, p0, p1 ) != 0; } // call 0x145E8FD80
	inline bool IS_PED_ENTERING_ANY_TRANSPORT( const Guid & p0 ) { return call::Invoke<int>( 0x06D92CB2E2B94BE8, p0 ) != 0; } // call 0x140D761A0
	inline bool IS_PED_ENTERING_TRANSPORT( const Guid & p0, const Guid & p1, bool p2 ) { return call::Invoke<int>( 0xF403FF699E619C67, p0, p1, p2 ) != 0; } // call 0x1421466D0
	inline bool IS_PED_EXITING_TRANSPORT( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x9FEA8FB799F9C643, p0, p1 ) != 0; } // call 0x144C076D0
	inline bool IS_PED_GETTING_INTO_A_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0xA8DDB87144F9D4D4, p0 ) != 0; } // call 0x144C07690
	inline bool IS_PED_ON_SPECIFIC_VEHICLE( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0xA650C44D13A0991B, p0, p1 ) != 0; } // call 0x144C06D20
	inline bool IS_PED_ON_VEHICLE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x8671A054988DD514, p0, p1 ) != 0; } // call 0x144C069B0
	inline bool _0xEC62D94C3159124C( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xEC62D94C3159124C, p0, p1, p2 ) != 0; } // call 0x140D35050
	inline bool _0xBF558117C8A3D062( const Guid & p0 ) { return call::Invoke<int>( 0xBF558117C8A3D062, p0 ) != 0; } // call 0x144C06960
	inline bool _IS_PED_IN_ANY_CONVERSATION( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xEE263907AB4E780E, p0, p1 ) != 0; } // call 0x142146610
	inline bool IS_PED_IN_CURRENT_CONVERSATION( int p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0xE70BFDF3FB616C80, p0, p1, p2 ) != 0; } // call 0x144C068F0
	inline bool IS_PED_IN_VEHICLE( const Guid & p0, const Guid & p1, bool p2, bool p3, int p4 ) { return call::Invoke<int>( 0xD86446245C11B5F8, p0, p1, p2, p3, p4 ) != 0; } // call 0x1407BA630
	inline bool _IS_PED_IN_ANY_VEHICLE( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x24A8C3D71998EF09, p0, p1 ) != 0; } // call 0x142146480
	inline bool IS_PED_JUMPING_OUT_OF_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0xDFBB49C9BCC22001, p0 ) != 0; } // call 0x144C06890
	inline bool _IS_PED_ON_TRANSPORT_ENTITY( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x1231FF17EA610A49, p0, p1 ) != 0; } // call 0x144C067C0
	inline bool _0xFEFB9B03C69ACE9A( const Guid & p0 ) { return call::Invoke<int>( 0xFEFB9B03C69ACE9A, p0 ) != 0; } // call 0x144C06780
	inline bool IS_PED_SITTING_IN_ANY_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0x124601077D955A79, p0 ) != 0; } // call 0x145E8FC30
	inline bool IS_PED_SITTING_IN_VEHICLE( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x86DCF03D57F755E2, p0, p1 ) != 0; } // call 0x1407BA630
	inline bool _0xEA1AD4B9D17F9CB9( const Guid & p0 ) { return call::Invoke<int>( 0xEA1AD4B9D17F9CB9, p0 ) != 0; } // call 0x140FD13D0
	inline bool _0xBE80DABA3149E5B4( const Guid & p0, void * p1, void * p2 ) { return call::Invoke<int>( 0xBE80DABA3149E5B4, p0, p1, p2 ) != 0; } // call 0x140D35050
	inline bool IS_PED_TRYING_TO_ENTER_A_LOCKED_VEHICLE( const Guid & p0 ) { return call::Invoke<int>( 0x201A0973BB2D72A2, p0 ) != 0; } // call 0x145E8FB70
	inline bool _0x2F6EB4591092CCC0( const Guid & p0 ) { return call::Invoke<int>( 0x2F6EB4591092CCC0, p0 ) != 0; } // call 0x144C06550
	inline bool _0x98D2B14C164B654D( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x98D2B14C164B654D, p0, p1 ) != 0; } // call 0x142146410
	inline bool _0x4209689154932E5E( const Guid & p0 ) { return call::Invoke<int>( 0x4209689154932E5E, p0 ) != 0; } // call 0x145F360D0
	inline bool _0x5410392A22E7E34D( const Guid & p0 ) { return call::Invoke<int>( 0x5410392A22E7E34D, p0 ) != 0; } // call 0x144C064F0
	inline bool IS_RADIO_RETUNING() { return call::Invoke<int>( 0xB5DEB19A5EAE58C6 ) != 0; } // call 0x144C064C0
	inline bool _0xF1FD815062F68265( int p0, int p1 ) { return call::Invoke<int>( 0xF1FD815062F68265, p0, p1 ) != 0; } // call 0x144C06480
	inline bool _0x49243ABE3D72C715( int p0 ) { return call::Invoke<int>( 0x49243ABE3D72C715, p0 ) != 0; } // call 0x144C06470
	inline bool _0x3228AB1245B77A2D() { return call::Invoke<int>( 0x3228AB1245B77A2D ) != 0; } // call 0x144C06460
	inline bool _0x621221D12B11A7C3() { return call::Invoke<int>( 0x621221D12B11A7C3 ) != 0; } // call 0x144C06450
	inline bool _IS_SCRIPTED_CONVERSATION_CREATED( int p0 ) { return call::Invoke<int>( 0x282AFA82276AFB26, p0 ) != 0; } // call 0x144C06420
	inline bool IS_AUDIO_SCENE_ACTIVE( int p0 ) { return call::Invoke<int>( 0x5BFCB7262F8CF3E0, p0 ) != 0; } // call 0x144C063D0
	inline bool IS_SCRIPTED_CONVERSATION_LOADED( int p0 ) { return call::Invoke<int>( 0x858898C820F2AB41, p0 ) != 0; } // call 0x144C063A0
	inline bool _IS_SCRIPTED_CONVERSION_ONGOING( int p0 ) { return call::Invoke<int>( 0xF5F5E1980FE3A8F1, p0 ) != 0; } // call 0x144C06360
	inline bool IS_SCRIPTED_CONVERSATION_PLAYING( int p0 ) { return call::Invoke<int>( 0xD099E30AE1338986, p0 ) != 0; } // call 0x144C06320
	inline bool IS_SCRIPTED_SPEECH_PLAYING( const Guid & p0 ) { return call::Invoke<int>( 0x338F7B0B33655E72, p0 ) != 0; } // call 0x1421463D0
	inline bool _0xA4426235FB123C00( const Guid & p0 ) { return call::Invoke<int>( 0xA4426235FB123C00, p0 ) != 0; } // call 0x144C062E0
	inline bool _0x80B98DC511564F4E( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x80B98DC511564F4E, p0, p1 ) != 0; } // call 0x144C06280
	inline bool _0x22214561CB1D710E( const Guid & p0 ) { return call::Invoke<int>( 0x22214561CB1D710E, p0 ) != 0; } // call 0x145896DA0
	inline bool _IS_TRANSPORT_SEAT_OCCUPIED( const Guid & p0, int p1 ) { return call::Invoke<int>( 0xC2F89CE1D1D1F9FD, p0, p1 ) != 0; } // call 0x144C06090
	inline bool _0xAC4B03AA1BBE659C( const Guid & p0 ) { return call::Invoke<int>( 0xAC4B03AA1BBE659C, p0 ) != 0; } // call 0x144C06050
	inline void KNOCK_PED_OFF_VEHICLE( const Guid & p0 ) { call::InvokeVoid( 0x83D657BEBA443458, p0 ); } // call 0x144C05E30
	inline void _0xB678156C2721AF31( int p0 ) { call::InvokeVoid( 0xB678156C2721AF31, p0 ); } // call 0x144C05E20
	inline void _0x22D9B7EEC3D13712( int p0, int p1 ) { call::InvokeVoid( 0x22D9B7EEC3D13712, p0, p1 ); } // call 0x144C05DF0
	inline void _0x4F4A39ADD16BF546( int p0 ) { call::InvokeVoid( 0x4F4A39ADD16BF546, p0 ); } // call 0x144C05DC0
	inline void _0x37C2A57BF1776B43() { call::InvokeVoid( 0x37C2A57BF1776B43 ); } // call 0x144C05DB0
	inline void _0x6E1B592683AFCE7D() { call::InvokeVoid( 0x6E1B592683AFCE7D ); } // call 0x144C05DA0
	inline void _0x002A59EEA87021CF( int p0 ) { call::InvokeVoid( 0x002A59EEA87021CF, p0 ); } // call 0x144C05D90
	inline void _0x732F3E594FEF9A13( int p0 ) { call::InvokeVoid( 0x732F3E594FEF9A13, p0 ); } // call 0x144C05D90
	inline void _0x44A83F2D92D708CB( const Guid & p0, int p1 ) { call::InvokeVoid( 0x44A83F2D92D708CB, p0, p1 ); } // call 0x144C05CE0
	inline void _0x0F03683D848CC760( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0F03683D848CC760, p0, p1 ); } // call 0x144C05C70
	inline void _0x4B847FD75D0C01AA( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4B847FD75D0C01AA, p0, p1 ); } // call 0x144C05C00
	inline void _0x6508903FCB3FEE66( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6508903FCB3FEE66, p0, p1 ); } // call 0x140D35050
	inline void PAUSE_SCRIPTED_CONVERSATION( int p0, bool p1, bool p2, bool p3, bool p4 ) { call::InvokeVoid( 0x9328D4ED7ACF5288, p0, p1, p2, p3, p4 ); } // call 0x144C05B00
	inline int _0x8B8397A4EF56FD70( int p0 ) { return call::Invoke<int>( 0x8B8397A4EF56FD70, p0 ); } // call 0x144C05AA0
	inline int _PLAY_SOUND_FROM_SCRIPTED_PED_AMBIENT_SPEECH( int p0 ) { return call::Invoke<int>( 0xC38393964E7013EC, p0 ); } // call 0x144C05A90
	inline void _0x0E476E913B7E5DC2( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x0E476E913B7E5DC2, p0, p1, p2 ); } // call 0x144C05A40
	inline int _0x2CD66CE71C0564AB( int p0 ) { return call::Invoke<int>( 0x2CD66CE71C0564AB, p0 ); } // call 0x144C05A00
	inline bool _0x572591FA22E2583C( int p0 ) { return call::Invoke<int>( 0x572591FA22E2583C, p0 ) != 0; } // call 0x144C059B0
	inline bool _0x0D4C773BA6E9C6E8( int p0, void * p1 ) { return call::Invoke<int>( 0x0D4C773BA6E9C6E8, p0, p1 ) != 0; } // call 0x144C05960
	inline bool _PUSH_ENTITY_AUDIO_SETTINGS( const Guid & p0, void * p1 ) { return call::Invoke<int>( 0x334FA1E99A0A0520, p0, p1 ) != 0; } // call 0x141976EC0
	inline bool _0x9204CFC4E4C4BC4B( void * p0 ) { return call::Invoke<int>( 0x9204CFC4E4C4BC4B, p0 ) != 0; } // call 0x144C057B0
	inline bool _0x9D27516D9F8BE4F7( void * p0 ) { return call::Invoke<int>( 0x9D27516D9F8BE4F7, p0 ) != 0; } // call 0x144C05760
	inline bool _0xE97A422A2EF46064( int p0, const Guid & p1 ) { return call::Invoke<int>( 0xE97A422A2EF46064, p0, p1 ) != 0; } // call 0x144C056E0
	inline bool _0xD9C01B4B8F539DCA( const Guid & p0, const Guid & p1, int p2, int p3 ) { return call::Invoke<int>( 0xD9C01B4B8F539DCA, p0, p1, p2, p3 ) != 0; } // call 0x144C05370
	inline bool _0x6BB578E4FC89D874( const Guid & p0 ) { return call::Invoke<int>( 0x6BB578E4FC89D874, p0 ) != 0; } // call 0x144C05300
	inline bool _0x30378601D0006082( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x30378601D0006082, p0, p1 ) != 0; } // call 0x144C05220
	inline bool _0x3020D780C1CFFDD7( const Guid & p0, const Guid & p1 ) { return call::Invoke<int>( 0x3020D780C1CFFDD7, p0, p1 ) != 0; } // call 0x144C05160
	inline bool _0x45C3A922203A309E( const Guid & p0, const Guid & p1, int p2 ) { return call::Invoke<int>( 0x45C3A922203A309E, p0, p1, p2 ) != 0; } // call 0x144C04F30
	inline bool _0xF625BBF071B1E61D( const Guid & p0, const Guid & p1, int p2, int p3 ) { return call::Invoke<int>( 0xF625BBF071B1E61D, p0, p1, p2, p3 ) != 0; } // call 0x144C04B70
	inline void _0x5856A33AB305C4EB( int p0, void * p1 ) { call::InvokeVoid( 0x5856A33AB305C4EB, p0, p1 ); } // call 0x144C04AD0
	inline void _0x53B5B8096C181FAB( int p0 ) { call::InvokeVoid( 0x53B5B8096C181FAB, p0 ); } // call 0x144C04AC0
	inline void _0x214EBCB20C3E758F( int p0 ) { call::InvokeVoid( 0x214EBCB20C3E758F, p0 ); } // call 0x144C04AB0
	inline void _0x0207ADBAA8BE3B91( void * p0, int p1 ) { call::InvokeVoid( 0x0207ADBAA8BE3B91, p0, p1 ); } // call 0x144C049E0
	inline void _0xD3DCFAF693C353C9( void * p0, int p1 ) { call::InvokeVoid( 0xD3DCFAF693C353C9, p0, p1 ); } // call 0x144C04860
	inline void _0xC76DC72F6AB0DF3F( int p0, int p1, int p2 ) { call::InvokeVoid( 0xC76DC72F6AB0DF3F, p0, p1, p2 ); } // call 0x144C04850
	inline void _0x5BAB380BB336F715( int p0 ) { call::InvokeVoid( 0x5BAB380BB336F715, p0 ); } // call 0x144C04840
	inline void _0xBF1F301F1932F48A( int p0, int p1 ) { call::InvokeVoid( 0xBF1F301F1932F48A, p0, p1 ); } // call 0x144C04830
	inline bool _0x8CA0A2F245D5AFB7( int p0, int p1 ) { return call::Invoke<int>( 0x8CA0A2F245D5AFB7, p0, p1 ) != 0; } // call 0x144C047F0
	inline void REMOVE_ENTITY_FROM_AUDIO_MIX_GROUP( const Guid & p0, float p1 ) { call::InvokeVoid( 0x3BE0D15FE714B730, p0, p1 ); } // call 0x144C04740
	inline bool _0xA39D75E25DCB8010( const Guid & p0 ) { return call::Invoke<int>( 0xA39D75E25DCB8010, p0 ) != 0; } // call 0x144C046B0
	inline bool _0x4ED9D3B85094E07B( const Guid & p0 ) { return call::Invoke<int>( 0x4ED9D3B85094E07B, p0 ) != 0; } // call 0x144C04620
	inline void _0x9F1FFE9FE0A16300( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9F1FFE9FE0A16300, p0, p1 ); } // call 0x144C04560
	inline void _0xAEE011216AFA9AF6( const Guid & p0, const Guid & p1, bool p2 ) { call::InvokeVoid( 0xAEE011216AFA9AF6, p0, p1, p2 ); } // call 0x144C044F0
	inline void _0x3F23BABC5DC9BDD9( int p0 ) { call::InvokeVoid( 0x3F23BABC5DC9BDD9, p0 ); } // call 0x144C044E0
	inline void _0xA6F645B457C34993( int p0, int p1 ) { call::InvokeVoid( 0xA6F645B457C34993, p0, p1 ); } // call 0x144C044D0
	inline void _0xFDCAF8B7B65A82CA( int p0 ) { call::InvokeVoid( 0xFDCAF8B7B65A82CA, p0 ); } // call 0x14199CCC0
	inline void _0x24CC9013A3AFB4F1( int p0 ) { call::InvokeVoid( 0x24CC9013A3AFB4F1, p0 ); } // call 0x144C044C0
	inline void _0x134DBE063DED7CF7( const Guid & p0, int p1 ) { call::InvokeVoid( 0x134DBE063DED7CF7, p0, p1 ); } // call 0x144C04460
	inline void _0x5F6457FA0A39DB7F() { call::InvokeVoid( 0x5F6457FA0A39DB7F ); } // call 0x144C043E0
	inline void _0x06CF752F2E7B4B9C( const Guid & p0, void * p1, int p2 ) { call::InvokeVoid( 0x06CF752F2E7B4B9C, p0, p1, p2 ); } // call 0x144C04330
	inline void RESET_PED_LAST_VEHICLE( const Guid & p0 ) { call::InvokeVoid( 0x9572274444721730, p0 ); } // call 0x144C042E0
	inline void _0xBA72CB3202816A36( int p0 ) { call::InvokeVoid( 0xBA72CB3202816A36, p0 ); } // call 0x144C04290
	inline bool _0x9C96C0E5219EB926( int p0, int p1 ) { return call::Invoke<int>( 0x9C96C0E5219EB926, p0, p1 ) != 0; } // call 0x144C04200
	inline bool _0xC7AD452EE867FB7E( int p0, float p1 ) { return call::Invoke<int>( 0xC7AD452EE867FB7E, p0, p1 ) != 0; } // call 0x144C04160
	inline void RELEASE_SCRIPT_AUDIO_BANK() { call::InvokeVoid( 0x1AED1E50F066E3A8 ); } // call 0x144C04130
	inline void _0x86D46EAE7127A875( const Guid & p0, int p1 ) { call::InvokeVoid( 0x86D46EAE7127A875, p0, p1 ); } // call 0x144C04000
	inline void SET_AMBIENT_ZONE_STATE( int p0, bool p1, bool p2 ) { call::InvokeVoid( 0xAFF7A1B9425F81A6, p0, p1, p2 ); } // call 0x144C03FF0
	inline void _0xA69487C411F10BD8( int p0, int p1, float p2, bool p3 ) { call::InvokeVoid( 0xA69487C411F10BD8, p0, p1, p2, p3 ); } // call 0x144C03F00
	inline void _SET_RENDERER_LIGHT_FLAG_12594( bool p0 ) { call::InvokeVoid( 0x803612909A30AB6B, p0 ); } // call 0x144C03EF0
	inline void SET_ARTIFICIAL_LIGHTS_STATE( bool p0 ) { call::InvokeVoid( 0x48AD9944E854D3CD, p0 ); } // call 0x145F360C0
	inline void SET_ARTIFICIAL_VEHICLE_LIGHTS_STATE( bool p0 ) { call::InvokeVoid( 0xF3A4CABAD7CC3D19, p0 ); } // call 0x145F360B0
	inline void _0x89BDC75BE9528797( const Guid & p0, int p1 ) { call::InvokeVoid( 0x89BDC75BE9528797, p0, p1 ); } // call 0x145A6B430
	inline void SET_ATTRIBUTE_BASE_RANK( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0xA2B82B1AA25ED1FD, p0, p1, p2 ); } // call 0x144C03EE0
	inline void _0x0B980F3A6C922340( int p0, bool p1 ) { call::InvokeVoid( 0x0B980F3A6C922340, p0, p1 ); } // call 0x144C03EA0
	inline void _SET_WHISTLE_CONFIG_FOR_PED( const Guid & p0, int p1, float p2 ) { call::InvokeVoid( 0x7439640C669C97E5, p0, p1, p2 ); } // call 0x144C03E00
	inline void _0xC9441974E6FA0BD7( int p0, int p1, int p2 ) { call::InvokeVoid( 0xC9441974E6FA0BD7, p0, p1, p2 ); } // call 0x144C03DC0
	inline void _0x54476B887203F3CE( int p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x54476B887203F3CE, p0, p1, p2 ); } // call 0x144C03D50
	inline void _0xB953E92F0DCD3D3A( int p0 ) { call::InvokeVoid( 0xB953E92F0DCD3D3A, p0 ); } // call 0x144C03D40
	inline void _0x46272AFABF3599A5( int p0, int p1 ) { call::InvokeVoid( 0x46272AFABF3599A5, p0, p1 ); } // call 0x144C03D00
	inline void _0xF19471FB56B0CACB( int p0, bool p1 ) { call::InvokeVoid( 0xF19471FB56B0CACB, p0, p1 ); } // call 0x144C03CC0
	inline void _0x1A527EDDB4568D2F( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1A527EDDB4568D2F, p0, p1 ); } // call 0x144C03C20
	inline void _0x8A6F13E7CB1538E6( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x8A6F13E7CB1538E6, p0, p1, p2 ); } // call 0x144C03BD0
	inline void SET_ENTITY_FOR_NULL_CONV_PED( int p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x0CC9F90A76D49547, p0, p1, p2 ); } // call 0x140350170
	inline bool _0x3ABE57D595F9AD3F( const Guid & p0, float p1, bool p2 ) { return call::Invoke<int>( 0x3ABE57D595F9AD3F, p0, p1, p2 ) != 0; } // call 0x144C03A80
	inline bool _0x49A52CDA1FAD0F2E( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x49A52CDA1FAD0F2E, p0, p1 ) != 0; } // call 0x144C03A10
	inline void SET_HORN_ENABLED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF7A6B2F189297C3E, p0, p1 ); } // call 0x144C039C0
	inline void STOP_PED_SPEAKING( const Guid & p0, int p1 ) { call::InvokeVoid( 0xAADF1C2C629B28BF, p0, p1 ); } // call 0x1459C7C40
	inline void DISABLE_PED_PAIN_AUDIO( const Guid & p0, int p1 ) { call::InvokeVoid( 0x6BF04F17565BE3E1, p0, p1 ); } // call 0x144C03990
	inline void _0x363CA2A4A1B8B6E3( bool p0 ) { call::InvokeVoid( 0x363CA2A4A1B8B6E3, p0 ); } // call 0x144C03980
	inline void SET_IS_SCRIPTED_SPEECH_DISABLED( const Guid & p0, int p1 ) { call::InvokeVoid( 0x1CEEAF1D4D21C514, p0, p1 ); } // call 0x144C03950
	inline void SET_MOUNTED_WEAPON_TARGET( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { call::InvokeVoid( 0xD392D44633276DE6, p0, p1, p2, p3 ); } // call 0x144C035C0
	inline void SET_PED_CAN_BE_KNOCKED_OFF_VEHICLE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xE4B883B7859ACA96, p0, p1 ); } // call 0x144C034C0
	inline void SET_PED_GROUP_MEMBER_PASSENGER_INDEX( const Guid & p0, int p1 ) { call::InvokeVoid( 0x139430C3F4224726, p0, p1 ); } // call 0x144C033A0
	inline void SET_PED_INTO_VEHICLE( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0x61E3F9C208A4F29D, p0, p1, p2 ); } // call 0x144C03010
	inline void _0xFB20B8A5825E7177( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xFB20B8A5825E7177, p0, p1 ); } // call 0x144C02FB0
	inline void SET_PED_OFF_TRANSPORT_SEAT( const Guid & p0, int p1 ) { call::InvokeVoid( 0xBCFAC802777927C5, p0, p1 ); } // call 0x144C02F70
	inline void _0x40EFC0472B82B810( const Guid & p0, int p1 ) { call::InvokeVoid( 0x40EFC0472B82B810, p0, p1 ); } // call 0x144C02EF0
	inline void _SET_PED_USE_TRANSPORT_SEAT_PREFERENCE( const Guid & p0, const Guid & p1, int p2, int p3, int p4 ) { call::InvokeVoid( 0x8D7698A948F860B3, p0, p1, p2, p3, p4 ); } // call 0x145E8FA00
	inline void _0xC52CF6E8C7F5D1CA( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0xC52CF6E8C7F5D1CA, p0, p1, p2 ); } // call 0x140350170
	inline void _0x7E522A2A9192BA71( int p0, int p1 ) { call::InvokeVoid( 0x7E522A2A9192BA71, p0, p1 ); } // call 0x144C02E60
	inline void SET_POSITION_FOR_NULL_CONV_PED( int p0, int p1, const Guid & p2 ) { call::InvokeVoid( 0x0D0F4AF9CC1C3939, p0, p1, p2 ); } // call 0x144C02E10
	inline void _0x3EFE26EE3DC28856( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0x3EFE26EE3DC28856, p0, p1, p2 ); } // call 0x144C02D50
	inline void _0xFD2745E884486216( int p0, bool p1 ) { call::InvokeVoid( 0xFD2745E884486216, p0, p1 ); } // call 0x144C02D20
	inline void _0x9AAB62BB8D2F5ADE( int p0 ) { call::InvokeVoid( 0x9AAB62BB8D2F5ADE, p0 ); } // call 0x144C02CF0
	inline void _0xA620727E5E485B16( int p0 ) { call::InvokeVoid( 0xA620727E5E485B16, p0 ); } // call 0x144C02CE0
	inline void SET_SIREN_BYPASS_MP_DRIVER_CHECK( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x04D0F85B323D4C0B, p0, p1 ); } // call 0x144C02C50
	inline void SET_SIREN_WITH_NO_DRIVER( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x4691430DE010F97C, p0, p1 ); } // call 0x145E8F9C0
	inline void _0x1D82BA756DD3D2ED( int p0, int p1 ) { call::InvokeVoid( 0x1D82BA756DD3D2ED, p0, p1 ); } // call 0x144C02C40
	inline void _0x449EEE1BC16C2223( int p0, float p1 ) { call::InvokeVoid( 0x449EEE1BC16C2223, p0, p1 ); } // call 0x144C02C30
	inline void _0xEF70C8D858ADD389( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xEF70C8D858ADD389, p0, p1 ); } // call 0x144C02BD0
	inline void _0x10808EA2BD9E11FA( const Guid & p0, int p1 ) { call::InvokeVoid( 0x10808EA2BD9E11FA, p0, p1 ); } // call 0x144C02B20
	inline void SET_TRANSPORT_CONFIG_FLAG( const Guid & p0, int p1, bool p2 ) { call::InvokeVoid( 0xD9CCAFF54577E7DE, p0, p1, p2 ); } // call 0x142146120
	inline void _0x971B9E922E84EFBD( int p0 ) { call::InvokeVoid( 0x971B9E922E84EFBD, p0 ); } // call 0x144C02B10
	inline void _0xBCE56FD471D1867C( int p0 ) { call::InvokeVoid( 0xBCE56FD471D1867C, p0 ); } // call 0x145F360A0
	inline void _0xE356E82339B11C92( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xE356E82339B11C92, p0, p1, p2 ); } // call 0x144C02AD0
	inline void _0x77105413AE30A73F( int p0, int p1, int p2, const Guid & p3 ) { call::InvokeVoid( 0x77105413AE30A73F, p0, p1, p2, p3 ); } // call 0x144C02AB0
	inline bool _0xB5F36A8274590B89( int p0, float p1 ) { return call::Invoke<int>( 0xB5F36A8274590B89, p0, p1 ) != 0; } // call 0x144C02A60
	inline bool _0x26B0B99597630CA0( int p0, float p1 ) { return call::Invoke<int>( 0x26B0B99597630CA0, p0, p1 ) != 0; } // call 0x144C029F0
	inline void SKIP_TO_NEXT_SCRIPTED_CONVERSATION_LINE( int p0 ) { call::InvokeVoid( 0x859E14FF699C0194, p0 ); } // call 0x144C029C0
	inline void _SPEECH_ADD_GROUP_REQUEST( int p0, int p1, bool p2 ) { call::InvokeVoid( 0xA029C510F280295A, p0, p1, p2 ); } // call 0x144C02970
	inline void _0x920E2B0799F57078( int p0 ) { call::InvokeVoid( 0x920E2B0799F57078, p0 ); } // call 0x141985900
	inline void _0xF9A6FCBE6C5EBDEC( const Guid & p0, int p1, void * p2, int p3, int p4, int p5 ) { call::InvokeVoid( 0xF9A6FCBE6C5EBDEC, p0, p1, p2, p3, p4, p5 ); } // call 0x145BAA230
	inline void STOP_CURRENT_PLAYING_AMBIENT_SPEECH( const Guid & p0, int p1 ) { call::InvokeVoid( 0x90F124F047413F35, p0, p1 ); } // call 0x145E8F940
	inline void STOP_CURRENT_PLAYING_SPEECH( const Guid & p0, int p1 ) { call::InvokeVoid( 0x907E26F2862D0F19, p0, p1 ); } // call 0x145B17250
	inline void _0x965193DF5816D9E3( int p0 ) { call::InvokeVoid( 0x965193DF5816D9E3, p0 ); } // call 0x144C02960
	inline void _0x70D3D70B236C0F6B( int p0 ) { call::InvokeVoid( 0x70D3D70B236C0F6B, p0 ); } // call 0x144C02950
	inline void _0x7582F73F5741F1F4( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x7582F73F5741F1F4, p0, p1 ); } // call 0x144C02590
	inline void * _0x873F10C9063A3585( int p0 ) { return call::Invoke<void *>( 0x873F10C9063A3585, p0 ); } // call 0x144BFD420
	inline void _TASK_BOARD_VEHICLE( const Guid & p0, const Guid & p1, int p2, int p3, float p4, int p5 ) { call::InvokeVoid( 0x7C8340831AC2E852, p0, p1, p2, p3, p4, p5 ); } // call 0x1459BAB00
	inline void _TASK_DISEMBARK_VEHICLE( const Guid & p0, const Guid & p1, int p2, int p3, float p4, int p5 ) { call::InvokeVoid( 0x4A5BE6D558397AB4, p0, p1, p2, p3, p4, p5 ); } // call 0x144BFD0F0
	inline void _0x6445CE99F491AAEC( const Guid & p0, const Guid & p1, float p2, float p3, float p4 ) { call::InvokeVoid( 0x6445CE99F491AAEC, p0, p1, p2, p3, p4 ); } // call 0x144BFCF50
	inline void TASK_DRIVE_BY( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, float p4, int p5, int p6, int p7 ) { call::InvokeVoid( 0xD88C5E8ED0750F17, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144BFC960
	inline void TASK_ENTER_COVER( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7 ) { call::InvokeVoid( 0x5192505EB68D5FDD, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144BFC4A0
	inline bool _0x9FB305D8317CB29F( void * p0 ) { return call::Invoke<int>( 0x9FB305D8317CB29F, p0 ) != 0; } // call 0x144BFC2E0
	inline void TASK_ENTER_TRANSPORT( void * p0 ) { call::InvokeVoid( 0x77D63490511C522F, p0 ); } // call 0x145803780
	inline void TASK_ENTER_VEHICLE( const Guid & p0, const Guid & p1, int p2, int p3, float p4, int p5 ) { call::InvokeVoid( 0xB92F63573DF1AF55, p0, p1, p2, p3, p4, p5 ); } // call 0x145803700
	inline void TASK_EXIT_TRANSPORT( void * p0 ) { call::InvokeVoid( 0xB77087C73D8C5A47, p0 ); } // call 0x144BFBEF0
	inline void TASK_OPEN_VEHICLE_DOOR( const Guid & p0, const Guid & p1, int p2, int p3, float p4 ) { call::InvokeVoid( 0x5B775F9D69A86E56, p0, p1, p2, p3, p4 ); } // call 0x144BFB980
	inline bool _0x03660B6150CC4169( const Guid & p0, bool p1, void * p2, int p3, bool p4 ) { return call::Invoke<int>( 0x03660B6150CC4169, p0, p1, p2, p3, p4 ) != 0; } // call 0x144BFB8E0
	inline bool TASK_POLICE( const Guid & p0 ) { return call::Invoke<int>( 0xA3F46D34A1C2DB17, p0 ) != 0; } // call 0x144BFB880
	inline void TASK_WARP_PED_INTO_VEHICLE( const Guid & p0, const Guid & p1, int p2 ) { call::InvokeVoid( 0xEE3A097B6582F6EB, p0, p1, p2 ); } // call 0x142145EF0
	inline bool _TRIGGER_MUSIC_EVENT_WITH_HASH( int p0 ) { return call::Invoke<int>( 0x4B2BD70BFA29E6A0, p0 ) != 0; } // call 0x144BFB840
	inline void _0x2A4BE507A09EF9BE( const Guid & p0, int p1 ) { call::InvokeVoid( 0x2A4BE507A09EF9BE, p0, p1 ); } // call 0x144BFB7C0
	inline bool _0xBA3C26DCA234FADA( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0xBA3C26DCA234FADA, p0, p1, p2 ) != 0; } // call 0x144BFB7B0
	inline void * _0xBC924BC5DB36A6E2( int p0, int p1 ) { return call::Invoke<void *>( 0xBC924BC5DB36A6E2, p0, p1 ); } // call 0x144BFB400
	inline bool _0x9BD692EF6B654CDC( int p0, int p1, void * p2 ) { return call::Invoke<int>( 0x9BD692EF6B654CDC, p0, p1, p2 ) != 0; } // call 0x144BFB3F0
	inline bool _0xAAF5D19F69153025( int p0 ) { return call::Invoke<int>( 0xAAF5D19F69153025, p0 ) != 0; } // call 0x144BFB370
	inline bool _0xAAC8A97B64B0F9E2( int p0 ) { return call::Invoke<int>( 0xAAC8A97B64B0F9E2, p0 ) != 0; } // call 0x144BFB2F0
	inline bool _0xE762788D92177600( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xE762788D92177600, p0, p1 ) != 0; } // call 0x144BFB230
	inline bool _0x31B01D2DA84EFE7B( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x31B01D2DA84EFE7B, p0, p1 ) != 0; } // call 0x144BFB160
	inline void _0x40AAB1CCD2216464( bool p0 ) { call::InvokeVoid( 0x40AAB1CCD2216464, p0 ); } // call 0x144BFB100
	inline void _0xCCF4C8D984F88D22( bool p0 ) { call::InvokeVoid( 0xCCF4C8D984F88D22, p0 ); } // call 0x144BFB0B0
	inline bool _0x5F757FE3CEA9DC72( bool p0 ) { return call::Invoke<int>( 0x5F757FE3CEA9DC72, p0 ) != 0; } // call 0x144BFB050
	inline void _0xC84DC8F4AF232CC2( int p0 ) { call::InvokeVoid( 0xC84DC8F4AF232CC2, p0 ); } // call 0x144BFB020
	inline void UNLOCK_MISSION_NEWS_STORY( int p0 ) { call::InvokeVoid( 0xDB74D23E4E9A5483, p0 ); } // call 0x144BFB010
	inline void _0x244BE52884A66C63( int p0, int p1 ) { call::InvokeVoid( 0x244BE52884A66C63, p0, p1 ); } // call 0x144BFAFE0
	inline void _0xEE3CB3E2D33ED8E3( int p0 ) { call::InvokeVoid( 0xEE3CB3E2D33ED8E3, p0 ); } // call 0x144BFAFB0
	inline void RESTART_SCRIPTED_CONVERSATION( int p0 ) { call::InvokeVoid( 0xE7E736536514D7A2, p0 ); } // call 0x144BFAF80
	inline void _0x8B892584415E06FD( int p0 ) { call::InvokeVoid( 0x8B892584415E06FD, p0 ); } // call 0x144BFAF70
	inline void _0xFE4F0E7CBEA7E1B1( int p0 ) { call::InvokeVoid( 0xFE4F0E7CBEA7E1B1, p0 ); } // call 0x144BFAF60
	inline void _0x3C7EE4BEEE8AD7EC( void * p0 ) { call::InvokeVoid( 0x3C7EE4BEEE8AD7EC, p0 ); } // call 0x1459A3F60
	inline void _0x8F6C949BE6E14A40( void * p0 ) { call::InvokeVoid( 0x8F6C949BE6E14A40, p0 ); } // call 0x144BFAED0
	inline void _0xD103E595AE436C39( int p0 ) { call::InvokeVoid( 0xD103E595AE436C39, p0 ); } // call 0x144BFAEC0
	inline void _WARP_PED_OUT_OF_VEHICLE( const Guid & p0 ) { call::InvokeVoid( 0x44C88ED01F49E127, p0 ); } // call 0x144BFAE70
	inline bool _0xCDD971810F05C6DB( const Guid & p0 ) { return call::Invoke<int>( 0xCDD971810F05C6DB, p0 ) != 0; } // call 0x144BFADB0
	inline bool _0x7BC29BDDF6231CC4( const Guid & p0, int p1, int p2 ) { return call::Invoke<int>( 0x7BC29BDDF6231CC4, p0, p1, p2 ) != 0; } // call 0x144BFAD10
	inline void _0xB73045758BE4BD10( int p0 ) { call::InvokeVoid( 0xB73045758BE4BD10, p0 ); } // call 0x144BFACF0
	inline void _0x3A047146DD236909( int p0, bool p1 ) { call::InvokeVoid( 0x3A047146DD236909, p0, p1 ); } // call 0x144BFACD0
	inline void _0x19DE3EEC8CAE3A6A( int p0 ) { call::InvokeVoid( 0x19DE3EEC8CAE3A6A, p0 ); } // call 0x144BFACC0
	inline void _0xF9059D2F1C83F07A() { call::InvokeVoid( 0xF9059D2F1C83F07A ); } // call 0x1457F5A00
	inline void _0x2A165B97AEDD7CE4( const Guid & p0 ) { call::InvokeVoid( 0x2A165B97AEDD7CE4, p0 ); } // call 0x144C22DD0
	inline void _0x6A3EE91456A88ADE( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, const Guid & p7 ) { call::InvokeVoid( 0x6A3EE91456A88ADE, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144C22D70
	inline int _0x6DB0EED6AECC307E() { return call::Invoke<int>( 0x6DB0EED6AECC307E ); } // inline, always 0
	inline bool _0x6F1311684178A291( const Guid & p0, int p1, bool p2 ) { return call::Invoke<int>( 0x6F1311684178A291, p0, p1, p2 ) != 0; } // call 0x1418D5A00
	inline bool _0x954E99E9B5AD21EC( const Guid & p0 ) { return call::Invoke<int>( 0x954E99E9B5AD21EC, p0 ) != 0; } // call 0x144C22D10
	inline bool _0xC8FCA87ACD4A3FA2( const Guid & p0 ) { return call::Invoke<int>( 0xC8FCA87ACD4A3FA2, p0 ) != 0; } // call 0x144C22CC0
	inline bool _0xCA39FC3F1EE623A8( const Guid & p0 ) { return call::Invoke<int>( 0xCA39FC3F1EE623A8, p0 ) != 0; } // call 0x144C22C80
	inline bool _0x6B3565F08B6C6D72( const Guid & p0 ) { return call::Invoke<int>( 0x6B3565F08B6C6D72, p0 ) != 0; } // call 0x144C22C40
	inline void _0x9969DAA0EF7B46F3( const Guid & p0 ) { call::InvokeVoid( 0x9969DAA0EF7B46F3, p0 ); } // call 0x144C22C20
	inline void _0x765B9BD2CFF1E0E3( const Guid & p0 ) { call::InvokeVoid( 0x765B9BD2CFF1E0E3, p0 ); } // call 0x1458712A0
	inline Guid _0xFCE6DF4CC56FA9C8( const Guid & p0, float p1 ) { return call::Invoke<Guid>( 0xFCE6DF4CC56FA9C8, p0, p1 ); } // call 0x144C224F0
	inline void _0x540105F37D54FE21( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x540105F37D54FE21, p0, p1 ); } // call 0x144C221A0
	inline void CREATE_MOBILE_PHONE( const Guid & p0, void * p1, int p2, float p3, bool p4, void * p5, int p6 ) { call::InvokeVoid( 0x2EFDEBB5CEDC5AA1, p0, p1, p2, p3, p4, p5, p6 ); } // call 0x144C22140
	inline bool VI_CREATE_OBJECT_ASYNC( void * p0, const Guid & p1, bool p2, bool p3, void * p4, int p5, int p6, int p7, void * p8, int p9 ) { return call::Invoke<int>( 0xB5D931480F975EE7, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ) != 0; } // call 0x144C22070
	inline bool _0x62D7F2A8EC299D67( void * p0, const Guid & p1, bool p2, bool p3, void * p4, int p5, int p6, void * p7, int p8 ) { return call::Invoke<int>( 0x62D7F2A8EC299D67, p0, p1, p2, p3, p4, p5, p6, p7, p8 ) != 0; } // call 0x144C21710
	inline void * _0x5E25DF8A99A4AFA9( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5, const Guid & p6, void * p7, int p8 ) { return call::Invoke<void *>( 0x5E25DF8A99A4AFA9, p0, p1, p2, p3, p4, p5, p6, p7, p8 ); } // call 0x144C20EE0
	inline Guid CREATE_PICKUP_ROTATE( int p0, const Guid & p1, const Guid & p2, int p3, int p4, int p5, int p6, void * p7, int p8, float p9, const Guid & p10, int p11 ) { return call::Invoke<Guid>( 0x81F5674876E7FB8D, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9, p10, p11 ); } // call 0x144C207E0
	inline Guid CREATE_PICKUP( int p0, const Guid & p1, int p2, int p3, int p4, void * p5, int p6, float p7, const Guid & p8, int p9 ) { return call::Invoke<Guid>( 0xC22A05A7045F73AF, p0, p1, p2, p3, p4, p5, p6, p7, p8, p9 ); } // call 0x144C204A0
	inline void _DAMAGE_OBJECT_FRAGMENT_BY_INDEX( const Guid & p0, int p1 ) { call::InvokeVoid( 0x406466F555530CC3, p0, p1 ); } // call 0x144C20410
	inline void DELETE_OBJECT( void * p0 ) { call::InvokeVoid( 0x78DD3D9C6CE6EBD9, p0 ); } // call 0x1419BAF90
	inline void DESTROY_MOBILE_PHONE( const Guid & p0, int p1, int p2 ) { call::InvokeVoid( 0x90BBF18029130F9D, p0, p1, p2 ); } // call 0x144C1A2F0
	inline bool DOES_OBJECT_OF_TYPE_EXIST_AT_COORDS( const Guid & p0, float p1, void * p2, bool p3 ) { return call::Invoke<int>( 0x0BE8DEC0405B71D0, p0, p1, p2, p3 ) != 0; } // call 0x144C203C0
	inline bool DOES_PICKUP_EXIST( const Guid & p0 ) { return call::Invoke<int>( 0x52BF8B2E503E358A, p0 ) != 0; } // call 0x144C20390
	inline bool DOES_PICKUP_OBJECT_EXIST( const Guid & p0 ) { return call::Invoke<int>( 0x0825515C26104924, p0 ) != 0; } // call 0x144C20320
	inline void _0x942DD628601D9452() { call::InvokeVoid( 0x942DD628601D9452 ); } // call 0x144C20300
	inline void _0xC3144654613674A9( bool p0 ) { call::InvokeVoid( 0xC3144654613674A9, p0 ); } // call 0x1458F1020
	inline void _0x63F2CFDEDA1DC8D3( const Guid & p0 ) { call::InvokeVoid( 0x63F2CFDEDA1DC8D3, p0 ); } // call 0x144C202B0
	inline void _0x7ACB8F8EAA69A1D7() { call::InvokeVoid( 0x7ACB8F8EAA69A1D7 ); } // inline
	inline void _0x3C83482294263CEA( const Guid & p0, int p1 ) { call::InvokeVoid( 0x3C83482294263CEA, p0, p1 ); } // call 0x144C20260
	inline int _0x19A0C5033BDC7EBE( const Guid & p0 ) { return call::Invoke<int>( 0x19A0C5033BDC7EBE, p0 ); } // call 0x144C20210
	inline int _0x94DEE5E8B9DAF941( const Guid & p0 ) { return call::Invoke<int>( 0x94DEE5E8B9DAF941, p0 ); } // call 0x144C201C0
	inline int _0x82ED7FBC8826B3C3( const Guid & p0 ) { return call::Invoke<int>( 0x82ED7FBC8826B3C3, p0 ); } // call 0x144C20170
	inline int _0xED5232186B69FB6C( const Guid & p0 ) { return call::Invoke<int>( 0xED5232186B69FB6C, p0 ); } // call 0x144C20110
	inline Guid GET_CLOSEST_OBJECT_OF_TYPE( const Guid & p0, float p1, void * p2, void * p3, int p4 ) { return call::Invoke<Guid>( 0xB6C9BC961EBC05DD, p0, p1, p2, p3, p4 ); } // call 0x144C20020
	inline int _0x0067EE82A39D21CF() { return call::Invoke<int>( 0x0067EE82A39D21CF ); } // call 0x1421469D0
	inline int _0x6EEF8131DFB05192( const Guid & p0 ) { return call::Invoke<int>( 0x6EEF8131DFB05192, p0 ); } // call 0x144C1FFD0
	inline int _0x25CD72995F2B7D30( const Guid & p0 ) { return call::Invoke<int>( 0x25CD72995F2B7D30, p0 ); } // call 0x144C1FF80
	inline float _0x454346F206AFD13A( const Guid & p0 ) { return call::Invoke<float>( 0x454346F206AFD13A, p0 ); } // call 0x144C1FEF0
	inline bool _0x2721C52BC1154ECB( void * p0 ) { return call::Invoke<int>( 0x2721C52BC1154ECB, p0 ) != 0; } // call 0x144C1FDB0
	inline int _0xF4E94F908573B33D() { return call::Invoke<int>( 0xF4E94F908573B33D ); } // inline, always 0
	inline int _0x7ADC4412C0653115() { return call::Invoke<int>( 0x7ADC4412C0653115 ); } // call 0x144C1FDA0
	inline int _0xA0567FFC02A30D36( const Guid & p0 ) { return call::Invoke<int>( 0xA0567FFC02A30D36, p0 ); } // call 0x144C1FCD0
	inline int _0xAA9383B0DA81FB6C( void * p0 ) { return call::Invoke<int>( 0xAA9383B0DA81FB6C, p0 ); } // call 0x144C1FC70
	inline int GET_NETWORK_TIME_ACCURATE() { return call::Invoke<int>( 0x06DFF16076FDC044 ); } // call 0x1421469C0
	inline int GET_NETWORK_TIME() { return call::Invoke<int>( 0x605594B785AB7801 ); } // call 0x1421469C0
	inline bool _0x0BA017E7BE1AA375( const Guid & p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x0BA017E7BE1AA375, p0, p1, p2, p3 ) != 0; } // call 0x144C1FBA0
	inline bool _0x04D5B3652DDC5779( const Guid & p0, int p1, int p2, void * p3 ) { return call::Invoke<int>( 0x04D5B3652DDC5779, p0, p1, p2, p3 ) != 0; } // call 0x144C1FAD0
	inline float GET_OBJECT_FRAGMENT_DAMAGE_HEALTH( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<float>( 0x6472FA69490402F8, p0, p1, p2 ); } // call 0x144C1F730
	inline int _0x24F3F576C9731D15( void * p0 ) { return call::Invoke<int>( 0x24F3F576C9731D15, p0 ); } // call 0x144C1F6E0
	inline int GET_OBJECT_TINT_INDEX( const Guid & p0 ) { return call::Invoke<int>( 0x04745BDC452B1AF1, p0 ); } // call 0x144C1F660
	inline Vec3 GET_OFFSET_FROM_COORD_AND_HEADING_IN_WORLD_COORDS( const Guid & p0, float p1, const Vec3 & p2 ) { return call::Invoke<Vec3>( 0x1FCA5ECCE9C1DAD2, p0, p1, p2 ); } // call 0x144C1F5C0
	inline Guid _0xFD99EB6F2171EFEA( const Guid & p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<Guid>( 0xFD99EB6F2171EFEA, p0, p1, p2 ); } // call 0x144C1F1E0
	inline bool _0x8E1A2837A38068D9( int p0, void * p1 ) { return call::Invoke<int>( 0x8E1A2837A38068D9, p0, p1 ) != 0; } // call 0x144C1F1C0
	inline Guid GET_PICKUP_OBJECT( const Guid & p0 ) { return call::Invoke<Guid>( 0x9CF4DA51AF6643AA, p0 ); } // call 0x144C1F130
	inline int _0xEE08AEB317290C94( const Guid & p0 ) { return call::Invoke<int>( 0xEE08AEB317290C94, p0 ); } // call 0x144C1F0F0
	inline void * _0x92024E199580110E() { return call::Invoke<void *>( 0x92024E199580110E ); } // call 0x144C1F0D0
	inline bool _0x30B2B1F2CA2DFA11( int p0, void * p1 ) { return call::Invoke<int>( 0x30B2B1F2CA2DFA11, p0, p1 ) != 0; } // call 0x144C1EDC0
	inline void * _0x4CE7928F8528FBC5( const Guid & p0 ) { return call::Invoke<void *>( 0x4CE7928F8528FBC5, p0 ); } // call 0x144C1ECC0
	inline bool _0x895D8AE7D61C50ED() { return call::Invoke<int>( 0x895D8AE7D61C50ED ) != 0; } // call 0x144C1EC80
	inline int GET_TIME_DIFFERENCE( int p0, int p1 ) { return call::Invoke<int>( 0xE2B9000F5D3903FC, p0, p1 ); } // call 0x144C1EC70
	inline float _0xA080DE528DD57632( const Guid & p0 ) { return call::Invoke<float>( 0xA080DE528DD57632, p0 ); } // call 0x144C1EBE0
	inline bool NETWORK_HAS_AGE_RESTRICTIONS() { return call::Invoke<int>( 0x766B9DF8ECAC0781 ) != 0; } // call 0x14026A940
	inline int _0x3B2296A3689A826F() { return call::Invoke<int>( 0x3B2296A3689A826F ); } // inline, always 1
	inline bool HAS_OBJECT_BEEN_BROKEN( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0xB633BC1D754048F3, p0, p1 ) != 0; } // call 0x144C1EB80
	inline bool _0x025CAFF2ACF09065( const Guid & p0 ) { return call::Invoke<int>( 0x025CAFF2ACF09065, p0 ) != 0; } // call 0x144C1EB40
	inline bool _0x99AA091336E23A77( const Guid & p0 ) { return call::Invoke<int>( 0x99AA091336E23A77, p0 ) != 0; } // call 0x144C1EB10
	inline bool NETWORK_HAS_ROS_PRIVILEGE( int p0 ) { return call::Invoke<int>( 0x9F27FDEB59666A81, p0 ) != 0; } // call 0x144C1EAD0
	inline void HIDE_PORTABLE_PICKUP_WHEN_DETACHED( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x832176EF02C98921, p0, p1 ); } // call 0x144C1EA70
	inline bool _0x47A38E27535068A9( const Guid & p0 ) { return call::Invoke<int>( 0x47A38E27535068A9, p0 ) != 0; } // call 0x145E907E0
	inline bool _0xE2EB7E2EB1B8BA6C( const Guid & p0 ) { return call::Invoke<int>( 0xE2EB7E2EB1B8BA6C, p0 ) != 0; } // call 0x144C1EA20
	inline bool _0x6AA98A5ECE88B9C7() { return call::Invoke<int>( 0x6AA98A5ECE88B9C7 ) != 0; } // call 0x144C1EA10
	inline bool _0x62A9BE8131B3751D() { return call::Invoke<int>( 0x62A9BE8131B3751D ) != 0; } // call 0x144C1EA00
	inline bool _0xFC9F28BE7220A67E( const Guid & p0 ) { return call::Invoke<int>( 0xFC9F28BE7220A67E, p0 ) != 0; } // call 0x144C1E9C0
	inline bool IS_POINT_IN_ANGLED_AREA( const Guid & p0, const Guid & p1, const Guid & p2, float p3, int p4, int p5 ) { return call::Invoke<int>( 0x77C1B37ED58F4517, p0, p1, p2, p3, p4, p5 ) != 0; } // call 0x144C1E5E0
	inline bool _0xFEF0D2BC94A9ADF9( const Guid & p0 ) { return call::Invoke<int>( 0xFEF0D2BC94A9ADF9, p0 ) != 0; } // call 0x144C1E560
	inline int _0x92C37C7C312577E2() { return call::Invoke<int>( 0x92C37C7C312577E2 ); } // inline, always 1
	inline int _0x217B4D9EE3A7E6BB() { return call::Invoke<int>( 0x217B4D9EE3A7E6BB ); } // inline, always 0
	inline void _0xB69F133EADFB8D13( void * p0 ) { call::InvokeVoid( 0xB69F133EADFB8D13, p0 ); } // call 0x144C1E500
	inline void _0xBF64AD50A15D864B( void * p0 ) { call::InvokeVoid( 0xBF64AD50A15D864B, p0 ); } // call 0x144C1E4B0
	inline void _0xB072DED4B6622B03( void * p0 ) { call::InvokeVoid( 0xB072DED4B6622B03, p0 ); } // call 0x141AC9560
	inline void _0xBCCFDDF43BD542E9( void * p0 ) { call::InvokeVoid( 0xBCCFDDF43BD542E9, p0 ); } // call 0x141894BA0
	inline void _0xBA43A917EB3B7F52( void * p0 ) { call::InvokeVoid( 0xBA43A917EB3B7F52, p0 ); } // call 0x144C1E450
	inline void _0xB91544EC9476D61C( void * p0 ) { call::InvokeVoid( 0xB91544EC9476D61C, p0 ); } // call 0x1459AA750
	inline void _0xB632FA114CF4ED4F( void * p0 ) { call::InvokeVoid( 0xB632FA114CF4ED4F, p0 ); } // call 0x144C1E3C0
	inline void _0xB3F48E673F454605( void * p0 ) { call::InvokeVoid( 0xB3F48E673F454605, p0 ); } // call 0x144C1E360
	inline void _0xB82E05472CF0134E( void * p0 ) { call::InvokeVoid( 0xB82E05472CF0134E, p0 ); } // call 0x144C1E0D0
	inline void _0x58BECE7D02A750A7( int p0 ) { call::InvokeVoid( 0x58BECE7D02A750A7, p0 ); } // call 0x144C1E0C0
	inline void _0x7C2BA845220BDA2D( int p0 ) { call::InvokeVoid( 0x7C2BA845220BDA2D, p0 ); } // call 0x144C1E0B0
	inline bool NETWORK_ARE_HANDLES_THE_SAME( void * p0, void * p1 ) { return call::Invoke<int>( 0x1EEF0DE8A8245FB6, p0, p1 ) != 0; } // call 0x144C1E040
	inline void _0x12B59CE98E74147F() { call::InvokeVoid( 0x12B59CE98E74147F ); } // inline
	inline bool _0xF97551FBB528A0AE( int p0, void * p1 ) { return call::Invoke<int>( 0xF97551FBB528A0AE, p0, p1 ) != 0; } // call 0x144C1E010
	inline int NETWORK_CAN_BAIL() { return call::Invoke<int>( 0x7B86339EA7F31BBC ); } // inline, always 0
	inline bool _0x5FC24D5E36ADEC2C( void * p0, void * p1, int p2 ) { return call::Invoke<int>( 0x5FC24D5E36ADEC2C, p0, p1, p2 ) != 0; } // call 0x144C1DFF0
	inline int NETWORK_CHECK_ACCESS_AND_ALERT_IF_FAIL() { return call::Invoke<int>( 0x8B21E109D57EED56 ); } // inline, always 0
	inline int _IS_TYPED_ID_LOCAL( void * p0 ) { return call::Invoke<int>( 0x7CA254F9DFD62ED1, p0 ); } // call 0x144C1DFB0
	inline int _0xE469432E8083F500( void * p0, void * p1 ) { return call::Invoke<int>( 0xE469432E8083F500, p0, p1 ); } // call 0x144C1DF70, always 0
	inline int NETWORK_GET_ENTITY_IS_NETWORKED() { return call::Invoke<int>( 0xB8623387387D86A6 ); } // inline, always 0
	inline int _NETWORK_GET_PLAYER_OWNER_OF_NETWORK_ID() { return call::Invoke<int>( 0xBC36A7C1593F878B ); } // inline, always 255
	inline int _0xFABC43C22287F902() { return call::Invoke<int>( 0xFABC43C22287F902 ); } // inline, always 0
	inline void NETWORK_GET_LOCAL_HANDLE( void * p0 ) { call::InvokeVoid( 0x94993271179FAE87, p0 ); } // call 0x144C1DEB0
	inline int NETWORK_GET_PLAYER_FROM_GAMER_HANDLE() { return call::Invoke<int>( 0x0A5F5B6231A09763 ); } // inline, always 255
	inline bool NETWORK_GET_PLAYER_INDEX_FROM_PED( const Guid & p0 ) { return call::Invoke<int>( 0xDA9EFD8793F1D1FE, p0 ) != 0; } // call 0x144C1DF30
	inline void _0x3F5312683BF8A426( void * p0, void * p1 ) { call::InvokeVoid( 0x3F5312683BF8A426, p0, p1 ); } // call 0x141759120
	inline int NETWORK_GET_THIS_SCRIPT_IS_NETWORK_SCRIPT() { return call::Invoke<int>( 0x9616ACA1D6EF9966 ); } // inline, always 0
	inline void NETWORK_HANDLE_FROM_FRIEND() { call::InvokeVoid( 0x281E882D2BA347E8 ); } // inline
	inline void NETWORK_HANDLE_FROM_MEMBER_ID( void * p0, void * p1 ) { call::InvokeVoid( 0x29E1A3B35F02DE41, p0, p1 ); } // call 0x144C1DEF0
	inline void NETWORK_HANDLE_FROM_PLAYER( void * p0, void * p1 ) { call::InvokeVoid( 0x938C494CC7714D47, p0, p1 ); } // call 0x144C1DEB0
	inline void _0x16F673F7EF8D8444( void * p0, void * p1 ) { call::InvokeVoid( 0x16F673F7EF8D8444, p0, p1 ); } // call 0x144C1DE70
	inline void NETWORK_HANDLE_FROM_USER_ID( void * p0, void * p1 ) { call::InvokeVoid( 0x078513A3232AE227, p0, p1 ); } // call 0x144C1DE30
	inline int NETWORK_HAS_CONTROL_OF_NETWORK_ID() { return call::Invoke<int>( 0x1FDEAE79B2C9F8F0 ); } // inline, always 1
	inline int NETWORK_HASH_FROM_GAMER_HANDLE( void * p0 ) { return call::Invoke<int>( 0x30D35713A7A8A53C, p0 ); } // call 0x144C1DDC0
	inline bool _0x1BBE0783347BF462() { return call::Invoke<int>( 0x1BBE0783347BF462 ) != 0; } // call 0x144C1DDB0
	inline bool NETWORK_IS_HANDLE_VALID( void * p0 ) { return call::Invoke<int>( 0xF571BECC908646C4, p0 ) != 0; } // call 0x144C1DDA0
	inline int NETWORK_IS_HOST_OF_THIS_SCRIPT() { return call::Invoke<int>( 0x19F9E54A7C32665E ); } // inline, always 1
	inline int _0x3BCD389ECE902BE9() { return call::Invoke<int>( 0x3BCD389ECE902BE9 ); } // inline, always 0
	inline bool NETWORK_IS_PLAYER_A_PARTICIPANT( void * p0 ) { return call::Invoke<int>( 0x4834287BC35A7093, p0 ) != 0; } // call 0x144C1DD80
	inline bool NETWORK_IS_PLAYER_ACTIVE( void * p0 ) { return call::Invoke<int>( 0x968C1ECA47202CF2, p0 ) != 0; } // call 0x1406382F0
	inline bool NETWORK_IS_PLAYER_INDEX_VALID( void * p0 ) { return call::Invoke<int>( 0xA1256E98DAA5A109, p0 ) != 0; } // call 0x144C1DD70
	inline bool _0xE3A87DD4FB9152ED( int p0, void * p1 ) { return call::Invoke<int>( 0xE3A87DD4FB9152ED, p0, p1 ) != 0; } // call 0x144C1DD40
	inline int _0x68F3A3FA45CE9514() { return call::Invoke<int>( 0x68F3A3FA45CE9514 ); } // inline, always 0
	inline void NETWORK_REQUEST_CONTROL_OF_NETWORK_ID() { call::InvokeVoid( 0xD050042F598F4C99 ); } // inline
	inline void _NETWORK_RESURRECT_LOCAL_PLAYER_2( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5 ) { call::InvokeVoid( 0x38A1A230BEAB4827, p0, p1, p2, p3, p4, p5 ); } // call 0x144C1DB30
	inline void NETWORK_RESURRECT_LOCAL_PLAYER( const Guid & p0, float p1, int p2, void * p3, const Guid & p4, bool p5 ) { call::InvokeVoid( 0x557C530415DC3B61, p0, p1, p2, p3, p4, p5 ); } // call 0x144C1DAD0
	inline void _0xB156FF787B8057AC( void * p0 ) { call::InvokeVoid( 0xB156FF787B8057AC, p0 ); } // call 0x141ABFF00
	inline void _0xB84489C0821288C7() { call::InvokeVoid( 0xB84489C0821288C7 ); } // inline
	inline void NETWORK_SET_SCRIPT_READY_FOR_EVENTS( bool p0 ) { call::InvokeVoid( 0xC7A904DF8538ADEF, p0 ); } // call 0x1414406A0
	inline void _0x07B414C1EA578383() { call::InvokeVoid( 0x07B414C1EA578383 ); } // call 0x142146990
	inline bool _0xEADE61AC0844F396( int p0 ) { return call::Invoke<int>( 0xEADE61AC0844F396, p0 ) != 0; } // call 0x144C1DAC0
	inline void _0xF790D5CA9BC464E8( const Guid & p0, float p1, float p2 ) { call::InvokeVoid( 0xF790D5CA9BC464E8, p0, p1, p2 ); } // call 0x144C1DA20
	inline void _0xB29ADB63B686DF13( int p0, int p1, float p2 ) { call::InvokeVoid( 0xB29ADB63B686DF13, p0, p1, p2 ); } // call 0x144C1D9C0
	inline void _0xC0451B94F722C6BE( int p0, int p1 ) { call::InvokeVoid( 0xC0451B94F722C6BE, p0, p1 ); } // call 0x144C1D980
	inline void _0xC40F157BEC0A6D03( int p0, bool p1, float p2, int p3, int p4 ) { call::InvokeVoid( 0xC40F157BEC0A6D03, p0, p1, p2, p3, p4 ); } // call 0x144C1D8C0
	inline void _0xE0ACE4E7BFA22104( int p0, bool p1, int p2, int p3 ) { call::InvokeVoid( 0xE0ACE4E7BFA22104, p0, p1, p2, p3 ); } // call 0x144C1D830
	inline void _0x075D4E7737AA2C14() { call::InvokeVoid( 0x075D4E7737AA2C14 ); } // call 0x144C1D800
	inline void _0x948D6884F406F344() { call::InvokeVoid( 0x948D6884F406F344 ); } // call 0x144C1D7D0
	inline void _0x5A73D8FC1A9CBB6E( float p0 ) { call::InvokeVoid( 0x5A73D8FC1A9CBB6E, p0 ); } // call 0x144C1D790
	inline void NETWORK_SPAWN_CONFIG_SET_FLAGS( int p0 ) { call::InvokeVoid( 0xDABC8A2006B5F2A4, p0 ); } // call 0x144C1D760
	inline void NETWORK_SPAWN_CONFIG_SET_GROUND_TO_ROOT_OFFSET( float p0 ) { call::InvokeVoid( 0x0951D0CBA6A88866, p0 ); } // call 0x144C1D720
	inline void _0x110CC45544E1373D( const Guid & p0 ) { call::InvokeVoid( 0x110CC45544E1373D, p0 ); } // call 0x140350170
	inline void _0x0434E92F06C192B2( float p0 ) { call::InvokeVoid( 0x0434E92F06C192B2, p0 ); } // call 0x144C1D680
	inline void _0x9949A125D979426A( const Guid & p0 ) { call::InvokeVoid( 0x9949A125D979426A, p0 ); } // call 0x144C1D620
	inline void _NETWORK_SPAWN_CONFIG_SET_LEVEL_WATER_DEPTH( int p0 ) { call::InvokeVoid( 0x6EEFBF06423398E4, p0 ); } // call 0x144C1D5F0
	inline void _0x80B8CBB6ACCA7A53( int p0 ) { call::InvokeVoid( 0x80B8CBB6ACCA7A53, p0 ); } // call 0x144C1D570
	inline void _0x6C9D7ED984C00D2E( void * p0 ) { call::InvokeVoid( 0x6C9D7ED984C00D2E, p0 ); } // call 0x144C1D520
	inline void _0xE7D5CA98441B87C8( float p0 ) { call::InvokeVoid( 0xE7D5CA98441B87C8, p0 ); } // call 0x144C1D4E0
	inline void _0x2C2F8EDD73C80E8F( float p0 ) { call::InvokeVoid( 0x2C2F8EDD73C80E8F, p0 ); } // call 0x144C1D490
	inline void NETWORK_SPAWN_CONFIG_SET_TUNING_FLOAT( int p0, float p1 ) { call::InvokeVoid( 0x84673F72F9F7CD90, p0, p1 ); } // call 0x144C1D440
	inline void _0x086F87AEE620131E( void * p0 ) { call::InvokeVoid( 0x086F87AEE620131E, p0 ); } // call 0x144C1D400
	inline void _0x2B84C7B230DC54A4( const Guid & p0 ) { call::InvokeVoid( 0x2B84C7B230DC54A4, p0 ); } // call 0x144C1D3A0
	inline void _0xF0DFFDE059C1B0FA() { call::InvokeVoid( 0xF0DFFDE059C1B0FA ); } // call 0x144C1D370
	inline void _0x865ECCD833FB256E( int p0 ) { call::InvokeVoid( 0x865ECCD833FB256E, p0 ); } // call 0x144C1D340
	inline int _0x8DA7CBB0391AC350( int p0 ) { return call::Invoke<int>( 0x8DA7CBB0391AC350, p0 ); } // call 0x144C1D300
	inline void _0xFCD1F30D09AB4611( int p0, int p1, void * p2 ) { call::InvokeVoid( 0xFCD1F30D09AB4611, p0, p1, p2 ); } // call 0x144C1D1A0
	inline int _0x98DD817C6CDB3EDC( int p0 ) { return call::Invoke<int>( 0x98DD817C6CDB3EDC, p0 ); } // call 0x144C1D170
	inline bool _0x528F0329465B2DE0( int p0 ) { return call::Invoke<int>( 0x528F0329465B2DE0, p0 ) != 0; } // call 0x144C1D140
	inline int _0x72C7F66A4407ABB9( int p0 ) { return call::Invoke<int>( 0x72C7F66A4407ABB9, p0 ); } // call 0x144C1D100
	inline void NETWORK_UNREGISTER_NETWORKED_ENTITY() { call::InvokeVoid( 0x446FC7298C97197C ); } // inline
	inline void NETWORK_USE_LOGARITHMIC_BLENDING_THIS_FRAME( const Guid & p0 ) { call::InvokeVoid( 0xBE5AA4907B9D41DC, p0 ); } // call 0x144C1D0B0
	inline void FIX_OBJECT_FRAGMENT( const Guid & p0 ) { call::InvokeVoid( 0xB83742EA063E97EC, p0 ); } // call 0x144C1D070
	inline bool _0x0BEF5D03B6EBC651( const Guid & p0 ) { return call::Invoke<int>( 0x0BEF5D03B6EBC651, p0 ) != 0; } // call 0x145E90780
	inline void ONLY_CLEAN_UP_OBJECT_WHEN_OUT_OF_RANGE( const Guid & p0 ) { call::InvokeVoid( 0x0E606D855241B7F6, p0 ); } // call 0x144C1D030
	inline bool PLACE_OBJECT_ON_GROUND_PROPERLY( const Guid & p0, bool p1, bool p2 ) { return call::Invoke<int>( 0x11DF055CA757AF15, p0, p1, p2 ) != 0; } // call 0x141A26700
	inline void PREVENT_COLLECTION_OF_PORTABLE_PICKUP( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0x91D6BFDC6D5104A0, p0, p1, p2 ); } // call 0x144C1CFD0
	inline void _0x9C14A58ACAFF1F22( bool p0 ) { call::InvokeVoid( 0x9C14A58ACAFF1F22, p0 ); } // call 0x144C1CFB0
	inline void * _0xDD0A6164C4CC9BD9( void * p0, void * p1, void * p2, void * p3, int p4 ) { return call::Invoke<void *>( 0xDD0A6164C4CC9BD9, p0, p1, p2, p3, p4 ); } // call 0x144C1CD20
	inline void RELEASE_ALL_COMMERCE_ITEM_IMAGES() { call::InvokeVoid( 0x5B9DDC114B38F026 ); } // call 0x144C1CD10
	inline void REMOVE_ALL_STICKY_BOMBS_FROM_ENTITY() { call::InvokeVoid( 0x47D536F28EAECA0B ); } // inline
	inline void _0x908FD97ABB8ECB62() { call::InvokeVoid( 0x908FD97ABB8ECB62 ); } // inline
	inline void REMOVE_OBJECT_HIGH_DETAIL_MODEL() { call::InvokeVoid( 0x9C50EA5369F459D8 ); } // inline
	inline void REMOVE_PICKUP( const Guid & p0 ) { call::InvokeVoid( 0x5132D54DCD772753, p0 ); } // call 0x144C1CC90
	inline void _0x214E627E7B9B21F8( bool p0 ) { call::InvokeVoid( 0x214E627E7B9B21F8, p0 ); } // call 0x144C1CBC0
	inline void _0x78CF3C612952D30F( const Guid & p0, bool p1, bool p2, bool p3 ) { call::InvokeVoid( 0x78CF3C612952D30F, p0, p1, p2, p3 ); } // call 0x144C1CAD0
	inline void _0x37FAB8C8CE7F39E4( const Guid & p0 ) { call::InvokeVoid( 0x37FAB8C8CE7F39E4, p0 ); } // call 0x144C1CAA0
	inline bool _0xD6344483D0CD661B( const Guid & p0, float p1, float p2, bool p3 ) { return call::Invoke<int>( 0xD6344483D0CD661B, p0, p1, p2, p3 ) != 0; } // call 0x144C1C990
	inline void _0x3A790A69AA5B1055( int p0, void * p1 ) { call::InvokeVoid( 0x3A790A69AA5B1055, p0, p1 ); } // call 0x144C1C620
	inline bool _0x30B517F0D9A361B2( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x30B517F0D9A361B2, p0, p1 ) != 0; } // call 0x144C1C4E0
	inline void _0xA22ED4904073E43C( int p0, bool p1 ) { call::InvokeVoid( 0xA22ED4904073E43C, p0, p1 ); } // call 0x144C1C4A0
	inline int _0x0C0E746EFC703F7D( int p0 ) { return call::Invoke<int>( 0x0C0E746EFC703F7D, p0 ); } // call 0x144C1C470
	inline int _0xF136C94E1547734E( int p0 ) { return call::Invoke<int>( 0xF136C94E1547734E, p0 ); } // call 0x144C1C440
	inline int _0x6EDBDCC629CCFFFE( int p0 ) { return call::Invoke<int>( 0x6EDBDCC629CCFFFE, p0 ); } // call 0x144C1C410
	inline void _0xC324BB1B5ACEEFBB( int p0, int p1, void * p2 ) { call::InvokeVoid( 0xC324BB1B5ACEEFBB, p0, p1, p2 ); } // call 0x144C1C3B0
	inline void _0x2C0B666F97C78603( int p0 ) { call::InvokeVoid( 0x2C0B666F97C78603, p0 ); } // call 0x144C1C380
	inline bool _0x73F81ED2B2C0D074( const Guid & p0 ) { return call::Invoke<int>( 0x73F81ED2B2C0D074, p0 ) != 0; } // call 0x144C1C340
	inline bool _0xA1ECCE88F4CC110F( const Guid & p0 ) { return call::Invoke<int>( 0xA1ECCE88F4CC110F, p0 ) != 0; } // call 0x144C1C240
	inline void _0x48F4E68CB83A49BF( const Guid & p0, bool p1, int p2 ) { call::InvokeVoid( 0x48F4E68CB83A49BF, p0, p1, p2 ); } // call 0x144C1C1F0
	inline bool _0x296D6A052E6AD739( const Guid & p0 ) { return call::Invoke<int>( 0x296D6A052E6AD739, p0 ) != 0; } // call 0x144C1C120
	inline bool _0x5A8349804CB73DEB( int p0, int p1, void * p2, bool p3 ) { return call::Invoke<int>( 0x5A8349804CB73DEB, p0, p1, p2, p3 ) != 0; } // call 0x144C1BF00
	inline void _0x424FA48F4E6D5D82( int p0, const Guid & p1, void * p2 ) { call::InvokeVoid( 0x424FA48F4E6D5D82, p0, p1, p2 ); } // call 0x144C1A6D0
	inline void SET_ACTIVATE_OBJECT_PHYSICS_AS_SOON_AS_IT_IS_UNFROZEN( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x106F150ABF9EC807, p0, p1 ); } // call 0x144C1A670
	inline void _SET_OBJECT_BURN_LEVEL( const Guid & p0, float p1, bool p2 ) { call::InvokeVoid( 0x2324453AD86839CC, p0, p1, p2 ); } // call 0x144C1A5E0
	inline void _0x6CAF7C79B4758F44( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x6CAF7C79B4758F44, p0, p1 ); } // call 0x145E906D0
	inline void SET_ENTITY_FLAG_SUPPRESS_SHADOW( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x1CA2A6463CAA602A, p0, p1 ); } // call 0x1459AC1D0
	inline void _0x022B466821EE9130( const Guid & p0, int p1 ) { call::InvokeVoid( 0x022B466821EE9130, p0, p1 ); } // call 0x140350170
	inline void _0x26EA3D1B72750F90() { call::InvokeVoid( 0x26EA3D1B72750F90 ); } // inline
	inline void _0x2C5AF4C43264E58B( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2C5AF4C43264E58B, p0, p1 ); } // call 0x144C1A560
	inline void SET_FORCE_OBJECT_THIS_FRAME( const Guid & p0, float p1 ) { call::InvokeVoid( 0x791B61620AC7F7E6, p0, p1 ); } // call 0x144C1A510
	inline void _0x255D8C0D2A8AA6A7( const Guid & p0, int p1 ) { call::InvokeVoid( 0x255D8C0D2A8AA6A7, p0, p1 ); } // call 0x144C1A4A0
	inline void SET_CUTSCENES_WEAPON_FLASHLIGHT_ON_THIS_FRAME( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xE5A04550431A6AC8, p0, p1 ); } // call 0x144C1A430
	inline void _0x0A928622DD3031B6() { call::InvokeVoid( 0x0A928622DD3031B6 ); } // inline
	inline void _0x6C70E4773327B89A() { call::InvokeVoid( 0x6C70E4773327B89A ); } // inline
	inline void _0xC0E4642E65478112( const Guid & p0, int p1 ) { call::InvokeVoid( 0xC0E4642E65478112, p0, p1 ); } // call 0x144C1A250
	inline void SET_NETWORK_ID_EXISTS_ON_ALL_MACHINES() { call::InvokeVoid( 0x77059C371FA17E57 ); } // inline
	inline void SET_OBJECT_ALLOW_LOW_LOD_BUOYANCY( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x34C22E2DB27629F8, p0, p1 ); } // call 0x144C1A1F0
	inline void _0x86136ED3E98E15B0( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x86136ED3E98E15B0, p0, p1 ); } // call 0x144C1A0B0
	inline void _0xF96D5A8E41EFEA9D( const Guid & p0, int p1, int p2, bool p3 ) { call::InvokeVoid( 0xF96D5A8E41EFEA9D, p0, p1, p2, p3 ); } // call 0x144C19FE0
	inline void _0x95D8CC32BFAFCE0B( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x95D8CC32BFAFCE0B, p0, p1, p2, p3 ); } // call 0x144C19EF0
	inline void _0x76F4E17736ADDD93( const Guid & p0, int p1, int p2, int p3 ) { call::InvokeVoid( 0x76F4E17736ADDD93, p0, p1, p2, p3 ); } // call 0x144C19E20
	inline void _0x263424AFBCBFBE12( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x263424AFBCBFBE12, p0, p1 ); } // call 0x144C19DC0
	inline void _0x0FF370C83441E757( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0FF370C83441E757, p0, p1 ); } // call 0x144C19D60
	inline void _SET_OBJECT_INTERACTION_PRESET( const Guid & p0, int p1 ) { call::InvokeVoid( 0x010C80883550D433, p0, p1 ); } // call 0x144C19D10
	inline void SET_OBJECT_FORCE_VEHICLES_TO_AVOID( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x309B4C55880CC0D3, p0, p1 ); } // call 0x144C19CD0
	inline void _SET_OBJECT_BREAK_SCALE( const Guid & p0, float p1 ) { call::InvokeVoid( 0xE809A77600466002, p0, p1 ); } // call 0x144C19C70
	inline void SET_OBJECT_GLOW_IN_SAME_TEAM( const Guid & p0, float p1 ) { call::InvokeVoid( 0x9CD391093154AB0B, p0, p1 ); } // call 0x144C19C10
	inline void _SET_OBJECT_KICKABLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2B67D96048FE825B, p0, p1 ); } // call 0x144C19BB0
	inline void _0xADD7D9C0205EDC80( const Guid & p0, const Guid & p1 ) { call::InvokeVoid( 0xADD7D9C0205EDC80, p0, p1 ); } // call 0x144C19A40
	inline void SET_OBJECT_PHYSICS_PARAMS( const Guid & p0, float p1, float p2, const Guid & p3, const Guid & p4, float p5, float p6, float p7 ) { call::InvokeVoid( 0x218206F00920916F, p0, p1, p2, p3, p4, p5, p6, p7 ); } // call 0x144C19780
	inline void _0xCC3E4B57B7CE42AB( const Guid & p0, float p1 ) { call::InvokeVoid( 0xCC3E4B57B7CE42AB, p0, p1 ); } // call 0x144C19710
	inline void _SET_OBJECT_TARGETTABLE_FOCUS( const Guid & p0, bool p1, bool p2 ) { call::InvokeVoid( 0xB8E55F715DD8ED17, p0, p1, p2 ); } // call 0x144C195E0
	inline void SET_OBJECT_SPEED_BOOST_AMOUNT( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x59989637210610E8, p0, p1 ); } // call 0x144C19590
	inline void _0x2B4E089BA69A7F64( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x2B4E089BA69A7F64, p0, p1 ); } // call 0x144C19540
	inline void SET_OBJECT_TARGETTABLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xF0A5027E758C6E96, p0, p1 ); } // call 0x144C19420
	inline void SET_OBJECT_TINT_INDEX( const Guid & p0, int p1 ) { call::InvokeVoid( 0xACDB2FCC68E25FFA, p0, p1 ); } // call 0x144C193A0
	inline void _0x3A5FF20611E0852E( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x3A5FF20611E0852E, p0, p1 ); } // call 0x144C19360
	inline void _0x95B2FC8B4221753B( const Guid & p0, void * p1 ) { call::InvokeVoid( 0x95B2FC8B4221753B, p0, p1 ); } // call 0x144C192A0
	inline void BLOCK_PICKUP_FROM_PLAYER_COLLECTION( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x8F449242470AF9DF, p0, p1 ); } // call 0x144C19250
	inline void _0x72B6A7519D066200( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x72B6A7519D066200, p0, p1 ); } // call 0x144C191D0
	inline void _0x9EA506425251CEF5( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x9EA506425251CEF5, p0, p1 ); } // call 0x144C19180
	inline void SET_PICKUP_NOT_LOOTABLE( const Guid & p0, bool p1 ) { call::InvokeVoid( 0x0DE5F3C56D17809F, p0, p1 ); } // call 0x144C19110
	inline void _0xFB2F78A04FC0C8EE( const Guid & p0, int p1 ) { call::InvokeVoid( 0xFB2F78A04FC0C8EE, p0, p1 ); } // call 0x144C190C0
	inline void _0x5E4DAB1B523144E7( const Guid & p0, float p1 ) { call::InvokeVoid( 0x5E4DAB1B523144E7, p0, p1 ); } // call 0x144C19050
	inline void SET_OBJECT_TAKES_DAMAGE_FROM_COLLIDING_WITH_BUILDINGS( const Guid & p0, bool p1 ) { call::InvokeVoid( 0xAAEF5A2D1490E564, p0, p1 ); } // call 0x144C19000
	inline void _0xA8A34E5AC8A36D95() { call::InvokeVoid( 0xA8A34E5AC8A36D95 ); } // inline
	inline void * _0x6321D48241F15CF0( int p0, int p1, void * p2, int p3 ) { return call::Invoke<void *>( 0x6321D48241F15CF0, p0, p1, p2, p3 ); } // call 0x144C189F0
	inline bool _0x9D116AD25640C507( const Guid & p0 ) { return call::Invoke<int>( 0x9D116AD25640C507, p0 ) != 0; } // call 0x144C189B0
	inline void _0xA63E7E095D355162( void * p0, int p1, bool p2 ) { call::InvokeVoid( 0xA63E7E095D355162, p0, p1, p2 ); } // call 0x144C18940
	inline bool _0xE8AC2129CAFCF569( void * p0, int p1 ) { return call::Invoke<int>( 0xE8AC2129CAFCF569, p0, p1 ) != 0; } // call 0x144C188F0
	inline bool _0x5884F8A080EB112A( void * p0, int p1 ) { return call::Invoke<int>( 0x5884F8A080EB112A, p0, p1 ) != 0; } // call 0x144C188E0
	inline bool _0x53FA6326711A0183( const Guid & p0, bool p1 ) { return call::Invoke<int>( 0x53FA6326711A0183, p0, p1 ) != 0; } // call 0x144C18880
	inline bool _0x6ACBD6952CABDC9E( const Guid & p0 ) { return call::Invoke<int>( 0x6ACBD6952CABDC9E, p0 ) != 0; } // call 0x144C18820
	inline void _0x76570C38C86DF1F3( const Guid & p0, int p1 ) { call::InvokeVoid( 0x76570C38C86DF1F3, p0, p1 ); } // call 0x144C18810
	inline bool _0x024B350665F335D4( const Guid & p0 ) { return call::Invoke<int>( 0x024B350665F335D4, p0 ) != 0; } // call 0x144C187B0
	inline bool _0x455AEFACDC8EA909( int p0, bool p1 ) { return call::Invoke<int>( 0x455AEFACDC8EA909, p0, p1 ) != 0; } // call 0x144C18780
	inline bool NETWORK_TRY_ACCESS_TUNABLE_BOOL_HASH( int p0, int p1, bool p2 ) { return call::Invoke<int>( 0x5662B4D94D52A2D6, p0, p1, p2 ) != 0; } // call 0x144C18770
	inline float _0x69C5F4C25BE3A6C6( int p0, float p1 ) { return call::Invoke<float>( 0x69C5F4C25BE3A6C6, p0, p1 ); } // call 0x144C18720
	inline int _0x5CC58B425D05D95C( int p0, int p1 ) { return call::Invoke<int>( 0x5CC58B425D05D95C, p0, p1 ); } // call 0x144C186D0
	inline int NETWORK_TRY_ACCESS_TUNABLE_INT_HASH( int p0, int p1, int p2 ) { return call::Invoke<int>( 0xC98E688B5DA1FF94, p0, p1, p2 ); } // call 0x144C186C0
	inline void _0xD648B8B1C7FFB862( const Guid & p0 ) { call::InvokeVoid( 0xD648B8B1C7FFB862, p0 ); } // call 0x144C18650
	inline void _0xE62A9E552D9C4407() { call::InvokeVoid( 0xE62A9E552D9C4407 ); } // inline
	inline bool _0x4E8B8FB65B80AA74( const Guid & p0 ) { return call::Invoke<int>( 0x4E8B8FB65B80AA74, p0 ) != 0; } // call 0x144C18600
	inline bool _0xD0E93B68BF567D00( const Guid & p0 ) { return call::Invoke<int>( 0xD0E93B68BF567D00, p0 ) != 0; } // call 0x144C185B0
	inline bool _0x7030AF245D52AA90( const Guid & p0 ) { return call::Invoke<int>( 0x7030AF245D52AA90, p0 ) != 0; } // call 0x145E90680
	inline int _0x1DC671CA5DD91A31( const Guid & p0, int p1 ) { return call::Invoke<int>( 0x1DC671CA5DD91A31, p0, p1 ); } // call 0x144C18580
	inline void * _0xC9C4698B309482AE( const Guid & p0 ) { return call::Invoke<void *>( 0xC9C4698B309482AE, p0 ); } // call 0x144C18550
	inline void _0x5014CBD0304182E2( const Guid & p0, int p1, int p2, float p3 ) { call::InvokeVoid( 0x5014CBD0304182E2, p0, p1, p2, p3 ); } // call 0x144C18420
	inline float _0x7C8AC0F560017D7F( const Guid & p0, const Guid & p1 ) { return call::Invoke<float>( 0x7C8AC0F560017D7F, p0, p1 ); } // call 0x144D03C40
	inline float _0x90F8BA5B0E2D4FCE( float p0 ) { return call::Invoke<float>( 0x90F8BA5B0E2D4FCE, p0 ); } // call 0x144D03BD0
	inline Guid _0x06F98A13115019C0( const Guid & p0, const Guid & p1 ) { return call::Invoke<Guid>( 0x06F98A13115019C0, p0, p1 ); } // call 0x144D03BA0
	inline float _0x4449261FC4102397( const Guid & p0, const Guid & p1 ) { return call::Invoke<float>( 0x4449261FC4102397, p0, p1 ); } // call 0x1455DB640
	inline float _0xABF30063C8C9F685( const Guid & p0, const Guid & p1 ) { return call::Invoke<float>( 0xABF30063C8C9F685, p0, p1 ); } // call 0x1455DB620
	inline Guid _0x81850B13F1D13E85( const Guid & p0 ) { return call::Invoke<Guid>( 0x81850B13F1D13E85, p0 ); } // call 0x144D039F0
	inline Guid _0x5E0BCBEB228DF00B( const Guid & p0 ) { return call::Invoke<Guid>( 0x5E0BCBEB228DF00B, p0 ); } // call 0x144D03840
	inline bool _0x1D0555307B605F8A( const Guid & p0, const Guid & p1, float p2 ) { return call::Invoke<int>( 0x1D0555307B605F8A, p0, p1, p2 ) != 0; } // call 0x1455DB5F0
	inline Guid _0x41BD4E31917C5AEF( float p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<Guid>( 0x41BD4E31917C5AEF, p0, p1, p2 ); } // call 0x1455DB5D0
	inline Guid _0x61E0D6465AD78AFB( const Guid & p0, const Guid & p1, void * p2, void * p3, const Guid & p4 ) { return call::Invoke<Guid>( 0x61E0D6465AD78AFB, p0, p1, p2, p3, p4 ); } // call 0x142155720
	inline Guid _0xAE4D2A87E110B846( float p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<Guid>( 0xAE4D2A87E110B846, p0, p1, p2 ); } // call 0x144D037C0
	inline Guid _0x25FF7C675A285834( const Guid & p0 ) { return call::Invoke<Guid>( 0x25FF7C675A285834, p0 ); } // call 0x1455DB580
	inline float _0x527163D2EBCE5901( const Guid & p0 ) { return call::Invoke<float>( 0x527163D2EBCE5901, p0 ); } // call 0x1421556E0
	inline Guid _0x83BA93D87006F38E( const Guid & p0, float p1 ) { return call::Invoke<Guid>( 0x83BA93D87006F38E, p0, p1 ); } // call 0x144D03660
	inline Guid _0x53DA6DDBC0DADAA4( const Guid & p0, const Guid & p1 ) { return call::Invoke<Guid>( 0x53DA6DDBC0DADAA4, p0, p1 ); } // call 0x1455DB3B0
	inline Guid _0xD428C97CC219B340( const Guid & p0 ) { return call::Invoke<Guid>( 0xD428C97CC219B340, p0 ); } // call 0x144D03640
	inline Guid _0xE3C343F66DED7D96( const Guid & p0, const Guid & p1 ) { return call::Invoke<Guid>( 0xE3C343F66DED7D96, p0, p1 ); } // call 0x1455DB340
	inline Guid _0x75D7EF05B2C9D30B( const Guid & p0 ) { return call::Invoke<Guid>( 0x75D7EF05B2C9D30B, p0 ); } // call 0x144D033C0
	inline Guid _0xB228F1A9A107367F( const Guid & p0 ) { return call::Invoke<Guid>( 0xB228F1A9A107367F, p0 ); } // call 0x1455DB0D0
	inline Guid _0xEF69383F9A5F5FEC( const Guid & p0, const Guid & p1 ) { return call::Invoke<Guid>( 0xEF69383F9A5F5FEC, p0, p1 ); } // call 0x1455DB070
	inline Guid _0xC8A929793818F6BF( const Guid & p0, const Guid & p1 ) { return call::Invoke<Guid>( 0xC8A929793818F6BF, p0, p1 ); } // call 0x1455DB000
	inline float _0xB6FFECAB2549FE11() { return call::Invoke<float>( 0xB6FFECAB2549FE11 ); } // call 0x144D03380
	inline Guid _0x7E150FA21ADC5E1F( const Guid & p0, const Guid & p1 ) { return call::Invoke<Guid>( 0x7E150FA21ADC5E1F, p0, p1 ); } // call 0x144D03300
	inline Guid _0xD48FDE10275D4C71( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<Guid>( 0xD48FDE10275D4C71, p0, p1, p2, p3 ); } // call 0x144D03230
	inline Guid _0x16DA34BADFD445EB( const Guid & p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<Guid>( 0x16DA34BADFD445EB, p0, p1, p2 ); } // call 0x144D031D0
	inline Guid _0xC6DF776D9053B4A3( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<Guid>( 0xC6DF776D9053B4A3, p0, p1, p2, p3 ); } // call 0x144D030F0
	inline Guid _0x74B68D0A64C21EB3( const Guid & p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<Guid>( 0x74B68D0A64C21EB3, p0, p1, p2 ); } // call 0x144D03080
	inline Guid _0xB58652BD3DB0AEAE( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3, const Guid & p4, const Guid & p5 ) { return call::Invoke<Guid>( 0xB58652BD3DB0AEAE, p0, p1, p2, p3, p4, p5 ); } // call 0x144D02F90
	inline Guid _0x28BFE725421EEFC9( const Guid & p0, const Guid & p1, const Guid & p2, const Guid & p3 ) { return call::Invoke<Guid>( 0x28BFE725421EEFC9, p0, p1, p2, p3 ); } // call 0x144D02F30
	inline Guid _0x94B7B94C14707DBF( float p0, const Guid & p1, const Guid & p2 ) { return call::Invoke<Guid>( 0x94B7B94C14707DBF, p0, p1, p2 ); } // call 0x144D02BC0
}
// END GENERATED NATIVES
