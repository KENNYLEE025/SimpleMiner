#pragma once

#include "Game/Block.hpp"
#include "Game/BlockMetaData.hpp"
#include "Game/BlockState.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BlockSelection
{
	IntVec3 m_dimensions = IntVec3::ZERO;

	IntVec3 m_sourceWorldMins = IntVec3::ZERO;
	IntVec3 m_sourceWorldMaxs = IntVec3::ZERO;

	std::vector<BlockState> m_blockProperties;
};