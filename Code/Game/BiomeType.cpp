#include "Game/BiomeType.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::vector<std::string> const& GetBiomeNames()
{
	static std::vector<std::string> const biomeList =
	{
		"Unknown",

		// Oceans
		"Ocean",
		"Cold Ocean",
		"Lukewarm Ocean",
		"Warm Ocean",
		"Frozen Ocean",
		"Deep Ocean",
		"Deep Cold Ocean",
		"Deep Lukewarm Ocean",
		"Deep Frozen Ocean",

		// Rivers / Shores
		"River",
		"Frozen River",
		"Beach",
		"Snowy Beach",
		"Stony Shore",

		// Plains
		"Plains",
		"Sunflower Plains",
		"Snowy Plains",
		"Ice Spikes",

		// Forests
		"Forest",
		"Flower Forest",
		"Birch Forest",
		"Old Growth Birch Forest",
		"Dark Forest",
		"Cherry Grove",
		"Pale Garden",

		// Taiga
		"Taiga",
		"Snowy Taiga",
		"Old Growth Pine Taiga",
		"Old Growth Spruce Taiga",

		// Jungle
		"Jungle",
		"Sparse Jungle",
		"Bamboo Jungle",

		// Swamps
		"Swamp",
		"Mangrove Swamp",

		// Savanna
		"Savanna",
		"Savanna Plateau",
		"Windswept Savanna",

		// Desert / Badlands
		"Desert",
		"Badlands",
		"Wooded Badlands",
		"Eroded Badlands",

		// Windswept terrain
		"Windswept Hills",
		"Windswept Forest",
		"Windswept Gravelly Hills",

		// Mountain biomes
		"Meadow",
		"Grove",
		"Snowy Slopes",
		"Jagged Peaks",
		"Frozen Peaks",
		"Stony Peaks",

		// Special
		"Mushroom Fields",

		// Cave biomes
		"Lush Caves",
		"Dripstone Caves",
		"Deep Dark"
	};

	return biomeList;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::vector<std::string> const& GetBiomeNames_NoSpacing()
{
	static std::vector<std::string> const biomeList =
	{
		"Unknown",

		// Oceans
		"Ocean",
		"ColdOcean",
		"LukewarmOcean",
		"WarmOcean",
		"FrozenOcean",
		"DeepOcean",
		"DeepColdOcean",
		"DeepLukewarmOcean",
		"DeepFrozenOcean",

		// Rivers / Shores
		"River",
		"FrozenRiver",
		"Beach",
		"SnowyBeach",
		"StonyShore",

		// Plains
		"Plains",
		"SunflowerPlains",
		"SnowyPlains",
		"IceSpikes",

		// Forests
		"Forest",
		"FlowerForest",
		"BirchForest",
		"OldGrowthBirchForest",
		"DarkForest",
		"CherryGrove",
		"PaleGarden",

		// Taiga
		"Taiga",
		"SnowyTaiga",
		"OldGrowthPineTaiga",
		"OldGrowthSpruceTaiga",

		// Jungle
		"Jungle",
		"SparseJungle",
		"BambooJungle",

		// Swamps
		"Swamp",
		"MangroveSwamp",

		// Savanna
		"Savanna",
		"SavannaPlateau",
		"WindsweptSavanna",

		// Desert / Badlands
		"Desert",
		"Badlands",
		"WoodedBadlands",
		"ErodedBadlands",

		// Windswept terrain
		"WindsweptHills",
		"WindsweptForest",
		"WindsweptGravellyHills",

		// Mountain biomes
		"Meadow",
		"Grove",
		"SnowySlopes",
		"JaggedPeaks",
		"FrozenPeaks",
		"StonyPeaks",

		// Special
		"MushroomFields",

		// Cave biomes
		"LushCaves",
		"DripstoneCaves",
		"DeepDark"
	};
	return biomeList;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::string const& GetBiomeNameFromBiomeType(BiomeType biomeType)
{
	int biomeIndex = (int)biomeType;
	int biomeCount = (int)BiomeType::NUM_BIOME_TYPES;

	if (biomeIndex < 0 || biomeIndex >= biomeCount)
	{
		biomeIndex = static_cast<int>(BiomeType::UNKNOWN);
	}

	std::vector<std::string> const& biomeList = GetBiomeNames();
	return biomeList[biomeIndex];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::string const& GetBiomeNameFromBiomeType_NoSpacing(BiomeType biomeType)
{
	int biomeIndex = (int)biomeType;
	int biomeCount = (int)BiomeType::NUM_BIOME_TYPES;

	if (biomeIndex < 0 || biomeIndex >= biomeCount)
	{
		biomeIndex = static_cast<int>(BiomeType::UNKNOWN);
	}

	std::vector<std::string> const& biomeList = GetBiomeNames_NoSpacing();
	return biomeList[biomeIndex];
}