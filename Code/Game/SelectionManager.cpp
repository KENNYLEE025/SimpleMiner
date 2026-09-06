#include "Game/SelectionManager.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionManager::SelectionManager(EditorSystem* owner)
	: m_owner(owner)
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionManager::~SelectionManager()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SetSelectionPositionOne(IntVec3 const& pos1)
{
	m_positionOne = pos1;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SetSelectionPositionTwo(IntVec3 const& pos2)
{
	m_positionTwo = pos2;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB3 SelectionManager::GetUserWorldSelection() const
{
	AABB3 selectionBox;
	Vec3 pos1 = Vec3((float)m_positionOne.x, (float)m_positionOne.y, (float)m_positionOne.z);
	Vec3 pos2 = Vec3((float)m_positionTwo.x, (float)m_positionTwo.y, (float)m_positionTwo.z);
	
	float minX = GetMin(pos1.x, pos2.x);
	float minY = GetMin(pos1.y, pos2.y);
	float minZ = GetMin(pos1.z, pos2.z);
	float maxX = GetMax(pos1.x, pos2.x);
	float maxY = GetMax(pos1.y, pos2.y);
	float maxZ = GetMax(pos1.z, pos2.z);

	return AABB3(minX, minY, minZ, maxX, maxY, maxZ);
}
