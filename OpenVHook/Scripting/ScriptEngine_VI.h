#pragma once

#include "ScriptEngine.h"
#include "RageTypes.h"

// RAGE as Grand Theft Auto VI ships it: plugin scripts tick from a hook on scrThread::UpdateAll, and every native
// handler is found in the code by the hash it carries, so the SDK's hash is the engine's own.
class ScriptEngine_VI final : public ScriptEngine {
public:

	static ScriptEngine_VI &	Instance();

	bool						Initialize() override;
	void						AttachThread( ScriptThread * thread ) override;
	bool						IsPlaying() const override { return true; }
	int							GetGameVersion() const override { return -1; }

	NativeHandler				GetNativeHandler( uint64_t hash ) override;
	uint64_t *					CallNative( NativeHandler handler, NativeContext * context ) override;

	uint64_t *					GetGlobal( int ) override { return nullptr; }
	uint8_t *					GetEntityAddress( int handle ) override { return handle != -1 ? m_pools.FindObject( handle ) : nullptr; }
	int							GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }

	Overlay &					GetOverlay() override;

private:

	ScriptEngine_VI() = default;

	size_t						CollectNativeHandlers();
	rage::six::scrThread *		FindLiveThread() const;
	static void					Update( void * threads );

	uint32_t									m_activeThreadTlsOffset = 0;
	uint32_t *									m_threadTableSize = nullptr;
	rage::six::ThreadTableEntry **				m_threadTable = nullptr;

	void( *m_updateAll )( void * threads ) = nullptr;
	ScriptThread *								m_pluginThread = nullptr;

	std::unordered_map<uint64_t, NativeHandler>	m_handlers;
	SlotPools									m_pools;
};
