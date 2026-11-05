#pragma once

#include "Engine/Core/Rgba8.hpp"

#include <cstdint>

//-------------------------------------------------------------------------
enum BlockFaceRotation : uint8_t
{
	INVALID_ROTATION,
	BLOCK_ROTATION_0,
	BLOCK_ROTATION_90,
	BLOCK_ROTATION_180,
	BLOCK_ROTATION_270
};

//-------------------------------------------------------------------------
enum BlockAxis : uint8_t
{
	BLOCK_AXIS_Z = 0,
	BLOCK_AXIS_X,
	BLOCK_AXIS_Y
};

//-------------------------------------------------------------------------
struct BlockMetadata
{
	Rgba8 m_tint = Rgba8::WHITE;
	float m_temperature = 0.f;	// TODO Check if we really need this
	float m_humidity = 0.f;		// TODO Check if we really need this
	bool m_hasTintOverride = false;

	BlockAxis m_axis = BLOCK_AXIS_Z;

	BlockFaceRotation m_localNorthRotation	= BLOCK_ROTATION_0;
	BlockFaceRotation m_localSouthRotation	= BLOCK_ROTATION_0;
	BlockFaceRotation m_localWestRotation	= BLOCK_ROTATION_0;
	BlockFaceRotation m_localEastRotation	= BLOCK_ROTATION_0;
	BlockFaceRotation m_localTopRotation	= BLOCK_ROTATION_0;
	BlockFaceRotation m_localBottomRotation = BLOCK_ROTATION_0;
};