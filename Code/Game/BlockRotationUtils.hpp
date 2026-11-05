#pragma once

#include "Game/BlockMetadata.hpp"

struct BlockState;

//------------------------------------------------------------------------------------------------------------------------
class BlockRotationUtils
{
public:
	static int GetQuarterTurns(BlockFaceRotation blockRotation);
	static BlockFaceRotation AddRotation(BlockFaceRotation blockRotation, int rotationDegress);
	static BlockFaceRotation* GetFaceRotation(BlockMetadata& blockMetadata, char face);
	static bool GetRotateFaceStatus(BlockState& blockState, char face, int rotationDegrees);
	static bool GetStatusForSetAxis(BlockState& blockState, BlockAxis blockAxis);
};