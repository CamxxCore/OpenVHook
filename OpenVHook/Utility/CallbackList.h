#pragma once

#include <windows.h>
#include <atomic>
#include <mutex>
#include <set>
#include <vector>

namespace Utility {

	// Callbacks that plugins register from their own threads. Dispatch calls them outside the lock, so a plugin
	// unregistering under the loader lock never waits on plugin code; ReleaseModule drains the calls in flight.
	template <typename Callback>
	class CallbackList {
	public:

		bool Add( Callback callback ) {

			std::lock_guard<std::mutex> lock( m_lock );
			return m_callbacks.insert( callback ).second;
		}

		bool Remove( Callback callback ) {

			std::lock_guard<std::mutex> lock( m_lock );
			return m_callbacks.erase( callback ) != 0;
		}

		// Calls invoke( callback ) for every callback that is still registered when its turn comes.
		template <typename Invoke>
		void Dispatch( Invoke && invoke ) {

			std::vector<Callback> callbacks;
			{
				std::lock_guard<std::mutex> lock( m_lock );
				callbacks.assign( m_callbacks.begin(), m_callbacks.end() );
				m_dispatching++;
			}

			for ( Callback callback : callbacks ) {
				if ( Contains( callback ) ) {
					invoke( callback );
				}
			}
			m_dispatching--;
		}

		// Drops the callbacks that live in the module and returns once none of them is running; call before unloading it.
		void ReleaseModule( HMODULE module ) {

			{
				std::lock_guard<std::mutex> lock( m_lock );
				std::erase_if( m_callbacks, [module]( Callback callback ) {
					HMODULE owner = NULL;
					GetModuleHandleExA( GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCSTR>( callback ), &owner );
					return owner == module;
				} );
			}

			while ( m_dispatching != 0 ) {
				Sleep( 1 );
			}
		}

	private:

		bool Contains( Callback callback ) {

			std::lock_guard<std::mutex> lock( m_lock );
			return m_callbacks.count( callback ) != 0;
		}

		std::mutex			m_lock;
		std::set<Callback>	m_callbacks;
		std::atomic<int>	m_dispatching = 0;
	};
}
