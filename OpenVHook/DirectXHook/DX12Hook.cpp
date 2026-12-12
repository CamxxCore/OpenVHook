#include "DX12Hook.h"

#include "..\Utility\General.h"
#include "..\Utility\Hooking.h"

#include <d3dcompiler.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>

#pragma comment(lib, "d3d12.lib")
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "windowscodecs.lib")

using namespace Utility;

DX12Hook g_d3d12Hook;

namespace {

	enum : int {
		VT_SWAPCHAIN_PRESENT = 8,
		VT_SWAPCHAIN_RESIZEBUFFERS = 13,
		VT_SWAPCHAIN1_PRESENT1 = 22,
		VT_SWAPCHAIN3_RESIZEBUFFERS1 = 39,
		VT_QUEUE_EXECUTECOMMANDLISTS = 10,
	};

	const UINT MaxSprites = 256;
	const UINT MaxFrames = 16;

	struct Vertex
	{
		float x, y;
		float u, v;
		float r, g, b, a;
	};

	const UINT FrameVertexBytes = MaxSprites * 6 * sizeof( Vertex );

	const char VertexShaderSource[] =
		"cbuffer vertexBuffer : register(b0) { float4x4 ProjectionMatrix; };"
		"struct VS_INPUT { float2 pos : POSITION; float2 uv : TEXCOORD0; float4 col : COLOR0; };"
		"struct PS_INPUT { float4 pos : SV_POSITION; float4 col : COLOR0; float2 uv : TEXCOORD0; };"
		"PS_INPUT main(VS_INPUT input) {"
		"  PS_INPUT output;"
		"  output.pos = mul(ProjectionMatrix, float4(input.pos.xy, 0.f, 1.f));"
		"  output.col = input.col;"
		"  output.uv = input.uv;"
		"  return output;"
		"}";

	const char PixelShaderSource[] =
		"struct PS_INPUT { float4 pos : SV_POSITION; float4 col : COLOR0; float2 uv : TEXCOORD0; };"
		"SamplerState sampler0 : register(s0);"
		"Texture2D texture0 : register(t0);"
		"float4 main(PS_INPUT input) : SV_Target { return input.col * texture0.Sample(sampler0, input.uv); }";

	typedef HRESULT( STDMETHODCALLTYPE * PresentFunction )( IDXGISwapChain *, UINT, UINT );
	typedef HRESULT( STDMETHODCALLTYPE * Present1Function )( IDXGISwapChain1 *, UINT, UINT, const DXGI_PRESENT_PARAMETERS * );
	typedef HRESULT( STDMETHODCALLTYPE * ResizeBuffersFunction )( IDXGISwapChain *, UINT, UINT, UINT, DXGI_FORMAT, UINT );
	typedef HRESULT( STDMETHODCALLTYPE * ResizeBuffers1Function )( IDXGISwapChain3 *, UINT, UINT, UINT, DXGI_FORMAT, UINT, const UINT *, IUnknown * const * );
	typedef void( STDMETHODCALLTYPE * ExecuteCommandListsFunction )( ID3D12CommandQueue *, UINT, ID3D12CommandList * const * );

	PresentFunction				g_originalPresent = nullptr;
	Present1Function				g_originalPresent1 = nullptr;
	ResizeBuffersFunction		g_originalResizeBuffers = nullptr;
	ResizeBuffers1Function		g_originalResizeBuffers1 = nullptr;
	ExecuteCommandListsFunction	g_originalExecuteCommandLists = nullptr;

	// Test presents show no frame, so they neither draw the overlay nor run present callbacks.
	HRESULT STDMETHODCALLTYPE HookPresent( IDXGISwapChain * swapChain, UINT syncInterval, UINT flags ) {

		if ( !( flags & DXGI_PRESENT_TEST ) ) {
			g_d3d12Hook.OnPresent( swapChain );
		}
		return g_originalPresent( swapChain, syncInterval, flags );
	}

	HRESULT STDMETHODCALLTYPE HookPresent1( IDXGISwapChain1 * swapChain, UINT syncInterval, UINT flags, const DXGI_PRESENT_PARAMETERS * params ) {

		if ( !( flags & DXGI_PRESENT_TEST ) ) {
			g_d3d12Hook.OnPresent( swapChain );
		}
		return g_originalPresent1( swapChain, syncInterval, flags, params );
	}

	// The render lock spans the original call so no Present reacquires back buffers while they are being resized.
	HRESULT STDMETHODCALLTYPE HookResizeBuffers( IDXGISwapChain * swapChain, UINT count, UINT width, UINT height, DXGI_FORMAT format, UINT flags ) {

		std::lock_guard<std::mutex> lock( g_d3d12Hook.RenderLock() );
		g_d3d12Hook.OnResizeBuffers( swapChain );
		return g_originalResizeBuffers( swapChain, count, width, height, format, flags );
	}

	HRESULT STDMETHODCALLTYPE HookResizeBuffers1( IDXGISwapChain3 * swapChain, UINT count, UINT width, UINT height, DXGI_FORMAT format, UINT flags,
		const UINT * nodeMasks, IUnknown * const * queues ) {

		std::lock_guard<std::mutex> lock( g_d3d12Hook.RenderLock() );
		g_d3d12Hook.OnResizeBuffers( swapChain );

		const HRESULT hr = g_originalResizeBuffers1( swapChain, count, width, height, format, flags, nodeMasks, queues );
		if ( SUCCEEDED( hr ) && queues != nullptr ) {
			g_d3d12Hook.OnPresentQueueChanged( swapChain, queues[0] );
		}
		return hr;
	}

	void STDMETHODCALLTYPE HookExecuteCommandLists( ID3D12CommandQueue * queue, UINT count, ID3D12CommandList * const * lists ) {

		g_d3d12Hook.OnExecuteCommandLists( queue );
		g_originalExecuteCommandLists( queue, count, lists );
	}

	void * VtableEntry( IUnknown * object, int index ) {

		return ( *reinterpret_cast<void ***>( object ) )[index];
	}

	// The probe objects only exist to read the DXGI and D3D12 entry points shared by every swap chain and queue.
	bool ReadEntryPoints() {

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
			ComPtr<IDXGISwapChain3> swapChain3;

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
			if ( SUCCEEDED( hr ) ) hr = swapChain.As( &swapChain3 );

			if ( SUCCEEDED( hr ) ) {

				g_originalPresent = reinterpret_cast<PresentFunction>( VtableEntry( swapChain.Get(), VT_SWAPCHAIN_PRESENT ) );
				g_originalPresent1 = reinterpret_cast<Present1Function>( VtableEntry( swapChain.Get(), VT_SWAPCHAIN1_PRESENT1 ) );
				g_originalResizeBuffers = reinterpret_cast<ResizeBuffersFunction>( VtableEntry( swapChain.Get(), VT_SWAPCHAIN_RESIZEBUFFERS ) );
				g_originalResizeBuffers1 = reinterpret_cast<ResizeBuffers1Function>( VtableEntry( swapChain3.Get(), VT_SWAPCHAIN3_RESIZEBUFFERS1 ) );
				g_originalExecuteCommandLists = reinterpret_cast<ExecuteCommandListsFunction>( VtableEntry( queue.Get(), VT_QUEUE_EXECUTECOMMANDLISTS ) );
				found = true;
			} else {
				LOG_ERROR( "DX12Hook: probe device/swap chain creation failed (0x%08X)", static_cast<unsigned>( hr ) );
			}
		}

		DestroyWindow( window );
		UnregisterClassA( windowClass.lpszClassName, windowClass.hInstance );
		return found;
	}

	ComPtr<ID3D12Device> QueueDevice( ID3D12CommandQueue * queue ) {

		ComPtr<ID3D12Device> device;
		queue->GetDevice( IID_PPV_ARGS( &device ) );
		return device;
	}

	// Decodes any WIC-supported image to tightly packed RGBA8.
	bool DecodeImage( const std::wstring & path, std::vector<uint8_t> & pixels, UINT & width, UINT & height ) {

		ComPtr<IWICImagingFactory> factory;
		ComPtr<IWICBitmapDecoder> decoder;
		ComPtr<IWICBitmapFrameDecode> frame;
		ComPtr<IWICFormatConverter> converter;

		HRESULT hr = CoCreateInstance( CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS( &factory ) );
		if ( SUCCEEDED( hr ) ) hr = factory->CreateDecoderFromFilename( path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder );
		if ( SUCCEEDED( hr ) ) hr = decoder->GetFrame( 0, &frame );
		if ( SUCCEEDED( hr ) ) hr = factory->CreateFormatConverter( &converter );
		if ( SUCCEEDED( hr ) ) hr = converter->Initialize( frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom );
		if ( SUCCEEDED( hr ) ) hr = converter->GetSize( &width, &height );
		if ( FAILED( hr ) || width == 0 || height == 0 ) {
			return false;
		}

		pixels.resize( static_cast<size_t>( width ) * height * 4 );
		return SUCCEEDED( converter->CopyPixels( nullptr, width * 4, static_cast<UINT>( pixels.size() ), pixels.data() ) );
	}
}

bool DX12Hook::InitializeHooks() {

	if ( m_hooked ) {
		return true;
	}

	if ( !ReadEntryPoints() ) {
		return false;
	}

	const bool created = Utility::CreateHook( g_originalPresent, HookPresent ) &&
		Utility::CreateHook( g_originalPresent1, HookPresent1 ) &&
		Utility::CreateHook( g_originalResizeBuffers, HookResizeBuffers ) &&
		Utility::CreateHook( g_originalResizeBuffers1, HookResizeBuffers1 ) &&
		Utility::CreateHook( g_originalExecuteCommandLists, HookExecuteCommandLists );

	if ( !created || !Utility::ApplyHooks() ) {
		LOG_ERROR( "DX12Hook: attaching hooks failed" );
		return false;
	}

	m_hooked = true;
	LOG_PRINT( "DX12Hook: hooked Present, Present1, ResizeBuffers, ResizeBuffers1 and ExecuteCommandLists" );
	return true;
}

// The last direct queue each thread submitted to; the presenting thread normally submits to the present queue last.
static thread_local ID3D12CommandQueue * t_lastDirectQueue = nullptr;

void DX12Hook::OnExecuteCommandLists( ID3D12CommandQueue * queue ) {

	if ( m_overlayReady.load( std::memory_order_relaxed ) || m_overlayFailed ) {
		return;
	}

	std::lock_guard<std::mutex> lock( m_queueLock );
	for ( auto known : m_directQueues ) {
		if ( known == queue ) {
			t_lastDirectQueue = queue;
			return;
		}
	}

	if ( queue->GetDesc().Type != D3D12_COMMAND_LIST_TYPE_DIRECT || m_directQueues.size() >= 16 ) {
		return;
	}

	queue->AddRef();
	m_directQueues.push_back( queue );
	t_lastDirectQueue = queue;
	LOG_DEBUG( "DX12Hook: seen direct command queue 0x%p", queue );
}

// DXGI does not expose the queue of an existing swap chain, so the overlay draws on the direct queue the presenting thread
// submitted to last, otherwise any direct queue on the swap chain's device.
// Known issue: with several direct queues this can pick one that is not the present queue, and the overlay's back buffer
// writes are then not ordered against the frame's own work on the real present queue.
ID3D12CommandQueue * DX12Hook::FindPresentQueue( IDXGISwapChain * swapChain ) {

	ComPtr<ID3D12Resource> backBuffer;
	ComPtr<ID3D12Device> device;
	if ( FAILED( swapChain->GetBuffer( 0, IID_PPV_ARGS( &backBuffer ) ) ) || FAILED( backBuffer->GetDevice( IID_PPV_ARGS( &device ) ) ) ) {
		return nullptr;
	}

	std::lock_guard<std::mutex> lock( m_queueLock );
	ID3D12CommandQueue * candidate = nullptr;
	int sameDevice = 0;
	for ( auto queue : m_directQueues ) {
		if ( QueueDevice( queue ).Get() != device.Get() ) continue;

		sameDevice++;
		if ( candidate == nullptr || queue == t_lastDirectQueue ) candidate = queue;
	}

	if ( candidate != nullptr ) {
		LOG_PRINT( "DX12Hook: drawing on direct queue 0x%p (%s, %d direct queues on the device)",
			candidate, candidate == t_lastDirectQueue ? "last submitted by the presenting thread" : "first seen", sameDevice );
	}

	return candidate;
}

bool DX12Hook::CreateOverlay( IDXGISwapChain * swapChain ) {

	ID3D12CommandQueue * queue = FindPresentQueue( swapChain );
	if ( queue == nullptr ) {
		return false;
	}

	if ( FAILED( swapChain->QueryInterface( IID_PPV_ARGS( &m_swapChain3 ) ) ) ) {
		LOG_ERROR( "DX12Hook: swap chain 0x%p is not an IDXGISwapChain3; overlay disabled", swapChain );
		m_overlayFailed = true;
		return false;
	}

	m_device = QueueDevice( queue );
	m_pSwapChain = swapChain;
	m_pCommandQueue = queue;

	D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = { D3D12_DESCRIPTOR_HEAP_TYPE_RTV, MaxFrames, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0 };
	D3D12_DESCRIPTOR_HEAP_DESC srvHeapDesc = { D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, MaxSprites, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0 };

	D3D12_HEAP_PROPERTIES uploadHeap = { D3D12_HEAP_TYPE_UPLOAD };
	D3D12_RESOURCE_DESC bufferDesc = {};
	bufferDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	bufferDesc.Width = static_cast<UINT64>( FrameVertexBytes ) * MaxFrames;
	bufferDesc.Height = 1;
	bufferDesc.DepthOrArraySize = 1;
	bufferDesc.MipLevels = 1;
	bufferDesc.SampleDesc.Count = 1;
	bufferDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	HRESULT hr = m_device->CreateDescriptorHeap( &rtvHeapDesc, IID_PPV_ARGS( &m_rtvHeap ) );
	if ( SUCCEEDED( hr ) ) hr = m_device->CreateDescriptorHeap( &srvHeapDesc, IID_PPV_ARGS( &m_srvHeap ) );
	if ( SUCCEEDED( hr ) ) hr = m_device->CreateCommittedResource( &uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr, IID_PPV_ARGS( &m_vertexBuffer ) );
	if ( SUCCEEDED( hr ) ) hr = m_vertexBuffer->Map( 0, nullptr, reinterpret_cast<void **>( &m_vertexData ) );
	if ( SUCCEEDED( hr ) ) hr = m_device->CreateFence( 0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS( &m_fence ) );
	if ( SUCCEEDED( hr ) ) {
		m_fenceEvent = CreateEventA( nullptr, FALSE, FALSE, nullptr );
		if ( m_fenceEvent == NULL ) hr = HRESULT_FROM_WIN32( GetLastError() );
	}

	if ( FAILED( hr ) || !CreateFrames() ) {
		LOG_ERROR( "DX12Hook: overlay resource creation failed (0x%08X); overlay disabled", static_cast<unsigned>( hr ) );
		ReleaseOverlay();
		m_overlayFailed = true;
		return false;
	}

	m_overlayReady = true;
	LOG_PRINT( "DX12Hook: overlay ready on swap chain 0x%p, queue 0x%p, %ux%u", swapChain, queue, m_width, m_height );

	return true;
}

bool DX12Hook::CreatePipeline( DXGI_FORMAT format ) {

	if ( m_pipelineState && m_pipelineFormat == format ) {
		return true;
	}

	m_pipelineState.Reset();

	if ( !m_rootSignature ) {

		D3D12_DESCRIPTOR_RANGE range = {};
		range.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
		range.NumDescriptors = 1;

		D3D12_ROOT_PARAMETER params[2] = {};
		params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
		params[0].Constants.Num32BitValues = 16;
		params[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_VERTEX;
		params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
		params[1].DescriptorTable.NumDescriptorRanges = 1;
		params[1].DescriptorTable.pDescriptorRanges = &range;
		params[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		D3D12_STATIC_SAMPLER_DESC sampler = {};
		sampler.Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
		sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
		sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_ALWAYS;
		sampler.BorderColor = D3D12_STATIC_BORDER_COLOR_TRANSPARENT_BLACK;
		sampler.ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;

		D3D12_ROOT_SIGNATURE_DESC desc = {};
		desc.NumParameters = _countof( params );
		desc.pParameters = params;
		desc.NumStaticSamplers = 1;
		desc.pStaticSamplers = &sampler;
		desc.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT | D3D12_ROOT_SIGNATURE_FLAG_DENY_HULL_SHADER_ROOT_ACCESS |
			D3D12_ROOT_SIGNATURE_FLAG_DENY_DOMAIN_SHADER_ROOT_ACCESS | D3D12_ROOT_SIGNATURE_FLAG_DENY_GEOMETRY_SHADER_ROOT_ACCESS;

		ComPtr<ID3DBlob> blob;
		HRESULT hr = D3D12SerializeRootSignature( &desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr );
		if ( SUCCEEDED( hr ) ) hr = m_device->CreateRootSignature( 0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS( &m_rootSignature ) );
		if ( FAILED( hr ) ) {
			LOG_ERROR( "DX12Hook: root signature creation failed (0x%08X)", static_cast<unsigned>( hr ) );
			return false;
		}
	}

	ComPtr<ID3DBlob> vertexShader, pixelShader, errors;
	if ( FAILED( D3DCompile( VertexShaderSource, sizeof( VertexShaderSource ) - 1, nullptr, nullptr, nullptr, "main", "vs_5_0", 0, 0, &vertexShader, &errors ) ) ||
		FAILED( D3DCompile( PixelShaderSource, sizeof( PixelShaderSource ) - 1, nullptr, nullptr, nullptr, "main", "ps_5_0", 0, 0, &pixelShader, &errors ) ) ) {
		LOG_ERROR( "DX12Hook: shader compilation failed: %s", errors ? static_cast<const char *>( errors->GetBufferPointer() ) : "d3dcompiler unavailable" );
		return false;
	}

	static const D3D12_INPUT_ELEMENT_DESC layout[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof( Vertex, x ), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof( Vertex, u ), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof( Vertex, r ), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
	};

	D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};
	desc.pRootSignature = m_rootSignature.Get();
	desc.VS = { vertexShader->GetBufferPointer(), vertexShader->GetBufferSize() };
	desc.PS = { pixelShader->GetBufferPointer(), pixelShader->GetBufferSize() };
	desc.InputLayout = { layout, _countof( layout ) };
	desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	desc.SampleMask = UINT_MAX;
	desc.NumRenderTargets = 1;
	desc.RTVFormats[0] = format;
	desc.SampleDesc.Count = 1;

	D3D12_RENDER_TARGET_BLEND_DESC & blend = desc.BlendState.RenderTarget[0];
	blend.BlendEnable = TRUE;
	blend.SrcBlend = D3D12_BLEND_SRC_ALPHA;
	blend.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
	blend.BlendOp = D3D12_BLEND_OP_ADD;
	blend.SrcBlendAlpha = D3D12_BLEND_ONE;
	blend.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
	blend.BlendOpAlpha = D3D12_BLEND_OP_ADD;
	blend.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;

	desc.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
	desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
	desc.RasterizerState.DepthClipEnable = TRUE;
	desc.DepthStencilState.DepthEnable = FALSE;
	desc.DepthStencilState.StencilEnable = FALSE;

	const HRESULT hr = m_device->CreateGraphicsPipelineState( &desc, IID_PPV_ARGS( &m_pipelineState ) );
	if ( FAILED( hr ) ) {
		LOG_ERROR( "DX12Hook: pipeline state creation failed for format %d (0x%08X)", format, static_cast<unsigned>( hr ) );
		return false;
	}

	m_pipelineFormat = format;
	return true;
}

bool DX12Hook::CreateFrames() {

	DXGI_SWAP_CHAIN_DESC desc;
	if ( FAILED( m_swapChain3->GetDesc( &desc ) ) || desc.BufferCount > MaxFrames ) {
		return false;
	}

	m_width = desc.BufferDesc.Width;
	m_height = desc.BufferDesc.Height;

	if ( !CreatePipeline( desc.BufferDesc.Format ) ) {
		return false;
	}

	const UINT rtvSize = m_device->GetDescriptorHandleIncrementSize( D3D12_DESCRIPTOR_HEAP_TYPE_RTV );
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = m_rtvHeap->GetCPUDescriptorHandleForHeapStart();

	m_frames.resize( desc.BufferCount );
	for ( UINT i = 0; i < desc.BufferCount; i++ ) {

		Frame & frame = m_frames[i];
		frame.rtv = rtv;
		rtv.ptr += rtvSize;

		HRESULT hr = m_swapChain3->GetBuffer( i, IID_PPV_ARGS( &frame.backBuffer ) );
		if ( SUCCEEDED( hr ) && !frame.allocator ) hr = m_device->CreateCommandAllocator( D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS( &frame.allocator ) );
		if ( FAILED( hr ) ) {
			LOG_ERROR( "DX12Hook: back buffer %u setup failed (0x%08X)", i, static_cast<unsigned>( hr ) );
			ReleaseFrames();
			return false;
		}

		m_device->CreateRenderTargetView( frame.backBuffer.Get(), nullptr, frame.rtv );
	}

	if ( !m_commandList ) {

		const HRESULT hr = m_device->CreateCommandList( 0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_frames[0].allocator.Get(), nullptr, IID_PPV_ARGS( &m_commandList ) );
		if ( FAILED( hr ) ) {
			LOG_ERROR( "DX12Hook: command list creation failed (0x%08X)", static_cast<unsigned>( hr ) );
			return false;
		}
		m_commandList->Close();
	}

	return true;
}

// Device removal completes every fence, so an untimed wait cannot outlive the device; when no completion event can be
// registered the wait polls, so submitted work never loses its resources early.
void DX12Hook::WaitForFence( UINT64 value ) {

	if ( m_fence->GetCompletedValue() >= value ) {
		return;
	}

	if ( SUCCEEDED( m_fence->SetEventOnCompletion( value, m_fenceEvent ) ) && WaitForSingleObject( m_fenceEvent, INFINITE ) == WAIT_OBJECT_0 ) {
		return;
	}

	while ( m_fence->GetCompletedValue() < value ) {
		Sleep( 1 );
	}
}

// Enqueues the next fence value after the work already submitted. Signal fails only on device removal, which completes
// every fence, or transiently on memory pressure, so it is retried until it lands or the device is gone.
UINT64 DX12Hook::SignalSubmitted() {

	const UINT64 value = m_fenceValue + 1;
	while ( FAILED( m_pCommandQueue->Signal( m_fence.Get(), value ) ) ) {
		if ( FAILED( m_device->GetDeviceRemovedReason() ) ) {
			return UINT64_MAX;
		}
		Sleep( 1 );
	}

	m_fenceValue = value;
	return value;
}

void DX12Hook::WaitForGpu() {

	if ( !m_fence || !m_pCommandQueue ) {
		return;
	}

	const UINT64 value = SignalSubmitted();
	if ( value != UINT64_MAX ) {
		WaitForFence( value );
	}
}

// ResizeBuffers1 can move a swap chain to another queue; the overlay follows it.
void DX12Hook::OnPresentQueueChanged( IDXGISwapChain * swapChain, IUnknown * queue ) {

	ComPtr<ID3D12CommandQueue> commandQueue;
	if ( m_overlayReady && swapChain == m_pSwapChain && SUCCEEDED( queue->QueryInterface( IID_PPV_ARGS( &commandQueue ) ) ) ) {
		m_pCommandQueue = commandQueue.Get();
	}
}

void DX12Hook::ReleaseModule( HMODULE module ) {

	auto dos = reinterpret_cast<const IMAGE_DOS_HEADER *>( module );
	auto nt = reinterpret_cast<const IMAGE_NT_HEADERS *>( reinterpret_cast<const uint8_t *>( module ) + dos->e_lfanew );
	const uintptr_t begin = reinterpret_cast<uintptr_t>( module ), end = begin + nt->OptionalHeader.SizeOfImage;

	{
		std::lock_guard<std::mutex> lock( m_callbackLock );
		for ( auto it = m_presentCallbacks.begin(); it != m_presentCallbacks.end(); ) {
			const uintptr_t address = reinterpret_cast<uintptr_t>( *it );
			it = address >= begin && address < end ? m_presentCallbacks.erase( it ) : std::next( it );
		}
	}

	while ( m_dispatchingCallbacks.load() != 0 ) {
		Sleep( 1 );
	}

	std::lock_guard<std::mutex> render( m_renderLock );
	if ( m_overlayReady ) {
		WaitForGpu();
	}

	std::lock_guard<std::mutex> lock( m_textureLock );
	auto owned = [module]( const Sprite & sprite ) { return sprite.owner == module; };
	m_pendingTextures.erase( std::remove_if( m_pendingTextures.begin(), m_pendingTextures.end(), owned ), m_pendingTextures.end() );
	m_sprites.erase( std::remove_if( m_sprites.begin(), m_sprites.end(), owned ), m_sprites.end() );
}

void DX12Hook::ReleaseFrames() {

	WaitForGpu();
	m_frames.clear();
}

void DX12Hook::ReleaseOverlay() {

	m_overlayReady = false;
	ReleaseFrames();

	{
		std::lock_guard<std::mutex> lock( m_textureLock );
		for ( auto & sprite : m_sprites ) {

			Sprite pending;
			pending.id = sprite.id;
			pending.path = sprite.path;
			pending.owner = sprite.owner;
			m_pendingTextures.push_back( pending );
		}
		m_sprites.clear();
	}

	if ( m_vertexBuffer && m_vertexData ) {
		m_vertexBuffer->Unmap( 0, nullptr );
	}
	m_vertexData = nullptr;
	m_vertexBuffer.Reset();
	m_commandList.Reset();
	m_pipelineState.Reset();
	m_pipelineFormat = DXGI_FORMAT_UNKNOWN;
	m_rootSignature.Reset();
	m_srvHeap.Reset();
	m_rtvHeap.Reset();
	m_fence.Reset();
	if ( m_fenceEvent ) {
		CloseHandle( m_fenceEvent );
		m_fenceEvent = NULL;
	}
	m_device.Reset();
	m_swapChain3.Reset();
	m_pSwapChain = nullptr;
	m_pCommandQueue = nullptr;
}

void DX12Hook::OnResizeBuffers( IDXGISwapChain * swapChain ) {

	if ( m_overlayReady && swapChain == m_pSwapChain ) {
		ReleaseFrames();
	}
}

bool DX12Hook::AddCallback( PresentCallback callback ) {

	std::lock_guard<std::mutex> lock( m_callbackLock );
	return m_presentCallbacks.insert( callback ).second;
}

// Callbacks run outside the lock, so a plugin unregistering from DllMain under the loader lock never waits on plugin
// code; ReleaseModule drains in-flight callbacks before a module is unloaded.
bool DX12Hook::RemoveCallback( PresentCallback callback ) {

	std::lock_guard<std::mutex> lock( m_callbackLock );
	return m_presentCallbacks.erase( callback ) != 0;
}

void DX12Hook::OnPresent( IDXGISwapChain * swapChain ) {

	{
		std::lock_guard<std::mutex> render( m_renderLock );

		if ( !m_overlayReady && !m_overlayFailed ) {
			CreateOverlay( swapChain );
		}

		if ( m_overlayReady && swapChain != m_pSwapChain ) {

			// The game can replace its swap chain; rebind once the bound one has stopped presenting.
			if ( ++m_framesWithoutBoundPresent > 120 ) {
				LOG_PRINT( "DX12Hook: swap chain 0x%p stopped presenting; rebinding to 0x%p", m_pSwapChain, swapChain );
				ReleaseOverlay();
				m_framesWithoutBoundPresent = 0;
				CreateOverlay( swapChain );
			}
		} else if ( m_overlayReady ) {

			m_framesWithoutBoundPresent = 0;
			if ( m_frames.empty() && !CreateFrames() ) {
				LOG_ERROR( "DX12Hook: recreating back buffer targets after resize failed; overlay disabled" );
				ReleaseOverlay();
				m_overlayFailed = true;
			} else {
				LoadPendingTextures();
				DrawOverlay();
			}
		}
	}

	std::vector<PresentCallback> callbacks;
	{
		std::lock_guard<std::mutex> lock( m_callbackLock );
		callbacks.assign( m_presentCallbacks.begin(), m_presentCallbacks.end() );
		m_dispatchingCallbacks++;
	}

	for ( auto callback : callbacks ) {
		{
			std::lock_guard<std::mutex> lock( m_callbackLock );
			if ( m_presentCallbacks.count( callback ) == 0 ) continue;
		}
		callback( swapChain );
	}
	m_dispatchingCallbacks--;
}

bool DX12Hook::UploadTexture( Sprite & sprite ) {

	std::vector<uint8_t> pixels = std::move( sprite.pixels );
	if ( pixels.empty() && !DecodeImage( sprite.path, pixels, sprite.width, sprite.height ) ) {
		return false;
	}

	D3D12_HEAP_PROPERTIES defaultHeap = { D3D12_HEAP_TYPE_DEFAULT };
	D3D12_RESOURCE_DESC desc = {};
	desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
	desc.Width = sprite.width;
	desc.Height = sprite.height;
	desc.DepthOrArraySize = 1;
	desc.MipLevels = 1;
	desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	desc.SampleDesc.Count = 1;

	const UINT pitch = ( sprite.width * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1u ) & ~( D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1u );
	const UINT uploadSize = sprite.height * pitch;

	D3D12_HEAP_PROPERTIES uploadHeap = { D3D12_HEAP_TYPE_UPLOAD };
	D3D12_RESOURCE_DESC uploadDesc = {};
	uploadDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
	uploadDesc.Width = uploadSize;
	uploadDesc.Height = 1;
	uploadDesc.DepthOrArraySize = 1;
	uploadDesc.MipLevels = 1;
	uploadDesc.SampleDesc.Count = 1;
	uploadDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

	ComPtr<ID3D12Resource> upload;
	ComPtr<ID3D12CommandAllocator> allocator;
	ComPtr<ID3D12GraphicsCommandList> list;
	void * mapped = nullptr;

	HRESULT hr = m_device->CreateCommittedResource( &defaultHeap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS( &sprite.resource ) );
	if ( SUCCEEDED( hr ) ) hr = m_device->CreateCommittedResource( &uploadHeap, D3D12_HEAP_FLAG_NONE, &uploadDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS( &upload ) );
	if ( SUCCEEDED( hr ) ) hr = upload->Map( 0, nullptr, &mapped );
	if ( FAILED( hr ) ) {
		return false;
	}

	for ( UINT y = 0; y < sprite.height; y++ ) {
		memcpy( static_cast<uint8_t *>( mapped ) + static_cast<size_t>( y ) * pitch, pixels.data() + static_cast<size_t>( y ) * sprite.width * 4, sprite.width * 4 );
	}
	upload->Unmap( 0, nullptr );

	D3D12_TEXTURE_COPY_LOCATION source = {};
	source.pResource = upload.Get();
	source.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
	source.PlacedFootprint.Footprint = { DXGI_FORMAT_R8G8B8A8_UNORM, sprite.width, sprite.height, 1, pitch };

	D3D12_TEXTURE_COPY_LOCATION destination = {};
	destination.pResource = sprite.resource.Get();
	destination.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;

	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = sprite.resource.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

	hr = m_device->CreateCommandAllocator( D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS( &allocator ) );
	if ( SUCCEEDED( hr ) ) hr = m_device->CreateCommandList( 0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), nullptr, IID_PPV_ARGS( &list ) );
	if ( FAILED( hr ) ) {
		return false;
	}

	list->CopyTextureRegion( &destination, 0, 0, 0, &source, nullptr );
	list->ResourceBarrier( 1, &barrier );
	list->Close();

	ID3D12CommandList * lists[] = { list.Get() };
	m_pCommandQueue->ExecuteCommandLists( 1, lists );
	WaitForGpu();

	D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
	srv.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
	srv.Texture2D.MipLevels = 1;
	srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;

	D3D12_CPU_DESCRIPTOR_HANDLE handle = m_srvHeap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += static_cast<SIZE_T>( sprite.srvIndex ) * m_device->GetDescriptorHandleIncrementSize( D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV );
	m_device->CreateShaderResourceView( sprite.resource.Get(), &srv, handle );
	return true;
}

UINT DX12Hook::FreeSrvIndex() const {

	std::vector<bool> used( MaxSprites, false );
	for ( auto & sprite : m_sprites ) {
		used[sprite.srvIndex] = true;
	}

	return static_cast<UINT>( std::find( used.begin(), used.end(), false ) - used.begin() );
}

void DX12Hook::LoadPendingTextures() {

	std::vector<Sprite> pending;
	{
		std::lock_guard<std::mutex> lock( m_textureLock );
		pending.swap( m_pendingTextures );
	}

	if ( pending.empty() ) {
		return;
	}

	// WIC needs COM on the presenting thread; an existing apartment of either model is fine.
	const HRESULT com = CoInitializeEx( nullptr, COINIT_MULTITHREADED );

	for ( auto & sprite : pending ) {

		Sprite * loaded = nullptr;
		{
			std::lock_guard<std::mutex> lock( m_textureLock );
			auto it = std::find_if( m_sprites.begin(), m_sprites.end(), [&]( const Sprite & s ) { return s.id == sprite.id; } );
			loaded = it != m_sprites.end() ? &*it : nullptr;
			sprite.srvIndex = loaded ? loaded->srvIndex : FreeSrvIndex();
		}

		// UploadTexture waits for the GPU, so a replaced texture's resource and descriptor are no longer in use.
		if ( sprite.srvIndex >= MaxSprites || !UploadTexture( sprite ) ) {
			LOG_ERROR( "DX12Hook: unable to load texture %s (id %d)", WideToUtf8( sprite.path ).c_str(), sprite.id );
			continue;
		}

		std::lock_guard<std::mutex> lock( m_textureLock );
		if ( loaded ) {
			loaded->resource = sprite.resource;
			loaded->width = sprite.width;
			loaded->height = sprite.height;
			continue;
		}

		LOG_DEBUG( "DX12Hook: loaded texture %d (%ux%u)", sprite.id, sprite.width, sprite.height );
		m_sprites.push_back( std::move( sprite ) );
	}

	if ( SUCCEEDED( com ) ) {
		CoUninitialize();
	}
}

// Sprite placement matches the Direct3D 11 drawTexture: normalized position and origin, uniform scale, rotation in turns.
void DX12Hook::DrawOverlay() {

	std::lock_guard<std::mutex> lock( m_textureLock );

	UINT count = 0;
	for ( auto & sprite : m_sprites ) {
		if ( sprite.enabled ) count++;
	}

	if ( count == 0 ) {
		return;
	}

	// A sprite expires after the frame that draws it, so a long frame cannot drop it before its owner renews it.
	const ULONGLONG now = GetTickCount64();
	struct ExpireAfterDraw {
		std::vector<Sprite> & sprites;
		ULONGLONG now;
		~ExpireAfterDraw() { for ( auto & sprite : sprites ) if ( sprite.enabled && now > sprite.disableTime ) sprite.enabled = false; }
	} expire = { m_sprites, now };

	const UINT index = m_swapChain3->GetCurrentBackBufferIndex();
	if ( index >= m_frames.size() ) {
		return;
	}

	Frame & frame = m_frames[index];
	WaitForFence( frame.fenceValue );

	const float width = static_cast<float>( m_width );
	const float height = static_cast<float>( m_height );
	Vertex * vertices = reinterpret_cast<Vertex *>( m_vertexData + static_cast<size_t>( index ) * FrameVertexBytes );
	std::vector<UINT> drawn;

	for ( auto & sprite : m_sprites ) {

		if ( !sprite.enabled || drawn.size() >= MaxSprites ) continue;

		const float texW = static_cast<float>( sprite.width );
		const float texH = static_cast<float>( sprite.height );
		const float ratioX = width / texW, ratioY = height / texH;
		const float scale = ratioX > ratioY ? ratioX * sprite.sizeX * 2.0f : ( ratioY > ratioX ? ratioY * sprite.sizeY * 2.0f : 1.0f );
		const float angle = sprite.rotation * 2.0f * 3.14159265f;
		const float c = std::cos( angle ), s = std::sin( angle );
		const float originX = sprite.centerX * texW, originY = sprite.centerY * texH;
		const float px = sprite.posX * width, py = sprite.posY * height;

		const float corners[4][4] = { { 0, 0, 0, 0 }, { texW, 0, 1, 0 }, { 0, texH, 0, 1 }, { texW, texH, 1, 1 } };
		Vertex quad[4];
		for ( int i = 0; i < 4; i++ ) {
			const float lx = ( corners[i][0] - originX ) * scale;
			const float ly = ( corners[i][1] - originY ) * scale;
			quad[i] = { px + lx * c - ly * s, py + lx * s + ly * c, corners[i][2], corners[i][3], sprite.r, sprite.g, sprite.b, sprite.a };
		}

		Vertex * out = vertices + drawn.size() * 6;
		out[0] = quad[0]; out[1] = quad[1]; out[2] = quad[2];
		out[3] = quad[2]; out[4] = quad[1]; out[5] = quad[3];
		drawn.push_back( sprite.srvIndex );
	}

	frame.allocator->Reset();
	m_commandList->Reset( frame.allocator.Get(), m_pipelineState.Get() );

	D3D12_RESOURCE_BARRIER barrier = {};
	barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	barrier.Transition.pResource = frame.backBuffer.Get();
	barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	m_commandList->ResourceBarrier( 1, &barrier );

	const float L = 0.0f, R = width, T = 0.0f, B = height;
	const float projection[4][4] = {
		{ 2.0f / ( R - L ), 0.0f, 0.0f, 0.0f },
		{ 0.0f, 2.0f / ( T - B ), 0.0f, 0.0f },
		{ 0.0f, 0.0f, 0.5f, 0.0f },
		{ ( R + L ) / ( L - R ), ( T + B ) / ( B - T ), 0.5f, 1.0f },
	};

	D3D12_VIEWPORT viewport = { 0.0f, 0.0f, width, height, 0.0f, 1.0f };
	D3D12_RECT scissor = { 0, 0, static_cast<LONG>( m_width ), static_cast<LONG>( m_height ) };
	D3D12_VERTEX_BUFFER_VIEW vbv = { m_vertexBuffer->GetGPUVirtualAddress() + static_cast<UINT64>( index ) * FrameVertexBytes, FrameVertexBytes, sizeof( Vertex ) };
	ID3D12DescriptorHeap * heaps[] = { m_srvHeap.Get() };

	m_commandList->OMSetRenderTargets( 1, &frame.rtv, FALSE, nullptr );
	m_commandList->RSSetViewports( 1, &viewport );
	m_commandList->RSSetScissorRects( 1, &scissor );
	m_commandList->SetGraphicsRootSignature( m_rootSignature.Get() );
	m_commandList->SetGraphicsRoot32BitConstants( 0, 16, projection, 0 );
	m_commandList->SetDescriptorHeaps( 1, heaps );
	m_commandList->IASetPrimitiveTopology( D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST );
	m_commandList->IASetVertexBuffers( 0, 1, &vbv );

	const UINT srvSize = m_device->GetDescriptorHandleIncrementSize( D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV );
	const D3D12_GPU_DESCRIPTOR_HANDLE srvStart = m_srvHeap->GetGPUDescriptorHandleForHeapStart();
	for ( UINT i = 0; i < drawn.size(); i++ ) {
		m_commandList->SetGraphicsRootDescriptorTable( 1, { srvStart.ptr + static_cast<UINT64>( drawn[i] ) * srvSize } );
		m_commandList->DrawInstanced( 6, 1, i * 6, 0 );
	}

	barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	m_commandList->ResourceBarrier( 1, &barrier );
	m_commandList->Close();

	ID3D12CommandList * lists[] = { m_commandList.Get() };
	m_pCommandQueue->ExecuteCommandLists( 1, lists );
	frame.fenceValue = SignalSubmitted();
}

int DX12Hook::CreateTexture( const char * texFileName, HMODULE owner ) {

	std::wstring path = Utf8ToWide( texFileName );
	if ( path.size() < 3 || !( path[1] == L':' || path[0] == L'\\' ) || GetFileAttributesW( path.c_str() ) == INVALID_FILE_ATTRIBUTES ) {
		LOG_ERROR( "DX12Hook: texture file not found %s (an absolute path is required)", texFileName );
		return -1;
	}

	Sprite sprite;
	sprite.path = path;
	sprite.owner = owner;

	std::lock_guard<std::mutex> lock( m_textureLock );
	sprite.id = ++m_nextTextureId;
	m_pendingTextures.push_back( sprite );
	return sprite.id;
}

static bool ValidPixels( const void * rgba, int width, int height ) {

	return rgba && width > 0 && height > 0 && width <= D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION && height <= D3D12_REQ_TEXTURE2D_U_OR_V_DIMENSION;
}

int DX12Hook::CreateTexture( const void * rgba, int width, int height, HMODULE owner ) {

	if ( !ValidPixels( rgba, width, height ) ) {
		LOG_ERROR( "DX12Hook: invalid texture pixels (%dx%d)", width, height );
		return -1;
	}

	Sprite sprite;
	sprite.owner = owner;
	sprite.width = static_cast<UINT>( width );
	sprite.height = static_cast<UINT>( height );
	sprite.pixels.assign( static_cast<const uint8_t *>( rgba ), static_cast<const uint8_t *>( rgba ) + static_cast<size_t>( width ) * height * 4 );

	std::lock_guard<std::mutex> lock( m_textureLock );
	const int id = sprite.id = ++m_nextTextureId;
	m_pendingTextures.push_back( std::move( sprite ) );
	return id;
}

bool DX12Hook::UpdateTexture( int id, const void * rgba, int width, int height, HMODULE owner ) {

	if ( !ValidPixels( rgba, width, height ) ) {
		LOG_ERROR( "DX12Hook: invalid texture pixels for texture %d (%dx%d)", id, width, height );
		return false;
	}

	std::lock_guard<std::mutex> lock( m_textureLock );
	auto owns = [&]( const Sprite & s ) { return s.id == id && s.owner == owner; };
	auto pending = std::find_if( m_pendingTextures.begin(), m_pendingTextures.end(), owns );
	if ( pending == m_pendingTextures.end() && std::none_of( m_sprites.begin(), m_sprites.end(), owns ) ) {
		return false;
	}

	if ( pending == m_pendingTextures.end() ) {
		Sprite update;
		update.id = id;
		update.owner = owner;
		pending = m_pendingTextures.insert( m_pendingTextures.end(), std::move( update ) );
	}

	pending->path.clear();
	pending->width = static_cast<UINT>( width );
	pending->height = static_cast<UINT>( height );
	pending->pixels.assign( static_cast<const uint8_t *>( rgba ), static_cast<const uint8_t *>( rgba ) + static_cast<size_t>( width ) * height * 4 );
	return true;
}

void DX12Hook::DrawTexture( int id, int index, int level, int time, float sizeX, float sizeY, float centerX, float centerY,
	float posX, float posY, float rotation, float screenHeightScaleFactor, float r, float g, float b, float a ) {

	std::lock_guard<std::mutex> lock( m_textureLock );
	for ( auto & sprite : m_sprites ) {
		if ( sprite.id != id ) continue;

		sprite.enabled = true;
		sprite.disableTime = GetTickCount64() + time;
		sprite.sizeX = sizeX;
		sprite.sizeY = sizeY;
		sprite.centerX = centerX;
		sprite.centerY = centerY;
		sprite.posX = posX;
		sprite.posY = posY;
		sprite.rotation = rotation;
		sprite.r = r;
		sprite.g = g;
		sprite.b = b;
		sprite.a = a;
	}
}
