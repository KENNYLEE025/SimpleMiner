#pragma once

#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec3.hpp"

class EditorSystem;

class SelectionManager
{
public:
	SelectionManager() = default;
	SelectionManager(EditorSystem* owner);
	~SelectionManager();

	void SetSelectionPositionOne(IntVec3 const& pos1);
	void SetSelectionPositionTwo(IntVec3 const& pos2);

	AABB3 GetUserWorldSelection() const;

public:
	EditorSystem* m_owner;

	bool m_canShowSelection = false;

	IntVec3 m_positionOne = IntVec3::ZERO;
	IntVec3 m_positionTwo = IntVec3::ZERO;

};