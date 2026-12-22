#include "Game/BlockRotationUtils.hpp"

#include "Game/BlockState.hpp"

//-------------------------------------------------------------------------
static char const* const s_faceNames[] = { "north", "east", "south", "west", "top", "bottom" };
static char const* const s_axisNames[] = { "", "x", "y", "z" };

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
	if (turns < 0)		turns += 4;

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
	if (!rotation)						return false;
	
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
	if (metadata.m_axis == blockAxis)			return false;
	
	// Set the axis and return true
	metadata.m_axis = blockAxis;
	blockState.m_metadata = metadata;
	blockState.m_hasMetadata = true;
	return true;
}

//------------------------------------------------------------------------------------------------------------------------
void RotationSettings::ReadRotationValue(EventArgs const& args, std::string const& prefix)
{
	// Reset rotation settings
	*this = RotationSettings();

	std::string axis = args.GetValue(prefix + "axis", "");
	for (int i = 1; i <= 3; i++)
	{
		if (axis == s_axisNames[i])
		{
			m_axis = i;
		}
	}
	for (int i = 0; i < 6; i++)
	{
		int degrees = args.GetValue(prefix + s_faceNames[i], -1);
		if (degrees >= 0 && degrees <= 270 && degrees % 90 == 0)
		{
			m_faces[i] = degrees / 90 + 1;
		}
	}
}

//-------------------------------------------------------------------------
void RotationSettings::Write(EventArgs& args, std::string const& prefix) const
{
	if (m_axis != 0) args.SetValue(prefix + "axis", s_axisNames[m_axis]);
	for (int i = 0; i < 6; i++)
	{
		if (m_faces[i] != 0) args.SetValue(prefix + s_faceNames[i], std::to_string((m_faces[i] - 1) * 90));
	}
}

//-------------------------------------------------------------------------
void RotationSettings::ApplyRotationSettings(BlockState& state) const
{
	if (m_axis != 0)
	{
		BlockAxis axes[] = { BLOCK_AXIS_Z, BLOCK_AXIS_X, BLOCK_AXIS_Y, BLOCK_AXIS_Z };
		state.m_hasMetadata = true;
		state.m_metadata.m_axis = axes[m_axis];
	}
	for (int i = 0; i < 6; i++)
	{
		if (m_faces[i] == 0) continue;
		state.m_hasMetadata = true;
		*BlockRotationUtils::GetFaceRotation(state.m_metadata, s_faceNames[i][0]) = (BlockFaceRotation)((int)BLOCK_ROTATION_0 + m_faces[i] - 1);
	}
}

//-------------------------------------------------------------------------
bool RotationSettings::IsRotationMatching(BlockState const& state) const
{
	BlockMetadata actualMetadata = state.m_hasMetadata ? state.m_metadata : BlockMetadata();
	BlockState expectedMetadata;
	expectedMetadata.m_metadata = actualMetadata;
	ApplyRotationSettings(expectedMetadata);

	if (expectedMetadata.m_metadata.m_axis != actualMetadata.m_axis)
	{
		return false;
	}
	for (int i = 0; i < 6; i++)
	{
		char face = s_faceNames[i][0];
		if (*BlockRotationUtils::GetFaceRotation(actualMetadata, face) != *BlockRotationUtils::GetFaceRotation(expectedMetadata.m_metadata, face)) return false;
	}
	return true;
}
