#include "Game/VoxelRaycastUtils.hpp"

#include <cmath>

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool VoxelRaycastUtils::InitializeVoxelRaycastStepInfo(Vec3 const& rayStart, Vec3 const& rayForwardNormal, VoxelRaycastStepInfo& stepInfo)
{
	if (rayForwardNormal.GetLengthSquared() <= 0.000001f)		return false;
	stepInfo.m_blockCoords = IntVec3((int)floorf(rayStart.x), (int)floorf(rayStart.y), (int)floorf(rayStart.z));

	if (rayForwardNormal.x > 0.f)
	{
		stepInfo.m_stepX = 1;
		stepInfo.m_tDeltaX = 1.f / rayForwardNormal.x;

		float nextBoundaryX = (float)(stepInfo.m_blockCoords.x + 1);
		stepInfo.m_tMaxX = (nextBoundaryX - rayStart.x) / rayForwardNormal.x;
	}
	else if (rayForwardNormal.x < 0.f)
	{
		stepInfo.m_stepX = -1;
		stepInfo.m_tDeltaX = 1.f / -rayForwardNormal.x;

		float nextBoundaryX = (float)stepInfo.m_blockCoords.x;
		stepInfo.m_tMaxX = (rayStart.x - nextBoundaryX) / -rayForwardNormal.x;
	}

	if (rayForwardNormal.y > 0.f)
	{
		stepInfo.m_stepY = 1;
		stepInfo.m_tDeltaY = 1.f / rayForwardNormal.y;

		float nextBoundaryY = (float)(stepInfo.m_blockCoords.y + 1);
		stepInfo.m_tMaxY = (nextBoundaryY - rayStart.y) / rayForwardNormal.y;
	}
	else if (rayForwardNormal.y < 0.f)
	{
		stepInfo.m_stepY = -1;
		stepInfo.m_tDeltaY = 1.f / -rayForwardNormal.y;

		float nextBoundaryY = (float)stepInfo.m_blockCoords.y;
		stepInfo.m_tMaxY = (rayStart.y - nextBoundaryY) / -rayForwardNormal.y;
	}

	if (rayForwardNormal.z > 0.f)
	{
		stepInfo.m_stepZ = 1;
		stepInfo.m_tDeltaZ = 1.f / rayForwardNormal.z;

		float nextBoundaryZ = (float)(stepInfo.m_blockCoords.z + 1);
		stepInfo.m_tMaxZ = (nextBoundaryZ - rayStart.z) / rayForwardNormal.z;
	}
	else if (rayForwardNormal.z < 0.f)
	{
		stepInfo.m_stepZ = -1;
		stepInfo.m_tDeltaZ = 1.f / -rayForwardNormal.z;

		float nextBoundaryZ = (float)stepInfo.m_blockCoords.z;
		stepInfo.m_tMaxZ = (rayStart.z - nextBoundaryZ) / -rayForwardNormal.z;
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void VoxelRaycastUtils::PerformNextVoxelRaycastStep(VoxelRaycastStepInfo& stepInfo, float& outHitT, Vec3& outImpactNormal)
{
	if (stepInfo.m_tMaxX <= stepInfo.m_tMaxY &&
		stepInfo.m_tMaxX <= stepInfo.m_tMaxZ)
	{
		stepInfo.m_blockCoords.x += stepInfo.m_stepX;

		outHitT = stepInfo.m_tMaxX;
		stepInfo.m_tMaxX += stepInfo.m_tDeltaX;

		outImpactNormal = Vec3((float)-stepInfo.m_stepX, 0.f, 0.f);
	}
	else if (stepInfo.m_tMaxY <= stepInfo.m_tMaxZ)
	{
		stepInfo.m_blockCoords.y += stepInfo.m_stepY;

		outHitT = stepInfo.m_tMaxY;
		stepInfo.m_tMaxY += stepInfo.m_tDeltaY;

		outImpactNormal = Vec3(0.f, (float)-stepInfo.m_stepY, 0.f);
	}
	else
	{
		stepInfo.m_blockCoords.z += stepInfo.m_stepZ;

		outHitT = stepInfo.m_tMaxZ;
		stepInfo.m_tMaxZ += stepInfo.m_tDeltaZ;

		outImpactNormal = Vec3(0.f, 0.f, (float)-stepInfo.m_stepZ);
	}
}