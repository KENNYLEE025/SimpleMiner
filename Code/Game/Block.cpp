#include "Game/Block.hpp"

//-------------------------------------------------------------------------
Block::Block(unsigned char blockData)
{
	m_blockID = blockData;
}

//-------------------------------------------------------------------------
Block::Block(unsigned char blockData, unsigned char variant)
{
	m_blockID = blockData;
	m_variant = variant;
}

//-------------------------------------------------------------------------
Block::~Block()
{
}