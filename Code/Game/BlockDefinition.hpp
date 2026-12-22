#pragma once

#include "Game/BlockState.hpp"

#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Renderer/Texture.hpp"

//-------------------------------------------------------------------------
struct BlockInventoryTint
{
	Rgba8 m_topTint			= Rgba8::WHITE;
	Rgba8 m_bottomTint		= Rgba8::WHITE;
	Rgba8 m_sideTint		= Rgba8::WHITE;

	Rgba8 m_northTint		= Rgba8::WHITE;
	Rgba8 m_southTint		= Rgba8::WHITE;
	Rgba8 m_eastTint		= Rgba8::WHITE;
	Rgba8 m_westTint		= Rgba8::WHITE;
};

//-------------------------------------------------------------------------
struct BlockVariantDefinition
{
	unsigned char			m_variant = 0;
	std::string				m_name;

	IntVec2					m_topSpriteCoords		= IntVec2::ZERO;
	IntVec2					m_bottomSpriteCoords	= IntVec2::ZERO;
	IntVec2					m_sideSpriteCoords		= IntVec2::ZERO;

	IntVec2					m_westSpriteCoords		= IntVec2::ZERO;
	IntVec2					m_eastSpriteCoords		= IntVec2::ZERO;
	IntVec2					m_northSpriteCoords		= IntVec2::ZERO;
	IntVec2					m_southSpriteCoords		= IntVec2::ZERO;

	BlockInventoryTint		m_inventoryTint;
	Rgba8					m_renderTint			= Rgba8::WHITE;
	int						m_lighting				= 0;
};

//-------------------------------------------------------------------------
class BlockDefinition
{
public:
	BlockDefinition() = default;
	BlockDefinition(XmlElement const& element);						// Vanilla Block Definition
	BlockDefinition(XmlElement const& element, BlockID blockID);	// "Modded" Block Definition
	~BlockDefinition();
	
	void							ParseVariants(XmlElement const& element);
	BlockVariantDefinition const*	GetByVariant(unsigned char variant) const;

public:
	static void						InitializeDefinitions(char const* xmlFilePath);
	static void						ParseInventoryTint(XmlElement const& element, BlockInventoryTint& inventoryTint);
	
	static BlockID					ResolveBlockID(int blockID_int);

	static BlockDefinition*			GetByName(std::string const& name);
	static BlockDefinition*			GetByID(int id);

	static BlockState				GetBlockAndVariantByName(std::string const& name);

private:
	void ParseDefinition(XmlElement const& element);

public:
	std::string							m_name;
	
	BlockID								m_blockID							= AIR;

	bool								m_isVisible							= false;
	bool								m_isSolid							= false;
	bool								m_isOpaque							= false;

	// SD + Thesis
	IntVec2								m_topSpriteCoords					= IntVec2::ZERO;
	IntVec2								m_bottomSpriteCoords				= IntVec2::ZERO;
	
	// Default Side						Sprite Coords - Fallback			
	IntVec2								m_sideSpriteCoords					= IntVec2::ZERO;

	// Side-Specific					 Sprite Coords
	IntVec2								m_westSpriteCoords					= IntVec2::ZERO;
	IntVec2								m_eastSpriteCoords					= IntVec2::ZERO;
	IntVec2								m_northSpriteCoords					= IntVec2::ZERO;
	IntVec2								m_southSpriteCoords					= IntVec2::ZERO;

	IntVec2								m_inventorySideOverlaySpriteCoords	= IntVec2::ZERO;

	int									m_indoorLighting					= 0;
	
	Rgba8								m_tintOverride						= Rgba8::WHITE;
	BlockInventoryTint					m_inventoryTint;

	std::vector<BlockVariantDefinition> m_variants;

public:
	static std::vector<BlockDefinition*> s_definitions;
};