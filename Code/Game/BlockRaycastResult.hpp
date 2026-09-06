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

	IntVec3	m_impactBlockCoords = IntVec3::ZERO;
	IntVec3	m_previousBlockCoords = IntVec3::ZERO;
};