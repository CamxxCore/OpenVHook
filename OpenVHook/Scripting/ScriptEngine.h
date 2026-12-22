#pragma once

#include "..\DirectXHook\Overlay.h"
#include "..\Utility\Game.h"

#include "NativeInvoker.h"
#include "Pools.h"

#include <atomic>

// RAGE's script runtime as a plugin script sees it. The behaviour is here and is the same for every supported version
// of the engine; a version supplies only the instrumentation below it. Where a version has nothing to give, a call
// returns the empty result documented here instead of failing.
class ScriptEngine {
public:

	// The engine version of the running title; waits until the title has been identified.
	static ScriptEngine &	Get();

	// Runs on the update thread as soon as the image is known, before waiting for a window or swap chain.
	virtual void			PrepareScriptPool() {}

	// Takes startup one step further. A step that still waits on the title is tried again on the next call, so nothing
	// here blocks; once attached the title schedules the registered scripts.
	void					Update();

	// Calls the native with that hash on the context's arguments and returns a pointer to its results. A native the
	// running version lacks, or one that faults or is paused by its FaultCutoff, yields a zeroed result, as does every
	// native until the version has bound the title's natives.
	uint64_t *				CallNative( uint64_t hash, NativeContext & context );

	// Null for a handle that names no live entity.
	uint8_t *				GetEntityAddress( int handle );

	// The script handle of the entity at that address, registering the entity with the script runtime when it has
	// none yet; 0 for a null address or when the title offers no way to register it.
	int						GetEntityHandle( uint8_t * address );

	// Whether the title is in a state where scripts may start.
	virtual bool			IsPlaying() const = 0;

	// Index into the SDK's eGameVersion; -1 for a build or title that has no entry there.
	virtual int				GetGameVersion() const = 0;

	// Null when the title's script globals cannot be reached.
	virtual uint64_t *		GetGlobal( int index ) = 0;

	// Writes up to maxHandles script handles of live entities and returns how many; 0 for a kind the title does not pool.
	virtual int				GetEntities( EntityKind kind, int * handles, int maxHandles ) = 0;

	virtual Overlay &		GetOverlay() = 0;

	// Shows text in the game's own notification feed; false where the version has no direct feed entry.
	virtual bool			ShowNotification( const char * text, float seconds ) { return false; }

protected:

	~ScriptEngine() = default;

	// The version's lookup table: every address it needs from the title, each found by its signature. False when a
	// required one is missing.
	virtual bool			Initialize() = 0;

	// Whether the title has brought its script runtime far enough up to attach to.
	virtual bool			IsRuntimeReady() { return true; }

	// Binds to what Initialize found, m_natives included, and installs the script scheduler.
	virtual bool			Attach() = 0;

	virtual uint8_t *		FindEntity( int handle ) = 0;
	virtual int				FindHandle( uint8_t * address ) = 0;

public:

	// The title's own two-slot reference for a script handle, and back; false and 0 where the title has none.
	virtual bool			GetEntityReference( int handle, uint64_t * reference ) { return false; }
	virtual int				GetEntityHandle( const uint64_t * reference ) { return 0; }

protected:

	// How deep the calling thread holds the title's native lock; 0 when it holds none or the title has none.
	virtual uint32_t		NativeLockDepth() const { return 0; }

	// After a handler faulted holding the native lock, releases it down to the depth held before the call.
	virtual void			ReleaseNativeLock( uint32_t depth ) {}

	NativeInvoker			m_natives;

private:

	// Each engine version defines its own.
	static ScriptEngine &	GetVersionV();
	static ScriptEngine &	GetVersionVI();

	// Startup in the order it runs.
	enum class Step { Failed, AttachInput, HookOverlay, Initialize, AwaitRuntime, Attach, Running };

	StartupStatus			Run( Step step );

	std::atomic<Step>		m_step{ Step::AttachInput };
};
