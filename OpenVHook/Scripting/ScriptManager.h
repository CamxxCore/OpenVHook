#pragma once

#include "ScriptThread.h"
#include "NativeInvoker.h"

class ScriptManagerContext : public NativeContext {
public:

	ScriptManagerContext()
		: NativeContext() {
	}

	void Reset() {

		ParamCount = 0;
		BufferCount = 0;
	}
};

#undef Yield

class Script {
public:

	Script( void( *function )( ), const std::string& scriptName ) {
		name = scriptName;
		m_fiber = nullptr;
		m_callback = function;
		m_wakeTime = 0;
		m_sleepingForever = false;
	}

	~Script() {

		if ( m_fiber ) {
			DeleteFiber( m_fiber );
		}
	}

	void Tick();

	void Yield( uint32_t time );

	void( *GetCallbackFunction() )( ) {

		return m_callback;
	}

	std::string     name;

private:

	HANDLE			m_fiber;
	uint64_t		m_wakeTime;
	bool			m_sleepingForever;
	void( *m_callback )( );

	void			Run();
};

typedef std::map<HMODULE,std::vector<std::shared_ptr<Script>>> ScriptMap;

class ScriptManagerThread : public ScriptThread {

	ScriptMap					m_scripts;
	std::vector<std::string>	m_scriptNames;
	std::recursive_mutex		m_loadMutex;
	bool						m_pluginsLoaded = false;

public:

	void			DoRun() override;
	void					Reset( uint32_t scriptHash, void * pArgs, uint32_t argCount ) override;
	size_t					LoadScripts();
	void					FreeScripts();
	void					ReloadScripts();
	size_t					Count();
	void					AddScript( HMODULE module, void( *fn )( ) );
	void					RemoveScript( void( *fn )( ) );
	void					RemoveScript( HMODULE module );
};

namespace ScriptManager {

	void					HandleKeyEvent(DWORD key, WORD repeats, BYTE scanCode, BOOL isExtended, BOOL isWithAlt, BOOL wasDownBefore, BOOL isUpNow);
}

extern ScriptManagerThread	g_scriptManagerThread;

