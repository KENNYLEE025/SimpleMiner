#include "Game/World.hpp"

#include "Game/BlockIterator.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/MathUtils.hpp"

World::World(Game* owner, Player* player, unsigned int seed)
	: m_owner(owner)
	, m_player(player)
{
	m_texture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/MCSpriteSheets.png");
	m_spriteSheet = new SpriteSheet(*m_texture, IntVec2(30, 20));

	m_seed = seed;

}

World::~World()
{
	for (Chunk* chunk : m_activeChunks)
	{
		delete chunk;
		chunk = nullptr;
	}
	m_activeChunks.clear();

	delete m_spriteSheet;
	m_spriteSheet = nullptr;

	m_texture = nullptr;
}

void World::AddChunks_Legacy()
{
	m_activeChunks.push_back(new Chunk(this, IntVec2(0, 0)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(2, 0)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(2, 1)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(2, -1)));

	m_activeChunks.push_back(new Chunk(this, IntVec2(1, 0)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(1, 1)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(0, 1)));
}

void World::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	Vec2 playerPositionXY = Vec2(m_player->m_position.x, m_player->m_position.y);

	Chunk* newChunk = CreateAndGetNewChunkNearPlayer(playerPositionXY);

	if (!newChunk)
	{
		Chunk* farthestChunk = FindFarthestChunk();

		if (farthestChunk)
		{
			DeactivateChunk(farthestChunk);
		}
	}

	Chunk* dirtyChunk = FindDirtyChunk();

	if (dirtyChunk)
	{
		dirtyChunk->AddVertsForBlocksPerChunk_Default();
		dirtyChunk->m_isDirtyChunk = false;
	}
}

void World::Render() const
{
	for (Chunk* chunk : m_activeChunks)
	{
		chunk->Render();
	}
}

Chunk* World::FindDirtyChunk()
{
	Chunk* nearestDirtyChunk	= nullptr;
	float minDistanceSquared	= FLT_MAX;
	Vec2 cameraPosition			= Vec2(m_player->m_position.x, m_player->m_position.y);

	for (Chunk* chunk : m_activeChunks)
	{
		if (!chunk) continue;
		if (!chunk->m_isDirtyChunk) continue;

		Vec3 center = chunk->m_chunkBounds.GetCenter();
		float distanceSquared = GetDistanceSquared2D(cameraPosition, Vec2(center.x, center.y));

		if (distanceSquared < minDistanceSquared)
		{
			minDistanceSquared = distanceSquared;
			nearestDirtyChunk = chunk;
		}
	}

	return nearestDirtyChunk;
}

Chunk* World::FindFarthestChunk()
{
	Chunk* farthestChunk = nullptr;
	float maximumDistanceSquared = 0.f;

	Vec2 playerPositionXY = Vec2(m_player->m_position.x, m_player->m_position.y);
	float deactivationRangeSquared = (float)(CHUNK_DEACTIVATION_RANGE * CHUNK_DEACTIVATION_RANGE);

	for (Chunk* chunk : m_activeChunks)
	{
		if (!chunk)
		{
			continue;
		}

		Vec3 chunkCenter3D = chunk->m_chunkBounds.GetCenter();
		Vec2 chunkCenter = Vec2(chunkCenter3D.x, chunkCenter3D.y);

		float distanceSquared = GetDistanceSquared2D(playerPositionXY, chunkCenter);

		if (distanceSquared <= deactivationRangeSquared)
		{
			continue;
		}

		if (distanceSquared > maximumDistanceSquared)
		{
			maximumDistanceSquared = distanceSquared;
			farthestChunk = chunk;
		}
	}

	return farthestChunk;
}

Chunk* World::GetChunkAtCoords(IntVec2 const& chunkCoords) const
{
	for (Chunk* chunk : m_activeChunks)
	{
		if (!chunk)	continue;
		if (chunk->m_chunkCoords == chunkCoords)	return chunk;
		
	}

	return nullptr;
}

bool World::IsChunkActive(IntVec2 const& chunkCoords) const
{
	return GetChunkAtCoords(chunkCoords) != nullptr;
}

void World::DeactivateChunk(Chunk* chunk)
{
	if (!chunk)
	{
		return;
	}

	IntVec2 chunkCoords = chunk->m_chunkCoords;

	for (int chunkIndex = 0; chunkIndex < (int)m_activeChunks.size(); chunkIndex++)
	{
		if (m_activeChunks[chunkIndex] != chunk)
		{
			continue;
		}

		delete m_activeChunks[chunkIndex];
		m_activeChunks.erase(m_activeChunks.begin() + chunkIndex);

		MarkNeighborChunksDirty(chunkCoords);
		return;
	}
}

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

	m_activeChunks.push_back(newChunk);
	MarkNeighborChunksDirty(nearestChunkCoords);
	return newChunk;
}

void World::MarkNeighborChunksDirty(IntVec2 const& chunkCoords)
{
	IntVec2 eastCoords = chunkCoords + IntVec2(1, 0);
	IntVec2 westCoords = chunkCoords + IntVec2(-1, 0);
	IntVec2 northCoords = chunkCoords + IntVec2(0, 1);
	IntVec2 southCoords = chunkCoords + IntVec2(0, -1);

	Chunk* eastChunk = GetChunkAtCoords(eastCoords);
	Chunk* westChunk = GetChunkAtCoords(westCoords);
	Chunk* northChunk = GetChunkAtCoords(northCoords);
	Chunk* southChunk = GetChunkAtCoords(southCoords);

	if (eastChunk)
	{
		eastChunk->m_isDirtyChunk = true;
	}

	if (westChunk)
	{
		westChunk->m_isDirtyChunk = true;
	}

	if (northChunk)
	{
		northChunk->m_isDirtyChunk = true;
	}

	if (southChunk)
	{
		southChunk->m_isDirtyChunk = true;
	}
}