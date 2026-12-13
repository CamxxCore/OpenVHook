// Isolated offline gameplay test. Spawn copies of loaded models and delete only the returned entities.
#include "../SDK/inc/natives.h"
#include <cstdio>
#include <string>

static HMODULE module;

static void Report( const char * stage, int id, Hash model, bool ok ) {
	wchar_t path[MAX_PATH];
	const DWORD length = GetModuleFileNameW( module, path, MAX_PATH );
	if ( !length || length >= MAX_PATH ) return;
	FILE * file = nullptr;
	if ( !_wfopen_s( &file, ( std::wstring( path ) + L".log" ).c_str(), L"a" ) ) {
		fprintf( file, "pid=%lu time=%llu %s id=%d model=%08X ok=%d\n", GetCurrentProcessId(), GetTickCount64(), stage, id, model, ok );
		fclose( file );
	}
}

static void Test() {
	Report( "start", 0, 0, true );
	Ped player = 0;
	for ( int i = 0; i < 180 && !player; ++i ) {
		scriptWait( 500 );
		player = PLAYER::PLAYER_PED_ID();
		if ( player && !ENTITY::DOES_ENTITY_EXIST( player ) ) player = 0;
	}
	if ( !player ) return Report( "no-player", 0, 0, false );
	scriptWait( 2500 );
	const auto origin = ENTITY::GET_ENTITY_COORDS( player, true );
	const float heading = ENTITY::GET_ENTITY_HEADING( player );
	bool pedOk = false, vehicleOk = false;
	Hash model = ENTITY::GET_ENTITY_MODEL( player );
	Report( "ped-source", player, model, model != 0 );
	if ( model ) {
		Ped ped = PED::CREATE_PED( 4, model, origin.x + 3, origin.y, origin.z, heading, false, false );
		pedOk = ped && ped != player && ENTITY::DOES_ENTITY_EXIST( ped ) && ENTITY::IS_ENTITY_A_PED( ped ) && ENTITY::GET_ENTITY_MODEL( ped ) == model;
		Report( "ped", ped, model, pedOk );
		if ( pedOk ) PED::DELETE_PED( &ped );
	}
	Vehicle source = PED::GET_VEHICLE_PED_IS_USING( player );
	for ( int flags : { 70, 0, 127 } ) {
		if ( source ) break;
		source = VEHICLE::GET_CLOSEST_VEHICLE( origin.x, origin.y, origin.z, 150.0f, 0, flags );
	}
	model = source ? ENTITY::GET_ENTITY_MODEL( source ) : 0;
	Report( "vehicle-source", source, model, model != 0 );
	if ( model ) {
		Vehicle vehicle = VEHICLE::CREATE_VEHICLE( model, origin.x - 6, origin.y, origin.z, heading, false, false );
		vehicleOk = vehicle && vehicle != source && ENTITY::DOES_ENTITY_EXIST( vehicle ) && ENTITY::IS_ENTITY_A_VEHICLE( vehicle ) && ENTITY::GET_ENTITY_MODEL( vehicle ) == model;
		Report( "vehicle", vehicle, model, vehicleOk );
		if ( vehicleOk ) VEHICLE::DELETE_VEHICLE( &vehicle );
	}
	Report( "end", 0, 0, pedOk && vehicleOk );
}

BOOL APIENTRY DllMain( HMODULE plugin, DWORD reason, LPVOID ) {
	if ( reason == DLL_PROCESS_ATTACH ) {
		module = plugin;
		scriptRegister( plugin, Test );
	} else if ( reason == DLL_PROCESS_DETACH ) {
		scriptUnregister( plugin );
	}
	return TRUE;
}
