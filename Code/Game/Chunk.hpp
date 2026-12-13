#pragma once

#include "Game/BiomeType.hpp"
#include "Game/Block.hpp"
#include "Game/BlockMetadata.hpp"
#include "Game/CactusStamp.hpp"
#include "Game/ChunkState.hpp"
#include "Game/MushroomStamp.hpp"
#include "Game/TreeStamp.hpp"
#include "Game/WorldGenerationSettings.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <atomic>
#include <map>
#include <vector>

class AetherIslandNoise;
class World;

std::string const DEFAULT_SAVE_FILEPATH = "Saves/";

//---------------------------------------------------------------------------------------------------------------------------------
// Chunk Properties Variable Constants
constexpr int			CHUNK_BITS_X = 4;	// Default: 4
constexpr int			CHUNK_BITS_Y = 4;	// Default: 4
constexpr int			CHUNK_BITS_Z = 7;

constexpr int			CHUNK_SIZE_X = 1 << CHUNK_BITS_X;
constexpr int			CHUNK_SIZE_Y = 1 << CHUNK_BITS_Y;
constexpr int			CHUNK_SIZE_Z = 1 << CHUNK_BITS_Z;

constexpr int			CHUNK_MAX_X = CHUNK_SIZE_X - 1;
constexpr int			CHUNK_MAX_Y = CHUNK_SIZE_Y - 1;
constexpr int			CHUNK_MAX_Z = CHUNK_SIZE_Z - 1;

constexpr int			CHUNK_MASK_X = CHUNK_MAX_X;
constexpr int			CHUNK_MASK_Y = CHUNK_MAX_Y << CHUNK_BITS_X;
constexpr int			CHUNK_MASK_Z = CHUNK_MAX_Z << (CHUNK_BITS_X + CHUNK_BITS_Y);
constexpr int			BLOCKS_PER_CHUNK = CHUNK_SIZE_X * CHUNK_SIZE_Y * CHUNK_SIZE_Z;

//---------------------------------------------------------------------------------------------------------------------------------
// Chunk Config Variable Constants
constexpr int			CHUNK_ACTIVATION_RANGE = 320;		///TODO CHANGE To 320 BY DEFAULT
constexpr int			CHUNK_DEACTIVATION_RANGE = CHUNK_ACTIVATION_RANGE + CHUNK_SIZE_X + CHUNK_SIZE_Y;
constexpr int			CHUNK_ACTIVATION_RADIUS_X = 1 + (CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_X);
constexpr int			CHUNK_ACTIVATION_RADIUS_Y = 1 + (CHUNK_ACTIVATION_RANGE / CHUNK_SIZE_Y);
constexpr int			MAX_ACTIVE_CHUNKS = (2 * CHUNK_ACTIVATION_RADIUS_X) * (2 * CHUNK_ACTIVATION_RADIUS_Y);

//---------------------------------------------------------------------------------------------------------------------------------
// Ore Chance Variable Constants
constexpr float			COAL_CHANCE = 0.05f;
constexpr float			IRON_CHANCE = 0.02f;
constexpr float			GOLD_CHANCE = 0.005f;
constexpr float			DIAMOND_CHANCE = 0.0001f;
constexpr int			LAYER_1 = 1;
constexpr int			BEDROCK_Z = 0;
constexpr int			SUPERFLAT_SURFACE_Z = 63;

//---------------------------------------------------------------------------------------------------------------------------------
// Chunk File Version Variables
constexpr uint8_t		CHUNK_FILE_VERSION = 6;
constexpr int			CHUNK_FILE_HEADER_SIZE = 8;

//---------------------------------------------------------------------------------------------------------------------------------
#pragma region AlphaSeedGeneration
constexpr float			DEFAULT_OCTAVE_PERSISTANCE = 0.5f;
constexpr float			DEFAULT_NOISE_OCTAVE_SCALE = 2.0f;

constexpr int			DEFAULT_TERRAIN_HEIGHT = 64;
constexpr float			RIVER_DEPTH = 8.0f;
constexpr float			TERRAIN_NOISE_SCALE = 200.0f;
constexpr unsigned int	TERRAIN_NOISE_OCTAVES = 5u;

constexpr float			HUMIDITY_NOISE_SCALE = 800.0f;
constexpr unsigned int	HUMIDITY_NOISE_OCTAVES = 4u;

constexpr float			TEMPERATURE_RAW_NOISE_SCALE = 0.0075f;
constexpr float			TEMPERATURE_NOISE_SCALE = 400.0f;
constexpr unsigned int	TEMPERATURE_NOISE_OCTAVES = 4u;

constexpr float			HILLINESS_NOISE_SCALE = 250.0f;
constexpr unsigned int	HILLINESS_NOISE_OCTAVES = 4u;

constexpr float			OCEAN_START_THRESHOLD = 0.0f;
constexpr float			OCEAN_END_THRESHOLD = 0.5f;
constexpr float			OCEAN_DEPTH = 30.0f;

constexpr float			OCEANESS_NOISE_SCALE = 600.0f;
constexpr unsigned int	OCEANESS_NOISE_OCTAVES = 3u;

constexpr int			MIN_DIRT_OFFSET_Z = 3;
constexpr int			MAX_DIRT_OFFSET_Z = 4;
constexpr float			MIN_SAND_HUMIDITY = 0.4f;
constexpr float			MAX_SAND_HUMIDITY = 0.7f;
constexpr int			SEA_LEVEL_Z = CHUNK_SIZE_Z / 2;

constexpr float			ICE_TEMPERATURE_MAX = 0.37f;
constexpr float			ICE_TEMPERATURE_MIN = 0.0f;
constexpr float			ICE_DEPTH_MIN = 0.0f;
constexpr float			ICE_DEPTH_MAX = 8.0f;

constexpr float			MIN_SAND_DEPTH_HUMIDITY = 0.4f;
constexpr float			MAX_SAND_DEPTH_HUMIDITY = 0.0f;
constexpr float			SAND_DEPTH_MIN = 0.0f;
constexpr float			SAND_DEPTH_MAX = 6.0f;
#pragma endregion AlphaSeedGeneration

//---------------------------------------------------------------------------------------------------------------------------------
#pragma region DefaultTerrainGeneration
// Temperature is a noise parameter used only in biome generation and does not affect terrain generation.
// Temperature values are divided into 5 levels.
// The corresponding ranges from level 0 to level 4 are: -1.0~-0.45, -0.45~-0.15, -0.15~0.2, 0.2~0.55, 0.55~1.0.
constexpr float			MIN_TEMPERATURE_L0 = -1.f;
constexpr float			MIN_TEMPERATURE_L1 = -0.45f;
constexpr float			MIN_TEMPERATURE_L2 = -0.15f;
constexpr float			MIN_TEMPERATURE_L3 = 0.2f;
constexpr float			MIN_TEMPERATURE_L4 = 0.55f;
constexpr float			MAX_TEMPERATURE_L4 = 1.f;

// Humidity (also known as vegetation) is a noise parameter used only in biome generation and does not affect terrain generation.
// Humidity values are also divided into 5 levels.
// The corresponding ranges from level 0 to level 4 are: -1.0~-0.35, -0.35~-0.1, -0.1~0.1, 0.1~0.3, 0.3~1.0.
constexpr float			MIN_HUMIDITY_L0 = -1.f;
constexpr float			MIN_HUMIDITY_L1 = -0.35f;
constexpr float			MIN_HUMIDITY_L2 = -0.1f;
constexpr float			MIN_HUMIDITY_L3 = 0.1f;
constexpr float			MIN_HUMIDITY_L4 = 0.3f;
constexpr float			MAX_HUMIDITY_L4 = 1.f;

// Continentalness (also known as continents) is used to decide between ocean/beach/land biomes.
// Higher values correspond to more inland biomes.
constexpr float			CONTINENTIALNESS_L0 = -1.2f;
constexpr float			CONTINENTIALNESS_L1 = -1.05f;
constexpr float			CONTINENTIALNESS_L2 = -0.455f;
constexpr float			CONTINENTIALNESS_L3 = -0.19f;
constexpr float			CONTINENTIALNESS_L4 = -0.11f;
constexpr float			CONTINENTIALNESS_L5 = 0.03f;
constexpr float			CONTINENTIALNESS_L6 = 0.3f;
constexpr float			CONTINENTIALNESS_L7 = 1.0f;

// Erosion is used to decide between flat and mountainous terrain. 
// When erosion is high the landscape is generally flat, and where erosion is low the landscape is hilly. 
// Areas with low erosion also tend to generate meadows, snowy slopes, stony peaks, jagged peaks, and frozen peaks. 
// Erosion values are divided into 7 levels. 
// The corresponding ranges from level 0 to level 6 are: -1.0~-0.78, -0.78~-0.375, -0.375~-0.2225, -0.2225~0.05, 0.05~0.45, 0.45~0.55, 0.55~1.0.
constexpr float			MIN_EROSION_L0 = -1.0f;
constexpr float			MIN_EROSION_L1 = -0.78f;
constexpr float			MIN_EROSION_L2 = -0.375f;
constexpr float			MIN_EROSION_L3 = -0.2225f;
constexpr float			MIN_EROSION_L4 = 0.05f;
constexpr float			MIN_EROSION_L5 = 0.45f;
constexpr float			MIN_EROSION_L6 = 0.55f;
constexpr float			MAX_EROSION_L6 = 1.0f;

// The PV (peaks and valleys, aka. ridges folded) value is calculated through the formula 
// 1 − abs(3 *abs(weirdness)) - 2.
constexpr float			MIN_PEAKS_AND_VALLEYS_L0 = -1.f;
constexpr float			MIN_PEAKS_AND_VALLEYS_L1 = -0.85f;
constexpr float			MIN_PEAKS_AND_VALLEYS_L2 = -0.2f;
constexpr float			MIN_PEAKS_AND_VALLEYS_L3 = 0.2f;
constexpr float			MIN_PEAKS_AND_VALLEYS_L4 = 0.7f;
constexpr float			MAX_PEAKS_AND_VALLEYS_L4 = 1.f;

//-------------------------------------------------------------------------
// Cactus Generation Constants
constexpr float CACTUS_SPAWN_CHANCE = 0.02f;

constexpr float CACTUS_ONE_BLOCK_CHANCE = 11.f / 18.f;
constexpr float CACTUS_TWO_BLOCK_CHANCE = 5.f / 18.f;
constexpr float CACTUS_THREE_BLOCK_CHANCE = 2.f / 18.f;

#pragma endregion DefaultTerrainGeneration

#pragma region WorldGenerationCategories
//-------------------------------------------------------------------------
enum ContinentalnessCategory
{
	MUSHROOM_FIELDS,
	DEEP_OCEAN,
	OCEAN,
	COAST,
	NEAR_INLAND,
	MID_INLAND,
	FAR_INLAND
};

//-------------------------------------------------------------------------
enum ErosionCategory
{
	E0, E1, E2, E3, E4, E5, E6
};

//-------------------------------------------------------------------------
enum HumidityCategory
{
	H0, H1, H2, H3, H4
};

//-------------------------------------------------------------------------
enum TemperatureCategory
{
	T0, T1, T2, T3, T4
};

//-------------------------------------------------------------------------
enum PeaksAndValleysCategory
{
	VALLEYS,
	LOW,
	MID,
	HIGH,
	PEAKS
};
#pragma endregion WorldGenerationCategories

//-------------------------------------------------------------------------
struct BiomeSurfaceRules
{
	BlockID m_surfaceBlock = GRASS_BLOCK;
	BlockID m_subsurfaceBlock = DIRT;

	int m_subsurfaceDepth = 3;
	bool m_canFreezeWaterSurface = false;
};

//-------------------------------------------------------------------------
// One candidate per world-aligned 8x8 cell. Candidate offsets [2,5] ensure
// that origins in adjacent cells are at least 5 blocks apart (including across chunks).
constexpr int TREE_PLACEMENT_CELL_SIZE = 8;
constexpr int TREE_PLACEMENT_CELL_PADDING = 2;
constexpr float TREE_PLACEMENT_NOISE_SCALE = 2.3f;
constexpr float TREE_VARIATION_NOISE_SCALE = 3.7f;

//-------------------------------------------------------------------------
struct TreeGenerationRules
{
	TreeType m_primaryTree = TreeType::NONE;
	TreeType m_secondaryTree = TreeType::NONE;

	float m_spawnChance = 0.f;
	float m_secondaryTreeSpawnChance = 0.f;

	int m_minSpacing = 4;
};

//-------------------------------------------------------------------------
struct TerrainColumnData
{
	std::string m_biome;
	BiomeType m_biomeType = BiomeType::UNKNOWN;

	float m_temperature = 0.f;
	float m_humidity = 0.f;

	int m_terrainHeight = 0;
	int m_dirtDepth = 0;

	float m_density = 0.f;
	float m_continentalness = 0.f;
	float m_erosion = 0.f;
	float m_weirdness = 0.f;
	float m_peaksAndValleys = 0.f;

	ContinentalnessCategory m_continentalnessCategory = NEAR_INLAND;
	ErosionCategory m_erosionCategory = E3;
	HumidityCategory m_humidityCategory = H2;
	TemperatureCategory m_temperatureCategory = T2;
	PeaksAndValleysCategory m_peaksAndValleysCategory = MID;
};

//-------------------------------------------------------------------------
class Chunk
{
public:
	Chunk() = default;
	Chunk(World* owner, IntVec2 chunkCoords);
	~Chunk();

	// Update Functions
	void						Update(float deltaSeconds);

	// Render Functions - Public
	void						Render() const;
	void						RenderGrassOverlay() const;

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
	void						GenerateBlocks(WorldGenerationSettings const& worldGenerationSettings);
	void						GenerateBlocksForChunk_Alpha(IntVec2 chunkCoords);
	void						GenerateBlocksForChunk_Superflat(IntVec2 chunkCoords);
	void						GenerateBlocksForChunk_Default(IntVec2 chunkCoords, WorldGenerationSettings const& settings);
	void						GenerateBlocksForChunk_Aether(IntVec2 chunkCoords, WorldGenerationSettings const& settings);
	void						GenerateTreesForChunk_Aether(AetherIslandNoise const& noise, int treePadding);
	void						PlaceAetherTreeBlock(IntVec3 const& localCoords, BlockID blockID);
	BlockID						GetGeneratedOreValues(float oreNoise);
	void						GenerateBlocksForChunk_Legacy(IntVec2 chunkCoords);

	TerrainColumnData			GenerateTerrainColumnData(int globalX, int globalY, WorldGenerationSettings const& settings);

	// Tree Generation Helper Functions
	void						GenerateTreesForChunk(WorldGenerationSettings const& settings);
	void						GenerateTreesFromOriginChunk(IntVec2 const& originChunkCoords, WorldGenerationSettings const& settings);
	void						ApplyTreeStamp(TreeStamp const& treeStamp, IntVec3 const& treeOrigin);
	TreeGenerationRules			GetTreeGenerationRules(BiomeType biomeType) const;
	bool						CanSpawnTreeAtGlobalCoords(int globalX, int globalY, WorldGenerationSettings const& settings);

	// Cactus Generation Helper Functions
	void						GenerateCactiForChunk(WorldGenerationSettings const& settings);
	void						PlaceCactusStamp(CactusStamp const& stamp, IntVec3 const& localBaseCoords);
	int							GetRandomCactusHeight() const;

	// Mushroom Generation Helper Functions
	// void						GenerateMushroomTreesForChunk(WorldGenerationSettings const& settings);
	// void						GenerateMushroomTreesFromOriginChunk(IntVec2 const& originChunkCoords, WorldGenerationSettings const& settings);
	// void						ApplyMushroomTreeStamp(MushroomStamp const& mushroomStamp, IntVec3 const& mushroomTreeOrigin);


	// Verts Helper Functions
	void						AddVertsForBlocksPerChunk();

	// Chunk File Management Functions
	bool						SaveChunkToFile() const;
	bool						LoadChunkFromFile();
	bool						DoesChunkFileExist() const;
	std::string					GetChunkFilePath() const;
	bool						IsChunkNamingConventionValid(std::vector<uint8_t> const& buffer) const;

	// Metadata Helper Functions
	BlockMetadata*				GetBlockMetaData(int blockIndex);
	BlockMetadata const*		GetBlockMetadata(int blockIndex) const;
	BlockMetadata&				GetOrCreateBlockMetadata(int blockIndex);

	// Terrain Column Data Helper Functions
	TerrainColumnData const*	GetTerrainColumnData(IntVec3 const& globalCoords) const;
	// std::string					GetBiomeNameFromBiomeType(BiomeType biomeType) const;

	IntVec2						GetBiomeColormapCoords(float temperature, float downfall) const;
	IntVec2						GetFoliageColormapCoords(BiomeType biomeType) const;
	int							GetTerrainHeightFromContinentalness(float rawDensityNoise, float rawContinentNoise, float rawErosionNoise, float rawPeaksAndValleysNoise, WorldGenerationSettings const& settings) const;
	BiomeSurfaceRules			GetBiomeSurfaceRules(BiomeType biomeType, int terrainHeight, WorldGenerationSettings const& settings);

	// Public Miscellaneous Helper Functions
	bool						RemoveBlockMetadata(int blockIndex);

	// Biome Override Helper Functions
	bool						TrySetColumnBiome(IntVec3 const& globalCoords, BiomeType biomeType);

private:
	// Chunk Serialization Helpers
	static void					AppendChunkUInt(std::vector<uint8_t>& buffer, uint32_t value);
	static bool					ReadChunkUInt(std::vector<uint8_t> const& buffer, int& offset, uint32_t& value);

	// Terrain Helper Functions
	ContinentalnessCategory		GetContinentalnessCategory(float rawContinentalnessValue);
	ErosionCategory				GetErosionCategory(float rawErosionValue);
	HumidityCategory			GetHumidityCategory(float rawHumidtyValue);
	TemperatureCategory			GetTemperatureCategory(float rawTemperatureValue);
	PeaksAndValleysCategory		GetPeaksAndValleysCategory(float rawPeaksAndValleysValue);

	// Terrain Categorization Helper Functions
	bool						IsInlandBiome(ContinentalnessCategory continentalnessCategory) const;
	BiomeType					GetBiomeTypeCategory(ContinentalnessCategory const& continentalnessCategory, ErosionCategory const& erosionCategory, HumidityCategory const& humidityCategory, TemperatureCategory const& temperatureCategory, PeaksAndValleysCategory const& peaksAndValleysCategory);
	BiomeType					GetBeachBiome(TemperatureCategory temperatureCategory);
	BiomeType					GetMiddleOrBadlandBiome(TemperatureCategory temperatureCategory, HumidityCategory humidityCategory);
	BiomeType					GetBadlandBiome(HumidityCategory humidityCategory);
	BiomeType					GetMiddleBiome(TemperatureCategory temperatureCategory, HumidityCategory humidityCategory);
	BiomeType					GetOceanBiome(ContinentalnessCategory continentalnessCategorty, TemperatureCategory temperatureCategory);
	BiomeType					GetSnowyOrStonyPeakBiome(TemperatureCategory temperatureCategory);

	// Color Helper Functions
	void						ResolveBlockTints(Block const& block, BiomeType biomeType, BlockMetadata const* blockMetadata, Rgba8& baseTint, Rgba8& topTint, Rgba8& grassTint) const;
	float						GetDownfallValueFromBiome(BiomeType biomeType) const;
	float						GetTemperatureValueFromBiome(BiomeType biomeType) const;
	Rgba8						GetFoliageColorFromBiome(BiomeType biomeType) const;
	Rgba8						GetFoliageColorFromBlock(Block const& block, BiomeType biomeType) const;
	Rgba8						GetGrassColorFromBiome(BiomeType biomeType) const;

	// Mesh Generation Helper Functions
	bool						CanRenderFaceAgainstNeighbor(Block const& block, Block const* neighborBlock) const;

	// Conversion Helper Functions
	int							GetIndexFromBlockCoords(IntVec3 const& coords) const;

	// Adding Chunk Verts
	void						AddBlocksForChunk_Legacy(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox, Rgba8 const& tint = Rgba8::WHITE);
	void						AddBlocksForChunk_Default(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide);
	void						AddBlocksForChunk_PerFace(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& baseTint = Rgba8::WHITE, Rgba8 const& topTint = Rgba8::WHITE);
	void						AddGrassSideOverlayVerts(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, Rgba8 const& tint);

	// Chunk Outline Verts Helper Functions
	void						AddOutlineAABB3VertsForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block);

	// Chunk Lighting Helper Functions
	Rgba8						GetFaceLightingColor(Block const* neighbor, unsigned char faceShade, bool isAboveWorld = false);

public:
	World* m_owner;

	bool						m_isActive = false;
	bool						m_isDirtyChunk = true;
	bool						m_needsSaving = false;

	bool						m_isQueuedForMeshRebuild = false;

	IntVec2						m_chunkCoords;
	IntVec3						m_chunkPosition;
	AABB3						m_chunkBounds;

	Block* m_blocks = nullptr;

	Chunk* m_northNeighbor = nullptr;
	Chunk* m_eastNeighbor = nullptr;
	Chunk* m_southNeighbor = nullptr;
	Chunk* m_westNeighbor = nullptr;

	std::atomic<ChunkState>		m_state = ChunkState::MISSING;

	std::vector<VertexPCUTBN>	m_vertexes;
	std::vector<unsigned int>	m_indexes;

	std::vector<VertexPCUTBN>	m_debugVertexes;
	std::vector<unsigned int>	m_debugIndexes;

	VertexBuffer* m_vertexBuffer = nullptr;
	IndexBuffer* m_indexBuffer = nullptr;
	int							m_indexCount = 0;

	std::vector<VertexPCUTBN> m_glassVertexes;

	VertexBuffer* m_aetherVertexBuffer = nullptr;
	IndexBuffer* m_aetherIndexBuffer = nullptr;
	unsigned int m_aetherIndexCount = 0;

	VertexBuffer* m_debugVertexBuffer = nullptr;
	IndexBuffer* m_debugIndexBuffer = nullptr;
	int							m_debugIndexCount = 0;

private:
	std::map<int, BlockMetadata> m_blockMetadata;
	std::vector<TerrainColumnData> m_terrainColumnData;

	// Grass will have its separate rendering
	std::vector<VertexPCUTBN> m_grassOverlayVertexes;
	std::vector<unsigned int> m_grassOverlayIndexes;

	VertexBuffer* m_grassOverlayVertexBuffer = nullptr;
	IndexBuffer* m_grassOverlayIndexBuffer = nullptr;

	unsigned int m_grassOverlayIndexCount = 0;
};