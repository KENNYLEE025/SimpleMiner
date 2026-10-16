#pragma once

#include "Game/Block.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

//-------------------------------------------------------------------------
struct CactusStampBlock
{
	IntVec3 m_localCoords = IntVec3::ZERO;
	BlockID m_blockID = CACTUS;
};

//-------------------------------------------------------------------------
struct CactusStamp
{
	std::vector<CactusStampBlock> m_blocks;
};

//-------------------------------------------------------------------------
CactusStamp CreateCactusStamp(int height);