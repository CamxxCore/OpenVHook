#pragma once

#include "NativeTables.h"
#include "RageTypes.h"

#include <atomic>
#include <map>
#include <unordered_map>

// The arguments a plugin pushes for one native call, in the layout Grand Theft Auto V's handlers take directly.
// Every other engine version reads the argument stack out of it.
class NativeContext : public rage::five::scrThread::Info {
private:

	// Configuration
	enum {
		MaxNativeParams = 32,
		MaxNativeResults = 4,
		ArgSize = 8,
	};

	// Anything temporary that we need; Grand Theft Auto VI handlers write their results after the arguments
	uint8_t m_TempStack[( MaxNativeParams + MaxNativeResults ) * ArgSize];

public:

	inline NativeContext() {

		Params = &m_TempStack;
		ResultPtr = &m_TempStack;		// It's okay to point both args and return at
		// the same pointer. The game should handle this.
		ParamCount = 0;
		BufferCount = 0;
		memset(m_TempStack, 0, sizeof(m_TempStack));
	}

	template <typename T>
	inline void Push(T value) {
		static_assert(sizeof(T) <= ArgSize, "Argument has an invalid size");

		*reinterpret_cast<uintptr_t*>(m_TempStack + ArgSize * ParamCount) = 0;

		*reinterpret_cast<T*>(m_TempStack + ArgSize * ParamCount) = value;

		ParamCount++;
	}

	template <typename T>
	inline T GetResult() {

		return *reinterpret_cast<T*>(m_TempStack);
	}

	inline void Reset() {

		ParamCount = 0;
		BufferCount = 0;
	}

	inline void ClearResult() {
		memset(m_TempStack, 0, sizeof(m_TempStack));
	}
};

// Calls the title's natives by the hash a plugin names them with. The engine version binds it to what it found in the
// title; until then no native is found.
class NativeInvoker {
public:

	// A Grand Theft Auto V native whose state Grand Theft Auto VI spreads over the entries of one native, so the call
	// is composed of several calls to it.
	enum class Composite : uint8_t {
		None,
		GetPedArmour,		// GET_PED_ARMOUR: the sum of the ped's armour slots
		SetPedArmour,		// SET_PED_ARMOUR: the amount spread over the armour slots, each up to its maximum
		AddArmourToPed,		// ADD_ARMOUR_TO_PED: SET_PED_ARMOUR to the current sum plus the amount
	};

	// A native of the running title; mapping is set for a Grand Theft Auto V native called on Grand Theft Auto VI.
	struct Native {
		void *					handler = nullptr;
		const NativeMapping *	mapping = nullptr;
		Composite				composite = Composite::None;
	};

	typedef std::unordered_map<uint64_t, rage::six::NativeHandlerFunction> HandlerMap;

	static int				RevisionForBuild( int build );
	static uint64_t			TranslateHash( uint64_t hash, int revision );

	// Null for a hash that is no Grand Theft Auto V native or has no Grand Theft Auto VI counterpart. Any revision
	// of a native's hash finds it.
	static const NativeMapping *	FindMapping( uint64_t hash );

	// Composite::None for a hash that names no composed native in any revision.
	static Composite		FindComposite( uint64_t hash );

	// Grand Theft Auto V: natives are looked up in the title's registration table, by the hash the build's revision
	// gives them. False for a table in neither known layout.
	bool					Bind( const rage::five::scrCommandHash & table, int revision, rage::five::NativeHandlerFunction setVectorResults = nullptr );

	// Grand Theft Auto VI: the handlers found in the title's code, each under the hash it carries.
	void					Bind( HandlerMap handlers );

	// Null for a native the running title lacks, and for every native until Bind. The title is asked once per hash.
	const Native *			Find( uint64_t hash );

	// The title's own handler for a hash, asked every time: the registration table's on Grand Theft Auto V, the one
	// bound under that hash on Grand Theft Auto VI.
	void *					FindHandler( uint64_t hash ) const;

	size_t					GetHandlerCount() const { return m_handlers.size(); }

	uint64_t *				Invoke( const Native & native, NativeContext & context );

	// A script built against the Grand Theft Auto V SDK keeps 32-bit entity handles and hashes, so on Grand Theft
	// Auto VI each handle stands for a two-slot entity reference the engine returned, and each narrowed hash for the
	// 64-bit hash it came from.
	struct EntityReference {
		uint64_t lo;
		uint64_t hi;
	};

	// 0 for the null reference; a reference keeps its handle for the life of the process.
	int						GetHandle( const EntityReference & reference );

	// The null reference for a handle that was never given out.
	EntityReference			GetReference( int handle ) const;

	uint64_t				WidenHash( uint32_t hash ) const;

private:

	enum class Layout { Unknown, Plain, Encoded };
	static Layout			DetectLayout( const rage::five::scrCommandHash & table );

	Native					Resolve( uint64_t hash ) const;

	// Calls the handler on the arguments the script pushed and leaves the results in the context laid out as the
	// Grand Theft Auto V native returns them.
	uint64_t *				InvokeMapped( const NativeMapping & mapping, rage::six::NativeHandlerFunction handler, NativeContext & context );

	uint64_t *				InvokeComposite( Composite composite, NativeContext & context );

	// The null reference when the engine has no ped for the index.
	EntityReference			GetPlayerPed( uint64_t player ) const;

	uint32_t				NarrowHash( uint64_t hash );

	std::atomic<bool>								m_bound{ false };
	std::unordered_map<uint64_t, Native>			m_natives;

	const rage::five::scrCommandHash *				m_table = nullptr;
	rage::five::NativeHandlerFunction				m_setVectorResults = nullptr;
	Layout											m_layout = Layout::Unknown;
	int												m_revision = 0;

	HandlerMap										m_handlers;
	std::vector<EntityReference>					m_references;
	std::map<std::pair<uint64_t, uint64_t>, int>	m_handles;
	std::unordered_map<uint32_t, uint64_t>			m_wideHashes;
};
