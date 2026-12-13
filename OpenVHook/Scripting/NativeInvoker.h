#pragma once

#include "RageTypes.h"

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

	inline void ClearResult() {
		memset(m_TempStack, 0, sizeof(m_TempStack));
	}
};

// GTA V resolves SDK hashes through the running game's registration table.
class NativeInvoker {
public:

	static int RevisionForBuild( int build );
	static uint64_t TranslateHash( uint64_t hash, int revision );

	bool Initialize( const rage::five::scrCommandHash & table, int revision, rage::five::NativeHandlerFunction setVectorResults = nullptr );
	rage::five::NativeHandlerFunction Find( uint64_t hash ) const;
	uint64_t * Invoke( rage::five::NativeHandlerFunction handler, NativeContext & context ) const;

private:

	enum class Layout { Unknown, Plain, Encoded };
	static Layout DetectLayout( const rage::five::scrCommandHash & table );

	const rage::five::scrCommandHash *	m_table = nullptr;
	rage::five::NativeHandlerFunction	m_setVectorResults = nullptr;
	Layout								m_layout = Layout::Unknown;
	int									m_revision = 0;
};
