#pragma once

#include "Game/Chunk.hpp"
#include "Game/Game.hpp"
#include "Game/Player.hpp"

#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/Texture.hpp"

#include <vector>

constexpr unsigned int	GAME_SEED = 0u;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Game;
class Chunk;
class Player;
//--------------------------------------------------------------------------------------------------------------------------------------------------
class World
{
public:
	World(Game* owner, Player* player, unsigned int seed = GAME_SEED);
	~World();
	
	void Update(float deltaSeconds);
	void Render() const;
	
public:
	Game* m_owner = nullptr;
	Player* m_player = nullptr;
	std::vector<Chunk*> m_activeChunks;

	Texture* m_texture = nullptr;
	SpriteSheet* m_spriteSheet = nullptr;

	unsigned int m_seed = 0;
};