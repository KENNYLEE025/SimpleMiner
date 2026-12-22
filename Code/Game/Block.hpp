#pragma once

struct Rgba8;

#include <cstdint>

//-------------------------------------------------------------------------
constexpr uint8_t INDOOR_LIGHTING_MASK			= 0x0F;
constexpr uint8_t OUTDOOR_LIGHTING_MASK			= 0xF0;

constexpr uint8_t BLOCK_BIT_MASK_IS_SKY			= 0x01;
constexpr uint8_t BLOCK_BIT_MASK_IS_LIGHT_DIRTY = 0x02;
constexpr uint8_t BLOCK_BIT_MASK_IS_FULL_OPAQUE = 0x04;
constexpr uint8_t BLOCK_BIT_MASK_IS_SOLID		= 0x08;
constexpr uint8_t BLOCK_BIT_MASK_IS_VISIBLE		= 0x10;

constexpr int MAX_BLOCK_ID = 65535;

//-------------------------------------------------------------------------
enum BlockID : int
{
	// Minecraft legacy block IDs
	INVALID_BLOCK_ID = -1,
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
	NETHERRACK = 87,
	SOUL_SAND = 88,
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
	SEA_LANTERN = 169,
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

	NOTE_BLOCK = 25,
	MOSSY_COBBLESTONE = 48,
	TUFF = 220,
	BLACKSTONE = 221,
	BASALT = 222,
	HONEY = 223,
	DEEPSLATE_ORES = 224,
	PODZOL = 225,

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
	void SetBlockDefinition(uint16_t definition);
	void InitializeFlags();

	Rgba8 GetLightColor() const;

public:
	uint8_t GetIndoorLight() const				{ return static_cast<uint8_t>(m_lighting & INDOOR_LIGHTING_MASK); }
	uint8_t GetOutdoorLight() const				{ return static_cast<uint8_t>((m_lighting >> 4) & INDOOR_LIGHTING_MASK); }

	void SetIndoorLight(uint8_t indoor)			{ m_lighting = static_cast<uint8_t>((m_lighting & OUTDOOR_LIGHTING_MASK) | (indoor & INDOOR_LIGHTING_MASK)); }
	void SetOutdoorLight(uint8_t outdoor)		{ m_lighting = static_cast<uint8_t>((m_lighting & INDOOR_LIGHTING_MASK) | ((outdoor & INDOOR_LIGHTING_MASK) << 4)); }

	bool IsSky() const							{ return (m_flags & BLOCK_BIT_MASK_IS_SKY) != 0; }
	bool IsLightDirty() const					{ return (m_flags & BLOCK_BIT_MASK_IS_LIGHT_DIRTY) != 0; }
	bool IsOpaque() const						{ return (m_flags & BLOCK_BIT_MASK_IS_FULL_OPAQUE) != 0; }
	bool IsSolid() const						{ return (m_flags & BLOCK_BIT_MASK_IS_SOLID) != 0; }
	bool IsVisible() const						{ return (m_flags & BLOCK_BIT_MASK_IS_VISIBLE) != 0; }

	void SetIsSky(bool state)					{ SetFlag(BLOCK_BIT_MASK_IS_SKY, state); }
	void SetIsLightDirty(bool state)			{ SetFlag(BLOCK_BIT_MASK_IS_LIGHT_DIRTY, state); }
	void SetIsOpaque(bool state)				{ SetFlag(BLOCK_BIT_MASK_IS_FULL_OPAQUE, state); }
	void SetIsSolid(bool state)					{ SetFlag(BLOCK_BIT_MASK_IS_SOLID, state); }
	void SetIsVisible(bool state)				{ SetFlag(BLOCK_BIT_MASK_IS_VISIBLE, state); }

	void SetSky(bool state)						{ SetIsSky(state); }
	void SetLightDirty(bool state)				{ SetIsLightDirty(state); }
	void SetOpaque(bool state)					{ SetIsOpaque(state); }
	void SetSolid(bool state)					{ SetIsSolid(state); }
	void SetVisible(bool state)					{ SetIsVisible(state); }

private:
	void SetFlag(uint8_t mask, bool state);

public:
	BlockID m_blockID = AIR;		// Base ID
	unsigned char m_variant = 0;	// Variant ID

	uint8_t m_lighting = 0;			// 0-3 = Indoor bits, 4-7 = Outdoor bits
	uint8_t m_flags = 0;			
};