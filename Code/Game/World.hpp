#pragma once

#include "Game/BlockRaycastResult.hpp"
#include "Game/VoxelRaycastUtils.hpp"
#include "Game/Chunk.hpp"
#include "Game/Player.hpp"

#include "Engine/Core/Vertex.hpp"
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

//----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------
// Skybox
struct RotatedUVs
{
	Vec2 m_bottomLeft;
	Vec2 m_bottomRight;
	Vec2 m_topRight;
	Vec2 m_topLeft;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BlockInfo
{
	bool m_isValid = false;

	IntVec3 m_worldCoords = IntVec3::ZERO;
	BlockID m_blockID = AIR;

	std::string m_blockName;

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
	
	// Initialization Functions
	void				InitializeSkybox();

	// Legacy Functions (used in older assignments)
	void				AddChunks_Legacy();
	
	// Update and Render Functions
	void				Update(float deltaSeconds);
	
	void				Render() const;
	void				Render_Skybox() const;
	
	// Chunk Management Functions
	void				HookChunkNeighbors(Chunk* chunk);
	void				UnhookChunkNeighbors(Chunk* chunk);
	bool				IsChunkActive(IntVec2 const& chunkCoords) const;
	void				DeactivateChunk(Chunk* chunk);
	void				DeactivateAllChunks();
	Chunk*				CreateAndGetNewChunkNearPlayer(Vec2 const& playerPositionXY);
	Chunk*				FindDirtyChunk();
	Chunk*				FindFarthestChunk();
	Chunk*				GetChunkAtCoords(IntVec2 const& chunkCoords) const;

	// Block Extraction Helper Functions
	BlockInfo			GetBlockAtLocalCoords(IntVec3 const& globalCoords) const;

	// Raycast Utilities
	BlockRaycastResult	RaycastVsBlocks(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;
	bool				InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo) const;
	void				PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal) const;

	// Block Iterator Helper Functions
	BlockIterator		GetBlockIteratorAtGlobalCoords(IntVec3 const& globalCoords) const;
	BlockDefinition*	GetBlockByName(BlockID blockID) const;


private:
	// Sky-box functions
	AABB2				GetSkyboxTileUVs(int skyBoxTileX, int skyBoxTileY) const;
	AABB2				FlipUForSkybox(AABB2 const& uvs) const;
	AABB2				FlipVForSkybox(AABB2 const& uvs) const;
	void				AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const;
	RotatedUVs			GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const;

	// Thread and Job System Related Helper Functions
	void				ProcessCompletedChunkJobs();
	bool				IsChunkQueuedForActivation(IntVec2 const& chunkCoords) const;

public:
	unsigned int				m_seed = GAME_SEED;

	Game*						m_owner = nullptr;
	Player*						m_player = nullptr;
	
	std::map<IntVec2, Chunk*>	m_activeChunks;
	std::map<IntVec2, Chunk*>	m_chunksBeingActivated;

	Texture*					m_texture = nullptr;
	SpriteSheet*				m_spriteSheet = nullptr;

	Texture* m_skyboxTexture = nullptr;
};