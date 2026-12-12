#pragma once

#include "ScriptEngine.h"
#include "LegacyNatives_VI.h"
#include "RageTypes.h"

#include <atomic>
#include <deque>

// RAGE as Grand Theft Auto VI ships it: plugin scripts tick from a hook on scrThread::UpdateAll, and every native
// handler is found in the code by the hash it carries, so the SDK's hash is the engine's own. A hash that is none of
// the engine's is taken for a Grand Theft Auto V native and called through LegacyNatives_VI.
class ScriptEngine_VI final : public ScriptEngine {
public:

	static ScriptEngine_VI &	Instance();

	bool						IsPlaying() const override { return true; }
	int							GetGameVersion() const override { return -1; }
	uint64_t *					GetGlobal( int ) override { return nullptr; }
	int							GetEntities( EntityKind kind, int * handles, int maxHandles ) override { return m_pools.CollectHandles( kind, handles, maxHandles ); }
	Overlay &					GetOverlay() override;

protected:

	bool						Locate() override;
	bool						InstallThread( ScriptThread * thread ) override;

	// Every native of the engine is collected while locating, so only a Grand Theft Auto V hash is left to find.
	NativeHandler				FindNative( uint64_t hash ) override;
	uint64_t *					InvokeNative( NativeHandler handler, NativeContext & context ) override;
	uint8_t *					FindEntity( int handle ) override { return m_pools.FindObject( handle ); }

private:

	// What FindNative hands out for a Grand Theft Auto V hash; a handler outside the title's code is one of these.
	struct LegacyCall {
		const LegacyNative *				native;
		rage::six::NativeHandlerFunction	handler;
	};

	ScriptEngine_VI() = default;

	size_t						CollectNativeHandlers();
	rage::six::scrThread *		FindLiveThread() const;

	typedef int64_t( *CallScriptFunction )( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount );

	static int64_t				OnCallScriptFunction( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, const void * args, void * results, uint32_t resultCount );

	// Reports the first call the engine makes into each script program, and keeps the program the test calls into.
	void						ObserveScriptCall( void * vmThread, const rage::six::ScriptFunctionRef * function, uint32_t argCount, uint32_t resultCount );

	typedef uint32_t *( *EnterScriptHeap )( uint32_t * scope, uint32_t heap );
	typedef int64_t( *LeaveScriptHeap )( uint32_t * scope );
	typedef int64_t( *PinScriptObject )( uint32_t * holder, void * object );
	typedef int64_t( *UnpinScriptObject )( uint32_t * holder );
	typedef char( *GetOwningScript )( uint32_t * script );

	// OPENVHOOK_VI_PED_TEST turns this on: F9 creates a ped and F10 a vehicle beside the player through a script
	// function, which is how a native that returns a task can be called. The plugin tick asks; a script VM thread answers.
	struct CreationTest {
		enum Stage { Idle, Requested, Waiting };
		static constexpr uint32_t ArgCount = 13;

		bool					enabled = false;
		bool					pedKeyDown = false;
		bool					vehicleKeyDown = false;
		std::atomic<int>		stage{ Idle };
		std::atomic_flag		busy = ATOMIC_FLAG_INIT;
		bool					vehicle = false;
		uint64_t				args[ArgCount] = {};
		uint64_t				deadline = 0;
		bool					waitLogged = false;
		uint64_t				task = 0;
		uint32_t				pin[4] = {};
	};

	// Where the vehicle wrapper lies, as an offset from the code of the program it was placed for.
	struct VehicleWrapper {
		void *					program = nullptr;
		uintptr_t				code = 0;
		uint32_t				offset = 0;
	};

	bool						CallEngineNative( uint64_t hash, uint64_t * slots, uint32_t argCount );
	void						RequestCreation( bool vehicle );
	void						RunCreationTest( void * vmThread );
	void						StartCreation( void * vmThread );
	bool						CallCreationFunction( void * vmThread, const rage::six::ScriptFunctionRef & function );
	void						PollCreation();
	void						EndCreation();
	bool						PlaceVehicleWrapper( void * program, uint32_t * offset );

	// Reports what the engine has at the active thread slot when plugins tick; a task-returning native calls into it.
	void						LogTickContext( const rage::six::ActiveThreadHolder * installed, const rage::six::scrThread * liveThread ) const;
	static void					Update( void * threads );

	uint32_t									m_activeThreadTlsOffset = 0;
	uint32_t *									m_threadTableSize = nullptr;
	rage::six::ThreadTableEntry **				m_threadTable = nullptr;

	void( *m_updateAll )( void * threads ) = nullptr;
	// The entry is the engine's function; the call goes to it past the hook.
	void *										m_callScriptFunctionEntry = nullptr;
	CallScriptFunction							m_callScriptFunction = nullptr;
	static constexpr int						MaxLoggedPrograms = 24;
	std::atomic<uint32_t>						m_loggedPrograms[MaxLoggedPrograms] = {};
	std::atomic<int>							m_loggedProgramCount{ 0 };
	bool										m_tickContextLogged = false;
	EnterScriptHeap								m_enterScriptHeap = nullptr;
	LeaveScriptHeap								m_leaveScriptHeap = nullptr;
	PinScriptObject								m_pinScriptObject = nullptr;
	UnpinScriptObject							m_unpinScriptObject = nullptr;
	GetOwningScript								m_getOwningScript = nullptr;
	std::atomic<void *>							m_nativeProgram{ nullptr };
	CreationTest								m_creationTest;
	VehicleWrapper								m_vehicleWrapper;
	ScriptThread *								m_pluginThread = nullptr;

	SlotPools									m_pools;

	uintptr_t									m_codeBegin = 0;
	uintptr_t									m_codeEnd = 0;
	LegacyNatives_VI							m_legacyNatives;
	std::deque<LegacyCall>						m_legacyCalls;
};
