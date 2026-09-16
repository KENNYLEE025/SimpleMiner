#pragma once

#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"

//-------------------------------------------------------------------------
struct BlockRaycastResult
{
	bool	m_didImpact = false;
	float	m_impactDistance = 0.f;

	Vec3	m_impactPosition = Vec3::ZERO;
	Vec3	m_impactNormal = Vec3::ZERO;

	// Coordinate of the solid voxel entered by the ray.
	IntVec3	m_impactBlockCoords = IntVec3::ZERO;
	
	// Coordinate of the voxel immediately before the impact voxel.
	// Useful for placing blocks adjacent to the impacted face.
	IntVec3	m_previousBlockCoords = IntVec3::ZERO;		//TODO: Maybe depricate
};