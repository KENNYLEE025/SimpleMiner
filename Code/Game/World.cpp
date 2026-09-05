#include "Game/World.hpp"

#include "Game/BlockIterator.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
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

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
World::~World()
{
	for (std::pair<IntVec2 const, Chunk*> const& chunkIndex : m_activeChunks)
	{
		delete chunkIndex.second;
	}

	m_activeChunks.clear();

	delete m_spriteSheet;
	m_spriteSheet = nullptr;

	m_texture = nullptr;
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
	Chunk* nearestDirtyChunk	= nullptr;
	float minDistanceSquared	= FLT_MAX;
	Vec2 playerPositionXY			= Vec2(m_player->m_position.x, m_player->m_position.y);

	//TODO 
	for (std::pair<IntVec2 const, Chunk*> const& chunkIndex : m_activeChunks)
	{
		Chunk* chunk = chunkIndex.second;
		if (!chunk) continue;
		if (!chunk->m_isDirtyChunk) continue;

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

	// TODO: Implement chunk saving

	delete chunk;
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

			if (IsChunkActive(currentCoords))	continue;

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
	newChunk->m_isActive = true;
	newChunk->m_isDirtyChunk = true;
	newChunk->m_canSaveChunk = false;

	m_activeChunks[nearestChunkCoords] = newChunk;	
	HookChunkNeighbors(newChunk);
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