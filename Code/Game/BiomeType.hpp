#pragma once

#include <string>
#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum class BiomeType
{
	UNKNOWN,

	// Oceans
	OCEAN,
	COLD_OCEAN,
	LUKEWARM_OCEAN,
	WARM_OCEAN,
	FROZEN_OCEAN,

	DEEP_OCEAN,
	DEEP_COLD_OCEAN,
	DEEP_LUKEWARM_OCEAN,
	DEEP_FROZEN_OCEAN,

	// Rivers / Shores
	RIVER,
	FROZEN_RIVER,

	BEACH,
	SNOWY_BEACH,
	STONY_SHORE,

	// Plains
	PLAINS,
	SUNFLOWER_PLAINS,
	SNOWY_PLAINS,
	ICE_SPIKES,

	// Forests
	FOREST,
	FLOWER_FOREST,
	BIRCH_FOREST,
	OLD_GROWTH_BIRCH_FOREST,
	DARK_FOREST,
	CHERRY_GROVE,
	PALE_GARDEN,

	// Taiga
	TAIGA,
	SNOWY_TAIGA,
	OLD_GROWTH_PINE_TAIGA,
	OLD_GROWTH_SPRUCE_TAIGA,

	// Jungle
	JUNGLE,
	SPARSE_JUNGLE,
	BAMBOO_JUNGLE,

	// Swamps
	SWAMP,
	MANGROVE_SWAMP,

	// Savanna
	SAVANNA,
	SAVANNA_PLATEAU,
	WINDSWEPT_SAVANNA,

	// Desert / Badlands
	DESERT,
	BADLANDS,
	WOODED_BADLANDS,
	ERODED_BADLANDS,

	// Windswept terrain
	WINDSWEPT_HILLS,
	WINDSWEPT_FOREST,
	WINDSWEPT_GRAVELLY_HILLS,

	// Mountain biomes
	MEADOW,
	GROVE,
	SNOWY_SLOPES,

	JAGGED_PEAKS,
	FROZEN_PEAKS,
	STONY_PEAKS,

	// Special
	MUSHROOM_FIELDS,

	// Cave biomes
	LUSH_CAVES,
	DRIPSTONE_CAVES,
	DEEP_DARK,

	NUM_BIOME_TYPES
};

std::vector<std::string> const&		GetBiomeNames();
std::vector<std::string> const&		GetBiomeNames_NoSpacing();

std::string const&					GetBiomeNameFromBiomeType(BiomeType biomeType);
std::string const&					GetBiomeNameFromBiomeType_NoSpacing(BiomeType biomeType);
