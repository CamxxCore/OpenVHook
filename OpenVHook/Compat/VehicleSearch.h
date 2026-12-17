#pragma once

#include "..\Scripting\RageTypes.h"

#include <cstdint>

// GET_CLOSEST_VEHICLE and GET_RANDOM_VEHICLE_IN_SPHERE on Grand Theft Auto VI test each candidate with a filter that
// walks the vehicle's seats without checking that it has any: a parked vehicle has no seat component, and the filter
// reads through null, and an occupant without a task component faults the same way. Install makes the filter treat a
// vehicle without seats as one without occupants, and an occupant without tasks as one with no task.
namespace VehicleSearch {

	// False when the build lacks the filter; the natives then keep the title's behaviour.
	bool Install();

	// Calls the handler for the Grand Theft Auto V native hashV names. Its vehicle searches take vehicles of every detail
	// level as Grand Theft Auto V does; the title's own callers keep the title's test, also after a handler faults.
	void Invoke( uint64_t hashV, rage::six::NativeHandlerFunction handler, rage::six::NativeFrame * frame );
}
