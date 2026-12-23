#pragma once

#include "..\DirectXHook\Overlay.h"
#include "..\Scripting\NativeInvoker.h"

#include <array>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// Draws Grand Theft Auto V's 2D natives, which Grand Theft Auto VI has no counterpart for, through the overlay's 2D
// batch: rectangles, sprites and text. Each script's calls of one tick replace what that script drew the tick before.
class ScreenDraw {
public:

	enum class Native : uint8_t {
		None,
		DrawRect,
		DrawSprite,
		TextFont,
		TextScale,
		TextColour,
		TextCentre,
		TextRightJustify,
		TextJustification,
		TextWrap,
		TextOutline,
		TextDropShadow,
		TextDropShadowColour,
		TextIgnored,		// SET_TEXT_EDGE, SET_TEXT_LEADING, SET_TEXT_PROPORTIONAL: no effect on the overlay's text
		BeginText,			// any BEGIN_TEXT_COMMAND_* this draws or measures
		EndDisplayText,
		EndWidth,
		EndLineCount,
		AddString,
		AddInteger,
		AddFloat,
		TextScaleHeight,
		EndFeedPost,		// END_TEXT_COMMAND_THEFEED_POST_TICKER and _MESSAGETEXT: a notification above the radar
		EndSubtitle,		// END_TEXT_COMMAND_PRINT: a line at the bottom of the screen for a time
		RemoveFeedPost,
		HasTextureDict,
		TextureResolution,
	};

	// None for a hash that is not the SDK hash of a native this draws.
	static Native	Find( uint64_t hash );

	uint64_t *		Invoke( Native native, NativeContext & context );

	void			EndTick( const void * script, bool ran );

private:

	struct Style {
		int		font = 0;
		float	scale = 1.0f;
		float	r = 1, g = 1, b = 1, a = 1;
		int		justification = 1;	// 0 centre, 1 left, 2 right
		float	wrapStart = 0.0f, wrapEnd = 1.0f;
		bool	outline = false;
		bool	shadow = false;
	};

	// Atlas pixels; the quad of a glyph starts offset pixels right of the pen and is width wide.
	struct Glyph {
		float	u0 = 0, v0 = 0, u1 = 0, v1 = 0;
		float	offset = 0, width = 0, advance = 0;
	};

	struct Atlas {
		int									texture = -1;
		float								em = 0;
		float								height = 0;
		std::unordered_map<char32_t, Glyph>	glyphs;

		const Glyph &	Find( char32_t code ) const;
	};

	struct Character {
		char32_t	code;
		float		r, g, b;
	};

	struct Line {
		size_t	begin, end;
		float	width;
	};

	// A notification or subtitle a script posted: Grand Theft Auto V keeps these on screen by itself, so they are drawn
	// with the posting script's layer on each of its ticks until they run out.
	struct Toast {
		const void *	script = nullptr;
		int				id = 0;
		std::string		text;
		ULONGLONG		until = 0;
		bool			subtitle = false;
	};

	struct Layer {
		const void *				script = nullptr;
		std::vector<OverlayQuad>	building;
		std::vector<OverlayQuad>	shown;
		std::vector<OverlayQuad>	toasts;
		ULONGLONG					lastTick = 0;
	};

	static constexpr int FamilyCount = 5;
	static constexpr std::array<int, 4> AtlasSizes = { 16, 24, 36, 56 };

	bool			EnsureAtlases();
	static void		BuildAtlases( std::vector<std::vector<uint8_t>> & pixels, std::vector<Atlas> & atlases, std::vector<int> & widths );
	const Atlas &	ChooseAtlas( const Style & style, float screenHeight ) const;

	void			ScreenSize( float & width, float & height ) const;
	std::vector<Character>	Parse( const std::string & text, const Style & style ) const;
	std::vector<Line>		Wrap( const std::vector<Character> & characters, const Atlas & atlas, float unitX, float limit ) const;
	float			WrapLimit( float x ) const;

	void			DrawTextCommand( float x, float y );
	float			TextWidth();
	int				LineCount( float x );

	int				WhiteTexture();
	int				SpriteTexture( const std::string & dict, const std::string & name );
	bool			HasDictionary( const std::string & dict ) const;

	Layer &			CurrentLayer();
	int				PostToast( bool subtitle, ULONGLONG milliseconds );
	bool			DrawToasts( const void * script, ULONGLONG now );
	void			Submit();

	Style						m_style;
	std::string					m_text;

	std::once_flag				m_atlasOnce;
	bool						m_atlasesReady = false;
	std::vector<Atlas>			m_atlases;

	int							m_white = -1;
	std::unordered_map<std::string, int>	m_sprites;
	std::unordered_set<std::string>			m_missingDictionaries;

	std::vector<Layer>			m_layers;
	const void *				m_drawingFor = nullptr;
	std::vector<Toast>			m_toasts;
	int							m_lastToast = 0;
};
