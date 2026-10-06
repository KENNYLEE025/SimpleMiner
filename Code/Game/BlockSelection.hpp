#pragma once

#include "Game/Block.hpp"
#include "Game/BlockMetaData.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BlockProperties
{
	BlockID m_blockID = AIR;
	unsigned char m_variant = 0;

	bool m_hasMetadata = false;
	BlockMetadata m_metadata;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BlockSelection
{
	IntVec3 m_dimensions = IntVec3::ZERO;

	IntVec3 m_sourceWorldMins = IntVec3::ZERO;
	IntVec3 m_sourceWorldMaxs = IntVec3::ZERO;

	std::vector<BlockProperties> m_blockProperties;
};