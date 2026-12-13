#include "Game/Chunk.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>

#include "Game/App.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/BlockRenderingUtils.hpp"
#include "Game/Game.hpp"
#include "Game/WorldGenerationSettings.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/Easing.hpp"

#include <cstring>
#include "ThirdParty/Noise/RawNoise.hpp"
#include "ThirdParty/Noise/SmoothNoise.hpp"
#include <Engine/Core/ErrorWarningAssert.hpp>

//-------------------------------------------------------------------------
class AetherIslandNoise
{
public:
	// Build once per chunk using its world-space XY origin, including negative origins. Sizes must be positive.
	void Build(int worldMinX, int worldMinY, int sizeX, int sizeY, int sizeZ, unsigned int seed);

	// Sample in-bounds local block coordinates after Build. Positive density is solid.
	float GetDensity(int localX, int localY, int localZ) const;

private:
	float GetGridDensity(int gridX, int gridY, int gridZ) const;

	int m_offsetX = 0;
	int m_offsetY = 0;
	int m_gridSizeX = 0;
	int m_gridSizeY = 0;
	std::vector<float> m_grid;
};

//-------------------------------------------------------------------------
constexpr int AETHER_TREE_RADIUS = 2;
constexpr int ISLAND_CELL_SIZE_XY = 8;
constexpr int ISLAND_CELL_SIZE_Z = 4;
constexpr float ISLAND_SECOND_PERLIN_FREQUENCY = 1.0181269f;

//-------------------------------------------------------------------------
int GetIslandCellOrigin(int position)
{
	int remainder = position % ISLAND_CELL_SIZE_XY;
	if (remainder < 0)
	{
		remainder += ISLAND_CELL_SIZE_XY;
	}

	return position - remainder;
}

//-------------------------------------------------------------------------
float InterpolateIslandDensity(float start, float end, float fraction)
{
	return start + (end - start) * fraction;
}

//-------------------------------------------------------------------------
float GetIslandSmoothRamp(float value, float start, float end)
{
	float fraction = std::clamp((value - start) / (end - start), 0.f, 1.f);
	return fraction * fraction * (3.f - 2.f * fraction);
}

//-------------------------------------------------------------------------
float SampleIslandDoublePerlin2D(float x, float y, float scale, unsigned int octaves, unsigned int seed)
{
	float first = Compute2dPerlinNoise(x, y, scale, octaves, 0.5f, 2.f, false, seed);
	float second = Compute2dPerlinNoise(x * ISLAND_SECOND_PERLIN_FREQUENCY, y * ISLAND_SECOND_PERLIN_FREQUENCY,
		scale, octaves, 0.5f, 2.f, false, seed + 101u);
	return 0.5f * (first + second);
}

//-------------------------------------------------------------------------
float SampleIslandDoublePerlin3D(float x, float y, float z, float scale, unsigned int octaves, unsigned int seed)
{
	float first = Compute3dPerlinNoise(x, y, z, scale, octaves, 0.5f, 2.f, false, seed);
	float second = Compute3dPerlinNoise(x * ISLAND_SECOND_PERLIN_FREQUENCY, y * ISLAND_SECOND_PERLIN_FREQUENCY,
		z * ISLAND_SECOND_PERLIN_FREQUENCY, scale, octaves, 0.5f, 2.f, false, seed + 101u);
	return 0.5f * (first + second);
}

//-------------------------------------------------------------------------
float SampleIslandBlendedNoise(float x, float y, float z, unsigned int seed)
{
	// A low-frequency field chooses how much each independent 3D field contributes.
	float lower = Compute3dPerlinNoise(x, y, z * 1.6f, 92.f, 4u, 0.5f, 2.f, true, seed + 307u);
	float upper = Compute3dPerlinNoise(x, y, z * 1.6f, 60.f, 4u, 0.5f, 2.f, true, seed + 347u);
	float selector = Compute3dPerlinNoise(x, y, z, 240.f, 2u, 0.5f, 2.f, true, seed + 389u);
	float blend = std::clamp(0.5f + selector, 0.f, 1.f);
	return InterpolateIslandDensity(lower, upper, blend);
}

//-------------------------------------------------------------------------
float GetIslandGridSample(float x, float y, float z, float islandMask, float baseCenter, float shatteredCenter, unsigned int seed)
{
	// Vertical falloff leaves open sky below and between islands.
	float shape = SampleIslandBlendedNoise(x, y, z, seed);
	float underside = GetIslandSmoothRamp(z, baseCenter - 34.f, baseCenter);
	float top = 1.f - GetIslandSmoothRamp(z, baseCenter, baseCenter + 18.f);
	float baseDensity = islandMask + 0.65f * shape + 1.3f * (underside * top - 1.f);

	// The low-value bands of two absolute Perlin fields carve the main mass.
	float rarity = 1.f;
	if (shape > 0.15f)
	{
		rarity = 1.5f;
	}
	float cave = std::fabs(SampleIslandDoublePerlin3D(x, y, z, 28.f * rarity, 2u, seed + 431u));
	float thickness = std::fabs(SampleIslandDoublePerlin3D(x, y, z, 57.f, 1u, seed + 487u));
	float caveDensity = rarity * cave + 0.45f * thickness - 0.092f + 0.072f * GetIslandSmoothRamp(z, baseCenter, baseCenter + 12.f);
	float density = GetMin(baseDensity, caveDensity);

	// Thin higher fragments use a separate mask and fade in as elevation increases.
	float shatteredBand = GetIslandSmoothRamp(z, shatteredCenter - 12.f, shatteredCenter);
	shatteredBand *= 1.f - GetIslandSmoothRamp(z, shatteredCenter, shatteredCenter + 10.f);
	float detail = SampleIslandDoublePerlin3D(x, y, z * 1.8f, 43.f, 3u, seed + 521u);
	float shatteredDensity = 0.45f * islandMask + 0.30f * shape + 0.95f * detail - 0.31f;
	shatteredDensity += 1.4f * (shatteredBand - 1.f);

	float edgeFade = GetIslandSmoothRamp(z, 0.f, 8.f) * (1.f - GetIslandSmoothRamp(z, 112.f, 128.f));
	return InterpolateIslandDensity(-1.f, GetMax(density, shatteredDensity), edgeFade);
}

//-------------------------------------------------------------------------
void AetherIslandNoise::Build(int worldMinX, int worldMinY, int sizeX, int sizeY, int sizeZ, unsigned int seed)
{
	int gridOriginX = GetIslandCellOrigin(worldMinX);
	int gridOriginY = GetIslandCellOrigin(worldMinY);
	m_offsetX = worldMinX - gridOriginX;
	m_offsetY = worldMinY - gridOriginY;
	m_gridSizeX = (m_offsetX + sizeX - 1) / ISLAND_CELL_SIZE_XY + 2;
	m_gridSizeY = (m_offsetY + sizeY - 1) / ISLAND_CELL_SIZE_XY + 2;
	int gridSizeZ = (sizeZ - 1) / ISLAND_CELL_SIZE_Z + 2;
	m_grid.resize((std::size_t)m_gridSizeX * m_gridSizeY * gridSizeZ);
	float heightScale = 128.f / (float)sizeZ;

	for (int y = 0; y < m_gridSizeY; y++)
	{
		for (int x = 0; x < m_gridSizeX; x++)
		{
			float worldX = (float)(gridOriginX + x * ISLAND_CELL_SIZE_XY);
			float worldY = (float)(gridOriginY + y * ISLAND_CELL_SIZE_XY);
			float shiftX = 26.f * Compute2dPerlinNoise(worldX, worldY, 190.f, 2u, 0.5f, 2.f, true, seed + 11u);
			float shiftY = 26.f * Compute2dPerlinNoise(worldX, worldY, 190.f, 2u, 0.5f, 2.f, true, seed + 47u);
			float warpedX = worldX + shiftX;
			float warpedY = worldY + shiftY;

			float footprint = SampleIslandDoublePerlin2D(warpedX, warpedY, 260.f, 3u, seed + 83u);
			float ridges = std::fabs(SampleIslandDoublePerlin2D(warpedX, warpedY, 110.f, 2u, seed + 127u));
			float erosion = std::fabs(SampleIslandDoublePerlin2D(warpedX, warpedY, 310.f, 2u, seed + 163u));
			float elevation = SampleIslandDoublePerlin2D(warpedX, warpedY, 210.f, 2u, seed + 197u);
			float shatteredElevation = SampleIslandDoublePerlin2D(warpedX, warpedY, 128.f, 2u, seed + 239u);
			float islandMask = 1.8f * footprint + 0.2f * ridges - 0.4f * erosion - 0.04f;
			float baseCenter = 48.f + 22.f * elevation;
			float shatteredCenter = 78.f + 20.f * shatteredElevation;

			for (int z = 0; z < gridSizeZ; z++)
			{
				float worldZ = (float)(z * ISLAND_CELL_SIZE_Z) * heightScale;
				std::size_t index = ((std::size_t)z * m_gridSizeY + y) * m_gridSizeX + x;
				m_grid[index] = GetIslandGridSample(warpedX, warpedY, worldZ, islandMask, baseCenter, shatteredCenter, seed);
			}
		}
	}
}

//-------------------------------------------------------------------------
float AetherIslandNoise::GetGridDensity(int gridX, int gridY, int gridZ) const
{
	std::size_t index = ((std::size_t)gridZ * m_gridSizeY + gridY) * m_gridSizeX + gridX;
	return m_grid[index];
}

//-------------------------------------------------------------------------
float AetherIslandNoise::GetDensity(int localX, int localY, int localZ) const
{
	int sampleX = m_offsetX + localX;
	int sampleY = m_offsetY + localY;
	int gridX = sampleX / ISLAND_CELL_SIZE_XY;
	int gridY = sampleY / ISLAND_CELL_SIZE_XY;
	int gridZ = localZ / ISLAND_CELL_SIZE_Z;
	float fractionX = (float)(sampleX % ISLAND_CELL_SIZE_XY) / ISLAND_CELL_SIZE_XY;
	float fractionY = (float)(sampleY % ISLAND_CELL_SIZE_XY) / ISLAND_CELL_SIZE_XY;
	float fractionZ = (float)(localZ % ISLAND_CELL_SIZE_Z) / ISLAND_CELL_SIZE_Z;

	float lowerSouth = InterpolateIslandDensity(GetGridDensity(gridX, gridY, gridZ), GetGridDensity(gridX + 1, gridY, gridZ), fractionX);
	float lowerNorth = InterpolateIslandDensity(GetGridDensity(gridX, gridY + 1, gridZ), GetGridDensity(gridX + 1, gridY + 1, gridZ), fractionX);
	float upperSouth = InterpolateIslandDensity(GetGridDensity(gridX, gridY, gridZ + 1), GetGridDensity(gridX + 1, gridY, gridZ + 1), fractionX);
	float upperNorth = InterpolateIslandDensity(GetGridDensity(gridX, gridY + 1, gridZ + 1), GetGridDensity(gridX + 1, gridY + 1, gridZ + 1), fractionX);
	float lower = InterpolateIslandDensity(lowerSouth, lowerNorth, fractionY);
	float upper = InterpolateIslandDensity(upperSouth, upperNorth, fractionY);
	return InterpolateIslandDensity(lower, upper, fractionZ);
}

//-------------------------------------------------------------------------
Chunk::Chunk(World* owner, IntVec2 chunkCoords)
	: m_owner(owner)
	, m_chunkCoords(chunkCoords)
{
	m_chunkPosition = IntVec3(chunkCoords.x * CHUNK_SIZE_X, chunkCoords.y * CHUNK_SIZE_Y, 0);

	Vec3 minChunkBounds = Vec3((float)m_chunkPosition.x, (float)m_chunkPosition.y, 0.f);
	Vec3 maxChunkBounds = Vec3((float)m_chunkPosition.x + CHUNK_SIZE_X, (float)m_chunkPosition.y + CHUNK_SIZE_Y, (float)CHUNK_SIZE_Z);
	m_chunkBounds = AABB3(minChunkBounds, maxChunkBounds);

	m_isActive = false;
	m_isDirtyChunk = true;
	m_needsSaving = false;
}

//-------------------------------------------------------------------------
Chunk::~Chunk()
{
	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}
	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}
	if (m_debugIndexBuffer)
	{
		delete m_debugIndexBuffer;
		m_debugIndexBuffer = nullptr;
	}
	if (m_debugVertexBuffer)
	{
		delete m_debugVertexBuffer;
		m_debugVertexBuffer = nullptr;
	}
	if (m_grassOverlayVertexBuffer)
	{
		delete m_grassOverlayVertexBuffer;
		m_grassOverlayVertexBuffer = nullptr;
	}
	if (m_grassOverlayIndexBuffer)
	{
		delete m_grassOverlayIndexBuffer;
		m_grassOverlayIndexBuffer = nullptr;
	}

	delete m_aetherVertexBuffer;
	delete m_aetherIndexBuffer;

	delete[] m_blocks;
	m_blocks = nullptr;
}

//-------------------------------------------------------------------------
void Chunk::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//-------------------------------------------------------------------------
void Chunk::Render() const
{
	if (m_vertexBuffer && m_indexBuffer && m_indexCount > 0)
	{
		g_engine->m_renderer->BindShader(m_owner->m_worldShader);
		g_engine->m_renderer->BindTexture(m_owner->m_spritesheetTexture);
		g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, m_indexCount);
	}

	if (m_aetherVertexBuffer && m_aetherIndexBuffer && m_aetherIndexCount > 0)
	{
		Texture* texture = m_owner->m_aetherSpritesheetTexture;
		g_engine->m_renderer->BindShader(m_owner->m_worldShader);
		g_engine->m_renderer->BindTexture(texture);
		g_engine->m_renderer->DrawIndexedVertexBuffer(m_aetherVertexBuffer, m_aetherIndexBuffer, m_aetherIndexCount);
	}

	if (m_owner->m_owner->m_canRenderDebugInfo)
	{
		if (m_debugVertexBuffer && m_debugIndexBuffer && m_debugIndexCount > 0)
		{
			g_engine->m_renderer->BindShader(nullptr);
			g_engine->m_renderer->BindTexture(nullptr);
			g_engine->m_renderer->DrawIndexedVertexBuffer(m_debugVertexBuffer, m_debugIndexBuffer, m_debugIndexCount);
		}
	}
}

//-------------------------------------------------------------------------
void Chunk::GenerateBlocks(WorldGenerationSettings const& worldGenerationSettings)
{
	if (!m_owner)			return;
	if (!m_owner->m_owner)	return;

	switch (m_owner->m_owner->m_worldGenerationType)
	{
		case WORLD_SUPERFLAT:	GenerateBlocksForChunk_Superflat(m_chunkCoords);							break;
		case WORLD_ALPHA:		GenerateBlocksForChunk_Alpha(m_chunkCoords);								break;
		case WORLD_DEFAULT:		GenerateBlocksForChunk_Default(m_chunkCoords, worldGenerationSettings);		break;
		case WORLD_AETHER:		GenerateBlocksForChunk_Aether(m_chunkCoords, worldGenerationSettings);		break;
	}
}

//-------------------------------------------------------------------------
void Chunk::GenerateBlocksForChunk_Alpha(IntVec2 chunkCoords)
{
	if (!m_blocks)
	{
		m_blocks = new Block[BLOCKS_PER_CHUNK];
	}

	m_chunkPosition = IntVec3(chunkCoords.x * CHUNK_SIZE_X, chunkCoords.y * CHUNK_SIZE_Y, 0);
	int spriteSheetDimensionsX = m_owner->m_spriteSheet->GetSpritesPerRow();
	int spriteSheetDimensionsY = m_owner->m_spriteSheet->GetSpritesPerColumn();
	IntVec2 spriteSheetDimensions = IntVec2(spriteSheetDimensionsX, spriteSheetDimensionsY);

	// Derive deterministic seeds for each noise channel
	unsigned int seed = m_owner->m_seed;
	unsigned int terrainSeed = seed;
	unsigned int humiditySeed = seed + 1;
	unsigned int temperatureSeed = humiditySeed + 1;
	unsigned int hillSeed = temperatureSeed + 1;
	unsigned int oceanSeed = hillSeed + 1;
	unsigned int dirtSeed = oceanSeed + 1;

	int reservedSize = CHUNK_SIZE_X * CHUNK_SIZE_Y;
	m_terrainColumnData.resize(reservedSize);

	/// Compute Surface and Biome Fields per (x,y) pillar
	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			int globalX = chunkCoords.x * CHUNK_SIZE_X + x;
			int globalY = chunkCoords.y * CHUNK_SIZE_Y + y;
			float globalX_Float = (float)globalX;
			float globalY_Float = (float)globalY;

			float humidity = 0.5f + 0.5f * Compute2dPerlinNoise(globalX_Float, globalY_Float, HUMIDITY_NOISE_SCALE, HUMIDITY_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, humiditySeed);
			float temperature = Get2dNoiseNegOneToOne(globalX, globalY, temperatureSeed) * TEMPERATURE_RAW_NOISE_SCALE;
			temperature += 0.5f + 0.5f * Compute2dPerlinNoise(globalX_Float, globalY_Float, TEMPERATURE_NOISE_SCALE, TEMPERATURE_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, temperatureSeed);
			float rawHill = Compute2dPerlinNoise(globalX_Float, globalY_Float, HILLINESS_NOISE_SCALE, HILLINESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, hillSeed);
			float hill = SmoothStep3(RangeMap(rawHill, -1, 1, 0, 1));
			float ocean = Compute2dPerlinNoise(globalX_Float, globalY_Float, OCEANESS_NOISE_SCALE, OCEANESS_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, oceanSeed);
			float rawTerrain = Compute2dPerlinNoise(globalX_Float, globalY_Float, TERRAIN_NOISE_SCALE, TERRAIN_NOISE_OCTAVES, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, terrainSeed);
			float terrainHeight_Float = (float)DEFAULT_TERRAIN_HEIGHT + hill * RangeMap(abs(rawTerrain), 0.f, 1.f, -RIVER_DEPTH, DEFAULT_TERRAIN_HEIGHT);
			float oceanBlend = 0.f;

			if (ocean > OCEAN_START_THRESHOLD)
			{
				oceanBlend = RangeMapClamped(ocean, OCEAN_START_THRESHOLD, OCEAN_END_THRESHOLD, 0.f, 1.f);
				terrainHeight_Float -= Interpolate(0, OCEAN_DEPTH, oceanBlend);
			}

			float dirtDepthPct = Get2dNoiseZeroToOne(globalX, globalY, dirtSeed);
			int dirtDepth = MIN_DIRT_OFFSET_Z + RoundDownToInt(dirtDepthPct * (MAX_DIRT_OFFSET_Z - MIN_DIRT_OFFSET_Z));

			int indexXY = y * CHUNK_SIZE_X + x;
			m_terrainColumnData[indexXY].m_humidity = humidity;
			m_terrainColumnData[indexXY].m_temperature = temperature;
			m_terrainColumnData[indexXY].m_terrainHeight = (int)floor(terrainHeight_Float);
			m_terrainColumnData[indexXY].m_dirtDepth = dirtDepth;

			TerrainColumnData& columnData = m_terrainColumnData[indexXY];
			columnData.m_temperature = temperature;
			columnData.m_humidity = humidity;
			columnData.m_terrainHeight = (int)floorf(terrainHeight_Float);
			columnData.m_dirtDepth = dirtDepth;
		}
	}

	/// Pass 2: Assign block types for every (x,y,z)
	for (int z = 0; z < CHUNK_SIZE_Z; z++)
	{
		for (int y = 0; y < CHUNK_SIZE_Y; y++)
		{
			for (int x = 0; x < CHUNK_SIZE_X; x++)
			{
				BlockDefinition* definition = nullptr;

				IntVec3 localCoords = IntVec3(x, y, z);
				IntVec3 globalCoords = GetGlobalCoords(chunkCoords, localCoords);
				int index = LocalCoordsToIndex(localCoords);
				int indexXY = y * CHUNK_SIZE_X + x;

				Vec3 globalBlockMins = Vec3((float)globalCoords.x, (float)globalCoords.y, (float)globalCoords.z);
				Vec3 globalBlockMaxs = Vec3(globalBlockMins.x + 1.f, globalBlockMins.y + 1.f, globalBlockMins.z + 1.f);

				BlockID& blockData = m_blocks[index].m_blockID;

				int terrainHeight = m_terrainColumnData[indexXY].m_terrainHeight;
				int dirtDepth = m_terrainColumnData[indexXY].m_dirtDepth;
				float humidity = m_terrainColumnData[indexXY].m_humidity;
				float temperature = m_terrainColumnData[indexXY].m_temperature;
				int iceDepth = (int)DEFAULT_TERRAIN_HEIGHT - (int)floor(RangeMapClamped(temperature, ICE_TEMPERATURE_MIN, ICE_TEMPERATURE_MAX, ICE_DEPTH_MIN, ICE_DEPTH_MAX));

				/// Temperature-driven ice ceiling depth
				if (globalCoords.z > terrainHeight && globalCoords.z < SEA_LEVEL_Z)
				{
					if (temperature < ICE_TEMPERATURE_MAX && globalCoords.z > iceDepth)
					{
						blockData = ICE;
						definition = BlockDefinition::GetByName("Ice");
					}
					else
					{
						blockData = WATER;
						definition = BlockDefinition::GetByName("Water");
					}
				}

				/// Surface block (grass vs sand by humidity and elevation)
				if (globalCoords.z == terrainHeight)
				{
					if (humidity < MIN_SAND_HUMIDITY || (humidity < MAX_SAND_HUMIDITY && terrainHeight <= DEFAULT_TERRAIN_HEIGHT))
					{
						blockData = SAND;
						definition = BlockDefinition::GetByName("Sand");
					}
					else
					{
						blockData = GRASS_BLOCK;
						definition = BlockDefinition::GetByName("Grass");
					}
				}

				/// Subsurface: dirt or sand cap above stone/ores
				int dirtTopZ = terrainHeight - dirtDepth;
				int sandTopZ = terrainHeight - (int)floor(RangeMapClamped(humidity, MIN_SAND_DEPTH_HUMIDITY, MAX_SAND_HUMIDITY, SAND_DEPTH_MIN, SAND_DEPTH_MAX));

				if (globalCoords.z < terrainHeight && globalCoords.z >= dirtTopZ)
				{
					if (globalCoords.z >= sandTopZ)
					{
						blockData = SAND;
						definition = BlockDefinition::GetByName("Sand");
					}
					else
					{
						blockData = DIRT;
						definition = BlockDefinition::GetByName("Dirt");
					}
				}

				/// Deep underground: special layers, lava/obsidian, ores, stone
				if (globalCoords.z < dirtTopZ)
				{
					if (globalCoords.z == LAYER_1)
					{
						blockData = OBSIDIAN;
						definition = BlockDefinition::GetByName("Obsidian");
					}
					else if (globalCoords.z == BEDROCK_Z)	// Should be bedrock, not lava
					{
						blockData = LAVA;
						definition = BlockDefinition::GetByName("Lava");
					}
					else
					{
						float oreNoise = Get3dNoiseZeroToOne(globalCoords.x, globalCoords.y, globalCoords.z);
						if (oreNoise < DIAMOND_CHANCE)
						{
							blockData = DIAMOND_ORE;
							definition = BlockDefinition::GetByName("Diamond");

						}
						else if (oreNoise < GOLD_CHANCE)
						{
							blockData = GOLD_ORE;
							definition = BlockDefinition::GetByName("Gold");
						}
						else if (oreNoise < IRON_CHANCE)
						{
							blockData = IRON_ORE;
							definition = BlockDefinition::GetByName("Iron");
						}
						else if (oreNoise < COAL_CHANCE)
						{
							blockData = COAL_ORE;
							definition = BlockDefinition::GetByName("Coal");
						}
						else
						{
							blockData = STONE;
							definition = BlockDefinition::GetByName("Stone");
						}
					}
				}

				if (!definition || blockData == 0)	continue;
			}
		}
	}
	m_debugIndexCount = (unsigned int)m_debugIndexes.size();
}

//-------------------------------------------------------------------------
void Chunk::GenerateBlocksForChunk_Superflat(IntVec2 chunkCoords)
{
	if (!m_blocks)
	{
		m_blocks = new Block[BLOCKS_PER_CHUNK];
	}

	m_chunkPosition = IntVec3(chunkCoords.x * CHUNK_SIZE_X, chunkCoords.y * CHUNK_SIZE_Y, 0);
	m_terrainColumnData.resize(CHUNK_SIZE_X * CHUNK_SIZE_Y);

	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			TerrainColumnData& column = m_terrainColumnData[x + y * CHUNK_SIZE_X];
			column.m_biomeType = BiomeType::PLAINS;
			column.m_biome = GetBiomeNameFromBiomeType(column.m_biomeType);
			column.m_humidity = GetDownfallValueFromBiome(column.m_biomeType);
			column.m_temperature = GetTemperatureValueFromBiome(column.m_biomeType);
			column.m_terrainHeight = SUPERFLAT_SURFACE_Z;
			column.m_dirtDepth = SUPERFLAT_SURFACE_Z - BEDROCK_Z - 1;

			for (int z = 0; z < CHUNK_SIZE_Z; z++)
			{
				int index = LocalCoordsToIndex(IntVec3(x, y, z));
				Block& block = m_blocks[index];
				block.m_blockID = AIR;
				block.m_variant = 0;

				if (z == BEDROCK_Z) block.m_blockID = BEDROCK;
				else if (z == SUPERFLAT_SURFACE_Z) block.m_blockID = GRASS_BLOCK;
				else if (z < SUPERFLAT_SURFACE_Z) block.m_blockID = DIRT;
			}
		}
	}
}

//-------------------------------------------------------------------------
void Chunk::GenerateBlocksForChunk_Default(IntVec2 chunkCoords, WorldGenerationSettings const& settings)
{
	if (!m_blocks)
	{
		m_blocks = new Block[BLOCKS_PER_CHUNK];
	}

	m_chunkPosition = IntVec3(chunkCoords.x * CHUNK_SIZE_X, chunkCoords.y * CHUNK_SIZE_Y, 0);

	int columnCount = CHUNK_SIZE_X * CHUNK_SIZE_Y;
	m_terrainColumnData.resize(columnCount);

	// Terrain Generation
	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			float globalX = (float)(chunkCoords.x * CHUNK_SIZE_X + x);
			float globalY = (float)(chunkCoords.y * CHUNK_SIZE_Y + y);
			int columnIndex = y * CHUNK_SIZE_X + x;
			m_terrainColumnData[columnIndex] = GenerateTerrainColumnData((int)globalX, (int)globalY, settings);
		}
	}

	for (int z = 0; z < CHUNK_SIZE_Z; z++)
	{
		for (int y = 0; y < CHUNK_SIZE_Y; y++)
		{
			for (int x = 0; x < CHUNK_SIZE_X; x++)
			{
				IntVec3 localCoords = IntVec3(x, y, z);
				IntVec3 globalCoords = GetGlobalCoords(chunkCoords, localCoords);

				int blockIndex = LocalCoordsToIndex(localCoords);
				int columnIndex = y * CHUNK_SIZE_X + x;

				TerrainColumnData const& columnData = m_terrainColumnData[columnIndex];

				int terrainHeight = columnData.m_terrainHeight;
				BiomeType biomeType = columnData.m_biomeType;

				BiomeSurfaceRules rules;
				if (settings.m_isBlockReplacementEnabled)
				{
					rules = GetBiomeSurfaceRules(biomeType, terrainHeight, settings);
				}

				Block& block = m_blocks[blockIndex];
				block.m_blockID = AIR;
				block.m_variant = 0;

				// Solid terrain
				if (globalCoords.z <= terrainHeight)
				{
					block.m_blockID = STONE;

					// Block Replacement Boolean Check
					if (!settings.m_isBlockReplacementEnabled)	continue;

					// Surface block
					if (globalCoords.z == terrainHeight)
					{
						block.m_blockID = rules.m_surfaceBlock;
					}

					// Subsurface block
					else if (globalCoords.z > terrainHeight - rules.m_subsurfaceDepth)
					{
						block.m_blockID = rules.m_subsurfaceBlock;
					}

					// Obsidian layer
					else if (globalCoords.z == LAYER_1)
					{
						int rng = g_rng->RollRandomIntInRange(0, 1);
						float oreNoise = g_rng->RollRandomFloatZeroToOne();
						block.m_blockID = rng == 1 ? BEDROCK : GetGeneratedOreValues(oreNoise);
					}

					// Lava (BEDROCK) layer
					else if (globalCoords.z == BEDROCK_Z)
					{
						block.m_blockID = BEDROCK;
					}

					// Sporatic Ores
					else
					{
						float oreNoise = g_rng->RollRandomFloatZeroToOne();
						block.m_blockID = GetGeneratedOreValues(oreNoise);
					}
				}

				// Water above terrain
				else if (settings.m_isSeaEnabled && globalCoords.z < settings.m_seaLevel)
				{
					block.m_blockID = WATER;

					// Freeze the topmost water layer when required
					if (rules.m_canFreezeWaterSurface && globalCoords.z == settings.m_seaLevel - 1)
					{
						block.m_blockID = ICE;
					}
				}
			}
		}
	}

	GenerateTreesForChunk(settings);
	GenerateCactiForChunk(settings);
}

//-------------------------------------------------------------------------
BlockID GetAetherBlockID(char const* name, BlockID fallback)
{
	BlockDefinition const* definition = BlockDefinition::GetByName(name);
	if (!definition || definition->m_blockID <= 255) return fallback;
	return definition->m_blockID;
}

//-------------------------------------------------------------------------
void Chunk::GenerateBlocksForChunk_Aether(IntVec2 chunkCoords, WorldGenerationSettings const& settings)
{
	if (!m_blocks)
	{
		m_blocks = new Block[BLOCKS_PER_CHUNK];
	}

	m_chunkPosition = IntVec3(chunkCoords.x * CHUNK_SIZE_X, chunkCoords.y * CHUNK_SIZE_Y, 0);
	m_terrainColumnData.assign(CHUNK_SIZE_X * CHUNK_SIZE_Y, TerrainColumnData());

	BlockID holystone = GetAetherBlockID("Holystone", STONE);
	BlockID aetherGrass = GetAetherBlockID("AetherGrass", holystone);
	BlockID aetherDirt = GetAetherBlockID("AetherDirt", holystone);
	BlockID enchantedGrass = GetAetherBlockID("EnchantedAetherGrassBlock", aetherGrass);
	BlockID snowyGrass = GetAetherBlockID("SnowyAetherGrass", aetherGrass);
	BlockID quicksoil = GetAetherBlockID("Quicksoil", aetherDirt);
	BlockID ferrosite = GetAetherBlockID("Ferrosite", holystone);
	BlockID undershale = GetAetherBlockID("Undershale", holystone);
	BlockID coldAercloud = GetAetherBlockID("ColdAercloud", AIR);

	// Common ores in both host stones, from the Holy Isles ore features.
	BlockID stoneOres[] = {
		GetAetherBlockID("AmbrosiumOre", holystone),
		GetAetherBlockID("ArkeniumOre", holystone),
		GetAetherBlockID("ZaniteOre", holystone),
		GetAetherBlockID("GravititeOre", holystone)
	};
	BlockID shaleOres[] = {
		GetAetherBlockID("UndershaleAmbrosiumOre", undershale),
		GetAetherBlockID("UndershaleArkeniumOre", undershale),
		GetAetherBlockID("UndershaleZaniteOre", undershale),
		GetAetherBlockID("UndershaleGravititeOre", undershale)
	};

	unsigned int seed = m_owner->m_seed;
	int treePadding = settings.m_isBlockReplacementEnabled && settings.m_isTreeGenerationEnabled ? AETHER_TREE_RADIUS : 0;
	AetherIslandNoise noise;
	noise.Build(m_chunkPosition.x - treePadding, m_chunkPosition.y - treePadding,
		CHUNK_SIZE_X + 2 * treePadding, CHUNK_SIZE_Y + 2 * treePadding, CHUNK_SIZE_Z, seed);

	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			int worldX = m_chunkPosition.x + x;
			int worldY = m_chunkPosition.y + y;
			float temperature = SampleIslandDoublePerlin2D((float)worldX, (float)worldY, 250.f, 3u, seed + 577u);
			float vegetation = SampleIslandDoublePerlin2D((float)worldX, (float)worldY, 130.f, 2u, seed + 607u);
			float cloud = Compute2dPerlinNoise((float)worldX, (float)worldY, 72.f, 2u, 0.5f, 2.f, true, seed + 653u);
			float cloudAltitude = CHUNK_SIZE_Z * (0.15f + 0.04f * cloud);

			TerrainColumnData& column = m_terrainColumnData[y * CHUNK_SIZE_X + x];
			column.m_biomeType = BiomeType::PLAINS;
			column.m_biome = GetBiomeNameFromBiomeType(column.m_biomeType);
			column.m_temperature = temperature;
			column.m_humidity = vegetation;
			column.m_terrainHeight = -1;

			for (int z = CHUNK_MAX_Z; z >= 0; z--)
			{
				Block& block = m_blocks[LocalCoordsToIndex(x, y, z)];
				block.m_blockID = AIR;
				block.m_variant = 0;

				float density = noise.GetDensity(x + treePadding, y + treePadding, z);
				if (density <= 0.f) continue;

				block.m_blockID = holystone;
				if (column.m_terrainHeight < 0)
				{
					column.m_terrainHeight = z;
					column.m_density = density;
				}
				if (!settings.m_isBlockReplacementEnabled) continue;

				int depth = column.m_terrainHeight - z;
				if (depth == 0)
				{
					block.m_blockID = aetherGrass;
					if (temperature < -0.19f) block.m_blockID = snowyGrass;
					else if (vegetation > 0.23f) block.m_blockID = enchantedGrass;
					else if (temperature > 0.21f && vegetation < -0.14f) block.m_blockID = quicksoil;
					continue;
				}

				float above = noise.GetDensity(x + treePadding, y + treePadding, z + 1);
				if (depth <= 3 && above > 0.f)
				{
					block.m_blockID = aetherDirt;
					continue;
				}

				if (z < CHUNK_SIZE_Z / 3 && depth > 5) block.m_blockID = undershale;
				else if (vegetation < -0.24f && temperature > 0.08f) block.m_blockID = ferrosite;
				else if (depth <= 5) continue;
				if (block.m_blockID != holystone && block.m_blockID != undershale) continue;

				float vein = Compute3dPerlinNoise((float)worldX, (float)worldY, (float)z, 8.f, 1u, 0.5f, 2.f, false, seed + 691u);
				if (vein < 0.37f) continue;

				float ore = Compute3dPerlinNoise((float)worldX, (float)worldY, (float)z, 16.f, 1u, 0.5f, 2.f, false, seed + 733u);
				int oreIndex = 0;
				if (z < CHUNK_SIZE_Z / 3 && ore > 0.23f) oreIndex = 3;
				else if (z > CHUNK_SIZE_Z / 3 && ore > 0.06f) oreIndex = 2;
				else if (z < CHUNK_SIZE_Z / 2 && ore < -0.12f) oreIndex = 1;

				BlockID oreBlock = stoneOres[oreIndex];
				if (undershale != holystone && block.m_blockID == undershale) oreBlock = shaleOres[oreIndex];
				block.m_blockID = oreBlock;
			}

			if (!settings.m_isBlockReplacementEnabled || cloud <= 0.27f) continue;
			int cloudZ = (int)cloudAltitude;
			Block& cloudBlock = m_blocks[LocalCoordsToIndex(x, y, cloudZ)];
			if (cloudBlock.m_blockID == AIR) cloudBlock.m_blockID = coldAercloud;
		}
	}

	if (treePadding == 0) return;
	GenerateTreesForChunk_Aether(noise, treePadding);
}

//-------------------------------------------------------------------------
void Chunk::GenerateTreesForChunk_Aether(AetherIslandNoise const& noise, int treePadding)
{
	BlockID skyrootLog = GetAetherBlockID("SkyrootLog", AIR);
	BlockID skyrootLeaves = GetAetherBlockID("SkyrootLeaves", AIR);
	BlockID greatrootLog = GetAetherBlockID("GreatrootLog", skyrootLog);
	BlockID greatrootLeaves = GetAetherBlockID("GreatrootLeaves", skyrootLeaves);
	BlockID wisprootLog = GetAetherBlockID("WisprootLog", skyrootLog);
	BlockID wisprootLeaves = GetAetherBlockID("WisprootLeaves", skyrootLeaves);
	if (skyrootLog == AIR || skyrootLeaves == AIR) return;

	unsigned int seed = m_owner->m_seed;
	int minX = m_chunkPosition.x - treePadding;
	int minY = m_chunkPosition.y - treePadding;
	int maxX = m_chunkPosition.x + CHUNK_MAX_X + treePadding;
	int maxY = m_chunkPosition.y + CHUNK_MAX_Y + treePadding;

	// Neighboring chunks evaluate the same world-aligned tree candidates.
	for (int cellY = GetIslandCellOrigin(minY); cellY <= maxY; cellY += ISLAND_CELL_SIZE_XY)
	{
		for (int cellX = GetIslandCellOrigin(minX); cellX <= maxX; cellX += ISLAND_CELL_SIZE_XY)
		{
			unsigned int placement = Get2dNoiseUint(cellX, cellY, seed + 761u);
			int worldX = cellX + 2 + (int)(placement % 4u);
			int worldY = cellY + 2 + (int)((placement >> 2) % 4u);
			if (worldX < minX || worldX > maxX || worldY < minY || worldY > maxY) continue;

			float temperature = SampleIslandDoublePerlin2D((float)worldX, (float)worldY, 250.f, 3u, seed + 577u);
			float vegetation = SampleIslandDoublePerlin2D((float)worldX, (float)worldY, 130.f, 2u, seed + 607u);
			if (temperature > 0.21f && vegetation < -0.14f) continue;

			float spawnChance = vegetation > 0.06f ? 0.55f : 0.18f;
			float spawnRoll = Get2dNoiseZeroToOne(cellX, cellY, seed + 797u);
			if (spawnRoll >= spawnChance) continue;

			int height = 4 + (int)((placement >> 4) % 2u);
			int surfaceZ = CHUNK_MAX_Z;
			while (surfaceZ >= 0 && noise.GetDensity(worldX - minX, worldY - minY, surfaceZ) <= 0.f)
			{
				surfaceZ--;
			}
			if (surfaceZ < 0 || surfaceZ + height + 1 >= CHUNK_SIZE_Z) continue;

			BlockID log = skyrootLog;
			BlockID leaves = skyrootLeaves;
			if (temperature < -0.19f)
			{
				log = wisprootLog;
				leaves = wisprootLeaves;
			}
			else if (vegetation > 0.13f)
			{
				log = greatrootLog;
				leaves = greatrootLeaves;
			}

			int x = worldX - m_chunkPosition.x;
			int y = worldY - m_chunkPosition.y;
			for (int z = 1; z <= height; z++)
			{
				PlaceAetherTreeBlock(IntVec3(x, y, surfaceZ + z), log);
			}

			for (int z = height - 1; z <= height + 1; z++)
			{
				int radius = z == height + 1 ? 1 : AETHER_TREE_RADIUS;
				for (int offsetY = -radius; offsetY <= radius; offsetY++)
				{
					for (int offsetX = -radius; offsetX <= radius; offsetX++)
					{
						if (std::abs(offsetX) + std::abs(offsetY) > radius + 1) continue;
						PlaceAetherTreeBlock(IntVec3(x + offsetX, y + offsetY, surfaceZ + z), leaves);
					}
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
void Chunk::PlaceAetherTreeBlock(IntVec3 const& localCoords, BlockID blockID)
{
	if (localCoords.x < 0 || localCoords.x >= CHUNK_SIZE_X) return;
	if (localCoords.y < 0 || localCoords.y >= CHUNK_SIZE_Y) return;

	Block& block = m_blocks[LocalCoordsToIndex(localCoords)];
	if (block.m_blockID != AIR) return;
	block.m_blockID = blockID;
}

//-------------------------------------------------------------------------
BlockID Chunk::GetGeneratedOreValues(float oreNoise)
{
	if (oreNoise < DIAMOND_CHANCE)		return DIAMOND_ORE;
	if (oreNoise < GOLD_CHANCE)			return GOLD_ORE;
	if (oreNoise < IRON_CHANCE)			return IRON_ORE;
	if (oreNoise < COAL_CHANCE)			return COAL_ORE;
	return STONE;
}

//-------------------------------------------------------------------------
void Chunk::AddVertsForBlocksPerChunk()
{
	/// Reset relevant variables for verts addition
	m_indexes.clear();
	m_vertexes.clear();

	m_grassOverlayVertexes.clear();
	m_grassOverlayIndexes.clear();

	m_glassVertexes.clear();
	std::vector<unsigned int> glassIndexes;

	std::vector<VertexPCUTBN> aetherVertexes;
	std::vector<unsigned int> aetherIndexes;

	for (int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; blockIndex++)
	{
		BlockIterator blockIterator(this, blockIndex);
		Block* block = blockIterator.GetBlock();
		if (!block || block->m_blockID == AIR) continue;

		// Block Definition
		BlockDefinition* blockDefinition = BlockDefinition::GetByID((int)block->m_blockID);
		if (!blockDefinition || !blockDefinition->m_isVisible) continue;

		// Neighbor Visibility
		Block* eastBlock = blockIterator.GetEastNeighbor().GetBlock();
		Block* westBlock = blockIterator.GetWestNeighbor().GetBlock();
		Block* northBlock = blockIterator.GetNorthNeighbor().GetBlock();
		Block* southBlock = blockIterator.GetSouthNeighbor().GetBlock();
		Block* topBlock = blockIterator.GetTopNeighbor().GetBlock();
		Block* bottomBlock = blockIterator.GetBottomNeighbor().GetBlock();

		bool canAddEastSide = CanRenderFaceAgainstNeighbor(*block, eastBlock);
		bool canAddWestSide = CanRenderFaceAgainstNeighbor(*block, westBlock);
		bool canAddNorthSide = CanRenderFaceAgainstNeighbor(*block, northBlock);
		bool canAddSouthSide = CanRenderFaceAgainstNeighbor(*block, southBlock);
		bool canAddTopSide = CanRenderFaceAgainstNeighbor(*block, topBlock);
		bool canAddBottomSide = CanRenderFaceAgainstNeighbor(*block, bottomBlock);

		if (!canAddEastSide && !canAddWestSide && !canAddNorthSide &&
			!canAddSouthSide && !canAddTopSide && !canAddBottomSide) continue;

		SpriteSheet const* spriteSheet = m_owner->GetBlockSpriteSheet(block->m_blockID);
		if (!spriteSheet) continue;
		int spriteSheetDimensionsX = spriteSheet->GetSpritesPerRow();
		int spriteSheetDimensionsY = spriteSheet->GetSpritesPerColumn();

		BlockVariantDefinition const* variantDefinition = blockDefinition->GetByVariant(block->m_variant);

		IntVec2 topSpriteCoords = blockDefinition->m_topSpriteCoords;
		IntVec2 bottomSpriteCoords = blockDefinition->m_bottomSpriteCoords;
		IntVec2 sideSpriteCoords = blockDefinition->m_sideSpriteCoords;
		IntVec2 northSpriteCoords = blockDefinition->m_northSpriteCoords;
		IntVec2 southSpriteCoords = blockDefinition->m_southSpriteCoords;
		IntVec2 eastSpriteCoords = blockDefinition->m_eastSpriteCoords;
		IntVec2 westSpriteCoords = blockDefinition->m_westSpriteCoords;

		if (variantDefinition)
		{
			topSpriteCoords = variantDefinition->m_topSpriteCoords;
			bottomSpriteCoords = variantDefinition->m_bottomSpriteCoords;
			sideSpriteCoords = variantDefinition->m_sideSpriteCoords;
			northSpriteCoords = variantDefinition->m_northSpriteCoords;
			southSpriteCoords = variantDefinition->m_southSpriteCoords;
			eastSpriteCoords = variantDefinition->m_eastSpriteCoords;
			westSpriteCoords = variantDefinition->m_westSpriteCoords;
		}

		// Block Bounds
		IntVec3 localCoords = IndexToLocalCoords(blockIndex);
		IntVec3 globalCoords = GetGlobalCoords(m_chunkCoords, localCoords);

		Rgba8 baseTint, topTint, grassTint;
		TerrainColumnData const* column = GetTerrainColumnData(globalCoords);
		BiomeType biomeType = column ? column->m_biomeType : BiomeType::PLAINS;
		ResolveBlockTints(*block, biomeType, GetBlockMetadata(blockIndex), baseTint, topTint, grassTint);


		Vec3 globalBlockMins = Vec3((float)globalCoords.x, (float)globalCoords.y, (float)globalCoords.z);
		Vec3 globalBlockMaxs = globalBlockMins + Vec3(1.f, 1.f, 1.f);

		// Texture UVs
		Vec2 topBlockTextureMins = Vec2((float)topSpriteCoords.x / (float)spriteSheetDimensionsX, (float)topSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 topBlockTextureMaxs = Vec2((float)(topSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(topSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);
		Vec2 bottomBlockTextureMins = Vec2((float)bottomSpriteCoords.x / (float)spriteSheetDimensionsX, (float)bottomSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 bottomBlockTextureMaxs = Vec2((float)(bottomSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(bottomSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);
		Vec2 sideBlockTextureMins = Vec2((float)sideSpriteCoords.x / (float)spriteSheetDimensionsX, (float)sideSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 sideBlockTextureMaxs = Vec2((float)(sideSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(sideSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);


		Vec2 northBlockTextureMins = Vec2((float)northSpriteCoords.x / (float)spriteSheetDimensionsX, (float)northSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 northBlockTextureMaxs = Vec2((float)(northSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(northSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);
		Vec2 southBlockTextureMins = Vec2((float)southSpriteCoords.x / (float)spriteSheetDimensionsX, (float)southSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 southBlockTextureMaxs = Vec2((float)(southSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(southSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);
		Vec2 eastBlockTextureMins = Vec2((float)eastSpriteCoords.x / (float)spriteSheetDimensionsX, (float)eastSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 eastBlockTextureMaxs = Vec2((float)(eastSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(eastSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);
		Vec2 westBlockTextureMins = Vec2((float)westSpriteCoords.x / (float)spriteSheetDimensionsX, (float)westSpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 westBlockTextureMaxs = Vec2((float)(westSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(westSpriteCoords.y + 1) / (float)spriteSheetDimensionsY);

		std::vector<VertexPCUTBN>* meshVertexes = &m_vertexes;
		std::vector<unsigned int>* meshIndexes = &m_indexes;
		if (block->m_blockID == STAINED_GLASS)
		{
			meshVertexes = &m_glassVertexes;
			meshIndexes = &glassIndexes;
		}
		else if (block->m_blockID > 255)
		{
			meshVertexes = &aetherVertexes;
			meshIndexes = &aetherIndexes;
		}

		std::vector<VertexPCUTBN>& vertexes = *meshVertexes;
		std::vector<unsigned int>& indexes = *meshIndexes;
		size_t firstBlockVertex = vertexes.size();
		BlockRenderingUtils::AddBlockFaces(vertexes, indexes, AABB3(globalBlockMins, globalBlockMaxs), AABB2(topBlockTextureMins, topBlockTextureMaxs), AABB2(bottomBlockTextureMins, bottomBlockTextureMaxs), AABB2(northBlockTextureMins, northBlockTextureMaxs), AABB2(southBlockTextureMins, southBlockTextureMaxs), AABB2(westBlockTextureMins, westBlockTextureMaxs), AABB2(eastBlockTextureMins, eastBlockTextureMaxs), canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide, baseTint, topTint, GetBlockMetadata(blockIndex));
		BlockRenderingUtils::ApplyBlockLighting(vertexes, firstBlockVertex, blockIterator, baseTint, topTint);

		if (block->m_blockID == GRASS_BLOCK)
		{
			size_t firstOverlayVertex = m_grassOverlayVertexes.size();
			BlockRenderingUtils::AddGrassSideOverlayVerts(m_grassOverlayVertexes, m_grassOverlayIndexes, AABB3(globalBlockMins, globalBlockMaxs), canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, grassTint, IntVec2(spriteSheetDimensionsX, spriteSheetDimensionsY), GetBlockMetadata(blockIndex));
			BlockRenderingUtils::ApplyBlockLighting(m_grassOverlayVertexes, firstOverlayVertex, blockIterator, grassTint, grassTint);
		}
	}

	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}

	m_indexCount = (unsigned int)m_indexes.size();

	unsigned int vertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_vertexes.size();
	unsigned int vertexStride = sizeof(VertexPCUTBN);

	if (vertexBufferSize > 0)
	{
		m_vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBufferSize, vertexStride, "Block Vertex Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_vertexes.data(), vertexBufferSize, m_vertexBuffer);
	}

	unsigned int indexBufferSize = sizeof(unsigned int) * (unsigned int)m_indexes.size();

	if (indexBufferSize > 0)
	{
		m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize, "Block Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);
	}

	delete m_aetherVertexBuffer;
	m_aetherVertexBuffer = nullptr;
	delete m_aetherIndexBuffer;
	m_aetherIndexBuffer = nullptr;
	m_aetherIndexCount = (unsigned int)aetherIndexes.size();

	if (m_aetherIndexCount > 0)
	{
		unsigned int aetherVertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)aetherVertexes.size();
		unsigned int aetherIndexBufferSize = sizeof(unsigned int) * m_aetherIndexCount;
		m_aetherVertexBuffer = g_engine->m_renderer->CreateVertexBuffer(aetherVertexBufferSize, vertexStride, "Aether Block Vertex Buffer");
		m_aetherIndexBuffer = g_engine->m_renderer->CreateIndexBuffer(aetherIndexBufferSize, "Aether Block Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(aetherVertexes.data(), aetherVertexBufferSize, m_aetherVertexBuffer);
		g_engine->m_renderer->CopyCPUToGPU(aetherIndexes.data(), aetherIndexBufferSize, m_aetherIndexBuffer);
	}

	m_debugVertexes.clear();
	m_debugIndexes.clear();

	AddOutlineAABB3VertsForChunk(m_debugVertexes, m_debugIndexes, m_chunkBounds);

	if (m_debugVertexBuffer)
	{
		delete m_debugVertexBuffer;
		m_debugVertexBuffer = nullptr;
	}

	if (m_debugIndexBuffer)
	{
		delete m_debugIndexBuffer;
		m_debugIndexBuffer = nullptr;
	}

	m_debugIndexCount = (unsigned int)m_debugIndexes.size();

	unsigned int debugVertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_debugVertexes.size();
	unsigned int debugVertexStride = sizeof(VertexPCUTBN);

	if (debugVertexBufferSize > 0)
	{
		m_debugVertexBuffer = g_engine->m_renderer->CreateVertexBuffer(debugVertexBufferSize, debugVertexStride, "Debug Chunk Vertex Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_debugVertexes.data(), debugVertexBufferSize, m_debugVertexBuffer);
	}

	unsigned int debugIndexBufferSize = sizeof(unsigned int) * (unsigned int)m_debugIndexes.size();

	if (debugIndexBufferSize > 0)
	{
		m_debugIndexBuffer = g_engine->m_renderer->CreateIndexBuffer(debugIndexBufferSize, "Debug Chunk Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_debugIndexes.data(), debugIndexBufferSize, m_debugIndexBuffer);
	}

	if (m_grassOverlayVertexBuffer)
	{
		delete m_grassOverlayVertexBuffer;
		m_grassOverlayVertexBuffer = nullptr;
	}

	if (m_grassOverlayIndexBuffer)
	{
		delete m_grassOverlayIndexBuffer;
		m_grassOverlayIndexBuffer = nullptr;
	}

	m_grassOverlayIndexCount = (unsigned int)m_grassOverlayIndexes.size();

	unsigned int overlayVertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_grassOverlayVertexes.size();
	unsigned int overlayVertexStride = sizeof(VertexPCUTBN);

	if (overlayVertexBufferSize > 0)
	{
		m_grassOverlayVertexBuffer = g_engine->m_renderer->CreateVertexBuffer(overlayVertexBufferSize, overlayVertexStride, "Grass Overlay Vertex Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_grassOverlayVertexes.data(), overlayVertexBufferSize, m_grassOverlayVertexBuffer);
	}

	unsigned int overlayIndexBufferSize = sizeof(unsigned int) * (unsigned int)m_grassOverlayIndexes.size();

	if (overlayIndexBufferSize > 0)
	{
		m_grassOverlayIndexBuffer = g_engine->m_renderer->CreateIndexBuffer(overlayIndexBufferSize, "Grass Overlay Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_grassOverlayIndexes.data(), overlayIndexBufferSize, m_grassOverlayIndexBuffer);
	}
}

//-------------------------------------------------------------------------
void Chunk::AppendChunkUInt(std::vector<uint8_t>& buffer, uint32_t value)
{
	for (int shift = 0; shift < 32; shift += 8) buffer.push_back((uint8_t)(value >> shift));
}

//-------------------------------------------------------------------------
bool Chunk::ReadChunkUInt(std::vector<uint8_t> const& buffer, int& offset, uint32_t& value)
{
	if (offset < 0 || (size_t)offset > buffer.size() || buffer.size() - (size_t)offset < 4) return false;
	value = 0;
	for (int shift = 0; shift < 32; shift += 8) value |= (uint32_t)buffer[offset++] << shift;
	return true;
}

//-------------------------------------------------------------------------
bool Chunk::SaveChunkToFile() const
{
	if (!m_blocks || CHUNK_FILE_VERSION != 6 || CHUNK_FILE_HEADER_SIZE != 8) return false;
	if (m_blockMetadata.size() > (size_t)BLOCKS_PER_CHUNK) return false;

	std::vector<uint8_t> buffer;

	// Header
	buffer.push_back('G');
	buffer.push_back('C');
	buffer.push_back('H');
	buffer.push_back('K');

	buffer.push_back(CHUNK_FILE_VERSION);
	buffer.push_back((uint8_t)CHUNK_BITS_X);
	buffer.push_back((uint8_t)CHUNK_BITS_Y);
	buffer.push_back((uint8_t)CHUNK_BITS_Z);

	// Version 6 RLE: little-endian 16-bit block ID, variant byte, count byte.
	int blockIndex = 0;

	while (blockIndex < BLOCKS_PER_CHUNK)
	{
		uint16_t blockType = static_cast<uint16_t>(m_blocks[blockIndex].m_blockID);
		uint8_t variant = m_blocks[blockIndex].m_variant;
		uint8_t runLength = 1;

		while (blockIndex + runLength < BLOCKS_PER_CHUNK && runLength < 255)
		{
			Block const& currentBlock = m_blocks[blockIndex];
			Block const& nextBlock = m_blocks[blockIndex + runLength];

			if (currentBlock.m_blockID != nextBlock.m_blockID)	break;
			if (currentBlock.m_variant != nextBlock.m_variant)	break;
			runLength++;
		}

		buffer.push_back(static_cast<uint8_t>(blockType & 0xFF));
		buffer.push_back(static_cast<uint8_t>(blockType >> 8));
		buffer.push_back(variant);
		buffer.push_back(runLength);

		blockIndex += runLength;
	}

	for (int columnIndex = 0; columnIndex < CHUNK_SIZE_X * CHUNK_SIZE_Y; columnIndex++)
	{
		BiomeType biome = columnIndex < (int)m_terrainColumnData.size() ? m_terrainColumnData[columnIndex].m_biomeType : BiomeType::PLAINS;
		if ((uint32_t)biome >= (uint32_t)BiomeType::NUM_BIOME_TYPES) return false;
		AppendChunkUInt(buffer, (uint32_t)biome);
	}

	uint32_t tintCount = (uint32_t)m_blockMetadata.size();
	AppendChunkUInt(buffer, tintCount);

	for (std::pair<int const, BlockMetadata> const& entry : m_blockMetadata)
	{
		if (entry.first < 0 || entry.first >= BLOCKS_PER_CHUNK)																	return false;
		if (entry.second.m_axis > BLOCK_AXIS_Y)																					return false;
		if (entry.second.m_localNorthRotation < BLOCK_ROTATION_0 || entry.second.m_localNorthRotation > BLOCK_ROTATION_270)	return false;
		if (entry.second.m_localSouthRotation < BLOCK_ROTATION_0 || entry.second.m_localSouthRotation > BLOCK_ROTATION_270)	return false;
		if (entry.second.m_localWestRotation < BLOCK_ROTATION_0 || entry.second.m_localWestRotation > BLOCK_ROTATION_270)		return false;
		if (entry.second.m_localEastRotation < BLOCK_ROTATION_0 || entry.second.m_localEastRotation > BLOCK_ROTATION_270)		return false;
		if (entry.second.m_localTopRotation < BLOCK_ROTATION_0 || entry.second.m_localTopRotation > BLOCK_ROTATION_270)		return false;
		if (entry.second.m_localBottomRotation < BLOCK_ROTATION_0 || entry.second.m_localBottomRotation > BLOCK_ROTATION_270)	return false;

		AppendChunkUInt(buffer, (uint32_t)entry.first);
		Rgba8 const& tint = entry.second.m_tint;
		buffer.push_back(tint.r);
		buffer.push_back(tint.g);
		buffer.push_back(tint.b);
		buffer.push_back(tint.a);
		buffer.push_back(entry.second.m_hasTintOverride ? 1 : 0);

		buffer.push_back((uint8_t)entry.second.m_localNorthRotation);
		buffer.push_back((uint8_t)entry.second.m_localSouthRotation);
		buffer.push_back((uint8_t)entry.second.m_localWestRotation);
		buffer.push_back((uint8_t)entry.second.m_localEastRotation);
		buffer.push_back((uint8_t)entry.second.m_localTopRotation);
		buffer.push_back((uint8_t)entry.second.m_localBottomRotation);
		buffer.push_back((uint8_t)entry.second.m_axis);

	}
	std::string filePath = GetChunkFilePath();
	int bytesWritten = FileUtils::FileWriteFromBuffer(buffer, filePath);
	return bytesWritten >= 0 && (size_t)bytesWritten == buffer.size();
}

//-------------------------------------------------------------------------
bool Chunk::LoadChunkFromFile()
{
	std::vector<uint8_t> buffer;

	// Open and verify 8-byte file size
	int bytesRead = FileUtils::FileReadToBuffer(buffer, GetChunkFilePath());

	if (bytesRead < CHUNK_FILE_HEADER_SIZE || (size_t)bytesRead != buffer.size()) return false;
	if (!IsChunkNamingConventionValid(buffer))	return false;

	int rleDataSize = bytesRead - CHUNK_FILE_HEADER_SIZE;
	uint8_t fileVersion = buffer[4];
	int blockIDBytes = fileVersion >= 6 ? 2 : 1;
	int bytesPerRun = blockIDBytes + (fileVersion == 1 ? 1 : 2);
	if (fileVersion < 3 && (rleDataSize % bytesPerRun) != 0) return false;

	int byteIndex = CHUNK_FILE_HEADER_SIZE;
	int blockIndex = 0;
	std::vector<Block> loadedBlocks(BLOCKS_PER_CHUNK);

	while (bytesRead - byteIndex >= bytesPerRun && blockIndex < BLOCKS_PER_CHUNK)
	{
		uint16_t blockType = buffer[byteIndex];
		if (blockIDBytes == 2)
		{
			blockType |= static_cast<uint16_t>(buffer[byteIndex + 1]) << 8;
		}
		uint8_t variant = fileVersion == 1 ? 0 : buffer[byteIndex + blockIDBytes];
		uint8_t runLength = buffer[byteIndex + bytesPerRun - 1];

		byteIndex += bytesPerRun;

		if (runLength == 0)								return false;
		if (blockIndex + runLength > BLOCKS_PER_CHUNK)	return false;

		BlockID blockID = BlockDefinition::ResolveBlockID(blockType);
		for (int runIndex = 0; runIndex < runLength; runIndex++)
		{
			loadedBlocks[blockIndex].m_blockID = blockID;
			loadedBlocks[blockIndex].m_variant = variant;
			blockIndex++;
		}
	}

	if (blockIndex != BLOCKS_PER_CHUNK) return false;

	std::vector<TerrainColumnData> columns(CHUNK_SIZE_X * CHUNK_SIZE_Y);
	std::map<int, BlockMetadata> metadata;

	if (fileVersion < 3)
	{
		for (int index = 0; index < (int)columns.size(); index++)
		{
			columns[index].m_biomeType = BiomeType::PLAINS;
			columns[index].m_biome = GetBiomeNameFromBiomeType(columns[index].m_biomeType);
		}
	}

	if (fileVersion >= 3)
	{
		for (int index = 0; index < (int)columns.size(); index++)
		{
			uint32_t biome = 0;
			if (!ReadChunkUInt(buffer, byteIndex, biome) || biome >= (uint32_t)BiomeType::NUM_BIOME_TYPES) return false;
			columns[index].m_biomeType = (BiomeType)biome;
			columns[index].m_biome = GetBiomeNameFromBiomeType(columns[index].m_biomeType);
		}
		uint32_t count = 0;
		if (!ReadChunkUInt(buffer, byteIndex, count) || count > BLOCKS_PER_CHUNK) return false;
		for (uint32_t index = 0; index < count; index++)
		{
			uint32_t block = 0;
			if (!ReadChunkUInt(buffer, byteIndex, block))		return false;
			if (block >= BLOCKS_PER_CHUNK)						return false;
			if (buffer.size() - (size_t)byteIndex < (size_t)(fileVersion >= 5 ? 12 : (fileVersion >= 4 ? 20 : 19))) return false;
			if (metadata.find((int)block) != metadata.end())	return false;

			BlockMetadata tintMetadata;
			tintMetadata.m_tint = Rgba8(buffer[byteIndex], buffer[byteIndex + 1], buffer[byteIndex + 2], buffer[byteIndex + 3]);
			byteIndex += 4;

			if (buffer[byteIndex] > 1) return false;

			tintMetadata.m_hasTintOverride = buffer[byteIndex++] != 0;

			// Versions 3 and 4 stored two climate floats per metadata entry.
			if (fileVersion < 5)
			{
				byteIndex += 8;
			}

			if (buffer[byteIndex] > BLOCK_ROTATION_270)			return false;
			tintMetadata.m_localNorthRotation = (BlockFaceRotation)buffer[byteIndex++];
			if (tintMetadata.m_localNorthRotation == INVALID_ROTATION) tintMetadata.m_localNorthRotation = BLOCK_ROTATION_0;

			if (buffer[byteIndex] > BLOCK_ROTATION_270)			return false;
			tintMetadata.m_localSouthRotation = (BlockFaceRotation)buffer[byteIndex++];
			if (tintMetadata.m_localSouthRotation == INVALID_ROTATION) tintMetadata.m_localSouthRotation = BLOCK_ROTATION_0;

			if (buffer[byteIndex] > BLOCK_ROTATION_270) return false;
			tintMetadata.m_localWestRotation = (BlockFaceRotation)buffer[byteIndex++];
			if (tintMetadata.m_localWestRotation == INVALID_ROTATION) tintMetadata.m_localWestRotation = BLOCK_ROTATION_0;

			if (buffer[byteIndex] > BLOCK_ROTATION_270) return false;
			tintMetadata.m_localEastRotation = (BlockFaceRotation)buffer[byteIndex++];
			if (tintMetadata.m_localEastRotation == INVALID_ROTATION) tintMetadata.m_localEastRotation = BLOCK_ROTATION_0;

			if (buffer[byteIndex] > BLOCK_ROTATION_270) return false;
			tintMetadata.m_localTopRotation = (BlockFaceRotation)buffer[byteIndex++];
			if (tintMetadata.m_localTopRotation == INVALID_ROTATION) tintMetadata.m_localTopRotation = BLOCK_ROTATION_0;

			if (buffer[byteIndex] > BLOCK_ROTATION_270) return false;
			tintMetadata.m_localBottomRotation = (BlockFaceRotation)buffer[byteIndex++];
			if (tintMetadata.m_localBottomRotation == INVALID_ROTATION) tintMetadata.m_localBottomRotation = BLOCK_ROTATION_0;

			if (fileVersion >= 4)
			{
				if (buffer[byteIndex] > BLOCK_AXIS_Y) return false;
				tintMetadata.m_axis = (BlockAxis)buffer[byteIndex++];
			}

			metadata[(int)block] = tintMetadata;
		}

	}

	if (byteIndex != bytesRead) return false;

	if (!m_blocks)
	{
		m_blocks = new Block[BLOCKS_PER_CHUNK];
	}

	for (int index = 0; index < BLOCKS_PER_CHUNK; index++)
	{
		m_blocks[index] = loadedBlocks[index];
	}
	m_terrainColumnData.swap(columns);
	m_blockMetadata.swap(metadata);
	m_needsSaving = false;
	m_isDirtyChunk = true;
	return true;
}

//-------------------------------------------------------------------------
std::string Chunk::GetChunkFilePath() const
{
	IntVec2 chunkCoords = IntVec2(m_chunkCoords.x, m_chunkCoords.y);
	std::string worldName;

	WorldGenerationType worldGenerationType = m_owner->m_owner->m_worldGenerationType;

	switch (worldGenerationType)
	{
		case WORLD_ALPHA:		worldName = "Alpha/";		break;
		case WORLD_DEFAULT:		worldName = "World/";		break;
		case WORLD_SUPERFLAT:	worldName = "SuperFlat/";	break;
		case WORLD_AETHER:		worldName = "Aether/";		break;
		default:				worldName = "Unknown/";
	}

	std::string finalFilePath = Stringf((DEFAULT_SAVE_FILEPATH + worldName + "Chunk(%i, %i).chunk").c_str(), m_chunkCoords.x, m_chunkCoords.y);
	return finalFilePath;
}

//-------------------------------------------------------------------------
bool Chunk::IsChunkNamingConventionValid(std::vector<uint8_t> const& buffer) const
{
	if (CHUNK_FILE_HEADER_SIZE != 8 || buffer.size() < CHUNK_FILE_HEADER_SIZE) return false;
	// Validate GuildHall file format
	if (buffer[0] != 'G' || buffer[1] != 'C' || buffer[2] != 'H' || buffer[3] != 'K')			return false;		// GCHK for first 4
	if (buffer[4] < 1 || buffer[4] > CHUNK_FILE_VERSION)						return false;		// Chunk version compatibility
	if (buffer[5] != CHUNK_BITS_X || buffer[6] != CHUNK_BITS_Y || buffer[7] != CHUNK_BITS_Z)	return false;		// Dimension checking
	return true;
}

//-------------------------------------------------------------------------
BlockMetadata* Chunk::GetBlockMetaData(int blockIndex)
{
	std::map<int, BlockMetadata>::iterator iterator = m_blockMetadata.find(blockIndex);
	if (iterator == m_blockMetadata.end())
	{
		return nullptr;
	}
	return &iterator->second;
}

//-------------------------------------------------------------------------
BlockMetadata& Chunk::GetOrCreateBlockMetadata(int blockIndex)
{
	return m_blockMetadata[blockIndex];
}

//-------------------------------------------------------------------------
void Chunk::GenerateBlocksForChunk_Legacy(IntVec2 chunkCoords)
{
	if (!m_blocks)
	{
		m_blocks = new Block[BLOCKS_PER_CHUNK];
	}

	// Generate Random Z Height based on the formula: Z(x,y) = 50 + (globalX / 3) + (globalY / 3) + rand(0,1)
	std::vector<int> terrainHeights(CHUNK_SIZE_X * CHUNK_SIZE_Y);
	std::vector<int> dirtLayers(CHUNK_SIZE_X * CHUNK_SIZE_Y);

	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			int globalX = CHUNK_SIZE_X * chunkCoords.x + x;
			int globalY = CHUNK_SIZE_Y * chunkCoords.y + y;

			int columnIndex = x + (y * CHUNK_SIZE_X);
			int randomHeightModifierZ = g_rng->RollRandomIntInRange(0, 1);

			terrainHeights[columnIndex] = 50 + (globalX / 3) + (globalY / 5) + randomHeightModifierZ;
			dirtLayers[columnIndex] = g_rng->RollRandomIntInRange(3, 4);
		}
	}

	int spriteSheetDimensionsX = m_owner->m_spriteSheet->GetSpritesPerRow();
	int spriteSheetDimensionsY = m_owner->m_spriteSheet->GetSpritesPerColumn();
	IntVec2 spriteSheetDimensions = IntVec2(spriteSheetDimensionsX, spriteSheetDimensionsY);

	for (int z = 0; z < CHUNK_SIZE_Z; z++)
	{
		for (int y = 0; y < CHUNK_SIZE_Y; y++)
		{
			for (int x = 0; x < CHUNK_SIZE_X; x++)
			{
				int columnIndex = x + (y * CHUNK_SIZE_X);
				int terrainHeightZ = terrainHeights[columnIndex];
				int randomDirtLayers = dirtLayers[columnIndex];

				if (z > terrainHeightZ)
				{
					continue;
				}

				int globalX = CHUNK_SIZE_X * chunkCoords.x + x;
				int globalY = CHUNK_SIZE_Y * chunkCoords.y + y;

				int blockIndex = GetIndexFromBlockCoords(IntVec3(x, y, z));
				Vec3 globalBlockMins = Vec3((float)globalX, (float)globalY, (float)z);
				Vec3 globalBlockMaxs = Vec3(globalBlockMins.x + 1.f, globalBlockMins.y + 1.f, globalBlockMins.z + 1.f);
				BlockDefinition* definition = nullptr;

				BlockID& blockData = m_blocks[blockIndex].m_blockID;

				if (z == terrainHeightZ)
				{
					blockData = GRASS_BLOCK;
					definition = BlockDefinition::GetByName("Grass");

				}
				else if (z < terrainHeightZ - randomDirtLayers)
				{
					float oreChance = g_rng->RollRandomFloatInRange(0.f, 1.f);

					if (oreChance <= DIAMOND_CHANCE)
					{
						blockData = DIAMOND_ORE;
						definition = BlockDefinition::GetByName("Diamond");

					}
					else if (oreChance <= GOLD_CHANCE)
					{
						blockData = GOLD_ORE;
						definition = BlockDefinition::GetByName("Gold");

					}
					else if (oreChance <= IRON_CHANCE)
					{
						blockData = IRON_ORE;
						definition = BlockDefinition::GetByName("Iron");
					}
					else if (oreChance <= COAL_CHANCE)
					{
						blockData = COAL_ORE;
						definition = BlockDefinition::GetByName("Coal");
					}
					else
					{
						blockData = STONE;
						definition = BlockDefinition::GetByName("Stone");
					}
				}
				else
				{
					blockData = DIRT;
					definition = BlockDefinition::GetByName("Dirt");
				}

				if (!definition)	continue;

				Vec2 topBlockTextureMins = Vec2((float)definition->m_topSpriteCoords.x / (float)spriteSheetDimensionsX, (float)definition->m_topSpriteCoords.y / (float)spriteSheetDimensionsY);
				Vec2 topBlockTextureMaxs = Vec2((float)(definition->m_topSpriteCoords.x + 1.f) / (float)spriteSheetDimensionsX, (float)(definition->m_topSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);
				Vec2 bottomBlockTextureMins = Vec2((float)definition->m_bottomSpriteCoords.x / (float)spriteSheetDimensionsX, (float)definition->m_bottomSpriteCoords.y / (float)spriteSheetDimensionsY);
				Vec2 bottomBlockTextureMaxs = Vec2((float)(definition->m_bottomSpriteCoords.x + 1.f) / (float)spriteSheetDimensionsX, (float)(definition->m_bottomSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);
				Vec2 sideBlockTextureMins = Vec2((float)definition->m_sideSpriteCoords.x / (float)spriteSheetDimensionsX, (float)definition->m_sideSpriteCoords.y / (float)spriteSheetDimensionsY);
				Vec2 sideBlockTextureMaxs = Vec2((float)(definition->m_sideSpriteCoords.x + 1.f) / (float)spriteSheetDimensionsX, (float)(definition->m_sideSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

				AddBlocksForChunk_Legacy(m_vertexes, m_indexes, AABB3(globalBlockMins, globalBlockMaxs), AABB2(topBlockTextureMins, topBlockTextureMaxs), AABB2(bottomBlockTextureMins, bottomBlockTextureMaxs), AABB2(sideBlockTextureMins, sideBlockTextureMaxs));
			}
		}
	}

	// Each chunk owns its own CPU-side vertex array and GPU-side vertex buffer, along with index buffers, drawn with a single draw call per chunk per frame
	unsigned int vertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_vertexes.size();
	unsigned int vertexStride = sizeof(VertexPCUTBN);
	m_vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBufferSize, vertexStride, "Block Vertex Buffer");
	g_engine->m_renderer->CopyCPUToGPU(m_vertexes.data(), vertexBufferSize, m_vertexBuffer);

	unsigned int indexBufferSize = sizeof(unsigned int) * (unsigned int)m_indexes.size();
	m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize, "Block Index Buffer");
	g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);

	m_indexCount = (unsigned int)m_indexes.size();

	// Each chunk also owns a debug CPU-side vertex array and GPU-side vertex buffer, along with index buffers, drawn with a single draw call per chunk per frame.
	AddOutlineAABB3VertsForChunk(m_debugVertexes, m_debugIndexes, m_chunkBounds);

	unsigned int debugVertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_debugVertexes.size();
	unsigned int debugVertexStride = sizeof(VertexPCUTBN);

	m_debugVertexBuffer = g_engine->m_renderer->CreateVertexBuffer(debugVertexBufferSize, debugVertexStride, "Debug Block Vertex Buffer");
	g_engine->m_renderer->CopyCPUToGPU(m_debugVertexes.data(), debugVertexBufferSize, m_debugVertexBuffer);

	unsigned int debugIndexBufferSize = sizeof(unsigned int) * (unsigned int)m_debugIndexes.size();

	m_debugIndexBuffer = g_engine->m_renderer->CreateIndexBuffer(debugIndexBufferSize, "Debug Block IndexBuffer");
	g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), debugIndexBufferSize, m_debugIndexBuffer);

	m_debugIndexCount = (unsigned int)m_debugIndexes.size();
}

//-------------------------------------------------------------------------
TerrainColumnData Chunk::GenerateTerrainColumnData(int globalX, int globalY, WorldGenerationSettings const& settings)
{
	TerrainColumnData columnData;
	unsigned int seed = m_owner->m_seed;

	float rawDensityNoise = 0.f;

	float globalX_float = (float)globalX;
	float globalY_float = (float)globalY;

	if (settings.m_isDensityNoiseEnabled)
	{
		rawDensityNoise = Compute2dPerlinNoise(globalX_float, globalY_float, settings.m_densityNoiseScale, settings.m_densityNoiseOctaves, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, seed);
	}

	float rawContinentNoise = Compute2dPerlinNoise(globalX_float, globalY_float, settings.m_continentNoiseScale, settings.m_continentNoiseOctaves, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, seed + 1);
	float rawErosionNoise = Compute2dPerlinNoise(globalX_float, globalY_float, settings.m_erosionNoiseScale, settings.m_erosionNoiseOctaves, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, seed + 2);
	float rawWeirdnessNoise = Compute2dPerlinNoise(globalX_float, globalY_float, settings.m_pvNoiseScale, settings.m_pvNoiseOctaves, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, seed + 3);
	float rawTemperatureNoise = Compute2dPerlinNoise(globalX_float, globalY_float, settings.m_temperatureNoiseScale, settings.m_temperatureNoiseOctaves, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, seed + 4);
	float rawHumidityNoise = Compute2dPerlinNoise(globalX_float, globalY_float, settings.m_humidityNoiseScale, settings.m_humidityNoiseOctaves, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, seed + 5);
	float rawPeaksAndValleysNoise = 1.f - AbsValue(3.f * AbsValue(rawWeirdnessNoise) - 2.f);

	ContinentalnessCategory continentialnessCategory = GetContinentalnessCategory(rawContinentNoise);
	ErosionCategory			erosionCategory = GetErosionCategory(rawErosionNoise);
	HumidityCategory		humidityCategory = GetHumidityCategory(rawHumidityNoise);
	TemperatureCategory		temperatureCategory = GetTemperatureCategory(rawTemperatureNoise);
	PeaksAndValleysCategory peaksAndValleysCategory = GetPeaksAndValleysCategory(rawPeaksAndValleysNoise);
	BiomeType				biomeType = GetBiomeTypeCategory(continentialnessCategory, erosionCategory, humidityCategory, temperatureCategory, peaksAndValleysCategory);

	// Terrain Categories
	columnData.m_continentalnessCategory = continentialnessCategory;
	columnData.m_erosionCategory = erosionCategory;
	columnData.m_humidityCategory = humidityCategory;
	columnData.m_temperatureCategory = temperatureCategory;
	columnData.m_peaksAndValleysCategory = peaksAndValleysCategory;

	columnData.m_density = rawDensityNoise;
	columnData.m_continentalness = rawContinentNoise;
	columnData.m_erosion = rawErosionNoise;
	columnData.m_weirdness = rawWeirdnessNoise;
	columnData.m_peaksAndValleys = rawPeaksAndValleysNoise;
	columnData.m_temperature = rawTemperatureNoise;
	columnData.m_humidity = rawHumidityNoise;
	columnData.m_terrainHeight = GetTerrainHeightFromContinentalness(rawDensityNoise, rawContinentNoise, rawErosionNoise, rawPeaksAndValleysNoise, settings);
	columnData.m_biomeType = biomeType;
	columnData.m_biome = GetBiomeNameFromBiomeType(biomeType);

	return columnData;
}

//-------------------------------------------------------------------------
void Chunk::GenerateTreesForChunk(WorldGenerationSettings const& settings)
{
	if (!settings.m_isTreeGenerationEnabled)	return;

	for (int chunkOffsetY = -1; chunkOffsetY <= 1; chunkOffsetY++)
	{
		for (int chunkOffsetX = -1; chunkOffsetX <= 1; chunkOffsetX++)
		{
			IntVec2 originChunkCoords = m_chunkCoords + IntVec2(chunkOffsetX, chunkOffsetY);
			GenerateTreesFromOriginChunk(originChunkCoords, settings);
		}
	}
}

//-------------------------------------------------------------------------
void Chunk::GenerateTreesFromOriginChunk(IntVec2 const& originChunkCoords, WorldGenerationSettings const& settings)
{
	unsigned int worldSeed = m_owner->m_seed;
	unsigned int treeRotationSeed = worldSeed + 6u;

	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			int globalX = originChunkCoords.x * CHUNK_SIZE_X + x;
			int globalY = originChunkCoords.y * CHUNK_SIZE_Y + y;

			TerrainColumnData columnData = GenerateTerrainColumnData(globalX, globalY, settings);
			TreeGenerationRules rules = GetTreeGenerationRules(columnData.m_biomeType);
			if (rules.m_primaryTree == TreeType::NONE) continue;

			float placementNoise = Compute2dPerlinNoise((float)globalX, (float)globalY, TREE_VARIATION_NOISE_SCALE, 1u, DEFAULT_OCTAVE_PERSISTANCE, DEFAULT_NOISE_OCTAVE_SCALE, true, worldSeed);
			float spawnValue = GetClampedZeroToOne((placementNoise + 1.f) * 0.5f);
			if (spawnValue >= rules.m_spawnChance) continue;

			if (!CanSpawnTreeAtGlobalCoords(globalX, globalY, settings)) continue;

			float speciesRoll = Get2dNoiseZeroToOne(globalX, globalY, worldSeed + 1003u);
			TreeType selectedTree = rules.m_primaryTree;

			switch (columnData.m_biomeType)
			{
				case BiomeType::PLAINS:
				case BiomeType::SUNFLOWER_PLAINS:
				{
					selectedTree = speciesRoll < 0.80f ? TreeType::OAK_NORMAL : TreeType::OAK_BALLOON;
					break;
				}

				case BiomeType::FOREST:
				case BiomeType::FLOWER_FOREST:
				{
					if (speciesRoll < 0.60f)		selectedTree = TreeType::OAK_NORMAL;
					else if (speciesRoll < 0.75f)	selectedTree = TreeType::OAK_BALLOON;
					else							selectedTree = TreeType::BIRCH_NORMAL;
					break;
				}

				case BiomeType::DARK_FOREST:
				{
					selectedTree = speciesRoll < 0.45f ? TreeType::DARK_OAK_NORMAL : TreeType::DARK_OAK_NORMAL;
					break;
				}

				case BiomeType::TAIGA:
				case BiomeType::SNOWY_TAIGA:
				case BiomeType::GROVE:
				{
					if (speciesRoll < 0.10f)			selectedTree = TreeType::SPRUCE_LARGE;
					else if (speciesRoll < 0.55f)	selectedTree = TreeType::SPRUCE_NORMAL;
					else if (speciesRoll < 0.80f)	selectedTree = TreeType::SPRUCE_MATCHSTICK;
					else							selectedTree = TreeType::SPRUCE_LOLLIPOP;
					break;
				}

				case BiomeType::OLD_GROWTH_PINE_TAIGA:
				case BiomeType::OLD_GROWTH_SPRUCE_TAIGA:
				{
					if (speciesRoll < 0.40f)		selectedTree = TreeType::SPRUCE_LARGE;
					else if (speciesRoll < 0.70f)	selectedTree = TreeType::SPRUCE_NORMAL;
					else if (speciesRoll < 0.85f)	selectedTree = TreeType::SPRUCE_MATCHSTICK;
					else							selectedTree = TreeType::SPRUCE_LOLLIPOP;
					break;
				}

				case BiomeType::JUNGLE:
				{
					if (speciesRoll < 0.20f)		selectedTree = TreeType::JUNGLE_LARGE;
					else if (speciesRoll < 0.80f)	selectedTree = TreeType::JUNGLE_NORMAL;
					else							selectedTree = TreeType::JUNGLE_BUSH;
					break;
				}

				case BiomeType::SPARSE_JUNGLE:
				case BiomeType::BAMBOO_JUNGLE:
				{
					selectedTree = speciesRoll < 0.75f ? TreeType::JUNGLE_NORMAL : TreeType::JUNGLE_BUSH;
					break;
				}

				case BiomeType::WINDSWEPT_FOREST:
				{
					selectedTree = speciesRoll < 0.80f ? TreeType::OAK_NORMAL : TreeType::OAK_BALLOON;
					break;
				}

				case BiomeType::MEADOW:
				{
					if (speciesRoll < 0.40f)		selectedTree = TreeType::OAK_NORMAL;
					else if (speciesRoll < 0.55f)	selectedTree = TreeType::OAK_BALLOON;
					else							selectedTree = TreeType::BIRCH_NORMAL;
					break;
				}

				default:
				{
					if (rules.m_secondaryTree != TreeType::NONE && speciesRoll < rules.m_secondaryTreeSpawnChance)
					{
						selectedTree = rules.m_secondaryTree;
					}
					break;
				}
			}

			int terrainHeight = columnData.m_terrainHeight;
			int treeOriginZ = terrainHeight + 1;
			if (terrainHeight < 0 || treeOriginZ >= CHUNK_SIZE_Z)				continue;
			if (settings.m_isSeaEnabled && treeOriginZ < settings.m_seaLevel)	continue;

			BiomeSurfaceRules surfaceRules = GetBiomeSurfaceRules(columnData.m_biomeType, terrainHeight, settings);
			if (!settings.m_isBlockReplacementEnabled) surfaceRules = BiomeSurfaceRules();
			if (surfaceRules.m_surfaceBlock != GRASS_BLOCK && surfaceRules.m_surfaceBlock != DIRT && surfaceRules.m_surfaceBlock != SNOW_BLOCK && surfaceRules.m_surfaceBlock != SAND) continue;

			TreeStamp treeStamp = CreateTreeStamp(selectedTree);
			if (treeStamp.m_blocks.empty()) continue;

			// Rotate asymmetric tree stamps
			if (selectedTree == TreeType::ACACIA_NORMAL || selectedTree == TreeType::JUNGLE_LARGE || selectedTree == TreeType::DARK_OAK_NORMAL)
			{
				// Reconstruct the same orientation in every chunk touching this tree.
				float rotationValue = Get2dNoiseZeroToOne(globalX, globalY, treeRotationSeed);
				int quarterTurns = (int)(rotationValue * 4.f);
				if (quarterTurns > 3)
				{
					quarterTurns = 3;
				}
				bool has2x2Trunk = selectedTree == TreeType::JUNGLE_LARGE || selectedTree == TreeType::DARK_OAK_NORMAL;

				RotateTreeStamp(treeStamp, quarterTurns, has2x2Trunk);
			}

			bool outOfHeight = false;
			for (TreeStampBlock const& stampBlock : treeStamp.m_blocks)
			{
				int blockZ = treeOriginZ + stampBlock.m_localCoords.z;
				if (blockZ < 0 || blockZ >= CHUNK_SIZE_Z)
				{
					outOfHeight = true;
					break;
				}
			}
			if (outOfHeight)		continue;

			// ApplyTreeStamp writes only blocks in THIS chunk, including leaves from trunks whose origin lies in an adjacent chunk.
			ApplyTreeStamp(treeStamp, IntVec3(globalX, globalY, treeOriginZ));
		}
	}
}

//-------------------------------------------------------------------------
void Chunk::ApplyTreeStamp(TreeStamp const& treeStamp, IntVec3 const& treeOrigin)
{
	for (TreeStampBlock const& stampBlock : treeStamp.m_blocks)
	{
		IntVec3 globalCoords = treeOrigin + stampBlock.m_localCoords;
		if (globalCoords.z < 0 || globalCoords.z >= CHUNK_SIZE_Z)	continue;

		IntVec2 targetChunkCoords = Chunk::GetChunkCoords(globalCoords);

		if (targetChunkCoords != m_chunkCoords)	continue;

		IntVec3 localCoords = GlobalCoordsToLocalCoords(globalCoords);
		int blockIndex = LocalCoordsToIndex(localCoords);

		Block& block = m_blocks[blockIndex];
		if (block.m_blockID != AIR)		continue;

		block.m_blockID = stampBlock.m_blockID;
		block.m_variant = stampBlock.m_variant;
	}
}

//-------------------------------------------------------------------------
TreeGenerationRules Chunk::GetTreeGenerationRules(BiomeType biomeType) const
{
	TreeGenerationRules rules;

	switch (biomeType)
	{
		case BiomeType::PLAINS:
		case BiomeType::SUNFLOWER_PLAINS:
		{
			rules.m_primaryTree = TreeType::OAK_NORMAL;
			rules.m_spawnChance = 0.25f;
			break;
		}

		case BiomeType::FOREST:
		case BiomeType::FLOWER_FOREST:
		{
			rules.m_primaryTree = TreeType::OAK_NORMAL;
			rules.m_secondaryTree = TreeType::BIRCH_NORMAL;
			rules.m_spawnChance = 0.75f;
			rules.m_secondaryTreeSpawnChance = 0.25f;
			break;
		}

		case BiomeType::BIRCH_FOREST:
		case BiomeType::OLD_GROWTH_BIRCH_FOREST:
		{
			rules.m_primaryTree = TreeType::BIRCH_NORMAL;
			rules.m_spawnChance = 0.78f;
			break;
		}

		case BiomeType::DARK_FOREST:
		{
			rules.m_primaryTree = TreeType::DARK_OAK_NORMAL;
			rules.m_secondaryTree = TreeType::DARK_OAK_NORMAL;
			rules.m_spawnChance = 0.82f;
			rules.m_secondaryTreeSpawnChance = 0.15f;
			break;
		}

		case BiomeType::CHERRY_GROVE:
		{
			rules.m_primaryTree = TreeType::NONE;
			rules.m_spawnChance = 0.65f;
			break;
		}

		case BiomeType::PALE_GARDEN:
		{
			rules.m_primaryTree = TreeType::NONE;
			rules.m_spawnChance = 0.80f;
			break;
		}

		case BiomeType::TAIGA:
		case BiomeType::SNOWY_TAIGA:
		case BiomeType::OLD_GROWTH_PINE_TAIGA:
		case BiomeType::OLD_GROWTH_SPRUCE_TAIGA:
		case BiomeType::GROVE:
		{
			rules.m_primaryTree = TreeType::SPRUCE_NORMAL;
			rules.m_spawnChance = 0.75f;
			break;
		}

		case BiomeType::JUNGLE:
		{
			rules.m_primaryTree = TreeType::JUNGLE_NORMAL;
			rules.m_spawnChance = 0.85f;
			break;
		}

		case BiomeType::SPARSE_JUNGLE:
		{
			rules.m_primaryTree = TreeType::JUNGLE_NORMAL;
			rules.m_spawnChance = 0.40f;
			break;
		}

		case BiomeType::BAMBOO_JUNGLE:
		{
			rules.m_primaryTree = TreeType::JUNGLE_NORMAL;
			rules.m_spawnChance = 0.57f;
			break;
		}

		case BiomeType::SWAMP:
		{
			rules.m_primaryTree = TreeType::OAK_SWAMP;
			rules.m_spawnChance = 0.65f;
			break;
		}

		case BiomeType::MANGROVE_SWAMP:
		{
			rules.m_primaryTree = TreeType::NONE;
			rules.m_spawnChance = 0.80f;
			break;
		}

		case BiomeType::SAVANNA:
		case BiomeType::SAVANNA_PLATEAU:
		case BiomeType::WINDSWEPT_SAVANNA:
		{
			rules.m_primaryTree = TreeType::ACACIA_NORMAL;
			rules.m_spawnChance = 0.43f;
			break;
		}

		case BiomeType::WOODED_BADLANDS:
		{
			rules.m_primaryTree = TreeType::OAK_NORMAL;
			rules.m_spawnChance = 0.40f;
			break;
		}

		case BiomeType::WINDSWEPT_FOREST:
		{
			rules.m_primaryTree = TreeType::SPRUCE_NORMAL;
			rules.m_secondaryTree = TreeType::OAK_NORMAL;
			rules.m_spawnChance = 0.57f;
			rules.m_secondaryTreeSpawnChance = 0.35f;
			break;
		}

		case BiomeType::MEADOW:
		{
			rules.m_primaryTree = TreeType::OAK_NORMAL;
			rules.m_secondaryTree = TreeType::BIRCH_NORMAL;
			rules.m_spawnChance = 0.25f;
			rules.m_secondaryTreeSpawnChance = 0.5f;
			break;
		}

		default:
		{
			break;
		}
	}

	return rules;
}

//-------------------------------------------------------------------------
bool Chunk::CanSpawnTreeAtGlobalCoords(int globalX, int globalY, WorldGenerationSettings const& settings)
{
	if (!settings.m_isTreeGenerationEnabled)	return false;

	unsigned int worldSeed = m_owner->m_seed;
	float candidatePriority = Get2dNoiseZeroToOne(globalX, globalY, worldSeed);

	// Maintain a minimum distance between neighboring trunks.
	int minSpacing = 4;
	int minSpacingSquared = minSpacing * minSpacing;

	for (int offsetY = -minSpacing + 1; offsetY < minSpacing; offsetY++)
	{
		for (int offsetX = -minSpacing + 1; offsetX < minSpacing; offsetX++)
		{
			if (offsetX == 0 && offsetY == 0) continue;

			int distanceSquared = offsetX * offsetX + offsetY * offsetY;
			if (distanceSquared >= minSpacingSquared) continue;

			int neighborX = globalX + offsetX;
			int neighborY = globalY + offsetY;

			float neighborPriority = Get2dNoiseZeroToOne(neighborX, neighborY, worldSeed);

			if (neighborPriority < candidatePriority)	return false;

			if (neighborPriority == candidatePriority)
			{
				if (neighborY < globalY || (neighborY == globalY && neighborX < globalX))	return false;
			}
		}
	}

	return true;
}

//-------------------------------------------------------------------------
void Chunk::GenerateCactiForChunk(WorldGenerationSettings const& settings)
{
	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			int columnIndex = y * CHUNK_SIZE_X + x;

			TerrainColumnData const& columnData = m_terrainColumnData[columnIndex];

			BiomeType biomeType = columnData.m_biomeType;

			if (biomeType != BiomeType::DESERT && biomeType != BiomeType::BADLANDS && biomeType != BiomeType::ERODED_BADLANDS && biomeType != BiomeType::WOODED_BADLANDS)
			{
				continue;
			}

			int terrainHeight = columnData.m_terrainHeight;
			int cactusBaseZ = terrainHeight + 1;

			if (terrainHeight < 0 || cactusBaseZ >= CHUNK_SIZE_Z)				continue;
			if (settings.m_isSeaEnabled && cactusBaseZ < settings.m_seaLevel)	continue;

			int surfaceIndex = LocalCoordsToIndex(x, y, terrainHeight);
			if (m_blocks[surfaceIndex].m_blockID != SAND)						continue;


			float spawnChance = g_rng->RollRandomFloatZeroToOne();
			if (spawnChance >= CACTUS_SPAWN_CHANCE)								continue;

			int cactusHeight = GetRandomCactusHeight();
			if (cactusBaseZ + cactusHeight > CHUNK_SIZE_Z)						continue;

			CactusStamp stamp = CreateCactusStamp(cactusHeight);
			PlaceCactusStamp(stamp, IntVec3(x, y, cactusBaseZ));
		}
	}
}

//-------------------------------------------------------------------------
void Chunk::PlaceCactusStamp(CactusStamp const& stamp, IntVec3 const& localBaseCoords)
{
	for (CactusStampBlock const& stampBlock : stamp.m_blocks)
	{
		IntVec3 blockCoords = localBaseCoords + stampBlock.m_localCoords;

		if (blockCoords.x < 0 || blockCoords.x >= CHUNK_SIZE_X)		return;
		if (blockCoords.y < 0 || blockCoords.y >= CHUNK_SIZE_Y)		return;
		if (blockCoords.z < 0 || blockCoords.z >= CHUNK_SIZE_Z)		return;

		int blockIndex = LocalCoordsToIndex(blockCoords);
		if (m_blocks[blockIndex].m_blockID != AIR)					return;
	}

	for (CactusStampBlock const& stampBlock : stamp.m_blocks)
	{
		IntVec3 blockCoords = localBaseCoords + stampBlock.m_localCoords;
		int blockIndex = LocalCoordsToIndex(blockCoords);

		Block& block = m_blocks[blockIndex];
		block.m_blockID = stampBlock.m_blockID;
		block.m_variant = 0;
	}
}

//-------------------------------------------------------------------------
int Chunk::GetRandomCactusHeight() const
{
	float randomValue = g_rng->RollRandomFloatZeroToOne();

	if (randomValue < CACTUS_ONE_BLOCK_CHANCE)								return 1;
	if (randomValue < CACTUS_ONE_BLOCK_CHANCE + CACTUS_TWO_BLOCK_CHANCE)	return 2;
	return 3;
}

//-------------------------------------------------------------------------
int Chunk::GetIndexFromBlockCoords(IntVec3 const& coords) const
{
	return (coords.z * CHUNK_SIZE_X * CHUNK_SIZE_Y) + (coords.y * CHUNK_SIZE_X) + coords.x;
}

//-------------------------------------------------------------------------
void Chunk::AddBlocksForChunk_Legacy(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox, Rgba8 const& tint)
{
	UNUSED(tint);

	Vec3 A = Vec3(block.m_mins.x, block.m_mins.y, block.m_mins.z);	// Bottom Left Near		A		f O ----- O h
	Vec3 B = Vec3(block.m_mins.x, block.m_mins.y, block.m_maxs.z);	// Bottom Left Far		B		 /|		 /|
	Vec3 C = Vec3(block.m_mins.x, block.m_maxs.y, block.m_mins.z);	// Bottom Right Near	C	  e O +---- O | g
	Vec3 D = Vec3(block.m_mins.x, block.m_maxs.y, block.m_maxs.z);	// Bottom Right Far		D		| |		| |
	Vec3 E = Vec3(block.m_maxs.x, block.m_mins.y, block.m_mins.z);	// Top Left Near		E	  b | O ----+ O d
	Vec3 F = Vec3(block.m_maxs.x, block.m_mins.y, block.m_maxs.z);	// Top Left Far			F		|/		|/  
	Vec3 G = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_mins.z);	// Top Right Near		G	  a O ----- O c
	Vec3 H = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_maxs.z);	// Top Right Far						

	Vec2 sideTexturesBottomLeft = Vec2(sideTextureUVBox.m_mins.x, sideTextureUVBox.m_mins.y);
	Vec2 sideTexturesBottomRight = Vec2(sideTextureUVBox.m_maxs.x, sideTextureUVBox.m_mins.y);
	Vec2 sideTexturesTopLeft = Vec2(sideTextureUVBox.m_mins.x, sideTextureUVBox.m_maxs.y);
	Vec2 sideTexturesTopRight = Vec2(sideTextureUVBox.m_maxs.x, sideTextureUVBox.m_maxs.y);

	Vec2 topTexturesBottomLeft = Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_mins.y);
	Vec2 topTexturesBottomRight = Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_mins.y);
	Vec2 topTexturesTopLeft = Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_maxs.y);
	Vec2 topTexturesTopRight = Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_maxs.y);

	Vec2 bottomTexturesBottomLeft = Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTexturesBottomRight = Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTexturesTopLeft = Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_maxs.y);
	Vec2 bottomTexturesTopRight = Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_maxs.y);

	Rgba8 const tbColor = Rgba8::WHITE;					// Top and bottom block faces should have their vertex colors tinted white(255, 255, 255).
	Rgba8 const weColor = Rgba8(230, 230, 230, 255);	// East and west faces are tinted light grey(230, 230, 230).
	Rgba8 const nsColor = Rgba8(200, 200, 200, 255);	// North and south faces are a slightly darker grey(200, 200, 200).

	// -X (West)
	AddVertsForQuad3D(verts, indexes, C, A, B, D, weColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// +X (East)
	AddVertsForQuad3D(verts, indexes, E, G, H, F, weColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// -Y (South)
	AddVertsForQuad3D(verts, indexes, A, E, F, B, nsColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// +Y (North) 
	AddVertsForQuad3D(verts, indexes, G, C, D, H, nsColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// -Z (Bottom)
	AddVertsForQuad3D(verts, indexes, A, C, G, E, tbColor, bottomTexturesBottomLeft, bottomTexturesBottomRight, bottomTexturesTopRight, bottomTexturesTopLeft);

	// +Z (Top)
	AddVertsForQuad3D(verts, indexes, B, F, H, D, tbColor, topTexturesBottomLeft, topTexturesBottomRight, topTexturesTopRight, topTexturesTopLeft);
}

//-------------------------------------------------------------------------
void Chunk::AddBlocksForChunk_Default(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide)
{
	//             D O-----------O H
	//              /|          /|
	//             / |         / |
	//          B O-----------O F |
	//            |  |        |  |
	//            |  O C------|--O G
	//            | /         | /
	//            |/          |/
	//          A O-----------O E

	Vec3 A = Vec3(block.m_mins.x, block.m_mins.y, block.m_mins.z);
	Vec3 B = Vec3(block.m_mins.x, block.m_mins.y, block.m_maxs.z);
	Vec3 C = Vec3(block.m_mins.x, block.m_maxs.y, block.m_mins.z);
	Vec3 D = Vec3(block.m_mins.x, block.m_maxs.y, block.m_maxs.z);
	Vec3 E = Vec3(block.m_maxs.x, block.m_mins.y, block.m_mins.z);
	Vec3 F = Vec3(block.m_maxs.x, block.m_mins.y, block.m_maxs.z);
	Vec3 G = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_mins.z);
	Vec3 H = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_maxs.z);

	Vec2 sideTexturesBottomLeft = Vec2(sideTextureUVBox.m_mins.x, sideTextureUVBox.m_mins.y);
	Vec2 sideTexturesBottomRight = Vec2(sideTextureUVBox.m_maxs.x, sideTextureUVBox.m_mins.y);
	Vec2 sideTexturesTopLeft = Vec2(sideTextureUVBox.m_mins.x, sideTextureUVBox.m_maxs.y);
	Vec2 sideTexturesTopRight = Vec2(sideTextureUVBox.m_maxs.x, sideTextureUVBox.m_maxs.y);

	Vec2 topTexturesBottomLeft = Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_mins.y);
	Vec2 topTexturesBottomRight = Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_mins.y);
	Vec2 topTexturesTopLeft = Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_maxs.y);
	Vec2 topTexturesTopRight = Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_maxs.y);

	Vec2 bottomTexturesBottomLeft = Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTexturesBottomRight = Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTexturesTopLeft = Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_maxs.y);
	Vec2 bottomTexturesTopRight = Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_maxs.y);

	Rgba8 const tbColor = Rgba8::WHITE;
	Rgba8 const weColor = Rgba8(230, 230, 230, 255);
	Rgba8 const nsColor = Rgba8(200, 200, 200, 255);

	// -X (West)
	if (canAddWestSide)		AddVertsForQuad3D(verts, indexes, C, A, B, D, weColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// +X (East)
	if (canAddEastSide)		AddVertsForQuad3D(verts, indexes, E, G, H, F, weColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// -Y (South)
	if (canAddSouthSide)	AddVertsForQuad3D(verts, indexes, A, E, F, B, nsColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// +Y (North)
	if (canAddNorthSide)	AddVertsForQuad3D(verts, indexes, G, C, D, H, nsColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// -Z (Bottom)
	if (canAddBottomSide)	AddVertsForQuad3D(verts, indexes, A, C, G, E, tbColor, bottomTexturesBottomLeft, bottomTexturesBottomRight, bottomTexturesTopRight, bottomTexturesTopLeft);

	// +Z (Top)
	if (canAddTopSide)		AddVertsForQuad3D(verts, indexes, B, F, H, D, tbColor, topTexturesBottomLeft, topTexturesBottomRight, topTexturesTopRight, topTexturesTopLeft);
}

//-------------------------------------------------------------------------
void Chunk::AddBlocksForChunk_PerFace(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& baseTint, Rgba8 const& topTint)
{
	BlockRenderingUtils::AddBlockFaces(verts, indexes, block, topTextureUVBox, bottomTextureUVBox, northTextureUVBox, southTextureUVBox, westTextureUVBox, eastTextureUVBox, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide, baseTint, topTint);
}

//-------------------------------------------------------------------------
void Chunk::AddGrassSideOverlayVerts(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, Rgba8 const& tint)
{
	BlockRenderingUtils::AddGrassSideOverlayVerts(verts, indexes, block, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, tint, IntVec2(m_owner->m_spriteSheet->GetSpritesPerRow(), m_owner->m_spriteSheet->GetSpritesPerColumn()));
}

//-------------------------------------------------------------------------
void Chunk::AddOutlineAABB3VertsForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& chunkBox)
{
	//             D O-----------O H
	//              /|          /|
	//             / |         / |
	//          B O-----------O F |
	//            |  |        |  |
	//            |  O C------|--O G
	//            | /         | /
	//            |/          |/
	//          A O-----------O E

	float lineThickness = 0.02f;
	Vec3 minsA = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_mins.z - lineThickness);
	Vec3 minsB = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_maxs.z - lineThickness);
	Vec3 minsC = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_mins.z - lineThickness);
	Vec3 minsD = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_maxs.z - lineThickness);
	Vec3 minsE = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_mins.z - lineThickness);
	Vec3 minsF = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_maxs.z - lineThickness);
	Vec3 minsG = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_mins.z - lineThickness);
	Vec3 minsH = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_maxs.z - lineThickness);

	Vec3 maxsA = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsB = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_maxs.z + lineThickness);
	Vec3 maxsC = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsD = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_maxs.z + lineThickness);
	Vec3 maxsE = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsF = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_maxs.z + lineThickness);
	Vec3 maxsG = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsH = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_maxs.z + lineThickness);

	AddVertsForAABB3D(verts, indexes, AABB3(minsA, maxsC));
	AddVertsForAABB3D(verts, indexes, AABB3(minsA, maxsE));
	AddVertsForAABB3D(verts, indexes, AABB3(minsA, maxsB));
	AddVertsForAABB3D(verts, indexes, AABB3(minsB, maxsD));
	AddVertsForAABB3D(verts, indexes, AABB3(minsB, maxsF));
	AddVertsForAABB3D(verts, indexes, AABB3(minsC, maxsD));
	AddVertsForAABB3D(verts, indexes, AABB3(minsC, maxsG));
	AddVertsForAABB3D(verts, indexes, AABB3(minsD, maxsH));
	AddVertsForAABB3D(verts, indexes, AABB3(minsE, maxsF));
	AddVertsForAABB3D(verts, indexes, AABB3(minsE, maxsG));
	AddVertsForAABB3D(verts, indexes, AABB3(minsF, maxsH));
	AddVertsForAABB3D(verts, indexes, AABB3(minsG, maxsH));
}

//-------------------------------------------------------------------------
Rgba8 Chunk::GetFaceLightingColor(Block const* neighbor, unsigned char faceShade, bool isAboveWorld)
{
	unsigned char outdoorLight = neighbor ? neighbor->GetOutdoorLight() : (isAboveWorld ? MAX_LIGHT_VALUE : 0);
	unsigned char indoorLight = neighbor ? neighbor->GetIndoorLight() : 0;

	return Rgba8((unsigned char)outdoorLight * 17, (unsigned char)indoorLight * 17, faceShade, 255);
}

//-------------------------------------------------------------------------
int Chunk::LocalCoordsToIndex(const IntVec3& localCoords)
{
	return localCoords.x | (localCoords.y << CHUNK_BITS_X) | (localCoords.z << (CHUNK_BITS_X + CHUNK_BITS_Y));
}

//-------------------------------------------------------------------------
int Chunk::LocalCoordsToIndex(int x, int y, int z)
{
	return x | (y << CHUNK_BITS_X) | (z << (CHUNK_BITS_X + CHUNK_BITS_Y));
}

//-------------------------------------------------------------------------
int Chunk::IndexToLocalX(int index)
{
	return index & CHUNK_MASK_X;
}

//-------------------------------------------------------------------------
int Chunk::IndexToLocalY(int index)
{
	return (index & CHUNK_MASK_Y) >> CHUNK_BITS_X;
}

//-------------------------------------------------------------------------
int Chunk::IndexToLocalZ(int index)
{
	return (index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);
}

//-------------------------------------------------------------------------
IntVec3 Chunk::IndexToLocalCoords(int index)
{
	int x = index & CHUNK_MASK_X;
	int y = (index & CHUNK_MASK_Y) >> CHUNK_BITS_X;
	int z = (index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);
	return IntVec3(x, y, z);
}

//-------------------------------------------------------------------------
int Chunk::GlobalCoordsToIndex(const IntVec3& globalCoords)
{
	int localX = globalCoords.x & CHUNK_MAX_X;
	int localY = globalCoords.y & CHUNK_MAX_Y;
	int localZ = globalCoords.z & CHUNK_MAX_Z;
	return (localZ << (CHUNK_BITS_X + CHUNK_BITS_Y)) | (localY << CHUNK_BITS_X) | localX;
}

//-------------------------------------------------------------------------
int Chunk::GlobalCoordsToIndex(int x, int y, int z)
{
	int localX = x & CHUNK_MAX_X;
	int localY = y & CHUNK_MAX_Y;
	int localZ = z & CHUNK_MAX_Z;
	return (localZ << (CHUNK_BITS_X + CHUNK_BITS_Y)) | (localY << CHUNK_BITS_X) | localX;
}

//-------------------------------------------------------------------------
IntVec2 Chunk::GetChunkCoords(const IntVec3& globalCoords)
{
	int chunkCoordsX = (int)floorf((float)globalCoords.x / (float)CHUNK_SIZE_X);
	int chunkCoordsY = (int)floorf((float)globalCoords.y / (float)CHUNK_SIZE_Y);

	return IntVec2(chunkCoordsX, chunkCoordsY);
}

//-------------------------------------------------------------------------
IntVec2 Chunk::GetChunkCenter(const IntVec2& chunkCoords)
{
	int centerX = chunkCoords.x * CHUNK_SIZE_X + CHUNK_SIZE_X / 2;
	int centerY = chunkCoords.y * CHUNK_SIZE_Y + CHUNK_SIZE_Y / 2;
	return IntVec2(centerX, centerY);
}

//-------------------------------------------------------------------------
IntVec3 Chunk::GlobalCoordsToLocalCoords(const IntVec3& globalCoords) const
{
	int localX = globalCoords.x & CHUNK_MAX_X;
	int localY = globalCoords.y & CHUNK_MAX_Y;
	int localZ = globalCoords.z & CHUNK_MAX_Z;
	return IntVec3(localX, localY, localZ);
}

//-------------------------------------------------------------------------
IntVec3 Chunk::GetGlobalCoords(const IntVec2& chunkCoords, int blockIndex)
{
	int localX = blockIndex & CHUNK_MAX_X;
	int localY = (blockIndex & CHUNK_MASK_Y) >> CHUNK_BITS_X;
	int localZ = (blockIndex & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);

	int globalX = chunkCoords.x * CHUNK_SIZE_X + localX;
	int globalY = chunkCoords.y * CHUNK_SIZE_Y + localY;
	int globalZ = localZ;

	return IntVec3(globalX, globalY, globalZ);
}

//-------------------------------------------------------------------------
IntVec3 Chunk::GetGlobalCoords(const IntVec2& chunkCoords, const IntVec3& localCoords)
{
	int globalX = (chunkCoords.x << CHUNK_BITS_X) + localCoords.x;
	int globalY = (chunkCoords.y << CHUNK_BITS_Y) + localCoords.y;
	int globalZ = localCoords.z;

	return IntVec3(globalX, globalY, globalZ);
}

//-------------------------------------------------------------------------
IntVec3 Chunk::GetGlobalCoords(const Vec3& position)
{
	int globalX = static_cast<int>(floor(position.x));
	int globalY = static_cast<int>(floor(position.y));
	int globalZ = static_cast<int>(floor(position.z));

	return IntVec3(globalX, globalY, globalZ);
}

//-------------------------------------------------------------------------
IntVec2 Chunk::GetGlobalCoordsXY(const Vec2& position)
{
	int globalX = static_cast<int>(floor(position.x));
	int globalY = static_cast<int>(floor(position.y));
	return IntVec2(globalX, globalY);
}

//-------------------------------------------------------------------------
BlockMetadata const* Chunk::GetBlockMetadata(int blockIndex) const
{
	auto iterator = m_blockMetadata.find(blockIndex);	// std::map<int, BlockMetadata>::const_iterator
	if (iterator == m_blockMetadata.end())
	{
		return nullptr;
	}

	return &iterator->second;
}

//-------------------------------------------------------------------------
TerrainColumnData const* Chunk::GetTerrainColumnData(IntVec3 const& globalCoords) const
{
	IntVec3 localCoords = GlobalCoordsToLocalCoords(globalCoords);

	int indexXY = localCoords.y * CHUNK_SIZE_X + localCoords.x;

	if (indexXY < 0 || indexXY >= (int)m_terrainColumnData.size())
	{
		return nullptr;
	}

	return &m_terrainColumnData[indexXY];
}

//-------------------------------------------------------------------------
IntVec2 Chunk::GetBiomeColormapCoords(float temperature, float downfall) const
{
	return BlockRenderingUtils::GetBiomeColormapCoords(temperature, downfall);
}

//-------------------------------------------------------------------------
IntVec2 Chunk::GetFoliageColormapCoords(BiomeType biomeType) const
{
	return BlockRenderingUtils::GetFoliageColormapCoords(biomeType);
}

//-------------------------------------------------------------------------
int Chunk::GetTerrainHeightFromContinentalness(float rawDensityNoise, float rawContinentNoise, float rawErosionNoise, float rawPeaksAndValleysNoise, WorldGenerationSettings const& settings) const
{
	// 1. Density Noise
	float densityAmplitude = settings.m_densityTerrainAmplitude;

	if (settings.m_isDensityBiasEnabled)
	{
		float densityBias = settings.m_densityBiasPerZ;

		if (densityBias < 0.001f)
		{
			densityBias = 0.001f;
		}

		densityAmplitude *= 0.031f / densityBias;
	}

	// 2. Height Offsets
	float baseHeight = (float)settings.m_densityTerrainHeight;

	// Continentalness Height Offset
	if (settings.m_isContinentHeightOffsetEnabled)
	{
		baseHeight += rawContinentNoise * (float)settings.m_continentTerrainHeight;
	}

	// Erosion Height Offset
	if (settings.m_isErosionHeightOffsetEnabled)
	{
		float erosionInfluence = GetClampedZeroToOne((1.f - rawErosionNoise) * 0.5f);
		baseHeight += erosionInfluence * (float)settings.m_erosionTerrainHeight;
	}

	// Peaks and Valleys Height Offset
	if (settings.m_isPVHeightOffsetEnabled)
	{
		float peaksInfluence = GetClampedZeroToOne(rawPeaksAndValleysNoise);
		baseHeight += peaksInfluence * (float)settings.m_pvTerrainHeight;
	}


	// 3. Squashing Factor
	float squashingFactor = 1.f;

	// Continentialness Squashing
	if (settings.m_isContinentSquashingFactorEnabled)
	{
		float continentInfluence = AbsValue(rawContinentNoise);
		squashingFactor += continentInfluence * AbsValue(settings.m_continentSquashingBiasPerZ) * AbsValue((float)settings.m_continentTerrainHeight);
	}

	// Erosion Squashing
	if (settings.m_isErosionSquashingFactorEnabled)
	{
		float erosionInfluence = GetClampedZeroToOne(rawErosionNoise);
		squashingFactor += erosionInfluence * AbsValue(settings.m_erosionSquashingBiasPerZ) * AbsValue((float)settings.m_erosionTerrainHeight);
	}

	// Peaks and Valleys Squashing
	if (settings.m_isPVSquashingFactorEnabled)
	{
		float peaksInfluence = GetClampedZeroToOne(rawPeaksAndValleysNoise);
		squashingFactor += (1.f - peaksInfluence) * AbsValue(settings.m_pvSquashingBiasPerZ) * AbsValue((float)settings.m_pvTerrainHeight);
	}


	// 4. Apply Density Variation
	float densityVariation = rawDensityNoise * densityAmplitude;

	if (squashingFactor > 0.f)
	{
		densityVariation /= squashingFactor;
	}

	baseHeight += densityVariation;

	// 5. Continentalness Coastline Blending
	float const COAST_START = CONTINENTIALNESS_L4;
	float const OCEAN_START = CONTINENTIALNESS_L3;
	float const DEEP_OCEAN_START = CONTINENTIALNESS_L2;

	float coastBlend = GetClampedZeroToOne((COAST_START - rawContinentNoise) / (COAST_START - OCEAN_START));
	coastBlend = SmoothStep3(coastBlend);

	// 6. Ocean Depth
	float oceanDepthBlend = GetClampedZeroToOne((OCEAN_START - rawContinentNoise) / (OCEAN_START - DEEP_OCEAN_START));

	oceanDepthBlend = SmoothStep3(oceanDepthBlend);

	float const SHALLOW_OCEAN_DEPTH = 1.f;
	float const ADDITIONAL_OCEAN_DEPTH = 20.f;
	float oceanHeight = (float)settings.m_seaLevel - SHALLOW_OCEAN_DEPTH - ADDITIONAL_OCEAN_DEPTH * oceanDepthBlend;

	// 7. Final Terrain Height
	float finalHeight = Interpolate(baseHeight, oceanHeight, coastBlend);
	return (int)floorf(finalHeight);
}

//-------------------------------------------------------------------------
BiomeSurfaceRules Chunk::GetBiomeSurfaceRules(BiomeType biomeType, int terrainHeight, WorldGenerationSettings const& settings)
{
	BiomeSurfaceRules rules;

	bool isAboveSeaLevel = terrainHeight >= settings.m_seaLevel;

	switch (biomeType)
	{
		// Ocean
		case BiomeType::OCEAN:
		case BiomeType::COLD_OCEAN:
		case BiomeType::LUKEWARM_OCEAN:
		case BiomeType::WARM_OCEAN:
			rules.m_surfaceBlock = isAboveSeaLevel ? SAND : DIRT;
			rules.m_subsurfaceBlock = DIRT;
			rules.m_subsurfaceDepth = 3;
			break;

			// Deep Ocean
		case BiomeType::DEEP_OCEAN:
		case BiomeType::DEEP_COLD_OCEAN:
		case BiomeType::DEEP_LUKEWARM_OCEAN:
			rules.m_surfaceBlock = STONE;
			rules.m_subsurfaceBlock = STONE;
			rules.m_subsurfaceDepth = 0;

			if (isAboveSeaLevel)
			{
				float temperature = GetTemperatureValueFromBiome(biomeType);
				rules.m_surfaceBlock = temperature <= 0.15f ? SNOW_BLOCK : SAND;
			}

			rules.m_canFreezeWaterSurface = GetTemperatureValueFromBiome(biomeType) <= 0.15f;
			break;

			// Frozen Ocean
		case BiomeType::FROZEN_OCEAN:
		case BiomeType::DEEP_FROZEN_OCEAN:
			rules.m_surfaceBlock = isAboveSeaLevel ? SNOW_BLOCK : STONE;
			rules.m_subsurfaceBlock = STONE;
			rules.m_subsurfaceDepth = 0;
			rules.m_canFreezeWaterSurface = true;
			break;

			// Beaches
		case BiomeType::BEACH:
			rules.m_surfaceBlock = SAND;
			rules.m_subsurfaceBlock = SAND;
			rules.m_subsurfaceDepth = 3;
			break;

		case BiomeType::SNOWY_BEACH:
			rules.m_surfaceBlock = SNOW_BLOCK;
			break;

		case BiomeType::STONY_SHORE:
			rules.m_surfaceBlock = STONE;
			rules.m_subsurfaceDepth = 0;
			break;

			// Desert
		case BiomeType::DESERT:
			rules.m_surfaceBlock = SAND;
			rules.m_subsurfaceBlock = SAND;
			rules.m_subsurfaceDepth = 5;
			break;

			// Savanna
		case BiomeType::SAVANNA:
		case BiomeType::SAVANNA_PLATEAU:
		case BiomeType::WINDSWEPT_SAVANNA:
			rules.m_surfaceBlock = GRASS_BLOCK;
			break;

			// Plains
		case BiomeType::PLAINS:
		case BiomeType::SUNFLOWER_PLAINS:
			rules.m_surfaceBlock = GRASS_BLOCK;
			break;

			// Snowy Plains
		case BiomeType::SNOWY_PLAINS:
		case BiomeType::ICE_SPIKES:
			rules.m_surfaceBlock = SNOW_BLOCK;
			rules.m_canFreezeWaterSurface = true;
			break;

			// Forests
		case BiomeType::FOREST:
		case BiomeType::FLOWER_FOREST:
		case BiomeType::BIRCH_FOREST:
		case BiomeType::OLD_GROWTH_BIRCH_FOREST:
		case BiomeType::DARK_FOREST:
			rules.m_surfaceBlock = GRASS_BLOCK;
			break;

			// Jungle
		case BiomeType::JUNGLE:
		case BiomeType::SPARSE_JUNGLE:
		case BiomeType::BAMBOO_JUNGLE:
			rules.m_surfaceBlock = GRASS_BLOCK;
			break;

			// Taiga
		case BiomeType::TAIGA:
		case BiomeType::OLD_GROWTH_PINE_TAIGA:
		case BiomeType::OLD_GROWTH_SPRUCE_TAIGA:
			rules.m_surfaceBlock = GRASS_BLOCK;
			break;

			// Snowy Taiga
		case BiomeType::SNOWY_TAIGA:
			rules.m_surfaceBlock = SNOW_BLOCK;
			rules.m_canFreezeWaterSurface = true;
			break;

			// Stony Peaks
		case BiomeType::STONY_PEAKS:
		case BiomeType::JAGGED_PEAKS:
			rules.m_surfaceBlock = STONE;
			rules.m_subsurfaceBlock = STONE;
			rules.m_subsurfaceDepth = 0;
			break;

			// Snowy Peaks
		case BiomeType::FROZEN_PEAKS:
		case BiomeType::SNOWY_SLOPES:
		case BiomeType::GROVE:
			rules.m_surfaceBlock = SNOW_BLOCK;
			rules.m_subsurfaceBlock = STONE;
			rules.m_subsurfaceDepth = 0;
			rules.m_canFreezeWaterSurface = true;
			break;

			// Badlands
		case BiomeType::BADLANDS:
		case BiomeType::WOODED_BADLANDS:
		case BiomeType::ERODED_BADLANDS:
			rules.m_surfaceBlock = SAND;
			rules.m_subsurfaceBlock = SANDSTONE;
			rules.m_subsurfaceDepth = 4;
			break;

			// Remaining biomes
		default:
			break;
	}

	return rules;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Chunk::RemoveBlockMetadata(int blockIndex)
{
	return m_blockMetadata.erase(blockIndex) > 0;
}

//-------------------------------------------------------------------------
void Chunk::RenderGrassOverlay() const
{
	if (!m_grassOverlayVertexBuffer)		return;
	if (!m_grassOverlayIndexBuffer)			return;
	if (m_grassOverlayIndexCount == 0)		return;

	g_engine->m_renderer->BindShader(m_owner->m_worldShader);
	g_engine->m_renderer->BindTexture(m_owner->m_spritesheetTexture);
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_grassOverlayVertexBuffer, m_grassOverlayIndexBuffer, m_grassOverlayIndexCount);
}

//-------------------------------------------------------------------------
ContinentalnessCategory Chunk::GetContinentalnessCategory(float rawContinentalnessValue)
{
	if (rawContinentalnessValue < CONTINENTIALNESS_L1)	return MUSHROOM_FIELDS;
	if (rawContinentalnessValue < CONTINENTIALNESS_L2)	return DEEP_OCEAN;
	if (rawContinentalnessValue < CONTINENTIALNESS_L3)	return OCEAN;
	if (rawContinentalnessValue < CONTINENTIALNESS_L4)	return COAST;
	if (rawContinentalnessValue < CONTINENTIALNESS_L5)	return NEAR_INLAND;
	if (rawContinentalnessValue < CONTINENTIALNESS_L6)	return MID_INLAND;
	return FAR_INLAND;
}

//-------------------------------------------------------------------------
ErosionCategory Chunk::GetErosionCategory(float rawErosionValue)
{
	if (rawErosionValue < MIN_EROSION_L1) return E0;
	if (rawErosionValue < MIN_EROSION_L2) return E1;
	if (rawErosionValue < MIN_EROSION_L3) return E2;
	if (rawErosionValue < MIN_EROSION_L4) return E3;
	if (rawErosionValue < MIN_EROSION_L5) return E4;
	if (rawErosionValue < MIN_EROSION_L6) return E5;
	return E6;
}

//-------------------------------------------------------------------------
HumidityCategory Chunk::GetHumidityCategory(float value)
{
	if (value < MIN_HUMIDITY_L1) return H0;
	if (value < MIN_HUMIDITY_L2) return H1;
	if (value < MIN_HUMIDITY_L3) return H2;
	if (value < MIN_HUMIDITY_L4) return H3;
	return H4;
}

//-------------------------------------------------------------------------
TemperatureCategory Chunk::GetTemperatureCategory(float value)
{
	if (value < MIN_TEMPERATURE_L1) return T0;
	if (value < MIN_TEMPERATURE_L2) return T1;
	if (value < MIN_TEMPERATURE_L3) return T2;
	if (value < MIN_TEMPERATURE_L4) return T3;
	return T4;
}

//-------------------------------------------------------------------------
PeaksAndValleysCategory Chunk::GetPeaksAndValleysCategory(float rawPeaksAndValleysValue)
{
	if (rawPeaksAndValleysValue < MIN_PEAKS_AND_VALLEYS_L1) return VALLEYS;
	if (rawPeaksAndValleysValue < MIN_PEAKS_AND_VALLEYS_L2) return LOW;
	if (rawPeaksAndValleysValue < MIN_PEAKS_AND_VALLEYS_L3) return MID;
	if (rawPeaksAndValleysValue < MIN_PEAKS_AND_VALLEYS_L4) return HIGH;
	return PEAKS;
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetBiomeTypeCategory(ContinentalnessCategory const& continentalnessCategory, ErosionCategory const& erosionCategory, HumidityCategory const& humidityCategory, TemperatureCategory const& temperatureCategory, PeaksAndValleysCategory const& peaksAndValleysCategory)
{
	// Ocean Biomes
	if (!IsInlandBiome(continentalnessCategory))
	{
		return GetOceanBiome(continentalnessCategory, temperatureCategory);
	}

	// Inland Biomes
	if (peaksAndValleysCategory == VALLEYS)
	{
		if (continentalnessCategory == COAST)
		{
			return GetBeachBiome(temperatureCategory);
		}

		return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
	}

	if (peaksAndValleysCategory == LOW)
	{
		if (continentalnessCategory == COAST)
		{
			return GetBeachBiome(temperatureCategory);
		}

		if (continentalnessCategory == NEAR_INLAND)
		{
			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == MID_INLAND || continentalnessCategory == FAR_INLAND)
		{
			if (erosionCategory == E0 || erosionCategory == E1 || erosionCategory == E2 || erosionCategory == E3)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}
		}

		return GetMiddleBiome(temperatureCategory, humidityCategory);
	}

	if (peaksAndValleysCategory == MID)
	{
		if (continentalnessCategory == COAST)
		{
			if (erosionCategory == E3 || erosionCategory == E4)
			{
				return GetMiddleBiome(temperatureCategory, humidityCategory);
			}

			return GetBeachBiome(temperatureCategory);
		}

		if (continentalnessCategory == NEAR_INLAND)
		{
			if (erosionCategory == E0 || erosionCategory == E1)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == MID_INLAND)
		{
			if (erosionCategory == E0 || erosionCategory == E1 || erosionCategory == E2 || erosionCategory == E3)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == FAR_INLAND)
		{
			if (erosionCategory == E0 || erosionCategory == E1 || erosionCategory == E3)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}
		}

		return GetMiddleBiome(temperatureCategory, humidityCategory);
	}

	if (peaksAndValleysCategory == HIGH)
	{
		if (continentalnessCategory == COAST)
		{
			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == NEAR_INLAND)
		{
			if (erosionCategory == E1)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == MID_INLAND)
		{
			if (erosionCategory == E0)
			{
				return GetSnowyOrStonyPeakBiome(temperatureCategory);
			}

			if (erosionCategory == E3)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == FAR_INLAND)
		{
			if (erosionCategory == E0)
			{
				return GetSnowyOrStonyPeakBiome(temperatureCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		return GetMiddleBiome(temperatureCategory, humidityCategory);
	}

	// Peaks
	if (peaksAndValleysCategory == PEAKS)
	{
		if (continentalnessCategory == COAST || continentalnessCategory == NEAR_INLAND)
		{
			if (erosionCategory == E0)
			{
				return GetSnowyOrStonyPeakBiome(temperatureCategory);
			}

			if (erosionCategory == E1)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}

		if (continentalnessCategory == MID_INLAND || continentalnessCategory == FAR_INLAND)
		{
			if (erosionCategory == E0 || erosionCategory == E1)
			{
				return GetSnowyOrStonyPeakBiome(temperatureCategory);
			}

			if (continentalnessCategory == MID_INLAND && erosionCategory == E3)
			{
				return GetMiddleOrBadlandBiome(temperatureCategory, humidityCategory);
			}

			return GetMiddleBiome(temperatureCategory, humidityCategory);
		}
	}

	return GetMiddleBiome(temperatureCategory, humidityCategory);
}

//-------------------------------------------------------------------------
bool Chunk::IsInlandBiome(ContinentalnessCategory continentalnessCategory) const
{
	return continentalnessCategory == COAST || continentalnessCategory == NEAR_INLAND || continentalnessCategory == MID_INLAND || continentalnessCategory == FAR_INLAND;
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetBeachBiome(TemperatureCategory temperatureCategory)
{
	if (temperatureCategory == T0)		return BiomeType::SNOWY_BEACH;
	if (temperatureCategory == T4)		return BiomeType::DESERT;
	return BiomeType::BEACH;
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetMiddleOrBadlandBiome(TemperatureCategory temperatureCategory, HumidityCategory humidityCategory)
{
	if (temperatureCategory == T4)
	{
		return GetBadlandBiome(humidityCategory);
	}
	return GetMiddleBiome(temperatureCategory, humidityCategory);
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetBadlandBiome(HumidityCategory humidityCategory)
{
	if (humidityCategory == H3 || humidityCategory == H4)
	{
		return BiomeType::SAVANNA;
	}
	return BiomeType::DESERT;
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetMiddleBiome(TemperatureCategory temperatureCategory, HumidityCategory humidityCategory)
{
	if (temperatureCategory == T0)
	{
		if (humidityCategory == H0 || humidityCategory == H1)
		{
			return BiomeType::SNOWY_PLAINS;
		}
		if (humidityCategory == H2 || humidityCategory == H3)
		{
			return BiomeType::SNOWY_TAIGA;
		}
		return BiomeType::TAIGA;
	}
	if (temperatureCategory == T1)
	{
		if (humidityCategory == H0 || humidityCategory == H1)
		{
			return BiomeType::PLAINS;
		}
		if (humidityCategory == H2)
		{
			return BiomeType::FOREST;
		}
		return BiomeType::TAIGA;
	}
	if (temperatureCategory == T2)
	{
		if (humidityCategory == H0 || humidityCategory == H1)
		{
			return BiomeType::PLAINS;
		}
		if (humidityCategory == H2 || humidityCategory == H3)
		{
			return BiomeType::FOREST;
		}
		return BiomeType::DARK_FOREST;
	}
	if (temperatureCategory == T3)
	{
		if (humidityCategory == H0 || humidityCategory == H1)
		{
			return BiomeType::SAVANNA;
		}
		if (humidityCategory == H2)
		{
			return BiomeType::PLAINS;
		}
		return BiomeType::JUNGLE;
	}
	return BiomeType::DESERT;
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetOceanBiome(ContinentalnessCategory continentalnessCategory, TemperatureCategory temperatureCategory)
{
	if (continentalnessCategory == DEEP_OCEAN || continentalnessCategory == MUSHROOM_FIELDS)
	{
		switch (temperatureCategory)
		{
			case T0: return BiomeType::DEEP_FROZEN_OCEAN;
			case T1: return BiomeType::DEEP_COLD_OCEAN;
			case T2: return BiomeType::DEEP_OCEAN;
			case T3: return BiomeType::DEEP_LUKEWARM_OCEAN;
			case T4: return BiomeType::DEEP_LUKEWARM_OCEAN;
		}
	}

	switch (temperatureCategory)
	{
		case T0: return BiomeType::FROZEN_OCEAN;
		case T1: return BiomeType::COLD_OCEAN;
		case T2: return BiomeType::OCEAN;
		case T3: return BiomeType::LUKEWARM_OCEAN;
		case T4: return BiomeType::WARM_OCEAN;
	}

	return BiomeType::OCEAN;
}

//-------------------------------------------------------------------------
BiomeType Chunk::GetSnowyOrStonyPeakBiome(TemperatureCategory temperatureCategory)
{
	if (temperatureCategory == T0 || temperatureCategory == T1 || temperatureCategory == T2)
	{
		return BiomeType::SNOWY_SLOPES;		// SNOWY_PEAKS
	}
	return BiomeType::STONY_PEAKS;
}

//-------------------------------------------------------------------------
bool Chunk::TrySetColumnBiome(IntVec3 const& globalCoords, BiomeType biomeType)
{
	if ((int)biomeType <= 0)								return false;
	if ((int)biomeType >= (int)BiomeType::NUM_BIOME_TYPES)	return false;

	IntVec2 chunkCoords = GetChunkCoords(globalCoords);
	if (chunkCoords != m_chunkCoords)						return false;

	IntVec3 localCoords = GlobalCoordsToLocalCoords(globalCoords);
	int indexXY = localCoords.y * CHUNK_SIZE_X + localCoords.x;
	if (indexXY < 0)										return false;
	if (indexXY >= (int)m_terrainColumnData.size())			return false;

	TerrainColumnData& columnData = m_terrainColumnData[indexXY];
	if (columnData.m_biomeType == biomeType)				return false;

	columnData.m_biomeType = biomeType;
	columnData.m_biome = GetBiomeNameFromBiomeType(biomeType);

	m_needsSaving = true;
	m_isDirtyChunk = true;
	return true;
}

//-------------------------------------------------------------------------
float Chunk::GetDownfallValueFromBiome(BiomeType biomeType) const
{
	return BlockRenderingUtils::GetDownfallValueFromBiome(biomeType);
}

//-------------------------------------------------------------------------
float Chunk::GetTemperatureValueFromBiome(BiomeType biomeType) const
{
	return BlockRenderingUtils::GetTemperatureValueFromBiome(biomeType);
}

//-------------------------------------------------------------------------
Rgba8 Chunk::GetFoliageColorFromBiome(BiomeType biomeType) const
{
	if (!m_owner)	return Rgba8::WHITE;
	return BlockRenderingUtils::GetFoliageColorFromBiome(*m_owner, biomeType);
}

//-------------------------------------------------------------------------
Rgba8 Chunk::GetFoliageColorFromBlock(Block const& block, BiomeType biomeType) const
{
	if (!m_owner)	return Rgba8::WHITE;
	return BlockRenderingUtils::GetFoliageColorFromBlock(*m_owner, block, biomeType);
}

//-------------------------------------------------------------------------
Rgba8 Chunk::GetGrassColorFromBiome(BiomeType biomeType) const
{
	if (!m_owner)	return Rgba8::WHITE;
	return BlockRenderingUtils::GetGrassColorFromBiome(*m_owner, biomeType);
}

//-------------------------------------------------------------------------
bool Chunk::CanRenderFaceAgainstNeighbor(Block const& block, Block const* neighborBlock) const
{
	if (!neighborBlock)						return true;
	if (neighborBlock->m_blockID == AIR)	return true;
	if ((block.m_blockID == GLASS || block.m_blockID == STAINED_GLASS) && block.m_blockID == neighborBlock->m_blockID && block.m_variant == neighborBlock->m_variant) return false;

	BlockDefinition* blockDefinition = BlockDefinition::GetByID((int)neighborBlock->m_blockID);
	if (!blockDefinition)					return true;

	return !blockDefinition->m_isOpaque;
}

//-------------------------------------------------------------------------
bool Chunk::DoesChunkFileExist() const
{
	std::string chunkFilePath = GetChunkFilePath();

	FILE* file = nullptr;
	fopen_s(&file, chunkFilePath.c_str(), "rb");

	if (!file)
	{
		return false;
	}

	fclose(file);
	return true;
}

//-------------------------------------------------------------------------
void Chunk::ResolveBlockTints(Block const& block, BiomeType biomeType, BlockMetadata const* blockMetadata, Rgba8& baseTint, Rgba8& topTint, Rgba8& grassTint) const
{
	if (!m_owner)	return;
	BlockRenderingUtils::ResolveBlockTints(*m_owner, block, biomeType, blockMetadata, baseTint, topTint, grassTint);
}