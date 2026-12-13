#pragma once

#include "NativeInvoker.h"

// Grand Theft Auto V compatibility calls that need the VI script VM.
class NativeUtilities {
public:

	struct Task {
		uint32_t pin[4] = {};
	};

	using CurrentTask = Task * ( * )( rage::six::ActiveThreadHolder *& vm );

	NativeUtilities( NativeInvoker & natives, CurrentTask current ) : m_natives( natives ), m_current( current ) {}

	void Bind();
	bool Call( uint64_t hash, NativeContext & context );
	void Release( Task & task );

private:

	friend struct ScriptHostTests;
	NativeInvoker & m_natives;
	CurrentTask m_current;

	typedef int64_t( *CallScriptFunction )( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount );
	typedef uint32_t *( *EnterScriptHeap )( uint32_t * scope, uint32_t heap );
	typedef int64_t( *LeaveScriptHeap )( uint32_t * scope );
	typedef int64_t( *PinScriptObject )( uint32_t * holder, void * object );
	typedef int64_t( *UnpinScriptObject )( uint32_t * holder );
	typedef char( *GetOwningScript )( uint32_t * script );

	// The handle of the entity made, 0 when none was.
	int							CreateEntity( bool vehicle, uint64_t model, uint64_t positionXY, uint64_t positionZ, uint64_t heading );
	bool						CallCreationFunction( rage::six::ActiveThreadHolder * vm, const rage::six::ScriptFunctionRef & function, const uint64_t * args, uint32_t count, uint64_t & task, Task & host );

	CallScriptFunction							m_callScriptFunction = nullptr;
	EnterScriptHeap								m_enterScriptHeap = nullptr;
	LeaveScriptHeap								m_leaveScriptHeap = nullptr;
	PinScriptObject								m_pinScriptObject = nullptr;
	UnpinScriptObject							m_unpinScriptObject = nullptr;
	GetOwningScript								m_getOwningScript = nullptr;

	// Every hash a Grand Theft Auto V script names a creation native by; true for the vehicle one.
	std::unordered_map<uint64_t, bool>			m_creationNatives;
};
