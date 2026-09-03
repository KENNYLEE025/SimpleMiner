#pragma once

#include "Game/Chunk.hpp"
#include "Game/World.hpp"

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
	int m_index = -1;
};