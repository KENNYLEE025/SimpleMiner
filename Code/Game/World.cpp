#include "Game/World.hpp"

#include "Game/BlockIterator.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Math/IntVec2.hpp"

World::World(Game* owner, Player* player, unsigned int seed)
	: m_owner(owner)
	, m_player(player)
{
	m_texture = g_engine->m_renderer->CreateOrGetTextureFromFile("Data/Images/MCSpriteSheets.png");
	m_spriteSheet = new SpriteSheet(*m_texture, IntVec2(30, 20));

	m_seed = seed;
	m_activeChunks.push_back(new Chunk(this, IntVec2(0,  0)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(2,  0)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(2,  1)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(2, -1)));
	
	m_activeChunks.push_back(new Chunk(this, IntVec2(1,  0)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(1,  1)));
	m_activeChunks.push_back(new Chunk(this, IntVec2(0,  1)));

	BlockIterator iterator = BlockIterator(m_activeChunks[0], 25);
 	BlockIterator neighbor = iterator.GetNorthNeighbor();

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

void World::Update(float deltaSeconds)
{
	for (Chunk* chunk : m_activeChunks)
	{
		chunk->Update(deltaSeconds);
	}
}

void World::Render() const
{
	for (Chunk* chunk : m_activeChunks)
	{
		chunk->Render();
	}
}
