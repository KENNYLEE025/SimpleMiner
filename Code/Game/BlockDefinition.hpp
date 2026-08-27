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
public:
	static void InitializeDefinitions(char const* xmlFilePath);
	static void DestroyDefinitions();
	static BlockDefinition* GetByName(std::string const name);

public:
	std::string m_name = "";
	
	bool m_isVisible = false;
	bool m_isSolid = false;
	bool m_isOpaque = false;

	IntVec2 m_topSpriteCoords = IntVec2::ZERO;
	IntVec2 m_bottomSpriteCoords = IntVec2::ZERO;
	IntVec2 m_sideSpriteCoords = IntVec2::ZERO;

public:
	static std::vector<BlockDefinition*> s_definitions;
};