#pragma once

#include "Game/Block.hpp"

#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Renderer/Texture.hpp"

struct BlockVariantDefinition
{
	unsigned char m_variant = 0;

	std::string m_name;

	IntVec2 m_topSpriteCoords = IntVec2::ZERO;
	IntVec2 m_bottomSpriteCoords = IntVec2::ZERO;
	IntVec2 m_sideSpriteCoords = IntVec2::ZERO;

	IntVec2 m_westSpriteCoords = IntVec2::ZERO;
	IntVec2 m_eastSpriteCoords = IntVec2::ZERO;
	IntVec2 m_northSpriteCoords = IntVec2::ZERO;
	IntVec2 m_southSpriteCoords = IntVec2::ZERO;
};

//-------------------------------------------------------------------------
class BlockDefinition
{
public:
	BlockDefinition() = default;
	BlockDefinition(XmlElement const& element);
	~BlockDefinition();


	void				ParseVariants(XmlElement const& element);
	
	BlockVariantDefinition const* GetByVariant(unsigned char variant) const;


public:
	static void InitializeDefinitions(char const* xmlFilePath);
	
	static BlockID			ResolveBlockID(int blockID_int);

	static BlockDefinition* GetByName(std::string const& name);
	static BlockDefinition* GetByID(int id);

	static bool GetBlockAndVariantByName(std::string const& name, BlockID& out_blockID, unsigned char& out_variant);

public:
	std::string m_name;
	
	BlockID m_blockID = AIR;

	bool m_isVisible = false;
	bool m_isSolid = false;
	bool m_isOpaque = false;

	// SD + Thesis
	IntVec2 m_topSpriteCoords		= IntVec2::ZERO;
	IntVec2 m_bottomSpriteCoords	= IntVec2::ZERO;
	
	// SD Only
	IntVec2 m_sideSpriteCoords		= IntVec2::ZERO;

	// Thesis Only
	IntVec2 m_westSpriteCoords		= IntVec2::ZERO;
	IntVec2 m_eastSpriteCoords		= IntVec2::ZERO;
	IntVec2 m_northSpriteCoords		= IntVec2::ZERO;
	IntVec2 m_southSpriteCoords		= IntVec2::ZERO;

	int m_lighting = 0;
	
	Rgba8 m_tintOverride = Rgba8::WHITE;

	std::vector<BlockVariantDefinition> m_variants;
public:
	static std::vector<BlockDefinition*> s_definitions;
};