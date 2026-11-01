#include "Game/BlockRenderingUtils.hpp"

#include "Game/Block.hpp"
#include "Game/BlockMetadata.hpp"
#include "Game/World.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"

//------------------------------------------------------------------------------------------------------------------------
namespace BlockRenderUtils
{
	//--------------------------------------------------------------------------------------------------------------------
	IntVec2 GetBiomeColormapCoords(float temperature, float downfall)
	{
		// Temperature = Clamp(temp, 0, 1);
		// Downfall = Clamp(downfall, 0, 1) * Temperature
		float clampedTemperature = GetClampedZeroToOne(temperature);
		float clampedDownfall = GetClampedZeroToOne(downfall) * clampedTemperature;

		int x = (int)((1.f - clampedTemperature) * 255.f);
		int y = (int)((1.f - clampedDownfall) * 255.f);

		return IntVec2(x, y);
	}

	//--------------------------------------------------------------------------------------------------------------------
	IntVec2 GetFoliageColormapCoords(BiomeType biomeType)
	{
		float temperature = GetTemperatureValueFromBiome(biomeType);
		float downfall = GetDownfallValueFromBiome(biomeType);

		return GetBiomeColormapCoords(temperature, downfall);
	}

	//--------------------------------------------------------------------------------------------------------------------
	float GetDownfallValueFromBiome(BiomeType biomeType)
	{
		// Source: https://minecraft.wiki/w/Biome#List_of_biome_climates
		switch (biomeType)
		{
			// Downfall: 0.0
			case BiomeType::BADLANDS:
			case BiomeType::WOODED_BADLANDS:
			case BiomeType::ERODED_BADLANDS:
			case BiomeType::DESERT:
			case BiomeType::WINDSWEPT_SAVANNA:
			case BiomeType::SAVANNA:
			case BiomeType::SAVANNA_PLATEAU:
				return 0.f;

			// Downfall: 0.3
			case BiomeType::SNOWY_BEACH:
			case BiomeType::STONY_SHORE:
			case BiomeType::STONY_PEAKS:
			case BiomeType::WINDSWEPT_HILLS:
			case BiomeType::WINDSWEPT_FOREST:
			case BiomeType::WINDSWEPT_GRAVELLY_HILLS:
				return 0.3f;

			// Downfall: 0.4
			case BiomeType::PLAINS:
			case BiomeType::SUNFLOWER_PLAINS:
			case BiomeType::SNOWY_TAIGA:
			case BiomeType::DRIPSTONE_CAVES:
			case BiomeType::BEACH:
			case BiomeType::DEEP_DARK:
				return 0.4f;

			// Downfall: 0.5
			case BiomeType::OCEAN:
			case BiomeType::COLD_OCEAN:
			case BiomeType::LUKEWARM_OCEAN:
			case BiomeType::WARM_OCEAN:
			case BiomeType::FROZEN_OCEAN:
			case BiomeType::DEEP_OCEAN:
			case BiomeType::DEEP_COLD_OCEAN:
			case BiomeType::DEEP_LUKEWARM_OCEAN:
			case BiomeType::DEEP_FROZEN_OCEAN:
			case BiomeType::RIVER:
			case BiomeType::FROZEN_RIVER:
			case BiomeType::SNOWY_PLAINS:
			case BiomeType::ICE_SPIKES:
			case BiomeType::LUSH_CAVES:
				return 0.5f;

			// Downfall: 0.6
			case BiomeType::BIRCH_FOREST:
			case BiomeType::OLD_GROWTH_BIRCH_FOREST:
				return 0.6f;

			// Downfall: 0.8
			case BiomeType::FOREST:
			case BiomeType::FLOWER_FOREST:
			case BiomeType::DARK_FOREST:
			case BiomeType::PALE_GARDEN:
			case BiomeType::CHERRY_GROVE:
			case BiomeType::TAIGA:
			case BiomeType::OLD_GROWTH_PINE_TAIGA:
			case BiomeType::OLD_GROWTH_SPRUCE_TAIGA:
			case BiomeType::MEADOW:
			case BiomeType::GROVE:
			case BiomeType::SPARSE_JUNGLE:
				return 0.8f;

			// Downfall: 0.9
			case BiomeType::JUNGLE:
			case BiomeType::BAMBOO_JUNGLE:
			case BiomeType::SWAMP:
			case BiomeType::MANGROVE_SWAMP:
			case BiomeType::SNOWY_SLOPES:
			case BiomeType::JAGGED_PEAKS:
			case BiomeType::FROZEN_PEAKS:
				return 0.9f;

			// Downfall: 1.0
			case BiomeType::MUSHROOM_FIELDS:
				return 1.f;

			// Default Downfall: 0.5
			case BiomeType::UNKNOWN:
			case BiomeType::NUM_BIOME_TYPES:
			default:
				return 0.5f;
		}
	}

	//--------------------------------------------------------------------------------------------------------------------
	float GetTemperatureValueFromBiome(BiomeType biomeType)
	{
		// Source: https://minecraft.wiki/w/Biome#List_of_biome_climates
		switch (biomeType)
		{
			// Temperature: -0.7
			case BiomeType::JAGGED_PEAKS:
			case BiomeType::FROZEN_PEAKS:
				return -0.7f;

			// Temperature: -0.5
			case BiomeType::SNOWY_TAIGA:
				return -0.5f;

			// Temperature: -0.3
			case BiomeType::SNOWY_SLOPES:
				return -0.3f;

			// Temperature: -0.2
			case BiomeType::GROVE:
				return -0.2f;

			// Temperature: 0.0
			case BiomeType::FROZEN_OCEAN:
			case BiomeType::FROZEN_RIVER:
			case BiomeType::SNOWY_PLAINS:
			case BiomeType::ICE_SPIKES:
				return 0.f;

			// Temperature: 0.05
			case BiomeType::SNOWY_BEACH:
				return 0.05f;

			// Temperature: 0.2
			case BiomeType::STONY_SHORE:
			case BiomeType::WINDSWEPT_HILLS:
			case BiomeType::WINDSWEPT_FOREST:
			case BiomeType::WINDSWEPT_GRAVELLY_HILLS:
				return 0.2f;

			// Temperature: 0.25
			case BiomeType::TAIGA:
				return 0.25f;

			// Temperature: 0.3
			case BiomeType::OLD_GROWTH_PINE_TAIGA:
			case BiomeType::OLD_GROWTH_SPRUCE_TAIGA:
				return 0.3f;

			// Temperature: 0.5
			case BiomeType::OCEAN:
			case BiomeType::COLD_OCEAN:
			case BiomeType::LUKEWARM_OCEAN:
			case BiomeType::WARM_OCEAN:
			case BiomeType::DEEP_OCEAN:
			case BiomeType::DEEP_COLD_OCEAN:
			case BiomeType::DEEP_LUKEWARM_OCEAN:
			case BiomeType::DEEP_FROZEN_OCEAN:
			case BiomeType::RIVER:
			case BiomeType::MEADOW:
			case BiomeType::CHERRY_GROVE:
			case BiomeType::LUSH_CAVES:
				return 0.5f;

			// Temperature: 0.6
			case BiomeType::BIRCH_FOREST:
			case BiomeType::OLD_GROWTH_BIRCH_FOREST:
				return 0.6f;

			// Temperature: 0.7
			case BiomeType::FOREST:
			case BiomeType::FLOWER_FOREST:
			case BiomeType::DARK_FOREST:
			case BiomeType::PALE_GARDEN:
				return 0.7f;

			// Temperature: 0.8
			case BiomeType::PLAINS:
			case BiomeType::SUNFLOWER_PLAINS:
			case BiomeType::SWAMP:
			case BiomeType::MANGROVE_SWAMP:
			case BiomeType::BEACH:
			case BiomeType::DRIPSTONE_CAVES:
			case BiomeType::DEEP_DARK:
				return 0.8f;

			// Temperature: 0.9
			case BiomeType::MUSHROOM_FIELDS:
				return 0.9f;

			// Temperature: 0.95
			case BiomeType::JUNGLE:
			case BiomeType::SPARSE_JUNGLE:
			case BiomeType::BAMBOO_JUNGLE:
				return 0.95f;

			// Temperature: 1.0
			case BiomeType::STONY_PEAKS:
				return 1.f;

			// Temperature: 1.2
			case BiomeType::SAVANNA:
				return 1.2f;

			// Temperature: 1.0
			case BiomeType::SAVANNA_PLATEAU:
				return 1.f;

			// Temperature: 2.0
			case BiomeType::DESERT:
			case BiomeType::BADLANDS:
			case BiomeType::WOODED_BADLANDS:
			case BiomeType::ERODED_BADLANDS:
			case BiomeType::WINDSWEPT_SAVANNA:
				return 2.f;

			// Default Temperature: 0.5
			case BiomeType::UNKNOWN:
			case BiomeType::NUM_BIOME_TYPES:
			default:
				return 0.5f;
		}
	}

	//--------------------------------------------------------------------------------------------------------------------
	Rgba8 GetFoliageColorFromBiome(World const& world, BiomeType biomeType)
	{
		// Source: https://minecraft.wiki/w/Biome
		switch (biomeType)
		{
			// Badlands foliage
			case BiomeType::BADLANDS:
			case BiomeType::WOODED_BADLANDS:
			case BiomeType::ERODED_BADLANDS:
				return Rgba8(158, 129, 77, 255);

				// Swamp foliage
			case BiomeType::SWAMP:
				return Rgba8(106, 112, 57, 255);

				// Mangrove Swamp foliage
			case BiomeType::MANGROVE_SWAMP:
				return Rgba8(141, 177, 39, 255);

				// Cherry Grove foliage
			case BiomeType::CHERRY_GROVE:
				return Rgba8(182, 219, 97, 255);

				// Pale Garden foliage
			case BiomeType::PALE_GARDEN:
				return Rgba8(135, 141, 118, 255);

			case BiomeType::DARK_FOREST:
				return Rgba8(89, 175, 48, 255);

				// Normal foliage colormap
			default:
				break;
		}

		IntVec2 colormapCoords = GetFoliageColormapCoords(biomeType);
		return world.GetFoliageColormapColor(colormapCoords);
	}

	//--------------------------------------------------------------------------------------------------------------------
	Rgba8 GetFoliageColorFromBlock(World const& world, Block const& block, BiomeType biomeType)
	{
		// Source: https://minecraft.wiki/w/Biome
		if (block.m_blockID != LEAVES)		return Rgba8::WHITE;

		switch (block.m_variant)
		{
			// Spruce
			case 1:
				return Rgba8(97, 153, 97, 255);

				// Birch
			case 2:
				return Rgba8(128, 167, 85, 255);

				// Oak, Jungle, Acacia, Dark Oak, Mangrove
			case 0:
			case 3:
			case 4:
			case 5:
			case 6:
				return GetFoliageColorFromBiome(world, biomeType);

			default:
				return Rgba8::WHITE;
		}
	}

	//--------------------------------------------------------------------------------------------------------------------
	Rgba8 GetGrassColorFromBiome(World const& world, BiomeType biomeType)
	{
		switch (biomeType)
		{
			case BiomeType::DARK_FOREST:
				return Rgba8(80, 122, 32, 255);
		}

		float temperature = GetTemperatureValueFromBiome(biomeType);
		float downfall = GetDownfallValueFromBiome(biomeType);
		IntVec2 coords = GetBiomeColormapCoords(temperature, downfall);
		return world.GetGrassColormapColor(coords);
	}

	//--------------------------------------------------------------------------------------------------------------------
	void ResolveBlockTints(World const& world, Block const& block, BiomeType biomeType, BlockMetadata const* blockMetadata, Rgba8& baseTint, Rgba8& topTint, Rgba8& grassTint)
	{
		if (biomeType == BiomeType::UNKNOWN) biomeType = BiomeType::PLAINS;
		
		// Block Tint
		baseTint	= Rgba8::WHITE;
		grassTint	= Rgba8::WHITE;
		topTint		= Rgba8::WHITE;

		/// Resolve automatic biome tint
		if (block.m_blockID == GRASS_BLOCK)
		{
			grassTint = GetGrassColorFromBiome(world, biomeType);
		}
		else if (block.m_blockID == LEAVES)
		{
			baseTint = GetFoliageColorFromBlock(world, block, biomeType);
		}

		if (blockMetadata && blockMetadata->m_hasTintOverride)
		{
			Rgba8 const& playerTint = blockMetadata->m_tint;
			if (block.m_blockID == GRASS_BLOCK)
			{
				// Apply the player tint to the dirt base.
				baseTint = baseTint.GetMultiplicativeBlend(baseTint, playerTint);

				// Apply the same player tint to the biome grass color.
				grassTint = grassTint.GetMultiplicativeBlend(grassTint, playerTint);
			}
			else
			{
				// Preserve your existing override behavior for other blocks.
				baseTint = playerTint;
			}
		}

		// The top uses biome grass coloring only for Grass blocks.
		topTint = baseTint;

		if (block.m_blockID == GRASS_BLOCK)
		{
			topTint = grassTint;
		}
	}

	//--------------------------------------------------------------------------------------------------------------------
	void AddBlockFaces(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& baseTint, Rgba8 const& topTint)
	{
		//             D O-----------O H
		//              /|          /|
		//             / |         / |
		//          B O-----------O F |
		//            |  |        |  |
		//            |  O C------|--O G
		//            | /         | /
		//            |/          |/
		//          A O-----------O E

		Vec3 A = Vec3(block.m_mins.x, block.m_mins.y, block.m_mins.z);
		Vec3 B = Vec3(block.m_mins.x, block.m_mins.y, block.m_maxs.z);
		Vec3 C = Vec3(block.m_mins.x, block.m_maxs.y, block.m_mins.z);
		Vec3 D = Vec3(block.m_mins.x, block.m_maxs.y, block.m_maxs.z);
		Vec3 E = Vec3(block.m_maxs.x, block.m_mins.y, block.m_mins.z);
		Vec3 F = Vec3(block.m_maxs.x, block.m_mins.y, block.m_maxs.z);
		Vec3 G = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_mins.z);
		Vec3 H = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_maxs.z);

		// Top UVs
		Vec2 topTexturesBottomLeft = Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_mins.y);
		Vec2 topTexturesBottomRight = Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_mins.y);
		Vec2 topTexturesTopLeft = Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_maxs.y);
		Vec2 topTexturesTopRight = Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_maxs.y);

		// Bottom UVs
		Vec2 bottomTexturesBottomLeft = Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_mins.y);
		Vec2 bottomTexturesBottomRight = Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_mins.y);
		Vec2 bottomTexturesTopLeft = Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_maxs.y);
		Vec2 bottomTexturesTopRight = Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_maxs.y);

		// North UVs
		Vec2 northTexturesBottomLeft = Vec2(northTextureUVBox.m_mins.x, northTextureUVBox.m_mins.y);
		Vec2 northTexturesBottomRight = Vec2(northTextureUVBox.m_maxs.x, northTextureUVBox.m_mins.y);
		Vec2 northTexturesTopLeft = Vec2(northTextureUVBox.m_mins.x, northTextureUVBox.m_maxs.y);
		Vec2 northTexturesTopRight = Vec2(northTextureUVBox.m_maxs.x, northTextureUVBox.m_maxs.y);

		// South UVs
		Vec2 southTexturesBottomLeft = Vec2(southTextureUVBox.m_mins.x, southTextureUVBox.m_mins.y);
		Vec2 southTexturesBottomRight = Vec2(southTextureUVBox.m_maxs.x, southTextureUVBox.m_mins.y);
		Vec2 southTexturesTopLeft = Vec2(southTextureUVBox.m_mins.x, southTextureUVBox.m_maxs.y);
		Vec2 southTexturesTopRight = Vec2(southTextureUVBox.m_maxs.x, southTextureUVBox.m_maxs.y);

		// West UVs
		Vec2 westTexturesBottomLeft = Vec2(westTextureUVBox.m_mins.x, westTextureUVBox.m_mins.y);
		Vec2 westTexturesBottomRight = Vec2(westTextureUVBox.m_maxs.x, westTextureUVBox.m_mins.y);
		Vec2 westTexturesTopLeft = Vec2(westTextureUVBox.m_mins.x, westTextureUVBox.m_maxs.y);
		Vec2 westTexturesTopRight = Vec2(westTextureUVBox.m_maxs.x, westTextureUVBox.m_maxs.y);

		// East UVs
		Vec2 eastTexturesBottomLeft = Vec2(eastTextureUVBox.m_mins.x, eastTextureUVBox.m_mins.y);
		Vec2 eastTexturesBottomRight = Vec2(eastTextureUVBox.m_maxs.x, eastTextureUVBox.m_mins.y);
		Vec2 eastTexturesTopLeft = Vec2(eastTextureUVBox.m_mins.x, eastTextureUVBox.m_maxs.y);
		Vec2 eastTexturesTopRight = Vec2(eastTextureUVBox.m_maxs.x, eastTextureUVBox.m_maxs.y);

		// Preserve Minecraft directional shading
		Rgba8 topColor = Rgba8::WHITE;
		Rgba8 bottomColor = Rgba8::WHITE;
		Rgba8 weColor = Rgba8(230, 230, 230, 255);
		Rgba8 nsColor = Rgba8(200, 200, 200, 255);

		// The top receives its own resolved tint.
		topColor = topColor.GetMultiplicativeBlend(topColor, topTint);

		// The remaining faces receive the base tint.
		bottomColor = bottomColor.GetMultiplicativeBlend(bottomColor, baseTint);
		weColor = weColor.GetMultiplicativeBlend(weColor, baseTint);
		nsColor = nsColor.GetMultiplicativeBlend(nsColor, baseTint);

		// -X = West
		if (canAddWestSide)		AddVertsForQuad3D(verts, indexes, C, A, B, D, weColor, westTexturesBottomLeft, westTexturesBottomRight, westTexturesTopRight, westTexturesTopLeft);

		// +X = East
		if (canAddEastSide)		AddVertsForQuad3D(verts, indexes, E, G, H, F, weColor, eastTexturesBottomLeft, eastTexturesBottomRight, eastTexturesTopRight, eastTexturesTopLeft);

		// -Y = South
		if (canAddSouthSide)	AddVertsForQuad3D(verts, indexes, A, E, F, B, nsColor, southTexturesBottomLeft, southTexturesBottomRight, southTexturesTopRight, southTexturesTopLeft);

		// +Y = North
		if (canAddNorthSide)	AddVertsForQuad3D(verts, indexes, G, C, D, H, nsColor, northTexturesBottomLeft, northTexturesBottomRight, northTexturesTopRight, northTexturesTopLeft);

		// -Z = Bottom
		if (canAddBottomSide)	AddVertsForQuad3D(verts, indexes, A, C, G, E, bottomColor, bottomTexturesBottomLeft, bottomTexturesBottomRight, bottomTexturesTopRight, bottomTexturesTopLeft);

		// +Z = Top
		if (canAddTopSide)		AddVertsForQuad3D(verts, indexes, B, F, H, D, topColor, topTexturesBottomLeft, topTexturesBottomRight, topTexturesTopRight, topTexturesTopLeft);
	}

	//--------------------------------------------------------------------------------------------------------------------
	void AddGrassSideOverlayVerts(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, Rgba8 const& tint, IntVec2 const& spriteSheetDimensions)
	{
		float const OVERLAY_OFFSET = 0.0001f;

		int spriteSheetDimensionsX = spriteSheetDimensions.x;
		int spriteSheetDimensionsY = spriteSheetDimensions.y;

		IntVec2 grassSideOverlaySpriteCoords = IntVec2(1, 1);

		Vec2 textureMins = Vec2((float)grassSideOverlaySpriteCoords.x / (float)spriteSheetDimensionsX, (float)grassSideOverlaySpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 textureMaxs = Vec2((float)(grassSideOverlaySpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(grassSideOverlaySpriteCoords.y + 1) / (float)spriteSheetDimensionsY);

		Vec2 bottomLeft = Vec2(textureMins.x, textureMins.y);
		Vec2 bottomRight = Vec2(textureMaxs.x, textureMins.y);
		Vec2 topLeft = Vec2(textureMins.x, textureMaxs.y);
		Vec2 topRight = Vec2(textureMaxs.x, textureMaxs.y);

		// Base geometry coordinates
		float minX = block.m_mins.x;
		float minY = block.m_mins.y;
		float minZ = block.m_mins.z;

		float maxX = block.m_maxs.x;
		float maxY = block.m_maxs.y;
		float maxZ = block.m_maxs.z;

		// Match the directional shading used by normal blocks.
		Rgba8 weColor = Rgba8(230, 230, 230, 255);
		Rgba8 nsColor = Rgba8(200, 200, 200, 255);

		weColor = weColor.GetMultiplicativeBlend(weColor, tint);
		nsColor = nsColor.GetMultiplicativeBlend(nsColor, tint);

		// West (-X)
		if (canAddWestSide)
		{
			float xOverlay = minX - OVERLAY_OFFSET;

			Vec3 C = Vec3(xOverlay, maxY, minZ);
			Vec3 A = Vec3(xOverlay, minY, minZ);
			Vec3 B = Vec3(xOverlay, minY, maxZ);
			Vec3 D = Vec3(xOverlay, maxY, maxZ);

			AddVertsForQuad3D(verts, indexes, C, A, B, D, weColor, bottomLeft, bottomRight, topRight, topLeft);
		}

		// East (+X)
		if (canAddEastSide)
		{
			float xOverlay = maxX + OVERLAY_OFFSET;

			Vec3 E = Vec3(xOverlay, minY, minZ);
			Vec3 G = Vec3(xOverlay, maxY, minZ);
			Vec3 H = Vec3(xOverlay, maxY, maxZ);
			Vec3 F = Vec3(xOverlay, minY, maxZ);

			AddVertsForQuad3D(verts, indexes, E, G, H, F, weColor, bottomLeft, bottomRight, topRight, topLeft);
		}

		// South (-Y)
		if (canAddSouthSide)
		{
			float yOverlay = minY - OVERLAY_OFFSET;

			Vec3 A = Vec3(minX, yOverlay, minZ);
			Vec3 E = Vec3(maxX, yOverlay, minZ);
			Vec3 F = Vec3(maxX, yOverlay, maxZ);
			Vec3 B = Vec3(minX, yOverlay, maxZ);

			AddVertsForQuad3D(verts, indexes, A, E, F, B, nsColor, bottomLeft, bottomRight, topRight, topLeft);
		}

		// North (+Y)
		if (canAddNorthSide)
		{
			float yOverlay = maxY + OVERLAY_OFFSET;

			Vec3 G = Vec3(maxX, yOverlay, minZ);
			Vec3 C = Vec3(minX, yOverlay, minZ);
			Vec3 D = Vec3(minX, yOverlay, maxZ);
			Vec3 H = Vec3(maxX, yOverlay, maxZ);

			AddVertsForQuad3D(verts, indexes, G, C, D, H, nsColor, bottomLeft, bottomRight, topRight, topLeft);
		}
	}

	//-------------------------------------------------------------------------
	Vec3 GetFaceLight(BlockIterator const& neighborIterator, unsigned char faceShade, bool isAboveWorld)
	{
		Block const* neighbor = neighborIterator.GetBlock();

		float outdoorLight = neighbor ? static_cast<float>(neighbor->GetOutdoorLight()) / 15.f : (isAboveWorld ? 1.f : 0.f);
		float indoorLight = neighbor ? static_cast<float>(neighbor->GetIndoorLight()) / 15.f : 0.f;
		float directionalShade = static_cast<float>(faceShade) / 255.f;

		return Vec3(indoorLight, outdoorLight, directionalShade);
	}

	//-------------------------------------------------------------------------
	void ApplyBlockLighting(std::vector<VertexPCUTBN>& verts, size_t firstVertex, BlockIterator const& blockIterator, Rgba8 const& baseTint, Rgba8 const& topTint)
	{
		if (!blockIterator.GetBlock()) return;

		int localZ = (blockIterator.m_index & CHUNK_MASK_Z) >> (CHUNK_BITS_X + CHUNK_BITS_Y);

		Vec3 westLight = GetFaceLight(blockIterator.GetWestNeighbor(), 230);
		Vec3 eastLight = GetFaceLight(blockIterator.GetEastNeighbor(), 230);
		Vec3 southLight = GetFaceLight(blockIterator.GetSouthNeighbor(), 200);
		Vec3 northLight = GetFaceLight(blockIterator.GetNorthNeighbor(), 200);
		Vec3 bottomLight = GetFaceLight(blockIterator.GetBottomNeighbor(), 255);
		Vec3 topLight = GetFaceLight(blockIterator.GetTopNeighbor(), 255, localZ == CHUNK_MAX_Z);

		for (size_t vertexIndex = firstVertex; vertexIndex < verts.size(); vertexIndex++)
		{
			VertexPCUTBN& vertex = verts[vertexIndex];
			Vec3 const& normal = vertex.m_normal;

			if (normal.x < -0.5f)
			{
				vertex.m_tangent = westLight;
				vertex.m_color = baseTint;
			}
			else if (normal.x > 0.5f)
			{
				vertex.m_tangent = eastLight;
				vertex.m_color = baseTint;
			}
			else if (normal.y < -0.5f)
			{
				vertex.m_tangent = southLight;
				vertex.m_color = baseTint;
			}
			else if (normal.y > 0.5f)
			{
				vertex.m_tangent = northLight;
				vertex.m_color = baseTint;
			}
			else if (normal.z < -0.5f)
			{
				vertex.m_tangent = bottomLight;
				vertex.m_color = baseTint;
			}
			else if (normal.z > 0.5f)
			{
				vertex.m_tangent = topLight;
				vertex.m_color = topTint;
			}
		}
	}
}