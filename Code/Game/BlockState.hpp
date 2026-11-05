#pragma once

#include "Game/Block.hpp"
#include "Game/BlockMetadata.hpp"

//-------------------------------------------------------------------------
struct BlockState
{
	BlockID m_blockID = AIR;
	unsigned char m_variant = 0;

	bool m_hasMetadata = false;
	BlockMetadata m_metadata;
};

//-------------------------------------------------------------------------
//TODO Maybe make this in BlockState.cpp
inline bool AreBlockStatesEqual(BlockState const& stateA, BlockState const& stateB)
{
	if (stateA.m_blockID != stateB.m_blockID)								return false;
	if (stateA.m_variant != stateB.m_variant)								return false;
	if (stateA.m_hasMetadata != stateB.m_hasMetadata)						return false;

	if (!stateA.m_hasMetadata)												return true;

	BlockMetadata const& metadataA = stateA.m_metadata;
	BlockMetadata const& metadataB = stateB.m_metadata;

	if (metadataA.m_axis != metadataB.m_axis) return false;

	if (metadataA.m_hasTintOverride != metadataB.m_hasTintOverride)			return false;

	if (metadataA.m_tint.r != metadataB.m_tint.r)							return false;
	if (metadataA.m_tint.g != metadataB.m_tint.g)							return false;
	if (metadataA.m_tint.b != metadataB.m_tint.b)							return false;
	if (metadataA.m_tint.a != metadataB.m_tint.a)							return false;

	if (metadataA.m_temperature != metadataB.m_temperature)					return false;
	if (metadataA.m_humidity != metadataB.m_humidity)						return false;

	if (metadataA.m_localNorthRotation != metadataB.m_localNorthRotation)	return false;
	if (metadataA.m_localSouthRotation != metadataB.m_localSouthRotation)	return false;
	if (metadataA.m_localWestRotation != metadataB.m_localWestRotation)		return false;
	if (metadataA.m_localEastRotation != metadataB.m_localEastRotation)		return false;
	if (metadataA.m_localTopRotation != metadataB.m_localTopRotation)		return false;
	if (metadataA.m_localBottomRotation != metadataB.m_localBottomRotation) return false;

	return true;
}