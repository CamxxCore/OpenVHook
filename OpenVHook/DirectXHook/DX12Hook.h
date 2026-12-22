#pragma once

#include "Overlay.h"
#include "..\Utility\CallbackList.h"

#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <atomic>
#include <mutex>
#include <unordered_map>

using Microsoft::WRL::ComPtr;

class DX12Hook : public Overlay
{
public:

	StartupStatus Hook() override;

	bool AddCallback( PresentCallback callback ) override;
	bool RemoveCallback( PresentCallback callback ) override;

	// Removes a module's present callbacks and textures once neither a callback nor the GPU still uses them; call before
	// unloading the module.
	void ReleaseModule( HMODULE module ) override;

	int CreateTexture( const char * texFileName, HMODULE owner ) override;
	int CreateTexture( const void * rgba, int width, int height, HMODULE owner ) override;
	bool UpdateTexture( int id, const void * rgba, int width, int height, HMODULE owner ) override;
	void DrawTexture( int id, int index, int level, int time, float sizeX, float sizeY, float centerX, float centerY,
		float posX, float posY, float rotation, float screenHeightScaleFactor, float r, float g, float b, float a ) override;

	void SubmitQuads( std::vector<OverlayQuad> quads ) override;
	bool GetScreenSize( UINT & width, UINT & height ) const override;

	void OnPresent( IDXGISwapChain * swapChain );
	void OnExecuteCommandLists( ID3D12CommandQueue * queue );
	void OnResizeBuffers( IDXGISwapChain * swapChain );
	void OnPresentQueueChanged( IDXGISwapChain * swapChain, IUnknown * queue );

	std::mutex & RenderLock() { return m_renderLock; }

	IDXGISwapChain *			m_pSwapChain = nullptr;
	ID3D12CommandQueue *		m_pCommandQueue = nullptr;

private:

	struct Sprite : SpritePlacement
	{
		int								id = 0;
		std::wstring					path;
		std::vector<uint8_t>			pixels;
		HMODULE							owner = NULL;
		ComPtr<ID3D12Resource>			resource;
		UINT							width = 0;
		UINT							height = 0;
		UINT							srvIndex = 0;
		bool							enabled = false;
		ULONGLONG						disableTime = 0;
	};

	struct Frame
	{
		ComPtr<ID3D12CommandAllocator>	allocator;
		ComPtr<ID3D12Resource>			backBuffer;
		D3D12_CPU_DESCRIPTOR_HANDLE		rtv = {};
		UINT64							fenceValue = 0;
	};

	bool CreateOverlay( IDXGISwapChain * swapChain );
	bool CreatePipeline( DXGI_FORMAT format );
	bool CreateFrames();
	void ReleaseFrames();
	void ReleaseOverlay();
	void WaitForFence( UINT64 value );
	UINT64 SignalSubmitted();
	void WaitForGpu();
	void LoadPendingTextures();
	UINT FreeSrvIndex() const;
	bool UploadTexture( Sprite & sprite );
	void DrawOverlay();
	ID3D12CommandQueue * FindPresentQueue( IDXGISwapChain * swapChain );

	Utility::CallbackList<PresentCallback>	m_presentCallbacks;
	bool						m_hooked = false;

	std::mutex							m_renderLock;
	std::mutex							m_queueLock;
	std::vector<ID3D12CommandQueue *>	m_directQueues;
	std::atomic<bool>					m_overlayReady = false;
	std::atomic<bool>					m_overlayFailed = false;
	int									m_framesWithoutBoundPresent = 0;

	ComPtr<ID3D12Device>				m_device;
	ComPtr<IDXGISwapChain3>				m_swapChain3;
	ComPtr<ID3D12RootSignature>			m_rootSignature;
	ComPtr<ID3D12PipelineState>			m_pipelineState;
	DXGI_FORMAT							m_pipelineFormat = DXGI_FORMAT_UNKNOWN;
	ComPtr<ID3D12DescriptorHeap>		m_rtvHeap;
	ComPtr<ID3D12DescriptorHeap>		m_srvHeap;
	ComPtr<ID3D12GraphicsCommandList>	m_commandList;
	ComPtr<ID3D12Resource>				m_vertexBuffer;
	uint8_t *							m_vertexData = nullptr;
	ComPtr<ID3D12Fence>					m_fence;
	HANDLE								m_fenceEvent = NULL;
	UINT64								m_fenceValue = 0;
	std::vector<Frame>					m_frames;
	std::atomic<UINT>					m_width = 0;
	std::atomic<UINT>					m_height = 0;

	std::mutex								m_textureLock;
	std::vector<Sprite>						m_pendingTextures;
	std::vector<Sprite>						m_sprites;
	int										m_nextTextureId = 0;
	std::vector<OverlayQuad>				m_quads;
	ULONGLONG								m_quadsTime = 0;
};

extern DX12Hook g_dx12Hook;
