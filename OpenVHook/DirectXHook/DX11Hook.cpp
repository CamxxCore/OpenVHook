#include "DX11Hook.h"


#include "..\Utility\Pattern.h"
#include "..\Utility\General.h"

#include <mutex>

using namespace Utility;

DX11Hook g_dx11Hook;
uint64_t* g_originalSwapChainVtable = nullptr;
uint64_t g_swapChainVtableCopy[0x40]{ };
uint64_t** g_swapChainSlot = nullptr;


// Textures. Plugins create and draw them from script threads while the render thread loads and presents them.
struct RegisteredTexture { OverlayTexture tex; int id; HMODULE owner; };
struct TextureSource { int id; std::wstring name; HMODULE owner; };
std::mutex g_textureLock;
std::vector<TextureSource> g_pendingTextures;
std::vector<RegisteredTexture> g_textures;
std::vector<TextureSource> g_textureSources;
int g_lastTextureId = 0;
//====================================================================================================================================================================
// Function hook stubs

// IDXGISwapChain::Present
SwapChainPresentFunction g_originalSwapChainPresent = nullptr;
HRESULT WINAPI HookSwapChainPresent(IDXGISwapChain* chain, UINT syncInterval, UINT flags)
{
	if (!g_dx11Hook.m_isResizing)
	{
		if (g_dx11Hook.m_pSwapchain == nullptr)
		{
			g_dx11Hook.m_pSwapchain = chain;
			g_dx11Hook.InitializeDevices();
		}
		else
		{
			BOOL fullscreenState;
			if (SUCCEEDED(chain->GetFullscreenState(&fullscreenState, nullptr)))
			{
				if (fullscreenState != g_dx11Hook.m_fullscreenState)
				{
					g_dx11Hook.m_isResizing = true;

					g_dx11Hook.ReleaseDevices(false);
					
					g_dx11Hook.m_fullscreenState = fullscreenState;
					
					g_originalSwapChainPresent(chain, syncInterval, flags);
					
					g_dx11Hook.m_isResizing = false;
				}
				
			}
			
			g_dx11Hook.Draw();
		}
	}

	return g_originalSwapChainPresent(chain, syncInterval, flags);
}

// IDXGISwapChain::ResizeBuffers
SwapChainResizeBuffersFunction g_originalSwapChainResizeBuffers = nullptr;
HRESULT WINAPI HookSwapChainResizeBuffers(IDXGISwapChain* chain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
	g_dx11Hook.m_isResizing = true;

	g_dx11Hook.ReleaseDevices(false);

	g_originalSwapChainResizeBuffers(chain, BufferCount, Width, Height, NewFormat, SwapChainFlags);

	g_dx11Hook.m_isResizing = false;

	return HRESULT();

	return g_originalSwapChainResizeBuffers(chain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
}

//====================================================================================================================================================================
//Ensure SwapChain Vtable and perform function hooks

StartupStatus DX11Hook::Hook()
{
	// The title's accessor returns the slot that holds its swap chain; the slot is empty until the device exists.
	static const auto getSwapChain = FindPattern<uint64_t**()>("getSwapChain", "48 8B 05 ? ? ? ? C3 48 8B C1 8D 4A 0E");
	if (!getSwapChain)
		return StartupStatus::Failed;

	g_swapChainSlot = getSwapChain();
	if (!g_swapChainSlot || !*g_swapChainSlot)
		return StartupStatus::Pending;

	g_originalSwapChainVtable = *g_swapChainSlot;
	LOG_DEBUG("INIT: IDXGISwapChain 0x%016llX	Present:(0x%016llX)", g_originalSwapChainVtable, g_originalSwapChainVtable[SC_PRESENT]);
	g_originalSwapChainPresent = (SwapChainPresentFunction)g_originalSwapChainVtable[SC_PRESENT];
	g_originalSwapChainResizeBuffers = (SwapChainResizeBuffersFunction)g_originalSwapChainVtable[SC_RESIZEBUFFERS];

	// The swap chain is given a copy of its vtable with the two entries replaced; the title's own table stays as it is.
	memcpy(g_swapChainVtableCopy, g_originalSwapChainVtable, sizeof(g_swapChainVtableCopy));
	g_swapChainVtableCopy[SC_PRESENT] = (uint64_t)HookSwapChainPresent;
	g_swapChainVtableCopy[SC_RESIZEBUFFERS] = (uint64_t)HookSwapChainResizeBuffers;
	*g_swapChainSlot = g_swapChainVtableCopy;
	LOG_DEBUG("INIT: IDXGISwapChain set");
	return StartupStatus::Done;
}

//====================================================================================================================================================================
//Device Initialization and drawing functions

void DX11Hook::InitializeDevices()
{
	if (m_pSwapchain)
	{
		//get device and context
		if (SUCCEEDED(m_pSwapchain->GetDevice(__uuidof(ID3D11Device), (void **)&m_pDevice)))
		{
			m_pSwapchain->GetDevice(__uuidof(m_pDevice), (void**)&m_pDevice);
			m_pDevice->GetImmediateContext(&m_pContext);

			if (!CreateSpriteResources())
				LOG_ERROR("DX11Hook: sprite resources could not be created; textures will not be drawn");
			m_stateSaver.reset(new StateSaver());
		}

		// use the back buffer address to create the render target
		if (SUCCEEDED(m_pSwapchain->GetBuffer(0, __uuidof(ID3D11Texture2D), (LPVOID*)&m_pRenderTargetTexture)))
		{
			m_pDevice->CreateRenderTargetView(m_pRenderTargetTexture, NULL, &m_pRenderTargetView);
			m_pRenderTargetTexture->Release();
			ReloadTextures();
		}

		BOOL fullscreenState;
		if (SUCCEEDED(m_pSwapchain->GetFullscreenState(&fullscreenState, nullptr)))
		{
			m_fullscreenState = fullscreenState;
		}
	}
}

void DX11Hook::ReleaseDevices(bool unhook)
{
	g_dx11Hook.m_pRenderTargetTexture->Release();		
	Utility::SafeRelease(m_pRenderTargetTexture);
	g_dx11Hook.m_pRenderTargetView->Release();			
	Utility::SafeRelease(m_pRenderTargetView);
	g_dx11Hook.m_pContext->Release();					
	Utility::SafeRelease(m_pContext);
	g_dx11Hook.m_pDevice->Release();						
	Utility::SafeRelease(m_pDevice);
	g_dx11Hook.m_pSwapchain->Release();					
	Utility::SafeRelease(m_pSwapchain);
	m_stateSaver.release();
	LOG_DEBUG("Unloaded D3DX11 Devices");

	if (unhook)
	{
		g_swapChainVtableCopy[SC_RESIZEBUFFERS] = (uint64_t)g_originalSwapChainResizeBuffers;
		g_swapChainVtableCopy[SC_PRESENT] = (uint64_t)g_originalSwapChainPresent;
		*g_swapChainSlot = g_originalSwapChainVtable;
	}
}

void DX11Hook::Draw()
{
	if (m_pSwapchain)
	{
		CreateTextures();

		std::unique_lock<std::mutex> textures(g_textureLock);
		if (!g_textures.empty())
		{
			m_restoreState = m_stateSaver->SaveCurrentState(m_pContext);
			DrawSprites();

			if (m_restoreState)
                m_stateSaver->RestoreSavedState();
		}
		textures.unlock();

		m_presentCallbacks.Dispatch([this](PresentCallback function)
		{
			m_restoreState = m_stateSaver->SaveCurrentState(m_pContext);
			function(m_pSwapchain);
			if (m_restoreState)
				m_stateSaver->RestoreSavedState();
		});
	}
}

Vector2 DX11Hook::GetResolution()
{
	D3D11_VIEWPORT vp = {};
	UINT nvp = 1;
	m_pContext->RSGetViewports(&nvp, &vp);
	return Vector2(vp.Width, vp.Height);
}

bool DX11Hook::CreateSpriteResources()
{
	m_spriteVertices.Reset();

	ComPtr<ID3DBlob> vertexShader, pixelShader;
	if (!CompileSpriteShaders(&vertexShader, &pixelShader))
		return false;

	static const D3D11_INPUT_ELEMENT_DESC layout[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(SpriteVertex, x), D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(SpriteVertex, u), D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(SpriteVertex, r), D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};

	D3D11_BLEND_DESC blend = {};
	blend.RenderTarget[0].BlendEnable = TRUE;
	blend.RenderTarget[0].SrcBlend = blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_SRC_ALPHA;
	blend.RenderTarget[0].DestBlend = blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
	blend.RenderTarget[0].BlendOp = blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

	D3D11_SAMPLER_DESC sampler = {};
	sampler.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampler.ComparisonFunc = D3D11_COMPARISON_NEVER;
	sampler.MaxLOD = D3D11_FLOAT32_MAX;

	D3D11_RASTERIZER_DESC rasterizer = {};
	rasterizer.FillMode = D3D11_FILL_SOLID;
	rasterizer.CullMode = D3D11_CULL_NONE;
	rasterizer.DepthClipEnable = TRUE;

	const D3D11_DEPTH_STENCIL_DESC depth = {};
	const CD3D11_BUFFER_DESC projectionDesc(sizeof(float[4][4]), D3D11_BIND_CONSTANT_BUFFER);
	const CD3D11_BUFFER_DESC verticesDesc(MaxSprites * 6 * sizeof(SpriteVertex), D3D11_BIND_VERTEX_BUFFER, D3D11_USAGE_DYNAMIC, D3D11_CPU_ACCESS_WRITE);

	HRESULT hr = m_pDevice->CreateVertexShader(vertexShader->GetBufferPointer(), vertexShader->GetBufferSize(), nullptr, &m_spriteVertexShader);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreatePixelShader(pixelShader->GetBufferPointer(), pixelShader->GetBufferSize(), nullptr, &m_spritePixelShader);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateInputLayout(layout, _countof(layout), vertexShader->GetBufferPointer(), vertexShader->GetBufferSize(), &m_spriteLayout);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateBlendState(&blend, &m_spriteBlend);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateSamplerState(&sampler, &m_spriteSampler);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateRasterizerState(&rasterizer, &m_spriteRasterizer);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateDepthStencilState(&depth, &m_spriteDepth);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateBuffer(&projectionDesc, nullptr, &m_spriteProjection);
	if (SUCCEEDED(hr)) hr = m_pDevice->CreateBuffer(&verticesDesc, nullptr, &m_spriteVertices);
	return SUCCEEDED(hr);
}

// Draws the enabled textures over the bound render target in the bound viewport. The vertex buffer is created last, so
// it stands for the whole set of sprite resources.
void DX11Hook::DrawSprites()
{
	const Vector2 resolution = GetResolution();
	D3D11_MAPPED_SUBRESOURCE mapped;
	if (!m_spriteVertices || resolution.x <= 0 || resolution.y <= 0 ||
		FAILED(m_pContext->Map(m_spriteVertices.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
		return;

	const ULONGLONG now = GetTickCount64();
	std::vector<ID3D11ShaderResourceView*> drawn;
	for (auto& t : g_textures)
	{
		OverlayTexture& texture = t.tex;
		if (!texture.bEnabled || drawn.size() >= MaxSprites) continue;

		BuildSpriteQuad(texture, resolution.x, resolution.y, float(texture.width), float(texture.height), static_cast<SpriteVertex*>(mapped.pData) + drawn.size() * 6);
		drawn.push_back(texture.view.Get());
		if (now > texture.disableTime) texture.bEnabled = false;
	}
	m_pContext->Unmap(m_spriteVertices.Get(), 0);

	if (drawn.empty())
		return;

	float projection[4][4];
	BuildSpriteProjection(resolution.x, resolution.y, projection);
	m_pContext->UpdateSubresource(m_spriteProjection.Get(), 0, nullptr, projection, 0, 0);

	const UINT stride = sizeof(SpriteVertex), offset = 0;
	m_pContext->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	m_pContext->IASetInputLayout(m_spriteLayout.Get());
	m_pContext->IASetVertexBuffers(0, 1, m_spriteVertices.GetAddressOf(), &stride, &offset);
	m_pContext->VSSetShader(m_spriteVertexShader.Get(), nullptr, 0);
	m_pContext->VSSetConstantBuffers(0, 1, m_spriteProjection.GetAddressOf());
	m_pContext->PSSetShader(m_spritePixelShader.Get(), nullptr, 0);
	m_pContext->PSSetSamplers(0, 1, m_spriteSampler.GetAddressOf());
	m_pContext->GSSetShader(nullptr, nullptr, 0);
	m_pContext->HSSetShader(nullptr, nullptr, 0);
	m_pContext->DSSetShader(nullptr, nullptr, 0);
	m_pContext->OMSetBlendState(m_spriteBlend.Get(), nullptr, 0xFFFFFFFF);
	m_pContext->OMSetDepthStencilState(m_spriteDepth.Get(), 0);
	m_pContext->RSSetState(m_spriteRasterizer.Get());

	for (UINT i = 0; i < drawn.size(); i++)
	{
		m_pContext->PSSetShaderResources(0, 1, &drawn[i]);
		m_pContext->Draw(6, i * 6);
	}
}

//====================================================================================================================================================================
//Custom Texture loading via WIC

bool DX11Hook::LoadTexture(const std::wstring& path, OverlayTexture& texture)
{
	std::vector<uint8_t> pixels;
	if (!DecodeImage(path, pixels, texture.width, texture.height))
		return false;

	const CD3D11_TEXTURE2D_DESC desc(DXGI_FORMAT_R8G8B8A8_UNORM, texture.width, texture.height, 1, 1, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_IMMUTABLE);
	const D3D11_SUBRESOURCE_DATA data = { pixels.data(), texture.width * 4, 0 };
	ComPtr<ID3D11Texture2D> resource;
	return SUCCEEDED(m_pDevice->CreateTexture2D(&desc, &data, &resource)) &&
		SUCCEEDED(m_pDevice->CreateShaderResourceView(resource.Get(), nullptr, &texture.view));
}

void DX11Hook::CreateTextures()
{
	std::lock_guard<std::mutex> lock(g_textureLock);

	for (const TextureSource& source : g_pendingTextures)
	{
		OverlayTexture t;
		if (LoadTexture(source.name, t))
		{
			RegisteredTexture registered;
			registered.id = source.id;
			registered.tex = t;
			registered.owner = source.owner;
			g_textures.push_back(registered);
			g_textureSources.push_back(source);
		}
		else
		{
			std::string string = Utility::WideToUtf8(source.name);
			LOG_ERROR("Unable to Load Texture %s = %d", string.c_str(), source.id);
		}
	}

	g_pendingTextures.clear();
}

void DX11Hook::ReloadTextures()
{
	std::lock_guard<std::mutex> lock(g_textureLock);

	for (auto it : g_textureSources)
	{
		OverlayTexture t;
		if (LoadTexture(it.name, t))
		{
			RegisteredTexture registered;
			registered.id = it.id;
			registered.tex = t;
			registered.owner = it.owner;
			g_textures.push_back(registered);
		}
		else
		{
			std::string string = Utility::WideToUtf8(it.name);
			LOG_ERROR("Unable to Load Texture %s = %d", string.c_str(), it.id);
		}
	}
}

void DX11Hook::ReleaseModule(HMODULE module)
{
	m_presentCallbacks.ReleaseModule(module);

	std::lock_guard<std::mutex> lock(g_textureLock);
	std::erase_if(g_pendingTextures, [module](const TextureSource& source) { return source.owner == module; });
	std::erase_if(g_textureSources, [module](const TextureSource& source) { return source.owner == module; });
	std::erase_if(g_textures, [module](const RegisteredTexture& texture) { return texture.owner == module; });
}

int DX11Hook::CreateTexture(const char *texFileName, HMODULE owner)
{
	// convert the filename from UTF-8...
	std::string fileNameStr = texFileName;
	std::wstring passedFileName = Utility::Utf8ToWide(fileNameStr);
	std::wstring retFileName = passedFileName;

	// then, try finding the requested file.
	bool found = false;

	// absolute path
	if (passedFileName.size() >= 2 && (passedFileName[1] == L':' || passedFileName[0] == '\\'))
	{
		LOG_PRINT("File found %s", fileNameStr.c_str());
		found = true;
	}

	// not found at all?
	if (!found)
	{
		LOG_ERROR("File not found %s", fileNameStr.c_str());
		return -1;
	}

	std::lock_guard<std::mutex> lock(g_textureLock);
	g_pendingTextures.push_back({ ++g_lastTextureId, retFileName, owner });
	return g_lastTextureId;
}

int DX11Hook::CreateTexture(const void *, int, int, HMODULE)
{
	LOG_ERROR("createTextureFromMemory is available on Direct3D 12 only");
	return -1;
}

bool DX11Hook::UpdateTexture(int, const void *, int, int, HMODULE)
{
	LOG_ERROR("updateTexture is available on Direct3D 12 only");
	return false;
}

void DX11Hook::DrawTexture(int id, int index, int level, int time, float sizeX, float sizeY, float centerX, float centerY, float posX, float posY, float rotation, float screenHeightScaleFactor, float r, float g, float b, float a)
{
	std::lock_guard<std::mutex> lock(g_textureLock);

	for (auto& t : g_textures)
	{
		if (t.id == id)
			t.tex.SetProperties(id, index, level, time, sizeX, sizeY, centerX, centerY, posX, posY, rotation, screenHeightScaleFactor, r, g, b, a);
	}
}

//====================================================================================================================================================================
//State Saver Class

// Construct
StateSaver::StateSaver() :
	m_savedState(false),
	m_featureLevel(D3D_FEATURE_LEVEL_11_0),
	m_pContext(NULL),
	m_primitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED),
	m_pInputLayout(NULL),
	m_pBlendState(NULL),
	m_sampleMask(0xffffffff),
	m_pDepthStencilState(NULL),
	m_stencilRef(0),
	m_pRasterizerState(NULL),
	m_pPSSRV(NULL),
	m_pSamplerState(NULL),
	m_pVS(NULL),
	m_numVSClassInstances(0),
	m_pVSConstantBuffer(NULL),
	m_pGS(NULL),
	m_numGSClassInstances(0),
	m_pGSConstantBuffer(NULL),
	m_pGSSRV(NULL),
	m_pPS(NULL),
	m_numPSClassInstances(0),
	m_pHS(NULL),
	m_numHSClassInstances(0),
	m_pDS(NULL),
	m_numDSClassInstances(0),
	m_pVB(NULL),
	m_vertexStride(0),
	m_vertexOffset(0),
	m_pIndexBuffer(NULL),
	m_indexFormat(DXGI_FORMAT_UNKNOWN),
	m_indexOffset(0)
{
	for (int i = 0; i < 4; ++i)
	{
		m_blendFactor[i] = 0.0f;
	}
	for (int i = 0; i < 256; ++i)
	{
		m_pVSClassInstances[i] = NULL;
		m_pGSClassInstances[i] = NULL;
		m_pPSClassInstances[i] = NULL;
		m_pHSClassInstances[i] = NULL;
		m_pDSClassInstances[i] = NULL;
	}
}

// Destruct
StateSaver::~StateSaver()
{
	ReleaseSavedState();
}

// Save all states that are changed by the font-wrapper when drawing a string
bool StateSaver::SaveCurrentState(ID3D11DeviceContext *pContext)
{
	if (m_savedState) ReleaseSavedState();
	if (pContext == NULL) return false;

	ID3D11Device *pDevice;
	pContext->GetDevice(&pDevice);
	if (pDevice != NULL) 
	{
		m_featureLevel = pDevice->GetFeatureLevel();
		pDevice->Release();
	}

	pContext->AddRef();
	m_pContext = pContext;

	m_pContext->IAGetPrimitiveTopology(&m_primitiveTopology);
	m_pContext->IAGetInputLayout(&m_pInputLayout);

	m_pContext->OMGetBlendState(&m_pBlendState, m_blendFactor, &m_sampleMask);
	m_pContext->OMGetDepthStencilState(&m_pDepthStencilState, &m_stencilRef);

	m_pContext->RSGetState(&m_pRasterizerState);

	m_numVSClassInstances = 256;
	m_pContext->VSGetShader(&m_pVS, m_pVSClassInstances, &m_numVSClassInstances);
	m_pContext->VSGetConstantBuffers(0, 1, &m_pVSConstantBuffer);

	m_numPSClassInstances = 256;
	m_pContext->PSGetShader(&m_pPS, m_pPSClassInstances, &m_numPSClassInstances);
	m_pContext->PSGetShaderResources(0, 1, &m_pPSSRV);
	pContext->PSGetSamplers(0, 1, &m_pSamplerState);

	if (m_featureLevel >= D3D_FEATURE_LEVEL_10_0)
	{
		m_numGSClassInstances = 256;
		m_pContext->GSGetShader(&m_pGS, m_pGSClassInstances, &m_numGSClassInstances);
		m_pContext->GSGetConstantBuffers(0, 1, &m_pGSConstantBuffer);

		m_pContext->GSGetShaderResources(0, 1, &m_pGSSRV);

		if (m_featureLevel >= D3D_FEATURE_LEVEL_11_0)
		{
			m_numHSClassInstances = 256;
			m_pContext->HSGetShader(&m_pHS, m_pHSClassInstances, &m_numHSClassInstances);

			m_numDSClassInstances = 256;
			m_pContext->DSGetShader(&m_pDS, m_pDSClassInstances, &m_numDSClassInstances);
		}
	}

	m_pContext->IAGetVertexBuffers(0, 1, &m_pVB, &m_vertexStride, &m_vertexOffset);

	m_pContext->IAGetIndexBuffer(&m_pIndexBuffer, &m_indexFormat, &m_indexOffset);

	m_savedState = true;

	return true;
}


// Restore state
bool StateSaver::RestoreSavedState()
{
	if (!m_savedState) return false;

	m_pContext->IASetPrimitiveTopology(m_primitiveTopology);
	m_pContext->IASetInputLayout(m_pInputLayout);

	m_pContext->OMSetBlendState(m_pBlendState, m_blendFactor, m_sampleMask);
	m_pContext->OMSetDepthStencilState(m_pDepthStencilState, m_stencilRef);

	m_pContext->RSSetState(m_pRasterizerState);

	m_pContext->VSSetShader(m_pVS, m_pVSClassInstances, m_numVSClassInstances);
	m_pContext->VSSetConstantBuffers(0, 1, &m_pVSConstantBuffer);

	m_pContext->PSSetShader(m_pPS, m_pPSClassInstances, m_numPSClassInstances);
	m_pContext->PSSetShaderResources(0, 1, &m_pPSSRV);
	m_pContext->PSSetSamplers(0, 1, &m_pSamplerState);

	if (m_featureLevel >= D3D_FEATURE_LEVEL_10_0)
	{
		m_pContext->GSSetShader(m_pGS, m_pGSClassInstances, m_numGSClassInstances);
		m_pContext->GSSetConstantBuffers(0, 1, &m_pGSConstantBuffer);

		m_pContext->GSSetShaderResources(0, 1, &m_pGSSRV);

		if (m_featureLevel >= D3D_FEATURE_LEVEL_11_0)
		{
			m_pContext->HSSetShader(m_pHS, m_pHSClassInstances, m_numHSClassInstances);

			m_pContext->DSSetShader(m_pDS, m_pDSClassInstances, m_numDSClassInstances);
		}
	}

	m_pContext->IASetVertexBuffers(0, 1, &m_pVB, &m_vertexStride, &m_vertexOffset);

	m_pContext->IASetIndexBuffer(m_pIndexBuffer, m_indexFormat, m_indexOffset);

	return true;
}


// Release state
void StateSaver::ReleaseSavedState()
{
	m_primitiveTopology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
	Utility::SafeRelease(m_pInputLayout);
	Utility::SafeRelease(m_pBlendState);
	for (int i = 0; i < 4; ++i)
		m_blendFactor[i] = 0.0f;
	m_sampleMask = 0xffffffff;
	Utility::SafeRelease(m_pDepthStencilState);
	m_stencilRef = 0;
	Utility::SafeRelease(m_pRasterizerState);
	Utility::SafeRelease(m_pPSSRV);
	Utility::SafeRelease(m_pSamplerState);
	Utility::SafeRelease(m_pVS);
	for (UINT i = 0; i < m_numVSClassInstances; ++i)
		Utility::SafeRelease(m_pVSClassInstances[i]);
	m_numVSClassInstances = 0;
	Utility::SafeRelease(m_pVSConstantBuffer);
	Utility::SafeRelease(m_pGS);
	for (UINT i = 0; i < m_numGSClassInstances; ++i)
		Utility::SafeRelease(m_pGSClassInstances[i]);
	m_numGSClassInstances = 0;
	Utility::SafeRelease(m_pGSConstantBuffer);
	Utility::SafeRelease(m_pGSSRV);
	Utility::SafeRelease(m_pPS);
	for (UINT i = 0; i < m_numPSClassInstances; ++i)
		Utility::SafeRelease(m_pPSClassInstances[i]);
	m_numPSClassInstances = 0;
	Utility::SafeRelease(m_pHS);
	for (UINT i = 0; i < m_numHSClassInstances; ++i)
		Utility::SafeRelease(m_pHSClassInstances[i]);
	m_numHSClassInstances = 0;
	Utility::SafeRelease(m_pDS);
	for (UINT i = 0; i < m_numDSClassInstances; ++i)
		Utility::SafeRelease(m_pDSClassInstances[i]);
	m_numDSClassInstances = 0;
	Utility::SafeRelease(m_pVB);
	m_vertexStride = 0;
	m_vertexOffset = 0;
	Utility::SafeRelease(m_pIndexBuffer);
	m_indexFormat = DXGI_FORMAT_UNKNOWN;
	m_indexOffset = 0;

	Utility::SafeRelease(m_pContext);
	m_featureLevel = D3D_FEATURE_LEVEL_11_0;

	m_savedState = false;
}
