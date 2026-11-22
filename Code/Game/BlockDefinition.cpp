#include "Game/BlockDefinition.hpp"

#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/XmlUtils.hpp"

std::vector<BlockDefinition*> BlockDefinition::s_definitions;

//-------------------------------------------------------------------------
BlockDefinition::BlockDefinition(XmlElement const& element)
{
	int blockID							= ParseXmlAttribute(element, "id", 0);
	m_blockID							= ResolveBlockID(blockID);
	GUARANTEE_OR_DIE(blockID == AIR || m_blockID != AIR, Stringf("Invalid BlockDefinition ID: %i", blockID));
	
	m_name								= ParseXmlAttribute(element, "name", m_name);

	m_isVisible							= ParseXmlAttribute(element, "isVisible", m_isVisible);
	m_isSolid							= ParseXmlAttribute(element, "isSolid", m_isSolid);
	m_isOpaque							= ParseXmlAttribute(element, "isOpaque", m_isOpaque);

	m_topSpriteCoords					= ParseXmlAttribute(element, "topSpriteCoords", m_topSpriteCoords);
	m_bottomSpriteCoords				= ParseXmlAttribute(element, "bottomSpriteCoords", m_bottomSpriteCoords);
	m_sideSpriteCoords					= ParseXmlAttribute(element, "sideSpriteCoords", m_sideSpriteCoords);

	m_westSpriteCoords					= ParseXmlAttribute(element, "westSpriteCoords", m_sideSpriteCoords);
	m_eastSpriteCoords					= ParseXmlAttribute(element, "eastSpriteCoords", m_sideSpriteCoords);
	m_northSpriteCoords					= ParseXmlAttribute(element, "northSpriteCoords", m_sideSpriteCoords);
	m_southSpriteCoords					= ParseXmlAttribute(element, "southSpriteCoords", m_sideSpriteCoords);
	
	m_inventorySideOverlaySpriteCoords = ParseXmlAttribute(element, "inventorySideOverlaySpriteCoords", m_inventorySideOverlaySpriteCoords);

	m_indoorLighting							= ParseXmlAttribute(element, "indoorLighting", 0);

	ParseInventoryTint(element, m_inventoryTint);
	ParseVariants(element);
}

//-------------------------------------------------------------------------
BlockDefinition::~BlockDefinition()
{
}

//-------------------------------------------------------------------------
BlockID BlockDefinition::ResolveBlockID(int blockID_int)
{
	switch (blockID_int)
	{
		case AIR:						return AIR;
		case STONE:						return STONE;
		case GRASS_BLOCK:				return GRASS_BLOCK;
		case DIRT:						return DIRT;
		case COBBLESTONE:				return COBBLESTONE;
		case PLANK:						return PLANK;
		case BEDROCK:					return BEDROCK;
		case WATER:						return WATER;
		case LAVA:						return LAVA;
		case SAND:						return SAND;
		case GRAVEL:					return GRAVEL;
		case GOLD_ORE:					return GOLD_ORE;
		case IRON_ORE:					return IRON_ORE;
		case COAL_ORE:					return COAL_ORE;
		case WOOD:						return WOOD;
		case LEAVES:					return LEAVES;
		case SPONGE:					return SPONGE;
		case GLASS:						return GLASS;
		case LAPIS_ORE:					return LAPIS_ORE;
		case LAPIS_BLOCK:				return LAPIS_BLOCK;
		case SANDSTONE:					return SANDSTONE;
		case WOOL:						return WOOL;
		case GOLD_BLOCK:				return GOLD_BLOCK;
		case OBSIDIAN:					return OBSIDIAN;
		case DIAMOND_ORE:				return DIAMOND_ORE;
		case SNOW:						return SNOW;
		case ICE:						return ICE;
		case SNOW_BLOCK:				return SNOW_BLOCK;
		case CACTUS:					return CACTUS;
		case PUMPKIN:					return PUMPKIN;
		case NETHERRACK:				return NETHERRACK;
		case SOUL_SAND:					return SOUL_SAND;
		case GLOWSTONE:					return GLOWSTONE;
		case STAINED_GLASS:				return STAINED_GLASS;
		case CHISELED_STONE_BRICKS:		return CHISELED_STONE_BRICKS;
		case BROWN_MUSHROOM_BLOCK:		return BROWN_MUSHROOM_BLOCK;
		case RED_MUSHROOM_BLOCK:		return RED_MUSHROOM_BLOCK;
		case MELON:						return MELON;
		case MYCELIUM:					return MYCELIUM;
		case NETHER_BRICKS:				return NETHER_BRICKS;
		case ENDSTONE:					return ENDSTONE;
		case REDSTONE_LAMP:				return REDSTONE_LAMP;
		case EMERALD_ORE:				return EMERALD_ORE;
		case REDSTONE_BLOCK:			return REDSTONE_BLOCK;
		case NETHER_QUARTZ_ORE:			return NETHER_QUARTZ_ORE;
		case QUARTZ_BLOCK:				return QUARTZ_BLOCK;
		case STAINED_TERRACOTTA:		return STAINED_TERRACOTTA;
		case PRISMARINE:				return PRISMARINE;
		case SEA_LANTERN:				return SEA_LANTERN;
		case HAY_BALE:					return HAY_BALE;
		case TERRACOTTA:				return TERRACOTTA;
		case COAL_BLOCK:				return COAL_BLOCK;
		case PACKED_ICE:				return PACKED_ICE;
		case RED_SANDSTONE:				return RED_SANDSTONE;
		case PURPUR_BLOCK:				return PURPUR_BLOCK;
		case ENDSTONE_BRICKS:			return ENDSTONE_BRICKS;
		case NETHER_WART_BLOCK:			return NETHER_WART_BLOCK;
		case RED_NETHER_BRICK:			return RED_NETHER_BRICK;
		case BONE_BLOCK:				return BONE_BLOCK;
		case SHULKER:					return SHULKER;
		case TUFF:						return TUFF;
		case GLAZED_TERRACOTTA:			return GLAZED_TERRACOTTA;
		case CONCRETE:					return CONCRETE;
		case CONCRETE_POWDER:			return CONCRETE_POWDER;
		case STRIPPED_LOG:				return STRIPPED_LOG;
		case DEEPSLATE:					return DEEPSLATE;


		default:						return AIR;
	}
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
		variantDefinition.m_lighting = ParseXmlAttribute(*variantElement, "indoorLighting", ParseXmlAttribute(*variantElement, "lighting", m_indoorLighting));

		// Inherit parent tint first
		variantDefinition.m_inventoryTint = m_inventoryTint;

		// Override tint if the variant XML provides one
		ParseInventoryTint(*variantElement, variantDefinition.m_inventoryTint);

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
void BlockDefinition::ParseInventoryTint(XmlElement const& element, BlockInventoryTint& inventoryTint)
{
	Rgba8 defaultTint = ParseXmlAttribute(element, "inventoryTint", Rgba8::WHITE);

	if (element.Attribute("inventoryTint") != nullptr)
	{
		inventoryTint.m_topTint = defaultTint;
		inventoryTint.m_bottomTint = defaultTint;
		inventoryTint.m_sideTint = defaultTint;
		inventoryTint.m_northTint = defaultTint;
		inventoryTint.m_southTint = defaultTint;
		inventoryTint.m_eastTint = defaultTint;
		inventoryTint.m_westTint = defaultTint;
	}

	inventoryTint.m_topTint = ParseXmlAttribute(element, "inventoryTopTint", inventoryTint.m_topTint);
	inventoryTint.m_bottomTint = ParseXmlAttribute(element, "inventoryBottomTint", inventoryTint.m_bottomTint);
	inventoryTint.m_sideTint = ParseXmlAttribute(element, "inventorySideTint", inventoryTint.m_sideTint);

	if (element.Attribute("inventorySideTint") != nullptr)
	{
		inventoryTint.m_northTint = inventoryTint.m_sideTint;
		inventoryTint.m_southTint = inventoryTint.m_sideTint;
		inventoryTint.m_eastTint = inventoryTint.m_sideTint;
		inventoryTint.m_westTint = inventoryTint.m_sideTint;
	}

	inventoryTint.m_northTint = ParseXmlAttribute(element, "inventoryNorthTint", inventoryTint.m_northTint);
	inventoryTint.m_southTint = ParseXmlAttribute(element, "inventorySouthTint", inventoryTint.m_southTint);
	inventoryTint.m_eastTint = ParseXmlAttribute(element, "inventoryEastTint", inventoryTint.m_eastTint);
	inventoryTint.m_westTint = ParseXmlAttribute(element, "inventoryWestTint", inventoryTint.m_westTint);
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
		if (!definition)		continue;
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