#include "Game/TreeStamp.hpp"

#include "Game/App.hpp"
#include "Engine/Math/RandomNumberGenerator.hpp"

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp()
{
	TreeStamp treeStamp;

	// Oak trunk
	for (int z = 0; z <= 4; z++)
	{
		treeStamp.m_blocks.push_back({ IntVec3(0, 0, z), WOOD, 0 });
	}

	// Lower canopy (5x5)
	for (int z = 3; z <= 4; z++)
	{
		for (int y = -2; y <= 2; y++)
		{
			for (int x = -2; x <= 2; x++)
			{
				bool isCorner = (x == -2 || x == 2) && (y == -2 || y == 2);

				// Each corner has a 50% chance of spawning.
				if (isCorner && g_rng->RollRandomFloatZeroToOne() < 0.5f)	continue;

				// Do not replace the trunk.
				if (x == 0 && y == 0)										continue;

				treeStamp.m_blocks.push_back({ IntVec3(x, y, z), LEAVES, 0 });
			}
		}
	}

	// Upper canopy (3x3)
	for (int z = 5; z <= 6; z++)
	{
		for (int y = -1; y <= 1; y++)
		{
			for (int x = -1; x <= 1; x++)
			{
				bool isCorner = (x != 0 && y != 0);

				if (isCorner)
				{
					// Bottom layer: 75% chance of spawning.
					if (z == 5 && g_rng->RollRandomFloatZeroToOne() >= 0.75f)		continue;

					// Top layer: 0% chance of spawning corners.
					if (z == 6)														continue;
				}

				treeStamp.m_blocks.push_back({ IntVec3(x, y, z), LEAVES, 0 });
			}
		}
	}

	return treeStamp;
}

//-------------------------------------------------------------------------
TreeStamp CreateBirchTreeStamp()
{
	TreeStamp treeStamp;

	// Oak trunk
	for (int z = 0; z <= 4; z++)
	{
		treeStamp.m_blocks.push_back({ IntVec3(0, 0, z), WOOD, 2 });
	}

	// Lower canopy (5x5)
	for (int z = 3; z <= 4; z++)
	{
		for (int y = -2; y <= 2; y++)
		{
			for (int x = -2; x <= 2; x++)
			{
				bool isCorner = (x == -2 || x == 2) && (y == -2 || y == 2);

				// Each corner has a 50% chance of spawning.
				if (isCorner && g_rng->RollRandomFloatZeroToOne() < 0.5f)	continue;

				// Do not replace the trunk.
				if (x == 0 && y == 0)										continue;

				treeStamp.m_blocks.push_back({ IntVec3(x, y, z), LEAVES, 2 });
			}
		}
	}

	// Upper canopy (3x3)
	for (int z = 5; z <= 6; z++)
	{
		for (int y = -1; y <= 1; y++)
		{
			for (int x = -1; x <= 1; x++)
			{
				bool isCorner = (x != 0 && y != 0);

				if (isCorner)
				{
					// Bottom layer: 75% chance of spawning.
					if (z == 5 && g_rng->RollRandomFloatZeroToOne() >= 0.75f)		continue;

					// Top layer: 0% chance of spawning corners.
					if (z == 6)														continue;
				}

				treeStamp.m_blocks.push_back({ IntVec3(x, y, z), LEAVES, 2 });
			}
		}
	}

	return treeStamp;
}