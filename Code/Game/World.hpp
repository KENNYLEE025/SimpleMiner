#pragma once

#include "Game/Chunk.hpp"
#include "Game/Game.hpp"

#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/Texture.hpp"

#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Game;
class Chunk;

constexpr int CHUNK_ACTIVATION_RANGE = 320;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class World
{
public:
	World(Game* owner);
	~World();
	
	void Update(float deltaSeconds);
	void Render() const;
	
public:
	Game* m_owner;
	std::vector<Chunk*> m_activeChunks;

	Texture* m_texture = nullptr;
	SpriteSheet* m_spriteSheet = nullptr;
};