#pragma once

#include "NativeInvoker.h"
#include "Pools.h"
#include "ScriptFunctions.h"

struct EntityPosition {
	float	x, y, z;
};

// What the VI script runtime offers an extension.
class TitleRuntimeVI {
public:

	virtual NativeInvoker &				Natives() = 0;
	virtual ScriptFunctions &			Functions() = 0;

	// Null for the null reference, a stale one, or one that names no entity.
	virtual uint8_t *					ResolveEntity( const rage::six::EntityReference & reference ) = 0;

	// The entity's reference, made the first time one is asked for; the null reference when the title can spare none.
	virtual rage::six::EntityReference	ReferenceFor( uint8_t * entity ) = 0;

	// How many more entities of the kind can be given a reference. The title stops on running out of them.
	virtual uint32_t					SpareReferences( EntityKind kind ) const = 0;

	virtual EntityPosition				PositionOf( const uint8_t * entity ) const = 0;

	// Calls visit with each live entity of the kind the title can list, until it returns false.
	virtual void						VisitEntities( EntityKind kind, bool ( *visit )( uint8_t * entity, void * context ), void * context ) = 0;

	// The calling plugin script's host task and the VM it runs on; null outside a plugin script.
	virtual ScriptHostTask *			CurrentTask( rage::six::ActiveThreadHolder *& vm ) = 0;

protected:

	~TitleRuntimeVI() = default;
};

// Extends the VI script hook with natives the title lacks and with the 32-bit entity handles the SDK's entity calls
// exchange. The one linked into the build registers itself on construction.
class ScriptExtension : public NativeExtension {
public:

	// Null when none is linked in.
	static ScriptExtension *			Installed() { return Registered(); }

	virtual void						Attach( TitleRuntimeVI & runtime ) = 0;

	virtual uint8_t *					FindEntity( int handle ) = 0;
	virtual int							FindHandle( uint8_t * entity ) = 0;
	virtual int							GetEntities( EntityKind kind, int * handles, int maxHandles ) = 0;

	// After each tick of a plugin script; ran is false when the script slept through it.
	virtual void						OnScriptTicked( const void * script, bool ran ) {}

protected:

	ScriptExtension() { Registered() = this; }
	~ScriptExtension() = default;

private:

	static ScriptExtension *&			Registered() {

		static ScriptExtension * extension = nullptr;
		return extension;
	}
};
