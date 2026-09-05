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
	BEDROCK = 7,
	WATER = 9,
	LAVA = 11,
	SAND = 12,
	GOLD_ORE = 14,
	IRON_ORE = 15,
	COAL_ORE = 16,
	OBSIDIAN = 49,
	DIAMOND_ORE = 56,
	ICE = 79,
	GLOWSTONE = 89,
	CHISELED_STONE_BRICKS = 98
};

class Block
{
public:
	Block() = default;
	Block(unsigned char blockData);
	~Block();

public:
	unsigned char m_blockData = 0;
};