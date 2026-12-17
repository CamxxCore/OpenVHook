#pragma once

#include <cmath>
#include <cstring>
#include <stdint.h>

// Grand Theft Auto V scripts give and get angles in degrees; Grand Theft Auto VI natives use radians.

constexpr float DegreesPerRadian = 57.2957795f;

inline uint64_t RadiansSlot( uint64_t degreesSlot ) {

	float angle;
	std::memcpy( &angle, &degreesSlot, sizeof( angle ) );
	angle /= DegreesPerRadian;

	uint32_t bits;
	std::memcpy( &bits, &angle, sizeof( bits ) );
	return bits;
}

// Tasks take a heading of 40000 as "any heading" in both games.
inline uint64_t TaskHeadingSlot( uint64_t degreesSlot ) {

	float heading;
	std::memcpy( &heading, &degreesSlot, sizeof( heading ) );
	return heading < 40000.0f ? RadiansSlot( degreesSlot ) : degreesSlot & 0xFFFFFFFF;
}

// A heading in degrees from 0 up to 360, the range Grand Theft Auto V gives.
inline float HeadingDegrees( float radians ) {

	const float heading = std::fmod( radians * DegreesPerRadian, 360.0f );
	return heading < 0.0f ? heading + 360.0f : heading;
}
