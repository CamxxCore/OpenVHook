#include "DeviceControls.h"

#include <algorithm>
#include <cstring>

namespace {

	constexpr uint64_t IsDisabledControlPressed = 0xE2587F8CBBD87B1D;
	constexpr uint64_t IsDisabledControlJustPressed = 0x91AEF906BCA88877;
	constexpr uint64_t IsDisabledControlJustReleased = 0x305C8DCD79DA8B0F;
	constexpr uint64_t GetDisabledControlNormal = 0x11E65974A982637C;

	enum class Axis : uint8_t { None, CursorX, CursorY, WheelUp, WheelDown, LookX, LookY };

	// Mouse counts in one unit of a look control, and the most units one tick reports.
	constexpr float LookCountsPerUnit = 50.0f;
	constexpr float LookUnitLimit = 2.0f;

	struct Binding {
		uint16_t	control;
		uint8_t		keys[3];
		Axis		axis;
	};

	// Grand Theft Auto V's default keyboard and mouse bindings, by control index.
	constexpr Binding Bindings[] = {
		{ 1, {}, Axis::LookX },									// INPUT_LOOK_LR
		{ 2, {}, Axis::LookY },									// INPUT_LOOK_UD
		{ 24, { VK_LBUTTON }, Axis::None },						// INPUT_ATTACK
		{ 25, { VK_RBUTTON }, Axis::None },						// INPUT_AIM
		{ 32, { 'W' }, Axis::None },							// INPUT_MOVE_UP_ONLY
		{ 33, { 'S' }, Axis::None },							// INPUT_MOVE_DOWN_ONLY
		{ 34, { 'A' }, Axis::None },							// INPUT_MOVE_LEFT_ONLY
		{ 35, { 'D' }, Axis::None },							// INPUT_MOVE_RIGHT_ONLY
		{ 172, { VK_UP }, Axis::None },							// INPUT_CELLPHONE_UP
		{ 173, { VK_DOWN }, Axis::None },						// INPUT_CELLPHONE_DOWN
		{ 174, { VK_LEFT }, Axis::None },						// INPUT_CELLPHONE_LEFT
		{ 175, { VK_RIGHT }, Axis::None },						// INPUT_CELLPHONE_RIGHT
		{ 176, { VK_RETURN, VK_LBUTTON }, Axis::None },			// INPUT_CELLPHONE_SELECT
		{ 177, { VK_BACK, VK_ESCAPE, VK_RBUTTON }, Axis::None },	// INPUT_CELLPHONE_CANCEL
		{ 187, { VK_DOWN }, Axis::None },						// INPUT_FRONTEND_DOWN
		{ 188, { VK_UP }, Axis::None },							// INPUT_FRONTEND_UP
		{ 189, { VK_LEFT }, Axis::None },						// INPUT_FRONTEND_LEFT
		{ 190, { VK_RIGHT }, Axis::None },						// INPUT_FRONTEND_RIGHT
		{ 191, { VK_RETURN }, Axis::None },						// INPUT_FRONTEND_RDOWN
		{ 192, { VK_TAB }, Axis::None },						// INPUT_FRONTEND_RUP
		{ 194, { VK_BACK, VK_ESCAPE }, Axis::None },			// INPUT_FRONTEND_RRIGHT
		{ 199, { 'P' }, Axis::None },							// INPUT_FRONTEND_PAUSE
		{ 200, { VK_ESCAPE }, Axis::None },						// INPUT_FRONTEND_PAUSE_ALTERNATE
		{ 201, { VK_RETURN }, Axis::None },						// INPUT_FRONTEND_ACCEPT
		{ 202, { VK_BACK, VK_ESCAPE }, Axis::None },			// INPUT_FRONTEND_CANCEL
		{ 203, { VK_SPACE }, Axis::None },						// INPUT_FRONTEND_X
		{ 204, { VK_TAB }, Axis::None },						// INPUT_FRONTEND_Y
		{ 205, { 'Q' }, Axis::None },							// INPUT_FRONTEND_LB
		{ 206, { 'E' }, Axis::None },							// INPUT_FRONTEND_RB
		{ 237, { VK_LBUTTON }, Axis::None },					// INPUT_CURSOR_ACCEPT
		{ 238, { VK_RBUTTON }, Axis::None },					// INPUT_CURSOR_CANCEL
		{ 239, {}, Axis::CursorX },								// INPUT_CURSOR_X
		{ 240, {}, Axis::CursorY },								// INPUT_CURSOR_Y
		{ 241, {}, Axis::WheelUp },								// INPUT_CURSOR_SCROLL_UP
		{ 242, {}, Axis::WheelDown },							// INPUT_CURSOR_SCROLL_DOWN
	};

	const Binding * Find( uint32_t control ) {

		for ( const Binding & binding : Bindings ) {
			if ( binding.control == control ) {
				return &binding;
			}
		}
		return nullptr;
	}

	bool Held( const Binding & binding, const InputHook::DeviceState & state ) {

		for ( uint8_t key : binding.keys ) {
			if ( key != 0 && state.down[key] ) {
				return true;
			}
		}
		return false;
	}

	// Whether a key of the binding went down, or with released set came up, between the two reads.
	bool Changed( const Binding & binding, const InputHook::DeviceState & now, const InputHook::DeviceState & before, bool released ) {

		for ( uint8_t key : binding.keys ) {
			if ( key == 0 ) {
				continue;
			}
			if ( released ? now.releases[key] != before.releases[key] || ( !now.down[key] && before.down[key] )
				: now.presses[key] != before.presses[key] || ( now.down[key] && !before.down[key] ) ) {
				return true;
			}
		}
		return false;
	}

	float LookUnits( int64_t now, int64_t before ) {

		return std::clamp( ( now - before ) / LookCountsPerUnit, -LookUnitLimit, LookUnitLimit );
	}

	// A wheel has no held state: it counts as pressed for the tick in which it turned.
	bool Turned( const Binding & binding, const InputHook::DeviceState & now, const InputHook::DeviceState & before ) {

		return binding.axis == Axis::WheelUp ? now.wheelUp != before.wheelUp
			: binding.axis == Axis::WheelDown ? now.wheelDown != before.wheelDown
			: false;
	}
}

bool DeviceControls::Answer( uint64_t nativeV, uint32_t control, const void * script, uint64_t & result ) {

	if ( nativeV != IsDisabledControlPressed && nativeV != IsDisabledControlJustPressed
		&& nativeV != IsDisabledControlJustReleased && nativeV != GetDisabledControlNormal ) {
		return false;
	}

	const Binding * const binding = Find( control );
	if ( binding == nullptr ) {
		return false;
	}

	std::lock_guard lock( m_lock );
	const auto [entry, added] = m_ticks.try_emplace( script );
	Tick & tick = entry->second;
	if ( !tick.sampled ) {
		InputHook::ReadDevices( tick.now );
		tick.sampled = true;
	}
	if ( added ) {
		tick.before = tick.now;
	}

	const bool wheel = binding->axis == Axis::WheelUp || binding->axis == Axis::WheelDown;
	const bool pressed = wheel ? Turned( *binding, tick.now, tick.before ) : Changed( *binding, tick.now, tick.before, false );
	const bool released = !wheel && Changed( *binding, tick.now, tick.before, true );
	const bool held = pressed || ( !wheel && Held( *binding, tick.now ) );

	if ( nativeV == GetDisabledControlNormal ) {
		const float value = binding->axis == Axis::CursorX ? tick.now.cursorX
			: binding->axis == Axis::CursorY ? tick.now.cursorY
			: binding->axis == Axis::LookX ? LookUnits( tick.now.movedX, tick.before.movedX )
			: binding->axis == Axis::LookY ? LookUnits( tick.now.movedY, tick.before.movedY )
			: held ? 1.0f : 0.0f;
		result = 0;
		std::memcpy( &result, &value, sizeof( value ) );
	} else if ( nativeV == IsDisabledControlPressed ) {
		result = held ? 1 : 0;
	} else if ( nativeV == IsDisabledControlJustPressed ) {
		result = pressed ? 1 : 0;
	} else {
		result = released ? 1 : 0;
	}

	// A script on a thread of its own has no tick to end.
	if ( script == nullptr ) {
		tick.before = tick.now;
		tick.sampled = false;
	}
	return true;
}

void DeviceControls::EndTick( const void * script ) {

	std::lock_guard lock( m_lock );
	const auto found = m_ticks.find( script );
	if ( found == m_ticks.end() ) {
		return;
	}

	Tick & tick = found->second;
	if ( !tick.sampled ) {
		InputHook::ReadDevices( tick.now );
	}
	tick.before = tick.now;
	tick.sampled = false;
}
