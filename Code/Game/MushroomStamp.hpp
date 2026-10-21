#pragma once

#include "Game/Block.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

//-------------------------------------------------------------------------
enum class MushroomType
{
	RED,
	BROWN
};

//-------------------------------------------------------------------------
struct MushroomStampBlock
{
	IntVec3 m_localCoords = IntVec3::ZERO;

	BlockID m_blockID = AIR;
	unsigned char m_variant = 0;
};

//-------------------------------------------------------------------------
struct MushroomStamp
{
	std::vector<MushroomStampBlock> m_blocks;
};

//-------------------------------------------------------------------------
MushroomStamp CreateMushroomStamp(MushroomStamp mushroomType);

//-------------------------------------------------------------------------
void AddMushroomStampBlock(MushroomStamp& mushroomStamp, IntVec3 localCoords, BlockID blockID, unsigned char variant);
void AddMushroomTrunk(MushroomStamp& mushroomStamp, IntVec3 localCoords, int trunkHeight, unsigned char variant);
void AddMushroomLayer(MushroomStamp& mushroomStamp, IntVec3 localCoords, int radius, unsigned char variant);
void AddMushroomRing(MushroomStamp& mushroomStamp, IntVec3 localCoords, int radius, unsigned char variant);

//-------------------------------------------------------------------------
MushroomStamp CreateRedMushroomStamp_Normal();
MushroomStamp CreateBrownMushroomStamp_Normal();