#include "VCompat.h"
#include "ModelKeys.h"
#include "VehicleSearch.h"
#include "..\Utility\Log.h"
#include "..\Utility\Pattern.h"

#include <algorithm>
#include <optional>

using namespace Utility;
using namespace rage::six;

namespace {

	VScriptCompat g_compat;

	// The Grand Theft Auto V natives that create a ped and a vehicle, by the hash SDK/inc/natives.h gives them.
	constexpr uint64_t CreatePedV = 0xD49F9B0955C367DE;
	constexpr uint64_t CreateVehicleV = 0xAF35D0D2583051B0;

	// CREATE_OBJECT and CREATE_OBJECT_NO_OFFSET.
	constexpr uint64_t CreateObjectV = 0x509D5878EB39E842;
	constexpr uint64_t CreateObjectNoOffsetV = 0x9A294B2138ABB884;

	// VI_GET_PED_VITAL, VI_GET_PED_VITAL_MAX and VI_SET_PED_VITAL address one of a ped's six armour slots.
	constexpr uint64_t PedArmourSlotNative = 0x8A0D044446E8FB87;
	constexpr uint64_t PedArmourSlotMaxNative = 0x9B2B5774602469A3;
	constexpr uint64_t SetPedArmourSlotNative = 0xC3357AF4A6E5DEC9;

	constexpr uint64_t DisableControlActionNative = 0xF863094301664992;

	// VI's search of its input action table by hash: lea rdx, [table] at +4, cmp rax, count at +0x18.
	constexpr const char * ActionTableSearch = "85 C9 74 ? 48 8D 15 ? ? ? ? 31 C0 39 0A 74 ? 48 FF C0 48 83 C2 04 48 3D ? ? ? ?";

	constexpr uint64_t VehicleNodeIdNative = 0x58088992BEEB1557;
	constexpr uint64_t VehicleNodePositionNative = 0xDB211E0471728D00;
	constexpr uint64_t GroundZNative = 0x9CE61954D5D63565;

	const NativeMapping * FindBySdkHash( uint64_t hash ) {

		const NativeMapping * const end = g_nativeMappings + g_nativeMappingCount;
		const NativeMapping * found = std::lower_bound( g_nativeMappings, end, hash, []( const NativeMapping & mapping, uint64_t value ) { return mapping.hashV < value; } );
		return found != end && found->hashV == hash ? found : nullptr;
	}

	template<typename Find>
	auto FindInRow( uint64_t hash, Find find ) -> decltype( find( hash ) ) {

		if ( auto found = find( hash ) ) {
			return found;
		}

		// A script built against a later SDK names the native by another hash of the same row.
		if ( const uint64_t * row = NativeInvoker::FindRevisionRow( hash ) ) {
			for ( int i = 0; i < NativeRevisionCount; i++ ) {
				if ( auto found = row[i] ? find( row[i] ) : decltype( find( hash ) ){} ) {
					return found;
				}
			}
		}
		return {};
	}
}

const NativeMapping * VScriptCompat::FindMapping( uint64_t hash ) {

	return FindInRow( hash, FindBySdkHash );
}

VScriptCompat::Composite VScriptCompat::FindComposite( uint64_t hash ) {

	struct CompositeNative {
		uint64_t	hashV;
		Composite	composite;
	};

	static constexpr CompositeNative composites[] = {
		{ 0x9483AF821605B1D8, Composite::GetPedArmour },
		{ 0xCEA04D83135264CC, Composite::SetPedArmour },
		{ 0x5BA652A0CD14DF2F, Composite::AddArmourToPed },
		{ 0x5F4B6931816E599B, Composite::DisableAllControls },
		{ 0xE50E52416CCF948B, Composite::ClosestVehicleNode },
		{ 0x80CA6A8B6C094CC4, Composite::ClosestVehicleNodeWithHeading },
		{ 0xC906A7DAB05C8D2B, Composite::GroundZ },
		{ 0xD53343AA4FB7DD28, Composite::RandomInt },
		{ 0x313CE5879CEB6FCD, Composite::RandomFloat },
		{ 0x00A1CADD00108836, Composite::SetPlayerModel },
	};

	const CompositeNative * found = FindInRow( hash, []( uint64_t candidate ) -> const CompositeNative * {

		const auto match = std::ranges::find( composites, candidate, &CompositeNative::hashV );
		return match != std::end( composites ) ? match : nullptr;
	} );
	return found != nullptr ? found->composite : Composite::None;
}

bool VScriptCompat::IsNative( uint64_t hash, uint64_t sdkHash ) {

	if ( hash == sdkHash ) {
		return true;
	}

	const uint64_t * row = NativeInvoker::FindRevisionRow( hash );
	return row != nullptr && std::find( row, row + NativeRevisionCount, sdkHash ) != row + NativeRevisionCount;
}

NativeHandlerFunction VScriptCompat::Handler( uint64_t hash ) const {

	return reinterpret_cast<NativeHandlerFunction>( m_runtime->Natives().FindHandler( hash ) );
}

void VScriptCompat::Attach( TitleRuntimeVI & runtime ) {

	m_runtime = &runtime;
	VehicleSearch::Install();

	if ( !runtime.Functions().IsBound() ) {
		LOG_WARNING( "CREATE_PED and CREATE_VEHICLE are unavailable" );
	}
}

bool VScriptCompat::BindComposite( Composite composite ) {

	switch ( composite ) {

		case Composite::GetPedArmour:
		case Composite::SetPedArmour:
		case Composite::AddArmourToPed:
			m_armourSlot = Handler( PedArmourSlotNative );
			m_armourSlotMax = Handler( PedArmourSlotMaxNative );
			m_setArmourSlot = Handler( SetPedArmourSlotNative );
			return m_armourSlot && m_armourSlotMax && m_setArmourSlot;

		case Composite::ClosestVehicleNode:
		case Composite::ClosestVehicleNodeWithHeading:
			m_vehicleNodeId = Handler( VehicleNodeIdNative );
			m_vehicleNodePosition = Handler( VehicleNodePositionNative );
			return m_vehicleNodeId && m_vehicleNodePosition;

		case Composite::GroundZ:
			m_groundZ = Handler( GroundZNative );
			return m_groundZ != nullptr;

		case Composite::RandomInt:
		case Composite::RandomFloat:
			return true;

		case Composite::SetPlayerModel:
			return CanSetPlayerModel();

		default:
			break;
	}

	return false;
}

// Asked only for hashes Grand Theft Auto VI has no handler for, which are taken for Grand Theft Auto V natives.
const void * VScriptCompat::Resolve( uint64_t hash, void *& handler ) {

	if ( m_runtime == nullptr ) {
		return nullptr;
	}

	Native native = {};

	// A host can still be mapping the title's code when the runtime attaches; the script functions are looked for
	// again when the first native that needs them is resolved.
	if ( !m_runtime->Functions().IsBound() && ( IsNative( hash, CreatePedV ) || IsNative( hash, CreateVehicleV ) || IsNative( hash, CreateObjectV )
		|| IsNative( hash, CreateObjectNoOffsetV ) || FindComposite( hash ) == Composite::SetPlayerModel ) ) {
		if ( m_runtime->Functions().Bind() ) {
			LOG_PRINT( "Script functions found on a later look; CREATE_PED and CREATE_VEHICLE are available" );
		}
	}

	const ScreenDraw::Native screen = FindInRow( hash, []( uint64_t candidate ) {
		const ScreenDraw::Native found = ScreenDraw::Find( candidate );
		return found != ScreenDraw::Native::None ? std::optional( found ) : std::nullopt;
	} ).value_or( ScreenDraw::Native::None );

	if ( screen != ScreenDraw::Native::None ) {
		native.kind = Kind::Screen;
		native.screen = screen;
	} else if ( m_runtime->Functions().IsBound() && IsNative( hash, CreatePedV ) ) {
		native.kind = Kind::CreatePed;
	} else if ( m_runtime->Functions().IsBound() && IsNative( hash, CreateVehicleV ) ) {
		native.kind = Kind::CreateVehicle;
	} else if ( m_runtime->Functions().IsBound() && ( IsNative( hash, CreateObjectV ) || IsNative( hash, CreateObjectNoOffsetV ) ) ) {
		native.kind = Kind::CreateObject;
	} else if ( const Composite composite = FindComposite( hash ); composite == Composite::DisableAllControls ) {
		if ( m_actions == nullptr ) {
			if ( const uint8_t * search = Utility::FindOptionalPattern<uint8_t>( "inputActionTableSearch", ActionTableSearch ) ) {
				m_actions = reinterpret_cast<const uint32_t *>( search + 11 + *reinterpret_cast<const int32_t *>( search + 7 ) );
				m_actionCount = *reinterpret_cast<const uint32_t *>( search + 26 );
			}
		}
		m_disableAction = Handler( DisableControlActionNative );
		if ( m_actions == nullptr || m_disableAction == nullptr ) {
			LOG_WARNING( "Native %llX needs VI's input action table and DISABLE_CONTROL_ACTION, which this build lacks; calls do nothing", hash );
			return nullptr;
		}
		LOG_DEBUG( "DISABLE_ALL_CONTROL_ACTIONS disables each of %u VI input actions", m_actionCount );
		native.kind = Kind::Composite;
		native.composite = composite;
		handler = reinterpret_cast<void *>( m_disableAction );
	} else if ( composite != Composite::None ) {
		if ( !BindComposite( composite ) ) {
			LOG_WARNING( "Native %llX is composed of natives this build lacks; calls return zero", hash );
			return nullptr;
		}
		native.kind = Kind::Composite;
		native.composite = composite;
	} else {
		const NativeMapping * mapping = FindMapping( hash );
		const FixedAnswers::Answer fixed = mapping != nullptr ? FixedAnswers::Answer::None : FindInRow( hash, []( uint64_t candidate ) {
			const FixedAnswers::Answer found = FixedAnswers::Find( candidate );
			return found != FixedAnswers::Answer::None ? std::optional( found ) : std::nullopt;
		} ).value_or( FixedAnswers::Answer::None );

		if ( fixed != FixedAnswers::Answer::None ) {
			native.kind = Kind::Fixed;
			native.fixed = fixed;
			return &m_natives.insert_or_assign( hash, native ).first->second;
		}

		if ( mapping == nullptr ) {
			LOG_WARNING( "Native %llX is not in this build and maps to no native of it; calls return zero", hash );
			return nullptr;
		}

		native.handler = Handler( mapping->hashVI );
		if ( native.handler == nullptr ) {
			LOG_WARNING( "Native %llX maps to %llX, which this build lacks; calls return zero", hash, mapping->hashVI );
			return nullptr;
		}

		LOG_DEBUG( "Grand Theft Auto V native %llX is called as %llX", hash, mapping->hashVI );
		native.kind = Kind::Mapped;
		native.mapping = mapping;
		handler = reinterpret_cast<void *>( native.handler );
	}

	return &m_natives.insert_or_assign( hash, native ).first->second;
}

uint64_t * VScriptCompat::Invoke( const void * resolved, NativeContext & context ) {

	const Native & native = *static_cast<const Native *>( resolved );

	switch ( native.kind ) {
		case Kind::Mapped:			return InvokeMapped( native, context );
		case Kind::Composite:		return InvokeComposite( native.composite, context );
		case Kind::CreatePed:		return InvokeCreation( EntityKind::Ped, context );
		case Kind::CreateVehicle:	return InvokeCreation( EntityKind::Vehicle, context );
		case Kind::CreateObject:	return InvokeCreation( EntityKind::Object, context );
		case Kind::Screen:			return m_screen.Invoke( native.screen, context );
		case Kind::Fixed:			return FixedAnswers::Invoke( native.fixed, context );
	}

	context.ClearResult();
	return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
}

void VScriptCompat::OnScriptTicked( const void * script, bool ran ) {

	if ( m_runtime != nullptr ) {
		m_screen.EndTick( script, ran );
		if ( ran ) {
			m_devices.EndTick( script );
		}
	}
}

uint8_t * VScriptCompat::FindEntity( int handle ) {

	return m_runtime != nullptr ? m_runtime->ResolveEntity( GetReference( handle ) ) : nullptr;
}

int VScriptCompat::FindHandle( uint8_t * entity ) {

	return m_runtime != nullptr ? GetHandle( m_runtime->ReferenceFor( entity ) ) : 0;
}

int VScriptCompat::GetEntities( EntityKind kind, int * handles, int maxHandles ) {

	if ( m_runtime == nullptr || maxHandles <= 0 ) {
		return 0;
	}

	std::vector<uint8_t *> entities;
	m_runtime->VisitEntities( kind, []( uint8_t * entity, void * context ) {
		static_cast<std::vector<uint8_t *> *>( context )->push_back( entity );
		return true;
	}, &entities );

	// Every handle takes one of the title's references, so the nearest entities come first when not all can have one.
	const uint8_t * player = entities.size() > m_runtime->SpareReferences( kind ) ? m_runtime->ResolveEntity( GetPlayerPed( 0 ) ) : nullptr;
	if ( player != nullptr ) {
		const EntityPosition center = m_runtime->PositionOf( player );
		const auto distance = [&]( const uint8_t * entity ) {
			const EntityPosition position = m_runtime->PositionOf( entity );
			const float x = position.x - center.x, y = position.y - center.y, z = position.z - center.z;
			return x * x + y * y + z * z;
		};
		std::ranges::sort( entities, {}, distance );
	}

	int count = 0;
	for ( uint8_t * entity : entities ) {
		if ( count == maxHandles ) {
			break;
		}
		const int handle = FindHandle( entity );
		if ( handle != 0 ) {
			handles[count++] = handle;
		}
	}
	return count;
}

int VScriptCompat::GetHandle( const EntityReference & reference ) {

	if ( reference.lo == 0 && reference.hi == 0 ) {
		return 0;
	}

	auto known = m_handles.find( { reference.lo, reference.hi } );
	if ( known != m_handles.end() ) {
		return known->second;
	}

	m_references.push_back( reference );
	const int handle = static_cast<int>( m_references.size() );
	m_handles.emplace( std::make_pair( reference.lo, reference.hi ), handle );
	return handle;
}

EntityReference VScriptCompat::GetReference( int handle ) const {

	if ( handle <= 0 || static_cast<size_t>( handle ) > m_references.size() ) {
		return {};
	}
	return m_references[handle - 1];
}

uint32_t VScriptCompat::NarrowHash( uint64_t hash ) {

	if ( const uint32_t nameHash = ModelKeys::FindNameHash( hash ) ) {
		return nameHash;
	}

	const uint32_t narrow = static_cast<uint32_t>( hash );
	if ( hash >> 32 ) {
		m_wideHashes[narrow] = hash;
	}
	return narrow;
}

uint64_t VScriptCompat::WidenHash( uint32_t hash ) const {

	auto known = m_wideHashes.find( hash );
	if ( known != m_wideHashes.end() ) {
		return known->second;
	}

	const uint64_t modelKey = ModelKeys::FindKey( hash );
	return modelKey != 0 ? modelKey : hash;
}
