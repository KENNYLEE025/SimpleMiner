#pragma once

#include "Game/Chunk.hpp"
#include "Game/Game.hpp"
#include "Game/Player.hpp"

#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/Texture.hpp"

#include <map>

constexpr unsigned int	GAME_SEED = 0u;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Game;
class Chunk;
class Player;

enum WorldGenerationType
{
	WORLD_DEFUALT,
	WORLD_SUPERFLAT
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class World
{
public:
	World(Game* owner, Player* player, unsigned int seed = GAME_SEED);
	~World();

	void AddChunks_Legacy();
	
	void Update(float deltaSeconds);
	void Render() const;
	
	Chunk* CreateAndGetNewChunkNearPlayer(Vec2 const& playerPositionXY);


	void HookChunkNeighbors(Chunk* chunk);
	void UnhookChunkNeighbors(Chunk* chunk);

	Chunk* FindDirtyChunk();
	Chunk* FindFarthestChunk();
	Chunk* GetChunkAtCoords(IntVec2 const& chunkCoords) const;

	bool IsChunkActive(IntVec2 const& chunkCoords) const;

	void DeactivateChunk(Chunk* chunk);

public:
	Game* m_owner = nullptr;
	Player* m_player = nullptr;
	std::map<IntVec2, Chunk*> m_activeChunks;
	WorldGenerationType m_worldGenerationType = WORLD_DEFUALT;

	Texture* m_texture = nullptr;
	SpriteSheet* m_spriteSheet = nullptr;

	unsigned int m_seed = GAME_SEED;
};