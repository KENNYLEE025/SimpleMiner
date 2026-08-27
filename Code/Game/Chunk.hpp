#pragma once

#include "Game/Block.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/Game.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

constexpr int CHUNK_X_SIZE = 16;
constexpr int CHUNK_Y_SIZE = 16;
constexpr int CHUNK_Z_SIZE = 128;

class World;

enum BlockID
{
	AIR = 0,
	STONE = 1,
	GRASS = 2,
	DIRT = 3,
	COAL_ORE = 16,
	IRON_ORE = 15,
	GOLD_ORE = 14,
	DIAMOND_ORE = 56
};


//-------------------------------------------------------------------------
class Chunk
{
public:
	Chunk() = default;
	Chunk(World* owner, IntVec2 chunkCoords);
	~Chunk();

	void Update(float deltaSeconds);
	void Render() const;

private:
	int GetIndexFromBlockCoords(IntVec3 const& coords) const;

	void AddBlocksForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox);
	void AddOutlineAABB3ForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block);
public:
	World* m_owner;

	IntVec2 m_chunkCoords;
	AABB3 m_chunkBounds;
	Block* m_blocks[32768];

	std::vector<VertexPCUTBN>	m_vertexes;
	std::vector<unsigned int>	m_indexes;

	std::vector<VertexPCUTBN>	m_debugVertexes;
	std::vector<unsigned int>	m_debugIndexes;

	VertexBuffer*				m_vertexBuffer = nullptr;
	IndexBuffer*				m_indexBuffer = nullptr;
	int							m_indexCount = 0;

	VertexBuffer*				m_debugVertexBuffer = nullptr;
	IndexBuffer*				m_debugIndexBuffer = nullptr;
	int							m_debugIndexCount = 0;

	
};