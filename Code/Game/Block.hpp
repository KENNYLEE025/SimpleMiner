#pragma once
#include <cstdint>

//-------------------------------------------------------------------------
enum BlockID
{
	// Minecraft legacy block IDs
	AIR = 0,
	STONE = 1,
	GRASS_BLOCK = 2,
	DIRT = 3,
	COBBLESTONE = 4,
	PLANK = 5,
	BEDROCK = 7,
	WATER = 9,
	LAVA = 11,
	SAND = 12,
	GRAVEL = 13,
	GOLD_ORE = 14,
	IRON_ORE = 15,
	COAL_ORE = 16,
	WOOD = 17,
	LEAVES = 18,
	SPONGE = 19,
	GLASS = 20,
	LAPIS_ORE = 21,
	LAPIS_BLOCK = 22,
	SANDSTONE = 24,
	WOOL = 35,
	GOLD_BLOCK = 41,
	OBSIDIAN = 49,
	DIAMOND_ORE = 56,
	SNOW = 78,
	ICE = 79,
	SNOW_BLOCK = 80,
	CACTUS = 81,
	PUMPKIN = 86,
	GLOWSTONE = 89,
	STAINED_GLASS = 95,
	CHISELED_STONE_BRICKS = 98,
	BROWN_MUSHROOM_BLOCK = 99,
	RED_MUSHROOM_BLOCK = 100,
	MELON = 103,

	MYCELIUM = 110,
	NETHER_BRICKS = 112,

	ENDSTONE = 121,

	REDSTONE_LAMP = 123,

	EMERALD_ORE = 129,

	REDSTONE_BLOCK = 152,
	NETHER_QUARTZ_ORE = 153,

	QUARTZ_BLOCK = 155,
	STAINED_TERRACOTTA = 159,
	PRISMARINE = 168,
	HAY_BALE = 170,
	TERRACOTTA = 172,
	COAL_BLOCK = 173,
	PACKED_ICE = 174,
	RED_SANDSTONE = 179,

	PURPUR_BLOCK = 201,

	ENDSTONE_BRICKS = 206,

	NETHER_WART_BLOCK = 214,

	RED_NETHER_BRICK = 215,

	BONE_BLOCK = 216,

	SHULKER = 219,

	GLAZED_TERRACOTTA = 235,

	// Concrete block IDs
	CONCRETE = 251,
	CONCRETE_POWDER = 252,

	// Custom block IDs
	STRIPPED_LOG = 253,
	DEEPSLATE = 254,

	LAST_BLOCK = DEEPSLATE
};

//-------------------------------------------------------------------------
class Block
{
public:
	Block() = default;
	Block(BlockID blockData);
	Block(BlockID blockData, unsigned char variant);
	~Block();

	uint8_t GetLightEmitted() const;
	uint8_t GetIndoorLight() const;
	uint8_t GetOutdoorLight() const;
	void	SetBlockDefinition(uint8_t definition);
	void	SetIndoorLight(uint8_t indoor);
	void	SetOutdoorLight(uint8_t outdoor);
	bool	IsSky() const;
	void	SetSky(bool state);
	bool	IsLightDirty() const;
	void	SetLightDirty(bool state);
	bool	IsOpaque() const;
	void	SetOpaque(bool state);
	bool	IsSolid() const;
	void	SetSolid(bool state);
	bool	IsVisible() const;
	void	SetVisible(bool state);
	void	InitializeFlags();

public:
	BlockID m_blockID = AIR;		// Base ID
	unsigned char m_variant = 0;	// Variant ID

	uint8_t m_lighting = 0;			// 0-3 = Indoor bits, 4-7 = Outdoor bits
	uint8_t m_flags = 0;			
};