#pragma once

#include "..\OpenVHook.h"
#include "..\DirectXHook\Overlay.h"
#include "..\Utility\GameTitle.h"

#include "NativeInvoker.h"
#include "Pools.h"

class ScriptThread;

// RAGE's script runtime as a plugin script sees it. The behaviour is here and is the same for every supported version
// of the engine; a version supplies only the instrumentation below it. Where a version has nothing to give, a call
// returns the empty result documented here instead of failing.
class ScriptEngine {
public:

	// The engine version of the running title; waits until the title has been identified.
	static ScriptEngine &	Get();

	// The engine version a game runs on.
	static ScriptEngine &	For( Utility::GameId game );

	// Hooks the overlay and locates the script runtime. Until it succeeds every native yields a zeroed result and no
	// globals or entities are found.
	bool					Initialize();

	// Has the title run the thread's DoRun once per script update, after its own scripts.
	void					AttachThread( ScriptThread * thread );

	// Calls the native with that hash on the context's arguments and returns a pointer to its results. A native the
	// running version lacks, or one that faults, yields a zeroed result.
	uint64_t *				CallNative( uint64_t hash, NativeContext & context );

	// Null for a handle that names no live entity.
	uint8_t *				GetEntityAddress( int handle );

	// Whether the title is in a state where scripts may start.
	virtual bool			IsPlaying() const = 0;

	// Index into the SDK's eGameVersion; -1 for a build or title that has no entry there.
	virtual int				GetGameVersion() const = 0;

	// Null when the title's script globals cannot be reached.
	virtual uint64_t *		GetGlobal( int index ) = 0;

	// Writes up to maxHandles script handles of live entities and returns how many; 0 for a kind the title does not pool.
	virtual int				GetEntities( EntityKind kind, int * handles, int maxHandles ) = 0;

	virtual Overlay &		GetOverlay() = 0;

protected:

	// Names a native of the running engine version; only the version that produced it can invoke it.
	typedef void * NativeHandler;

	~ScriptEngine() = default;

	// Finds the runtime's structures and functions in the title.
	virtual bool			Locate() = 0;

	// Arranges for the title to run the thread; false when it cannot.
	virtual bool			InstallThread( ScriptThread * thread ) = 0;

	// Null when the version has no native with that hash. Asked once per hash.
	virtual NativeHandler	FindNative( uint64_t hash ) = 0;

	virtual uint64_t *		InvokeNative( NativeHandler handler, NativeContext & context ) = 0;

	virtual uint8_t *		FindEntity( int handle ) = 0;

	// For a version that learns all of its natives while locating.
	void					AddNative( uint64_t hash, NativeHandler handler ) { m_natives.emplace( hash, handler ); }
	size_t					GetNativeCount() const { return m_natives.size(); }

	// Null for a hash no native has been added or found under.
	NativeHandler			GetKnownNative( uint64_t hash ) const { auto known = m_natives.find( hash ); return known != m_natives.end() ? known->second : nullptr; }

private:

	NativeHandler			GetNativeHandler( uint64_t hash );

	bool											m_located = false;
	std::unordered_map<uint64_t, NativeHandler>		m_natives;
};
