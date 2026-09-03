#pragma once

#include "Game/Chunk.hpp"

class Chunk;

//-------------------------------------------------------------------------
class BlockIterator
{
public:
	BlockIterator() = default;
	BlockIterator(Chunk* chunk, int index);
	~BlockIterator();

	Block*			GetBlock() const;

	BlockIterator	GetEastNeighbor() const;
	BlockIterator	GetNorthNeighbor() const;
	BlockIterator	GetWestNeighbor() const;
	BlockIterator	GetSouthNeighbor() const;
	BlockIterator	GetTopNeighbor() const;
	BlockIterator	GetBottomNeighbor() const;

public:
	Chunk* m_chunk = nullptr;
	unsigned int m_index = 0;
	int m_iteratorX = 0;
	int m_iteratorY	= 0;
	int m_iteratorZ	= 0;
};