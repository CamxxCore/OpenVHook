#pragma once

#include "..\..\SDK\inc\types.h"
#include "..\Utility\Log.h"
#include "..\Utility\CallbackList.h"
#include "Overlay.h"

#include <d3d11.h>
#include <d3d11_1.h>
#include <memory>
#include <wrl/client.h>

using namespace Microsoft::WRL;

typedef HRESULT(WINAPI* SwapChainPresentFunction)(IDXGISwapChain* chain, UINT syncInterval, UINT flags);
typedef HRESULT(WINAPI* SwapChainResizeBuffersFunction)(IDXGISwapChain* chain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags);

enum SwapChainVtableIndex : int
{
	SC_QUERYINTERFACE,
	SC_ADDREF,
	SC_RELEASE,
	SC_SETPRIVATEDATA,
	SC_SETPRIVATEDATAINTERFACE,
	SC_GETPRIVATEDATA,
	SC_GETPARENT,
	SC_GETDEVICE,
	SC_PRESENT,
	SC_GETBUFFER,
	SC_SETFULLSCREENSTATE,
	SC_GETFULLSCREENSTATE,
	SC_GETDESC,
	SC_RESIZEBUFFERS,
	SC_RESIZETARGET,
	SC_GETCONTAININGOUTPUT,
	SC_GETFRAMESTATISTICS,
	SC_GETLASTPRESENTCOUNT,
};

class StateSaver
{
	// Public functions
public:
	StateSaver();
	~StateSaver();

	bool SaveCurrentState(ID3D11DeviceContext *pContext);
	bool RestoreSavedState();
	void ReleaseSavedState();

	// Internal data
private:
	bool						m_savedState;
	D3D_FEATURE_LEVEL			m_featureLevel;
	ID3D11DeviceContext			*m_pContext;
	D3D11_PRIMITIVE_TOPOLOGY	m_primitiveTopology;
	ID3D11InputLayout			*m_pInputLayout;
	ID3D11BlendState			*m_pBlendState;
	FLOAT						m_blendFactor[4];
	UINT						m_sampleMask;
	ID3D11DepthStencilState		*m_pDepthStencilState;
	UINT						m_stencilRef;
	ID3D11RasterizerState		*m_pRasterizerState;
	ID3D11ShaderResourceView	*m_pPSSRV;
	ID3D11SamplerState			*m_pSamplerState;
	ID3D11VertexShader			*m_pVS;
	ID3D11ClassInstance			*m_pVSClassInstances[256];
	UINT						m_numVSClassInstances;
	ID3D11Buffer				*m_pVSConstantBuffer;
	ID3D11GeometryShader		*m_pGS;
	ID3D11ClassInstance			*m_pGSClassInstances[256];
	UINT						m_numGSClassInstances;
	ID3D11Buffer				*m_pGSConstantBuffer;
	ID3D11ShaderResourceView	*m_pGSSRV;
	ID3D11PixelShader			*m_pPS;
	ID3D11ClassInstance			*m_pPSClassInstances[256];
	UINT						m_numPSClassInstances;
	ID3D11HullShader			*m_pHS;
	ID3D11ClassInstance			*m_pHSClassInstances[256];
	UINT						m_numHSClassInstances;
	ID3D11DomainShader			*m_pDS;
	ID3D11ClassInstance			*m_pDSClassInstances[256];
	UINT						m_numDSClassInstances;
	ID3D11Buffer				*m_pVB;
	UINT						m_vertexStride;
	UINT						m_vertexOffset;
	ID3D11Buffer				*m_pIndexBuffer;
	DXGI_FORMAT					m_indexFormat;
	UINT						m_indexOffset;

	StateSaver(const StateSaver&);
};

class OverlayTexture;

class DX11Hook : public Overlay
{
public:
    DX11Hook()
    { }

	void Draw();
	StartupStatus Hook() override;
	void InitializeDevices();
	void ReleaseDevices(bool unhook);

	Vector2 GetResolution();
	int CreateTexture(const char *texFileName, HMODULE owner) override;
	int CreateTexture(const void *rgba, int width, int height, HMODULE owner) override;
	bool UpdateTexture(int id, const void *rgba, int width, int height, HMODULE owner) override;
	void DrawTexture(int id, int index, int level, int time, float sizeX, float sizeY, float centerX, float centerY, float posX, float posY, float rotation, float screenHeightScaleFactor, float r, float g, float b, float a) override;
    bool AddCallback(PresentCallback callback) override { return m_presentCallbacks.Add(callback); }
    bool RemoveCallback(PresentCallback callback) override { return m_presentCallbacks.Remove(callback); }
	void ReleaseModule(HMODULE module) override;
	void CreateTextures();
	void ReloadTextures();
	bool LoadTexture(const std::wstring& path, OverlayTexture& texture);
	bool CreateSpriteResources();
	void DrawSprites();

	IDXGISwapChain*				m_pSwapchain = nullptr;
    ID3D11Device*				m_pDevice = nullptr;
    ID3D11DeviceContext*		m_pContext = nullptr;
	ID3D11RenderTargetView*		m_pRenderTargetView = nullptr;
	ID3D11Texture2D*			m_pRenderTargetTexture = nullptr;
    Utility::CallbackList<PresentCallback>	m_presentCallbacks;

	ComPtr<ID3D11VertexShader>		m_spriteVertexShader;
	ComPtr<ID3D11PixelShader>		m_spritePixelShader;
	ComPtr<ID3D11InputLayout>		m_spriteLayout;
	ComPtr<ID3D11Buffer>			m_spriteVertices;
	ComPtr<ID3D11Buffer>			m_spriteProjection;
	ComPtr<ID3D11BlendState>		m_spriteBlend;
	ComPtr<ID3D11SamplerState>		m_spriteSampler;
	ComPtr<ID3D11RasterizerState>	m_spriteRasterizer;
	ComPtr<ID3D11DepthStencilState>	m_spriteDepth;
	std::unique_ptr<StateSaver> m_stateSaver;
	BOOL m_fullscreenState = -1;
	bool m_restoreState = false;
	bool m_isResizing = false;
};

extern DX11Hook g_dx11Hook;

class OverlayTexture : public SpritePlacement
{
private:
	int id;
	int index;
	int level;
	int time;
	float screenHeightScaleFactor; // Not used
public:
	bool bEnabled = false;
	DWORD64 disableTime = 0;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>	view;
	UINT												width = 0;
	UINT												height = 0;

	void SetProperties(int id_, int index_, int level_, int time_, float sizeX_, float sizeY_, float centerX_, float centerY_, float posX_, float posY_, float rotation_, float screenHeightScaleFactor_, float r_, float g_, float b_, float a_)
	{
		bEnabled = true;
		id = id_;
		index = index_;
		level = level_;
		time = time_;
		sizeX = sizeX_;
		sizeY = sizeY_;
		centerX = centerX_;
		centerY = centerY_;
		posX = posX_;
		posY = posY_;
		rotation = rotation_;
		screenHeightScaleFactor = screenHeightScaleFactor_;
		r = r_;
		g = g_;
		b = b_;
		a = a_;
		disableTime = GetTickCount64() + time;
	}
};

