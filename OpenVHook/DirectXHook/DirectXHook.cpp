#include "DirectXHook.h"

#include <Windows.h>
#include <stdio.h>

#include "..\Utility\Pattern.h"
#include "..\Utility\General.h"
#include "..\Scripting\ScriptEngine.h"

using namespace Utility;

DX11Hook g_d3d11Hook;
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
	if (!g_d3d11Hook.m_isResizing)
	{
		if (g_d3d11Hook.m_pSwapchain == nullptr)
		{
			g_d3d11Hook.m_pSwapchain = chain;
			g_d3d11Hook.InitializeDevices();
		}
		else
		{
			BOOL fullscreenState;
			if (SUCCEEDED(chain->GetFullscreenState(&fullscreenState, nullptr)))
			{
				if (fullscreenState != g_d3d11Hook.m_fullscreenState)
				{
					g_d3d11Hook.m_isResizing = true;

					g_d3d11Hook.ReleaseDevices(false);
					
					g_d3d11Hook.m_fullscreenState = fullscreenState;
					
					g_originalSwapChainPresent(chain, syncInterval, flags);
					
					g_d3d11Hook.m_isResizing = false;
				}
				
			}
			
			g_d3d11Hook.Draw();
		}
	}

	return g_originalSwapChainPresent(chain, syncInterval, flags);
}

// IDXGISwapChain::ResizeBuffers
SwapChainResizeBuffersFunction g_originalSwapChainResizeBuffers = nullptr;
HRESULT WINAPI HookSwapChainResizeBuffers(IDXGISwapChain* chain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
	g_d3d11Hook.m_isResizing = true;

	g_d3d11Hook.ReleaseDevices(false);

	g_originalSwapChainResizeBuffers(chain, BufferCount, Width, Height, NewFormat, SwapChainFlags);

	g_d3d11Hook.m_isResizing = false;

	return HRESULT();

	return g_originalSwapChainResizeBuffers(chain, BufferCount, Width, Height, NewFormat, SwapChainFlags);
}

//====================================================================================================================================================================
//Ensure SwapChain Vtable and perform function hooks

bool DX11Hook::InitializeHooks()
{
	static bool swapChainHooked = false;
	uint64_t** (*getSwapChain)() = nullptr;

	while (!swapChainHooked) {
		if (!getSwapChain) {
			getSwapChain = (uint64_t**(*)())pattern("48 8B 05 ? ? ? ? C3 48 8B C1 8D 4A 0E").count(1).get(0).get<void*>(0);
		}
		if (getSwapChain) {
			g_swapChainSlot = getSwapChain();
			if (g_swapChainSlot && *g_swapChainSlot) {
				g_originalSwapChainVtable = *g_swapChainSlot;
				LOG_DEBUG("INIT: IDXGISwapChain 0x%016llX	Present:(0x%016llX)", g_originalSwapChainVtable, g_originalSwapChainVtable[SC_PRESENT]);
				g_originalSwapChainPresent = (SwapChainPresentFunction)g_originalSwapChainVtable[SC_PRESENT];
				g_originalSwapChainResizeBuffers = (SwapChainResizeBuffersFunction)g_originalSwapChainVtable[SC_RESIZEBUFFERS];
				
				// detected
				// swapChainVT[SC_PRESENT] = (uint64_t)HookSwapChainPresent;
				// swapChainVT[SC_RESIZEBUFFERS] = (uint64_t)HookSwapChainResizeBuffers;

				// bypass: copy VT, replace VT
				memcpy(g_swapChainVtableCopy, g_originalSwapChainVtable, sizeof(g_swapChainVtableCopy));
				*g_swapChainSlot = g_swapChainVtableCopy;
				g_swapChainVtableCopy[SC_PRESENT] = (uint64_t)HookSwapChainPresent;
				g_swapChainVtableCopy[SC_RESIZEBUFFERS] = (uint64_t)HookSwapChainResizeBuffers;
				LOG_DEBUG("INIT: IDXGISwapChain set");
				swapChainHooked = true;
				break;
			}
		}
		Sleep(1000);
	}
	return true;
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

			m_pCommonState.reset(new CommonStates(m_pDevice));
			m_pSpriteBatch.reset(new SpriteBatch(m_pContext));
			m_pBatch.reset(new PrimitiveBatch<VertexPositionColor>(m_pContext));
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
	g_d3d11Hook.m_pRenderTargetTexture->Release();		
	Utility::SafeRelease(m_pRenderTargetTexture);
	g_d3d11Hook.m_pRenderTargetView->Release();			
	Utility::SafeRelease(m_pRenderTargetView);
	g_d3d11Hook.m_pContext->Release();					
	Utility::SafeRelease(m_pContext);
	g_d3d11Hook.m_pDevice->Release();						
	Utility::SafeRelease(m_pDevice);
	g_d3d11Hook.m_pSwapchain->Release();					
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
			m_pSpriteBatch->Begin(SpriteSortMode::SpriteSortMode_BackToFront, m_pCommonState->NonPremultiplied());
			m_restoreState = m_stateSaver->SaveCurrentState(m_pContext);
			m_pBatch->Begin();

			const Vector2 resolution = GetResolution();
			for (auto& t : g_textures) 
			{
                if (t.tex.bEnabled) t.tex.Draw(*m_pSpriteBatch, resolution);
            }

			m_pBatch->End();
			m_pSpriteBatch->End();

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
	D3D11_VIEWPORT vp;
	UINT nvp = 1;
	m_pContext->RSGetViewports(&nvp, &vp);
	return Vector2(vp.Width, vp.Height);
}

//====================================================================================================================================================================
//Custom Texture loading via WIC

void DX11Hook::CreateTextures()
{
	std::lock_guard<std::mutex> lock(g_textureLock);

	for (const TextureSource& source : g_pendingTextures)
	{
		OverlayTexture t;
		if (SUCCEEDED(CreateWICTextureFromFile(m_pDevice, source.name.c_str(), t.resource.GetAddressOf(), t.view.GetAddressOf(), 0)))
		{
			t.resource.As(&t.texture);
			t.texture->GetDesc(&t.desc);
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
		if (SUCCEEDED(CreateWICTextureFromFile(m_pDevice, it.name.c_str(), t.resource.GetAddressOf(), t.view.GetAddressOf(), 0)))
		{
			t.resource.As(&t.texture);
			t.texture->GetDesc(&t.desc);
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
