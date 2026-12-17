#include "VehicleSearch.h"
#include "..\Utility\Hooking.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"

#include <cstddef>
#include <cstdint>
#include <cstring>

using namespace Utility;

namespace {

	// The vehicle filter: ( vehicle, model index, search flags ) -> whether the vehicle qualifies.
	constexpr const char * FilterSignature = "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 78 0F B6 81 FA 00 00 00 44 89 C6 89 D3";

	// In the filter: the call to the candidate check at +1, then the seat component lookup by entity id at +0x20.
	constexpr const char * SeatWalkSignature = "E8 ? ? ? ? 31 DB BD 00 00 00 00 84 C0 0F 84 ? ? ? ? 48 8B 44 24 ? 8B 88 9C 00 00 00 E8 ? ? ? ? 49 89 C7 49 89 C6";

	// In the filter, after the seat walk: the call at +0xD to the test of the vehicle's word at +0xC0 that decides the result.
	constexpr const char * DetailTestSignature = "48 8B 44 24 ? 0F B7 88 C0 00 00 00 E8 ? ? ? ? 89 C5 EB";

	// In the occupant check: the call at +0xB to the lookup of the ped component whose task list at +0x650 it reads.
	constexpr const char * OccupantTasksSignature = "83 F8 05 72 ? 8B 8E 9C 00 00 00 E8 ? ? ? ? 48 8B 80 50 06 00 00 48 63 48 10";

	// GET_CLOSEST_VEHICLE and GET_RANDOM_VEHICLE_IN_SPHERE as SDK/inc/natives.h names them for Grand Theft Auto V.
	constexpr uint64_t ClosestVehicleV = 0xF73EB622C4F1689B;
	constexpr uint64_t RandomVehicleInSphereV = 0x386F6CE5BAF6091C;

	constexpr uint32_t EntityIdOffset = 0x9C;
	constexpr uint32_t DetailOffset = 0xC0;
	constexpr uint32_t TaskListOffset = 0x650;

	// A task list with no current task and no task being added, which the occupant check accepts.
	struct TaskList {
		uint8_t		pad0[0x10];
		int32_t		current = -1;
		uint8_t		pad1[0x34];
		void *		adding = nullptr;
	};
	static_assert( offsetof( TaskList, current ) == 0x10 && offsetof( TaskList, adding ) == 0x48 );

	TaskList		g_noTasks;
	void *			g_noTaskComponent[TaskListOffset / sizeof( void * ) + 1] = {};

	using Filter = bool( * )( uint8_t * vehicle, uint32_t modelIndex, uint32_t flags );
	using CandidateCheck = bool( * )( uint8_t * vehicle, uint8_t * criteria, bool recurse );
	using ComponentLookup = void * ( * )( uint32_t entityId );
	using DetailTest = bool( * )( uint16_t detail );

	Filter			g_filter = nullptr;
	CandidateCheck	g_candidateCheck = nullptr;
	ComponentLookup	g_seatComponent = nullptr;
	DetailTest		g_detailTest = nullptr;
	ComponentLookup	g_occupantTasks = nullptr;

	// Set while the filter runs on a vehicle without seats: the candidate check then reports its verdict here and
	// answers false, so the filter returns before its seat walk.
	thread_local bool	t_seatless = false;
	thread_local bool	t_candidate = false;

	// Set while a Grand Theft Auto V script's vehicle search runs.
	thread_local bool	t_anyDetail = false;

	bool OnCandidateCheck( uint8_t * vehicle, uint8_t * criteria, bool recurse ) {

		if ( !t_seatless ) {
			return g_candidateCheck( vehicle, criteria, recurse );
		}

		// The check recurses into attached vehicles, which must get the plain answer.
		t_seatless = false;
		t_candidate = g_candidateCheck( vehicle, criteria, recurse );
		return false;
	}

	// The title's search takes only vehicles whose word at +0xC0 is 6, as a mission vehicle's is; ambient vehicles hold 9.
	// Grand Theft Auto V's search has no such test.
	bool OnDetailTest( uint16_t detail ) {

		return t_anyDetail || g_detailTest( detail );
	}

	// A ped in a seat may lack the component; it then has no task that could exclude its vehicle.
	void * OnOccupantTasks( uint32_t pedId ) {

		void * component = g_occupantTasks( pedId );
		return component != nullptr ? component : g_noTaskComponent;
	}

	// Points the rel32 call at site to target through a jump placed within reach of it; original gets the callee.
	bool RedirectCall( uint8_t * site, void * target, ComponentLookup & original ) {

		SYSTEM_INFO system;
		GetSystemInfo( &system );
		const uintptr_t granularity = system.dwAllocationGranularity;
		const uintptr_t lowest = reinterpret_cast<uintptr_t>( site ) - 0x70000000;

		uint8_t * stub = nullptr;
		for ( uintptr_t address = ( reinterpret_cast<uintptr_t>( site ) & ~( granularity - 1 ) ) - granularity; address > lowest && stub == nullptr; address -= granularity ) {
			MEMORY_BASIC_INFORMATION region;
			if ( VirtualQuery( reinterpret_cast<void *>( address ), &region, sizeof( region ) ) == 0 ) {
				break;
			}
			if ( region.State == MEM_FREE ) {
				stub = static_cast<uint8_t *>( VirtualAlloc( reinterpret_cast<void *>( address ), 16, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE ) );
			}
		}
		if ( stub == nullptr ) {
			return false;
		}

		// jmp qword ptr [rip+0], then the target.
		const uint8_t jump[] = { 0xFF, 0x25, 0x00, 0x00, 0x00, 0x00 };
		memcpy( stub, jump, sizeof( jump ) );
		memcpy( stub + sizeof( jump ), &target, sizeof( target ) );

		original = FollowOperand<void *( uint32_t )>( site + 1 );
		const int32_t relative = static_cast<int32_t>( reinterpret_cast<intptr_t>( stub ) - reinterpret_cast<intptr_t>( site + 5 ) );

		DWORD protection;
		if ( !VirtualProtect( site + 1, sizeof( relative ), PAGE_EXECUTE_READWRITE, &protection ) ) {
			return false;
		}
		memcpy( site + 1, &relative, sizeof( relative ) );
		VirtualProtect( site + 1, sizeof( relative ), protection, &protection );
		FlushInstructionCache( GetCurrentProcess(), site, 5 );
		return true;
	}

	bool OnFilter( uint8_t * vehicle, uint32_t modelIndex, uint32_t flags ) {

		if ( g_seatComponent( *reinterpret_cast<uint32_t *>( vehicle + EntityIdOffset ) ) != nullptr ) {
			return g_filter( vehicle, modelIndex, flags );
		}

		// A fault in the filter unwinds past this frame to the native call's handler; the flags must not outlive it.
		bool candidate = false;
		t_seatless = true;
		t_candidate = false;
		__try {
			g_filter( vehicle, modelIndex, flags );
			candidate = t_candidate;
		} __finally {
			t_seatless = false;
			t_candidate = false;
		}

		return candidate && OnDetailTest( *reinterpret_cast<uint16_t *>( vehicle + DetailOffset ) );
	}
}

void VehicleSearch::Invoke( uint64_t hashV, rage::six::NativeHandlerFunction handler, rage::six::NativeFrame * frame ) {

	if ( hashV != ClosestVehicleV && hashV != RandomVehicleInSphereV ) {
		handler( frame );
		return;
	}

	const bool previous = t_anyDetail;
	t_anyDetail = true;
	__try {
		handler( frame );
	} __finally {
		t_anyDetail = previous;
	}
}

bool VehicleSearch::Install() {

	uint8_t * filter = FindOptionalPattern<uint8_t>( "vehicleSearchFilter", FilterSignature );
	const uint8_t * seatWalk = FindOptionalPattern<uint8_t>( "vehicleSearchSeatWalk", SeatWalkSignature );
	const uint8_t * detailTest = FindOptionalPattern<uint8_t>( "vehicleSearchDetailTest", DetailTestSignature );
	if ( filter == nullptr || seatWalk == nullptr || detailTest == nullptr || seatWalk < filter || detailTest < seatWalk ) {
		LOG_WARNING( "VI vehicle search filter not found; GET_CLOSEST_VEHICLE faults on vehicles without seats" );
		return false;
	}

	g_filter = reinterpret_cast<Filter>( filter );
	g_candidateCheck = FollowOperand<bool( uint8_t *, uint8_t *, bool )>( seatWalk + 1 );
	g_seatComponent = FollowOperand<void *( uint32_t )>( seatWalk + 0x20 );
	g_detailTest = FollowOperand<bool( uint16_t )>( detailTest + 0xD );

	if ( !CreateHook( g_candidateCheck, &OnCandidateCheck ) || !CreateHook( g_filter, &OnFilter ) || !CreateHook( g_detailTest, &OnDetailTest ) || !ApplyHooks() ) {
		LOG_WARNING( "VI vehicle search filter could not be hooked; GET_CLOSEST_VEHICLE faults on vehicles without seats" );
		return false;
	}

	g_noTaskComponent[TaskListOffset / sizeof( void * )] = &g_noTasks;
	uint8_t * occupantTasks = FindOptionalPattern<uint8_t>( "vehicleSearchOccupantTasks", OccupantTasksSignature, 0xB );
	if ( occupantTasks == nullptr || !RedirectCall( occupantTasks, reinterpret_cast<void *>( &OnOccupantTasks ), g_occupantTasks ) ) {
		LOG_WARNING( "VI vehicle search occupant check not redirected; GET_CLOSEST_VEHICLE faults on occupants without tasks" );
		return false;
	}
	return true;
}
