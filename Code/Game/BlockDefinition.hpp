#pragma once

#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Renderer/Texture.hpp"

//-------------------------------------------------------------------------
class BlockDefinition
{
public:
	BlockDefinition() = default;
	BlockDefinition(XmlElement const& element);
	~BlockDefinition();

	void ParseVariant(XmlElement const& element);

public:
	static void InitializeDefinitions(char const* xmlFilePath);

	static BlockDefinition* GetByName(std::string const name);
	static BlockDefinition* GetByID(int id);

public:
	std::string m_name;
	
	int m_blockID = 0;
	int m_variant = 0;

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

	Rgba8 m_tintOverride = Rgba8::WHITE;

public:
	static std::vector<BlockDefinition*> s_definitions;
};