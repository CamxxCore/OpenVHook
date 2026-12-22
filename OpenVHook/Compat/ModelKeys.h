#pragma once

#include <cstdint>

// Grand Theft Auto V scripts name a model by the 32-bit hash of its name; Grand Theft Auto VI identifies it by a
// 64-bit key that the name hash does not determine.
namespace ModelKeys {

	// The key of the model whose name has the hash; 0 for a hash that names no known model.
	uint64_t	FindKey( uint32_t nameHash );

	// The name hash of the model with the key; 0 for an unknown key.
	uint32_t	FindNameHash( uint64_t key );
}
