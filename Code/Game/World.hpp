#pragma once

#include "Game/BlockRaycastResult.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/BlockState.hpp"
#include "Game/Chunk.hpp"
#include "Game/Player.hpp"
#include "Game/VoxelRaycastUtils.hpp"
#include "Game/WorldGenerationSettings.hpp"

#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/Texture.hpp"

#include <map>

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr unsigned int	GAME_SEED = 0u;

constexpr int			MAX_GENERATION_JOBS_IN_FLIGHT = 8;
constexpr int			MAX_GENERATION_JOBS_SUBMITTED_PER_FRAME = 2;
constexpr int			MAX_COMPLETED_CHUNK_JOBS_PER_FRAME = 16;
constexpr int			MAX_LOAD_JOBS_IN_FLIGHT = 4;
constexpr int			MAX_SAVE_JOBS_IN_FLIGHT = 4;
constexpr int			MAX_CHUNK_MESH_BUILDS_PER_FRAME = 4;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class BlockIterator;
class Game;
class Chunk;
class Player;

//--------------------------------------------------------------------------------------------------------------------------------------------------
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
	bool			m_isValid = false;

	IntVec3			m_worldCoords = IntVec3::ZERO;
	
	std::string		m_blockName;
	BlockID			m_blockID = AIR;
	unsigned char	m_variant = 0;

	bool			m_isSolid = false;
	bool			m_isOpaque = false;
	bool			m_isVisible = false;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class World
{
public:
	World(Game* owner, Player* player, unsigned int seed = GAME_SEED);
	~World();

	// Lifecycle Functions
	void				Startup();
	void				Shutdown();

	// Initialization Functions
	void				InitializeTextures();
	void				InitializeSkybox();

	// Update and Render Functions
	void				Update(float deltaSeconds);
	void				Render() const;
	void				Render_Skybox() const;

	// Chunk Management Functions
	void				HookChunkNeighbors(Chunk* chunk);
	void				UnhookChunkNeighbors(Chunk* chunk);
	void				DeactivateChunk(Chunk* chunk);
	void				DeactivateAllChunks();

	// Chunk Query Functions
	bool				IsChunkActive(IntVec2 const& chunkCoords) const;
	Chunk*				FindDirtyChunk();
	Chunk*				FindFarthestChunk();
	Chunk*				GetChunkAtCoords(IntVec2 const& chunkCoords) const;

	// Block Query Functions
	BlockInfo			GetBlockAtLocalCoords(IntVec3 const& globalCoords) const;
	BlockIterator		GetBlockIteratorAtGlobalCoords(IntVec3 const& globalCoords) const;
	BlockDefinition*	GetBlockByName(BlockID blockID) const;

	// Blcok Management Functions
	void				SetBlockAtGlobalCoords(IntVec3 const& globalCoords, BlockID blocKID);		// Validity check to ensure that block placement works

	// Raycast Functions
	BlockRaycastResult	RaycastVsBlocks(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;

	// Colormap Helper Functions
	Rgba8				GetGrassColormapColor(IntVec2 const& coords) const;
	Rgba8				GetFoliageColormapColor(IntVec2 const& coords) const;

	// Block State Helper Functions
	bool				GetBlockState(IntVec3 const& globalCoords, BlockState& out_blockState) const;
	bool				SetBlockState(IntVec3 const& globalCoords, BlockState const& blockState);

private:
	// Chunk Streaming Functions
	void				QueueChunksForActivation(Vec2 const& playerPositionXY);
	void				RemoveFarQueuedActivationChunks(Vec2 const& playerPositionXY);
	bool				DidPlayerEnterNewChunk(Vec2 const& playerPositionXY);

	// Chunk Activation and Deactivation Functions
	void				ActivateChunk(Chunk* chunk);
	bool				IsChunkBeingActivated(IntVec2 const& chunkCoords) const;
	bool				IsChunkBeingDeactivated(IntVec2 const& chunkCoords) const;

	// Chunk Job Functions
	void				ProcessCompletedChunkJobs();
	void				SubmitQueuedGenerationJobs(Vec2 const& playerPositionXY);
	void				SubmitQueuedLoadJobs(Vec2 const& playerPositionXY);
	void				SubmitQueuedSaveJobs();
	int					FindNearestQueuedChunkIndex(std::vector<Chunk*> const& chunks, Vec2 const& playerPositionXY) const;

	// Chunk Mesh Rebuild Functions
	void				QueueDirtyChunksForMeshRebuild(Vec2 const& playerPositionXY);
	void				RemoveFarQueuedMeshRebuilds(Vec2 const& playerPositionXY);
	void				BuildQueuedChunkMeshes(Vec2 const& playerPositionXY);
	void				RemoveChunkFromMeshRebuildQueue(IntVec2 const& chunkCoords);
	void				MarkBlockAndNeighborMeshesDirty(BlockIterator const& blockIterator);


	// Raycast Helper Functions
	bool				InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo) const;
	void				PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal) const;
	
	// Light Rebuild Functions
	void ProcessDirtyLighting();
	void ProcessNextDirtyLightBlock();
	void MarkLightingDirty();
	void UndirtyAllBlocksInChunk();
	void MarkLightingDirtyIfNotOpaque();

	// Skybox Helper Functions
	AABB2				GetSkyboxTileUVs(int skyBoxTileX, int skyBoxTileY) const;
	AABB2				FlipUForSkybox(AABB2 const& uvs) const;
	AABB2				FlipVForSkybox(AABB2 const& uvs) const;
	void				AddVertsForSkyboxQuad3D(std::vector<Vertex>& verts, Vec3 const& bottomLeft, Vec3 const& bottomRight, Vec3 const& topRight, Vec3 const& topLeft, RotatedUVs const& uvs) const;
	RotatedUVs			GetRotatedUVsFromAABB2(AABB2 const& uvs, int rotationDegrees) const;

public:
	// World Properties
	WorldGenerationSettings		m_generationSettings;
	unsigned int				m_seed							= GAME_SEED;

	Game*						m_owner							= nullptr;
	Player*						m_player						= nullptr;

	bool						m_forceGenerateChunks = false;

	// World Rendering
	Texture*					m_spritesheetTexture			= nullptr;
	SpriteSheet*				m_spriteSheet					= nullptr;
	Texture*					m_grassColormapTexture			= nullptr;
	Texture*					m_foliageColormapTexture		= nullptr;
	Texture*					m_skyboxTexture					= nullptr;

	// Active Chunk Management
	std::map<IntVec2, Chunk*>	m_activeChunks;
	std::map<IntVec2, Chunk*>	m_chunksBeingActivated;
	std::map<IntVec2, Chunk*>	m_chunksBeingDeactivated;

	// Chunk Job Queues
	std::vector<Chunk*>			m_chunksQueuedForGeneration;
	std::vector<Chunk*>			m_chunksQueuedForLoad;
	std::vector<Chunk*>			m_chunksQueuedForSave;

	// Chunk Mesh Rebuild Queue
	std::vector<IntVec2>		m_chunkCoordsQueuedForMeshRebuild;

	// Chunk Job State
	int							m_numGenerationJobsInFlight		= 0;
	int							m_numLoadJobsInFlight			= 0;
	int							m_numSaveJobsInFlight			= 0;

	// Chunk Streaming State
	IntVec2						m_lastPlayerChunkCoords			= IntVec2::ZERO;
	bool						m_hasQueuedInitialChunks		= false;

	// World State
	bool						m_isShuttingDown				= false;

	std::vector<Rgba8>			m_grassColormapPixels;
	std::vector<Rgba8>			m_foliageColormapPixels;
};