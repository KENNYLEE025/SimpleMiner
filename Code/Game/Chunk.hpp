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

constexpr unsigned int	GAME_SEED					= 0u;

constexpr int			CHUNK_SIZE_X				= 16;
constexpr int			CHUNK_SIZE_Y				= 16;
constexpr int			CHUNK_SIZE_Z				= 128;

constexpr float			DEFAULT_OCTAVE_PERSISTANCE	= 0.5f;
constexpr float			DEFAULT_NOISE_OCTAVE_SCALE	= 2.0f;

constexpr float			DEFAULT_TERRAIN_HEIGHT		= 64.0f;
constexpr float			RIVER_DEPTH					= 8.0f;
constexpr float			TERRAIN_NOISE_SCALE			= 200.0f;
constexpr unsigned int	TERRAIN_NOISE_OCTAVES		= 5u;

constexpr float			HUMIDITY_NOISE_SCALE		= 800.0f;
constexpr unsigned int	HUMIDITY_NOISE_OCTAVES		= 4u;

constexpr float			TEMPERATURE_RAW_NOISE_SCALE	= 0.0075f;
constexpr float			TEMPERATURE_NOISE_SCALE		= 400.0f;
constexpr unsigned int	TEMPERATURE_NOISE_OCTAVES	= 4u;

constexpr float			HILLINESS_NOISE_SCALE		= 250.0f;
constexpr unsigned int	HILLINESS_NOISE_OCTAVES		= 4u;

constexpr float			OCEAN_START_THRESHOLD		= 0.0f;
constexpr float			OCEAN_END_THRESHOLD			= 0.5f;
constexpr float			OCEAN_DEPTH					= 30.0f;

constexpr float			OCEANESS_NOISE_SCALE		= 600.0f;
constexpr unsigned int	OCEANESS_NOISE_OCTAVES		= 3u;

constexpr int			MIN_DIRT_OFFSET_Z			= 3;
constexpr int			MAX_DIRT_OFFSET_Z			= 4;
constexpr float			MIN_SAND_HUMIDITY			= 0.4f;
constexpr float			MAX_SAND_HUMIDITY			= 0.7f;
constexpr int			SEA_LEVEL_Z					= CHUNK_SIZE_Z / 2;

constexpr float			ICE_TEMPERATURE_MAX			= 0.37f;
constexpr float			ICE_TEMPERATURE_MIN			= 0.0f;
constexpr float			ICE_DEPTH_MIN				= 0.0f;
constexpr float			ICE_DEPTH_MAX				= 8.0f;

constexpr float			MIN_SAND_DEPTH_HUMIDITY		= 0.4f;
constexpr float			MAX_SAND_DEPTH_HUMIDITY		= 0.0f;
constexpr float			SAND_DEPTH_MIN				= 0.0f;
constexpr float			SAND_DEPTH_MAX				= 6.0f;

constexpr float			COAL_CHANCE					= 0.05f;
constexpr float			IRON_CHANCE					= 0.02f;
constexpr float			GOLD_CHANCE					= 0.005f;
constexpr float			DIAMOND_CHANCE				= 0.0001f;
constexpr int			OBSIDIAN_Z					= 1;
constexpr int			LAVA_Z						= 0;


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