#pragma once

#include "Game/BlockRaycastResult.hpp"
#include "Game/Chunk.hpp"
#include "Game/Player.hpp"

#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/Texture.hpp"

#include <map>

constexpr unsigned int	GAME_SEED = 0u;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Game;
class Chunk;
class BlockIterator;
class Player;

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum WorldGenerationType
{
	WORLD_DEFUALT,
	WORLD_SUPERFLAT
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct VoxelRaycastStepInfo
{
	IntVec3 m_blockCoords = IntVec3::ZERO;

	int m_stepX = 0;
	int m_stepY = 0;
	int m_stepZ = 0;

	float m_tMaxX = FLT_MAX;
	float m_tMaxY = FLT_MAX;
	float m_tMaxZ = FLT_MAX;

	float m_tDeltaX = FLT_MAX;
	float m_tDeltaY = FLT_MAX;
	float m_tDeltaZ = FLT_MAX;
};

struct BlockInfo
{
	bool m_isValid = false;

	IntVec3 m_worldCoords = IntVec3::ZERO;
	BlockID m_blockID = AIR;

	std::string m_blockName = "";

	bool m_isSolid   = false;
	bool m_isOpaque  = false;
	bool m_isVisible = false;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class World
{
public:
	World(Game* owner, Player* player, unsigned int seed = GAME_SEED);
	~World();
	
	// Legacy Functions (used in older assignments)
	void AddChunks_Legacy();
	
	void Update(float deltaSeconds);
	void Render() const;
	
	// Chunk Management Functions
	void	HookChunkNeighbors(Chunk* chunk);
	void	UnhookChunkNeighbors(Chunk* chunk);
	bool	IsChunkActive(IntVec2 const& chunkCoords) const;
	void	DeactivateChunk(Chunk* chunk);
	Chunk*  CreateAndGetNewChunkNearPlayer(Vec2 const& playerPositionXY);
	Chunk*  FindDirtyChunk();
	Chunk*  FindFarthestChunk();
	Chunk*  GetChunkAtCoords(IntVec2 const& chunkCoords) const;

	// Block Extraction Helper Functions
	BlockInfo GetBlockAtLocalCoords(IntVec3 const& globalCoords) const;

	// Raycast Utilities
	BlockRaycastResult RaycastVsBlocks(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;
	bool	InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo) const;
	void	PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal) const;

	// Block Iterator Helper Functions
	BlockIterator GetBlockIteratorAtGlobalCoords(IntVec3 const& globalCoords) const;

public:
	unsigned int				m_seed = GAME_SEED;

	Game*						m_owner = nullptr;
	Player*						m_player = nullptr;
	std::map<IntVec2, Chunk*>	m_activeChunks;
	WorldGenerationType			m_worldGenerationType = WORLD_DEFUALT;

	Texture*					m_texture = nullptr;
	SpriteSheet*				m_spriteSheet = nullptr;
};