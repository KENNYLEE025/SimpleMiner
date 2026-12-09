#pragma once

#include "Game/BlockRaycastResult.hpp"
#include "Game/BlockDefinition.hpp"
#include "Game/BlockIterator.hpp"
#include "Game/BlockState.hpp"
#include "Game/Chunk.hpp"
#include "Game/Player.hpp"
#include "Game/VoxelRaycastUtils.hpp"
#include "Game/WorldGenerationSettings.hpp"

#include "Engine/Core/Clock.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/SpriteSheet.hpp"
#include "Engine/Renderer/Texture.hpp"

#include <deque>
#include <map>

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr unsigned int	GAME_SEED = 0u;

constexpr int			MAX_GENERATION_JOBS_IN_FLIGHT = 8;
constexpr int			MAX_GENERATION_JOBS_SUBMITTED_PER_FRAME = 2;
constexpr int			MAX_COMPLETED_CHUNK_JOBS_PER_FRAME = 4;
constexpr int			MAX_LOAD_JOBS_IN_FLIGHT = 4;
constexpr int			MAX_SAVE_JOBS_IN_FLIGHT = 4;
constexpr int			MAX_CHUNK_MESH_BUILDS_PER_FRAME = 2;

constexpr uint8_t		MAX_LIGHT_VALUE = 15;

constexpr double		BASE_WORLD_TIME = 500.0;
constexpr double		DEFAULT_WORLD_TIME = 0.5;
constexpr float			ACCELERATED_TIME = 100.f;
constexpr double		WORLD_TIME_SCALE = BASE_WORLD_TIME / (60.0 * 60.0 * 24.0);

constexpr int			LIGHTNING_OCTAVES = 9;
constexpr int			LIGHTNING_SCALE = 200;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Game;
class Chunk;
class ConstantBuffer;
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
struct WorldConstants
{
	float CameraPosition[4] = { 0.f, 0.f, 0.f, 1.f };
	float IndoorLightColor[4] = { 1.f, 230.f / 255.f, 204.f / 255.f, 1.f };
	float OutdoorLightColor[4] = { 1.f, 1.f, 1.f, 1.f };
	float SkyColor[4] = { 0.f, 0.f, 0.f, 1.f };
	float MinimumFogPercent = 0.f;
	float MaximumFogPercent = 1.f;
	float MinimumFogDistance = 0.f;
	float MaximumFogDistance = 1.f;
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
	SpriteSheet const*	GetBlockSpriteSheet(BlockID blockID) const;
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

	// Block Management Functions
	void				SetBlockAtGlobalCoords(IntVec3 const& globalCoords, BlockID blocKID);		// Validity check to ensure that block placement works

	// Raycast Functions
	BlockRaycastResult	RaycastVsBlocks(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;

	// Colormap Helper Functions
	Rgba8				GetGrassColormapColor(IntVec2 const& coords) const;
	Rgba8				GetFoliageColormapColor(IntVec2 const& coords) const;

	// Block State Helper Functions
	bool				GetBlockState(IntVec3 const& globalCoords, BlockState& out_blockState) const;
	bool				SetBlockState(IntVec3 const& globalCoords, BlockState const& blockState);

	Rgba8				GetSkyColor() const;
private:
	unsigned int			GetChunkOutsideClipPlanes(AABB3 const& bounds, Mat44 const& worldToClip) const;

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
	void				RemoveChunkFromMeshRebuildQueue(IntVec2 const& chunkCoords);
	void				MarkBlockAndNeighborMeshesDirty(BlockIterator const& blockIterator);
	bool				CanBuildChunkMesh(Chunk const* chunk) const;
	void				BuildQueuedChunkMeshes(Vec3 const& cameraPosition);

	// Raycast Helper Functions
	bool				InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo) const;
	void				PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal) const;
	
	// Light Rebuild Functions
	void				InitializeChunkLighting(Chunk* chunk);
	void				ProcessDirtyLighting();
	void				ProcessNextDirtyLightBlock(BlockIterator& blockIterator);
	void				MarkLightingDirty(BlockIterator blockIterator);
	void				UndirtyAllBlocksInChunk(Chunk* chunk);
	void				MarkLightingDirtyIfNotOpaque(BlockIterator blockIterator);
	void				UpdateLightingAfterBlockEdit(BlockIterator const& blockIterator);
	void				MarkChunkBoundaryLightingDirty(Chunk* chunk);

	// World Time Helper Functions
	void				UpdateWorldTime();
	void				UpdateWorldLightColor();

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

	// Dependencies
	Game*						m_owner							= nullptr;
	Player*						m_player						= nullptr;

	// Shader
	Shader*						m_worldShader = nullptr;

	// Time Related Member Variables
	bool						m_canFreezeTime					= false;
	Clock						m_worldClock;
	int							m_days = 0;
	float						m_time = static_cast<float>(DEFAULT_WORLD_TIME);

	// Lighting Variables
	float						m_lightingStrength = 0.f;
	float						m_glowStrength = 0.f;

	// World Rendering
	Texture*					m_spritesheetTexture			= nullptr;
	SpriteSheet*				m_spriteSheet					= nullptr;

	Texture*					m_aetherSpritesheetTexture		= nullptr;
	SpriteSheet*				m_aetherSpriteSheet				= nullptr;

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
	bool						m_forceGenerateChunks = false;

	// World State
	bool						m_isShuttingDown				= false;

	// Colormap Variables
	std::vector<Rgba8>			m_grassColormapPixels;
	std::vector<Rgba8>			m_foliageColormapPixels;

	// Dirty Block Lighting Queue and Flag
	std::deque<BlockIterator>	m_lightingIterator;

private:
	WorldConstants				m_worldConstants;
	ConstantBuffer*				m_worldCBO = nullptr;
};