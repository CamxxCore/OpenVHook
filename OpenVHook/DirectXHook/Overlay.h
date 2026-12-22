#pragma once

#include "..\OpenVHook.h"

#include <d3dcommon.h>

typedef void(*PresentCallback)(void *);

// One corner of a sprite as the overlay shaders take it: position in pixels, texture coordinate, colour.
struct SpriteVertex
{
	float x, y;
	float u, v;
	float r, g, b, a;
};

// Where drawTexture last put a texture: position normalized to the screen, origin normalized to the texture, rotation in
// turns.
struct SpritePlacement
{
	float sizeX = 0, sizeY = 0, centerX = 0, centerY = 0, posX = 0, posY = 0, rotation = 0;
	float heightScale = 1;
	float r = 1, g = 1, b = 1, a = 1;
};

inline constexpr UINT MaxSprites = 2048;

// One textured rectangle of a frame's 2D batch: its edges normalized to the screen, rotated in radians clockwise about its
// centre, and a part of the texture.
struct OverlayQuad
{
	int texture = 0;
	float left = 0, top = 0, right = 0, bottom = 0, rotation = 0;
	float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
	float r = 1, g = 1, b = 1, a = 1;
};

inline constexpr UINT MaxOverlayQuads = 4096;

// Decodes any WIC-supported image to tightly packed RGBA8.
bool DecodeImage( const std::wstring & path, std::vector<uint8_t> & pixels, UINT & width, UINT & height );

// The shaders every overlay draws sprites with: SpriteVertex in, the matrix of BuildSpriteProjection at b0, one texture at
// t0 and its sampler at s0.
bool CompileSpriteShaders( ID3DBlob ** vertexShader, ID3DBlob ** pixelShader );

// Writes the six vertices of a sprite on a screen of the given size.
void BuildSpriteQuad( const SpritePlacement & placement, float screenWidth, float screenHeight, float textureWidth, float textureHeight,
	SpriteVertex * out );

// Writes the six vertices of a 2D batch quad on a screen of the given size.
void BuildOverlayQuad( const OverlayQuad & quad, float screenWidth, float screenHeight, SpriteVertex * out );

// Maps pixels, origin at the top left, to clip space.
void BuildSpriteProjection( float screenWidth, float screenHeight, float projection[4][4] );

// What plugins can do to the title's frame, whichever Direct3D version presents it.
class Overlay
{
public:

	// Hooks the title's presentation; Pending while the title has nothing to hook yet.
	virtual StartupStatus Hook() = 0;

	virtual bool AddCallback( PresentCallback callback ) = 0;
	virtual bool RemoveCallback( PresentCallback callback ) = 0;

	// Drops everything a module registered; call before unloading the module.
	virtual void ReleaseModule( HMODULE module ) = 0;

	virtual int CreateTexture( const char * texFileName, HMODULE owner ) = 0;
	virtual int CreateTexture( const void * rgba, int width, int height, HMODULE owner ) = 0;
	virtual bool UpdateTexture( int id, const void * rgba, int width, int height, HMODULE owner ) = 0;
	virtual void DrawTexture( int id, int index, int level, int time, float sizeX, float sizeY, float centerX, float centerY,
		float posX, float posY, float rotation, float screenHeightScaleFactor, float r, float g, float b, float a ) = 0;

	// Replaces the 2D batch drawn every frame, beneath the sprites, until the next one is submitted or a second passes.
	virtual void SubmitQuads( std::vector<OverlayQuad> quads ) {}

	// False until the title has presented a frame.
	virtual bool GetScreenSize( UINT & width, UINT & height ) const { return false; }

protected:

	~Overlay() = default;
};
