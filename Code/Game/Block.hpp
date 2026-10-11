#pragma once

//-------------------------------------------------------------------------
enum BlockID
{
	// Note: This is based on Minecraft's legacy IDs
	// Link: https://minecraft-ids.grahamedgecombe.com/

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
	GLOWSTONE = 89,
	CHISELED_STONE_BRICKS = 98
};

//-------------------------------------------------------------------------
class Block
{
public:
	Block() = default;
	Block(unsigned char blockData);
	Block(unsigned char blockData, unsigned char variant);
	~Block();

public:
	unsigned char m_blockID = 0;
	unsigned char m_variant = 0;
};