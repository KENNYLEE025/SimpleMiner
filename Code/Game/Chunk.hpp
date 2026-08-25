#pragma once

#include "Game/Block.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

constexpr int CHUNK_X_SIZE = 16;
constexpr int CHUNK_Y_SIZE = 16;
constexpr int CHUNK_Z_SIZE = 128;

//-------------------------------------------------------------------------
class Chunk
{
public:
	Chunk() = default;
	Chunk(IntVec2 chunkCoords);
	~Chunk();

	void Render() const;

private:
	int GetIndexFromBlockCoords(IntVec3 const& coords) const;

public:
	Block* m_blocks[32768];

	std::vector<VertexPCUTBN> m_vertexes;
	std::vector<unsigned int> m_indexes;
};