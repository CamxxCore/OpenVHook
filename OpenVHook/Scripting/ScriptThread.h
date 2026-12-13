#pragma once

#include "RageTypes.h"

// A script thread OpenVHook owns, laid out as Grand Theft Auto V's GtaThread so that version of the engine can run it
// from its own thread collection. Every other version only calls DoRun.
class ScriptThread : public rage::five::scrThread {
private:

	// Reserve the largest verified GtaThread tail. Its members move together
	// when the game changes the name fields preceding the script handler.
	alignas( 8 ) unsigned char m_extension[0x90]{};

	using UpdateFn = State ( * )( ScriptThread *, uint32_t );
	using ThreadFn = void ( * )( ScriptThread * );

	static UpdateFn	s_update;
	static ThreadFn	s_kill;
	static ThreadFn	s_initialise;
	static size_t	s_handlerOffset;

public:

	virtual void						DoRun() = 0;

	virtual void						Reset( uint32_t scriptHash, void* pArgs, uint32_t argCount );
	virtual State						Run( uint32_t opsToExecute );
	virtual State						Update( uint32_t opsToExecute );
	virtual void						Kill();

	static bool							LocateMethods();
	void *								GetScriptHandler() const;

};

static_assert( sizeof( rage::five::scrThread ) == 0xD0 && sizeof( ScriptThread ) == 0x160 );
