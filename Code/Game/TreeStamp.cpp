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

		case TreeType::BIRCH_NORMAL:		return CreateBirchTreeStamp_Normal();

		case TreeType::JUNGLE_NORMAL:		return CreateJungleTreeStamp_Normal();
		case TreeType::JUNGLE_BUSH:			return CreateJungleTreeStamp_Bush();

		case TreeType::ACACIA_NORMAL:		return CreateAcaciaTreeStamp_Normal();

		default:							return TreeStamp();
	}
}

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 5;	// Default: 5
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 0);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 2, 0, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 2, 0, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 1, 0, 0.75f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, 0, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp_Balloon()
{
	TreeStamp treeStamp;

	int trunkHeight = 4;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 0);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 2), 1, 0, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 1, 0, 1.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 1, 0, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp_Swamp()
{
	TreeStamp treeStamp;

	int trunkHeight = 6;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 0);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 2, 0, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 3, 0, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 3, 0, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 2, 0, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, 0, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 8;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 1);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 1, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 2, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 8), 1, 1, 0.f);

	AddTreeStampBlock(treeStamp, IntVec3(0, 0, 9), LEAVES, 1);
	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Matchstick()
{
	TreeStamp treeStamp;

	int trunkHeight = 9;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 1);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 8), 1, 1, 0.f);
	AddTreeStampBlock(treeStamp, IntVec3(0, 0, 9), LEAVES, 1);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Lollipop()
{
	TreeStamp treeStamp;

	int trunkHeight = 7;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 1);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 2, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 2, 1, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, 1, 1.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, 1, 0.f);
	AddTreeStampBlock(treeStamp, IntVec3(0, 0, 8), LEAVES, 1);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateBirchTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 5;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 2);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 3), 2, 2, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 4), 2, 2, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 1, 2, 0.75f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 1, 2, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateJungleTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 7;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 3);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 5), 2, 3, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 6), 2, 3, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 7), 1, 3, 0.75f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 8), 1, 3, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateJungleTreeStamp_Bush()
{
	TreeStamp treeStamp;

	int trunkHeight = 1;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 3);

	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 0), 1, 0, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 1), 2, 0, 0.5f);
	AddTreeLeafLayer(treeStamp, IntVec3(0, 0, 2), 1, 0, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateAcaciaTreeStamp_Normal()
{
	TreeStamp treeStamp;

	int trunkHeight = 4;
	AddTreeTrunk(treeStamp, IntVec3(0, 0, 0), trunkHeight, 4);

	// Angled trunk
	AddTreeStampBlock(treeStamp, IntVec3(1, 0, 4), WOOD, 4);
	AddTreeStampBlock(treeStamp, IntVec3(2, 0, 5), WOOD, 4);
	AddTreeStampBlock(treeStamp, IntVec3(3, 0, 6), WOOD, 4);

	// Main canopy
	AddTreeLeafLayer(treeStamp, IntVec3(3, 0, 7), 3, 4, 0.f);
	AddTreeLeafLayer(treeStamp, IntVec3(3, 0, 8), 2, 4, 0.f);

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateJungleTreeStamp_Large()
{
	return TreeStamp();
}

//-------------------------------------------------------------------------
TreeStamp CreateDarkOakTreeStamp_Normal()
{
	return TreeStamp();
}

//-------------------------------------------------------------------------
TreeStamp CreateSpruceTreeStamp_Large()
{
	return TreeStamp();
}
