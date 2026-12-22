#include "ScriptFunctions.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"

#include <cstring>
#include <type_traits>

using namespace Utility;
using namespace rage::six;

namespace {

	bool ReadScript( char( *getOwningScript )( uint32_t * ), uint32_t * script ) {

		__try {
			getOwningScript( script );
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}

	bool Unpin( int64_t( *unpin )( uint32_t * ), uint32_t * holder ) {

		__try {
			unpin( holder );
			return true;
		} __except ( EXCEPTION_EXECUTE_HANDLER ) {
			return false;
		}
	}
}

bool ScriptFunctions::Bind() {

	m_callScriptFunction		= FindOptionalPattern<std::remove_pointer_t<CallScriptFunction>>( "invokeScriptFunction", "56 53 48 83 EC 38 48 89 CE 8B 4C 24 78 48 8B 44 24 70 8A 5E 10 C6 46 10 01" );

	// A task is kept alive by a pin and its objects are created on the script heap the caller enters.
	// The check that the thread's storage is set up, which follows the storage slot's load, is left out of these: a host that
	// runs the title on its own thread storage rewrites it.
	m_enterScriptHeap			= FindOptionalPattern<uint32_t *( uint32_t *, uint32_t )>( "enterScriptHeap", "41 57 41 56 41 55 41 54 56 57 55 53 48 83 EC 38 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 01 4C 8D B8" );
	m_leaveScriptHeap			= FindOptionalPattern<int64_t( uint32_t * )>( "leaveScriptHeap", "41 57 41 56 41 54 56 57 53 48 83 EC 28 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 8B 39 48 89 CE 48 8B 04 C2 ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 89 B8 ? ? 00 00 83 FF 04" );
	m_pinScriptObject			= FindOptionalPattern<int64_t( uint32_t *, void * )>( "pinScriptObject", "41 57 41 56 41 54 56 57 53 48 83 EC 38 48 89 D7 8B 05 ? ? ? ? ? ? ? ? ? ? ? ? ? 48 89 CE 48 8B 04 C2 ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? ? 48 8B 00 48 8B 98 ? ? 00 00 48 85 DB 0F 94 C0 48 85 FF" );
	m_unpinScriptObject			= FindOptionalPattern<int64_t( uint32_t * )>( "unpinScriptObject", "41 57 41 56 41 54 56 57 53 48 83 EC 28 83 39 00 48 89 CE 0F 84 ? ? ? ? 48 8D 4C 24 20 BA 02 00 00 00 E8 ? ? ? ? 8B 05" );
	m_getOwningScript			= FindOptionalPattern<char( uint32_t * )>( "getOwningScript", "56 57 53 48 83 EC 30 48 8D 7C 24 2C 48 89 CE 48 89 F9 E8 ? ? ? ? 8B 0F 31 DB 85 C9 74 ? E8 ? ? ? ? 48 85 C0 74 ? 8A 80 44 03 00 00 3C 07 74 ? 8B 7C 24 2C 89 F9 E8 ? ? ? ? 48 8B 08 48 8B 51 58" );

	m_bound = m_callScriptFunction && m_enterScriptHeap && m_leaveScriptHeap && m_pinScriptObject && m_unpinScriptObject && m_getOwningScript;
	if ( !m_bound ) {
		LOG_WARNING( "Script functions not found:%s%s%s%s%s%s", m_callScriptFunction ? "" : " invokeScriptFunction", m_enterScriptHeap ? "" : " enterScriptHeap",
			m_leaveScriptHeap ? "" : " leaveScriptHeap", m_pinScriptObject ? "" : " pinScriptObject", m_unpinScriptObject ? "" : " unpinScriptObject",
			m_getOwningScript ? "" : " getOwningScript" );
	}
	return m_bound;
}

bool ScriptFunctions::ReadOwningScript( uint32_t * script ) const {

	return m_getOwningScript != nullptr && ReadScript( m_getOwningScript, script );
}

void ScriptFunctions::Release( ScriptHostTask & host ) {

	if ( !host.pin[0] ) return;
	if ( !Unpin( m_unpinScriptObject, host.pin ) ) LOG_ERROR( "Releasing a script host's task pin faulted" );
	memset( host.pin, 0, sizeof( host.pin ) );
}

void ScriptFunctions::Call( ActiveThreadHolder * vm, const ScriptFunctionRef & function, const uint64_t * args, uint32_t count, uint32_t heap, uint64_t & result, ScriptHostTask & host ) {

	bool entered = false;
	alignas( 16 ) uint32_t heapScope[16] = {};

	// A fault unwinds to the native call's own handler, which logs it and releases the native lock the script held.
	__try {
		m_enterScriptHeap( heapScope, heap );
		entered = true;

		// Use the same adapter as script startup. It owns the VM's running state.
		m_callScriptFunction( vm, &function, count, args, &result, 1 );
		if ( result > 0x10000 ) {
			m_pinScriptObject( host.pin, reinterpret_cast<void *>( result ) );
		}
	} __finally {
		const bool faulted = AbnormalTermination();
		__try {
			if ( entered ) {
				m_leaveScriptHeap( heapScope );
			}
		} __finally {
			if ( faulted || AbnormalTermination() ) {
				Release( host );
			}
		}
	}
}
