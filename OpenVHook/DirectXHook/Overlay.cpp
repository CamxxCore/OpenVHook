#include "Overlay.h"

#include "..\Utility\Log.h"

#include <d3dcompiler.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <cmath>

#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "windowscodecs.lib")

using namespace Utility;
using Microsoft::WRL::ComPtr;

namespace {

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
}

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

bool CompileSpriteShaders( ID3DBlob ** vertexShader, ID3DBlob ** pixelShader ) {

	ComPtr<ID3DBlob> errors;
	if ( FAILED( D3DCompile( VertexShaderSource, sizeof( VertexShaderSource ) - 1, nullptr, nullptr, nullptr, "main", "vs_5_0", 0, 0, vertexShader, &errors ) ) ||
		FAILED( D3DCompile( PixelShaderSource, sizeof( PixelShaderSource ) - 1, nullptr, nullptr, nullptr, "main", "ps_5_0", 0, 0, pixelShader, &errors ) ) ) {
		LOG_ERROR( "Overlay: shader compilation failed: %s", errors ? static_cast<const char *>( errors->GetBufferPointer() ) : "d3dcompiler unavailable" );
		return false;
	}
	return true;
}

// The texture keeps its aspect: one uniform scale, taken from the axis on which the screen is larger relative to the texture.
void BuildSpriteQuad( const SpritePlacement & placement, float screenWidth, float screenHeight, float textureWidth, float textureHeight,
	SpriteVertex * out ) {

	const float ratioX = screenWidth / textureWidth, ratioY = screenHeight / textureHeight;
	const float scale = ratioX > ratioY ? ratioX * placement.sizeX * 2.0f : ( ratioY > ratioX ? ratioY * placement.sizeY * 2.0f : 1.0f );
	const float angle = placement.rotation * 2.0f * 3.14159265f;
	const float c = std::cos( angle ), s = std::sin( angle );
	const float originX = placement.centerX * textureWidth, originY = placement.centerY * textureHeight;
	const float px = placement.posX * screenWidth, py = placement.posY * screenHeight;

	const float corners[4][4] = { { 0, 0, 0, 0 }, { textureWidth, 0, 1, 0 }, { 0, textureHeight, 0, 1 }, { textureWidth, textureHeight, 1, 1 } };
	SpriteVertex quad[4];
	for ( int i = 0; i < 4; i++ ) {
		const float lx = ( corners[i][0] - originX ) * scale;
		const float ly = ( corners[i][1] - originY ) * scale;
		quad[i] = { px + lx * c - ly * s, py + lx * s + ly * c, corners[i][2], corners[i][3], placement.r, placement.g, placement.b, placement.a };
	}

	out[0] = quad[0]; out[1] = quad[1]; out[2] = quad[2];
	out[3] = quad[2]; out[4] = quad[1]; out[5] = quad[3];
}

void BuildSpriteProjection( float screenWidth, float screenHeight, float projection[4][4] ) {

	const float L = 0.0f, R = screenWidth, T = 0.0f, B = screenHeight;
	const float matrix[4][4] = {
		{ 2.0f / ( R - L ), 0.0f, 0.0f, 0.0f },
		{ 0.0f, 2.0f / ( T - B ), 0.0f, 0.0f },
		{ 0.0f, 0.0f, 0.5f, 0.0f },
		{ ( R + L ) / ( L - R ), ( T + B ) / ( B - T ), 0.5f, 1.0f },
	};
	memcpy( projection, matrix, sizeof( matrix ) );
}
