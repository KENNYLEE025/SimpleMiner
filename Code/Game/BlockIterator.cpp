#include "Game/BlockIterator.hpp"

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

	return m_chunk->m_blocks[m_index];
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetEastNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)
	{
		return BlockIterator(nullptr, -1);
	}

	int x = m_index & CHUNK_MASK_X;

	if (x < CHUNK_MAX_X)
	{
		return BlockIterator(m_chunk, m_index + 1);
	}

	IntVec2 eastChunkCoords = m_chunk->m_chunkCoords + IntVec2(1, 0);
	Chunk* eastChunk = m_chunk->m_owner->GetChunkAtCoords(eastChunkCoords);

	if (!eastChunk)
	{
		return BlockIterator(nullptr, -1);
	}

	int neighborIndex = m_index & ~CHUNK_MASK_X;

	return BlockIterator(eastChunk, neighborIndex);
}

//-------------------------------------------------------------------------
BlockIterator BlockIterator::GetWestNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)
	{
		return BlockIterator(nullptr, -1);
	}

	int x = m_index & CHUNK_MASK_X;

	if (x > 0)
	{
		return BlockIterator(m_chunk, m_index - 1);
	}

	IntVec2 westChunkCoords = m_chunk->m_chunkCoords + IntVec2(-1, 0);
	Chunk* westChunk = m_chunk->m_owner->GetChunkAtCoords(westChunkCoords);

	if (!westChunk)
	{
		return BlockIterator(nullptr, -1);
	}

	int neighborIndex = (m_index & ~CHUNK_MASK_X) | CHUNK_MAX_X;

	return BlockIterator(westChunk, neighborIndex);
}

BlockIterator BlockIterator::GetNorthNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)
	{
		return BlockIterator(nullptr, -1);
	}

	int y = (m_index & CHUNK_MASK_Y) >> CHUNK_BITS_X;

	if (y < CHUNK_MAX_Y)
	{
		return BlockIterator(m_chunk, m_index + (1 << CHUNK_BITS_X));
	}

	IntVec2 northChunkCoords = m_chunk->m_chunkCoords + IntVec2(0, 1);
	Chunk* northChunk = m_chunk->m_owner->GetChunkAtCoords(northChunkCoords);

	if (!northChunk)
	{
		return BlockIterator(nullptr, -1);
	}

	int neighborIndex = m_index & ~CHUNK_MASK_Y;

	return BlockIterator(northChunk, neighborIndex);
}

BlockIterator BlockIterator::GetSouthNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)
	{
		return BlockIterator(nullptr, -1);
	}

	int y = (m_index & CHUNK_MASK_Y) >> CHUNK_BITS_X;

	if (y > 0)
	{
		return BlockIterator(m_chunk, m_index - (1 << CHUNK_BITS_X));
	}

	IntVec2 southChunkCoords = m_chunk->m_chunkCoords + IntVec2(0, -1);
	Chunk* southChunk = m_chunk->m_owner->GetChunkAtCoords(southChunkCoords);

	if (!southChunk)
	{
		return BlockIterator(nullptr, -1);
	}

	int neighborIndex = (m_index & ~CHUNK_MASK_Y) | (CHUNK_MAX_Y << CHUNK_BITS_X);

	return BlockIterator(southChunk, neighborIndex);
}

BlockIterator BlockIterator::GetTopNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)
	{
		return BlockIterator(nullptr, -1);
	}

	int z = (m_index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);

	if (z >= CHUNK_MAX_Z)
	{
		return BlockIterator(nullptr, -1);
	}

	return BlockIterator(m_chunk, m_index + (1 << (CHUNK_BITS_X + CHUNK_BITS_Y)));
}

BlockIterator BlockIterator::GetBottomNeighbor() const
{
	if (m_chunk == nullptr || m_index < 0)
	{
		return BlockIterator(nullptr, -1);
	}

	int z = (m_index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);

	if (z <= 0)
	{
		return BlockIterator(nullptr, -1);
	}

	return BlockIterator(m_chunk, m_index - (1 << (CHUNK_BITS_X + CHUNK_BITS_Y)));
}