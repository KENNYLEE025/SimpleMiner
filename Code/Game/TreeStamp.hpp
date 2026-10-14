#pragma once

#include "Game/Block.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

//-------------------------------------------------------------------------
enum class TreeType
{
	OAK,
	SPRUCE,
	BIRCH,
	JUNGLE,
};

//-------------------------------------------------------------------------
struct TreeStampBlock
{
	IntVec3 m_localCoords = IntVec3::ZERO;

	BlockID m_blockID = AIR;
	unsigned char m_variant = 0;
};

//-------------------------------------------------------------------------
struct TreeStamp
{
	std::vector<TreeStampBlock> m_blocks;

};

//-------------------------------------------------------------------------
TreeStamp CreateOakTreeStamp();
TreeStamp CreateBirchTreeStamp();