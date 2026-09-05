#include "Game/SelectionManager.hpp"

SelectionManager::SelectionManager(EditorSystem* owner)
	: m_owner(owner)
{
}

SelectionManager::~SelectionManager()
{
}

void SelectionManager::SetSelectionPositionOne(IntVec3 const& pos1)
{
	m_positionOne = pos1;
}

void SelectionManager::SetSelectionPositionTwo(IntVec3 const& pos2)
{
	m_positionTwo = pos2;
}

AABB3 SelectionManager::GetUserWorldSelection() const
{
	return AABB3();
}
