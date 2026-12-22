#pragma once

#include "..\Input\InputHook.h"

#include <mutex>
#include <unordered_map>

// Answers Grand Theft Auto V's reads of a disabled control from the keyboard and mouse. Grand Theft Auto VI stops
// updating an action a script has disabled and has no native that reads one, so the control's own value stays idle.
// A control is read through Grand Theft Auto V's default keyboard and mouse binding for it.
class DeviceControls {
public:

	// Sets result for a read by one of Grand Theft Auto V's disabled-control natives of a control bound here, and
	// returns whether it did. A press or a release is one that happened since the script's previous tick.
	bool	Answer( uint64_t nativeV, uint32_t control, const void * script, uint64_t & result );

	void	EndTick( const void * script );

private:

	struct Tick {
		bool						sampled = false;
		InputHook::DeviceState		now = {};
		InputHook::DeviceState		before = {};
	};

	std::mutex								m_lock;
	std::unordered_map<const void *, Tick>	m_ticks;
};
