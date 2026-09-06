#include "Game/SelectionManager.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EventSystem.hpp"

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
void SelectionManager::SubscribeEvents()
{
	// g_engine->m_events->SubscribeEventCallbackFunction("pos1", Command_Pos1);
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_Pos1(EventArgs& args)
{
	// TODO: Find a way to get player's position into this
	IntVec3 selectionPosition = IntVec3::ZERO;

	// No position explicitly stated; default to player position
	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		return true;
	}
	
	// All positions explicitly stated; use args
	if (args.HasKey("x") && args.HasKey("y") && args.HasKey("z"))
	{
		return true;
	}

	// If x,y,z values are incomplete
	g_engine->m_console->AddLine("Invalid Args for pos1. Either all XYZ values are used or no values are used", DevConsole::COLOR_ERROR);
	return true;
}
