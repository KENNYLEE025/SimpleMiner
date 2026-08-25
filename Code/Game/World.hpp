#pragma once

#include "Game/Game.hpp"

#include <vector>

class World
{
public:
	World();
	~World();
	
	void Update(float deltaSeconds);
	void Render() const;
	
public:
	std::vector<Chunk*> m_activeChunks;
};