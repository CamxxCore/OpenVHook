#pragma once

#include "RageTypes.h"

// A script thread OpenVHook owns, laid out as Grand Theft Auto V's GtaThread so that version of the engine can run it
// from its own thread collection. Every other version only calls DoRun.
class ScriptThread : public rage::five::scrThread {
private:

	char _0x00D0[64];
	void *						m_Handler;			//0x0110 
	char _0x0118[40];
	uint8_t						IsThisAMissionScript;	//0x0140 
	uint8_t						bSafeForNetworkGame;	//0x0141 
	char _0x0142[22];

public:

	virtual void						DoRun() = 0;

	virtual void						Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount );
	virtual State						Run( uint32_t opsToExecute );
	virtual State						Update( uint32_t opsToExecute );
	virtual void						Kill();

	inline void *						GetScriptHandler() { return m_Handler; }

};
