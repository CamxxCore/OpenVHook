#pragma once

#include "..\OpenVHook.h"

#include <atomic>
#include <map>
#include <memory>
#include <mutex>

#undef Yield

// One script a plugin registered, running on its own fiber.
class Script {
public:

	Script( void( *function )( ), const std::string& scriptName ) {
		name = scriptName;
		m_fiber = nullptr;
		m_callback = function;
		m_wakeTime = 0;
		m_sleepingForever = false;
	}

	~Script() { Reset(); }

	void Tick();
	void Reset();

	// The script whose fiber is running on this thread; null outside one.
	static const Script *	Current();
	bool Finished() const { return m_sleepingForever; }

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

// The plugins and the scripts they register. It loads and unloads the plugins, answers the SDK's exports, and runs the
// scripts whenever the engine says the title is updating its own.
class ScriptManager {

	ScriptMap					m_scripts;
	std::vector<std::string>	m_scriptNames;
	std::recursive_mutex		m_loadMutex;
	bool						m_pluginsLoaded = false;
	std::atomic<bool>			m_scriptsChanged{ false };

public:

	// Runs every script that is due. ScriptEngine has the title call this on its script update.
	void					Tick();

	// VI binds registered callbacks to individual engine scripts. Reloads exclude both operations.
	size_t					RegistrationCount();
	bool					TakeChanges() { return m_scriptsChanged.load() && m_scriptsChanged.exchange( false ); }
	void					VisitScripts( void ( *visit )( const ScriptMap & ) );
	bool					TickOne( const std::weak_ptr<Script> & script );

	// Starts every script from its entry again.
	void					Restart();

	// Unloads or reloads the plugins when Ctrl+R has been pressed; called on the update thread.
	void					Update();

	size_t					LoadScripts();
	void					FreeScripts();
	void					ReloadScripts();
	size_t					Count();
	void					AddScript( HMODULE module, void( *fn )( ) );
	void					RemoveScript( void( *fn )( ) );
	void					RemoveScript( HMODULE module );

	// Puts the calling script to sleep for that long; MAXDWORD for good.
	static void				Wait( uint32_t time );

	// The way Wait lets the game run when it is called on a thread that is not a script fiber; null for none.
	static void				SetThreadWait( void ( *wait )( uint32_t time ) );
};

extern ScriptManager	g_scriptManager;
