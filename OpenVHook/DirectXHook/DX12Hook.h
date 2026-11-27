#pragma once

#include "DirectXHook.h"

#include <d3d12.h>
#include <dxgi1_4.h>

class DX12Hook
{
public:

	bool InitializeHooks();
	void RemoveHooks();

	bool AddCallback( PresentCallback callback ) { return m_presentCallbacks.insert( callback ).second; }
	bool RemoveCallback( PresentCallback callback ) { return m_presentCallbacks.erase( callback ) != 0; }

	int CreateTexture( const char * texFileName );
	void DrawTexture( int id, int index, int level, int time, float sizeX, float sizeY, float centerX, float centerY,
		float posX, float posY, float rotation, float screenHeightScaleFactor, float r, float g, float b, float a );

	void OnPresent( IDXGISwapChain * swapChain );
	void OnExecuteCommandLists( ID3D12CommandQueue * queue );

	IDXGISwapChain *			m_pSwapChain = nullptr;
	ID3D12CommandQueue *		m_pCommandQueue = nullptr;

private:

	std::set<PresentCallback>	m_presentCallbacks;
	bool						m_hooked = false;
	bool						m_textureWarningLogged = false;
};

extern DX12Hook g_D3D12Hook;
