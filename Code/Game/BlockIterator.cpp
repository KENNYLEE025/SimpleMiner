#include "Game/BlockIterator.hpp"

BlockIterator::BlockIterator(Chunk* chunk, int index)
{
	m_chunk = chunk;
	m_index = index;

	m_iteratorX = index & CHUNK_MASK_X;
	m_iteratorY = (index >> CHUNK_BITS_X) & CHUNK_MASK_Y;
	m_iteratorX = (index >> (CHUNK_BITS_X + CHUNK_BITS_Y)) & CHUNK_MASK_Z;
}

BlockIterator::~BlockIterator()
{
}
