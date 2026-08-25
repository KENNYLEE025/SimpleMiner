#include "Game/World.hpp"

#include "Engine/Math/IntVec2.hpp"

World::World()
{
	m_activeChunks.push_back(new Chunk(IntVec2(0,  0)));
	m_activeChunks.push_back(new Chunk(IntVec2(2,  0)));
	m_activeChunks.push_back(new Chunk(IntVec2(2,  1)));
	m_activeChunks.push_back(new Chunk(IntVec2(2, -1)));
}

void World::Update(float deltaSeconds)
{

}

void World::Render() const
{
	for (Chunk* chunk : m_activeChunks)
	{
		chunk->Render();
	}
}