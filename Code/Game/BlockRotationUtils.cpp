#include "Game/BlockRotationUtils.hpp"
#include "Game/BlockState.hpp"

//------------------------------------------------------------------------------------------------------------------------
int BlockRotationUtils::GetQuarterTurns(BlockFaceRotation blockRotation)
{
	switch (blockRotation)
	{
		case BLOCK_ROTATION_90:		return 1;
		case BLOCK_ROTATION_180:	return 2;
		case BLOCK_ROTATION_270:	return 3;
		default:					return 0;
	}
}

//------------------------------------------------------------------------------------------------------------------------
BlockFaceRotation BlockRotationUtils::AddRotation(BlockFaceRotation blockRotation, int rotationDegress)
{
	int turns = (GetQuarterTurns(blockRotation) + rotationDegress / 90) % 4;
	if (turns < 0) turns += 4;
	BlockFaceRotation const rotations[4] = { BLOCK_ROTATION_0, BLOCK_ROTATION_90, BLOCK_ROTATION_180, BLOCK_ROTATION_270 };
	return rotations[turns];
}

//------------------------------------------------------------------------------------------------------------------------
BlockFaceRotation* BlockRotationUtils::GetFaceRotation(BlockMetadata& blockMetadata, char face)
{
	switch (face)
	{
		case 'n':		return &blockMetadata.m_localNorthRotation;
		case 'e':		return &blockMetadata.m_localEastRotation;
		case 's':		return &blockMetadata.m_localSouthRotation;
		case 'w':		return &blockMetadata.m_localWestRotation;
		case 't':		return &blockMetadata.m_localTopRotation;
		case 'b':		return &blockMetadata.m_localBottomRotation;
		default:		return nullptr;
	}
}

//------------------------------------------------------------------------------------------------------------------------
bool BlockRotationUtils::GetRotateFaceStatus(BlockState& blockState, char face, int rotationDegrees)
{
	if (blockState.m_blockID == AIR)	return false;
	if (rotationDegrees % 90 != 0)		return false;
	if (rotationDegrees % 360 == 0)		return false;

	BlockMetadata metadata = blockState.m_hasMetadata ? blockState.m_metadata : BlockMetadata();
	BlockFaceRotation* rotation = GetFaceRotation(metadata, face);
	if (!rotation)				return false;
	
	// Change the rotation and return true
	*rotation = AddRotation(*rotation, rotationDegrees);
	blockState.m_metadata = metadata;
	blockState.m_hasMetadata = true;
	return true;
}

//------------------------------------------------------------------------------------------------------------------------
bool BlockRotationUtils::GetStatusForSetAxis(BlockState& blockState, BlockAxis blockAxis)
{
	if (blockState.m_blockID == AIR)			return false;
	if (blockAxis > BLOCK_AXIS_Y)				return false;
	if (blockState.m_blockID == GRASS_BLOCK)	return false;

	BlockMetadata metadata = blockState.m_hasMetadata ? blockState.m_metadata : BlockMetadata();
	if (metadata.m_axis == blockAxis) return false;
	
	// Set the axis and return true
	metadata.m_axis = blockAxis;
	blockState.m_metadata = metadata;
	blockState.m_hasMetadata = true;
	return true;
}