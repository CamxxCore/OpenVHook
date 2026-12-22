#pragma once

#include "NativeMappings.h"
#include "DeviceControls.h"
#include "FixedAnswers.h"
#include "ScreenDraw.h"
#include "..\Scripting\ScriptExtension.h"

#include <map>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Runs plugins built against the Grand Theft Auto V SDK on Grand Theft Auto VI: their natives that VI lacks are mapped,
// composed or emulated over VI's, and their 32-bit entity handles and hashes stand for VI's two-slot references and
// 64-bit hashes.
class VScriptCompat final : public ScriptExtension {
public:

	const void *	Resolve( uint64_t hash, void *& handler ) override;
	uint64_t *		Invoke( const void * native, NativeContext & context ) override;

	void			Attach( TitleRuntimeVI & runtime ) override;

	uint8_t *		FindEntity( int handle ) override;
	int				FindHandle( uint8_t * entity ) override;
	int				GetEntities( EntityKind kind, int * handles, int maxHandles ) override;

	void			OnScriptTicked( const void * script, bool ran ) override;

	// Null for a hash that is no Grand Theft Auto V native or has no Grand Theft Auto VI counterpart. Any revision of
	// a native's hash finds it.
	static const NativeMapping *	FindMapping( uint64_t hash );

private:

	friend struct ScriptHostTests;

	using EntityReference = rage::six::EntityReference;

	// A Grand Theft Auto V native whose state Grand Theft Auto VI spreads over the entries of one native, so the call
	// is composed of several calls to it.
	enum class Composite : uint8_t {
		None,
		GetPedArmour,		// GET_PED_ARMOUR: the sum of the ped's armour slots
		SetPedArmour,		// SET_PED_ARMOUR: the amount spread over the armour slots, each up to its maximum
		AddArmourToPed,		// ADD_ARMOUR_TO_PED: SET_PED_ARMOUR to the current sum plus the amount
		DisableAllControls,	// DISABLE_ALL_CONTROL_ACTIONS: DISABLE_CONTROL_ACTION for every action VI registers
		ClosestVehicleNode,	// GET_NTH_CLOSEST_VEHICLE_NODE: the node's id, then its position
		ClosestVehicleNodeWithHeading,	// GET_NTH_CLOSEST_VEHICLE_NODE_WITH_HEADING: the same, with the id's heading and lanes
		GroundZ,			// GET_GROUND_Z_FOR_3D_COORD: the ground height of GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD
		RandomInt,			// GET_RANDOM_INT_IN_RANGE: no counterpart, drawn here
		RandomFloat,		// GET_RANDOM_FLOAT_IN_RANGE: no counterpart, drawn here
		SetPlayerModel,		// SET_PLAYER_MODEL: the player moved to a new ped of the model
	};

	enum class Kind : uint8_t { Mapped, Composite, CreatePed, CreateVehicle, CreateObject, Screen, Fixed };

	struct Native {
		Kind						kind;
		Composite					composite = Composite::None;
		ScreenDraw::Native			screen = ScreenDraw::Native::None;
		FixedAnswers::Answer		fixed = FixedAnswers::Answer::None;
		const NativeMapping *		mapping = nullptr;
		rage::six::NativeHandlerFunction	handler = nullptr;
	};

	static Composite		FindComposite( uint64_t hash );

	// Whether the native the hash names in any revision is the one SDK/inc/natives.h gives that hash.
	static bool				IsNative( uint64_t hash, uint64_t sdkHash );

	rage::six::NativeHandlerFunction	Handler( uint64_t hash ) const;

	// Calls the handler on the arguments the script pushed and leaves the results in the context laid out as the
	// Grand Theft Auto V native returns them.
	uint64_t *				InvokeMapped( const Native & native, NativeContext & context );
	uint64_t *				InvokeComposite( Composite composite, NativeContext & context );
	uint64_t *				InvokeWorld( Composite composite, NativeContext & context );

	// Finds the natives the composite calls; false when the build lacks one.
	bool					BindComposite( Composite composite );
	uint64_t *				InvokeCreation( EntityKind kind, NativeContext & context );

	bool					CanSetPlayerModel() const;
	uint64_t *				InvokeSetPlayerModel( NativeContext & context );

	// Deletes a ped that stopped being the player, or hides it when the game refuses to.
	void					RetirePed( EntityReference ped );

	// Takes a hidden ped of the model off the list and shows it again; the null reference when there is none.
	EntityReference			RestorePed( uint64_t model );

	uint64_t				SubstituteModel( EntityKind kind, uint64_t model );

	// The handle of the entity made, 0 when none was.
	int						CreateEntity( EntityKind kind, uint64_t model, uint64_t positionXY, uint64_t positionZ, uint64_t heading );

	// The null reference when the engine has no ped for the index.
	EntityReference			GetPlayerPed( uint64_t player ) const;

	// 0 for the null reference; a reference keeps its handle for the life of the process.
	int						GetHandle( const EntityReference & reference );

	// The null reference for a handle that was never given out.
	EntityReference			GetReference( int handle ) const;

	uint32_t				NarrowHash( uint64_t hash );
	uint64_t				WidenHash( uint32_t hash ) const;

	TitleRuntimeVI *								m_runtime = nullptr;

	// VI_GET_PED_VITAL, VI_GET_PED_VITAL_MAX and VI_SET_PED_VITAL, which the armour composites call; found when the first
	// composite is resolved.
	// VI's DISABLE_CONTROL_ACTION and its table of every registered input action, which DISABLE_ALL_CONTROL_ACTIONS
	// walks: VI's own DISABLE_ALL_CONTROL_ACTIONS disables the inputs bound to one action, not every action.
	rage::six::NativeHandlerFunction				m_disableAction = nullptr;
	const uint32_t *								m_actions = nullptr;
	uint32_t										m_actionCount = 0;

	rage::six::NativeHandlerFunction				m_armourSlot = nullptr;
	rage::six::NativeHandlerFunction				m_armourSlotMax = nullptr;
	rage::six::NativeHandlerFunction				m_setArmourSlot = nullptr;

	// GET_NTH_CLOSEST_VEHICLE_NODE_ID_WITH_HEADING, GET_VEHICLE_NODE_POSITION and GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD.
	rage::six::NativeHandlerFunction				m_vehicleNodeId = nullptr;
	rage::six::NativeHandlerFunction				m_vehicleNodePosition = nullptr;
	rage::six::NativeHandlerFunction				m_groundZ = nullptr;

	std::unordered_map<uint64_t, Native>			m_natives;

	std::vector<EntityReference>					m_references;
	std::map<std::pair<uint64_t, uint64_t>, int>	m_handles;
	std::unordered_map<uint32_t, uint64_t>			m_wideHashes;

	// Peds the game never deletes, such as the story's own characters, hidden while the player uses another model.
	std::vector<EntityReference>					m_hiddenPeds;

	// The models already reported as replaced.
	std::unordered_set<uint64_t>					m_substitutedModels;

	ScreenDraw										m_screen;
	DeviceControls									m_devices;
};
