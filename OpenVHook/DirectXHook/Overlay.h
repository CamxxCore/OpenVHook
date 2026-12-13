#pragma once

#include "..\OpenVHook.h"

typedef void(*PresentCallback)(void *);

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

protected:

	~Overlay() = default;
};
