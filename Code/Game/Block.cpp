#include "Game/Block.hpp"

#include "Game/BlockDefinition.hpp"
#include "Engine/Math/MathUtils.hpp"

//-------------------------------------------------------------------------
Block::Block(BlockID blockData)
{
	m_blockID = blockData;
}

//-------------------------------------------------------------------------
Block::Block(BlockID blockData, unsigned char variant)
{
	m_blockID = blockData;
	m_variant = variant;
}

//-------------------------------------------------------------------------
Block::~Block()
{
}

//-------------------------------------------------------------------------
uint8_t Block::GetLightEmitted() const
{
	BlockDefinition const* definition = BlockDefinition::GetByID(static_cast<int>(m_blockID));
	if (definition == nullptr) return 0;

	BlockVariantDefinition const* variant = definition->GetByVariant(m_variant);
	int light = variant ? variant->m_lighting : definition->m_indoorLighting;
	return static_cast<uint8_t>(GetClamped(light, 0, 15));		//TODO: MAYBE STORE 15 AS GAMECOMMON CODE
}

//-------------------------------------------------------------------------
void Block::SetBlockDefinition(uint16_t definition)
{
	m_blockID = (BlockID)definition;
	InitializeFlags();
}

//-------------------------------------------------------------------------
void Block::InitializeFlags()
{
	BlockDefinition const* definition = BlockDefinition::GetByID(static_cast<int>(m_blockID));

	SetOpaque(definition != nullptr && definition->m_isOpaque);
	SetSolid(definition != nullptr && definition->m_isSolid);
	SetVisible(definition != nullptr && definition->m_isVisible);
}

//-------------------------------------------------------------------------
Rgba8 Block::GetLightColor() const
{
	unsigned char outdoorChannel = static_cast<unsigned char>(GetOutdoorLight() * 17);
	unsigned char indoorChannel = static_cast<unsigned char>(GetIndoorLight() * 17);

	return Rgba8(outdoorChannel, indoorChannel, 255, 255);
}

//-------------------------------------------------------------------------
void Block::SetFlag(uint8_t mask, bool state)
{
	if (state)
	{
		m_flags = static_cast<uint8_t>(m_flags | mask);
	}
	else
	{
		m_flags = static_cast<uint8_t>(m_flags & ~mask);
	}
}
