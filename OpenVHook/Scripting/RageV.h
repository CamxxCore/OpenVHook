#ifndef __RAGE_V_H__
#define __RAGE_V_H__

#include "ScriptEngine.h"
#include "ScriptThread.h"
#include "pgCollection.h"

enum eGameState {
	GameStatePlaying,
	GameStateIntro,
	GameStateLicenseShit = 3,
	GameStateMainMenu = 5,
	GameStateLoadingSP_MP = 6
};

class scriptHandlerMgr {
public:

	virtual ~scriptHandlerMgr();
	virtual void _Function1() = 0;
	virtual void _Function2() = 0;
	virtual void _Function3() = 0;
	virtual void _Function4() = 0;
	virtual void _Function5() = 0;
	virtual void _Function6() = 0;
	virtual void _Function7() = 0;
	virtual void _Function8() = 0;
	virtual void _Function9() = 0;
	virtual void AttachScript( scrThread * thread ) = 0;
};

#pragma pack(push)
#pragma pack(4)		// _unknown 4 bytes
// https://www.unknowncheats.me/forum/grand-theft-auto-v/144028-reversal-thread-81.html#post1931323
struct NativeRegistration {
	uint64_t nextRegBase;
	uint64_t nextRegKey;
	ScriptEngine::NativeHandler handlers[7];
	uint32_t numEntries1;
	uint32_t numEntries2;
	uint32_t _unknown;
	uint64_t hashes[7];

	/*
		// decryption
		key = this ^ nextRegKey  // only lower 32 bits
		nextReg = nextRegBase ^ key<<32 ^ key

		// encryption
		key = this ^ nextRegKey  // only lower 32 bits
		nextRegBase = nextReg ^ key<<32 ^ key
		
		only lower 32 bits of this^nextRegKey are used, higher 32 bits are ignored.
		thus, higher 32 bit of nexRegBase must contain the info of (masked) higher address of next registration.
		the first two members of struct are named as Base/Key respectively in that sense.
	*/
	inline NativeRegistration* getNextRegistration() {
		uint32_t key = static_cast<uint32_t>(reinterpret_cast<uint64_t>(this) ^ nextRegKey);
		return reinterpret_cast<NativeRegistration*>(nextRegBase ^ (static_cast<uint64_t>(key) << 32) ^ key);
	}

	inline void setNextRegistration(NativeRegistration* nextReg, uint64_t nextKey) {
		nextRegKey = nextKey;
		uint32_t key = static_cast<uint32_t>(reinterpret_cast<uint64_t>(this) ^ nextRegKey);
		nextRegBase = reinterpret_cast<uint64_t>(nextReg) ^ (static_cast<uint64_t>(key) << 32) ^ key;
	}

	inline uint32_t getNumEntries() {
		return static_cast<uint32_t>(reinterpret_cast<uint64_t>(&numEntries1)) ^ numEntries1 ^ numEntries2;
	}

	inline uint64_t getHash(uint32_t index) {
		uint32_t key = static_cast<uint32_t>(reinterpret_cast<uint64_t>(&hashes[2 * index]) ^ hashes[2 * index + 1]);
		return hashes[2 * index] ^ (static_cast<uint64_t>(key) << 32) ^ key;
	}
};
#pragma pack(pop)

// RAGE as Grand Theft Auto V ships it: plugin scripts run as a thread in the engine's own script thread collection,
// and natives are looked up in its registration table after translating the SDK's hash to the running build's.
class RageV final : public ScriptEngine {
public:

	static RageV &	Instance();

	bool				Initialize() override;
	void				AttachThread( ScriptThread * thread ) override;
	bool				IsPlaying() const override;
	int					GetGameVersion() const override { return m_version; }

	NativeHandler		GetNativeHandler( uint64_t oldHash ) override;
	uint64_t *			CallNative( NativeHandler handler, NativeContext * context ) override;

	uint64_t *			GetGlobal( int index ) override;
	uint8_t *			GetEntityAddress( int handle ) override { return m_pools.FindObject( handle ); }
	int					GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }

	Overlay &			GetOverlay() override;

	// For a ScriptThread while the title runs it.
	void				AttachScript( scrThread * thread ) { m_scriptHandlerMgr->AttachScript( thread ); }
	scrThread *&		ActiveThread();

#if _DEBUG
	int					DumpNativeHandlers();
#endif

private:

	RageV();

	// The running build's hash for a native the SDK names by an older hash; 0 when the hash map has no such native.
	uint64_t			TranslateHash( uint64_t oldHash ) const;

	const int							m_version;
	const int							m_hashMapDepth;

	pgPtrCollection<ScriptThread> *		m_threads = nullptr;
	uint32_t *							m_threadId = nullptr;
	uint32_t *							m_threadCount = nullptr;
	uint32_t							m_activeThreadTlsOffset = 0;
	scriptHandlerMgr *					m_scriptHandlerMgr = nullptr;

	NativeRegistration **				m_registrations = nullptr;
	void( *m_setVectorResults )( scrNativeCallContext * ) = nullptr;
	std::unordered_map<uint64_t, NativeHandler>	m_handlers;

	eGameState *						m_gameState = nullptr;
	__int64 **							m_globals = nullptr;
	EntityPools							m_pools;
};

#endif // __RAGE_V_H__
