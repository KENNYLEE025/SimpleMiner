#include "Game/World.hpp"

#include "Game/BlockIterator.hpp"
#include "Game/ChunkGenerationJob.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
World::World(Game* owner, Player* player, unsigned int seed)
	: m_owner(owner)
	, m_player(player)
{
	m_texture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/MCSpriteSheets.png");
	m_spriteSheet = new SpriteSheet(*m_texture, IntVec2(30, 20));

	m_seed = seed;

	InitializeSkybox();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
World::~World()
{
	DeactivateAllChunks();

	delete m_spriteSheet;
	m_spriteSheet = nullptr;

	m_texture = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::InitializeSkybox()
{
	m_skyboxTexture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/GalaxySkybox.png");
	GUARANTEE_RECOVERABLE(m_skyboxTexture, "Unable to load skybox texture, defaulting to default solid color sky");

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::AddChunks_Legacy()
{
	// m_activeChunks.push_back(new Chunk(this, IntVec2(0, 0)));
	// m_activeChunks.push_back(new Chunk(this, IntVec2(2, 0)));
	// m_activeChunks.push_back(new Chunk(this, IntVec2(2, 1)));
	// m_activeChunks.push_back(new Chunk(this, IntVec2(2, -1)));
	// 
	// m_activeChunks.push_back(new Chunk(this, IntVec2(1, 0)));
	// m_activeChunks.push_back(new Chunk(this, IntVec2(1, 1)));
	// m_activeChunks.push_back(new Chunk(this, IntVec2(0, 1)));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	ProcessCompletedChunkJobs();

	Vec2 playerPositionXY = Vec2(m_player->m_position.x, m_player->m_position.y);

	// Dirty Chunk check
	Chunk* dirtyChunk = FindDirtyChunk();

	if (dirtyChunk)
	{
		dirtyChunk->AddVertsForBlocksPerChunk_Default();
		dirtyChunk->m_isDirtyChunk = false;
		return;
	}

	// Activation Chunk check
	if ((int)m_activeChunks.size() < MAX_ACTIVE_CHUNKS)
	{
		Chunk* newChunk = CreateAndGetNewChunkNearPlayer(playerPositionXY);
		if (newChunk)	return;
	}

	// Deactivate Furthest Chunk
	Chunk* farthestChunk = FindFarthestChunk();
	if (farthestChunk)
	{
		DeactivateChunk(farthestChunk);
		return;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::Render() const
{
	Render_Skybox();
	for (std::pair<IntVec2 const, Chunk*> const& chunkIndex : m_activeChunks)
	{
		Chunk* chunk = chunkIndex.second;

		if (!chunk)	continue;

		chunk->Render();
	}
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

	if (playerChunk && playerChunk->m_isDirtyChunk)
	{
		return playerChunk;
	}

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

	if (!block) return blockInfo;

	BlockID blockID = (BlockID)block->m_blockData;
	BlockDefinition* blockDefinition = nullptr;
	
	if (m_owner->m_isThesis)
	{
		blockDefinition = BlockDefinition::GetByID(blockID);
	}
	else
	{
		blockDefinition = GetBlockByName(blockID);
	}

	if (!blockDefinition)	return blockInfo;

	blockInfo.m_isValid = true;
	blockInfo.m_worldCoords = globalCoords;
	blockInfo.m_blockID = blockID;
	blockInfo.m_blockName = blockDefinition->m_name;
	blockInfo.m_isSolid = blockDefinition->m_isSolid;
	blockInfo.m_isOpaque = blockDefinition->m_isOpaque;
	blockInfo.m_isVisible = blockDefinition->m_isVisible;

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

	IntVec2 chunkCoords = chunk->m_chunkCoords;
	UnhookChunkNeighbors(chunk);
	m_activeChunks.erase(chunkCoords);

	if (chunk->m_needsSaving)
	{
		chunk->SaveChunkToFile();
	}

	delete chunk;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void World::DeactivateAllChunks()
//--------------------------------------------------------------------------------------------------------------------------------------------------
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
Chunk* World::CreateAndGetNewChunkNearPlayer(Vec2 const& playerPositionXY)
{
	

	int playerChunkX = (int)floorf(playerPositionXY.x / (float)CHUNK_SIZE_X);
	int playerChunkY = (int)floorf(playerPositionXY.y / (float)CHUNK_SIZE_Y);

	IntVec2 playerChunkCoords = IntVec2(playerChunkX, playerChunkY);

	IntVec2 startCoords = IntVec2(playerChunkCoords.x - CHUNK_ACTIVATION_RADIUS_X, playerChunkCoords.y - CHUNK_ACTIVATION_RADIUS_Y);

	IntVec2 nearestChunkCoords;
	float minimumDistanceSquared = FLT_MAX;
	float activationRangeSquared = (float)(CHUNK_ACTIVATION_RANGE * CHUNK_ACTIVATION_RANGE);

	for (int y = 0; y <= 2 * CHUNK_ACTIVATION_RADIUS_Y; y++)
	{
		for (int x = 0; x <= 2 * CHUNK_ACTIVATION_RADIUS_X; x++)
		{
			IntVec2 currentCoords = IntVec2(startCoords.x + x, startCoords.y + y);

			if (IsChunkActive(currentCoords))				continue;
			if (IsChunkQueuedForActivation(currentCoords))	continue;

			Vec2 chunkCenter = Vec2(currentCoords.x * CHUNK_SIZE_X + CHUNK_SIZE_X * 0.5f, currentCoords.y * CHUNK_SIZE_Y + CHUNK_SIZE_Y * 0.5f);
			float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenter);

			if (distanceSquared > activationRangeSquared)	continue;

			if (distanceSquared < minimumDistanceSquared)
			{
				minimumDistanceSquared = distanceSquared;
				nearestChunkCoords = currentCoords;
			}
		}
	}

	if (minimumDistanceSquared == FLT_MAX)	return nullptr;

	Chunk* newChunk = new Chunk(this, nearestChunkCoords);
	if (!newChunk->LoadChunkFromFile())
	{
		newChunk->GenerateBlocks();
	}
	
	newChunk->m_state = ChunkState::CONSTRUCTING;
	newChunk->m_isActive = true;
	newChunk->m_isDirtyChunk = true;
	newChunk->m_needsSaving = false;

	m_activeChunks[nearestChunkCoords] = newChunk;	

	newChunk->m_state = ChunkState::ACTIVATING_QUEUED_GENERATE;

	ChunkGenerationJob* generationJob = new ChunkGenerationJob(newChunk);
	g_engine->m_jobSystem->QueueJob(generationJob);
	return newChunk;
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
		chunk->m_northNeighbor->m_isDirtyChunk = true;
		chunk->m_northNeighbor = nullptr;
	}
	if (chunk->m_eastNeighbor)
	{
		chunk->m_eastNeighbor->m_westNeighbor = nullptr;
		chunk->m_eastNeighbor->m_isDirtyChunk = true;
		chunk->m_eastNeighbor = nullptr;
	}
	if (chunk->m_southNeighbor)
	{
		chunk->m_southNeighbor->m_northNeighbor = nullptr;
		chunk->m_southNeighbor->m_isDirtyChunk = true;
		chunk->m_southNeighbor = nullptr;
	}
	if (chunk->m_westNeighbor)
	{
		chunk->m_westNeighbor->m_eastNeighbor = nullptr;
		chunk->m_westNeighbor->m_isDirtyChunk = true;
		chunk->m_westNeighbor = nullptr;
	}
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

	if (startingBlock && startingBlock->m_blockData != AIR)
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

		if (!block || block->m_blockData == AIR)	continue;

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
BlockDefinition* World::GetBlockByName(BlockID blockID) const
{
	switch (blockID)
	{
		case STONE:						return BlockDefinition::GetByName("Stone");
		case GRASS_BLOCK:				return BlockDefinition::GetByName("Grass");
		case DIRT:						return BlockDefinition::GetByName("Dirt");
		case COBBLESTONE:				return BlockDefinition::GetByName("Cobblestone");
		case BEDROCK:					return BlockDefinition::GetByName("Bedrock");
		case WATER:						return BlockDefinition::GetByName("Water");
		case LAVA:						return BlockDefinition::GetByName("Lava");
		case SAND:						return BlockDefinition::GetByName("Sand");
		case GOLD_ORE:					return BlockDefinition::GetByName("Gold");
		case IRON_ORE:					return BlockDefinition::GetByName("Iron");
		case COAL_ORE:					return BlockDefinition::GetByName("Coal");
		case OBSIDIAN:					return BlockDefinition::GetByName("Obsidian");
		case DIAMOND_ORE:				return BlockDefinition::GetByName("Diamond");
		case ICE:						return BlockDefinition::GetByName("Ice");
		case GLOWSTONE:					return BlockDefinition::GetByName("Glowstone");
		case CHISELED_STONE_BRICKS:		return BlockDefinition::GetByName("ChiseledBrick");
		default:						return nullptr;
	}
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

	AABB2 frontUVs = GetSkyboxTileUVs(0, 1);
	AABB2 rightUVs = FlipUForSkybox(GetSkyboxTileUVs(1, 1));
	AABB2 backUVs = GetSkyboxTileUVs(2, 1);
	AABB2 leftUVs = FlipUForSkybox(GetSkyboxTileUVs(2, 0));
	AABB2 topUVs = FlipVForSkybox(GetSkyboxTileUVs(1, 0));
	AABB2 bottomUVs = FlipUForSkybox(GetSkyboxTileUVs(0, 0));

	RotatedUVs topRotatedUVs = GetRotatedUVsFromAABB2(topUVs, 90);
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
	Job* completedJob = g_engine->m_jobSystem->RetrieveCompletedJob();
	if (!completedJob)	return;

	ChunkGenerationJob* generationJob = dynamic_cast<ChunkGenerationJob*>(completedJob);
	if (generationJob)
	{
		Chunk* chunk = generationJob->m_chunk;

		if (chunk &&
			chunk->m_state == ChunkState::ACTIVATING_GENERATE_COMPLETE)
		{
			IntVec2 chunkCoords = chunk->m_chunkCoords;

			m_chunksBeingActivated.erase(chunkCoords);

			m_activeChunks[chunkCoords] = chunk;

			chunk->m_isActive = true;
			chunk->m_isDirtyChunk = true;
			chunk->m_needsSaving = false;

			HookChunkNeighbors(chunk);

			chunk->m_state = ChunkState::ACTIVE;
		}
	}
	delete completedJob;
}

bool World::IsChunkQueuedForActivation(IntVec2 const& chunkCoords) const
{
	return m_chunksBeingActivated.find(chunkCoords) != m_chunksBeingActivated.end();
}
