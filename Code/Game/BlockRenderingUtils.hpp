#pragma once

#include "Game/BiomeType.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include <vector>

class Block;
class BlockIterator;
class World;
struct BlockMetadata;

// Shared block appearance and CPU mesh functions.
namespace BlockRenderUtils
{
	// Lighting Colormap Helper Functions
	IntVec2 GetBiomeColormapCoords(float temperature, float downfall);
	IntVec2 GetFoliageColormapCoords(BiomeType biomeType);
	Rgba8 GetFoliageColorFromBiome(World const& world, BiomeType biomeType);
	Rgba8 GetFoliageColorFromBlock(World const& world, Block const& block, BiomeType biomeType);
	Rgba8 GetGrassColorFromBiome(World const& world, BiomeType biomeType);
	
	// 
	float GetDownfallValueFromBiome(BiomeType biomeType);
	float GetTemperatureValueFromBiome(BiomeType biomeType);
	void ResolveBlockTints(World const& world, Block const& block, BiomeType biomeType, BlockMetadata const* blockMetadata, Rgba8& baseTint, Rgba8& topTint, Rgba8& grassTint);
	
	// Verts Helper Functions
	void AddBlockFaces(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& baseTint, Rgba8 const& topTint);
	void AddGrassSideOverlayVerts(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, Rgba8 const& tint, IntVec2 const& spriteSheetDimensions);

	void ApplyBlockLighting(std::vector<VertexPCUTBN>& verts, size_t firstVertex, BlockIterator const& blockIterator, Rgba8 const& baseTint, Rgba8 const& topTint);
	Vec3 GetFaceLight(BlockIterator const& neighborIterator, unsigned char faceShade, bool isAboveWorld = false);
}