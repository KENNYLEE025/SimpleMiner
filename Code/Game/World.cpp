#include "Game/World.hpp"

#include "Game/Game.hpp"
#include "Game/BlockIterator.hpp"
#include "Game/BlockRenderingUtils.hpp"
#include "Game/ChunkGenerationJob.hpp"
#include "Game/ChunkLoadingJob.hpp"
#include "Game/ChunkSavingJob.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/Image.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "ThirdParty/Noise/SmoothNoise.hpp"

#include <cmath>
#include <thread>

//--------------------------------------------------------------------------------------------------------------------------------------------------
World::World(Game* owner, Player* player, unsigned int seed)
	: m_owner(owner)
	, m_player(player)
	, m_worldClock(owner->m_gameClock)
{
	m_seed = seed;
	
	Startup();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
World::~World()
{
	Shutdown();

	delete m_spriteSheet;
	m_spriteSheet = nullptr;
	m_spritesheetTexture = nullptr;

	delete m_aetherSpriteSheet;
	m_aetherSpriteSheet = nullptr;
	m_aetherSpritesheetTexture = nullptr;

	m_grassColormapTexture = nullptr;
	m_foliageColormapTexture = nullptr;

	m_skyboxTexture = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Startup()
{
	InitializeTextures();
	InitializeSkybox();
	
	// InitializeWorldConstants()
	m_worldConstants.MaximumFogDistance = static_cast<float>(CHUNK_ACTIVATION_RANGE - 2 * CHUNK_SIZE_X);
	m_worldConstants.MinimumFogDistance = m_worldConstants.MaximumFogDistance * 0.5f;
	m_worldCBO = g_engine->m_renderer->CreateConstantBuffer(sizeof(WorldConstants));

	// InitializeShader()
	std::vector<uint8_t> shaderBytes;
	int bytesRead = FileUtils::FileReadToBuffer(shaderBytes, "Data/Shaders/DefaultShader.hlsl");
	GUARANTEE_OR_DIE(bytesRead > 0, "Unable to read Data/Shaders/DefaultShader.hlsl");

	std::string shaderSource(shaderBytes.begin(), shaderBytes.end());
	m_worldShader = g_engine->m_renderer->CreateShader("DefaultShader", shaderSource.c_str(), VertexType::Vertex_PCUTBN);
	GUARANTEE_OR_DIE(m_worldShader != nullptr, "Unable to create DefaultShader");

	m_worldClock.SetTimeScale(WORLD_TIME_SCALE);
	UpdateWorldTime();
	UpdateWorldLightColor();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Shutdown()
{
	if (m_isShuttingDown)
	{
		return;
	}

	m_isShuttingDown = true;

	// 1. Deactivate every ACTIVE chunk
	DeactivateAllChunks();

	// 2. Destroy activation requests that have NOT been submitted to JobSystem.
	for (int index = (int)m_chunksQueuedForGeneration.size() - 1; index >= 0; index--)
	{
		Chunk* chunk = m_chunksQueuedForGeneration[index];
		if (!chunk)		continue;

		m_chunksBeingActivated.erase(chunk->m_chunkCoords);
		chunk->m_state = ChunkState::DECONSTRUCTING;
		delete chunk;
	}
	m_chunksQueuedForGeneration.clear();

	for (int index = (int)m_chunksQueuedForLoad.size() - 1; index >= 0; index--)
	{
		Chunk* chunk = m_chunksQueuedForLoad[index];

		if (!chunk)		continue;

		m_chunksBeingActivated.erase(chunk->m_chunkCoords);
		chunk->m_state = ChunkState::DECONSTRUCTING;
		delete chunk;
	}
	m_chunksQueuedForLoad.clear();

	// 3. Finish any already-submitted generation/loading jobs and all saves.
	while (m_numGenerationJobsInFlight > 0 || m_numLoadJobsInFlight > 0 ||	m_numSaveJobsInFlight > 0 || !m_chunksQueuedForSave.empty())
	{
		SubmitQueuedSaveJobs();
		ProcessCompletedChunkJobs();
		std::this_thread::yield();
	}

	// 4. One last drain for anything completed during the previous iteration.
	ProcessCompletedChunkJobs();
	m_chunkCoordsQueuedForMeshRebuild.clear();

	delete m_worldCBO;
	m_worldCBO = nullptr;
}

//-------------------------------------------------------------------------
SpriteSheet const* World::GetBlockSpriteSheet(BlockID blockID) const
{
	if (blockID > 255) return m_aetherSpriteSheet;
	return m_spriteSheet;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::InitializeTextures()
{
	// Minecraft block spritesheet
	m_spritesheetTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/MCSpriteSheets.png");
	GUARANTEE_OR_DIE(m_spritesheetTexture != nullptr, "Unable to load MCSpriteSheets.png");
	m_spriteSheet = new SpriteSheet(*m_spritesheetTexture, IntVec2(30, 20));

	// Minecraft biome colormaps (GPU textures)
	m_grassColormapTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/grass.png");
	m_foliageColormapTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/foliage.png");

	// Minecraft biome colormaps (CPU images)
	Image grassColormapImage	= Image("Data/Images/grass.png");
	Image foliageColormapImage	= Image("Data/Images/foliage.png");

	int const COLORMAP_SIZE = 256;

	IntVec2 grassDimensions = grassColormapImage.GetDimensions();
	IntVec2 foliageDimensions = foliageColormapImage.GetDimensions();

	GUARANTEE_OR_DIE(grassDimensions.x   == COLORMAP_SIZE && grassDimensions.y   == COLORMAP_SIZE, "Grass colormap dimensions must be 256x256");
	GUARANTEE_OR_DIE(foliageDimensions.x == COLORMAP_SIZE && foliageDimensions.y == COLORMAP_SIZE, "Foliage colormap dimensions must be 256x256");

	// Allocate pixel buffers
	int pixelCount = COLORMAP_SIZE * COLORMAP_SIZE;

	m_grassColormapPixels.resize(pixelCount);
	m_foliageColormapPixels.resize(pixelCount);

	// Populate CPU-side colormap buffers
	for (int y = 0; y < COLORMAP_SIZE; y++)
	{
		for (int x = 0; x < COLORMAP_SIZE; x++)
		{
			IntVec2 texelCoords(x, y);
			int pixelIndex = x + y * COLORMAP_SIZE;

			m_grassColormapPixels[pixelIndex] = grassColormapImage.GetTexelColor(texelCoords);
			m_foliageColormapPixels[pixelIndex] = foliageColormapImage.GetTexelColor(texelCoords);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::InitializeSkybox()
{
	m_skyboxTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/GalaxySkybox.png");
	GUARANTEE_RECOVERABLE(m_skyboxTexture, "Unable to load skybox texture, defaulting to default solid color sky");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	if (m_canFreezeTime)
	{
		m_worldClock.Pause();
	}
	else
	{
		m_worldClock.Unpause();
		UpdateWorldTime();
		UpdateWorldLightColor();
	}

	ProcessCompletedChunkJobs();

	Vec2 playerPositionXY = Vec2(m_player->m_position.x, m_player->m_position.y);

	// Chunk activation
	if (DidPlayerEnterNewChunk(playerPositionXY))
	{
		RemoveFarQueuedActivationChunks(playerPositionXY);
		QueueChunksForActivation(playerPositionXY);
	}

	// Resolve all dirty lighting before constructing meshes.
	ProcessDirtyLighting();

	// Submit chunk jobs
	SubmitQueuedLoadJobs(playerPositionXY);
	SubmitQueuedGenerationJobs(playerPositionXY);
	SubmitQueuedSaveJobs();

	// Mesh rebuilding -- main thread only
	Vec3 cameraPosition = m_player->GetCamera().GetPosition();

	QueueDirtyChunksForMeshRebuild(playerPositionXY);
	RemoveFarQueuedMeshRebuilds(playerPositionXY);
	BuildQueuedChunkMeshes(cameraPosition);

	// Chunk deactivation
	Chunk* farthestChunk = FindFarthestChunk();
	if (farthestChunk)
	{
		DeactivateChunk(farthestChunk);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Render() const
{
	// Render_Skybox();
	Camera const& camera = m_player->GetCamera();
	Vec3 cameraPosition = camera.GetPosition();

	WorldConstants constants = m_worldConstants;
	constants.CameraPosition[0] = cameraPosition.x;
	constants.CameraPosition[1] = cameraPosition.y;
	constants.CameraPosition[2] = cameraPosition.z;
	constants.CameraPosition[3] = 1.f;

	g_engine->m_renderer->CopyCPUToGPU(&constants, sizeof(WorldConstants), m_worldCBO);
	g_engine->m_renderer->BindConstantBuffer(4, m_worldCBO);

	Mat44 worldToClip = camera.GetRenderToClipTransform();
	worldToClip.Append(camera.GetCameraToRenderTransform());
	worldToClip.Append(camera.GetWorldToCameraTransform());

	std::vector<Chunk const*> visibleChunks;
	visibleChunks.reserve(m_activeChunks.size());
	for (std::pair<IntVec2 const, Chunk*> const& entry : m_activeChunks)
	{
		Chunk const* chunk = entry.second;
		if (!chunk || GetChunkOutsideClipPlanes(chunk->m_chunkBounds, worldToClip) != 0) continue;

		visibleChunks.push_back(chunk);
	}

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	for (Chunk const* chunk : visibleChunks)
	{
		chunk->Render();
	}

	// Draw overlays and stained glass without writing to the opaque depth buffer.
	std::vector<std::vector<VertexPCUTBN> const*> glassMeshes;
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_ONLY_LESS_EQUAL);
	for (Chunk const* chunk : visibleChunks)
	{
		chunk->RenderGrassOverlay();
		if (!chunk->m_glassVertexes.empty())
		{
			glassMeshes.push_back(&chunk->m_glassVertexes);
		}
	}

	if (!glassMeshes.empty())
	{
		g_engine->m_renderer->BindShader(m_worldShader);
		g_engine->m_renderer->BindTexture(m_spritesheetTexture);
		g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
		BlockRenderingUtils::DrawGlass(glassMeshes, camera);
	}

	// Restore standard render states.
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
unsigned int World::GetChunkOutsideClipPlanes(AABB3 const& bounds, Mat44 const& worldToClip) const
{
	unsigned int outsidePlanes = 0x3f;
	for (int corner = 0; corner < 8; corner++)
	{
		float x = (corner & 1) ? bounds.m_maxs.x : bounds.m_mins.x;
		float y = (corner & 2) ? bounds.m_maxs.y : bounds.m_mins.y;
		float z = (corner & 4) ? bounds.m_maxs.z : bounds.m_mins.z;
		Vec4 clip = worldToClip.TransformHomogeneous3D(Vec4(x, y, z, 1.f));

		unsigned int cornerPlanes = 0;
		if (clip.x < -clip.w)		cornerPlanes |= 1;
		if (clip.x > clip.w)		cornerPlanes |= 2;
		if (clip.y < -clip.w)		cornerPlanes |= 4;
		if (clip.y > clip.w)		cornerPlanes |= 8;
		if (clip.z < 0.f)			cornerPlanes |= 16;
		if (clip.z > clip.w)		cornerPlanes |= 32;
		outsidePlanes &= cornerPlanes;

		if (outsidePlanes == 0) return 0;
	}
	return outsidePlanes;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Chunk* World::FindDirtyChunk()
{
	Vec2 playerPositionXY = Vec2(m_player->m_position.x, m_player->m_position.y);

	int playerChunkX = (int)floorf(playerPositionXY.x / (float)CHUNK_SIZE_X);
	int playerChunkY = (int)floorf(playerPositionXY.y / (float)CHUNK_SIZE_Y);

	IntVec2 playerChunkCoords(playerChunkX, playerChunkY);

	// Highest priority: player's current chunk
	Chunk* playerChunk = GetChunkAtCoords(playerChunkCoords);

	if (playerChunk && playerChunk->m_isDirtyChunk)		return playerChunk;

	// Otherwise find nearest dirty chunk
	Chunk* nearestDirtyChunk = nullptr;
	float minDistanceSquared = FLT_MAX;

	for (auto& chunkIndex : m_activeChunks)
	{
		Chunk* chunk = chunkIndex.second;

		if (!chunk)						continue;
		if (!chunk->m_isDirtyChunk)		continue;

		Vec3 center = chunk->m_chunkBounds.GetCenter();
		float distanceSquared = GetDistanceSquared2D(playerPositionXY, Vec2(center.x, center.y));

		if (distanceSquared < minDistanceSquared)
		{
			minDistanceSquared = distanceSquared;
			nearestDirtyChunk = chunk;
		}
	}

	return nearestDirtyChunk;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Chunk* World::FindFarthestChunk()
{
	Chunk* farthestChunk = nullptr;
	float maximumDistanceSquared = 0.f;

	Vec2 playerPositionXY = Vec2(m_player->m_position.x, m_player->m_position.y);
	float deactivationRangeSquared = (float)(CHUNK_DEACTIVATION_RANGE * CHUNK_DEACTIVATION_RANGE);

	for (std::pair<IntVec2 const, Chunk*> const& chunkIndex : m_activeChunks)
	{
		Chunk* chunk = chunkIndex.second;
		if (!chunk)		continue;

		Vec3 chunkCenter = chunk->m_chunkBounds.GetCenter();
		Vec2 chunkCenterXY = Vec2(chunkCenter.x, chunkCenter.y);

		float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenterXY);
		if (distanceSquared <= deactivationRangeSquared)	continue;

		if (distanceSquared > maximumDistanceSquared)
		{
			maximumDistanceSquared = distanceSquared;
			farthestChunk = chunk;
		}
	}

	return farthestChunk;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Chunk* World::GetChunkAtCoords(IntVec2 const& chunkCoords) const
{
	auto foundChunk = m_activeChunks.find(chunkCoords);
	if (foundChunk == m_activeChunks.end())	return nullptr;
	return foundChunk->second;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockInfo World::GetBlockAtLocalCoords(IntVec3 const& globalCoords) const
{
	BlockInfo blockInfo;
	BlockIterator blockIterator = GetBlockIteratorAtGlobalCoords(globalCoords);
	Block* block = blockIterator.GetBlock();
	if (!block)		return blockInfo;

	BlockDefinition* blockDefinition = BlockDefinition::GetByID(block->m_blockID);
	if (!blockDefinition) return blockInfo;
	
	BlockVariantDefinition const* blockVariant = blockDefinition->GetByVariant(block->m_variant);
	blockInfo.m_isValid = true;
	blockInfo.m_worldCoords = globalCoords;
	blockInfo.m_blockID = block->m_blockID;
	blockInfo.m_variant = block->m_variant;
	blockInfo.m_blockName = blockVariant && !blockVariant->m_name.empty() ? blockVariant->m_name : blockDefinition->m_name;
	blockInfo.m_isSolid = block->IsSolid();
	blockInfo.m_isOpaque = block->IsOpaque();
	blockInfo.m_isVisible = block->IsVisible();
	return blockInfo;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::IsChunkActive(IntVec2 const& chunkCoords) const
{
	return m_activeChunks.find(chunkCoords) != m_activeChunks.end();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::DeactivateChunk(Chunk* chunk)
{
	if (!chunk)		return;
	
	UndirtyAllBlocksInChunk(chunk);

	IntVec2 chunkCoords = chunk->m_chunkCoords;

	RemoveChunkFromMeshRebuildQueue(chunkCoords);
	chunk->m_isQueuedForMeshRebuild = false;
	UnhookChunkNeighbors(chunk);
	m_activeChunks.erase(chunkCoords);
	chunk->m_isActive = false;

	if (chunk->m_needsSaving)
	{
		chunk->m_state = ChunkState::DEACTIVATING_QUEUED_SAVE;
		m_chunksBeingDeactivated[chunkCoords] = chunk;
		m_chunksQueuedForSave.push_back(chunk);
		return;
	}

	chunk->m_state = ChunkState::DECONSTRUCTING;
	delete chunk;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::DeactivateAllChunks()
{
	while (!m_activeChunks.empty())
	{
		std::map<IntVec2, Chunk*>::iterator chunkIterator = m_activeChunks.begin();
		Chunk* chunk = chunkIterator->second;
		DeactivateChunk(chunk);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockIterator World::GetBlockIteratorAtGlobalCoords(IntVec3 const& globalCoords) const
{
	if (globalCoords.z < 0 || globalCoords.z >= CHUNK_SIZE_Z)		return BlockIterator(nullptr, -1);

	IntVec2 chunkCoords = Chunk::GetChunkCoords(globalCoords);
	Chunk* chunk = GetChunkAtCoords(chunkCoords);

	if (!chunk)		return BlockIterator(nullptr, -1);

	int blockIndex = chunk->GlobalCoordsToIndex(globalCoords);
	return BlockIterator(chunk, blockIndex);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::HookChunkNeighbors(Chunk* chunk)
{
	if (!chunk)		return;

	IntVec2 chunkCoords	= chunk->m_chunkCoords;
	Chunk* northChunk	= GetChunkAtCoords(chunkCoords + IntVec2(0, 1));
	Chunk* eastChunk	= GetChunkAtCoords(chunkCoords + IntVec2(1, 0));
	Chunk* southChunk	= GetChunkAtCoords(chunkCoords + IntVec2(0, -1));
	Chunk* westChunk	= GetChunkAtCoords(chunkCoords + IntVec2(-1, 0));

	chunk->m_northNeighbor = northChunk;
	chunk->m_eastNeighbor = eastChunk;
	chunk->m_southNeighbor = southChunk;
	chunk->m_westNeighbor = westChunk;

	if (northChunk)
	{
		northChunk->m_southNeighbor = chunk;	
		northChunk->m_isDirtyChunk = true;
	}
	if (eastChunk)
	{
		eastChunk->m_westNeighbor = chunk;		
		eastChunk->m_isDirtyChunk = true;
	}
		
	if (southChunk)
	{
		southChunk->m_northNeighbor = chunk;	
		southChunk->m_isDirtyChunk = true;
	}
	if (westChunk)	
	{
		westChunk->m_eastNeighbor = chunk;		
		westChunk->m_isDirtyChunk = true;
	}
	chunk->m_isDirtyChunk = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::UnhookChunkNeighbors(Chunk* chunk)
{
	if (!chunk)		return;

	if (chunk->m_northNeighbor)
	{
		chunk->m_northNeighbor->m_southNeighbor = nullptr;
		if (!m_isShuttingDown) MarkChunkBoundaryLightingDirty(chunk->m_northNeighbor);

		chunk->m_northNeighbor->m_isDirtyChunk = true;
		chunk->m_northNeighbor = nullptr;
	}
	if (chunk->m_eastNeighbor)
	{
		chunk->m_eastNeighbor->m_westNeighbor = nullptr;
		if (!m_isShuttingDown) MarkChunkBoundaryLightingDirty(chunk->m_eastNeighbor);

		chunk->m_eastNeighbor->m_isDirtyChunk = true;
		chunk->m_eastNeighbor = nullptr;
	}
	if (chunk->m_southNeighbor)
	{
		chunk->m_southNeighbor->m_northNeighbor = nullptr;
		if (!m_isShuttingDown) MarkChunkBoundaryLightingDirty(chunk->m_southNeighbor);

		chunk->m_southNeighbor->m_isDirtyChunk = true;
		chunk->m_southNeighbor = nullptr;
	}
	if (chunk->m_westNeighbor)
	{
		chunk->m_westNeighbor->m_eastNeighbor = nullptr;
		if (!m_isShuttingDown) MarkChunkBoundaryLightingDirty(chunk->m_westNeighbor);

		chunk->m_westNeighbor->m_isDirtyChunk = true;
		chunk->m_westNeighbor = nullptr;
	}
}

void World::UpdateLightingAfterBlockEdit(BlockIterator const& blockIterator)
{
	Block* block = blockIterator.GetBlock();
	if (!block) return;

	Chunk* chunk = blockIterator.m_chunk;
	block->InitializeFlags();
	int x = chunk->IndexToLocalX(blockIterator.m_index);
	int y = chunk->IndexToLocalY(blockIterator.m_index);
	bool isOpenToSky = true;

	for (int z = CHUNK_MAX_Z; z >= 0; z--)
	{
		BlockIterator columnIterator(chunk, chunk->LocalCoordsToIndex(x, y, z));
		Block* columnBlock = columnIterator.GetBlock();
		if (columnBlock->IsOpaque()) isOpenToSky = false;
		if (columnBlock->IsSky() == isOpenToSky) continue;

		columnBlock->SetSky(isOpenToSky);
		MarkLightingDirty(columnIterator);
	}

	MarkLightingDirty(blockIterator);
	BlockIterator neighbors[6] = { blockIterator.GetEastNeighbor(), blockIterator.GetWestNeighbor(), blockIterator.GetNorthNeighbor(), blockIterator.GetSouthNeighbor(), blockIterator.GetTopNeighbor(), blockIterator.GetBottomNeighbor() };
	for (int neighborIndex = 0; neighborIndex < 6; neighborIndex++)
	{
		MarkLightingDirtyIfNotOpaque(neighbors[neighborIndex]);
	}

	MarkBlockAndNeighborMeshesDirty(blockIterator);
	chunk->m_needsSaving = true;
}

//-------------------------------------------------------------------------
void World::MarkChunkBoundaryLightingDirty(Chunk* chunk)
{
	if (!chunk || !chunk->m_blocks) return;

	for (int z = 0; z < CHUNK_SIZE_Z; z++)
	{
		for (int y = 0; y < CHUNK_SIZE_Y; y++)
		{
			MarkLightingDirtyIfNotOpaque(BlockIterator(chunk, chunk->LocalCoordsToIndex(0, y, z)));
			MarkLightingDirtyIfNotOpaque(BlockIterator(chunk, chunk->LocalCoordsToIndex(CHUNK_MAX_X, y, z)));
		}
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			MarkLightingDirtyIfNotOpaque(BlockIterator(chunk, chunk->LocalCoordsToIndex(x, 0, z)));
			MarkLightingDirtyIfNotOpaque(BlockIterator(chunk, chunk->LocalCoordsToIndex(x, CHUNK_MAX_Y, z)));
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::UpdateWorldTime()
{
	double acceleration = g_engine->m_input->IsKeyDown('Y') ? ACCELERATED_TIME : 1.0;
	double timeScale = m_canFreezeTime ? 0 : WORLD_TIME_SCALE * acceleration;
	m_worldClock.SetTimeScale(timeScale);

	double worldTimeDays = DEFAULT_WORLD_TIME + m_worldClock.GetTotalSeconds();
	double completedDays = std::floor(worldTimeDays);

	m_days = static_cast<int>(completedDays);
	m_time = static_cast<float>(worldTimeDays - completedDays);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::UpdateWorldLightColor()
{
	float worldTimeDays = static_cast<float>(m_worldClock.GetTotalSeconds());

	// Sky remains dark at night and reaches light blue at noon.
	float skyStrength = RangeMapClamped(fabsf(m_time - 0.5f), 0.f, 0.25f, 1.f, 0.f);

	// Outdoor light is darkest at midnight and white from dawn through dusk.
	float outdoorStrength = RangeMapClamped(fabsf(m_time - 0.5f), 0.25f, 0.5f, 1.f, 0.f);

	// Lightning: map [0.6, 0.9] to [0, 1].
	float lightningPerlin = Compute1dPerlinNoise(worldTimeDays, LIGHTNING_SCALE, LIGHTNING_OCTAVES);
	m_lightingStrength = RangeMapClamped(lightningPerlin, 0.6f, 0.9f, 0.f, 1.f);

	// Glowstone: map [-1, 1] to [0.8, 1].
	float glowPerlin = Compute1dPerlinNoise(worldTimeDays, BASE_WORLD_TIME, LIGHTNING_OCTAVES);
	m_glowStrength = RangeMapClamped(glowPerlin, -1.f, 1.f, 0.8f, 1.f);

	float const nightSky[3]			= { 20.f / 255.f, 20.f / 255.f, 40.f / 255.f };		// Rgba8(20, 20, 40, 255)
	float const noonSky[3]			= { 200.f / 255.f, 230.f / 255.f, 1.f };
	float const midnightOutdoor[3]	= { 40.f / 255.f, 40.f / 255.f, 60.f / 255.f };
	float const baseIndoor[3]		= { 1.f, 230.f / 255.f, 204.f / 255.f };

	for (int channelColorIndex = 0; channelColorIndex < 3; channelColorIndex++)
	{
		float sky = Interpolate(nightSky[channelColorIndex], noonSky[channelColorIndex], skyStrength);
		float outdoor = Interpolate(midnightOutdoor[channelColorIndex], 1.f, outdoorStrength);

		m_worldConstants.SkyColor[channelColorIndex]			= Interpolate(sky, 1.f, m_lightingStrength);
		m_worldConstants.OutdoorLightColor[channelColorIndex]	= Interpolate(outdoor, 1.f, m_lightingStrength);
		m_worldConstants.IndoorLightColor[channelColorIndex]	= baseIndoor[channelColorIndex] * m_glowStrength;
	}

	m_worldConstants.SkyColor[3] = 1.f;
	m_worldConstants.OutdoorLightColor[3] = 1.f;
	m_worldConstants.IndoorLightColor[3] = 1.f;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockRaycastResult World::RaycastVsBlocks(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const
{
	BlockRaycastResult result;
	if (rayLength <= 0.f)	return result;

	Vec3 forwardNormal = rayForwardNormal.GetNormalized();
	VoxelRaycastStepInfo stepInfo;
	if (!VoxelRaycastUtils::InitializeVoxelRaycastStepInfo(rayStart, forwardNormal, stepInfo))	return result;
	
	BlockIterator startingIterator = GetBlockIteratorAtGlobalCoords(stepInfo.m_blockCoords);
	Block* startingBlock = startingIterator.GetBlock();

	if (startingBlock && startingBlock->m_blockID != AIR)
	{
		result.m_didImpact = true;
		result.m_impactDistance = 0.f;
		result.m_impactPosition = rayStart;
		result.m_impactNormal = -forwardNormal;
		result.m_impactBlockCoords = stepInfo.m_blockCoords;
		result.m_previousBlockCoords = stepInfo.m_blockCoords;
		return result;
	}

	IntVec3 previousBlockCoords = stepInfo.m_blockCoords;

	float hitT = 0.f;

	while (hitT <= rayLength)
	{
		Vec3 impactNormal = Vec3::ZERO;

		previousBlockCoords = stepInfo.m_blockCoords;
		PerformNextVoxelRaycastStep(stepInfo, hitT, impactNormal);

		if (hitT > rayLength)	break;

		BlockIterator blockIterator = GetBlockIteratorAtGlobalCoords(stepInfo.m_blockCoords);
		Block* block = blockIterator.GetBlock();

		if (!block || block->m_blockID == AIR)	continue;

		result.m_didImpact = true;
		result.m_impactDistance = hitT;
		result.m_impactPosition = rayStart + (forwardNormal * hitT);
		result.m_impactNormal = impactNormal;
		result.m_impactBlockCoords = stepInfo.m_blockCoords;
		result.m_previousBlockCoords = previousBlockCoords;
		return result;
	}

	return result;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Rgba8 World::GetGrassColormapColor(IntVec2 const& coords) const
{
	int const COLORMAP_SIZE = 256;

	if (coords.x < 0 || coords.x >= COLORMAP_SIZE)							return Rgba8::WHITE;
	if (coords.y < 0 || coords.y >= COLORMAP_SIZE)							return Rgba8::WHITE;
	if (m_grassColormapPixels.size() != COLORMAP_SIZE * COLORMAP_SIZE)		return Rgba8::WHITE;

	int pixelIndex = coords.x + coords.y * COLORMAP_SIZE;
	return m_grassColormapPixels[pixelIndex];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Rgba8 World::GetFoliageColormapColor(IntVec2 const& coords) const
{
	int const COLORMAP_SIZE = 256;
	
	if (coords.x < 0 || coords.x >= COLORMAP_SIZE)							return Rgba8::WHITE;
	if (coords.y < 0 || coords.y >= COLORMAP_SIZE)							return Rgba8::WHITE;
	if (m_foliageColormapPixels.size() != COLORMAP_SIZE * COLORMAP_SIZE)	return Rgba8::WHITE;

	int pixelIndex = coords.x + coords.y * COLORMAP_SIZE;
	return m_foliageColormapPixels[pixelIndex];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::GetBlockState(IntVec3 const& globalCoords, BlockState& out_blockState) const
{
	BlockIterator blockIterator = GetBlockIteratorAtGlobalCoords(globalCoords);
	Block* block = blockIterator.GetBlock();
	if (!block) return false;

	Chunk* chunk = blockIterator.m_chunk;
	if (!chunk) return false;

	BlockState blockState;
	blockState.m_blockID = block->m_blockID;
	blockState.m_variant = block->m_variant;

	BlockMetadata const* blockMetadata = chunk->GetBlockMetadata(blockIterator.m_index);

	if (blockMetadata)
	{
		blockState.m_hasMetadata = true;
		blockState.m_metadata = *blockMetadata;
	}

	out_blockState = blockState;
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::SetBlockState(IntVec3 const& globalCoords, BlockState const& blockState)
{
	BlockIterator blockIterator = GetBlockIteratorAtGlobalCoords(globalCoords);
	Block* block = blockIterator.GetBlock();
	if (!block) return false;

	Chunk* chunk = blockIterator.m_chunk;
	if (!chunk) return false;

	block->m_blockID = blockState.m_blockID;
	block->m_variant = blockState.m_variant;

	if (blockState.m_hasMetadata)
	{
		BlockMetadata& blockMetadata = chunk->GetOrCreateBlockMetadata(blockIterator.m_index);
		blockMetadata = blockState.m_metadata;
	}
	else
	{
		chunk->RemoveBlockMetadata(blockIterator.m_index);
	}

	UpdateLightingAfterBlockEdit(blockIterator);
	
	return true;
}

Rgba8 World::GetSkyColor() const
{
	unsigned char r = static_cast<unsigned char>(m_worldConstants.SkyColor[0] * 255.f + 0.5f);
	unsigned char g = static_cast<unsigned char>(m_worldConstants.SkyColor[1] * 255.f + 0.5f);
	unsigned char b = static_cast<unsigned char>(m_worldConstants.SkyColor[2] * 255.f + 0.5f);
	unsigned char a = 255;
	return Rgba8(r, g, b, a);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo) const
{
	if (rayForwardNormal.GetLengthSquared() <= 0.000001f)	return false;

	stepInfo.m_blockCoords = Chunk::GetGlobalCoords(rayStart);

	if (rayForwardNormal.x > 0.f)
	{
		stepInfo.m_stepX = 1;
		stepInfo.m_tDeltaX = 1.f / rayForwardNormal.x;
		float nextBoundaryX = (float)(stepInfo.m_blockCoords.x + 1);
		stepInfo.m_tMaxX = (nextBoundaryX - rayStart.x) / rayForwardNormal.x;
	}
	else if (rayForwardNormal.x < 0.f)
	{
		stepInfo.m_stepX = -1;
		stepInfo.m_tDeltaX = 1.f / -rayForwardNormal.x;
		float nextBoundaryX = (float)stepInfo.m_blockCoords.x;
		stepInfo.m_tMaxX = (rayStart.x - nextBoundaryX) / -rayForwardNormal.x;
	}

	if (rayForwardNormal.y > 0.f)
	{
		stepInfo.m_stepY = 1;
		stepInfo.m_tDeltaY = 1.f / rayForwardNormal.y;
		float nextBoundaryY = (float)(stepInfo.m_blockCoords.y + 1);
		stepInfo.m_tMaxY = (nextBoundaryY - rayStart.y) / rayForwardNormal.y;
	}
	else if (rayForwardNormal.y < 0.f)
	{
		stepInfo.m_stepY = -1;
		stepInfo.m_tDeltaY = 1.f / -rayForwardNormal.y;
		float nextBoundaryY = (float)stepInfo.m_blockCoords.y;
		stepInfo.m_tMaxY = (rayStart.y - nextBoundaryY) / -rayForwardNormal.y;
	}

	if (rayForwardNormal.z > 0.f)
	{
		stepInfo.m_stepZ = 1;
		stepInfo.m_tDeltaZ = 1.f / rayForwardNormal.z;
		float nextBoundaryZ = (float)(stepInfo.m_blockCoords.z + 1);
		stepInfo.m_tMaxZ = (nextBoundaryZ - rayStart.z) / rayForwardNormal.z;
	}
	else if (rayForwardNormal.z < 0.f)
	{
		stepInfo.m_stepZ = -1;
		stepInfo.m_tDeltaZ = 1.f / -rayForwardNormal.z;
		float nextBoundaryZ = (float)stepInfo.m_blockCoords.z;
		stepInfo.m_tMaxZ = (rayStart.z - nextBoundaryZ) / -rayForwardNormal.z;
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal) const
{
	if (stepInfo.m_tMaxX <= stepInfo.m_tMaxY && stepInfo.m_tMaxX <= stepInfo.m_tMaxZ)
	{
		stepInfo.m_blockCoords.x += stepInfo.m_stepX;
		outHitT = stepInfo.m_tMaxX;
		stepInfo.m_tMaxX += stepInfo.m_tDeltaX;
		outImpactNormal = Vec3((float)-stepInfo.m_stepX, 0.f, 0.f);
	}
	else if (stepInfo.m_tMaxY <= stepInfo.m_tMaxZ)
	{
		stepInfo.m_blockCoords.y += stepInfo.m_stepY;
		outHitT = stepInfo.m_tMaxY;
		stepInfo.m_tMaxY += stepInfo.m_tDeltaY;
		outImpactNormal = Vec3(0.f, (float)-stepInfo.m_stepY, 0.f);
	}
	else
	{
		stepInfo.m_blockCoords.z += stepInfo.m_stepZ;
		outHitT = stepInfo.m_tMaxZ;
		stepInfo.m_tMaxZ += stepInfo.m_tDeltaZ;
		outImpactNormal = Vec3(0.f, 0.f, (float)-stepInfo.m_stepZ);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::InitializeChunkLighting(Chunk* chunk)
{
	if (!chunk)				return;
	if (!chunk->m_blocks)	return;

	for (int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; blockIndex++)
	{
		Block& block = chunk->m_blocks[blockIndex];

		block.InitializeFlags();
		block.SetIndoorLight(0);
		block.SetOutdoorLight(0);
		block.SetSky(false);
		block.SetLightDirty(false);
	}

	// Seed both sides of each boundary connected to an existing chunk.
	for (int z = 0; z < CHUNK_SIZE_Z; z++)
	{
		for (int y = 0; y < CHUNK_SIZE_Y; y++)
		{
			if (chunk->m_westNeighbor)
			{
				BlockIterator boundary = BlockIterator(chunk, chunk->LocalCoordsToIndex(0, y, z));
				MarkLightingDirtyIfNotOpaque(boundary);
				MarkLightingDirtyIfNotOpaque(boundary.GetWestNeighbor());
			}

			if (chunk->m_eastNeighbor)
			{
				BlockIterator boundary = BlockIterator(chunk, chunk->LocalCoordsToIndex(CHUNK_MAX_X, y, z));
				MarkLightingDirtyIfNotOpaque(boundary);
				MarkLightingDirtyIfNotOpaque(boundary.GetEastNeighbor());
			}
		}

		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			if (chunk->m_southNeighbor)
			{
				BlockIterator boundary = BlockIterator(chunk, chunk->LocalCoordsToIndex(x, 0, z));
				MarkLightingDirtyIfNotOpaque(boundary);
				MarkLightingDirtyIfNotOpaque(boundary.GetSouthNeighbor());
			}

			if (chunk->m_northNeighbor)
			{
				BlockIterator boundary = BlockIterator(chunk, chunk->LocalCoordsToIndex(x, CHUNK_MAX_Y, z));
				MarkLightingDirtyIfNotOpaque(boundary);
				MarkLightingDirtyIfNotOpaque(boundary.GetNorthNeighbor());
			}
		}
	}

	// Flag all sky blocks before checking any horizontal neighbors.
	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			for (int z = CHUNK_MAX_Z; z >= 0; z--)
			{
				Block& block = chunk->m_blocks[chunk->LocalCoordsToIndex(x, y, z)];
				if (block.IsOpaque()) break;

				block.SetSky(true);
			}
		}
	}

	// Initialize direct sunlight and seed adjacent non-sky spaces.
	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			for (int z = CHUNK_MAX_Z; z >= 0; z--)
			{
				BlockIterator blockIterator(chunk, chunk->LocalCoordsToIndex(x, y, z));
				Block* block = blockIterator.GetBlock();
				if (block->IsOpaque()) break;

				block->SetOutdoorLight(MAX_LIGHT_VALUE);

				BlockIterator neighbors[4] = { blockIterator.GetEastNeighbor(), blockIterator.GetWestNeighbor(), blockIterator.GetNorthNeighbor(), blockIterator.GetSouthNeighbor() };

				for (int neighborIndex = 0; neighborIndex < 4; neighborIndex++)
				{
					Block* neighbor = neighbors[neighborIndex].GetBlock();
					if (!neighbor || neighbor->IsOpaque() || neighbor->IsSky())		continue;

					MarkLightingDirty(neighbors[neighborIndex]);
				}
			}
		}
	}

	// Emitters must be processed even when they are opaque.
	for (int blockIndex = 0; blockIndex < BLOCKS_PER_CHUNK; blockIndex++)
	{
		if (chunk->m_blocks[blockIndex].GetLightEmitted() == 0)		continue;

		MarkLightingDirty(BlockIterator(chunk, blockIndex));
	}

	chunk->m_isDirtyChunk = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::ProcessDirtyLighting()
{
	while (!m_lightingIterator.empty())
	{
		BlockIterator blockIterator = m_lightingIterator.front();
		m_lightingIterator.pop_front();

		ProcessNextDirtyLightBlock(blockIterator);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::ProcessNextDirtyLightBlock(BlockIterator& blockIterator)
{
	Block* block = blockIterator.GetBlock();
	if (!block) return;

	block->SetLightDirty(false);

	int indoorLightValue = block->GetLightEmitted();
	int outdoorLightValue = !block->IsOpaque() && block->IsSky() ? MAX_LIGHT_VALUE : 0;

	BlockIterator neighbors[6];
	neighbors[0] = blockIterator.GetEastNeighbor();
	neighbors[1] = blockIterator.GetWestNeighbor();
	neighbors[2] = blockIterator.GetNorthNeighbor();
	neighbors[3] = blockIterator.GetSouthNeighbor();
	neighbors[4] = blockIterator.GetTopNeighbor();
	neighbors[5] = blockIterator.GetBottomNeighbor();

	if (!block->IsOpaque())
	{
		for (int neighborIndex = 0; neighborIndex < 6; ++neighborIndex)
		{
			Block* neighborBlock = neighbors[neighborIndex].GetBlock();
			if (!neighborBlock) continue;

			int neighborIndoorLight		= (int)(neighborBlock->GetIndoorLight()) - 1;
			int neighborOutdoorLight	= (int)(neighborBlock->GetOutdoorLight()) - 1;

			if (neighborIndoorLight > indoorLightValue)		indoorLightValue = neighborIndoorLight;
			if (neighborOutdoorLight > outdoorLightValue)	outdoorLightValue = neighborOutdoorLight;
			
		}
	}

	if (block->GetIndoorLight() == indoorLightValue && block->GetOutdoorLight() == outdoorLightValue) return;

	block->SetIndoorLight(static_cast<uint8_t>(indoorLightValue));
	block->SetOutdoorLight(static_cast<uint8_t>(outdoorLightValue));

	MarkBlockAndNeighborMeshesDirty(blockIterator);

	for (int neighborIndex = 0; neighborIndex < 6; ++neighborIndex)
	{
		MarkLightingDirtyIfNotOpaque(neighbors[neighborIndex]);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::MarkLightingDirty(BlockIterator blockIterator)
{
	Block* block = blockIterator.GetBlock();
	if (!block)						return;
	if (block->IsLightDirty())		return;

	m_lightingIterator.push_back(blockIterator);
	block->SetLightDirty(true);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::UndirtyAllBlocksInChunk(Chunk* chunk)
{
	if (!chunk) return;

	std::deque<BlockIterator>::iterator queueIterator = m_lightingIterator.begin();

	while (queueIterator != m_lightingIterator.end())
	{
		if (queueIterator->m_chunk == chunk)
		{
			Block* block = queueIterator->GetBlock();
			if (block) block->SetLightDirty(false);

			queueIterator = m_lightingIterator.erase(queueIterator);
		}
		else
		{
			queueIterator++;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::MarkLightingDirtyIfNotOpaque(BlockIterator blockIterator)
{
	Block* block = blockIterator.GetBlock();
	if (!block)				return;
	if (block->IsOpaque())	return;

	MarkLightingDirty(blockIterator);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::SetBlockAtGlobalCoords(IntVec3 const& globalCoords, BlockID blockID)
{
	BlockState blockState;
	blockState.m_blockID = blockID;
	blockState.m_variant = 0;
	blockState.m_hasMetadata = false;
	SetBlockState(globalCoords, blockState);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Render_Skybox() const
{
	if (!m_owner)			return;
	if (!m_skyboxTexture)	return;
	if (!m_player)			return;
	
	Vec3 playerCenter = m_player->GetCamera().GetPosition();
	float skyboxSize = 50.f;

	Vec3 mins = playerCenter - Vec3(skyboxSize, skyboxSize, skyboxSize);
	Vec3 maxs = playerCenter + Vec3(skyboxSize, skyboxSize, skyboxSize);

	AABB2 frontUVs	= GetSkyboxTileUVs(0, 1);
	AABB2 rightUVs	= FlipUForSkybox(GetSkyboxTileUVs(1, 1));
	AABB2 backUVs	= GetSkyboxTileUVs(2, 1);
	AABB2 leftUVs	= FlipUForSkybox(GetSkyboxTileUVs(2, 0));
	AABB2 topUVs	= FlipVForSkybox(GetSkyboxTileUVs(1, 0));
	AABB2 bottomUVs = FlipUForSkybox(GetSkyboxTileUVs(0, 0));

	RotatedUVs topRotatedUVs	= GetRotatedUVsFromAABB2(topUVs, 90);
	RotatedUVs bottomRotatedUVs = GetRotatedUVsFromAABB2(bottomUVs, 270);

	std::vector<Vertex> verts;

	g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->BindTexture(m_skyboxTexture);

	// Vertex creation for UVs
	Vec3 frontTopLeft		= Vec3(maxs.x, maxs.y, maxs.z);
	Vec3 frontTopRight		= Vec3(maxs.x, mins.y, maxs.z);
	Vec3 frontBottomRight	= Vec3(maxs.x, mins.y, mins.z);
	Vec3 frontBottomLeft	= Vec3(maxs.x, maxs.y, mins.z);

	Vec3 backTopLeft		= Vec3(mins.x, mins.y, maxs.z);
	Vec3 backTopRight		= Vec3(mins.x, maxs.y, maxs.z);
	Vec3 backBottomRight	= Vec3(mins.x, maxs.y, mins.z);
	Vec3 backBottomLeft		= Vec3(mins.x, mins.y, mins.z);

	AddVertsForQuad3D(verts, frontBottomLeft, frontBottomRight, frontTopRight, frontTopLeft, Rgba8::WHITE, frontUVs);		// Front +X
	AddVertsForQuad3D(verts, backBottomLeft, backBottomRight, backTopRight, backTopLeft, Rgba8::WHITE, backUVs);			// Back -X
	AddVertsForQuad3D(verts, frontBottomLeft, backBottomRight, backTopRight, frontTopLeft, Rgba8::WHITE, leftUVs);			// Left +Y
	AddVertsForQuad3D(verts, backBottomLeft, frontBottomRight, frontTopRight, backTopLeft, Rgba8::WHITE, rightUVs);			// Right -Y
	AddVertsForSkyboxQuad3D(verts, backTopRight, backTopLeft, frontTopRight, frontTopLeft, topRotatedUVs);					// Top +Z
	AddVertsForSkyboxQuad3D(verts, backBottomLeft, backBottomRight, frontBottomLeft, frontBottomRight, bottomRotatedUVs);	// Bottom -Z

	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 World::GetSkyboxTileUVs(int skyBoxTileX, int skyBoxTileY) const
{
	if (!m_owner)	return AABB2();
	if (!m_player)	return AABB2();

	float textureWidth = 3072.f;
	float textureHeight = 2048.f;
	float tileSize = 1024.f;

	float pixelLeft		= (float)skyBoxTileX * tileSize;
	float pixelTop		= (float)skyBoxTileY * tileSize;
	float pixelRight	= pixelLeft + tileSize;
	float pixelBottom	= pixelTop + tileSize;

	float uMin = pixelLeft / textureWidth;
	float uMax = pixelRight / textureWidth;
	float vMin = 1.f - (pixelBottom / textureHeight);
	float vMax = 1.f - (pixelTop / textureHeight);

	Vec2 uvMins = Vec2(uMin, vMin);
	Vec2 uvMaxs = Vec2(uMax, vMax);

	return AABB2(uvMins, uvMaxs);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 World::FlipUForSkybox(AABB2 const& uvs) const
{
	return AABB2(Vec2(uvs.m_maxs.x, uvs.m_mins.y), Vec2(uvs.m_mins.x, uvs.m_maxs.y));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB2 World::FlipVForSkybox(AABB2 const& uvs) const
{
	return AABB2(Vec2(uvs.m_mins.x, uvs.m_maxs.y), Vec2(uvs.m_maxs.x, uvs.m_mins.y));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const
{
	verts.push_back(Vertex(bottomLeft, Rgba8::WHITE, uvs.m_bottomLeft));
	verts.push_back(Vertex(bottomRight, Rgba8::WHITE, uvs.m_bottomRight));
	verts.push_back(Vertex(topRight, Rgba8::WHITE, uvs.m_topRight));

	verts.push_back(Vertex(bottomLeft, Rgba8::WHITE, uvs.m_bottomLeft));
	verts.push_back(Vertex(topRight, Rgba8::WHITE, uvs.m_topRight));
	verts.push_back(Vertex(topLeft, Rgba8::WHITE, uvs.m_topLeft));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
RotatedUVs World::GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const
{
	Vec2 bottomLeft = uvs.m_mins;
	Vec2 topRight = uvs.m_maxs;
	Vec2 bottomRight = Vec2(topRight.x, bottomLeft.y);
	Vec2 topLeft = Vec2(bottomLeft.x, topRight.y);

	int normalizedRotation = rotationDegrees % 360;
	if (normalizedRotation < 0)
	{
		normalizedRotation += 360;
	}

	RotatedUVs rotatedUVs;

	if (normalizedRotation == 0)
	{
		rotatedUVs.m_bottomLeft = bottomLeft;
		rotatedUVs.m_bottomRight = bottomRight;
		rotatedUVs.m_topRight = topRight;
		rotatedUVs.m_topLeft = topLeft;
	}
	else if (normalizedRotation == 90)
	{
		rotatedUVs.m_bottomLeft = bottomRight;
		rotatedUVs.m_bottomRight = topRight;
		rotatedUVs.m_topRight = topLeft;
		rotatedUVs.m_topLeft = bottomLeft;
	}
	else if (normalizedRotation == 180)
	{
		rotatedUVs.m_bottomLeft = topRight;
		rotatedUVs.m_bottomRight = topLeft;
		rotatedUVs.m_topRight = bottomLeft;
		rotatedUVs.m_topLeft = bottomRight;
	}
	else if (normalizedRotation == 270)
	{
		rotatedUVs.m_bottomLeft = topLeft;
		rotatedUVs.m_bottomRight = bottomLeft;
		rotatedUVs.m_topRight = bottomRight;
		rotatedUVs.m_topLeft = topRight;
	}
	else
	{
		// Fallback: unsupported angle, treat as 0 degrees
		rotatedUVs.m_bottomLeft = bottomLeft;
		rotatedUVs.m_bottomRight = bottomRight;
		rotatedUVs.m_topRight = topRight;
		rotatedUVs.m_topLeft = topLeft;
	}

	return rotatedUVs;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::ProcessCompletedChunkJobs()
{
	int jobsProcessedThisFrame = 0;

	while (jobsProcessedThisFrame < MAX_COMPLETED_CHUNK_JOBS_PER_FRAME)
	{
		Job* completedJob = g_engine->m_jobSystem->RetrieveCompletedJob();
		if (!completedJob)	break;

		// Generation
		ChunkGenerationJob* generationJob = dynamic_cast<ChunkGenerationJob*>(completedJob);

		if (generationJob)
		{
			if (m_numGenerationJobsInFlight > 0)
			{
				m_numGenerationJobsInFlight--;
			}

			Chunk* chunk = generationJob->m_chunk;
			if (chunk && chunk->m_state == ChunkState::ACTIVATING_GENERATE_COMPLETE)
			{
				if (m_isShuttingDown)
				{
					m_chunksBeingActivated.erase(chunk->m_chunkCoords);
					chunk->m_state = ChunkState::DECONSTRUCTING;
					delete chunk;
				}
				else
				{
					chunk->m_needsSaving = false;
					ActivateChunk(chunk);
				}
			}

			delete completedJob;
			jobsProcessedThisFrame++;
			continue;
		}

		// Loading Job
		ChunkLoadingJob* loadingJob = dynamic_cast<ChunkLoadingJob*>(completedJob);

		if (loadingJob)
		{
			if (m_numLoadJobsInFlight > 0)
			{
				m_numLoadJobsInFlight--;
			}

			Chunk* chunk = loadingJob->m_chunk;
			if (chunk && chunk->m_state == ChunkState::ACTIVATING_LOAD_COMPLETE)
			{
				if (m_isShuttingDown)
				{
					m_chunksBeingActivated.erase(chunk->m_chunkCoords);
					chunk->m_state = ChunkState::DECONSTRUCTING;
					delete chunk;
				}
				else if (loadingJob->m_loadSucceeded)
				{
					// Successfully loaded from disk.
					chunk->m_needsSaving = false;
					ActivateChunk(chunk);
				}
				else
				{
					// File was missing/corrupt/unreadable.
					// Reuse the same Chunk and fall back to generation.
					chunk->m_state = ChunkState::ACTIVATING_QUEUED_GENERATE;
					m_chunksQueuedForGeneration.push_back(chunk);
				}
			}

			delete completedJob;
			jobsProcessedThisFrame++;
			continue;
		}

		// Saving
		ChunkSavingJob* savingJob = dynamic_cast<ChunkSavingJob*>(completedJob);
		if (savingJob)
		{
			if (m_numSaveJobsInFlight > 0)
			{
				m_numSaveJobsInFlight--;
			}

			Chunk* chunk = savingJob->m_chunk;
			if (chunk && chunk->m_state == ChunkState::DEACTIVATING_SAVE_COMPLETE)
			{
				IntVec2 chunkCoords = chunk->m_chunkCoords;
				m_chunksBeingDeactivated.erase(chunkCoords);
				chunk->m_state = ChunkState::DECONSTRUCTING;
				delete chunk;
			}

			delete completedJob;
			jobsProcessedThisFrame++;
			continue;
		}

		// Unknown Job type
		delete completedJob;
		jobsProcessedThisFrame++;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int World::FindNearestQueuedChunkIndex(std::vector<Chunk*> const& chunks, Vec2 const& playerPositionXY) const
{
	int nearestIndex = -1;
	float nearestDistanceSquared = FLT_MAX;

	for (int index = 0; index < (int)chunks.size(); index++)
	{
		Chunk* chunk = chunks[index];
		if (!chunk)		continue;
		
		Vec3 chunkCenter3D = chunk->m_chunkBounds.GetCenter();
		Vec2 chunkCenterXY = Vec2(chunkCenter3D.x, chunkCenter3D.y);
		float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenterXY);
		if (distanceSquared < nearestDistanceSquared)
		{
			nearestDistanceSquared = distanceSquared;
			nearestIndex = index;
		}
	}

	return nearestIndex;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::SubmitQueuedGenerationJobs(Vec2 const& playerPositionXY)
{
	int jobsSubmittedThisFrame = 0;

	while (m_numGenerationJobsInFlight < MAX_GENERATION_JOBS_IN_FLIGHT && jobsSubmittedThisFrame < MAX_GENERATION_JOBS_SUBMITTED_PER_FRAME)
	{
		if (m_chunksQueuedForGeneration.empty())	break;

		int nearestIndex = FindNearestQueuedChunkIndex(m_chunksQueuedForGeneration, playerPositionXY);
		if (nearestIndex < 0)	break;

		Chunk* chunk = m_chunksQueuedForGeneration[nearestIndex];
		m_chunksQueuedForGeneration.erase(m_chunksQueuedForGeneration.begin() + nearestIndex);
		if (!chunk)		continue;

		ChunkGenerationJob* generationJob = new ChunkGenerationJob(chunk, m_generationSettings);

		g_engine->m_jobSystem->QueueJob(generationJob);

		m_numGenerationJobsInFlight++;
		jobsSubmittedThisFrame++;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::SubmitQueuedLoadJobs(Vec2 const& playerPositionXY)
{
	while (m_numLoadJobsInFlight < MAX_LOAD_JOBS_IN_FLIGHT)
	{
		if (m_chunksQueuedForLoad.empty())	break;

		int nearestIndex = FindNearestQueuedChunkIndex(m_chunksQueuedForLoad, playerPositionXY);
		if (nearestIndex < 0)	break;

		Chunk* chunk = m_chunksQueuedForLoad[nearestIndex];
		m_chunksQueuedForLoad.erase(m_chunksQueuedForLoad.begin() + nearestIndex);
		if (!chunk)		continue;

		ChunkLoadingJob* loadingJob = new ChunkLoadingJob(chunk);
		g_engine->m_jobSystem->QueueJob(loadingJob);
		m_numLoadJobsInFlight++;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::SubmitQueuedSaveJobs()
{
	while (m_numSaveJobsInFlight < MAX_SAVE_JOBS_IN_FLIGHT)
	{
		if (m_chunksQueuedForSave.empty())	break;

		Chunk* chunk = m_chunksQueuedForSave.front();
		m_chunksQueuedForSave.erase(m_chunksQueuedForSave.begin());
		if (!chunk)		continue;

		ChunkSavingJob* savingJob = new ChunkSavingJob(chunk);
		g_engine->m_jobSystem->QueueJob(savingJob);
		m_numSaveJobsInFlight++;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::BuildQueuedChunkMeshes(Vec3 const& cameraPosition)
{
	// Remove entries that no longer need rebuilding.
	for (int index = (int)m_chunkCoordsQueuedForMeshRebuild.size() - 1; index >= 0; index--)
	{
		Chunk* chunk = GetChunkAtCoords(m_chunkCoordsQueuedForMeshRebuild[index]);

		if (!chunk || !chunk->m_isActive || !chunk->m_isDirtyChunk)
		{
			if (chunk) chunk->m_isQueuedForMeshRebuild = false;
			m_chunkCoordsQueuedForMeshRebuild.erase(m_chunkCoordsQueuedForMeshRebuild.begin() + index);
		}
	}

	int meshesBuiltThisFrame = 0;

	while (meshesBuiltThisFrame < MAX_CHUNK_MESH_BUILDS_PER_FRAME)
	{
		int nearestIndex = -1;
		float nearestDistanceSquared = FLT_MAX;

		for (int index = 0; index < (int)m_chunkCoordsQueuedForMeshRebuild.size(); index++)
		{
			Chunk* chunk = GetChunkAtCoords(m_chunkCoordsQueuedForMeshRebuild[index]);
			if (!CanBuildChunkMesh(chunk)) continue;

			Vec3 chunkCenter = chunk->m_chunkBounds.GetCenter();
			Vec3 displacement = chunkCenter - cameraPosition;
			float distanceSquared = displacement.x * displacement.x + displacement.y * displacement.y + displacement.z * displacement.z;

			if (distanceSquared < nearestDistanceSquared)
			{
				nearestDistanceSquared = distanceSquared;
				nearestIndex = index;
			}
		}

		// Remaining chunks are waiting for active neighbors.
		if (nearestIndex < 0) break;

		IntVec2 chunkCoords = m_chunkCoordsQueuedForMeshRebuild[nearestIndex];
		Chunk* chunk = GetChunkAtCoords(chunkCoords);

		m_chunkCoordsQueuedForMeshRebuild.erase(m_chunkCoordsQueuedForMeshRebuild.begin() + nearestIndex);
		chunk->m_isQueuedForMeshRebuild = false;

		chunk->AddVertsForBlocksPerChunk();
		chunk->m_isDirtyChunk = false;
		meshesBuiltThisFrame++;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::RemoveChunkFromMeshRebuildQueue(IntVec2 const& chunkCoords)
{
	for (int index = (int)m_chunkCoordsQueuedForMeshRebuild.size() - 1; index >= 0; index--)
	{
		if (m_chunkCoordsQueuedForMeshRebuild[index] == chunkCoords)
		{
			m_chunkCoordsQueuedForMeshRebuild.erase(m_chunkCoordsQueuedForMeshRebuild.begin() + index);
		}
	}
}

//-------------------------------------------------------------------------
void World::MarkBlockAndNeighborMeshesDirty(BlockIterator const& blockIterator)
{
	Chunk* chunk = blockIterator.m_chunk;
	if (!chunk)									return;

	int index = blockIterator.m_index;
	if (index < 0 || index >= BLOCKS_PER_CHUNK) return;

	chunk->m_isDirtyChunk = true;

	int x = index & CHUNK_MASK_X;
	int y = (index & CHUNK_MASK_Y) >> CHUNK_BITS_X;

	if (x == CHUNK_MAX_X && chunk->m_eastNeighbor != nullptr)		chunk->m_eastNeighbor->m_isDirtyChunk = true;
	if (x == 0 && chunk->m_westNeighbor != nullptr)					chunk->m_westNeighbor->m_isDirtyChunk = true;
	if (y == CHUNK_MAX_Y && chunk->m_northNeighbor != nullptr)		chunk->m_northNeighbor->m_isDirtyChunk = true;
	if (y == 0 && chunk->m_southNeighbor != nullptr)				chunk->m_southNeighbor->m_isDirtyChunk = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::CanBuildChunkMesh(Chunk const* chunk) const
{
	if (!chunk)					return false;
	if (!chunk->m_isActive)		return false;

	Chunk const* chunkHeighbors[4] = { chunk->m_northNeighbor, chunk->m_eastNeighbor, chunk->m_southNeighbor, chunk->m_westNeighbor };

	for (int neighborIndex = 0; neighborIndex < 4; neighborIndex++)
	{
		Chunk const* neighbor = chunkHeighbors[neighborIndex];
		if (!neighbor)				return false;
		if (!neighbor->m_isActive)	return false;
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::DidPlayerEnterNewChunk(Vec2 const& playerPositionXY)
{
	int playerChunkX = (int)floorf(playerPositionXY.x / (float)CHUNK_SIZE_X);
	int playerChunkY = (int)floorf(playerPositionXY.y / (float)CHUNK_SIZE_Y);

	IntVec2 playerChunkCoords = IntVec2(playerChunkX, playerChunkY);

	if (!m_hasQueuedInitialChunks)
	{
		m_lastPlayerChunkCoords = playerChunkCoords;
		m_hasQueuedInitialChunks = true;
		return true;
	}

	if (playerChunkCoords != m_lastPlayerChunkCoords)
	{
		m_lastPlayerChunkCoords = playerChunkCoords;
		return true;
	}

	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::QueueChunksForActivation(Vec2 const& playerPositionXY)
{
	int playerChunkX = (int)floorf(playerPositionXY.x / (float)CHUNK_SIZE_X);
	int playerChunkY = (int)floorf(playerPositionXY.y / (float)CHUNK_SIZE_Y);

	IntVec2 playerChunkCoords = IntVec2(playerChunkX, playerChunkY);
	IntVec2 startCoords = IntVec2(playerChunkCoords.x - CHUNK_ACTIVATION_RADIUS_X, playerChunkCoords.y - CHUNK_ACTIVATION_RADIUS_Y);

	float activationRangeSquared = (float)(CHUNK_ACTIVATION_RANGE * CHUNK_ACTIVATION_RANGE);

	for (int y = 0; y <= 2 * CHUNK_ACTIVATION_RADIUS_Y; y++)
	{
		for (int x = 0; x <= 2 * CHUNK_ACTIVATION_RADIUS_X; x++)
		{
			IntVec2 chunkCoords = IntVec2 (startCoords.x + x, startCoords.y + y);

			if (IsChunkActive(chunkCoords))				continue;
			if (IsChunkBeingActivated(chunkCoords))		continue;
			if (IsChunkBeingDeactivated(chunkCoords))	continue;

			Vec2 chunkCenter = Vec2(chunkCoords.x * CHUNK_SIZE_X + CHUNK_SIZE_X * 0.5f, chunkCoords.y * CHUNK_SIZE_Y + CHUNK_SIZE_Y * 0.5f);

			float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenter);
			if (distanceSquared > activationRangeSquared)	continue;

			int totalChunksBeingActivated = (int)m_activeChunks.size() + (int)m_chunksBeingActivated.size();
			if (totalChunksBeingActivated >= MAX_ACTIVE_CHUNKS)		return;
			
			Chunk* chunk = new Chunk(this, chunkCoords);
			chunk->m_state = ChunkState::CONSTRUCTING;
			chunk->m_isActive = false;
			chunk->m_isDirtyChunk = false;
			chunk->m_needsSaving = false;

			m_chunksBeingActivated[chunkCoords] = chunk;

			if (!m_forceGenerateChunks && chunk->DoesChunkFileExist())
			{
				chunk->m_state = ChunkState::ACTIVATING_QUEUED_LOAD;
				m_chunksQueuedForLoad.push_back(chunk);
			}
			else
			{
				chunk->m_state = ChunkState::ACTIVATING_QUEUED_GENERATE;
				m_chunksQueuedForGeneration.push_back(chunk);
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::RemoveFarQueuedActivationChunks(Vec2 const& playerPositionXY)
{
	float activationRangeSquared = (float)(CHUNK_ACTIVATION_RANGE * CHUNK_ACTIVATION_RANGE);

	// Generation queue
	for (int index = (int)m_chunksQueuedForGeneration.size() - 1; index >= 0; index--)
	{
		Chunk* chunk = m_chunksQueuedForGeneration[index];
		if (!chunk)
		{
			m_chunksQueuedForGeneration.erase(m_chunksQueuedForGeneration.begin() + index);
			continue;
		}

		Vec3 center3D = chunk->m_chunkBounds.GetCenter();
		Vec2 centerXY = Vec2(center3D.x, center3D.y);

		float distanceSquared = GetDistanceSquared2D(playerPositionXY, centerXY);
		if (distanceSquared <= activationRangeSquared)		continue;
		
		IntVec2 chunkCoords = chunk->m_chunkCoords;
		m_chunksQueuedForGeneration.erase(m_chunksQueuedForGeneration.begin() + index);
		m_chunksBeingActivated.erase(chunkCoords);
		chunk->m_state = ChunkState::DECONSTRUCTING;
		delete chunk;
	}

	// Load queue
	for (int index = (int)m_chunksQueuedForLoad.size() - 1; index >= 0; index--)
	{
		Chunk* chunk = m_chunksQueuedForLoad[index];
		if (!chunk)
		{
			m_chunksQueuedForLoad.erase(m_chunksQueuedForLoad.begin() + index);
			continue;
		}

		Vec3 center3D = chunk->m_chunkBounds.GetCenter();
		Vec2 centerXY = Vec2(center3D.x, center3D.y);

		float distanceSquared = GetDistanceSquared2D(playerPositionXY, centerXY);
		if (distanceSquared <= activationRangeSquared)		continue;

		IntVec2 chunkCoords = chunk->m_chunkCoords;

		m_chunksQueuedForLoad.erase(m_chunksQueuedForLoad.begin() + index);
		m_chunksBeingActivated.erase(chunkCoords);

		chunk->m_state = ChunkState::DECONSTRUCTING;

		delete chunk;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::QueueDirtyChunksForMeshRebuild(Vec2 const& playerPositionXY)
{
	float deactivationRangeSquared = (float)(CHUNK_DEACTIVATION_RANGE * CHUNK_DEACTIVATION_RANGE);

	for (std::pair<IntVec2 const, Chunk*> const& chunkPair : m_activeChunks)
	{
		Chunk* chunk = chunkPair.second;

		if (!chunk)								continue;
		if (!chunk->m_isDirtyChunk)				continue;
		if (chunk->m_isQueuedForMeshRebuild)	continue;

		Vec3 chunkCenter3D = chunk->m_chunkBounds.GetCenter();
		Vec2 chunkCenterXY(chunkCenter3D.x, chunkCenter3D.y);
		float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenterXY);
		if (distanceSquared > deactivationRangeSquared)		continue;

		m_chunkCoordsQueuedForMeshRebuild.push_back(chunk->m_chunkCoords);
		chunk->m_isQueuedForMeshRebuild = true;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::RemoveFarQueuedMeshRebuilds(Vec2 const& playerPositionXY)
{
	float deactivationRangeSquared = (float)(CHUNK_DEACTIVATION_RANGE * CHUNK_DEACTIVATION_RANGE);

	for (int index = (int)m_chunkCoordsQueuedForMeshRebuild.size() - 1; index >= 0; index--)
	{
		IntVec2 chunkCoords = m_chunkCoordsQueuedForMeshRebuild[index];

		Chunk* chunk = GetChunkAtCoords(chunkCoords);

		if (!chunk)
		{
			m_chunkCoordsQueuedForMeshRebuild.erase(m_chunkCoordsQueuedForMeshRebuild.begin() + index);
			continue;
		}

		Vec3 center3D = chunk->m_chunkBounds.GetCenter();
		Vec2 chunkCenter = Vec2(center3D.x, center3D.y);
		float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenter);

		if (distanceSquared > deactivationRangeSquared)
		{
			m_chunkCoordsQueuedForMeshRebuild.erase( m_chunkCoordsQueuedForMeshRebuild.begin() + index);
			chunk->m_isQueuedForMeshRebuild = false;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::IsChunkBeingActivated(IntVec2 const& chunkCoords) const
{
	return m_chunksBeingActivated.find(chunkCoords) != m_chunksBeingActivated.end();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool World::IsChunkBeingDeactivated(IntVec2 const& chunkCoords) const
{
	return m_chunksBeingDeactivated.find(chunkCoords) != m_chunksBeingDeactivated.end();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::ActivateChunk(Chunk* chunk)
{
	if (!chunk)	return;
	IntVec2 chunkCoords = chunk->m_chunkCoords;

	m_chunksBeingActivated.erase(chunkCoords);
	m_activeChunks[chunkCoords] = chunk;

	chunk->m_isActive = true;
	chunk->m_isDirtyChunk = true;

	HookChunkNeighbors(chunk);

	chunk->m_state = ChunkState::ACTIVE;
	InitializeChunkLighting(chunk);
}