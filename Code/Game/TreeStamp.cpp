#include "Game/TreeStamp.hpp"

#include "Game/App.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"
#include "ThirdParty/Noise/SmoothNoise.hpp"


//-------------------------------------------------------------------------
void AddTreeStampBlock(TreeStamp& treeStamp, IntVec3 localCoords, BlockID blockID, unsigned char variant)
{
	treeStamp.m_blocks.push_back({ localCoords, blockID, variant });
}

//-------------------------------------------------------------------------
void AddTreeTrunk(TreeStamp& treeStamp, IntVec3 localCoords, int trunkHeight, unsigned char woodVariant)
{
	for (int z = 0; z < trunkHeight; z++)
	{
		AddTreeStampBlock(treeStamp, localCoords + IntVec3(0, 0, z), WOOD, woodVariant);
	}
}

//-------------------------------------------------------------------------
void AddTreeLeafLayer(TreeStamp& treeStamp, IntVec3 localCoords, int radius, unsigned char leafVariant, float cornerChance)
{
	for (int y = -radius; y <= radius; y++)
	{
		for (int x = -radius; x <= radius; x++)
		{
			bool isCorner = (x == -radius || x == radius) && (y == -radius || y == radius);

			if (isCorner)
			{
				if (cornerChance <= 0.f)	continue;
				if (cornerChance < 1.f && g_rng->RollRandomFloatZeroToOne() >= cornerChance)	continue;
			}

			IntVec3 coords = IntVec3(localCoords.x + x, localCoords.y + y, localCoords.z);
			AddTreeStampBlock(treeStamp, coords, LEAVES, leafVariant);
		}
	}
}

//-------------------------------------------------------------------------
void AddTreeLeafLayer2x2(TreeStamp& treeStamp, IntVec3 localCoords, int radius, unsigned char leafVariant)
{
	for (int y = -radius; y <= radius + 1; y++)
	{
		for (int x = -radius; x <= radius + 1; x++)
		{
			bool isCornerX = (x == -radius || x == radius + 1);
			bool isCornerY = (y == -radius || y == radius + 1);

			if (radius >= 2 && isCornerX && isCornerY)	continue;

			IntVec3 coords = IntVec3(localCoords.x + x, localCoords.y + y, localCoords.z);
			AddTreeStampBlock(treeStamp, coords, LEAVES, leafVariant);
		}
	}
}

//-------------------------------------------------------------------------
void RotateTreeStamp(TreeStamp& treeStamp, int quarterTurns, bool has2x2Trunk)
{
	// Pivot: (0, 0) for 1x1 trunks; (0.5, 0.5) for 2x2 trunks.
	int pivotOffset = has2x2Trunk ? 1 : 0;

	for (int blockIndex = 0; blockIndex < (int)treeStamp.m_blocks.size(); blockIndex++)
	{
		IntVec3& localCoords = treeStamp.m_blocks[blockIndex].m_localCoords;

		for (int turn = 0; turn < quarterTurns; turn++)
		{
			int previousX = localCoords.x;
			localCoords.x = pivotOffset - localCoords.y;
			localCoords.y = previousX;
		}
	}
}

//-------------------------------------------------------------------------
TreeStamp CreateTreeStamp(TreeType treeType)
{
	switch (treeType)
	{
		case TreeType::OAK_NORMAL:			return CreateOakTreeStamp_Normal();
		case TreeType::OAK_BALLOON:			return CreateOakTreeStamp_Balloon();
		case TreeType::OAK_SWAMP:			return CreateOakTreeStamp_Swamp();

		case TreeType::SPRUCE_NORMAL:		return CreateSpruceTreeStamp_Normal();
		case TreeType::SPRUCE_MATCHSTICK:	return CreateSpruceTreeStamp_Matchstick();
		case TreeType::SPRUCE_LOLLIPOP:		return CreateSpruceTreeStamp_Lollipop();
		case TreeType::SPRUCE_LARGE:		return CreateSpruceTreeStamp_Large();

		case TreeType::BIRCH_NORMAL:		return CreateBirchTreeStamp_Normal();

		case TreeType::JUNGLE_NORMAL:		return CreateJungleTreeStamp_Normal();
		case TreeType::JUNGLE_BUSH:			return CreateJungleTreeStamp_Bush();
		case TreeType::JUNGLE_LARGE:		return CreateJungleTreeStamp_Large();

		case TreeType::ACACIA_NORMAL:		return CreateAcaciaTreeStamp_Normal();

		case TreeType::DARK_OAK_NORMAL:		return CreateDarkOakTreeStamp_Normal();

		default:							return TreeStamp();
	}
}

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 5;	// Default: 5
	unsigned char woodVariant = 0;
	unsigned char leafVariant = 0;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 1, leafVariant, 0.75f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp_Balloon()
{
	TreeStamp treeStamp;

	int trunkHeight = 4;
	unsigned char woodVariant = 0;
	unsigned char leafVariant = 0;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 2), 1, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 1, leafVariant, 1.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp_Swamp()
{
	TreeStamp treeStamp;

	int trunkHeight = 6;
	unsigned char woodVariant = 0;
	unsigned char leafVariant = 0;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 3, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 3, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 8;
	unsigned char woodVariant = 1;
	unsigned char leafVariant = 1;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 1, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 8), 1, leafVariant, 0.f);

	AddTreeStampBlock(treeStamp, IntVec3(0, 0, 9), LEAVES, leafVariant);
	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Matchstick()
{
	TreeStamp treeStamp;

	int trunkHeight = 9;
	unsigned char woodVariant = 1;
	unsigned char leafVariant = 1;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 8), 1, leafVariant, 0.f);
	AddTreeStampBlock(treeStamp, IntVec3(0, 0, 9), LEAVES, leafVariant);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Lollipop()
{
	TreeStamp treeStamp;

	int trunkHeight = 7;
	unsigned char woodVariant = 1;
	unsigned char leafVariant = 1;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, leafVariant, 1.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, leafVariant, 0.f);
	AddTreeStampBlock(treeStamp, IntVec3(0, 0, 8), LEAVES, leafVariant);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateBirchTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 5;
	unsigned char woodVariant = 2;
	unsigned char leafVariant = 2;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 1, leafVariant, 0.75f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateJungleTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 7;
	unsigned char woodVariant = 3;
	unsigned char leafVariant = 3;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, leafVariant, 0.75f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 8), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateJungleTreeStamp_Bush()
{
	TreeStamp treeStamp;

	int trunkHeight = 1;
	unsigned char woodVariant = 3;
	unsigned char leafVariant = 0;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 0), 1, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 1), 2, leafVariant, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 2), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateAcaciaTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 4;
	unsigned char woodVariant = 4;
	unsigned char leafVariant = 4;

	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, woodVariant);

	// Angled trunk
	AddTreeStampBlock(treeStamp, IntVec3(1, 0, 4), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(2, 0, 5), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(3, 0, 6), WOOD, woodVariant);

	// Main canopy
	AddTreeLeafLayer(treeStamp, IntVec3(3, 0, 7), 3, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(3, 0, 8), 2, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateJungleTreeStamp_Large()
{
	TreeStamp treeStamp;

	int trunkHeight = 22;
	unsigned char woodVariant = 3;
	unsigned char leafVariant = 3;

	// Main 2x2 trunk
	for (int y = 0; y < 2; y++)
	{
		for (int x = 0; x < 2; x++)
		{
			AddTreeTrunk(treeStamp, IntVec3(x, y, 0), trunkHeight, woodVariant);
		}
	}

	// Main canopy
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 19), 2, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 20), 3, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 21), 3, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 22), 2, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 23), 1, leafVariant);

	// East branch
	AddTreeStampBlock(treeStamp, IntVec3(2, 0, 15), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(3, 0, 16), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(4, 0, 17), WOOD, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(4, 0, 17), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(4, 0, 18), 1, leafVariant, 0.f);

	// West branch
	AddTreeStampBlock(treeStamp, IntVec3(-1, 1, 12), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(-2, 1, 13), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(-3, 1, 14), WOOD, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(-3, 1, 14), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(-3, 1, 15), 1, leafVariant, 0.f);

	// North branch
	AddTreeStampBlock(treeStamp, IntVec3(0, 2, 17), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(0, 3, 18), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(0, 4, 19), WOOD, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 4, 19), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 4, 20), 1, leafVariant, 0.f);

	// South branch
	AddTreeStampBlock(treeStamp, IntVec3(1, -1, 10), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(1, -2, 11), WOOD, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(1, -3, 12), WOOD, woodVariant);

	AddTreeLeafLayer(treeStamp, IntVec3(1, -3, 12), 2, leafVariant, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(1, -3, 13), 1, leafVariant, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateDarkOakTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 7;
	unsigned char woodVariant = 5;
	unsigned char leafVariant = 5;

	// Main 2x2 trunk
	for (int y = 0; y < 2; y++)
	{
		for (int x = 0; x < 2; x++)
		{
			AddTreeTrunk(treeStamp, IntVec3(x, y, 0), trunkHeight, woodVariant);
		}
	}

	// Broad, relatively flat canopy
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 6), 3, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 7), 3, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 8), 2, leafVariant);

	// West branch beneath the canopy
	AddTreeTrunk(treeStamp, IntVec3(-1, 1, 4), 3, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(-2, 1, 6), WOOD, woodVariant);

	// East branch beneath the canopy
	AddTreeTrunk(treeStamp, IntVec3(2, 0, 5), 2, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(3, 0, 6), WOOD, woodVariant);

	// North branch beneath the canopy
	AddTreeTrunk(treeStamp, IntVec3(0, 2, 4), 3, woodVariant);
	AddTreeStampBlock(treeStamp, IntVec3(0, 3, 6), WOOD, woodVariant);

	// South branch beneath the canopy
	AddTreeTrunk(treeStamp, IntVec3(1, -1, 5), 2, woodVariant);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Large()
{
	TreeStamp treeStamp;

	int trunkHeight = 12;
	unsigned char woodVariant = 1;
	unsigned char leafVariant = 1;

	// Main 2x2 trunk
	for (int y = 0; y < 2; y++)
	{
		for (int x = 0; x < 2; x++)
		{
			AddTreeTrunk(treeStamp, IntVec3(x, y, 0), trunkHeight, woodVariant);
		}
	}

	// Canopy
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 7), 3, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 8), 4, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 9), 2, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 10), 3, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 11), 1, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 12), 2, leafVariant);

	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 13), 0, leafVariant);
	AddTreeLeafLayer2x2(treeStamp, IntVec3(0, 0, 14), 0, leafVariant);

	return treeStamp;
}