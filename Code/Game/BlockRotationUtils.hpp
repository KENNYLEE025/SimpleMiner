#pragma once

#include "Game/BlockMetadata.hpp"

#include "Engine/Core/EventSystem.hpp"

struct BlockState;

//------------------------------------------------------------------------------------------------------------------------
struct RotationSettings
{
	int m_axis = 0;
	int m_faces[6] = {};

	void ReadRotationValue(EventArgs const& args, std::string const& prefix);
	void Write(EventArgs& args, std::string const& prefix) const;
	void ApplyRotationSettings(BlockState& state) const;
	bool IsRotationMatching(BlockState const& state) const;
};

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