#include "Game/BlockDefinition.hpp"

#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/XmlUtils.hpp"

std::vector<BlockDefinition*> BlockDefinition::s_definitions;

//-------------------------------------------------------------------------
BlockDefinition::BlockDefinition(XmlElement const& element)
{
	m_blockID				= ParseXmlAttribute(element, "id", m_blockID);
	m_name					= ParseXmlAttribute(element, "name", m_name);

	m_isVisible				= ParseXmlAttribute(element, "isVisible", m_isVisible);
	m_isSolid				= ParseXmlAttribute(element, "isSolid", m_isSolid);
	m_isOpaque				= ParseXmlAttribute(element, "isOpaque", m_isOpaque);

	m_topSpriteCoords		= ParseXmlAttribute(element, "topSpriteCoords", m_topSpriteCoords);
	m_bottomSpriteCoords	= ParseXmlAttribute(element, "bottomSpriteCoords", m_bottomSpriteCoords);
	m_sideSpriteCoords		= ParseXmlAttribute(element, "sideSpriteCoords", m_sideSpriteCoords);

	m_westSpriteCoords		= ParseXmlAttribute(element, "westSpriteCoords", m_sideSpriteCoords);
	m_eastSpriteCoords		= ParseXmlAttribute(element, "eastSpriteCoords", m_sideSpriteCoords);
	m_northSpriteCoords		= ParseXmlAttribute(element, "northSpriteCoords", m_sideSpriteCoords);
	m_southSpriteCoords		= ParseXmlAttribute(element, "southSpriteCoords", m_sideSpriteCoords);
	
	m_lighting = ParseXmlAttribute(element, "indoorLighting", m_lighting);

	ParseVariants(element);
}

//-------------------------------------------------------------------------
BlockDefinition::~BlockDefinition()
{
}

//-------------------------------------------------------------------------
void BlockDefinition::ParseVariants(XmlElement const& element)
{
	XmlElement const* variantsElement = element.FirstChildElement("Variants");
	if (!variantsElement)	return;

	XmlElement const* variantElement = variantsElement->FirstChildElement("Variant");

	while (variantElement != nullptr)
	{
		BlockVariantDefinition variantDefinition;
		variantDefinition.m_variant					= (unsigned char)ParseXmlAttribute(*variantElement, "variant", variantDefinition.m_variant);
		variantDefinition.m_name					= ParseXmlAttribute(*variantElement, "name", variantDefinition.m_name);
		variantDefinition.m_topSpriteCoords			= ParseXmlAttribute(*variantElement, "topSpriteCoords", variantDefinition.m_topSpriteCoords);
		variantDefinition.m_bottomSpriteCoords		= ParseXmlAttribute(*variantElement, "bottomSpriteCoords", variantDefinition.m_bottomSpriteCoords);
		variantDefinition.m_sideSpriteCoords		= ParseXmlAttribute(*variantElement, "sideSpriteCoords", variantDefinition.m_sideSpriteCoords);
		variantDefinition.m_northSpriteCoords		= ParseXmlAttribute(*variantElement, "northSpriteCoords", variantDefinition.m_sideSpriteCoords);
		variantDefinition.m_southSpriteCoords		= ParseXmlAttribute(*variantElement, "southSpriteCoords", variantDefinition.m_sideSpriteCoords);
		variantDefinition.m_eastSpriteCoords		= ParseXmlAttribute(*variantElement, "eastSpriteCoords", variantDefinition.m_sideSpriteCoords);
		variantDefinition.m_westSpriteCoords		= ParseXmlAttribute(*variantElement, "westSpriteCoords", variantDefinition.m_sideSpriteCoords);

		m_variants.push_back(variantDefinition);
		variantElement = variantElement->NextSiblingElement("Variant");
	}
}

//-------------------------------------------------------------------------
void BlockDefinition::InitializeDefinitions(char const* xmlFilePath)
{
	for (BlockDefinition* definition : s_definitions)
	{
		delete definition;
	}

	s_definitions.clear();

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
BlockDefinition* BlockDefinition::GetByName(std::string const& name)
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

//-------------------------------------------------------------------------
BlockVariantDefinition const* BlockDefinition::GetByVariant(unsigned char variant) const
{
	for (BlockVariantDefinition const& variantDefinition : m_variants)
	{
		if (variantDefinition.m_variant == variant)
		{
			return &variantDefinition;
		}
	}
	
	return nullptr;
}

//-------------------------------------------------------------------------
bool BlockDefinition::GetBlockAndVariantByName(std::string const& name, BlockID& out_blockID, unsigned char& out_variant)
{
	std::string targetName = ToLower(name);

	for (BlockDefinition* blockDefinition : s_definitions)
	{
		if (!blockDefinition)	continue;

		std::string blockName = ToLower(blockDefinition->m_name);

		if (blockName == targetName)
		{
			out_blockID = (BlockID)blockDefinition->m_blockID;
			out_variant = 0;
			return true;
		}

		for (BlockVariantDefinition const& variantDefinition : blockDefinition->m_variants)
		{
			std::string variantName = ToLower(variantDefinition.m_name);

			if (variantName == targetName)
			{
				out_blockID = (BlockID)blockDefinition->m_blockID;
				out_variant = variantDefinition.m_variant;
				return true;
			}
		}
	}

	return false;
}