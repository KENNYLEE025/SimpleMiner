#include "Game/BlockDefinition.hpp"

#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/XmlUtils.hpp"

std::vector<BlockDefinition*> BlockDefinition::s_definitions;

//-------------------------------------------------------------------------
BlockDefinition::BlockDefinition(XmlElement const& element)
{
	m_name					= ParseXmlAttribute(element, "name", m_name);

	// Thesis related variables
	m_blockID				= ParseXmlAttribute(element, "id", m_blockID);

	m_isVisible				= ParseXmlAttribute(element, "isVisible", m_isVisible);
	m_isSolid				= ParseXmlAttribute(element, "isSolid", m_isSolid);
	m_isOpaque				= ParseXmlAttribute(element, "isOpaque", m_isOpaque);

	m_topSpriteCoords		= ParseXmlAttribute(element, "topSpriteCoords", m_topSpriteCoords);
	m_bottomSpriteCoords	= ParseXmlAttribute(element, "bottomSpriteCoords", m_bottomSpriteCoords);
	m_sideSpriteCoords		= ParseXmlAttribute(element, "sideSpriteCoords", m_sideSpriteCoords);

	// This is to check whether thesis mode is enabled
	if (g_app->m_game->m_isThesis)
	{
		m_westSpriteCoords	= ParseXmlAttribute(element, "westSpriteCoords", m_westSpriteCoords);
		m_eastSpriteCoords	= ParseXmlAttribute(element, "eastSpriteCoords", m_eastSpriteCoords);
		m_northSpriteCoords = ParseXmlAttribute(element, "northSpriteCoords", m_northSpriteCoords);
		m_southSpriteCoords = ParseXmlAttribute(element, "southSpriteCoords", m_southSpriteCoords);
	}
}

//-------------------------------------------------------------------------
BlockDefinition::~BlockDefinition()
{
}

//-------------------------------------------------------------------------
void BlockDefinition::ParseVariant(XmlElement const& element)
{
	// <Variants></Variants> check
	XmlElement const* variantsElement = element.FirstChildElement("Variants");
	if (!variantsElement)	return;

	// <Variant></Variant> element check
	XmlElement const* variantElement = variantsElement->FirstChildElement("Variant");
	while (variantElement != nullptr)
	{
		m_variant;
	}
}

//-------------------------------------------------------------------------
void BlockDefinition::InitializeDefinitions(char const* xmlFilePath)
{
	XmlDocument doc;
	doc.LoadFile(xmlFilePath);

	XmlElement const* root = doc.RootElement();
	GUARANTEE_OR_DIE(root != nullptr, Stringf("Unable to load file: %s", xmlFilePath));

	XmlElement const* element = root->FirstChildElement("BlockDefinition");
	while (element != nullptr)
	{
		BlockDefinition* definition = new BlockDefinition(*element);
		s_definitions.push_back(definition);
		element = element->NextSiblingElement("BlockDefinition");
	}
}

//-------------------------------------------------------------------------
BlockDefinition* BlockDefinition::GetByName(std::string const name)
{
	for (BlockDefinition* definition : s_definitions)
	{
		if (definition->m_name == name)		return definition;
	}
	return nullptr;
}

//-------------------------------------------------------------------------
BlockDefinition* BlockDefinition::GetByID(int id)
{
	for (BlockDefinition* definition : s_definitions)
	{
		if (definition->m_blockID == id)	return definition;
	}
	return nullptr;
}