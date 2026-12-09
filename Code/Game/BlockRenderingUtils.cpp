#include "Game/BlockRenderingUtils.hpp"

#include <algorithm>

#include "Game/Block.hpp"
#include "Game/BlockRotationUtils.hpp"
#include "Game/BlockMetadata.hpp"
#include "Game/World.hpp"
#include "Game/HistoryManager.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"

//------------------------------------------------------------------------------------------------------------------------
namespace BlockRenderingUtils
{
#pragma region RenderingHelperFunctions
	//--------------------------------------------------------------------------------------------------------------------
	void CalculateOrientedFaceUVs(int face, BlockAxis axis, AABB2 const& northTextureUVBox, AABB2 const& eastTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, BlockFaceRotation rotation, Vec2& out_bottomLeft, Vec2& out_bottomRight, Vec2& out_topRight, Vec2& out_topLeft)
	{
		if (face < 0 || face >= NUM_BLOCK_RENDER_FACES) return;

		int sourceFace = face;
		int axisQuarterTurns = 0;

		// Determine which original texture faces this world direction.
		switch (axis)
		{
			case BLOCK_AXIS_X:
			{
				switch (face)
				{
					case BLOCK_RENDER_FACE_NORTH:
						sourceFace = BLOCK_RENDER_FACE_NORTH;
						axisQuarterTurns = 3;
						break;

					case BLOCK_RENDER_FACE_EAST:
						sourceFace = BLOCK_RENDER_FACE_TOP;
						axisQuarterTurns = 1;
						break;

					case BLOCK_RENDER_FACE_SOUTH:
						sourceFace = BLOCK_RENDER_FACE_SOUTH;
						axisQuarterTurns = 1;
						break;

					case BLOCK_RENDER_FACE_WEST:
						sourceFace = BLOCK_RENDER_FACE_BOTTOM;
						axisQuarterTurns = 2;
						break;

					case BLOCK_RENDER_FACE_TOP:
						sourceFace = BLOCK_RENDER_FACE_WEST;
						axisQuarterTurns = 1;
						break;

					case BLOCK_RENDER_FACE_BOTTOM:
						sourceFace = BLOCK_RENDER_FACE_EAST;
						break;
				}
				break;
			}

			case BLOCK_AXIS_Y:
			{
				switch (face)
				{
					case BLOCK_RENDER_FACE_NORTH:
						sourceFace = BLOCK_RENDER_FACE_TOP;
						axisQuarterTurns = 2;
						break;

					case BLOCK_RENDER_FACE_EAST:
						sourceFace = BLOCK_RENDER_FACE_EAST;
						axisQuarterTurns = 1;
						break;

					case BLOCK_RENDER_FACE_SOUTH:
						sourceFace = BLOCK_RENDER_FACE_BOTTOM;
						axisQuarterTurns = 1;
						break;

					case BLOCK_RENDER_FACE_WEST:
						sourceFace = BLOCK_RENDER_FACE_WEST;
						axisQuarterTurns = 3;
						break;

					case BLOCK_RENDER_FACE_TOP:
						sourceFace = BLOCK_RENDER_FACE_SOUTH;
						break;

					case BLOCK_RENDER_FACE_BOTTOM:
						sourceFace = BLOCK_RENDER_FACE_NORTH;
						axisQuarterTurns = 1;
						break;
				}
				break;
			}

			default:
				break; // Z, or an unknown axis, uses the upright mapping.
		}

		AABB2 textureUVBox;

		switch (sourceFace)
		{
			case BLOCK_RENDER_FACE_NORTH:
				textureUVBox = northTextureUVBox;
				break;

			case BLOCK_RENDER_FACE_EAST:
				textureUVBox = eastTextureUVBox;
				break;

			case BLOCK_RENDER_FACE_SOUTH:
				textureUVBox = southTextureUVBox;
				break;

			case BLOCK_RENDER_FACE_WEST:
				textureUVBox = westTextureUVBox;
				break;

			case BLOCK_RENDER_FACE_TOP:
				textureUVBox = topTextureUVBox;
				break;

			case BLOCK_RENDER_FACE_BOTTOM:
				textureUVBox = bottomTextureUVBox;
				break;

			default:
				return;
		}

		Vec2 const corners[4] =
		{
			Vec2(textureUVBox.m_mins.x, textureUVBox.m_mins.y), // Bottom left
			Vec2(textureUVBox.m_maxs.x, textureUVBox.m_mins.y), // Bottom right
			Vec2(textureUVBox.m_maxs.x, textureUVBox.m_maxs.y), // Top right
			Vec2(textureUVBox.m_mins.x, textureUVBox.m_maxs.y)  // Top left
		};

		int faceQuarterTurns = BlockRotationUtils::GetQuarterTurns(rotation);
		int firstCorner = (axisQuarterTurns + faceQuarterTurns) % 4;

		out_bottomLeft = corners[firstCorner];
		out_bottomRight = corners[(firstCorner + 1) % 4];
		out_topRight = corners[(firstCorner + 2) % 4];
		out_topLeft = corners[(firstCorner + 3) % 4];
	}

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
		baseTint = Rgba8::WHITE;
		grassTint = Rgba8::WHITE;
		topTint = Rgba8::WHITE;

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

		BlockDefinition const* definition = BlockDefinition::GetByID(block.m_blockID);
		BlockVariantDefinition const* variant = definition ? definition->GetByVariant(block.m_variant) : nullptr;
		if (variant && !(variant->m_renderTint == Rgba8::WHITE))
		{
			baseTint = baseTint.GetMultiplicativeBlend(baseTint, variant->m_renderTint);
		}

		// The top uses biome grass coloring only for Grass blocks.
		topTint = baseTint;

		if (block.m_blockID == GRASS_BLOCK)
		{
			topTint = grassTint;
		}
	}
#pragma endregion RenderingHelperFunctions

	//--------------------------------------------------------------------------------------------------------------------
	void AddBlockFaces(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, Rgba8 const& baseTint, Rgba8 const& topTint, BlockMetadata const* blockMetadata)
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

		BlockMetadata const defaultMetadata;
		BlockMetadata const& orientation = blockMetadata ? *blockMetadata : defaultMetadata;

		// North face UVs
		Vec2 northTexturesBottomLeft;
		Vec2 northTexturesBottomRight;
		Vec2 northTexturesTopRight;
		Vec2 northTexturesTopLeft;
		CalculateOrientedFaceUVs(
			BLOCK_RENDER_FACE_NORTH, orientation.m_axis,
			northTextureUVBox, eastTextureUVBox, southTextureUVBox,
			westTextureUVBox, topTextureUVBox, bottomTextureUVBox,
			orientation.m_localNorthRotation,
			northTexturesBottomLeft, northTexturesBottomRight,
			northTexturesTopRight, northTexturesTopLeft);

		// East face UVs
		Vec2 eastTexturesBottomLeft;
		Vec2 eastTexturesBottomRight;
		Vec2 eastTexturesTopRight;
		Vec2 eastTexturesTopLeft;
		CalculateOrientedFaceUVs(
			BLOCK_RENDER_FACE_EAST, orientation.m_axis,
			northTextureUVBox, eastTextureUVBox, southTextureUVBox,
			westTextureUVBox, topTextureUVBox, bottomTextureUVBox,
			orientation.m_localEastRotation,
			eastTexturesBottomLeft, eastTexturesBottomRight,
			eastTexturesTopRight, eastTexturesTopLeft);

		// South face UVs
		Vec2 southTexturesBottomLeft;
		Vec2 southTexturesBottomRight;
		Vec2 southTexturesTopRight;
		Vec2 southTexturesTopLeft;
		CalculateOrientedFaceUVs(
			BLOCK_RENDER_FACE_SOUTH, orientation.m_axis,
			northTextureUVBox, eastTextureUVBox, southTextureUVBox,
			westTextureUVBox, topTextureUVBox, bottomTextureUVBox,
			orientation.m_localSouthRotation,
			southTexturesBottomLeft, southTexturesBottomRight,
			southTexturesTopRight, southTexturesTopLeft);

		// West face UVs
		Vec2 westTexturesBottomLeft;
		Vec2 westTexturesBottomRight;
		Vec2 westTexturesTopRight;
		Vec2 westTexturesTopLeft;
		CalculateOrientedFaceUVs(
			BLOCK_RENDER_FACE_WEST, orientation.m_axis,
			northTextureUVBox, eastTextureUVBox, southTextureUVBox,
			westTextureUVBox, topTextureUVBox, bottomTextureUVBox,
			orientation.m_localWestRotation,
			westTexturesBottomLeft, westTexturesBottomRight,
			westTexturesTopRight, westTexturesTopLeft);

		// Top face UVs
		Vec2 topTexturesBottomLeft;
		Vec2 topTexturesBottomRight;
		Vec2 topTexturesTopRight;
		Vec2 topTexturesTopLeft;
		CalculateOrientedFaceUVs(
			BLOCK_RENDER_FACE_TOP, orientation.m_axis,
			northTextureUVBox, eastTextureUVBox, southTextureUVBox,
			westTextureUVBox, topTextureUVBox, bottomTextureUVBox,
			orientation.m_localTopRotation,
			topTexturesBottomLeft, topTexturesBottomRight,
			topTexturesTopRight, topTexturesTopLeft);

		// Bottom face UVs
		Vec2 bottomTexturesBottomLeft;
		Vec2 bottomTexturesBottomRight;
		Vec2 bottomTexturesTopRight;
		Vec2 bottomTexturesTopLeft;
		CalculateOrientedFaceUVs(
			BLOCK_RENDER_FACE_BOTTOM, orientation.m_axis,
			northTextureUVBox, eastTextureUVBox, southTextureUVBox,
			westTextureUVBox, topTextureUVBox, bottomTextureUVBox,
			orientation.m_localBottomRotation,
			bottomTexturesBottomLeft, bottomTexturesBottomRight,
			bottomTexturesTopRight, bottomTexturesTopLeft);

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
	void AddGrassSideOverlayVerts(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, Rgba8 const& tint, IntVec2 const& spriteSheetDimensions, BlockMetadata const* blockMetadata)
	{
		float const OVERLAY_OFFSET = 0.0001f;

		int spriteSheetDimensionsX = spriteSheetDimensions.x;
		int spriteSheetDimensionsY = spriteSheetDimensions.y;

		IntVec2 grassSideOverlaySpriteCoords = IntVec2(1, 1);

		Vec2 textureMins = Vec2((float)grassSideOverlaySpriteCoords.x / (float)spriteSheetDimensionsX, (float)grassSideOverlaySpriteCoords.y / (float)spriteSheetDimensionsY);
		Vec2 textureMaxs = Vec2((float)(grassSideOverlaySpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)(grassSideOverlaySpriteCoords.y + 1) / (float)spriteSheetDimensionsY);

		AABB2 const overlayUVBox(textureMins, textureMaxs);
		Vec2 bottomLeft;
		Vec2 bottomRight;
		Vec2 topRight;
		Vec2 topLeft;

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
			CalculateOrientedFaceUVs(
				BLOCK_RENDER_FACE_WEST, BLOCK_AXIS_Z,
				overlayUVBox, overlayUVBox, overlayUVBox,
				overlayUVBox, overlayUVBox, overlayUVBox,
				blockMetadata ? blockMetadata->m_localWestRotation : BLOCK_ROTATION_0,
				bottomLeft, bottomRight, topRight, topLeft);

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
			CalculateOrientedFaceUVs(
				BLOCK_RENDER_FACE_EAST, BLOCK_AXIS_Z,
				overlayUVBox, overlayUVBox, overlayUVBox,
				overlayUVBox, overlayUVBox, overlayUVBox,
				blockMetadata ? blockMetadata->m_localEastRotation : BLOCK_ROTATION_0,
				bottomLeft, bottomRight, topRight, topLeft);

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
			CalculateOrientedFaceUVs(
				BLOCK_RENDER_FACE_SOUTH, BLOCK_AXIS_Z,
				overlayUVBox, overlayUVBox, overlayUVBox,
				overlayUVBox, overlayUVBox, overlayUVBox,
				blockMetadata ? blockMetadata->m_localSouthRotation : BLOCK_ROTATION_0,
				bottomLeft, bottomRight, topRight, topLeft);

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
			CalculateOrientedFaceUVs(
				BLOCK_RENDER_FACE_NORTH, BLOCK_AXIS_Z,
				overlayUVBox, overlayUVBox, overlayUVBox,
				overlayUVBox, overlayUVBox, overlayUVBox,
				blockMetadata ? blockMetadata->m_localNorthRotation : BLOCK_ROTATION_0,
				bottomLeft, bottomRight, topRight, topLeft);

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

		Vec3 westLight		= GetFaceLight(blockIterator.GetWestNeighbor(), 230);
		Vec3 eastLight		= GetFaceLight(blockIterator.GetEastNeighbor(), 230);
		Vec3 southLight		= GetFaceLight(blockIterator.GetSouthNeighbor(), 200);
		Vec3 northLight		= GetFaceLight(blockIterator.GetNorthNeighbor(), 200);
		Vec3 bottomLight	= GetFaceLight(blockIterator.GetBottomNeighbor(), 255);
		
		bool isAboveWorld = localZ == CHUNK_MAX_Z;
		Vec3 topLight		= GetFaceLight(blockIterator.GetTopNeighbor(), 255, isAboveWorld);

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

	//-------------------------------------------------------------------------
	void RenderBlockPreview(World* world, std::vector<BlockHistoryChange> const& changes, size_t maxPreviewBlocks)
	{
		if (!world)												return;
		if (changes.empty())									return;
		if (!world->m_spriteSheet)								return;
		if (!world->m_spritesheetTexture)						return;
		if (world->m_spriteSheet->GetSpritesPerRow() <= 0)		return;
		if (world->m_spriteSheet->GetSpritesPerColumn() <= 0)	return;
		
		std::vector<VertexPCUTBN> verts;
		std::vector<VertexPCUTBN> overlayVerts;
		std::vector<unsigned int> indexes;
		std::vector<unsigned int>overlayIndexes;

		// Fall back to complete bounds rather than displaying a misleading subset.
		if (changes.size() > maxPreviewBlocks)
		{
			IntVec3 mins = changes.front().m_globalCoords;
			IntVec3 maxs = mins;
			for (BlockHistoryChange const& change : changes)
			{
				IntVec3 const& coords = change.m_globalCoords;
				if (coords.x < mins.x)			mins.x = coords.x;
				if (coords.y < mins.y)			mins.y = coords.y;
				if (coords.z < mins.z)			mins.z = coords.z;
				if (coords.x > maxs.x)			maxs.x = coords.x;
				if (coords.y > maxs.y)			maxs.y = coords.y;
				if (coords.z > maxs.z)			maxs.z = coords.z;
			}
			std::vector<Vertex> boundsVerts;
			Vec3 boundsMins = Vec3((float)mins.x, (float)mins.y, (float)mins.z);
			Vec3 boundsMaxs = Vec3((float)maxs.x + 1.f, (float)maxs.y + 1.f, (float)maxs.z + 1.f);

			Rgba8 boundsColor = GetPreviewChangeColor(changes.front());
			for (BlockHistoryChange const& change : changes)
			{
				if (!(GetPreviewChangeColor(change) == boundsColor))
				{
					boundsColor = Rgba8::WHITE;
					break;
				}
			}
			AddVertsForAABB3D(boundsVerts, AABB3(boundsMins, boundsMaxs), boundsColor);
			g_engine->m_renderer->BindShader(nullptr);
			g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
			g_engine->m_renderer->BindTexture(nullptr);
			g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);
			g_engine->m_renderer->DrawVertexArray((int)boundsVerts.size(), boundsVerts.data());
			g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
			return;
		}

		for (BlockHistoryChange const& change : changes)
		{
			bool isReplacedByAir = change.m_afterChange.m_blockID == AIR;

			BlockState const& state = isReplacedByAir ? change.m_beforeChange : change.m_afterChange;
			if (state.m_blockID == AIR) continue;

			IntVec3 const& coords = change.m_globalCoords;
			float minOffset = 0.002f;
			float maxOffset = 1.002f;
			Vec3 mins = Vec3((float)coords.x - minOffset, (float)coords.y - minOffset, (float)coords.z - minOffset);
			Vec3 maxs = Vec3((float)coords.x + maxOffset, (float)coords.y + maxOffset, (float)coords.z + maxOffset);

			int firstVertex = (int)verts.size();
			int firstOverlayVertex = (int)overlayVerts.size();
			AddPreviewBlock(world, state, coords, AABB3(mins, maxs), verts, indexes, overlayVerts, overlayIndexes);

			Rgba8 previewColor = GetPreviewChangeColor(change);
			for (int index = firstVertex; index < (int)verts.size(); index++)
			{
				verts[index].m_color = previewColor;
			}
			for (int index = firstOverlayVertex; index < (int)overlayVerts.size(); index++)
			{
				overlayVerts[index].m_color = previewColor;
			}
		}

		// Default shader preserves appearance colors instead of decoding world light.
		g_engine->m_renderer->BindShader(nullptr);
		g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8(255, 255, 255, 110));
		g_engine->m_renderer->BindTexture(world->m_spritesheetTexture);
		g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
		g_engine->m_renderer->SetDepthMode(DepthMode::READ_ONLY_LESS_EQUAL);
		g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
		DrawPreviewMesh(verts, indexes);
		DrawPreviewMesh(overlayVerts, overlayIndexes);
		g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
		g_engine->m_renderer->BindTexture(nullptr);
		g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	}

	//-------------------------------------------------------------------------
	void AddPreviewBlock(World* world, BlockState const& blockState, IntVec3 const& sourceCoords, AABB3 const& blockBounds, std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, std::vector<VertexPCUTBN>& overlayVerts, std::vector<unsigned int>& overlayIndexes)
	{
		if (!world) return;

		SpriteSheet const* spriteSheet = world->m_spriteSheet;
		if (!spriteSheet) return;

		Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(sourceCoords));
		TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(sourceCoords) : nullptr;
		BiomeType biomeType = column ? column->m_biomeType : BiomeType::PLAINS;
		AddPreviewBlock(*world, blockState, biomeType, *spriteSheet, blockBounds, verts, indexes, overlayVerts, overlayIndexes);
	}

	//-------------------------------------------------------------------------
	void AddPreviewBlock(World const& world, BlockState const& blockState, BiomeType biomeType, SpriteSheet const& spriteSheet, AABB3 const& blockBounds, std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, std::vector<VertexPCUTBN>& overlayVerts, std::vector<unsigned int>& overlayIndexes)
	{
		int spriteSheetDimensionsX = spriteSheet.GetSpritesPerRow();
		int spriteSheetDimensionsY = spriteSheet.GetSpritesPerColumn();
		if (spriteSheetDimensionsX <= 0 || spriteSheetDimensionsY <= 0) return;

		BlockDefinition const* definition = BlockDefinition::GetByID((int)blockState.m_blockID);
		if (!definition) return;
		BlockDefinition const& blockDefinition = *definition;
		unsigned char blockVariant = blockState.m_variant;
		IntVec2 topSpriteCoords = blockDefinition.m_topSpriteCoords;
		IntVec2 bottomSpriteCoords = blockDefinition.m_bottomSpriteCoords;
		IntVec2 northSpriteCoords = blockDefinition.m_northSpriteCoords;
		IntVec2 southSpriteCoords = blockDefinition.m_southSpriteCoords;
		IntVec2 eastSpriteCoords = blockDefinition.m_eastSpriteCoords;
		IntVec2 westSpriteCoords = blockDefinition.m_westSpriteCoords;

		BlockVariantDefinition const* variantDefinition = blockDefinition.GetByVariant(blockVariant);

		if (variantDefinition)
		{
			topSpriteCoords = variantDefinition->m_topSpriteCoords;
			bottomSpriteCoords = variantDefinition->m_bottomSpriteCoords;
			northSpriteCoords = variantDefinition->m_northSpriteCoords;
			southSpriteCoords = variantDefinition->m_southSpriteCoords;
			eastSpriteCoords = variantDefinition->m_eastSpriteCoords;
			westSpriteCoords = variantDefinition->m_westSpriteCoords;
		}

		Vec2 topMins = Vec2((float)topSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(topSpriteCoords.y) / (float)spriteSheetDimensionsY);
		Vec2 topMaxs = Vec2(((float)topSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)topSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

		Vec2 bottomMins = Vec2((float)bottomSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(bottomSpriteCoords.y) / (float)spriteSheetDimensionsY);
		Vec2 bottomMaxs = Vec2(((float)bottomSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)bottomSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

		Vec2 westMins = Vec2((float)westSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(westSpriteCoords.y) / (float)spriteSheetDimensionsY);
		Vec2 westMaxs = Vec2(((float)westSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)westSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

		Vec2 eastMins = Vec2((float)eastSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(eastSpriteCoords.y) / (float)spriteSheetDimensionsY);
		Vec2 eastMaxs = Vec2(((float)eastSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)eastSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

		Vec2 northMins = Vec2((float)northSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(northSpriteCoords.y) / (float)spriteSheetDimensionsY);
		Vec2 northMaxs = Vec2(((float)northSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)northSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

		Vec2 southMins = Vec2((float)southSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(southSpriteCoords.y) / (float)spriteSheetDimensionsY);
		Vec2 southMaxs = Vec2(((float)southSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)southSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

		AABB2 topUVs = AABB2(topMins, topMaxs);
		AABB2 bottomUVs = AABB2(bottomMins, bottomMaxs);
		AABB2 westUVs = AABB2(westMins, westMaxs);
		AABB2 eastUVs = AABB2(eastMins, eastMaxs);
		AABB2 northUVs = AABB2(northMins, northMaxs);
		AABB2 southUVs = AABB2(southMins, southMaxs);

		Block block;
		block.m_blockID = blockState.m_blockID;
		block.m_variant = blockState.m_variant;
		Rgba8 baseTint, topTint, grassTint;

		BlockMetadata const* metadata = blockState.m_hasMetadata ? &blockState.m_metadata : nullptr;
		BlockRenderingUtils::ResolveBlockTints(world, block, biomeType, metadata, baseTint, topTint, grassTint);
		BlockRenderingUtils::AddBlockFaces(verts, indexes, blockBounds, topUVs, bottomUVs, northUVs, southUVs, westUVs, eastUVs, true, true, true, true, true, true, baseTint, topTint, metadata);
		if (block.m_blockID == GRASS_BLOCK)
		{
			BlockRenderingUtils::AddGrassSideOverlayVerts(overlayVerts, overlayIndexes, blockBounds, true, true, true, true, grassTint, IntVec2(spriteSheetDimensionsX, spriteSheetDimensionsY), metadata);
		}
	}

	//-------------------------------------------------------------------------
	void DrawGlass(std::vector<std::vector<VertexPCUTBN> const*> const& meshes, Camera const& camera)
	{
		if (meshes.empty()) return;

		Vec3 cameraForward = camera.GetCameraToWorldTransform().GetIBasis3D();
		Vec3 cameraPosition = camera.GetPosition();
		std::vector<VertexPCUTBN const*> visibleFaces;
		std::vector<std::pair<float, size_t>> facesByDepth;
		for (std::vector<VertexPCUTBN> const* mesh : meshes)
		{
			for (size_t firstVertex = 0; firstVertex + 3 < mesh->size(); firstVertex += 4)
			{
				VertexPCUTBN const* face = mesh->data() + firstVertex;
				Vec3 center = (face[0].m_position + face[2].m_position) * 0.5f;
				Vec3 toCamera = cameraPosition - center;
				if (DotProduct3D(toCamera, face[0].m_normal) <= 0.f) continue;

				float depth = DotProduct3D(center - cameraPosition, cameraForward);
				facesByDepth.emplace_back(depth, visibleFaces.size());
				visibleFaces.push_back(face);
			}
		}

		if (facesByDepth.empty()) return;

		std::sort(facesByDepth.begin(), facesByDepth.end());
		std::vector<VertexPCUTBN> verts;
		verts.reserve(facesByDepth.size() * 6);
		unsigned int const triangleIndices[6] = { 0, 1, 2, 0, 2, 3 };
		for (std::vector<std::pair<float, size_t>>::const_reverse_iterator face = facesByDepth.rbegin(); face != facesByDepth.rend(); ++face)
		{
			for (unsigned int vertexIndex : triangleIndices)
			{
				verts.push_back(visibleFaces[face->second][vertexIndex]);
			}
		}

		g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	}

	//-------------------------------------------------------------------------
	void DrawPreviewMesh(std::vector<VertexPCUTBN> const& verts, std::vector<unsigned int> const& indexes)
	{
		if (verts.empty())		return;
		if (indexes.empty())	return;

		unsigned int vertexBytes = (unsigned int)verts.size() * sizeof(VertexPCUTBN);
		unsigned int indexBytes = (unsigned int)indexes.size() * sizeof(unsigned int);

		VertexBuffer* vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBytes, sizeof(VertexPCUTBN), "Block Preview");
		IndexBuffer* indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBytes, "Block Preview Indices");

		g_engine->m_renderer->CopyCPUToGPU(verts.data(), vertexBytes, vertexBuffer);
		g_engine->m_renderer->CopyCPUToGPU(indexes.data(), indexBytes, indexBuffer);
		g_engine->m_renderer->DrawIndexedVertexBuffer(vertexBuffer, indexBuffer, (int)indexes.size());

		delete indexBuffer;
		delete vertexBuffer;
	}

	//-------------------------------------------------------------------------
	Rgba8 GetPreviewChangeColor(BlockHistoryChange const& change)
	{
		BlockState const& before = change.m_beforeChange;
		BlockState const& after = change.m_afterChange;

		if (before.m_blockID == AIR && after.m_blockID != AIR) return Rgba8(127, 255, 255, 255);
		if (before.m_blockID != AIR && after.m_blockID == AIR) return Rgba8::RED;
		if (before.m_blockID != after.m_blockID) return Rgba8::MAGENTA;
		if (!AreBlockStatesEqual(before, after)) return Rgba8::ORANGE;
		return Rgba8::WHITE;
	}
}