#pragma once

#include "Game/Block.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/BlockIterator.hpp"
#include "Game/BlockMetadata.hpp"
#include "Game/ChunkState.hpp"
#include "Game/Game.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <atomic>
#include <vector>

// Chunk Properties
constexpr int			CHUNK_BITS_X				= 4;
constexpr int			CHUNK_BITS_Y				= 4;
constexpr int			CHUNK_BITS_Z				= 7;

constexpr int			CHUNK_SIZE_X				= 1 << CHUNK_BITS_X;
constexpr int			CHUNK_SIZE_Y				= 1 << CHUNK_BITS_Y;
constexpr int			CHUNK_SIZE_Z				= 1 << CHUNK_BITS_Z;

constexpr int			CHUNK_MAX_X					= CHUNK_SIZE_X - 1;
constexpr int			CHUNK_MAX_Y					= CHUNK_SIZE_Y - 1;
constexpr int			CHUNK_MAX_Z					= CHUNK_SIZE_Z - 1;

constexpr int			CHUNK_MASK_X				= CHUNK_MAX_X;
constexpr int			CHUNK_MASK_Y				= CHUNK_MAX_Y << CHUNK_BITS_X;
constexpr int			CHUNK_MASK_Z				= CHUNK_MAX_Z << (CHUNK_BITS_X + CHUNK_BITS_Y);
constexpr int			BLOCKS_PER_CHUNK			= CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z;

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

constexpr int			CHUNK_ACTIVATION_RANGE		= 320;
constexpr int			CHUNK_DEACTIVATION_RANGE	= CHUNK_ACTIVATION_RANGE + CHUNK_SIZE_X + CHUNK_SIZE_Y;
constexpr int			CHUNK_ACTIVATION_RADIUS_X	= 1 + (CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_X);
constexpr int			CHUNK_ACTIVATION_RADIUS_Y	= 1 + (CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_Y);
constexpr int			MAX_ACTIVE_CHUNKS			= (2 * CHUNK_ACTIVATION_RADIUS_X) * (2 * CHUNK_ACTIVATION_RADIUS_Y);

constexpr uint8_t		CHUNK_FILE_VERSION			= 1;
constexpr int			CHUNK_FILE_HEADER_SIZE		= 8;

class World;

//-------------------------------------------------------------------------
struct TerrainColumnData
{
	float m_temperature = 0.f;
	float m_humidity = 0.f;

	int m_terrainHeight = 0;
	int m_dirtDepth = 0;
};

//-------------------------------------------------------------------------
class Chunk
{
public:
	Chunk() = default;
	Chunk(World* owner, IntVec2 chunkCoords);
	~Chunk();

	void						Update(float deltaSeconds);
	void						Render() const;

	// Utility functions
	int							LocalCoordsToIndex(const IntVec3& localCoords);
	int							LocalCoordsToIndex(int x, int y, int z);
	int							IndexToLocalX(int index);
	int							IndexToLocalY(int index);
	int							IndexToLocalZ(int index);
	IntVec3						IndexToLocalCoords(int index);
	int							GlobalCoordsToIndex(const IntVec3& globalCoords);
	int							GlobalCoordsToIndex(int x, int y, int z);
	IntVec2						GetChunkCenter(const IntVec2& chunkCoords);
	IntVec3						GlobalCoordsToLocalCoords(const IntVec3& globalCoords) const;

	static IntVec2				GetChunkCoords(const IntVec3& globalCoords);
	static IntVec3				GetGlobalCoords(const IntVec2& chunkCoords, int blockIndex);
	static IntVec3				GetGlobalCoords(const IntVec2& chunkCoords, const IntVec3& localCoords);
	static IntVec3				GetGlobalCoords(const Vec3& position);
	static IntVec2				GetGlobalCoordsXY(const Vec2& position);

	// Chunk Generation Functions
	void						GenerateBlocks();
	void						GenerateBlocksForChunk_Default(IntVec2 chunkCoords);
	void						GenerateBlocksForChunk_Superflat(IntVec2 chunkCoords);
	void						GenerateBlocksForChunk_Legacy(IntVec2 chunkCoords);

	// Verts Helper Functions
	void						AddVertsForBlocksPerChunk_Default();

	// Chunk Saving Functions
	bool						SaveChunkToFile() const;
	bool						LoadChunkFromFile();
	bool						DoesChunkFileExist() const;
	std::string					GetChunkFilePath() const;
	bool						IsChunkNamingConventionValid(std::vector<uint8_t> const& buffer) const;

	// Metadata Helper Functions
	BlockMetadata*				GetBlockMetaData(int blockIndex);
	BlockMetadata const*		GetBlockMetadata(int blockIndex) const;
	BlockMetadata&				GetOrCreateBlockMetadata(int blockIndex);
	TerrainColumnData const*	GetTerrainColumnData(IntVec3 const& globalCoords) const;

private:
	int							GetIndexFromBlockCoords(IntVec3 const& coords) const;

	void						AddBlocksForChunk_Legacy(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, 
									AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox, Rgba8 const& tint = Rgba8::WHITE);
	void						AddBlocksForChunk_Default(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, 
									AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox, 
									bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide);
	void						AddBlocksForChunk_PerFace(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block,
									AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox,
									bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& tint = Rgba8::WHITE);
	
	void						AddOutlineAABB3VertsForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block);

public:
	World*						m_owner;

	bool						m_isActive = false;
	bool						m_isDirtyChunk = true;
	bool						m_needsSaving = false;
	
	bool						m_isQueuedForMeshRebuild = false;

	IntVec2						m_chunkCoords;
	IntVec3						m_chunkPosition;
	AABB3						m_chunkBounds;

	Block*						m_blocks = nullptr;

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

	Chunk* m_northNeighbor = nullptr;
	Chunk* m_eastNeighbor = nullptr;
	Chunk* m_southNeighbor = nullptr;
	Chunk* m_westNeighbor = nullptr;

	std::atomic<ChunkState> m_state = ChunkState::MISSING;

private:
	// Thesis related
	std::map<int, BlockMetadata> m_blockMetadata;
	std::vector<TerrainColumnData> m_terrainColumnData;
};