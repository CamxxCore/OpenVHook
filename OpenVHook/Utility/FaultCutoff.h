#pragma once

#include <stdint.h>

// Keeps a bad call from being repeated every frame: after three faults in a row calls pause for ten seconds, then one is
// let through, and another fault starts the next pause. A call that returns clears the count.
class FaultCutoff {
public:

	static constexpr uint32_t	FaultLimit = 3;
	static constexpr uint64_t	PauseMilliseconds = 10000;

	bool Allows( uint64_t now ) const { return m_faults < FaultLimit || now >= m_resumeTime; }

	void Returned() { m_faults = 0; }

	// True when the fault starts a pause.
	bool Faulted( uint64_t now ) {

		if ( m_faults < FaultLimit && ++m_faults < FaultLimit ) {
			return false;
		}

		m_resumeTime = now + PauseMilliseconds;
		return true;
	}

private:

	uint32_t	m_faults = 0;
	uint64_t	m_resumeTime = 0;
};
