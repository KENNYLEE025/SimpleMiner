#include "Game/Block.hpp"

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