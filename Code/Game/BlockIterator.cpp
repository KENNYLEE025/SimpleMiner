#include "Game/BlockIterator.hpp"

#include "Game/Chunk.hpp"

//-------------------------------------------------------------------------
BlockIterator::BlockIterator(Chunk* chunk, int index)
{
	m_chunk = chunk;
	m_index = index;
}

//-------------------------------------------------------------------------
BlockIterator::~BlockIterator()
{
}

//-------------------------------------------------------------------------
Block* BlockIterator::GetBlock() const
{
	if (m_chunk == nullptr || m_index < 0 || m_index >= BLOCKS_PER_CHUNK)
	{
		return nullptr;
	}

	return &m_chunk->m_blocks[m_index];
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetEastNeighbor() const
{
	if (!GetBlock()) return BlockIterator(nullptr, -1);

	int x = m_index & CHUNK_MASK_X;

	if (x == CHUNK_MAX_X)
	{
		int neighborIndex = m_index & ~CHUNK_MASK_X;
		return BlockIterator(m_chunk->m_eastNeighbor, neighborIndex);
	}

	return BlockIterator(m_chunk, m_index + 1);
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetWestNeighbor() const
{
	if (!GetBlock()) return BlockIterator(nullptr, -1);

	int x = m_index & CHUNK_MASK_X;

	if (x == 0)
	{
		int neighborIndex = (m_index & ~CHUNK_MASK_X) | CHUNK_MASK_X;
		return BlockIterator(m_chunk->m_westNeighbor, neighborIndex);
	}

	return BlockIterator(m_chunk, m_index - 1);
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetNorthNeighbor() const
{
	if (!GetBlock()) return BlockIterator(nullptr, -1);

	int y = (m_index & CHUNK_MASK_Y) >> CHUNK_BITS_X;

	if (y == CHUNK_MAX_Y)
	{
		int neighborIndex = m_index & ~CHUNK_MASK_Y;
		return BlockIterator(m_chunk->m_northNeighbor, neighborIndex);
	}

	return BlockIterator(m_chunk, m_index + (1 << CHUNK_BITS_X));
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetSouthNeighbor() const
{
	if (!GetBlock()) return BlockIterator(nullptr, -1);

	int y = (m_index & CHUNK_MASK_Y) >> CHUNK_BITS_X;

	if (y == 0)
	{
		int neighborIndex = (m_index & ~CHUNK_MASK_Y) | CHUNK_MASK_Y;
		return BlockIterator(m_chunk->m_southNeighbor, neighborIndex);
	}

	return BlockIterator(m_chunk, m_index - (1 << CHUNK_BITS_X));
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetTopNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)	return BlockIterator(nullptr, -1);

	int z = (m_index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);
	if (z >= CHUNK_MAX_Z)	return BlockIterator(nullptr, -1);

	return BlockIterator(m_chunk, m_index + (1 << (CHUNK_BITS_X + CHUNK_BITS_Y)));
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetBottomNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)	return BlockIterator(nullptr, -1);

	int z = (m_index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);
	if (z <= 0)	return BlockIterator(nullptr, -1);

	return BlockIterator(m_chunk, m_index - (1 << (CHUNK_BITS_X + CHUNK_BITS_Y)));
}