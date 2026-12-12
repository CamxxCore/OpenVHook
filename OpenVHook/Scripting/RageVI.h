#ifndef __RAGE_VI_H__
#define __RAGE_VI_H__

#include "ScriptEngine.h"
#include "ScriptThread.h"

// A script thread whose state is 7 has been killed; one with a program context is running a script. The engine finds
// a thread's context by looking its id up in the thread table.
struct ScriptThreadData
{
	uint8_t		pad0[0x344];
	uint8_t		state;
	uint8_t		pad345[3];
	uint32_t	id;
	uint8_t		pad34C[0x2C];
	void *		programContext;
};

// Script threads are kept in an open-addressed table of 16-byte entries.
struct ScriptThreadEntry
{
	uint32_t			threadId;
	uint32_t			pad;
	ScriptThreadData *	thread;
};

// The active thread is reached through a holder object at the TLS offset.
struct ScriptThreadHolder
{
	void *		pad0;
	scrThread *	activeThread;
};

// Handlers take { arguments, results, argument count, result count }; results go after the arguments.
struct NativeFrame
{
	void *		args;
	void *		results;
	uint32_t	argCount;
	uint32_t	resultCount;
};

// RAGE as Grand Theft Auto VI ships it: plugin scripts tick from a hook on scrThread::UpdateAll, and every native
// handler is found in the code by the hash it carries, so the SDK's hash is the engine's own.
class RageVI final : public ScriptEngine {
public:

	static RageVI &		Instance();

	bool				Initialize() override;
	void				AttachThread( ScriptThread * thread ) override;
	bool				IsPlaying() const override { return true; }
	int					GetGameVersion() const override { return -1; }

	NativeHandler		GetNativeHandler( uint64_t hash ) override;
	uint64_t *			CallNative( NativeHandler handler, NativeContext * context ) override;

	uint64_t *			GetGlobal( int ) override { return nullptr; }
	uint8_t *			GetEntityAddress( int handle ) override { return handle != -1 ? m_pools.FindObject( handle ) : nullptr; }
	int					GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }

	Overlay &			GetOverlay() override;

private:

	RageVI() = default;

	size_t				CollectNativeHandlers();
	scrThread *			FindLiveThread() const;
	static void			UpdateAllThenPlugins( void * threads );

	uint32_t			m_activeThreadTlsOffset = 0;
	uint32_t *			m_threadTableSize = nullptr;
	ScriptThreadEntry **	m_threadTable = nullptr;

	void( *m_updateAll )( void * threads ) = nullptr;
	ScriptThread *		m_pluginThread = nullptr;

	std::unordered_map<uint64_t, NativeHandler>	m_handlers;
	SlotPools			m_pools;
};

#endif // __RAGE_VI_H__
