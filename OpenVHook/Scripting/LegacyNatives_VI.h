#pragma once

#include "..\OpenVHook.h"

#include "LegacyNativeMap.h"
#include "NativeInvoker.h"

// Lets a script built against the Grand Theft Auto V SDK call Grand Theft Auto VI natives. The script keeps 32-bit
// entity handles and hashes, so each handle stands for a two-slot entity reference the engine returned, and each
// narrowed hash for the 64-bit hash it came from.
class LegacyNatives_VI {
public:

	// Null for a hash that is no Grand Theft Auto V native or has no Grand Theft Auto VI counterpart. Any revision
	// of a native's hash finds it.
	static const LegacyNative *	Find( uint64_t hash );

	// The handler of g_legacyPlayerPedNative, which LegacyStep::PlayerPed calls.
	void						SetPlayerPedNative( rage::six::NativeHandlerFunction handler ) { m_playerPedNative = handler; }

	// Calls the handler of native.hashVI on the arguments the script pushed and leaves the results in the context
	// laid out as the Grand Theft Auto V native returns them.
	uint64_t *					Invoke( const LegacyNative & native, rage::six::NativeHandlerFunction handler, NativeContext & context );

private:

	struct EntityReference {
		uint64_t lo;
		uint64_t hi;
	};

	// 0 for the null reference; a reference keeps its handle for the life of the process.
	int							GetHandle( const EntityReference & reference );

	// The null reference for a handle this class did not give out.
	EntityReference				GetReference( int handle ) const;

	// The null reference when the engine has no ped for the index.
	EntityReference				GetPlayerPed( uint64_t player ) const;

	uint32_t					NarrowHash( uint64_t hash );
	uint64_t					WidenHash( uint32_t hash ) const;

	rage::six::NativeHandlerFunction				m_playerPedNative = nullptr;
	std::vector<EntityReference>					m_references;
	std::map<std::pair<uint64_t, uint64_t>, int>	m_handles;
	std::unordered_map<uint32_t, uint64_t>			m_wideHashes;
};
