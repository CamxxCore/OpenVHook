#include "ScreenDraw.h"

#include "..\Scripting\ScriptEngine.h"
#include "..\Scripting\ScriptManager.h"
#include "..\Utility\General.h"
#include "..\Utility\Log.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <thread>

using namespace Utility;

namespace {

	constexpr uint32_t MaxArguments = 16;

	// Grand Theft Auto V's console line is 14 of 720 pixels at text scale 0.35; a glyph's em is 0.8 of its line.
	constexpr float LineHeightPerScale = 14.0f / 720.0f / 0.35f;
	constexpr float EmPerLineHeight = 0.8f;

	constexpr int AtlasWidth = 1024;
	constexpr int AtlasPadding = 2;

	constexpr int StandInSize = 64;

	// Layers whose script has not ticked for this long are dropped, as the script has ended.
	constexpr ULONGLONG LayerLifetime = 1000;

	// Where Grand Theft Auto V shows its notification feed and subtitles, as parts of the screen.
	constexpr float FeedLeft = 0.015f, FeedWidth = 0.16f, FeedTop = 0.30f, FeedBottom = 0.80f, FeedPadding = 0.004f;
	constexpr float FeedScale = 0.35f;
	constexpr float SubtitleTop = 0.88f;
	constexpr int MaxFeedPosts = 16;

	struct NativeHash {
		uint64_t			hash;
		ScreenDraw::Native	native;
	};

	using N = ScreenDraw::Native;

	constexpr NativeHash Natives[] = {
		{ 0x3A618A217E5154F0, N::DrawRect },
		{ 0xE7FFAE5EBF23D890, N::DrawSprite },
		{ 0x66E0276CC5F6B9DA, N::TextFont },
		{ 0x07C837F9A01C34C9, N::TextScale },
		{ 0xBE6B23FFA53FB442, N::TextColour },
		{ 0xC02F4DBFB51D988B, N::TextCentre },
		{ 0x6B3C4650BC8BEE47, N::TextRightJustify },
		{ 0x4E096588B13FFECA, N::TextJustification },
		{ 0x63145D9C883A1A70, N::TextWrap },
		{ 0x2513DFB0FB8400FE, N::TextOutline },
		{ 0x1CA3E9EAC9D93E5E, N::TextDropShadow },
		{ 0x465C84BC39F1C351, N::TextDropShadowColour },
		{ 0x441603240D202FA6, N::TextIgnored },		// SET_TEXT_EDGE
		{ 0xA50ABC31E3CDFAFF, N::TextIgnored },		// SET_TEXT_LEADING
		{ 0x038C1F517D7FDCF8, N::TextIgnored },		// SET_TEXT_PROPORTIONAL
		{ 0x25FBB336DF1804CB, N::BeginText },		// BEGIN_TEXT_COMMAND_DISPLAY_TEXT
		{ 0x202709F4C58A0424, N::BeginText },		// BEGIN_TEXT_COMMAND_THEFEED_POST
		{ 0xB87A37EEB7FAA67D, N::BeginText },		// BEGIN_TEXT_COMMAND_PRINT
		{ 0x2ED7843F8F801023, N::EndFeedPost },		// END_TEXT_COMMAND_THEFEED_POST_TICKER
		{ 0x1CCD9A37359072CF, N::EndFeedPost },		// END_TEXT_COMMAND_THEFEED_POST_MESSAGETEXT
		{ 0x9D77056A530643F6, N::EndSubtitle },		// END_TEXT_COMMAND_PRINT
		{ 0xBE4390CB40B3E627, N::RemoveFeedPost },	// THEFEED_REMOVE_ITEM
		{ 0x54CE8AC98E120CAB, N::BeginText },		// BEGIN_TEXT_COMMAND_GET_SCREEN_WIDTH_OF_DISPLAY_TEXT
		{ 0x521FB041D93DD0E4, N::BeginText },		// BEGIN_TEXT_COMMAND_GET_NUMBER_OF_LINES_FOR_STRING
		{ 0xCD015E5BB0D96A57, N::EndDisplayText },
		{ 0x85F061DA64ED2F67, N::EndWidth },
		{ 0x9040DFB09BE75706, N::EndLineCount },
		{ 0x6C188BE134E074AA, N::AddString },		// ADD_TEXT_COMPONENT_SUBSTRING_PLAYER_NAME
		{ 0xC63CD5D2920ACBE7, N::AddString },		// ADD_TEXT_COMPONENT_SUBSTRING_TEXT_LABEL
		{ 0x5F68520888E69014, N::AddString },		// ADD_TEXT_COMPONENT_SUBSTRING_KEYBOARD_DISPLAY
		{ 0x94CF4AC034C9C986, N::AddString },		// ADD_TEXT_COMPONENT_SUBSTRING_WEBSITE
		{ 0x35736EE65BD00C11, N::TextureResolution },
		{ 0x03B504CF259931BC, N::AddInteger },
		{ 0xE7DCB5B874BCD96E, N::AddFloat },
		{ 0xDB88A37483346780, N::TextScaleHeight },	// GET_RENDERED_CHARACTER_HEIGHT
		{ 0x0145F696AAAAD2E4, N::HasTextureDict },
	};

	// Grand Theft Auto V's five font families, each as the faces to try in order: the game's own face where the user
	// has it installed or in the fonts folder beside OpenVHook, then faces every Windows has.
	struct FontFamilyFaces {
		const wchar_t *	faces[4];
		int				weight;
	};

	constexpr FontFamilyFaces Families[] = {
		{ { L"Chalet London Nineteen Sixty", L"ChaletLondonNineteenSixty", L"Segoe UI", nullptr }, FW_NORMAL },
		{ { L"SignPainter HouseScript", L"SignPainter-HouseScript", L"Brush Script MT", L"Segoe Script" }, FW_NORMAL },
		{ { L"Consolas", nullptr, nullptr, nullptr }, FW_NORMAL },
		{ { L"Chalet Comprime Cologne Sixty", L"ChaletComprime-CologneSixty", L"Bahnschrift Condensed", L"Arial" }, FW_NORMAL },
		{ { L"Pricedown Bl", L"Pricedown", L"Impact", nullptr }, FW_NORMAL },
	};

	const wchar_t * g_faces[std::size( Families )] = {};

	bool IsInstalled( HDC dc, const wchar_t * face ) {

		LOGFONTW query = {};
		query.lfCharSet = DEFAULT_CHARSET;
		wcsncpy_s( query.lfFaceName, face, _TRUNCATE );

		bool found = false;
		EnumFontFamiliesExW( dc, &query, []( const LOGFONTW *, const TEXTMETRICW *, DWORD, LPARAM context ) -> int {
			*reinterpret_cast<bool *>( context ) = true;
			return 0;
		}, reinterpret_cast<LPARAM>( &found ), 0 );
		return found;
	}

	void ChooseFaces() {

		const std::wstring folder = Utf8ToWide( GetOurModuleFolder() + "\\fonts\\" );
		WIN32_FIND_DATAW file;
		const HANDLE search = FindFirstFileW( ( folder + L"*.?tf" ).c_str(), &file );
		if ( search != INVALID_HANDLE_VALUE ) {
			do {
				AddFontResourceExW( ( folder + file.cFileName ).c_str(), FR_PRIVATE, nullptr );
			} while ( FindNextFileW( search, &file ) );
			FindClose( search );
		}

		HDC dc = CreateCompatibleDC( nullptr );
		for ( size_t family = 0; family < std::size( Families ); family++ ) {
			for ( const wchar_t * face : Families[family].faces ) {
				if ( face != nullptr && ( g_faces[family] == nullptr || !IsInstalled( dc, g_faces[family] ) ) ) {
					g_faces[family] = face;
				}
			}
			LOG_PRINT( "ScreenDraw: font family %zu is drawn with %S", family, g_faces[family] );
		}
		DeleteDC( dc );
	}

	int FontFamily( int font ) {

		switch ( font ) {
			case 1:			return 1;
			case 2: case 5:	return 2;
			case 4: case 6:	return 3;
			case 7:			return 4;
			default:		return 0;
		}
	}

	float SlotFloat( uint64_t slot ) {

		float value;
		std::memcpy( &value, &slot, sizeof( value ) );
		return value;
	}

	uint64_t FloatSlot( float value ) {

		uint32_t bits;
		std::memcpy( &bits, &value, sizeof( bits ) );
		return bits;
	}

	float Channel( uint64_t slot ) {

		return std::clamp( static_cast<int>( slot ), 0, 255 ) / 255.0f;
	}

	std::string Lower( std::string text ) {

		std::ranges::transform( text, text.begin(), []( char c ) { return c >= 'A' && c <= 'Z' ? static_cast<char>( c + 32 ) : c; } );
		return text;
	}

	std::string SlotString( uint64_t slot ) {

		const char * text = reinterpret_cast<const char *>( slot );
		return text != nullptr ? text : "";
	}

	std::vector<char32_t> DecodeUtf8( const std::string & text ) {

		std::vector<char32_t> codes;
		for ( size_t i = 0; i < text.size(); ) {
			const uint8_t lead = static_cast<uint8_t>( text[i] );
			const int length = lead < 0x80 ? 1 : ( lead >> 5 ) == 6 ? 2 : ( lead >> 4 ) == 14 ? 3 : ( lead >> 3 ) == 30 ? 4 : 0;
			if ( length == 0 || i + length > text.size() ) {
				codes.push_back( U'?' );
				i++;
				continue;
			}

			char32_t code = length == 1 ? lead : lead & ( 0x7F >> length );
			for ( int k = 1; k < length; k++ ) {
				code = ( code << 6 ) | ( static_cast<uint8_t>( text[i + k] ) & 0x3F );
			}
			codes.push_back( code );
			i += length;
		}
		return codes;
	}

	std::vector<char32_t> AtlasCodes() {

		std::vector<char32_t> codes;
		for ( char32_t c = 32; c < 127; c++ ) codes.push_back( c );
		for ( char32_t c = 160; c < 256; c++ ) codes.push_back( c );
		for ( char32_t c : { 0x2013, 0x2014, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2026, 0x20AC, 0x2122 } ) codes.push_back( c );
		return codes;
	}

	// Grand Theft Auto V's HUD colours for its inline text tokens.
	bool TokenColour( char token, float & r, float & g, float & b ) {

		struct Colour { char token; uint8_t r, g, b; };
		static constexpr Colour colours[] = {
			{ 'r', 224, 50, 50 }, { 'b', 93, 182, 229 }, { 'g', 114, 204, 114 }, { 'y', 240, 200, 80 }, { 'p', 132, 102, 226 },
			{ 'o', 234, 142, 80 }, { 'c', 139, 139, 139 }, { 'm', 100, 100, 100 }, { 'u', 0, 0, 0 }, { 'w', 240, 240, 240 },
		};

		const auto found = std::ranges::find( colours, token, &Colour::token );
		if ( found == std::end( colours ) ) {
			return false;
		}
		r = found->r / 255.0f;
		g = found->g / 255.0f;
		b = found->b / 255.0f;
		return true;
	}

	float SegmentDistance( float px, float py, float ax, float ay, float bx, float by ) {

		const float dx = bx - ax, dy = by - ay;
		const float t = std::clamp( ( ( px - ax ) * dx + ( py - ay ) * dy ) / ( dx * dx + dy * dy ), 0.0f, 1.0f );
		const float ex = px - ( ax + t * dx ), ey = py - ( ay + t * dy );
		return std::sqrt( ex * ex + ey * ey );
	}

	bool InTriangle( float px, float py, float ax, float ay, float bx, float by, float cx, float cy ) {

		const auto side = [&]( float x0, float y0, float x1, float y1 ) { return ( x1 - x0 ) * ( py - y0 ) - ( y1 - y0 ) * ( px - x0 ); };
		const float d0 = side( ax, ay, bx, by ), d1 = side( bx, by, cx, cy ), d2 = side( cx, cy, ax, ay );
		return ( d0 >= 0 && d1 >= 0 && d2 >= 0 ) || ( d0 <= 0 && d1 <= 0 && d2 <= 0 );
	}

	bool InBoxOutline( float x, float y ) {

		return x >= 6 && x <= 58 && y >= 6 && y <= 58 && !( x > 12 && x < 52 && y > 12 && y < 52 );
	}

	struct StandInImage {
		std::vector<uint8_t>	pixels;
		int						width = StandInSize;
		int						height = StandInSize;

		bool empty() const { return pixels.empty(); }
	};

	// A white image whose opacity at each pixel is what the function gives for it, from 0 to 1.
	template<typename Opacity>
	StandInImage Shade( int width, int height, Opacity opacity ) {

		StandInImage image = { std::vector<uint8_t>( static_cast<size_t>( width ) * height * 4, 255 ), width, height };
		for ( int y = 0; y < height; y++ ) {
			for ( int x = 0; x < width; x++ ) {
				float sum = 0.0f;
				for ( int s = 0; s < 4; s++ ) {
					sum += std::clamp( static_cast<float>( opacity( x + ( s % 2 + 0.5f ) / 2.0f, y + ( s / 2 + 0.5f ) / 2.0f ) ), 0.0f, 1.0f );
				}
				image.pixels[( static_cast<size_t>( y ) * width + x ) * 4 + 3] = static_cast<uint8_t>( sum * 255.0f / 4.0f );
			}
		}
		return image;
	}

	// The lines of a globe of the given radius about the origin: its rim, three meridians and three parallels.
	float GlobeLines( float x, float y, float radius, float stroke ) {

		const float distance = std::sqrt( x * x + y * y );
		if ( distance > radius + stroke ) {
			return 0.0f;
		}

		float nearest = std::abs( distance - radius );
		for ( const float part : { 0.0f, 0.38f, 0.74f } ) {
			const float halfWidth = radius * part;
			const float reach = radius * radius - y * y;
			if ( reach > 0.0f ) {
				nearest = ( std::min )( nearest, std::abs( std::abs( x ) - halfWidth * std::sqrt( reach ) / radius ) );
			}
		}
		for ( const float part : { -0.5f, 0.0f, 0.5f } ) {
			nearest = ( std::min )( nearest, std::abs( y - radius * part ) );
		}
		return nearest <= stroke ? 1.0f : 0.0f;
	}

	// White shapes in place of the Grand Theft Auto V textures menus draw most, which Grand Theft Auto VI does not ship.
	StandInImage StandIn( const std::string & dict, const std::string & name ) {

		// The toggle light of a menu row: a disc with a globe's lines, drawn tinted.
		if ( dict == "mprankbadge" ) {
			return name != "rankglobe_21x21_colour" ? StandInImage{} : Shade( StandInSize, StandInSize, []( float x, float y ) {
				const float dx = x - 32.0f, dy = y - 32.0f;
				return dx * dx + dy * dy > 29.0f * 29.0f ? 0.0f : 0.78f - 0.40f * GlobeLines( dx, dy, 29.0f, 1.3f );
			} );
		}

		// Stand-ins for the MP_MENU_GLARE movie a menu lays over its title box: a faint globe at the right of the box,
		// and the soft light that moves along its lower edge.
		if ( dict == "mp_menu_glare" ) {
			if ( name == "globe" ) {
				return Shade( 512, 128, []( float x, float y ) {
					const float dx = x - 418.0f, dy = y - 74.0f;
					return dx * dx + dy * dy > 104.0f * 104.0f ? 0.0f : 0.10f + 0.34f * GlobeLines( dx, dy, 104.0f, 2.2f );
				} );
			}
			if ( name == "glare" ) {
				return Shade( StandInSize, StandInSize, []( float x, float y ) {
					const float dx = ( x - 32.0f ) / 32.0f, dy = ( y - 32.0f ) / 32.0f;
					const float fade = 1.0f - std::sqrt( dx * dx + dy * dy );
					return fade <= 0.0f ? 0.0f : fade * fade;
				} );
			}
			return {};
		}

		if ( dict != "commonmenu" ) {
			return {};
		}

		// The bars of a menu are brightest at the left.
		if ( name == "gradient_nav" || name == "gradient_title" ) {
			return Shade( StandInSize, StandInSize, []( float x, float ) { return 1.0f - 0.30f * x / StandInSize; } );
		}

		if ( name == "shop_arrows_upanddown" ) {
			return Shade( StandInSize, StandInSize, []( float x, float y ) {
				return SegmentDistance( x, y, 17, 27, 32, 12 ) <= 2.6f || SegmentDistance( x, y, 32, 12, 47, 27 ) <= 2.6f
					|| SegmentDistance( x, y, 17, 37, 32, 52 ) <= 2.6f || SegmentDistance( x, y, 32, 52, 47, 37 ) <= 2.6f ? 1.0f : 0.0f;
			} );
		}

		// The menu backdrops are black and fade towards the bottom; menus draw them tinted white.
		if ( name == "gradient_bgd" || name == "interaction_bgd" ) {

			StandInImage image = { std::vector<uint8_t>( StandInSize * StandInSize * 4, 0 ) };
			std::vector<uint8_t> & backdrop = image.pixels;
			for ( int y = 0; y < StandInSize; y++ ) {
				const uint8_t alpha = static_cast<uint8_t>( 160 - y * 45 / ( StandInSize - 1 ) );
				for ( int x = 0; x < StandInSize; x++ ) {
					backdrop[( y * StandInSize + x ) * 4 + 3] = alpha;
				}
			}
			return image;
		}

		using Shape = bool ( * )( float x, float y );
		Shape shape = nullptr;

		if ( name == "arrowright" ) {
			shape = []( float x, float y ) { return InTriangle( x, y, 18, 10, 46, 32, 18, 54 ); };
		} else if ( name == "arrowleft" ) {
			shape = []( float x, float y ) { return InTriangle( x, y, 46, 10, 18, 32, 46, 54 ); };
		} else if ( name == "shop_box_blank" || name == "shop_box_blankb" ) {
			shape = InBoxOutline;
		} else if ( name == "shop_tick_icon" || name == "timer_largetick_32" ) {
			shape = []( float x, float y ) { return SegmentDistance( x, y, 14, 34, 26, 48 ) <= 4.5f || SegmentDistance( x, y, 26, 48, 50, 16 ) <= 4.5f; };
		} else if ( name == "timer_largecross_32" ) {
			shape = []( float x, float y ) { return SegmentDistance( x, y, 16, 16, 48, 48 ) <= 4.5f || SegmentDistance( x, y, 48, 16, 16, 48 ) <= 4.5f; };
		} else if ( name == "shop_box_tick" || name == "shop_box_tickb" ) {
			shape = []( float x, float y ) {
				return InBoxOutline( x, y ) || SegmentDistance( x, y, 18, 33, 28, 44 ) <= 3.5f || SegmentDistance( x, y, 28, 44, 47, 20 ) <= 3.5f;
			};
		} else if ( name == "shop_box_cross" || name == "shop_box_crossb" ) {
			shape = []( float x, float y ) {
				return InBoxOutline( x, y ) || SegmentDistance( x, y, 20, 20, 44, 44 ) <= 3.5f || SegmentDistance( x, y, 44, 20, 20, 44 ) <= 3.5f;
			};
		}

		if ( shape == nullptr ) {
			return {};
		}

		return Shade( StandInSize, StandInSize, [shape]( float x, float y ) { return shape( x, y ) ? 1.0f : 0.0f; } );
	}
}

ScreenDraw::Native ScreenDraw::Find( uint64_t hash ) {

	const auto found = std::ranges::find( Natives, hash, &NativeHash::hash );
	return found != std::end( Natives ) ? found->native : Native::None;
}

const ScreenDraw::Glyph & ScreenDraw::Atlas::Find( char32_t code ) const {

	auto found = glyphs.find( code );
	if ( found == glyphs.end() ) {
		found = glyphs.find( U'?' );
	}
	return found->second;
}

// GDI keeps per-thread state that a script fiber, which runs on the game's thread under the game's thread-local storage,
// cannot rely on, so the atlases are drawn on a thread of their own.
void ScreenDraw::BuildAtlases( std::vector<std::vector<uint8_t>> & pixels, std::vector<Atlas> & atlases, std::vector<int> & heights ) {

	const std::vector<char32_t> codes = AtlasCodes();

	ChooseFaces();

	for ( int family = 0; family < FamilyCount; family++ ) {
		for ( const int size : AtlasSizes ) {

			HDC dc = CreateCompatibleDC( nullptr );
			HFONT font = CreateFontW( -size, 0, 0, 0, Families[family].weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
				ANTIALIASED_QUALITY, DEFAULT_PITCH, g_faces[family] );
			HGDIOBJ oldFont = SelectObject( dc, font );

			TEXTMETRICW metrics = {};
			GetTextMetricsW( dc, &metrics );

			struct Cell { int x, y; ABC abc; };
			std::vector<Cell> cells;
			const int rowHeight = metrics.tmHeight + 2 * AtlasPadding;
			int x = 0, y = 0;

			for ( const char32_t code : codes ) {
				const wchar_t wide = static_cast<wchar_t>( code );
				ABC abc = {};
				if ( !GetCharABCWidthsW( dc, wide, wide, &abc ) ) {
					INT advance = 0;
					GetCharWidth32W( dc, wide, wide, &advance );
					abc = { 0, static_cast<UINT>( advance ), 0 };
				}

				const int cellWidth = static_cast<int>( (std::max<UINT>)( abc.abcB, 1 ) ) + 2 * AtlasPadding;
				if ( x + cellWidth > AtlasWidth ) {
					x = 0;
					y += rowHeight;
				}
				cells.push_back( { x, y, abc } );
				x += cellWidth;
			}

			const int height = ( y + rowHeight + 3 ) & ~3;

			BITMAPINFO info = {};
			info.bmiHeader.biSize = sizeof( info.bmiHeader );
			info.bmiHeader.biWidth = AtlasWidth;
			info.bmiHeader.biHeight = -height;
			info.bmiHeader.biPlanes = 1;
			info.bmiHeader.biBitCount = 32;
			info.bmiHeader.biCompression = BI_RGB;

			void * bits = nullptr;
			HBITMAP bitmap = CreateDIBSection( dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0 );
			Atlas atlas;
			std::vector<uint8_t> rgba;

			if ( bitmap != nullptr && bits != nullptr ) {

				HGDIOBJ oldBitmap = SelectObject( dc, bitmap );
				std::memset( bits, 0, static_cast<size_t>( AtlasWidth ) * height * 4 );
				SetTextColor( dc, RGB( 255, 255, 255 ) );
				SetBkMode( dc, TRANSPARENT );
				SetTextAlign( dc, TA_TOP | TA_LEFT );

				for ( size_t i = 0; i < codes.size(); i++ ) {
					const wchar_t wide = static_cast<wchar_t>( codes[i] );
					const Cell & cell = cells[i];
					TextOutW( dc, cell.x + AtlasPadding - cell.abc.abcA, cell.y + AtlasPadding, &wide, 1 );

					Glyph glyph;
					glyph.u0 = static_cast<float>( cell.x + AtlasPadding - 1 ) / AtlasWidth;
					glyph.v0 = static_cast<float>( cell.y + AtlasPadding - 1 ) / height;
					glyph.u1 = static_cast<float>( cell.x + AtlasPadding + static_cast<int>( cell.abc.abcB ) + 1 ) / AtlasWidth;
					glyph.v1 = static_cast<float>( cell.y + AtlasPadding + metrics.tmHeight + 1 ) / height;
					glyph.offset = static_cast<float>( cell.abc.abcA - 1 );
					glyph.width = static_cast<float>( cell.abc.abcB + 2 );
					glyph.advance = static_cast<float>( cell.abc.abcA + static_cast<int>( cell.abc.abcB ) + cell.abc.abcC );
					atlas.glyphs.emplace( codes[i], glyph );
				}
				GdiFlush();

				const uint8_t * source = static_cast<const uint8_t *>( bits );
				rgba.resize( static_cast<size_t>( AtlasWidth ) * height * 4 );
				for ( size_t p = 0; p < static_cast<size_t>( AtlasWidth ) * height; p++ ) {
					rgba[p * 4 + 0] = rgba[p * 4 + 1] = rgba[p * 4 + 2] = 255;
					rgba[p * 4 + 3] = (std::max)( { source[p * 4 + 0], source[p * 4 + 1], source[p * 4 + 2] } );
				}

				SelectObject( dc, oldBitmap );
				DeleteObject( bitmap );
			}

			atlas.em = static_cast<float>( size );
			atlas.height = static_cast<float>( metrics.tmHeight + 2 );

			SelectObject( dc, oldFont );
			DeleteObject( font );
			DeleteDC( dc );

			atlases.push_back( std::move( atlas ) );
			pixels.push_back( std::move( rgba ) );
			heights.push_back( height );
		}
	}
}

bool ScreenDraw::EnsureAtlases() {

	std::call_once( m_atlasOnce, [this] {

		std::vector<std::vector<uint8_t>> pixels;
		std::vector<Atlas> atlases;
		std::vector<int> heights;
		std::thread( [&] { BuildAtlases( pixels, atlases, heights ); } ).join();

		Overlay & overlay = ScriptEngine::Get().GetOverlay();
		for ( size_t i = 0; i < atlases.size(); i++ ) {
			if ( pixels[i].empty() || atlases[i].glyphs.find( U'?' ) == atlases[i].glyphs.end() ) {
				LOG_ERROR( "ScreenDraw: unable to draw the glyphs of %S at %d pixels; text in that font is not drawn",
					g_faces[i / AtlasSizes.size()], AtlasSizes[i % AtlasSizes.size()] );
				continue;
			}
			atlases[i].texture = overlay.CreateTexture( pixels[i].data(), AtlasWidth, heights[i], GetOurModuleHandle() );
		}

		m_atlases = std::move( atlases );
		m_atlasesReady = std::ranges::any_of( m_atlases, []( const Atlas & atlas ) { return atlas.texture >= 0; } );
		LOG_PRINT( "ScreenDraw: %zu glyph atlases ready for Grand Theft Auto V's text natives", m_atlases.size() );
	} );

	return m_atlasesReady;
}

const ScreenDraw::Atlas & ScreenDraw::ChooseAtlas( const Style & style, float screenHeight ) const {

	const float em = style.scale * LineHeightPerScale * EmPerLineHeight * screenHeight;
	const size_t first = static_cast<size_t>( FontFamily( style.font ) ) * AtlasSizes.size();

	const Atlas * chosen = nullptr;
	for ( size_t i = first; i < first + AtlasSizes.size(); i++ ) {
		if ( m_atlases[i].texture < 0 ) continue;
		chosen = &m_atlases[i];
		if ( m_atlases[i].em >= em * 0.9f ) break;
	}

	if ( chosen == nullptr ) {
		chosen = &*std::ranges::find_if( m_atlases, []( const Atlas & atlas ) { return atlas.texture >= 0; } );
	}
	return *chosen;
}

void ScreenDraw::ScreenSize( float & width, float & height ) const {

	UINT w = 0, h = 0;
	if ( !ScriptEngine::Get().GetOverlay().GetScreenSize( w, h ) ) {
		w = 1920;
		h = 1080;
	}
	width = static_cast<float>( w );
	height = static_cast<float>( h );
}

std::vector<ScreenDraw::Character> ScreenDraw::Parse( const std::string & text, const Style & style ) const {

	const std::vector<char32_t> codes = DecodeUtf8( text );
	std::vector<Character> characters;
	float r = style.r, g = style.g, b = style.b;

	for ( size_t i = 0; i < codes.size(); i++ ) {

		if ( codes[i] == U'~' ) {
			const size_t end = std::find( codes.begin() + i + 1, codes.begin() + (std::min)( codes.size(), i + 48 ), U'~' ) - codes.begin();
			if ( end < codes.size() && codes[end] == U'~' ) {
				const char token = end == i + 2 && codes[i + 1] < 128 ? static_cast<char>( std::tolower( static_cast<int>( codes[i + 1] ) ) ) : 0;
				if ( token == 'n' ) {
					characters.push_back( { U'\n', r, g, b } );
				} else if ( token == 's' ) {
					r = style.r, g = style.g, b = style.b;
				} else if ( token != 0 ) {
					TokenColour( token, r, g, b );
				}
				i = end;
				continue;
			}
		}

		characters.push_back( { codes[i] == U'\r' ? U' ' : codes[i], r, g, b } );
	}
	return characters;
}

std::vector<ScreenDraw::Line> ScreenDraw::Wrap( const std::vector<Character> & characters, const Atlas & atlas, float unitX, float limit ) const {

	std::vector<Line> lines;
	size_t begin = 0, lastSpace = SIZE_MAX;
	float width = 0, widthAtSpace = 0;

	for ( size_t i = 0; i < characters.size(); i++ ) {

		const char32_t code = characters[i].code;
		if ( code == U'\n' ) {
			lines.push_back( { begin, i, width } );
			begin = i + 1;
			width = 0;
			lastSpace = SIZE_MAX;
			continue;
		}

		const float advance = atlas.Find( code ).advance * unitX;
		if ( code == U' ' ) {
			lastSpace = i;
			widthAtSpace = width;
		} else if ( width + advance > limit && lastSpace != SIZE_MAX ) {
			lines.push_back( { begin, lastSpace, widthAtSpace } );
			begin = lastSpace + 1;
			width = 0;
			for ( size_t k = begin; k < i; k++ ) width += atlas.Find( characters[k].code ).advance * unitX;
			lastSpace = SIZE_MAX;
		}
		width += advance;
	}

	lines.push_back( { begin, characters.size(), width } );
	return lines;
}

float ScreenDraw::WrapLimit( float x ) const {

	const float limit = m_style.justification == 1 ? m_style.wrapEnd - x : m_style.wrapEnd - m_style.wrapStart;
	return limit > 0.001f ? limit : 1.0f;
}

void ScreenDraw::DrawTextCommand( float x, float y ) {

	if ( m_text.empty() || !EnsureAtlases() ) {
		return;
	}

	float screenWidth, screenHeight;
	ScreenSize( screenWidth, screenHeight );

	const Atlas & atlas = ChooseAtlas( m_style, screenHeight );
	const float pixels = m_style.scale * LineHeightPerScale * EmPerLineHeight * screenHeight / atlas.em;
	const float unitX = pixels / screenWidth, unitY = pixels / screenHeight;
	const float lineHeight = m_style.scale * LineHeightPerScale;

	const std::vector<Character> characters = Parse( m_text, m_style );
	const std::vector<Line> lines = Wrap( characters, atlas, unitX, WrapLimit( x ) );

	const float px = 1.0f / screenWidth, py = 1.0f / screenHeight;
	const float edge = (std::max)( 1.0f, pixels * atlas.em / 24.0f );

	std::vector<std::pair<float, float>> passes;
	if ( m_style.outline ) {
		passes = { { -edge * px, 0.0f }, { edge * px, 0.0f }, { 0.0f, -edge * py }, { 0.0f, edge * py } };
	} else if ( m_style.shadow ) {
		passes = { { edge * px, edge * py } };
	}
	passes.push_back( { 0.0f, 0.0f } );

	std::vector<OverlayQuad> & quads = CurrentLayer().building;

	for ( size_t pass = 0; pass < passes.size(); pass++ ) {

		const bool main = pass + 1 == passes.size();
		for ( size_t l = 0; l < lines.size(); l++ ) {

			const Line & line = lines[l];
			float pen = m_style.justification == 0 ? x - line.width * 0.5f : m_style.justification == 2 ? m_style.wrapEnd - line.width : x;
			pen = std::round( pen * screenWidth ) / screenWidth + passes[pass].first;
			const float top = std::round( ( y + l * lineHeight ) * screenHeight ) / screenHeight + passes[pass].second - unitY;

			for ( size_t i = line.begin; i < line.end; i++ ) {

				const Character & character = characters[i];
				const Glyph & glyph = atlas.Find( character.code );
				if ( character.code != U' ' && glyph.width > 2.0f ) {
					OverlayQuad quad;
					quad.texture = atlas.texture;
					quad.left = pen + glyph.offset * unitX;
					quad.right = quad.left + glyph.width * unitX;
					quad.top = top;
					quad.bottom = top + atlas.height * unitY;
					quad.u0 = glyph.u0, quad.v0 = glyph.v0, quad.u1 = glyph.u1, quad.v1 = glyph.v1;
					quad.r = main ? character.r : 0.0f;
					quad.g = main ? character.g : 0.0f;
					quad.b = main ? character.b : 0.0f;
					quad.a = m_style.a;
					quads.push_back( quad );
				}
				pen += glyph.advance * unitX;
			}
		}
	}
}

float ScreenDraw::TextWidth() {

	if ( m_text.empty() || !EnsureAtlases() ) {
		return 0.0f;
	}

	float screenWidth, screenHeight;
	ScreenSize( screenWidth, screenHeight );

	const Atlas & atlas = ChooseAtlas( m_style, screenHeight );
	const float unitX = m_style.scale * LineHeightPerScale * EmPerLineHeight * screenHeight / atlas.em / screenWidth;

	float width = 0.0f;
	for ( const Line & line : Wrap( Parse( m_text, m_style ), atlas, unitX, FLT_MAX ) ) {
		width = (std::max)( width, line.width );
	}
	return width;
}

int ScreenDraw::LineCount( float x ) {

	if ( m_text.empty() || !EnsureAtlases() ) {
		return 0;
	}

	float screenWidth, screenHeight;
	ScreenSize( screenWidth, screenHeight );

	const Atlas & atlas = ChooseAtlas( m_style, screenHeight );
	const float unitX = m_style.scale * LineHeightPerScale * EmPerLineHeight * screenHeight / atlas.em / screenWidth;
	return static_cast<int>( Wrap( Parse( m_text, m_style ), atlas, unitX, WrapLimit( x ) ).size() );
}

int ScreenDraw::WhiteTexture() {

	if ( m_white < 0 ) {
		const uint8_t white[4 * 4 * 4] = { 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
			255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
			255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
			255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255 };
		m_white = ScriptEngine::Get().GetOverlay().CreateTexture( white, 4, 4, GetOurModuleHandle() );
	}
	return m_white;
}

// A texture comes from textures\<dictionary>\<name>.png beside OpenVHook, or from a built-in stand-in.
int ScreenDraw::SpriteTexture( const std::string & dict, const std::string & name ) {

	const std::string key = Lower( dict ) + "/" + Lower( name );
	if ( auto known = m_sprites.find( key ); known != m_sprites.end() ) {
		return known->second;
	}

	Overlay & overlay = ScriptEngine::Get().GetOverlay();
	int texture = -1;

	const std::string path = GetOurModuleFolder() + "\\textures\\" + dict + "\\" + name + ".png";
	if ( GetFileAttributesW( Utf8ToWide( path ).c_str() ) != INVALID_FILE_ATTRIBUTES ) {
		texture = overlay.CreateTexture( path.c_str(), GetOurModuleHandle() );
	} else if ( const StandInImage image = StandIn( Lower( dict ), Lower( name ) ); !image.empty() ) {
		texture = overlay.CreateTexture( image.pixels.data(), image.width, image.height, GetOurModuleHandle() );
	}

	if ( texture < 0 ) {
		LOG_WARNING( "ScreenDraw: no texture for sprite %s/%s; put %s to draw it", dict.c_str(), name.c_str(), path.c_str() );
	}

	m_sprites.emplace( key, texture );
	return texture;
}

bool ScreenDraw::HasDictionary( const std::string & dict ) const {

	const std::string lower = Lower( dict );
	if ( lower == "commonmenu" || lower == "mprankbadge" || lower == "mp_menu_glare" ) {
		return true;
	}

	const DWORD attributes = GetFileAttributesW( Utf8ToWide( GetOurModuleFolder() + "\\textures\\" + dict ).c_str() );
	return attributes != INVALID_FILE_ATTRIBUTES && ( attributes & FILE_ATTRIBUTE_DIRECTORY ) != 0;
}

ScreenDraw::Layer & ScreenDraw::CurrentLayer() {

	const void * script = m_drawingFor != nullptr ? m_drawingFor : Script::Current();
	auto found = std::ranges::find( m_layers, script, &Layer::script );
	if ( found != m_layers.end() ) {
		return *found;
	}

	Layer & layer = m_layers.emplace_back();
	layer.script = script;
	layer.lastTick = GetTickCount64();
	return layer;
}

void ScreenDraw::Submit() {

	std::vector<OverlayQuad> quads;
	for ( const Layer & layer : m_layers ) {
		quads.insert( quads.end(), layer.shown.begin(), layer.shown.end() );
		quads.insert( quads.end(), layer.toasts.begin(), layer.toasts.end() );
	}

	if ( quads.size() > MaxOverlayQuads ) {
		static bool reported = false;
		if ( !reported ) {
			LOG_WARNING( "ScreenDraw: scripts drew %zu quads in one frame; the overlay draws the first %u", quads.size(), MaxOverlayQuads );
			reported = true;
		}
	}

	ScriptEngine::Get().GetOverlay().SubmitQuads( std::move( quads ) );
}

int ScreenDraw::PostToast( bool subtitle, ULONGLONG milliseconds ) {

	if ( m_text.empty() ) {
		return 0;
	}

	const void * script = Script::Current();
	if ( subtitle ) {
		std::erase_if( m_toasts, [&]( const Toast & toast ) { return toast.subtitle && toast.script == script; } );
	} else if ( std::ranges::count_if( m_toasts, [&]( const Toast & toast ) { return !toast.subtitle && toast.script == script; } ) >= MaxFeedPosts ) {
		m_toasts.erase( std::ranges::find_if( m_toasts, [&]( const Toast & toast ) { return !toast.subtitle && toast.script == script; } ) );
	}

	Toast & toast = m_toasts.emplace_back();
	toast.script = script;
	toast.id = ++m_lastToast;
	toast.text = m_text;
	toast.until = GetTickCount64() + milliseconds;
	toast.subtitle = subtitle;
	return toast.id;
}

bool ScreenDraw::DrawToasts( const void * script, ULONGLONG now ) {

	std::erase_if( m_toasts, [&]( const Toast & toast ) { return toast.until <= now; } );

	const bool any = std::ranges::any_of( m_toasts, [&]( const Toast & toast ) { return toast.script == script; } );
	const auto found = std::ranges::find( m_layers, script, &Layer::script );
	if ( !any ) {
		if ( found == m_layers.end() || found->toasts.empty() ) {
			return false;
		}

		found->toasts.clear();
		return true;
	}

	const Style savedStyle = m_style;
	const std::string savedText = m_text;
	m_drawingFor = script;

	// The text commands add to the layer's frame quads, which are set aside while the notifications are drawn.
	std::vector<OverlayQuad> frame;
	frame.swap( CurrentLayer().building );

	// Notifications stack upwards from above the radar, the newest lowest, as Grand Theft Auto V's feed does.
	float bottom = FeedBottom;
	bool full = false;
	for ( auto toast = m_toasts.rbegin(); toast != m_toasts.rend(); ++toast ) {
		if ( toast->script != script ) {
			continue;
		}

		m_text = toast->text;
		m_style = {};

		if ( toast->subtitle ) {
			m_style.scale = 0.5f;
			m_style.justification = 0;
			m_style.outline = true;
			DrawTextCommand( 0.5f, SubtitleTop );
			continue;
		}

		m_style.scale = FeedScale;
		m_style.wrapStart = FeedLeft + FeedPadding;
		m_style.wrapEnd = FeedLeft + FeedWidth - FeedPadding;
		const float height = ( std::max )( 1, LineCount( m_style.wrapStart ) ) * FeedScale * LineHeightPerScale + 3.0f * FeedPadding;
		if ( full || bottom - height < FeedTop ) {
			full = true;
			continue;
		}

		OverlayQuad box;
		box.texture = WhiteTexture();
		box.left = FeedLeft, box.right = FeedLeft + FeedWidth;
		box.top = bottom - height, box.bottom = bottom;
		box.r = box.g = box.b = 0.0f, box.a = 0.72f;
		CurrentLayer().building.push_back( box );

		DrawTextCommand( m_style.wrapStart, box.top + FeedPadding );
		bottom = box.top - FeedPadding;
	}

	Layer & layer = CurrentLayer();
	layer.toasts.swap( layer.building );
	layer.building.swap( frame );

	m_drawingFor = nullptr;
	m_style = savedStyle;
	m_text = savedText;
	return true;
}

void ScreenDraw::EndTick( const void * script, bool ran ) {

	const ULONGLONG now = GetTickCount64();
	bool changed = false;

	// A notification outlives the frame it was posted in, so it is drawn while its script waits as well.
	changed = DrawToasts( script, now );

	if ( auto found = std::ranges::find( m_layers, script, &Layer::script ); found != m_layers.end() ) {
		found->lastTick = now;
		if ( ran ) {
			changed |= !found->building.empty() || !found->shown.empty();
			found->shown.swap( found->building );
			found->building.clear();
		} else if ( !found->shown.empty() ) {
			found->shown.clear();
			changed = true;
		}
	}

	const auto stale = std::ranges::remove_if( m_layers, [&]( const Layer & layer ) { return now - layer.lastTick > LayerLifetime; } );
	if ( !stale.empty() ) {
		for ( const Layer & layer : stale ) {
			std::erase_if( m_toasts, [&]( const Toast & toast ) { return toast.script == layer.script; } );
		}

		m_layers.erase( stale.begin(), stale.end() );
		changed = true;
	}

	if ( changed ) {
		Submit();
	}
}

uint64_t * ScreenDraw::Invoke( Native native, NativeContext & context ) {

	// The results can share the arguments' storage, so the arguments are taken first.
	const uint64_t * const pushed = reinterpret_cast<const uint64_t *>( context.GetArgumentPointer() );
	const uint32_t pushedCount = static_cast<uint32_t>( context.GetArgumentCount() );
	uint64_t arguments[MaxArguments] = {};
	std::copy_n( pushed, (std::min)( pushedCount, MaxArguments ), arguments );
	const auto argument = [&]( uint32_t index ) { return arguments[index]; };
	const auto real = [&]( uint32_t index ) { return SlotFloat( arguments[index] ); };

	uint64_t * const results = reinterpret_cast<uint64_t *>( context.GetResultPointer() );
	results[0] = 0;
	results[1] = 0;
	results[2] = 0;

	switch ( native ) {

		case Native::DrawRect: {

			OverlayQuad quad;
			quad.texture = WhiteTexture();
			quad.left = real( 0 ) - real( 2 ) * 0.5f;
			quad.right = real( 0 ) + real( 2 ) * 0.5f;
			quad.top = real( 1 ) - real( 3 ) * 0.5f;
			quad.bottom = real( 1 ) + real( 3 ) * 0.5f;
			quad.r = Channel( argument( 4 ) ), quad.g = Channel( argument( 5 ) ), quad.b = Channel( argument( 6 ) ), quad.a = Channel( argument( 7 ) );
			CurrentLayer().building.push_back( quad );
			break;
		}

		case Native::DrawSprite: {

			const int texture = SpriteTexture( SlotString( argument( 0 ) ), SlotString( argument( 1 ) ) );
			if ( texture < 0 ) {
				break;
			}

			OverlayQuad quad;
			quad.texture = texture;
			quad.left = real( 2 ) - real( 4 ) * 0.5f;
			quad.right = real( 2 ) + real( 4 ) * 0.5f;
			quad.top = real( 3 ) - real( 5 ) * 0.5f;
			quad.bottom = real( 3 ) + real( 5 ) * 0.5f;
			quad.rotation = real( 6 ) * 3.14159265f / 180.0f;
			quad.r = Channel( argument( 7 ) ), quad.g = Channel( argument( 8 ) ), quad.b = Channel( argument( 9 ) ), quad.a = Channel( argument( 10 ) );
			CurrentLayer().building.push_back( quad );
			break;
		}

		case Native::TextFont:				m_style.font = static_cast<int>( argument( 0 ) ); break;
		case Native::TextScale:				m_style.scale = real( 1 ); break;
		case Native::TextCentre:			if ( argument( 0 ) & 0xFF ) m_style.justification = 0; else if ( m_style.justification == 0 ) m_style.justification = 1; break;
		case Native::TextRightJustify:		if ( argument( 0 ) & 0xFF ) m_style.justification = 2; else if ( m_style.justification == 2 ) m_style.justification = 1; break;
		case Native::TextJustification:		m_style.justification = std::clamp( static_cast<int>( argument( 0 ) ), 0, 2 ); break;
		case Native::TextWrap:				m_style.wrapStart = real( 0 ), m_style.wrapEnd = real( 1 ); break;
		case Native::TextOutline:			m_style.outline = true; break;
		case Native::TextDropShadow:		m_style.shadow = true; break;
		case Native::TextDropShadowColour:	m_style.shadow = static_cast<int>( argument( 0 ) ) > 0 && static_cast<int>( argument( 4 ) ) > 0; break;
		case Native::TextIgnored:			break;

		case Native::TextColour:
			m_style.r = Channel( argument( 0 ) ), m_style.g = Channel( argument( 1 ) ), m_style.b = Channel( argument( 2 ) ), m_style.a = Channel( argument( 3 ) );
			break;

		case Native::BeginText:
			m_text.clear();
			break;

		case Native::AddString:		m_text += SlotString( argument( 0 ) ); break;
		case Native::AddInteger:	m_text += std::to_string( static_cast<int>( argument( 0 ) ) ); break;

		case Native::AddFloat: {

			char buffer[64];
			snprintf( buffer, sizeof( buffer ), "%.*f", std::clamp( static_cast<int>( argument( 1 ) ), 0, 9 ), real( 0 ) );
			m_text += buffer;
			break;
		}

		case Native::EndDisplayText:
			DrawTextCommand( real( 0 ), real( 1 ) );
			m_style = {};
			break;

		// Long enough to read: Grand Theft Auto V times a notification by its length.
		case Native::EndFeedPost:
			results[0] = static_cast<uint32_t>( PostToast( false, std::clamp<ULONGLONG>( 3500 + 55 * m_text.size(), 4000, 10000 ) ) );
			m_style = {};
			break;

		case Native::EndSubtitle:
			PostToast( true, static_cast<ULONGLONG>( std::clamp( static_cast<int>( argument( 0 ) ), 500, 30000 ) ) );
			m_style = {};
			break;

		case Native::RemoveFeedPost:
			std::erase_if( m_toasts, [&]( const Toast & toast ) { return !toast.subtitle && toast.id == static_cast<int>( argument( 0 ) ); } );
			break;

		case Native::EndWidth:			results[0] = FloatSlot( TextWidth() ); break;
		case Native::EndLineCount:		results[0] = static_cast<uint32_t>( LineCount( real( 0 ) ) ); break;
		case Native::TextScaleHeight:	results[0] = FloatSlot( real( 0 ) * LineHeightPerScale ); break;
		case Native::HasTextureDict:	results[0] = HasDictionary( SlotString( argument( 0 ) ) ) ? 1 : 0; break;

		// Menus size and place sprites by the pixel size Grand Theft Auto V's own texture has.
		case Native::TextureResolution: {

			std::string name = SlotString( argument( 1 ) );
			std::ranges::transform( name, name.begin(), []( unsigned char c ) { return static_cast<char>( std::tolower( c ) ); } );
			const bool halfSize = name == "arrowleft" || name == "arrowright" || name.ends_with( "_32" );
			const std::string dict = Lower( SlotString( argument( 0 ) ) );
			const float size = StandIn( dict, name ).empty() ? 0.0f : dict == "mprankbadge" ? 21.0f : halfSize ? 32.0f : 64.0f;
			results[0] = FloatSlot( size );
			results[1] = FloatSlot( size );
			results[2] = 0;
			break;
		}

		default:
			break;
	}

	return results;
}
