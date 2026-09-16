#pragma once

#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"

#include <cfloat>

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct VoxelRaycastStepInfo
{
	IntVec3 m_blockCoords = IntVec3::ZERO;

	int m_stepX = 0;
	int m_stepY = 0;
	int m_stepZ = 0;

	float m_tMaxX = FLT_MAX;
	float m_tMaxY = FLT_MAX;
	float m_tMaxZ = FLT_MAX;

	float m_tDeltaX = FLT_MAX;
	float m_tDeltaY = FLT_MAX;
	float m_tDeltaZ = FLT_MAX;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class VoxelRaycastUtils
{
public:
	static bool InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo);
	static void PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal);
};