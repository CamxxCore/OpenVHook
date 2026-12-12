#pragma once

#include "ScriptEngine.h"
#include "ScriptThread.h"

// RAGE as Grand Theft Auto V ships it: plugin scripts run as a thread in the engine's own script thread collection,
// and natives are looked up in its registration table after translating the SDK's hash to the running build's.
class ScriptEngine_V final : public ScriptEngine {
public:

	static ScriptEngine_V &		Instance();

	bool						Initialize() override;
	void						AttachThread( ScriptThread * thread ) override;
	bool						IsPlaying() const override;
	int							GetGameVersion() const override { return m_version; }

	NativeHandler				GetNativeHandler( uint64_t oldHash ) override;
	uint64_t *					CallNative( NativeHandler handler, NativeContext * context ) override;

	uint64_t *					GetGlobal( int index ) override;
	uint8_t *					GetEntityAddress( int handle ) override { return m_pools.FindObject( handle ); }
	int							GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }

	Overlay &					GetOverlay() override;

	// For a ScriptThread while the engine runs it.
	void						RegisterScript( rage::five::scrThread * thread ) { m_scriptHandlerMgr->RegisterScript( thread ); }
	rage::five::scrThread *&	ActiveThread();

#if _DEBUG
	int							DumpNativeHandlers();
#endif

private:

	ScriptEngine_V();

	// The running build's hash for a native the SDK names by an older hash; 0 when the hash map has no such native.
	uint64_t					TranslateHash( uint64_t oldHash ) const;

	const int										m_version;
	const int										m_hashMapDepth;

	rage::five::atArray<ScriptThread *> *			m_threads = nullptr;
	uint32_t *										m_threadId = nullptr;
	uint32_t *										m_threadCount = nullptr;
	uint32_t										m_activeThreadTlsOffset = 0;
	rage::five::scriptHandlerMgr *					m_scriptHandlerMgr = nullptr;

	rage::five::scrCommandHash<rage::five::NativeHandlerFunction> *	m_registrations = nullptr;
	rage::five::NativeHandlerFunction				m_setVectorResults = nullptr;
	std::unordered_map<uint64_t, NativeHandler>		m_handlers;

	rage::five::GameState *							m_gameState = nullptr;
	__int64 **										m_globals = nullptr;
	EntityPools										m_pools;
};
