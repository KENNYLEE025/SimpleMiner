#include "Game/CactusStamp.hpp"

//-------------------------------------------------------------------------
CactusStamp CreateCactusStamp(int height)
{
	CactusStamp cactusStamp;

	if (height <= 0)
	{
		return cactusStamp;
	}

	cactusStamp.m_blocks.reserve(height);

	for (int z = 0; z < height; z++)
	{
		CactusStampBlock stampBlock;
		stampBlock.m_localCoords = IntVec3(0, 0, z);
		stampBlock.m_blockID = CACTUS;

		cactusStamp.m_blocks.push_back(stampBlock);
	}

	return cactusStamp;
}