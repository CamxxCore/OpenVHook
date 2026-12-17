#pragma once

#include "NativeTables.h"
#include "RageTypes.h"
#include "..\Utility\FaultCutoff.h"

#include <atomic>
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

// Supplies natives the running title has no handler for. The invoker asks it once per such hash and caches the answer.
class NativeExtension {
public:

	// Null when the extension has no native for the hash. handler is the title's handler the native calls, which a fault
	// report names.
	virtual const void *	Resolve( uint64_t hash, void *& handler ) = 0;

	virtual uint64_t *		Invoke( const void * native, NativeContext & context ) = 0;

protected:

	~NativeExtension() = default;
};

// Calls the title's natives by the hash a plugin names them with. The engine version binds it to what it found in the
// title; until then no native is found.
class NativeInvoker {
public:

	// A native of the running title, or one the extension supplies when extended is set; handler is then the title's
	// handler it calls, if any.
	struct Native {
		void *					handler = nullptr;
		const void *			extended = nullptr;
		FaultCutoff				cutoff;
	};

	typedef std::unordered_map<uint64_t, rage::six::NativeHandlerFunction> HandlerMap;

	static int				RevisionForBuild( int build );
	static uint64_t			TranslateHash( uint64_t hash, int revision );

	// The revision table row naming the native in any revision; null when no row holds the hash.
	static const uint64_t *	FindRevisionRow( uint64_t hash );

	// Grand Theft Auto V: natives are looked up in the title's registration table, by the hash the build's revision
	// gives them. False for a table in neither known layout.
	bool					Bind( const rage::five::scrCommandHash & table, int revision, rage::five::NativeHandlerFunction setVectorResults = nullptr );

	// Grand Theft Auto VI: the handlers found in the title's code, each under the hash it carries, and the extension asked
	// for every hash the title lacks.
	void					Bind( HandlerMap handlers, NativeExtension * extension = nullptr );

	// Null for a native neither the running title nor the extension has, and for every native until Bind. Each hash
	// is resolved once.
	Native *				Find( uint64_t hash );

	// The title's own handler for a hash, asked every time: the registration table's on Grand Theft Auto V, the one
	// bound under that hash on Grand Theft Auto VI.
	void *					FindHandler( uint64_t hash ) const;

	size_t					GetHandlerCount() const { return m_handlers.size(); }

	uint64_t *				Invoke( const Native & native, NativeContext & context );

private:

	enum class Layout { Unknown, Plain, Encoded };
	static Layout			DetectLayout( const rage::five::scrCommandHash & table );

	Native					Resolve( uint64_t hash ) const;

	std::atomic<bool>								m_bound{ false };
	std::unordered_map<uint64_t, Native>			m_natives;
	NativeExtension *								m_extension = nullptr;

	const rage::five::scrCommandHash *				m_table = nullptr;
	rage::five::NativeHandlerFunction				m_setVectorResults = nullptr;
	Layout											m_layout = Layout::Unknown;
	int												m_revision = 0;

	HandlerMap										m_handlers;
};
