#pragma once

#include "Engine/Core/EventSystem.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/MathUtils.hpp"

class EditorSystem;

class SelectionManager
{
public:
	SelectionManager() = default;
	SelectionManager(EditorSystem* owner);
	~SelectionManager();

	void SubscribeEvents();

	// Minecraft's WorldEdit equivalent to //pos1 and //pos2
	void SetSelectionPositionOne(IntVec3 const& pos1);
	void SetSelectionPositionTwo(IntVec3 const& pos2);

	// User Selection Box Extraction Functions
	AABB3 GetUserWorldSelection() const;
	int GetTotalVolumeFromPositions() const;		// SOILDS && FLUIDS && AIR
	int GetTotalSolidVolumeFromPositions() const;	// SOILDS && !FLUIDS && !AIR
	int GetTotalFluidsFromPositions() const;		// FLUIDS && !SOLIDS && !AIR

	bool Command_Pos1(EventArgs& args);
public:
	EditorSystem* m_owner;

	bool m_canShowSelection = false;

	IntVec3 m_positionOne = IntVec3::ZERO;
	IntVec3 m_positionTwo = IntVec3::ZERO;

};