#pragma once

#include "Game/BiomeType.hpp"
#include "Game/BlockMetadata.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"

#include <vector>

class Block;
class BlockIterator;
class World;
class SpriteSheet;
class Camera;

struct BlockMetadata;
struct BlockHistoryChange;
struct BlockState;
struct IntVec3;

enum BlockRenderFace
{
	BLOCK_RENDER_FACE_NORTH,
	BLOCK_RENDER_FACE_EAST,
	BLOCK_RENDER_FACE_SOUTH,
	BLOCK_RENDER_FACE_WEST,
	BLOCK_RENDER_FACE_TOP,
	BLOCK_RENDER_FACE_BOTTOM,

	NUM_BLOCK_RENDER_FACES
};

// Shared block appearance and CPU mesh functions.
namespace BlockRenderingUtils
{
	void CalculateOrientedFaceUVs(int face, BlockAxis axis, AABB2 const& northTextureUVBox, AABB2 const& eastTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, BlockFaceRotation rotation, Vec2& out_bottomLeft, Vec2& out_bottomRight, Vec2& out_topRight, Vec2& out_topLeft);

	// Lighting Colormap Helper Functions
	IntVec2		GetBiomeColormapCoords(float temperature, float downfall);
	IntVec2		GetFoliageColormapCoords(BiomeType biomeType);
	Rgba8		GetFoliageColorFromBiome(World const& world, BiomeType biomeType);
	Rgba8		GetFoliageColorFromBlock(World const& world, Block const& block, BiomeType biomeType);
	Rgba8		GetGrassColorFromBiome(World const& world, BiomeType biomeType);

	// 
	float		GetDownfallValueFromBiome(BiomeType biomeType);
	float		GetTemperatureValueFromBiome(BiomeType biomeType);
	void		ResolveBlockTints(World const& world, Block const& block, BiomeType biomeType, BlockMetadata const* blockMetadata, Rgba8& baseTint, Rgba8& topTint, Rgba8& grassTint);

	// Verts Helper Functions
	void		AddBlockFaces(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& baseTint, Rgba8 const& topTint, BlockMetadata const* blockMetadata = nullptr);
	void		AddGrassSideOverlayVerts(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, Rgba8 const& tint, IntVec2 const& spriteSheetDimensions, BlockMetadata const* blockMetadata = nullptr);

	void		ApplyBlockLighting(std::vector<VertexPCUTBN>& verts, size_t firstVertex, BlockIterator const& blockIterator, Rgba8 const& baseTint, Rgba8 const& topTint);
	Vec3		GetFaceLight(BlockIterator const& neighborIterator, unsigned char faceShade, bool isAboveWorld = false);

	void		DrawGlass(std::vector<std::vector<VertexPCUTBN> const*> const& meshes, Camera const& camera);

	// Shared textured preview rendering
	void		RenderBlockPreview(World* world, std::vector<BlockHistoryChange> const& changes, size_t maxPreviewBlocks);
	void		AddPreviewBlock(World* world, BlockState const& blockState, IntVec3 const& sourceCoords, AABB3 const& blockBounds, std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, std::vector<VertexPCUTBN>& overlayVerts, std::vector<unsigned int>& overlayIndexes);
	void AddPreviewBlock(World const& world, BlockState const& blockState, BiomeType biomeType, SpriteSheet const& spriteSheet, AABB3 const& blockBounds, std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, std::vector<VertexPCUTBN>& overlayVerts, std::vector<unsigned int>& overlayIndexes);
	void		DrawPreviewMesh(std::vector<VertexPCUTBN> const& verts, std::vector<unsigned int> const& indexes);
	Rgba8		GetPreviewChangeColor(BlockHistoryChange const& change);
}