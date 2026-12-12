#pragma once

#include "..\OpenVHook.h"
#include "..\DirectXHook\Overlay.h"
#include "..\Utility\GameTitle.h"

#include "NativeInvoker.h"
#include "Pools.h"

class ScriptThread;

// RAGE's script runtime as a plugin script sees it, answered the same way by every supported version of the engine.
// Where a version has nothing to give, the call returns the empty result documented here instead of failing.
class ScriptEngine {
public:

	// Names a native of the running engine version; only the engine that returned it can call it.
	typedef void * NativeHandler;

	// The engine version of the running title; waits until the title has been identified.
	static ScriptEngine &	Get();

	// The engine version a game runs on.
	static ScriptEngine &	For( Utility::GameId game );

	// Locates the script runtime in the running title. Until it succeeds natives resolve to null and no globals or entities are found.
	virtual bool			Initialize() = 0;

	// Has the title run the thread's DoRun once per script update, after its own scripts.
	virtual void			AttachThread( ScriptThread * thread ) = 0;

	// Whether the title is in a state where scripts may start.
	virtual bool			IsPlaying() const = 0;

	// Index into the SDK's eGameVersion; -1 for a build or title that has no entry there.
	virtual int				GetGameVersion() const = 0;

	// Null when the title has no native with that hash.
	virtual NativeHandler	GetNativeHandler( uint64_t hash ) = 0;

	// Calls a native handler with the context's arguments and returns a pointer to its results.
	virtual uint64_t *		CallNative( NativeHandler handler, NativeContext * context ) = 0;

	// Null when the title's script globals cannot be reached.
	virtual uint64_t *		GetGlobal( int index ) = 0;

	// Null for a handle that names no live entity.
	virtual uint8_t *		GetEntityAddress( int handle ) = 0;

	// Writes up to maxHandles script handles of live entities and returns how many; 0 for a kind the title does not pool.
	virtual int				GetEntities( EntityKind kind, int * handles, int maxHandles ) = 0;

	virtual Overlay &		GetOverlay() = 0;

protected:

	~ScriptEngine() = default;
};
