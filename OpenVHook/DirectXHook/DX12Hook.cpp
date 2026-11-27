#include "DX12Hook.h"

#include <wrl/client.h>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "dxgi.lib")

using namespace Utility;

DX12Hook g_D3D12Hook;

namespace {

	enum : int {
		VT_SWAPCHAIN_PRESENT = 8,
		VT_SWAPCHAIN1_PRESENT1 = 22,
		VT_QUEUE_EXECUTECOMMANDLISTS = 10,
	};

	typedef HRESULT( STDMETHODCALLTYPE * Fn_Present )( IDXGISwapChain *, UINT, UINT );
	typedef HRESULT( STDMETHODCALLTYPE * Fn_Present1 )( IDXGISwapChain1 *, UINT, UINT, const DXGI_PRESENT_PARAMETERS * );
	typedef void( STDMETHODCALLTYPE * Fn_ExecuteCommandLists )( ID3D12CommandQueue *, UINT, ID3D12CommandList * const * );

	Fn_Present				g_origPresent = nullptr;
	Fn_Present1				g_origPresent1 = nullptr;
	Fn_ExecuteCommandLists	g_origExecuteCommandLists = nullptr;

	HRESULT STDMETHODCALLTYPE HookPresent( IDXGISwapChain * swapChain, UINT syncInterval, UINT flags ) {

		g_D3D12Hook.OnPresent( swapChain );
		return g_origPresent( swapChain, syncInterval, flags );
	}

	HRESULT STDMETHODCALLTYPE HookPresent1( IDXGISwapChain1 * swapChain, UINT syncInterval, UINT flags, const DXGI_PRESENT_PARAMETERS * params ) {

		g_D3D12Hook.OnPresent( swapChain );
		return g_origPresent1( swapChain, syncInterval, flags, params );
	}

	void STDMETHODCALLTYPE HookExecuteCommandLists( ID3D12CommandQueue * queue, UINT count, ID3D12CommandList * const * lists ) {

		g_D3D12Hook.OnExecuteCommandLists( queue );
		g_origExecuteCommandLists( queue, count, lists );
	}

	void * VtableEntry( IUnknown * object, int index ) {

		return ( *reinterpret_cast<void ***>( object ) )[index];
	}

	// The probe objects only exist to read the DXGI and D3D12 entry points shared by every swap chain and queue.
	bool ReadEntryPoints() {

		using Microsoft::WRL::ComPtr;

		WNDCLASSEXA windowClass = { sizeof( windowClass ) };
		windowClass.lpfnWndProc = DefWindowProcA;
		windowClass.hInstance = GetModuleHandleA( NULL );
		windowClass.lpszClassName = "OpenVHookDX12Probe";
		RegisterClassExA( &windowClass );

		HWND window = CreateWindowExA( 0, windowClass.lpszClassName, "", WS_OVERLAPPED, 0, 0, 64, 64, NULL, NULL, windowClass.hInstance, NULL );
		if ( window == NULL ) {
			LOG_ERROR( "DX12Hook: probe window creation failed (%u)", GetLastError() );
			UnregisterClassA( windowClass.lpszClassName, windowClass.hInstance );
			return false;
		}

		bool found = false;
		{
			ComPtr<ID3D12Device> device;
			ComPtr<ID3D12CommandQueue> queue;
			ComPtr<IDXGIFactory4> factory;
			ComPtr<IDXGISwapChain1> swapChain;

			D3D12_COMMAND_QUEUE_DESC queueDesc = {};
			queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

			DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
			swapChainDesc.Width = 64;
			swapChainDesc.Height = 64;
			swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
			swapChainDesc.SampleDesc.Count = 1;
			swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
			swapChainDesc.BufferCount = 2;
			swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

			HRESULT hr = D3D12CreateDevice( nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS( &device ) );
			if ( SUCCEEDED( hr ) ) hr = device->CreateCommandQueue( &queueDesc, IID_PPV_ARGS( &queue ) );
			if ( SUCCEEDED( hr ) ) hr = CreateDXGIFactory1( IID_PPV_ARGS( &factory ) );
			if ( SUCCEEDED( hr ) ) hr = factory->CreateSwapChainForHwnd( queue.Get(), window, &swapChainDesc, nullptr, nullptr, &swapChain );

			if ( SUCCEEDED( hr ) ) {

				g_origPresent = reinterpret_cast<Fn_Present>( VtableEntry( swapChain.Get(), VT_SWAPCHAIN_PRESENT ) );
				g_origPresent1 = reinterpret_cast<Fn_Present1>( VtableEntry( swapChain.Get(), VT_SWAPCHAIN1_PRESENT1 ) );
				g_origExecuteCommandLists = reinterpret_cast<Fn_ExecuteCommandLists>( VtableEntry( queue.Get(), VT_QUEUE_EXECUTECOMMANDLISTS ) );
				found = true;
			} else {
				LOG_ERROR( "DX12Hook: probe device/swap chain creation failed (0x%08X)", static_cast<unsigned>( hr ) );
			}
		}

		DestroyWindow( window );
		UnregisterClassA( windowClass.lpszClassName, windowClass.hInstance );
		return found;
	}
}

bool DX12Hook::InitializeHooks() {

	if ( m_hooked ) {
		return true;
	}

	if ( !ReadEntryPoints() ) {
		return false;
	}

	DetourTransactionBegin();
	DetourUpdateThread( GetCurrentThread() );
	DetourAttach( reinterpret_cast<PVOID *>( &g_origPresent ), HookPresent );
	DetourAttach( reinterpret_cast<PVOID *>( &g_origPresent1 ), HookPresent1 );
	DetourAttach( reinterpret_cast<PVOID *>( &g_origExecuteCommandLists ), HookExecuteCommandLists );

	const LONG result = DetourTransactionCommit();
	if ( result != NO_ERROR ) {
		LOG_ERROR( "DX12Hook: attaching hooks failed (%ld)", result );
		return false;
	}

	m_hooked = true;
	LOG_PRINT( "DX12Hook: hooked Present, Present1 and ExecuteCommandLists" );
	return true;
}

void DX12Hook::RemoveHooks() {

	if ( !m_hooked ) {
		return;
	}

	DetourTransactionBegin();
	DetourUpdateThread( GetCurrentThread() );
	DetourDetach( reinterpret_cast<PVOID *>( &g_origPresent ), HookPresent );
	DetourDetach( reinterpret_cast<PVOID *>( &g_origPresent1 ), HookPresent1 );
	DetourDetach( reinterpret_cast<PVOID *>( &g_origExecuteCommandLists ), HookExecuteCommandLists );

	const LONG result = DetourTransactionCommit();
	if ( result != NO_ERROR ) {
		LOG_ERROR( "DX12Hook: detaching hooks failed (%ld)", result );
		return;
	}

	m_hooked = false;
	m_pSwapChain = nullptr;
	m_pCommandQueue = nullptr;
	LOG_DEBUG( "DX12Hook: hooks removed" );
}

void DX12Hook::OnPresent( IDXGISwapChain * swapChain ) {

	if ( m_pSwapChain != swapChain ) {
		m_pSwapChain = swapChain;
		LOG_PRINT( "DX12Hook: presenting swap chain 0x%p", swapChain );
	}

	for ( auto & callback : m_presentCallbacks ) {
		callback( swapChain );
	}
}

void DX12Hook::OnExecuteCommandLists( ID3D12CommandQueue * queue ) {

	if ( m_pCommandQueue != nullptr ) {
		return;
	}

	if ( queue->GetDesc().Type == D3D12_COMMAND_LIST_TYPE_DIRECT ) {
		m_pCommandQueue = queue;
		LOG_PRINT( "DX12Hook: captured direct command queue 0x%p", queue );
	}
}

int DX12Hook::CreateTexture( const char * texFileName ) {

	if ( !m_textureWarningLogged ) {
		m_textureWarningLogged = true;
		LOG_WARNING( "DX12Hook: texture drawing is not implemented yet (requested \"%s\")", texFileName );
	}

	return -1;
}

void DX12Hook::DrawTexture( int, int, int, int, float, float, float, float, float, float, float, float, float, float, float, float ) {
}
