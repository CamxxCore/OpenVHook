#pragma once

#include "RageTypes.h"

// A script object a plugin's script host keeps alive between ticks; empty while pin[0] is 0.
struct ScriptHostTask {
	uint32_t pin[4] = {};
};

// The VI script VM's calls for running a script function from a plugin script host and keeping what it returns.
class ScriptFunctions {
public:

	// False when any of the VM's calls is missing.
	bool		Bind();
	bool		IsBound() const { return m_bound; }

	// Calls the function on the script heap given and pins the object it returns in the host's task. A fault in the call
	// leaves the heap, releases the pin and passes on to the caller.
	void		Call( rage::six::ActiveThreadHolder * vm, const rage::six::ScriptFunctionRef & function, const uint64_t * args, uint32_t count, uint32_t heap, uint64_t & result, ScriptHostTask & host );

	// The script the calling thread runs for; false when it cannot be read.
	bool		ReadOwningScript( uint32_t * script ) const;

	void		Release( ScriptHostTask & host );

private:

	friend struct ScriptHostTests;

	typedef int64_t( *CallScriptFunction )( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount );
	typedef uint32_t *( *EnterScriptHeap )( uint32_t * scope, uint32_t heap );
	typedef int64_t( *LeaveScriptHeap )( uint32_t * scope );
	typedef int64_t( *PinScriptObject )( uint32_t * holder, void * object );
	typedef int64_t( *UnpinScriptObject )( uint32_t * holder );
	typedef char( *GetOwningScript )( uint32_t * script );

	bool							m_bound = false;
	CallScriptFunction				m_callScriptFunction = nullptr;
	EnterScriptHeap					m_enterScriptHeap = nullptr;
	LeaveScriptHeap					m_leaveScriptHeap = nullptr;
	PinScriptObject					m_pinScriptObject = nullptr;
	UnpinScriptObject				m_unpinScriptObject = nullptr;
	GetOwningScript					m_getOwningScript = nullptr;
};
