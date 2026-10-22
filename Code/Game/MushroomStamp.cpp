#include "Game/MushroomStamp.hpp"

//-------------------------------------------------------------------------
void AddMushroomStampBlock(MushroomStamp& mushroomStamp, IntVec3 localCoords, BlockID blockID, unsigned char variant)
{
	mushroomStamp.m_blocks.push_back({ localCoords, blockID, variant });
}

//-------------------------------------------------------------------------
void AddMushroomTrunk(MushroomStamp& mushroomStamp, IntVec3 localCoords, int trunkHeight, BlockID mushroomBlockType, unsigned char stemVariant)
{
	BlockID validMushroomBlockType = mushroomBlockType;
	if (validMushroomBlockType != RED_MUSHROOM_BLOCK && validMushroomBlockType != BROWN_MUSHROOM_BLOCK)
	{
		validMushroomBlockType = RED_MUSHROOM_BLOCK;
	}

	for (int z = 0; z < trunkHeight; z++)
	{
		AddMushroomStampBlock(mushroomStamp, localCoords + IntVec3(0, 0, z), validMushroomBlockType, stemVariant);
	}
}

//-------------------------------------------------------------------------
void AddMushroomLayer(MushroomStamp& mushroomStamp, IntVec3 localCoords, int radius, BlockID blockID, unsigned char capVariant, bool removeCorners)
{
	for (int y = -radius; y <= radius; y++)
	{
		for (int x = -radius; x <= radius; x++)
		{
			bool isCorner = (x == -radius || x == radius) && (y == -radius || y == radius);
			if (radius > 0 && removeCorners && isCorner) continue;

			IntVec3 coords = localCoords + IntVec3(x, y, 0);
			AddMushroomStampBlock(mushroomStamp, coords, blockID, capVariant);
		}
	}
}

//-------------------------------------------------------------------------
void AddMushroomRing(MushroomStamp& mushroomStamp, IntVec3 localCoords, int radius, BlockID blockID, unsigned char capVariant)
{
	for (int y = -radius; y <= radius; y++)
	{
		for (int x = -radius; x <= radius; x++)
		{
			bool isEdgeX = x == -radius || x == radius;
			bool isEdgeY = y == -radius || y == radius;

			if (!isEdgeX && !isEdgeY) continue;
			if (radius > 0 && isEdgeX && isEdgeY) continue;

			IntVec3 coords = localCoords + IntVec3(x, y, 0);
			AddMushroomStampBlock(mushroomStamp, coords, blockID, capVariant);
		}
	}
}

//-------------------------------------------------------------------------
MushroomStamp CreateMushroomStamp(MushroomType mushroomType)
{
	switch (mushroomType)
	{
		case MushroomType::RED:		return CreateRedMushroomStamp_Normal();
		case MushroomType::BROWN:	return CreateBrownMushroomStamp_Normal();

		default:					return MushroomStamp();
	}
}

//-------------------------------------------------------------------------
MushroomStamp CreateRedMushroomStamp_Normal()
{
	MushroomStamp mushroomStamp;

	int trunkHeight = 5;
	unsigned char stemVariant = 10;
	unsigned char capVariant = 0;

	AddMushroomTrunk(mushroomStamp, IntVec3(0, 0, 0), trunkHeight, RED_MUSHROOM_BLOCK, stemVariant);

	AddMushroomRing(mushroomStamp, IntVec3(0, 0, 3), 2, RED_MUSHROOM_BLOCK, capVariant);
	AddMushroomRing(mushroomStamp, IntVec3(0, 0, 4), 2, RED_MUSHROOM_BLOCK, capVariant);
	AddMushroomRing(mushroomStamp, IntVec3(0, 0, 5), 2, RED_MUSHROOM_BLOCK, capVariant);
	AddMushroomLayer(mushroomStamp, IntVec3(0, 0, 6), 1, RED_MUSHROOM_BLOCK, capVariant, false);

	return mushroomStamp;
}

//-------------------------------------------------------------------------
MushroomStamp CreateBrownMushroomStamp_Normal()
{
	MushroomStamp mushroomStamp;

	int trunkHeight = 6;
	unsigned char stemVariant = 10;
	unsigned char capVariant = 0;

	AddMushroomTrunk(mushroomStamp, IntVec3(0, 0, 0), trunkHeight, BROWN_MUSHROOM_BLOCK, stemVariant);

	AddMushroomLayer(mushroomStamp, IntVec3(0, 0, 6), 3, BROWN_MUSHROOM_BLOCK, capVariant);

	return mushroomStamp;
}