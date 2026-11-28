// Native trainer for Grand Theft Auto VI on OpenVHook, modelled on the ScriptHookV NativeTrainer sample: a keyboard-driven
// menu drawn with the loader's texture API whose actions and toggles call natives on the game script thread.
// F4 toggles the menu; Up/Down or Numpad 8/2 move; Enter or Numpad 5 select; Backspace or Numpad 0 go back.
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "natives.h"

static HMODULE g_module;
static FILE * g_log;

static void Log( const char * format, ... ) {

	if ( !g_log ) return;

	SYSTEMTIME t;
	GetLocalTime( &t );
	fprintf( g_log, "%02d:%02d:%02d.%03d ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds );

	va_list args;
	va_start( args, format );
	vfprintf( g_log, format, args );
	va_end( args );

	fputc( '\n', g_log );
	fflush( g_log );
}

// Rendered menu panels live outside the plugin folder so the plugin folder only holds the ASI and its log.
static std::string TextureFolder() {

	char temp[MAX_PATH];
	GetTempPathA( MAX_PATH, temp );
	return std::string( temp ) + "native-trainer-vi";
}

// Keyboard state in the shape of the ScriptHookV sample: the last event per key, read as "just released".
struct KeyState { ULONGLONG time; bool isUpNow; };
static KeyState g_keys[256];

static void OnKey( DWORD key, WORD, BYTE, BOOL, BOOL, BOOL, BOOL isUpNow ) {

	if ( key < 256 ) {
		g_keys[key].time = GetTickCount64();
		g_keys[key].isUpNow = isUpNow != FALSE;
	}
}

static bool KeyJustUp( DWORD key ) {

	KeyState & state = g_keys[key];
	const bool up = state.isUpNow && GetTickCount64() < state.time + 150;
	if ( up ) state = {};
	return up;
}

// Toggles are read by the per-tick feature update; an item's toggle index selects its ON/OFF marker.
enum Feature {
	FeaturePlayerNeverWanted, FeaturePlayerInvincible, FeaturePlayerPoliceIgnored,
	FeatureWeaponNoReload,
	FeatureVehicleInvincible,
	FeatureWorldMoonGravity, FeatureWorldRandomCops, FeatureWorldRandomTrains, FeatureWorldRandomBoats,
	FeatureTimePaused, FeatureTimeSynced,
	FeatureWeatherWind,
	FeatureCount
};

static std::atomic<bool> g_features[FeatureCount];
static bool g_featuresApplied[FeatureCount];

enum class Action {
	None, OpenPage, Toggle,
	Heal, ClearWanted, ShowInfo,
	TeleportForward, TeleportUp, SavePosition, ReturnToSaved,
	FixVehicle, BoostVehicle,
	KillNearbyPeds, DestroyNearbyVehicles,
	HourForward, HourBack,
	ClearWeather,
	NextRadioTrack,
};

struct Item { std::string label; Action action; int target; int markers[2] = {}; };
struct Page { std::string title; std::vector<Item> items; std::vector<int> panels; int selected = 0; };

static std::vector<Page> g_pages;
static std::mutex g_menuLock;
static bool g_menuVisible = false;
static int g_page = 0;
static std::vector<int> g_pageStack;
static std::atomic<int> g_pendingAction{ static_cast<int>( Action::None ) };

static const char * kStatusLabels[] = { "ready", "done", "failed", "not in a vehicle", "no player ped" };
enum Status { StatusReady, StatusDone, StatusFailed, StatusNoVehicle, StatusNoPlayer, StatusCount };
static int g_statusTextures[StatusCount];
static std::atomic<int> g_status{ StatusReady };

static void BuildMenu() {

	g_pages = {
		{ "NATIVE TRAINER", {
			{ "Player", Action::OpenPage, 1 },
			{ "Teleport", Action::OpenPage, 2 },
			{ "Weapon", Action::OpenPage, 3 },
			{ "Vehicle", Action::OpenPage, 4 },
			{ "World", Action::OpenPage, 5 },
			{ "Time", Action::OpenPage, 6 },
			{ "Weather", Action::OpenPage, 7 },
			{ "Misc", Action::OpenPage, 8 },
		} },
		{ "PLAYER", {
			{ "Heal", Action::Heal, 0 },
			{ "Clear wanted level", Action::ClearWanted, 0 },
			{ "Never wanted", Action::Toggle, FeaturePlayerNeverWanted },
			{ "Invincible", Action::Toggle, FeaturePlayerInvincible },
			{ "Police ignore player", Action::Toggle, FeaturePlayerPoliceIgnored },
			{ "Log player info", Action::ShowInfo, 0 },
		} },
		{ "TELEPORT", {
			{ "Forward 50 m", Action::TeleportForward, 0 },
			{ "Up 100 m", Action::TeleportUp, 0 },
			{ "Save position", Action::SavePosition, 0 },
			{ "Return to saved position", Action::ReturnToSaved, 0 },
		} },
		{ "WEAPON", {
			{ "No reload", Action::Toggle, FeatureWeaponNoReload },
		} },
		{ "VEHICLE", {
			{ "Fix", Action::FixVehicle, 0 },
			{ "Boost forward", Action::BoostVehicle, 0 },
			{ "Invincible", Action::Toggle, FeatureVehicleInvincible },
		} },
		{ "WORLD", {
			{ "Moon gravity", Action::Toggle, FeatureWorldMoonGravity },
			{ "Random cops", Action::Toggle, FeatureWorldRandomCops },
			{ "Random trains", Action::Toggle, FeatureWorldRandomTrains },
			{ "Random boats", Action::Toggle, FeatureWorldRandomBoats },
			{ "Kill nearby peds (40 m)", Action::KillNearbyPeds, 0 },
			{ "Destroy nearby vehicles (40 m)", Action::DestroyNearbyVehicles, 0 },
		} },
		{ "TIME", {
			{ "Hour forward", Action::HourForward, 0 },
			{ "Hour backward", Action::HourBack, 0 },
			{ "Clock paused", Action::Toggle, FeatureTimePaused },
			{ "Sync with system", Action::Toggle, FeatureTimeSynced },
		} },
		{ "WEATHER", {
			{ "Wind", Action::Toggle, FeatureWeatherWind },
			{ "Clear weather override", Action::ClearWeather, 0 },
		} },
		{ "MISC", {
			{ "Next radio track", Action::NextRadioTrack, 0 },
		} },
	};

	g_features[FeatureWorldRandomCops] = true;
	g_features[FeatureWorldRandomTrains] = true;
	g_features[FeatureWorldRandomBoats] = true;
	for ( int f = 0; f < FeatureCount; f++ ) g_featuresApplied[f] = g_features[f];
}

// Each page and selection is rendered with GDI as one complete panel (background, border, title, rows), because the loader
// draws sprites in load order and separate background sprites could land above the text. Toggle markers are panel-sized
// and transparent outside their box, so they share the panel's draw parameters and land on their row at any resolution.
static const int kPanelWidth = 440, kRowHeight = 34, kPadding = 8, kMarkerWidth = 64, kMarkerHeight = 26;

static void FillBox( HDC dc, int left, int top, int right, int bottom, COLORREF color ) {

	RECT rect = { left, top, right, bottom };
	HBRUSH brush = CreateSolidBrush( color );
	FillRect( dc, &rect, brush );
	DeleteObject( brush );
}

static void DrawRow( HDC dc, int left, int top, int right, const std::string & text, COLORREF background, COLORREF foreground, UINT align ) {

	FillBox( dc, left, top, right, top + kRowHeight, background );
	RECT rect = { left + 12, top, right - 12, top + kRowHeight };
	SetTextColor( dc, foreground );
	DrawTextA( dc, text.c_str(), -1, &rect, DT_SINGLELINE | DT_VCENTER | align );
}

static int PanelHeight( int rows ) { return kPadding * 2 + rows * ( kRowHeight + 2 ); }

static bool SavePng( const std::string & path, int width, int height, const void * pixels ) {

	using Microsoft::WRL::ComPtr;

	ComPtr<IWICImagingFactory> factory;
	ComPtr<IWICStream> stream;
	ComPtr<IWICBitmapEncoder> encoder;
	ComPtr<IWICBitmapFrameEncode> frame;
	const std::wstring widePath( path.begin(), path.end() );
	WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;

	HRESULT hr = CoCreateInstance( CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS( &factory ) );
	if ( SUCCEEDED( hr ) ) hr = factory->CreateStream( &stream );
	if ( SUCCEEDED( hr ) ) hr = stream->InitializeFromFilename( widePath.c_str(), GENERIC_WRITE );
	if ( SUCCEEDED( hr ) ) hr = factory->CreateEncoder( GUID_ContainerFormatPng, nullptr, &encoder );
	if ( SUCCEEDED( hr ) ) hr = encoder->Initialize( stream.Get(), WICBitmapEncoderNoCache );
	if ( SUCCEEDED( hr ) ) hr = encoder->CreateNewFrame( &frame, nullptr );
	if ( SUCCEEDED( hr ) ) hr = frame->Initialize( nullptr );
	if ( SUCCEEDED( hr ) ) hr = frame->SetSize( width, height );
	if ( SUCCEEDED( hr ) ) hr = frame->SetPixelFormat( &format );
	if ( SUCCEEDED( hr ) ) hr = frame->WritePixels( height, width * 4, width * 4 * height, static_cast<BYTE *>( const_cast<void *>( pixels ) ) );
	if ( SUCCEEDED( hr ) ) hr = frame->Commit();
	if ( SUCCEEDED( hr ) ) hr = encoder->Commit();
	return SUCCEEDED( hr );
}

// Paints with GDI into a top-down 32-bit surface and saves it as PNG. Pixels inside `visible` are opaque, all others
// transparent.
template<typename Paint>
static int MakeTexture( int width, int height, const RECT & visible, int index, Paint paint ) {

	BITMAPINFO info = {};
	info.bmiHeader.biSize = sizeof( info.bmiHeader );
	info.bmiHeader.biWidth = width;
	info.bmiHeader.biHeight = -height;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;

	void * bits = nullptr;
	HDC dc = CreateCompatibleDC( nullptr );
	HBITMAP bitmap = CreateDIBSection( dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0 );
	HGDIOBJ previousBitmap = SelectObject( dc, bitmap );
	HFONT font = CreateFontA( 22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, ANSI_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		CLEARTYPE_QUALITY, DEFAULT_PITCH, "Segoe UI" );
	HGDIOBJ previousFont = SelectObject( dc, font );
	SetBkMode( dc, TRANSPARENT );

	paint( dc );
	GdiFlush();

	uint32_t * pixel = static_cast<uint32_t *>( bits );
	for ( int y = 0; y < height; y++ ) {
		for ( int x = 0; x < width; x++, pixel++ ) {
			const bool shown = x >= visible.left && x < visible.right && y >= visible.top && y < visible.bottom;
			*pixel = shown ? ( *pixel | 0xFF000000 ) : 0;
		}
	}

	char name[32];
	sprintf_s( name, "\\panel-%03d.png", index );
	const std::string path = TextureFolder() + name;
	const bool saved = SavePng( path, width, height, bits );

	SelectObject( dc, previousFont );
	SelectObject( dc, previousBitmap );
	DeleteObject( font );
	DeleteObject( bitmap );
	DeleteDC( dc );

	if ( !saved ) {
		Log( "unable to write %s", path.c_str() );
		return -1;
	}
	return createTexture( path.c_str() );
}

static int MakePanelTexture( const std::string & title, const std::vector<std::string> & rows, int selected, int index ) {

	const int height = PanelHeight( static_cast<int>( rows.size() ) + ( title.empty() ? 0 : 1 ) );

	return MakeTexture( kPanelWidth, height, { 0, 0, kPanelWidth, height }, index, [&]( HDC dc ) {

		FillBox( dc, 0, 0, kPanelWidth, height, RGB( 70, 120, 190 ) );
		FillBox( dc, 2, 2, kPanelWidth - 2, height - 2, RGB( 16, 16, 20 ) );

		int top = kPadding;
		if ( !title.empty() ) {
			DrawRow( dc, kPadding, top, kPanelWidth - kPadding, title, RGB( 20, 90, 170 ), RGB( 255, 255, 255 ), DT_LEFT );
			top += kRowHeight + 2;
		}
		for ( int i = 0; i < static_cast<int>( rows.size() ); i++ ) {
			const bool active = i == selected;
			DrawRow( dc, kPadding, top, kPanelWidth - kPadding, rows[i], active ? RGB( 235, 235, 235 ) : RGB( 30, 30, 36 ),
				active ? RGB( 10, 10, 10 ) : RGB( 220, 220, 220 ), DT_LEFT );
			top += kRowHeight + 2;
		}
	} );
}

static int MakeMarkerTexture( int panelHeight, int row, bool on, int index ) {

	const int left = kPanelWidth - kPadding - 8 - kMarkerWidth;
	const int top = kPadding + ( row + 1 ) * ( kRowHeight + 2 ) + ( kRowHeight - kMarkerHeight ) / 2;
	const RECT box = { left, top, left + kMarkerWidth, top + kMarkerHeight };

	return MakeTexture( kPanelWidth, panelHeight, box, index, [&]( HDC dc ) {

		FillBox( dc, box.left, box.top, box.right, box.bottom, on ? RGB( 40, 160, 70 ) : RGB( 90, 90, 96 ) );
		RECT text = box;
		SetTextColor( dc, RGB( 255, 255, 255 ) );
		DrawTextA( dc, on ? "ON" : "OFF", -1, &text, DT_SINGLELINE | DT_VCENTER | DT_CENTER );
	} );
}

// Markers are created after the panels so the loader draws them on top.
static void BuildTextures() {

	CreateDirectoryA( TextureFolder().c_str(), nullptr );
	CoInitializeEx( nullptr, COINIT_MULTITHREADED );

	int index = 0;
	for ( Page & page : g_pages ) {
		std::vector<std::string> rows;
		for ( const Item & item : page.items ) rows.push_back( item.label );
		page.panels.clear();
		for ( int selected = 0; selected < static_cast<int>( rows.size() ); selected++ ) {
			page.panels.push_back( MakePanelTexture( page.title, rows, selected, index++ ) );
		}
	}

	for ( int s = 0; s < StatusCount; s++ ) {
		g_statusTextures[s] = MakePanelTexture( "", { std::string( "status: " ) + kStatusLabels[s] }, -1, index++ );
	}

	for ( Page & page : g_pages ) {
		const int height = PanelHeight( static_cast<int>( page.items.size() ) + 1 );
		for ( int row = 0; row < static_cast<int>( page.items.size() ); row++ ) {
			Item & item = page.items[row];
			if ( item.action != Action::Toggle ) continue;
			item.markers[0] = MakeMarkerTexture( height, row, false, index++ );
			item.markers[1] = MakeMarkerTexture( height, row, true, index++ );
		}
	}

	Log( "built %d menu textures", index );
}

// Panels are drawn at native pixel size on a 1080-line back buffer for the panel heights used here.
static const float kMenuX = 0.03f, kMenuY = 0.10f;

static void DrawPanel( int texture, int height, float y ) {

	const float sizeY = height / ( 2.0f * 1080.0f );
	drawTexture( texture, 0, 1, 120, sizeY, sizeY, 0.0f, 0.0f, kMenuX, y, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f );
}

static void OnPresent( void * ) {

	std::lock_guard<std::mutex> lock( g_menuLock );
	if ( !g_menuVisible || g_pages.empty() ) return;

	const Page & page = g_pages[g_page];
	const int menuHeight = PanelHeight( static_cast<int>( page.items.size() ) + 1 );
	DrawPanel( page.panels[page.selected], menuHeight, kMenuY );

	for ( int i = 0; i < static_cast<int>( page.items.size() ); i++ ) {
		const Item & item = page.items[i];
		if ( item.action == Action::Toggle ) DrawPanel( item.markers[g_features[item.target] ? 1 : 0], menuHeight, kMenuY );
	}

	DrawPanel( g_statusTextures[g_status.load()], PanelHeight( 1 ), kMenuY + ( menuHeight + 6 ) / 1080.0f );
}

static void HandleInput() {

	std::lock_guard<std::mutex> lock( g_menuLock );

	if ( KeyJustUp( VK_F4 ) ) {
		g_menuVisible = !g_menuVisible;
		Log( "menu %s", g_menuVisible ? "shown" : "hidden" );
	}
	if ( !g_menuVisible ) return;

	Page & page = g_pages[g_page];
	const int count = static_cast<int>( page.items.size() );

	if ( KeyJustUp( VK_UP ) || KeyJustUp( VK_NUMPAD8 ) ) page.selected = ( page.selected + count - 1 ) % count;
	if ( KeyJustUp( VK_DOWN ) || KeyJustUp( VK_NUMPAD2 ) ) page.selected = ( page.selected + 1 ) % count;

	if ( ( KeyJustUp( VK_BACK ) || KeyJustUp( VK_NUMPAD0 ) ) && !g_pageStack.empty() ) {
		g_page = g_pageStack.back();
		g_pageStack.pop_back();
	}

	if ( KeyJustUp( VK_RETURN ) || KeyJustUp( VK_NUMPAD5 ) ) {
		const Item & item = page.items[page.selected];
		if ( item.action == Action::OpenPage ) {
			g_pageStack.push_back( g_page );
			g_page = item.target;
		} else if ( item.action == Action::Toggle ) {
			g_features[item.target] = !g_features[item.target];
			Log( "toggle \"%s\" %s", item.label.c_str(), g_features[item.target] ? "on" : "off" );
		} else {
			Log( "select \"%s\"", item.label.c_str() );
			g_pendingAction = static_cast<int>( item.action );
		}
	}
}

// World entities come from the loader's pools; the entity's world matrix sits at +0x40 with its position row at +0x70.
static bool EntityPosition( int handle, Vec3 & position ) {

	BYTE * object = getScriptHandleBaseAddress( handle );
	if ( object == nullptr ) return false;

	__try {
		memcpy( &position, object + 0x70, sizeof( float ) * 3 );
		return true;
	}
	__except ( EXCEPTION_EXECUTE_HANDLER ) {
		return false;
	}
}

static float Distance( const Vec3 & a, const Vec3 & b ) {

	const float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
	return std::sqrt( dx * dx + dy * dy + dz * dz );
}

static int ExplodeNearby( bool peds, const Vec3 & center, float radius ) {

	static int handles[1024];
	const int count = peds ? worldGetAllPeds( handles, 1024 ) : worldGetAllVehicles( handles, 1024 );

	int hit = 0;
	for ( int i = 0; i < count; i++ ) {
		Vec3 position;
		if ( !EntityPosition( handles[i], position ) ) continue;

		const float distance = Distance( position, center );
		if ( distance > radius || ( peds && distance < 2.0f ) ) continue;

		natives::ADD_EXPLOSION( position, peds ? 0 : 7, 1.0f );
		hit++;
	}

	Log( "%s: %d in pool, %d within %.0f m exploded", peds ? "peds" : "vehicles", count, hit, radius );
	return hit;
}

static bool PlayerVehicle( const Guid & player, Guid & vehicle ) {

	if ( !natives::IS_PED_IN_ANY_VEHICLE( player ) ) return false;

	vehicle = natives::GET_VEHICLE_PED_IS_USING( player );
	return vehicle.Valid();
}

static void SetVehicleInvincible( const Guid & vehicle, bool on ) {

	natives::SET_ENTITY_INVINCIBLE( vehicle, on );
	natives::SET_VEHICLE_CAN_BE_VISIBLY_DAMAGED( vehicle, !on );
	natives::SET_VEHICLE_HAS_STRONG_AXLES( vehicle, on );
	natives::SET_VEHICLE_WHEELS_CAN_BREAK( vehicle, !on );
	natives::SET_VEHICLE_TYRES_CAN_BURST( vehicle, !on );
}

static void SetClockHour( int delta ) {

	const int hour = ( natives::GET_CLOCK_HOURS() + delta + 24 ) % 24;
	natives::SET_CLOCK_TIME( hour, natives::GET_CLOCK_MINUTES(), 0 );
	Log( "clock: %02d:%02d", natives::GET_CLOCK_HOURS(), natives::GET_CLOCK_MINUTES() );
}

// Toggles apply once when they change and, like the sample's update_features, again every tick where the game would
// otherwise undo them.
static void UpdateFeatures( const Guid & player ) {

	bool changed[FeatureCount];
	for ( int f = 0; f < FeatureCount; f++ ) {
		changed[f] = g_features[f] != g_featuresApplied[f];
		g_featuresApplied[f] = g_features[f];
	}

	if ( g_features[FeaturePlayerNeverWanted] && natives::GET_PLAYER_WANTED_LEVEL( player ) > 0 ) {
		natives::CLEAR_PLAYER_WANTED_LEVEL( player );
	}

	if ( changed[FeaturePlayerInvincible] || g_features[FeaturePlayerInvincible] ) {
		natives::SET_ENTITY_INVINCIBLE( player, g_features[FeaturePlayerInvincible] );
	}

	if ( changed[FeaturePlayerPoliceIgnored] || g_features[FeaturePlayerPoliceIgnored] ) {
		natives::SET_POLICE_IGNORE_PLAYER( player, g_features[FeaturePlayerPoliceIgnored] );
	}

	if ( g_features[FeatureWeaponNoReload] ) {
		uint32_t weapon = 0;
		if ( natives::GET_CURRENT_PED_WEAPON( player, &weapon ) && weapon != 0 ) {
			const int clip = natives::GET_MAX_AMMO_IN_CLIP( player, weapon );
			if ( clip > 0 ) natives::SET_AMMO_IN_CLIP( player, weapon, clip );
		}
	}

	Guid vehicle;
	if ( ( changed[FeatureVehicleInvincible] || g_features[FeatureVehicleInvincible] ) && PlayerVehicle( player, vehicle ) ) {
		SetVehicleInvincible( vehicle, g_features[FeatureVehicleInvincible] );
	}

	if ( changed[FeatureWorldMoonGravity] ) natives::SET_GRAVITY_LEVEL( g_features[FeatureWorldMoonGravity] ? 2 : 0 );
	if ( changed[FeatureWorldRandomCops] ) natives::SET_CREATE_RANDOM_COPS( g_features[FeatureWorldRandomCops] );
	if ( changed[FeatureWorldRandomTrains] ) natives::SET_RANDOM_TRAINS( g_features[FeatureWorldRandomTrains] );
	if ( changed[FeatureWorldRandomBoats] ) natives::SET_RANDOM_BOATS( g_features[FeatureWorldRandomBoats] );

	static int pausedHour, pausedMinute;
	if ( changed[FeatureTimePaused] && g_features[FeatureTimePaused] ) {
		pausedHour = natives::GET_CLOCK_HOURS();
		pausedMinute = natives::GET_CLOCK_MINUTES();
	}
	if ( g_features[FeatureTimePaused] ) natives::SET_CLOCK_TIME( pausedHour, pausedMinute, 0 );

	if ( g_features[FeatureTimeSynced] ) {
		SYSTEMTIME now;
		GetLocalTime( &now );
		natives::SET_CLOCK_TIME( now.wHour, now.wMinute, now.wSecond );
	}

	if ( changed[FeatureWeatherWind] ) {
		natives::SET_WIND_SPEED( g_features[FeatureWeatherWind] ? 12.0f : 0.0f );
		natives::SET_WIND_DIRECTION( 0.0f );
	}
}

static Vec3 g_savedPosition;
static bool g_hasSavedPosition = false;

static void RunAction( Action action, const Guid & player ) {

	const Vec3 position = natives::GET_ENTITY_COORDS( player, true );
	Guid vehicle;

	switch ( action ) {
	case Action::ShowInfo:
		Log( "player %016llX %016llX at %.2f %.2f %.2f heading %.1f, wanted %d, clock %02d:%02d", player.lo, player.hi, position.x, position.y,
			position.z, natives::GET_ENTITY_HEADING( player ), natives::GET_PLAYER_WANTED_LEVEL( player ), natives::GET_CLOCK_HOURS(),
			natives::GET_CLOCK_MINUTES() );
		g_status = StatusDone;
		break;

	case Action::Heal: {
		const int health = natives::GET_ENTITY_MAX_HEALTH( player );
		natives::SET_ENTITY_HEALTH( player, health > 0 ? health : 200 );
		Log( "heal: health set to %d", health > 0 ? health : 200 );
		g_status = StatusDone;
		break;
	}

	case Action::ClearWanted:
		natives::CLEAR_PLAYER_WANTED_LEVEL( player );
		Log( "wanted level now %d", natives::GET_PLAYER_WANTED_LEVEL( player ) );
		g_status = StatusDone;
		break;

	case Action::TeleportForward:
	case Action::TeleportUp: {
		const Vec3 offset = action == Action::TeleportForward ? Vec3{ 0.0f, 50.0f, 0.0f } : Vec3{ 0.0f, 0.0f, 100.0f };
		const Vec3 target = natives::GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS( player, offset );
		natives::SET_ENTITY_COORDS( player, target );
		const Vec3 after = natives::GET_ENTITY_COORDS( player, true );
		Log( "teleport: %.2f %.2f %.2f -> target %.2f %.2f %.2f, now %.2f %.2f %.2f", position.x, position.y, position.z,
			target.x, target.y, target.z, after.x, after.y, after.z );
		g_status = Distance( after, position ) > 5.0f ? StatusDone : StatusFailed;
		break;
	}

	case Action::SavePosition:
		g_savedPosition = position;
		g_hasSavedPosition = true;
		Log( "saved position %.2f %.2f %.2f", position.x, position.y, position.z );
		g_status = StatusDone;
		break;

	case Action::ReturnToSaved:
		if ( !g_hasSavedPosition ) {
			g_status = StatusFailed;
			break;
		}
		natives::SET_ENTITY_COORDS( player, g_savedPosition );
		Log( "returned to %.2f %.2f %.2f", g_savedPosition.x, g_savedPosition.y, g_savedPosition.z );
		g_status = StatusDone;
		break;

	case Action::FixVehicle:
		if ( !PlayerVehicle( player, vehicle ) ) {
			g_status = StatusNoVehicle;
			break;
		}
		natives::SET_VEHICLE_FIXED( vehicle );
		Log( "vehicle fixed" );
		g_status = StatusDone;
		break;

	case Action::BoostVehicle:
		if ( !PlayerVehicle( player, vehicle ) ) {
			g_status = StatusNoVehicle;
			break;
		}
		natives::SET_VEHICLE_FORWARD_SPEED( vehicle, natives::GET_ENTITY_SPEED( vehicle ) + 30.0f );
		Log( "vehicle boosted to %.1f m/s", natives::GET_ENTITY_SPEED( vehicle ) );
		g_status = StatusDone;
		break;

	case Action::KillNearbyPeds:
		g_status = ExplodeNearby( true, position, 40.0f ) > 0 ? StatusDone : StatusFailed;
		break;

	case Action::DestroyNearbyVehicles:
		g_status = ExplodeNearby( false, position, 40.0f ) > 0 ? StatusDone : StatusFailed;
		break;

	case Action::HourForward:
	case Action::HourBack:
		SetClockHour( action == Action::HourForward ? 1 : -1 );
		g_status = StatusDone;
		break;

	case Action::ClearWeather:
		natives::CLEAR_OVERRIDE_WEATHER();
		natives::CLEAR_WEATHER_TYPE_PERSIST();
		Log( "weather override cleared" );
		g_status = StatusDone;
		break;

	case Action::NextRadioTrack:
		natives::SKIP_RADIO_FORWARD();
		Log( "radio skipped forward" );
		g_status = StatusDone;
		break;

	default:
		break;
	}
}

static void ScriptMain() {

	BuildMenu();
	BuildTextures();
	presentCallbackRegister( OnPresent );
	Log( "trainer ready; F4 toggles the menu" );

	for ( ;; ) {
		HandleInput();

		const Guid player = natives::PLAYER_PED_ID();
		const Action action = static_cast<Action>( g_pendingAction.exchange( static_cast<int>( Action::None ) ) );

		if ( !player.Valid() ) {
			if ( action != Action::None ) g_status = StatusNoPlayer;
		} else {
			UpdateFeatures( player );
			if ( action != Action::None ) RunAction( action, player );
		}

		scriptWait( 0 );
	}
}

BOOL APIENTRY DllMain( HMODULE module, DWORD reason, LPVOID ) {

	if ( reason == DLL_PROCESS_ATTACH ) {
		g_module = module;
		DisableThreadLibraryCalls( module );
		char path[MAX_PATH];
		GetModuleFileNameA( module, path, MAX_PATH );
		std::string logPath = path;
		logPath = logPath.substr( 0, logPath.find_last_of( '.' ) ) + ".log";
		fopen_s( &g_log, logPath.c_str(), "w" );
		scriptRegister( module, ScriptMain );
		keyboardHandlerRegister( OnKey );
	} else if ( reason == DLL_PROCESS_DETACH ) {
		presentCallbackUnregister( OnPresent );
		keyboardHandlerUnregister( OnKey );
		scriptUnregister( module );
	}

	return TRUE;
}
