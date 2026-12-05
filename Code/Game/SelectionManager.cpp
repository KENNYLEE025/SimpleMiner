#include "Game/SelectionManager.hpp"
#include "Game/BlockPattern.hpp"
#include "Game/EditorSystem.hpp"
#include "Game/BlockRotationUtils.hpp"
#include "Game/BlockState.hpp"
#include <string>
#include <utility>

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Vertex.hpp"
#include <Engine/Math/RaycastUtils.hpp>

SelectionManager* g_selectionManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionManager::SelectionManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_selectionManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionManager::~SelectionManager()
{
	UnsubscribeEvents();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("move", Command_move);
	g_engine->m_events->SubscribeEventCallbackFunction("pos1", Command_pos1);
	g_engine->m_events->SubscribeEventCallbackFunction("pos2", Command_pos2);
	g_engine->m_events->SubscribeEventCallbackFunction("clearpos", Command_clearpos);
	g_engine->m_events->SubscribeEventCallbackFunction("selectioninfo", Command_selectioninfo);
	g_engine->m_events->SubscribeEventCallbackFunction("replace", Command_replace);
	g_engine->m_events->SubscribeEventCallbackFunction("set", Command_set);
	g_engine->m_events->SubscribeEventCallbackFunction("setbiome", Command_setbiome);
	g_engine->m_events->SubscribeEventCallbackFunction("rotateaxis", Command_rotateaxis);
	g_engine->m_events->SubscribeEventCallbackFunction("rotateface", Command_rotateface);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	m_didConsumeSelectionPointInput = false;

	if (!HasValidSelection())		return;

	UpdateSelectionPointHover();
	UpdateInputConsumption_SelectionPointInput();
	UpdateSelectedSelectionPoint();
	UpdateSelectionExtraction();

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::Render() const
{
	if (m_hasPositionOne)		RenderPositionOne();
	if (m_hasPositionTwo)		RenderPositionTwo();

	if (!m_canShowSelection)	return;
	if (!HasValidSelection())	return;

	RenderSelectionOutline();
	RenderSelectionNodes();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::RenderSelectionOutline() const
{
	std::vector<Vertex> verts;

	AABB3 selectionBounds = GetUserWorldSelection();
	AddVertsForAABB3D(verts, selectionBounds, Rgba8::ORANGE);

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::RenderSelectionNodes() const
{
	if (!HasValidSelection())	return;

	std::vector<Vertex> verts;

	for (int pointIndex = 0; pointIndex < NUM_SELECTION_POINTS; pointIndex++)
	{
		SelectionPoint point = (SelectionPoint)pointIndex;
		AABB3 bounds = GetSelectionPointBounds(point);

		Rgba8 color = Rgba8::YELLOW;

		if (m_isSelectionPointHovered && m_hoveredSelectionPoint == point)
		{
			color = Rgba8::WHITE;
		}

		if (m_isSelectionPointSelected && m_selectedSelectionPoint == point)
		{
			color = Rgba8::MAGENTA;
		}

		AddVertsForAABB3D(verts, bounds, color);
	}

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB3 SelectionManager::GetSelectionPointBounds(SelectionPoint point) const
{
	IntVec3 pointCoords = m_selectionPoints[point];
	Vec3 selectionPointMins = Vec3((float)pointCoords.x, (float)pointCoords.y, (float)pointCoords.z);
	Vec3 selectionPointMaxs = selectionPointMins + Vec3(1.f, 1.f, 1.f);
	return AABB3(selectionPointMins, selectionPointMaxs);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::RenderPositionOne() const
{
	std::vector<Vertex> verts;
	Rgba8 positionOneBoxColor = Rgba8::LIME;

	Vec3 positionOneMin = Vec3((float)m_positionOne.x, (float)m_positionOne.y, (float)m_positionOne.z);
	Vec3 positionOneMax = Vec3(positionOneMin.x + 1.f, positionOneMin.y + 1.f, positionOneMin.z + 1.f);
	AABB3 box = AABB3(positionOneMin, positionOneMax);

	AddVertsForAABB3D(verts, box, positionOneBoxColor);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::RenderPositionTwo() const
{
	std::vector<Vertex> verts;
	Rgba8 positionOneBoxColor = Rgba8::BLUE;

	Vec3 positionTwoMin = Vec3((float)m_positionTwo.x, (float)m_positionTwo.y, (float)m_positionTwo.z);
	Vec3 positionTwoMax = Vec3(positionTwoMin.x + 1.f, positionTwoMin.y + 1.f, positionTwoMin.z + 1.f);
	AABB3 box = AABB3(positionTwoMin, positionTwoMax);

	AddVertsForAABB3D(verts, box, positionOneBoxColor);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SetSelectionPositionOne(IntVec3 const& pos1)
{
	if ((!m_hasPositionOne || m_positionOne != pos1) && m_owner && m_owner->m_historyManager)
	{
		m_owner->m_historyManager->RecordAction(Stringf("Position 1 (%i, %i, %i)", pos1.x, pos1.y, pos1.z));
	}
	m_positionOne = pos1;
	m_hasPositionOne = true;

	if (HasValidSelection())
	{
		ExtractSelectionPoints();

		m_hasExtractedSelection = false;
		m_needsSelectionExtraction = true;
		m_hasLoggedExtractionFailure = false;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SetSelectionPositionTwo(IntVec3 const& pos2)
{
	if ((!m_hasPositionTwo || m_positionTwo != pos2) && m_owner && m_owner->m_historyManager)
	{
		m_owner->m_historyManager->RecordAction(Stringf("Position 2 (%i, %i, %i)", pos2.x, pos2.y, pos2.z));
	}
	m_positionTwo = pos2;
	m_hasPositionTwo = true;

	if (HasValidSelection())
	{
		ExtractSelectionPoints();

		m_hasExtractedSelection = false;
		m_needsSelectionExtraction = true;
		m_hasLoggedExtractionFailure = false;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::ClearSelection()
{
	if ((m_hasPositionOne || m_hasPositionTwo) && m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction("Clear selection");
	m_selectionRevision++;

	// Clear Positions and Status Check for Positions
	m_positionOne = IntVec3::ZERO;
	m_positionTwo = IntVec3::ZERO;
	m_hasPositionOne = false;
	m_hasPositionTwo = false;

	// Clear Flags For Block Extraction
	m_hasExtractedSelection = false;
	m_needsSelectionExtraction = false;
	m_hasLoggedExtractionFailure = false;

	// Clear Block Selection Contents
	m_selection.m_blockProperties.clear();
	m_selection.m_dimensions = IntVec3::ZERO;
	m_selection.m_sourceWorldMins = IntVec3::ZERO;
	m_selection.m_sourceWorldMaxs = IntVec3::ZERO;

	// Clear Selection Point Statuses
	m_isSelectionPointHovered = false;
	m_isSelectionPointSelected = false;

	// Clear Selection Points 
	m_hoveredSelectionPoint = NUM_SELECTION_POINTS;
	m_selectedSelectionPoint = NUM_SELECTION_POINTS;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::HasPositionOne() const
{
	return m_hasPositionOne;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::HasPositionTwo() const
{
	return m_hasPositionTwo;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::ExtractSelection()
{
	m_hasExtractedSelection = false;
	// Validation Checks
	if (!HasValidSelection())	return;
	if (!m_owner)				return;
	if (!m_owner->m_game)		return;

	World* world = m_owner->m_game->m_world;
	if (!world)					return;

	// Block Calculations
	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	IntVec3 selectionDimensions = IntVec3(selectionMaxs.x - selectionMins.x + 1, selectionMaxs.y - selectionMins.y + 1, selectionMaxs.z - selectionMins.z + 1);
	if (selectionDimensions.x <= 0 || selectionDimensions.y <= 0 || selectionDimensions.z <= 0) return;
	BlockSelection newSelection;

	newSelection.m_dimensions = selectionDimensions;
	newSelection.m_sourceWorldMins = selectionMins;
	newSelection.m_sourceWorldMaxs = selectionMaxs;

	size_t totalBlocks = (size_t)selectionDimensions.x * (size_t)selectionDimensions.y * (size_t)selectionDimensions.z;
	newSelection.m_blockProperties.resize(totalBlocks);

	// Extract the complete block state for each coordinate.
	for (int z = 0; z < selectionDimensions.z; z++)
	{
		for (int y = 0; y < selectionDimensions.y; y++)
		{
			for (int x = 0; x < selectionDimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				IntVec3 worldCoords = selectionMins + localCoords;

				int localIndex = x + selectionDimensions.x * y + selectionDimensions.x * selectionDimensions.y * z;

				BlockState& blockState = newSelection.m_blockProperties[localIndex];
				if (!world->GetBlockState(worldCoords, blockState))
				{
					m_hasExtractedSelection = false;
					if (!m_hasLoggedExtractionFailure)
					{
						g_engine->m_console->AddLine(Stringf("ERROR: Cannot extract selection. Block unavailable at (%i, %i, %i)", worldCoords.x, worldCoords.y, worldCoords.z), DevConsole::COLOR_ERROR);
						m_hasLoggedExtractionFailure = true;
					}

					return;
				}
			}
		}
	}

	// Publish the selection only after all block states were retrieved.
	m_selection = std::move(newSelection);
	m_hasExtractedSelection = true;
	m_hasLoggedExtractionFailure = false;

	m_needsSelectionExtraction = false;
	m_selectionRevision++;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::ExtractSelectionPoints()
{
	if (!HasValidSelection())	return;

	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	m_selectionPoints[SELECTION_POINT_BOTTOM_SOUTH_WEST] = IntVec3(selectionMins.x, selectionMins.y, selectionMins.z);
	m_selectionPoints[SELECTION_POINT_BOTTOM_SOUTH_EAST] = IntVec3(selectionMaxs.x, selectionMins.y, selectionMins.z);
	m_selectionPoints[SELECTION_POINT_BOTTOM_NORTH_EAST] = IntVec3(selectionMaxs.x, selectionMaxs.y, selectionMins.z);
	m_selectionPoints[SELECTION_POINT_BOTTOM_NORTH_WEST] = IntVec3(selectionMins.x, selectionMaxs.y, selectionMins.z);

	m_selectionPoints[SELECTION_POINT_TOP_SOUTH_WEST] = IntVec3(selectionMins.x, selectionMins.y, selectionMaxs.z);
	m_selectionPoints[SELECTION_POINT_TOP_SOUTH_EAST] = IntVec3(selectionMaxs.x, selectionMins.y, selectionMaxs.z);
	m_selectionPoints[SELECTION_POINT_TOP_NORTH_EAST] = IntVec3(selectionMaxs.x, selectionMaxs.y, selectionMaxs.z);
	m_selectionPoints[SELECTION_POINT_TOP_NORTH_WEST] = IntVec3(selectionMins.x, selectionMaxs.y, selectionMaxs.z);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection const* SelectionManager::GetExtractedSelection() const
{
	if (!m_hasExtractedSelection)	return nullptr;
	return &m_selection;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::HasValidSelection() const
{
	return m_hasPositionOne && m_hasPositionTwo;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::HasExtractedSelection() const
{
	return m_hasExtractedSelection;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionPoint SelectionManager::GetSelectionPointFlippedX(SelectionPoint pointToFlip) const
{
	switch (pointToFlip)
	{
		case SELECTION_POINT_BOTTOM_SOUTH_WEST:		return SELECTION_POINT_BOTTOM_SOUTH_EAST;
		case SELECTION_POINT_BOTTOM_SOUTH_EAST:		return SELECTION_POINT_BOTTOM_SOUTH_WEST;

		case SELECTION_POINT_BOTTOM_NORTH_WEST:		return SELECTION_POINT_BOTTOM_NORTH_EAST;
		case SELECTION_POINT_BOTTOM_NORTH_EAST:		return SELECTION_POINT_BOTTOM_NORTH_WEST;

		case SELECTION_POINT_TOP_SOUTH_WEST:		return SELECTION_POINT_TOP_SOUTH_EAST;
		case SELECTION_POINT_TOP_SOUTH_EAST:		return SELECTION_POINT_TOP_SOUTH_WEST;

		case SELECTION_POINT_TOP_NORTH_WEST:		return SELECTION_POINT_TOP_NORTH_EAST;
		case SELECTION_POINT_TOP_NORTH_EAST:		return SELECTION_POINT_TOP_NORTH_WEST;

		default:									return pointToFlip;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionPoint SelectionManager::GetSelectionPointFlippedY(SelectionPoint pointToFlip) const
{
	switch (pointToFlip)
	{
		case SELECTION_POINT_BOTTOM_SOUTH_WEST:		return SELECTION_POINT_BOTTOM_NORTH_WEST;
		case SELECTION_POINT_BOTTOM_NORTH_WEST:		return SELECTION_POINT_BOTTOM_SOUTH_WEST;

		case SELECTION_POINT_BOTTOM_SOUTH_EAST:		return SELECTION_POINT_BOTTOM_NORTH_EAST;
		case SELECTION_POINT_BOTTOM_NORTH_EAST:		return SELECTION_POINT_BOTTOM_SOUTH_EAST;

		case SELECTION_POINT_TOP_SOUTH_WEST:		return SELECTION_POINT_TOP_NORTH_WEST;
		case SELECTION_POINT_TOP_NORTH_WEST:		return SELECTION_POINT_TOP_SOUTH_WEST;

		case SELECTION_POINT_TOP_SOUTH_EAST:		return SELECTION_POINT_TOP_NORTH_EAST;
		case SELECTION_POINT_TOP_NORTH_EAST:		return SELECTION_POINT_TOP_SOUTH_EAST;

		default:									return pointToFlip;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionPoint SelectionManager::GetSelectionPointFlippedZ(SelectionPoint pointToFlip) const
{
	switch (pointToFlip)
	{
		case SELECTION_POINT_BOTTOM_SOUTH_WEST:		return SELECTION_POINT_TOP_SOUTH_WEST;
		case SELECTION_POINT_TOP_SOUTH_WEST:		return SELECTION_POINT_BOTTOM_SOUTH_WEST;

		case SELECTION_POINT_BOTTOM_SOUTH_EAST:		return SELECTION_POINT_TOP_SOUTH_EAST;
		case SELECTION_POINT_TOP_SOUTH_EAST:		return SELECTION_POINT_BOTTOM_SOUTH_EAST;

		case SELECTION_POINT_BOTTOM_NORTH_WEST:		return SELECTION_POINT_TOP_NORTH_WEST;
		case SELECTION_POINT_TOP_NORTH_WEST:		return SELECTION_POINT_BOTTOM_NORTH_WEST;

		case SELECTION_POINT_BOTTOM_NORTH_EAST:		return SELECTION_POINT_TOP_NORTH_EAST;
		case SELECTION_POINT_TOP_NORTH_EAST:		return SELECTION_POINT_BOTTOM_NORTH_EAST;

		default:									return pointToFlip;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::DeselectSelectionPoint()
{
	m_selectedSelectionPoint = NUM_SELECTION_POINTS;
	m_isSelectionPointSelected = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::IsSelectionPointHovered() const
{
	return m_isSelectionPointHovered;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::IsSelectionPointSelected() const
{
	return m_isSelectionPointSelected;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::RequestSelectionExtraction()
{
	if (!HasValidSelection()) return;

	m_hasExtractedSelection = false;
	m_needsSelectionExtraction = true;
	m_hasLoggedExtractionFailure = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 SelectionManager::GetSelectionMins() const
{
	IntVec3 mins;
	mins.x = GetMin(m_positionOne.x, m_positionTwo.x);
	mins.y = GetMin(m_positionOne.y, m_positionTwo.y);
	mins.z = GetMin(m_positionOne.z, m_positionTwo.z);
	return mins;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 SelectionManager::GetSelectionMaxs() const
{
	IntVec3 maxs;
	maxs.x = GetMax(m_positionOne.x, m_positionTwo.x);
	maxs.y = GetMax(m_positionOne.y, m_positionTwo.y);
	maxs.z = GetMax(m_positionOne.z, m_positionTwo.z);
	return maxs;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 SelectionManager::GetPositionOne() const
{
	return m_positionOne;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 SelectionManager::GetPositionTwo() const
{
	return m_positionTwo;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 SelectionManager::GetSelectionPoint(SelectionPoint point) const
{
	return m_selectionPoints[point];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SetSelectionPoint(SelectionPoint point, IntVec3 const& newPosition)
{
	if (!HasValidSelection())	return;

	IntVec3 mins = GetSelectionMins();
	IntVec3 maxs = GetSelectionMaxs();

	switch (point)
	{
		case SELECTION_POINT_BOTTOM_SOUTH_WEST:
			mins.x = newPosition.x;
			mins.y = newPosition.y;
			mins.z = newPosition.z;
			break;

		case SELECTION_POINT_BOTTOM_SOUTH_EAST:
			maxs.x = newPosition.x;
			mins.y = newPosition.y;
			mins.z = newPosition.z;
			break;

		case SELECTION_POINT_BOTTOM_NORTH_EAST:
			maxs.x = newPosition.x;
			maxs.y = newPosition.y;
			mins.z = newPosition.z;
			break;

		case SELECTION_POINT_BOTTOM_NORTH_WEST:
			mins.x = newPosition.x;
			maxs.y = newPosition.y;
			mins.z = newPosition.z;
			break;

		case SELECTION_POINT_TOP_SOUTH_WEST:
			mins.x = newPosition.x;
			mins.y = newPosition.y;
			maxs.z = newPosition.z;
			break;

		case SELECTION_POINT_TOP_SOUTH_EAST:
			maxs.x = newPosition.x;
			mins.y = newPosition.y;
			maxs.z = newPosition.z;
			break;

		case SELECTION_POINT_TOP_NORTH_EAST:
			maxs.x = newPosition.x;
			maxs.y = newPosition.y;
			maxs.z = newPosition.z;
			break;

		case SELECTION_POINT_TOP_NORTH_WEST:
			mins.x = newPosition.x;
			maxs.y = newPosition.y;
			maxs.z = newPosition.z;
			break;
	}

	// X flip check
	if (mins.x > maxs.x)
	{
		int temp = mins.x;
		mins.x = maxs.x;
		maxs.x = temp;

		m_selectedSelectionPoint = GetSelectionPointFlippedX(m_selectedSelectionPoint);
	}

	// Y flip check
	if (mins.y > maxs.y)
	{
		int temp = mins.y;
		mins.y = maxs.y;
		maxs.y = temp;

		m_selectedSelectionPoint = GetSelectionPointFlippedY(m_selectedSelectionPoint);
	}

	// Z flip check
	if (mins.z > maxs.z)
	{
		int temp = mins.z;
		mins.z = maxs.z;
		maxs.z = temp;

		m_selectedSelectionPoint = GetSelectionPointFlippedZ(m_selectedSelectionPoint);
	}

	m_positionOne = mins;
	m_positionTwo = maxs;

	ExtractSelectionPoints();

	m_hasExtractedSelection = false;
	m_needsSelectionExtraction = true;
	m_hasLoggedExtractionFailure = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::UpdateSelectionExtraction()
{
	if (!m_needsSelectionExtraction)	return;
	if (!HasValidSelection())			return;

	ExtractSelection();

	if (m_hasExtractedSelection)
	{
		m_needsSelectionExtraction = false;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::UpdateSelectionPointHover()
{
	m_isSelectionPointHovered = false;
	m_hoveredSelectionPoint = NUM_SELECTION_POINTS;

	if (!HasValidSelection())	return;
	if (!m_owner)				return;
	if (!m_owner->m_game)		return;

	Player* player = m_owner->m_game->m_player;
	if (!player)	return;

	Vec3 rayStart = player->m_position;
	Vec3 rayForward = player->m_orientation.GetForwardDir_IFwd_JLeft_KUp();

	float maxDistance = 20.f;
	float closestDistance = maxDistance;

	for (int pointIndex = 0; pointIndex < NUM_SELECTION_POINTS; pointIndex++)
	{
		SelectionPoint point = (SelectionPoint)pointIndex;
		AABB3 bounds = GetSelectionPointBounds(point);
		RaycastResult3D result = RaycastVsAABB3D(rayStart, rayForward, maxDistance, bounds);

		if (!result.m_didImpact)					continue;
		if (result.m_impactDist >= closestDistance)	continue;

		closestDistance = result.m_impactDist;
		m_hoveredSelectionPoint = point;
		m_isSelectionPointHovered = true;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::UpdateInputConsumption_SelectionPointInput()
{
	if (!g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))		return false;

	// Clicking a hovered handle selects it.
	if (m_isSelectionPointHovered)
	{
		m_selectedSelectionPoint = m_hoveredSelectionPoint;
		m_isSelectionPointSelected = true;

		m_didConsumeSelectionPointInput = true;
		return true;
	}

	// If a handle was already selected, clicking anywhere else deselects it.
	if (m_isSelectionPointSelected)
	{
		DeselectSelectionPoint();
		m_didConsumeSelectionPointInput = true;
		return true;
	}

	// Nothing selection-related happened.
	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::UpdateSelectedSelectionPoint()
{
	if (!m_isSelectionPointSelected)	return;

	IntVec3 point = GetSelectionPoint(m_selectedSelectionPoint);
	bool didMovePoint = false;

	// X Axis
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHTARROW))
	{
		point.x++;
		didMovePoint = true;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFTARROW))
	{
		point.x--;
		didMovePoint = true;
	}

	// Y Axis
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_UPARROW))
	{
		point.y++;
		didMovePoint = true;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_DOWNARROW))
	{
		point.y--;
		didMovePoint = true;
	}

	// Z Axis
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_PAGE_UP))
	{
		point.z++;
		didMovePoint = true;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_PAGE_DOWN))
	{
		point.z--;
		didMovePoint = true;
	}

	if (didMovePoint)
	{
		SetSelectionPoint(m_selectedSelectionPoint, point);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB3 SelectionManager::GetUserWorldSelection() const
{
	if (!HasValidSelection())	return AABB3();

	AABB3 selectionBox;

	IntVec3 blockMins = GetSelectionMins();
	IntVec3 blockMaxs = GetSelectionMaxs();

	Vec3 worldMins = Vec3((float)blockMins.x, (float)blockMins.y, (float)blockMins.z);
	Vec3 worldMaxs = Vec3((float)blockMaxs.x + 1.f, (float)blockMaxs.y + 1.f, (float)blockMaxs.z + 1.f);

	return AABB3(worldMins, worldMaxs);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 SelectionManager::GetUserSelectionDimensions() const
{
	IntVec3 blockMins = GetSelectionMins();
	IntVec3 blockMaxs = GetSelectionMaxs();
	int xDimension = blockMaxs.x - blockMins.x + 1;
	int yDimension = blockMaxs.y - blockMins.y + 1;
	int zDimension = blockMaxs.z - blockMins.z + 1;

	return IntVec3(xDimension, yDimension, zDimension);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
unsigned long int SelectionManager::GetTotalVolumeFromPositions() const
{
	if (!HasValidSelection())	return 0;

	IntVec3 mins = GetSelectionMins();
	IntVec3 maxs = GetSelectionMaxs();

	int sizeX = maxs.x - mins.x + 1;
	int sizeY = maxs.y - mins.y + 1;
	int sizeZ = maxs.z - mins.z + 1;

	unsigned long int volume = sizeX * sizeY * sizeZ;

	return volume;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int SelectionManager::GetTotalSolidVolumeFromPositions() const
{
	if (!HasValidSelection())	return 0;
	IntVec3 mins = GetSelectionMins();
	IntVec3 maxs = GetSelectionMaxs();
	return 0;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int SelectionManager::GetTotalFluidsFromPositions() const
{
	//TODO
	return 0;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::DisplaySelectionBoxContents() const
{
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;

	World* world = m_owner->m_game->m_world;
	if (!world)							return;
	if (world->m_activeChunks.empty())	return;

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_pos1(EventArgs& args)
{
	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERORR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 selectionPosition;
	// No position explicitly stated; default to player position
	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		selectionPosition = Chunk::GetGlobalCoords(player->m_position);

		g_engine->m_console->AddLine(Stringf("Position 1 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z), DevConsole::COLOR_INFO_MINOR);

		SetSelectionPositionOne(selectionPosition);
		PrintVoxelVolumeSelection();
		return;
	}

	// All positions explicitly stated; use args
	if (args.HasKey("x") && args.HasKey("y") && args.HasKey("z"))
	{
		selectionPosition.x = args.GetValue("x", 0);
		selectionPosition.y = args.GetValue("y", 0);
		selectionPosition.z = args.GetValue("z", 0);

		g_engine->m_console->AddLine(Stringf("Position 1 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z), DevConsole::COLOR_INFO_MINOR);

		SetSelectionPositionOne(selectionPosition);
		PrintVoxelVolumeSelection();
		return;
	}

	// If x,y,z values are incomplete
	g_engine->m_console->AddLine("Invalid Args for pos1. Either all XYZ values are used or no values are used", DevConsole::COLOR_ERROR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_pos2(EventArgs& args)
{
	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERORR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 selectionPosition;

	// No position explicitly stated; default to player position
	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		selectionPosition = Chunk::GetGlobalCoords(player->m_position);

		g_engine->m_console->AddLine(Stringf("Position 2 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z), DevConsole::COLOR_INFO_MINOR);

		SetSelectionPositionTwo(selectionPosition);
		PrintVoxelVolumeSelection();
		return;
	}

	// All positions explicitly stated; use args
	if (args.HasKey("x") && args.HasKey("y") && args.HasKey("z"))
	{
		selectionPosition.x = args.GetValue("x", 0);
		selectionPosition.y = args.GetValue("y", 0);
		selectionPosition.z = args.GetValue("z", 0);

		g_engine->m_console->AddLine(Stringf("Position 2 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z), DevConsole::COLOR_INFO_MINOR);

		SetSelectionPositionTwo(selectionPosition);
		PrintVoxelVolumeSelection();
		return;
	}

	// If x,y,z values are incomplete
	g_engine->m_console->AddLine("Invalid Args for pos1. Either all XYZ values are used or no values are used", DevConsole::COLOR_ERROR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_clearpos()
{
	ClearSelection();
	g_engine->m_console->AddLine("pos1 and pos2 cleared", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_selectioninfo()
{
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first (pos1 and pos2) before using this command", DevConsole::COLOR_ERROR);
	}
	PrintBoxPositions();
	PrintVoxelVolumeSelection();
	PrintBoxVolumeDimensions();
	PrintExtractedBlocksInfo();
}

//-----------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_rotateaxis(EventArgs& args)
{
	if (!args.HasKey("axis"))
	{
		g_engine->m_console->AddLine("Usage: rotateaxis axis=<x,y,z>", DevConsole::COLOR_ERROR);
		return;
	}

	std::string axisText = ToLower(args.GetValue("axis", ""));
	BlockAxis axis = BLOCK_AXIS_Z;
	if (axisText == "x") axis = BLOCK_AXIS_X;
	else if (axisText == "y") axis = BLOCK_AXIS_Y;
	else if (axisText != "z")
	{
		g_engine->m_console->AddLine("ERROR: Axis must be x, y, or z", DevConsole::COLOR_ERROR);
		return;
	}

	ApplySelectionRotation(BlockRotationOperation::AXIS, axis, ' ', 0);
}

//-------------------------------------------------------------------------
void SelectionManager::OnCommand_rotateface(EventArgs& args)
{
	if (!args.HasKey("face") || !args.HasKey("rotate"))
	{
		g_engine->m_console->AddLine("Usage: rotateface face=<north,east,south,west,top,bottom> rotate=90", DevConsole::COLOR_ERROR);
		return;
	}

	std::string faceText = ToLower(args.GetValue("face", ""));
	char face = ' ';
	if (faceText == "north") face = 'n';
	else if (faceText == "east") face = 'e';
	else if (faceText == "south") face = 's';
	else if (faceText == "west") face = 'w';
	else if (faceText == "top") face = 't';
	else if (faceText == "bottom") face = 'b';
	else
	{
		g_engine->m_console->AddLine("ERROR: Invalid face; use north, east, south, west, top, or bottom", DevConsole::COLOR_ERROR);
		return;
	}

	// Parse the whole value; integer GetValue can accept malformed numeric text.
	std::string rotationText = args.GetValue("rotate", "");

	size_t digitIndex = 0;
	bool isNegative = false;
	if (!rotationText.empty() && rotationText[0] == '-')
	{
		isNegative = true;
		digitIndex = 1;
	}

	if (digitIndex == rotationText.size())
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}

	int rotationDegrees = 0;
	for (/*digitIndex = 0 or 1 depending on positive or negative*/; digitIndex < rotationText.size(); digitIndex++)
	{
		char digit = rotationText[digitIndex];
		if (digit < '0' || digit > '9')
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		rotationDegrees = (rotationDegrees * 10 + digit - '0') % 360;
	}
	if (isNegative) rotationDegrees = -rotationDegrees;
	if (rotationDegrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}

	ApplySelectionRotation(BlockRotationOperation::FACE, BLOCK_AXIS_Z, face, rotationDegrees);
}

//-----------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_replace(EventArgs& args)
{
	/// Validation Checks for Selection
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first (pos1 and pos2) before using replace", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	World* world = m_owner->m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("from") || !args.HasKey("to"))
	{
		g_engine->m_console->AddLine("ERROR: replace requires from= and to=", DevConsole::COLOR_ERROR);
		return;
	}
	std::string blockToReplaceName = args.GetValue("from", "");
	std::string newBlockName = args.GetValue("to", "");
	if (blockToReplaceName.empty() || newBlockName.empty())
	{
		g_engine->m_console->AddLine("ERROR: from= and to= cannot be empty", DevConsole::COLOR_ERROR);
		return;
	}
	bool hasSource = true;
	BlockState sourceState;
	if (hasSource)
	{
		std::string sourceName = args.GetValue("from", "");
		sourceState = BlockDefinition::GetBlockAndVariantByName(sourceName);
		if (sourceState.m_blockID == INVALID_BLOCK_ID)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", sourceName.c_str()), DevConsole::COLOR_ERROR);
			return;
		}
	}
	RotationSettings destinationRotation;
	destinationRotation.Read(args, "");
	RotationSettings sourceRotation;
	sourceRotation.Read(args, "source");
	BlockPattern pattern;
	std::string noiseType = args.GetValue("noise", "");
	std::string scaleText = args.GetValue("scale", "");
	pattern.ParsePattern(newBlockName, noiseType, scaleText);
	if (pattern.m_blocks.empty())
	{
		g_engine->m_console->AddLine(Stringf("ERROR: Invalid block pattern '%s'. Use noise=perlin with optional scale=1 to 1048576.", newBlockName.c_str()), DevConsole::COLOR_ERROR);
		return;
	}
	if (!hasSource && (args.HasKey("sourceaxis") || args.HasKey("sourceface") || args.HasKey("sourcerotate")))
	{
		g_engine->m_console->AddLine("ERROR: Source rotation filters require from=", DevConsole::COLOR_ERROR);
		return;
	}

	bool hasAxis = args.HasKey("axis");
	BlockAxis axis = BLOCK_AXIS_Z;
	if (hasAxis)
	{
		std::string axisText = ToLower(args.GetValue("axis", ""));
		if (axisText == "x")
		{
			axis = BLOCK_AXIS_X;
		}
		else if (axisText == "y")
		{
			axis = BLOCK_AXIS_Y;
		}
		else if (axisText == "z")
		{
			axis = BLOCK_AXIS_Z;
		}
		else
		{
			g_engine->m_console->AddLine("ERROR: axis must be x, y, or z", DevConsole::COLOR_ERROR);
			return;
		}
		for (BlockState const& targetState : pattern.m_blocks)
		{
			if (targetState.m_blockID == AIR || targetState.m_blockID == GRASS_BLOCK)
			{
				g_engine->m_console->AddLine("ERROR: Axis arguments are not supported for air or grass blocks", DevConsole::COLOR_ERROR);
				return;
			}
		}
	}

	/// Per Face Rotation Parameters
	bool hasFaceRotation = args.HasKey("face") || args.HasKey("rotate") || args.HasKey("rotateface");
	char face = ' ';
	int rotationDegrees = 0;
	BlockFaceRotation faceRotation = BLOCK_ROTATION_0;
	if (hasFaceRotation)
	{
		if (!args.HasKey("face") || !args.HasKey("rotate"))
		{
			g_engine->m_console->AddLine("ERROR: Specify both face= and rotate=", DevConsole::COLOR_ERROR);
			return;
		}
		for (BlockState const& targetState : pattern.m_blocks)
		{
			if (targetState.m_blockID == AIR)
			{
				g_engine->m_console->AddLine("ERROR: Face rotation is not supported for air", DevConsole::COLOR_ERROR);
				return;
			}
		}
		std::string faceText = ToLower(args.GetValue("face", ""));
		if (faceText == "north") face = 'n';
		else if (faceText == "east") face = 'e';
		else if (faceText == "south") face = 's';
		else if (faceText == "west") face = 'w';
		else if (faceText == "top") face = 't';
		else if (faceText == "bottom") face = 'b';
		else
		{
			g_engine->m_console->AddLine("ERROR: Face must be north, east, south, west, top, or bottom", DevConsole::COLOR_ERROR);
			return;
		}

		std::string rotationText = args.GetValue("rotate", "");

		size_t digitIndex = 0;
		bool negative = false;
		if (!rotationText.empty() && rotationText[0] == '-')
		{
			negative = true;
			digitIndex = 1;
		}
		if (digitIndex == rotationText.size())
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		for (/*digitIndex = 0 or 1 depending on positive or negative*/; digitIndex < rotationText.size(); digitIndex++)
		{
			char digit = rotationText[digitIndex];
			if (digit < '0' || digit > '9')
			{
				g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
				return;
			}
			rotationDegrees = (rotationDegrees * 10 + digit - '0') % 360;
		}
		if (negative) rotationDegrees = -rotationDegrees;
		if (rotationDegrees % 90 != 0)
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		if (rotationDegrees < 0) rotationDegrees += 360;
		BlockFaceRotation const rotations[4] = { BLOCK_ROTATION_0, BLOCK_ROTATION_90, BLOCK_ROTATION_180, BLOCK_ROTATION_270 };
		faceRotation = rotations[rotationDegrees / 90];
	}

	/// Axis Parameter Rotation
	bool hasSourceAxis = args.HasKey("sourceaxis");
	BlockAxis sourceAxis = BLOCK_AXIS_Z;
	if (hasSourceAxis)
	{
		std::string axisText = ToLower(args.GetValue("sourceaxis", ""));
		if (axisText == "x")
		{
			sourceAxis = BLOCK_AXIS_X;
		}
		else if (axisText == "y")
		{
			sourceAxis = BLOCK_AXIS_Y;
		}
		else if (axisText == "z")
		{
			sourceAxis = BLOCK_AXIS_Z;
		}
		else
		{
			g_engine->m_console->AddLine("ERROR: sourceaxis must be x, y, or z", DevConsole::COLOR_ERROR);
			return;
		}
		if (sourceState.m_blockID == AIR || sourceState.m_blockID == GRASS_BLOCK)
		{
			g_engine->m_console->AddLine("ERROR: Axis arguments are not supported for air or grass blocks", DevConsole::COLOR_ERROR);
			return;
		}
	}

	bool hasSourceFaceRotation = args.HasKey("sourceface") || args.HasKey("sourcerotate");
	char sourceFace = ' ';
	int sourceRotationDegrees = 0;
	BlockFaceRotation sourceFaceRotation = BLOCK_ROTATION_0;
	if (hasSourceFaceRotation)
	{
		if (!args.HasKey("sourceface") || !args.HasKey("sourcerotate"))
		{
			g_engine->m_console->AddLine("ERROR: Specify both sourceface= and sourcerotate=", DevConsole::COLOR_ERROR);
			return;
		}
		if (sourceState.m_blockID == AIR)
		{
			g_engine->m_console->AddLine("ERROR: Face rotation is not supported for air", DevConsole::COLOR_ERROR);
			return;
		}
		std::string faceText = ToLower(args.GetValue("sourceface", ""));
		if (faceText == "north") sourceFace = 'n';
		else if (faceText == "east") sourceFace = 'e';
		else if (faceText == "south") sourceFace = 's';
		else if (faceText == "west") sourceFace = 'w';
		else if (faceText == "top") sourceFace = 't';
		else if (faceText == "bottom") sourceFace = 'b';
		else
		{
			g_engine->m_console->AddLine("ERROR: Face must be north, east, south, west, top, or bottom", DevConsole::COLOR_ERROR);
			return;
		}

		std::string rotationText = args.GetValue("sourcerotate", "");

		size_t digitIndex = 0;
		bool negative = false;
		if (!rotationText.empty() && rotationText[0] == '-')
		{
			negative = true;
			digitIndex = 1;
		}

		if (digitIndex == rotationText.size())
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		for (; digitIndex < rotationText.size(); digitIndex++)
		{
			char digit = rotationText[digitIndex];
			if (digit < '0' || digit > '9')
			{
				g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
				return;
			}
			sourceRotationDegrees = (sourceRotationDegrees * 10 + digit - '0') % 360;
		}
		if (negative) sourceRotationDegrees = -sourceRotationDegrees;
		if (sourceRotationDegrees % 90 != 0)
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		if (sourceRotationDegrees < 0) sourceRotationDegrees += 360;
		BlockFaceRotation const rotations[4] = { BLOCK_ROTATION_0, BLOCK_ROTATION_90, BLOCK_ROTATION_180, BLOCK_ROTATION_270 };
		sourceFaceRotation = rotations[sourceRotationDegrees / 90];
	}

	/// Validation Successful
	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "replace";

	BlockState newBlockState;
	if (hasAxis)
	{
		newBlockState.m_hasMetadata = true;
		newBlockState.m_metadata.m_axis = axis;
	}
	if (hasFaceRotation)
	{
		newBlockState.m_hasMetadata = true;
		if (face == 'n') newBlockState.m_metadata.m_localNorthRotation = faceRotation;
		else if (face == 'e') newBlockState.m_metadata.m_localEastRotation = faceRotation;
		else if (face == 's') newBlockState.m_metadata.m_localSouthRotation = faceRotation;
		else if (face == 'w') newBlockState.m_metadata.m_localWestRotation = faceRotation;
		else if (face == 't') newBlockState.m_metadata.m_localTopRotation = faceRotation;
		else if (face == 'b') newBlockState.m_metadata.m_localBottomRotation = faceRotation;
	}

	// Capture all affected blocks before modifying the world.
	for (int z = selectionMins.z; z <= selectionMaxs.z; z++)
	{
		for (int y = selectionMins.y; y <= selectionMaxs.y; y++)
		{
			for (int x = selectionMins.x; x <= selectionMaxs.x; x++)
			{
				IntVec3 worldCoords(x, y, z);

				BlockHistoryChange change;
				change.m_globalCoords = worldCoords;

				if (!world->GetBlockState(worldCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Cannot replace selection because an affected block is unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				if (hasSource)
				{
					if (change.m_beforeChange.m_blockID != sourceState.m_blockID) continue;
					if (change.m_beforeChange.m_variant != sourceState.m_variant) continue;
					BlockMetadata sourceMetadata = change.m_beforeChange.m_hasMetadata ? change.m_beforeChange.m_metadata : BlockMetadata();
					if (hasSourceAxis && sourceMetadata.m_axis != sourceAxis) continue;
					if (hasSourceFaceRotation)
					{
						BlockFaceRotation currentRotation = BLOCK_ROTATION_0;
						if (sourceFace == 'n') currentRotation = sourceMetadata.m_localNorthRotation;
						else if (sourceFace == 'e') currentRotation = sourceMetadata.m_localEastRotation;
						else if (sourceFace == 's') currentRotation = sourceMetadata.m_localSouthRotation;
						else if (sourceFace == 'w') currentRotation = sourceMetadata.m_localWestRotation;
						else if (sourceFace == 't') currentRotation = sourceMetadata.m_localTopRotation;
						else if (sourceFace == 'b') currentRotation = sourceMetadata.m_localBottomRotation;
						if (currentRotation != sourceFaceRotation) continue;
					}
				}

				if (hasSource && !sourceRotation.Matches(change.m_beforeChange)) continue;
				BlockState const& target = pattern.m_blocks[pattern.GetIndex(worldCoords, world->m_seed)];
				change.m_afterChange = newBlockState;
				change.m_afterChange.m_blockID = target.m_blockID;
				change.m_afterChange.m_variant = target.m_variant;
				if (target.m_blockID != AIR) destinationRotation.ApplyRotationSettings(change.m_afterChange);
				if (AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange)) continue;

				transaction.m_blockHistoryChanges.push_back(change);
			}
		}
	}

	int replacedBlockCount = (int)transaction.m_blockHistoryChanges.size();

	if (replacedBlockCount == 0)
	{
		g_engine->m_console->AddLine("No blocks needed to be replaced", DevConsole::COLOR_INFO_MINOR);
		return;
	}

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: HistoryManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Failed to execute replace transaction", DevConsole::COLOR_ERROR);
		return;
	}

	ExtractSelection();

	g_engine->m_console->AddLine(Stringf("Replaced %i block(s): %s -> %s", replacedBlockCount, blockToReplaceName.c_str(), newBlockName.c_str()), DevConsole::COLOR_INFO_MINOR);
}

//-----------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_set(EventArgs& args)
{
	/// Validation Checks for Selection
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first (pos1 and pos2) before using set", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	World* world = m_owner->m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("block"))
	{
		g_engine->m_console->AddLine("ERROR: set requires block=", DevConsole::COLOR_ERROR);
		return;
	}
	std::string blockToReplaceName = args.GetValue("block", "");
	std::string newBlockName = blockToReplaceName;
	if (newBlockName.empty())
	{
		g_engine->m_console->AddLine("ERROR: block= cannot be empty", DevConsole::COLOR_ERROR);
		return;
	}
	bool hasSource = args.HasKey("from");
	BlockState sourceState;
	if (hasSource)
	{
		std::string sourceName = args.GetValue("from", "");
		sourceState = BlockDefinition::GetBlockAndVariantByName(sourceName);
		if (sourceState.m_blockID == INVALID_BLOCK_ID)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", sourceName.c_str()), DevConsole::COLOR_ERROR);
			return;
		}
	}
	RotationSettings destinationRotation;
	destinationRotation.Read(args, "");
	RotationSettings sourceRotation;
	sourceRotation.Read(args, "source");
	BlockPattern pattern;
	std::string noiseType = args.GetValue("noise", "");
	std::string scaleText = args.GetValue("scale", "");
	pattern.ParsePattern(newBlockName, noiseType, scaleText);
	if (pattern.m_blocks.empty())
	{
		g_engine->m_console->AddLine(Stringf("ERROR: Invalid block pattern '%s'. Use noise=perlin with optional scale=1 to 1048576.", newBlockName.c_str()), DevConsole::COLOR_ERROR);
		return;
	}
	if (!hasSource && (args.HasKey("sourceaxis") || args.HasKey("sourceface") || args.HasKey("sourcerotate")))
	{
		g_engine->m_console->AddLine("ERROR: Source rotation filters require from=", DevConsole::COLOR_ERROR);
		return;
	}

	bool hasAxis = args.HasKey("axis");
	BlockAxis axis = BLOCK_AXIS_Z;
	if (hasAxis)
	{
		std::string axisText = ToLower(args.GetValue("axis", ""));
		if (axisText == "x")
		{
			axis = BLOCK_AXIS_X;
		}
		else if (axisText == "y")
		{
			axis = BLOCK_AXIS_Y;
		}
		else if (axisText == "z")
		{
			axis = BLOCK_AXIS_Z;
		}
		else
		{
			g_engine->m_console->AddLine("ERROR: axis must be x, y, or z", DevConsole::COLOR_ERROR);
			return;
		}
		for (BlockState const& targetState : pattern.m_blocks)
		{
			if (targetState.m_blockID == AIR || targetState.m_blockID == GRASS_BLOCK)
			{
				g_engine->m_console->AddLine("ERROR: Axis arguments are not supported for air or grass blocks", DevConsole::COLOR_ERROR);
				return;
			}
		}
	}

	bool hasFaceRotation = args.HasKey("face") || args.HasKey("rotate") || args.HasKey("rotateface");
	char face = ' ';
	int rotationDegrees = 0;
	BlockFaceRotation faceRotation = BLOCK_ROTATION_0;
	if (hasFaceRotation)
	{
		if (!args.HasKey("face") || !args.HasKey("rotate"))
		{
			g_engine->m_console->AddLine("ERROR: Specify both face= and rotate=", DevConsole::COLOR_ERROR);
			return;
		}
		for (BlockState const& targetState : pattern.m_blocks)
		{
			if (targetState.m_blockID == AIR)
			{
				g_engine->m_console->AddLine("ERROR: Face rotation is not supported for air", DevConsole::COLOR_ERROR);
				return;
			}
		}
		std::string faceText = ToLower(args.GetValue("face", ""));
		if (faceText == "north") face = 'n';
		else if (faceText == "east") face = 'e';
		else if (faceText == "south") face = 's';
		else if (faceText == "west") face = 'w';
		else if (faceText == "top") face = 't';
		else if (faceText == "bottom") face = 'b';
		else
		{
			g_engine->m_console->AddLine("ERROR: Face must be north, east, south, west, top, or bottom", DevConsole::COLOR_ERROR);
			return;
		}

		std::string rotationText = args.GetValue("rotate", "");
		size_t digitIndex = 0;
		bool isNegative = false;
		if (!rotationText.empty() && (rotationText[0] == '+' || rotationText[0] == '-'))
		{
			isNegative = rotationText[0] == '-';
			digitIndex = 1;
		}
		if (digitIndex == rotationText.size())
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		for (/*digitIndex = 0 or 1 depending on positive or negative*/; digitIndex < rotationText.size(); digitIndex++)
		{
			char digit = rotationText[digitIndex];
			if (digit < '0' || digit > '9')
			{
				g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
				return;
			}
			rotationDegrees = (rotationDegrees * 10 + digit - '0') % 360;
		}
		if (isNegative) rotationDegrees = -rotationDegrees;
		if (rotationDegrees % 90 != 0)
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		if (rotationDegrees < 0) rotationDegrees += 360;
		BlockFaceRotation const rotations[4] = { BLOCK_ROTATION_0, BLOCK_ROTATION_90, BLOCK_ROTATION_180, BLOCK_ROTATION_270 };
		faceRotation = rotations[rotationDegrees / 90];
	}

	bool hasSourceAxis = args.HasKey("sourceaxis");
	BlockAxis sourceAxis = BLOCK_AXIS_Z;
	if (hasSourceAxis)
	{
		std::string axisText = ToLower(args.GetValue("sourceaxis", ""));
		if (axisText == "x")
		{
			sourceAxis = BLOCK_AXIS_X;
		}
		else if (axisText == "y")
		{
			sourceAxis = BLOCK_AXIS_Y;
		}
		else if (axisText == "z")
		{
			sourceAxis = BLOCK_AXIS_Z;
		}
		else
		{
			g_engine->m_console->AddLine("ERROR: sourceaxis must be x, y, or z", DevConsole::COLOR_ERROR);
			return;
		}
		if (sourceState.m_blockID == AIR || sourceState.m_blockID == GRASS_BLOCK)
		{
			g_engine->m_console->AddLine("ERROR: Axis arguments are not supported for air or grass blocks", DevConsole::COLOR_ERROR);
			return;
		}
	}

	bool hasSourceFaceRotation = args.HasKey("sourceface") || args.HasKey("sourcerotate");
	char sourceFace = ' ';
	int sourceRotationDegrees = 0;
	BlockFaceRotation sourceFaceRotation = BLOCK_ROTATION_0;
	if (hasSourceFaceRotation)
	{
		if (!args.HasKey("sourceface") || !args.HasKey("sourcerotate"))
		{
			g_engine->m_console->AddLine("ERROR: Specify both sourceface= and sourcerotate=", DevConsole::COLOR_ERROR);
			return;
		}
		if (sourceState.m_blockID == AIR)
		{
			g_engine->m_console->AddLine("ERROR: Face rotation is not supported for air", DevConsole::COLOR_ERROR);
			return;
		}
		std::string faceText = ToLower(args.GetValue("sourceface", ""));
		if (faceText == "north") sourceFace = 'n';
		else if (faceText == "east") sourceFace = 'e';
		else if (faceText == "south") sourceFace = 's';
		else if (faceText == "west") sourceFace = 'w';
		else if (faceText == "top") sourceFace = 't';
		else if (faceText == "bottom") sourceFace = 'b';
		else
		{
			g_engine->m_console->AddLine("ERROR: Face must be north, east, south, west, top, or bottom", DevConsole::COLOR_ERROR);
			return;
		}

		std::string rotationText = args.GetValue("sourcerotate", "");
		size_t digitIndex = 0;
		bool isNegative = false;
		if (!rotationText.empty() && (rotationText[0] == '+' || rotationText[0] == '-'))
		{
			isNegative = rotationText[0] == '-';
			digitIndex = 1;
		}
		if (digitIndex == rotationText.size())
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		for (; digitIndex < rotationText.size(); digitIndex++)
		{
			char digit = rotationText[digitIndex];
			if (digit < '0' || digit > '9')
			{
				g_engine->m_console->AddLine("ERROR: Rotation must be an integer multiple of 90 degrees", DevConsole::COLOR_ERROR);
				return;
			}
			sourceRotationDegrees = (sourceRotationDegrees * 10 + digit - '0') % 360;
		}
		if (isNegative) sourceRotationDegrees = -sourceRotationDegrees;
		if (sourceRotationDegrees % 90 != 0)
		{
			g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
			return;
		}
		if (sourceRotationDegrees < 0) sourceRotationDegrees += 360;
		BlockFaceRotation const rotations[4] = { BLOCK_ROTATION_0, BLOCK_ROTATION_90, BLOCK_ROTATION_180, BLOCK_ROTATION_270 };
		sourceFaceRotation = rotations[sourceRotationDegrees / 90];
	}

	/// Validation Successful
	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "set";

	BlockState newBlockState;
	if (hasAxis)
	{
		newBlockState.m_hasMetadata = true;
		newBlockState.m_metadata.m_axis = axis;
	}
	if (hasFaceRotation)
	{
		newBlockState.m_hasMetadata = true;
		if (face == 'n') newBlockState.m_metadata.m_localNorthRotation = faceRotation;
		else if (face == 'e') newBlockState.m_metadata.m_localEastRotation = faceRotation;
		else if (face == 's') newBlockState.m_metadata.m_localSouthRotation = faceRotation;
		else if (face == 'w') newBlockState.m_metadata.m_localWestRotation = faceRotation;
		else if (face == 't') newBlockState.m_metadata.m_localTopRotation = faceRotation;
		else if (face == 'b') newBlockState.m_metadata.m_localBottomRotation = faceRotation;
	}

	// Capture changes without modifying the world.
	for (int z = selectionMins.z; z <= selectionMaxs.z; z++)
	{
		for (int y = selectionMins.y; y <= selectionMaxs.y; y++)
		{
			for (int x = selectionMins.x; x <= selectionMaxs.x; x++)
			{
				IntVec3 worldCoords(x, y, z);

				BlockHistoryChange change;
				change.m_globalCoords = worldCoords;

				if (!world->GetBlockState(worldCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Cannot set selection because an affected block is unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				if (hasSource)
				{
					if (change.m_beforeChange.m_blockID != sourceState.m_blockID) continue;
					if (change.m_beforeChange.m_variant != sourceState.m_variant) continue;
					BlockMetadata sourceMetadata = change.m_beforeChange.m_hasMetadata ? change.m_beforeChange.m_metadata : BlockMetadata();
					if (hasSourceAxis && sourceMetadata.m_axis != sourceAxis) continue;
					if (hasSourceFaceRotation)
					{
						BlockFaceRotation currentRotation = BLOCK_ROTATION_0;
						switch (sourceFace)
						{
							case 'n':		currentRotation = sourceMetadata.m_localNorthRotation;		break;
							case 'e':		currentRotation = sourceMetadata.m_localEastRotation;		break;
							case 's':		currentRotation = sourceMetadata.m_localSouthRotation;		break;
							case 'w':		currentRotation = sourceMetadata.m_localWestRotation;		break;
							case 't':		currentRotation = sourceMetadata.m_localTopRotation;		break;
							case 'b':		currentRotation = sourceMetadata.m_localBottomRotation;		break;
						}

						if (currentRotation != sourceFaceRotation) continue;
					}
				}

				if (hasSource && !sourceRotation.Matches(change.m_beforeChange)) continue;
				BlockState const& target = pattern.m_blocks[pattern.GetIndex(worldCoords, world->m_seed)];
				change.m_afterChange = newBlockState;
				change.m_afterChange.m_blockID = target.m_blockID;
				change.m_afterChange.m_variant = target.m_variant;
				if (target.m_blockID != AIR) destinationRotation.ApplyRotationSettings(change.m_afterChange);
				if (AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))					continue;
				transaction.m_blockHistoryChanges.push_back(change);
			}
		}
	}

	int replacedBlockCount = (int)transaction.m_blockHistoryChanges.size();
	if (replacedBlockCount == 0)
	{
		g_engine->m_console->AddLine("No blocks needed to be changed", DevConsole::COLOR_INFO_MINOR);
		return;
	}

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: HistoryManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Failed to execute set transaction", DevConsole::COLOR_ERROR);
		return;
	}

	ExtractSelection();
	g_engine->m_console->AddLine(Stringf("Set selection to %s (%i block(s) affected)", blockToReplaceName.c_str(), replacedBlockCount), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_setbiome(EventArgs& args)
{
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first using pos1 and pos2", DevConsole::COLOR_ERROR);
		return;
	}

	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	World* world = m_owner->m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: HistoryManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	std::string biomeText = ToLower(args.GetValue("biome", ""));
	if (biomeText.empty())
	{
		g_engine->m_console->AddLine("ERROR: Biome argument is empty", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: setbiome biome=darkforest", DevConsole::COLOR_ERROR);
		return;
	}

	BiomeType biomeType = BiomeType::UNKNOWN;
	for (int biomeIndex = 0; biomeIndex < (int)BiomeType::NUM_BIOME_TYPES; biomeIndex++)
	{
		BiomeType candidate = (BiomeType)biomeIndex;
		if (candidate == BiomeType::UNKNOWN) continue;

		std::string candidateBiome = ToLower(GetBiomeNameFromBiomeType_NoSpacing(candidate));
		if (candidateBiome == biomeText)
		{
			biomeType = candidate;
			break;
		}
	}
	if (biomeType == BiomeType::UNKNOWN)
	{
		g_engine->m_console->AddLine(Stringf("ERROR: Unknown biome '%s'", biomeText.c_str()), DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "setbiome";

	// Capture each column once without modifying the world.
	for (int y = selectionMins.y; y <= selectionMaxs.y; y++)
	{
		for (int x = selectionMins.x; x <= selectionMaxs.x; x++)
		{
			IntVec3 columnCoords(x, y, 0);
			Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(columnCoords));
			TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(columnCoords) : nullptr;
			if (!column)
			{
				g_engine->m_console->AddLine("ERROR: Cannot set biome because an affected column is unavailable", DevConsole::COLOR_ERROR);
				return;
			}
			if (column->m_biomeType == biomeType) continue;

			BiomeHistoryChange change;
			change.m_globalCoords = columnCoords;
			change.m_beforeChange = column->m_biomeType;
			change.m_afterChange = biomeType;
			transaction.m_biomeHistoryChanges.push_back(change);
		}
	}

	int changedColumnCount = (int)transaction.m_biomeHistoryChanges.size();
	if (changedColumnCount == 0)
	{
		g_engine->m_console->AddLine("No columns needed to be changed", DevConsole::COLOR_INFO_MINOR);
		return;
	}

	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Failed to execute setbiome transaction", DevConsole::COLOR_ERROR);
		return;
	}

	ExtractSelection();
	std::string biomeName = GetBiomeNameFromBiomeType(biomeType);
	g_engine->m_console->AddLine(Stringf("Set biome to %s (%i column(s) affected across their full height)", biomeName.c_str(), changedColumnCount), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::ApplySelectionRotation(BlockRotationOperation operation, BlockAxis axis, char face, int rotationDegrees)
{
	if (operation != BlockRotationOperation::AXIS && operation != BlockRotationOperation::FACE) return;
	if (operation == BlockRotationOperation::AXIS && axis != BLOCK_AXIS_X && axis != BLOCK_AXIS_Y && axis != BLOCK_AXIS_Z) return;
	if (operation == BlockRotationOperation::FACE && (rotationDegrees % 90 != 0 || (face != 'n' && face != 'e' && face != 's' && face != 'w' && face != 't' && face != 'b'))) return;
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first using pos1 and pos2", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	Game* game = m_owner->m_game;
	if (!game)
	{
		g_engine->m_console->AddLine("ERROR: Game is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	World* world = game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: HistoryManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();
	WorldEditTransactionStack transaction;
	transaction.m_commandName = operation == BlockRotationOperation::AXIS ? "rotateaxis" : "rotateface";

	// Capture the full selection before executing any changes.
	for (int z = selectionMins.z; z <= selectionMaxs.z; z++)
	{
		for (int y = selectionMins.y; y <= selectionMaxs.y; y++)
		{
			for (int x = selectionMins.x; x <= selectionMaxs.x; x++)
			{
				BlockHistoryChange change;
				change.m_globalCoords = IntVec3(x, y, z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Cannot rotate selection because an affected block is unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				change.m_afterChange = change.m_beforeChange;
				if (operation == BlockRotationOperation::AXIS)
				{
					BlockRotationUtils::GetStatusForSetAxis(change.m_afterChange, axis);
				}
				else
				{
					BlockRotationUtils::GetRotateFaceStatus(change.m_afterChange, face, rotationDegrees);
				}
				if (AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange)) continue;
				transaction.m_blockHistoryChanges.push_back(change);
			}
		}
	}

	int changedBlockCount = (int)transaction.m_blockHistoryChanges.size();
	if (changedBlockCount == 0)
	{
		g_engine->m_console->AddLine("No blocks needed to be changed (air and unsupported axis changes are skipped)", DevConsole::COLOR_INFO_MINOR);
		return;
	}
	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Failed to execute rotation transaction", DevConsole::COLOR_ERROR);
		return;
	}

	ExtractSelection();
	g_engine->m_console->AddLine(Stringf("%s changed %i block(s)", operation == BlockRotationOperation::AXIS ? "rotateaxis" : "rotateface", changedBlockCount), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::ApplyBlockRotation(IntVec3 const& coords, BlockRotationOperation operation, int axisIndex, int faceIndex, int degrees)
{
	if (!m_owner)																				return;

	Game* game = m_owner->m_game;
	if (!game)																					return;

	World* world = game->m_world;
	if (!world)																					return;

	if (operation != BlockRotationOperation::AXIS && operation != BlockRotationOperation::FACE) return;
	if (operation == BlockRotationOperation::AXIS && (axisIndex < 0 || axisIndex > 2))			return;
	if (operation == BlockRotationOperation::FACE && (faceIndex < 0 || faceIndex > 5))			return;
	if (operation == BlockRotationOperation::FACE && degrees % 90 != 0)							return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)																		return;

	BlockHistoryChange blockHistoryChange;
	blockHistoryChange.m_globalCoords = coords;

	if (!world->GetBlockState(coords, blockHistoryChange.m_beforeChange))
	{
		g_engine->m_console->AddLine("ERROR: Transform target is unavailable", DevConsole::COLOR_ERROR);
		return;
	}

	blockHistoryChange.m_afterChange = blockHistoryChange.m_beforeChange;
	BlockAxis axes[] = { BLOCK_AXIS_X, BLOCK_AXIS_Y, BLOCK_AXIS_Z };
	char faces[] = { 'n', 'e', 's', 'w', 't', 'b' };
	if (operation == BlockRotationOperation::AXIS)
	{
		BlockRotationUtils::GetStatusForSetAxis(blockHistoryChange.m_afterChange, axes[axisIndex]);
	}
	else
	{
		BlockRotationUtils::GetRotateFaceStatus(blockHistoryChange.m_afterChange, faces[faceIndex], degrees);
	}
	if (AreBlockStatesEqual(blockHistoryChange.m_beforeChange, blockHistoryChange.m_afterChange)) return;

	WorldEditTransactionStack transaction;
	transaction.m_commandName = operation == BlockRotationOperation::AXIS ? "rotateaxis" : "rotateface";
	transaction.m_blockHistoryChanges.push_back(blockHistoryChange);
	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Failed to transform block", DevConsole::COLOR_ERROR);
		return;
	}
	RequestSelectionExtraction();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::PrintVoxelVolumeSelection()
{
	if (!HasValidSelection())	return;
	g_engine->m_console->AddLine(Stringf("Total volume: %i", GetTotalVolumeFromPositions()), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::PrintBoxVolumeDimensions()
{
	if (!HasValidSelection())	return;
	IntVec3 selectionDimensions = GetUserSelectionDimensions();
	g_engine->m_console->AddLine(Stringf("Selection Box Dimensions: %i x %i x %i", selectionDimensions.x, selectionDimensions.y, selectionDimensions.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::PrintBoxPositions()
{
	if (!HasValidSelection())	return;
	g_engine->m_console->AddLine(Stringf("Position 1 Coords: %i, %i, %i", m_positionOne.x, m_positionOne.y, m_positionOne.z), DevConsole::COLOR_INFO_MINOR);
	g_engine->m_console->AddLine(Stringf("Position 2 Coords: %i, %i, %i", m_positionTwo.x, m_positionTwo.y, m_positionTwo.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::PrintExtractedBlocksInfo()
{
	if (!HasExtractedSelection())	return;
	if (m_selection.m_blockProperties.empty())
	{
		g_engine->m_console->AddLine("No blocks extracted", DevConsole::COLOR_INFO_MINOR);
	}

	int const BLOCK_ID_SIZE = 255;
	int blockIDCount[BLOCK_ID_SIZE] = { 0 };	// Set ALL to zero

	for (BlockState blockProperty : m_selection.m_blockProperties)
	{
		int blockID = blockProperty.m_blockID;
		blockIDCount[blockID]++;
	}

	for (int blockIDIndex = 0; blockIDIndex < BLOCK_ID_SIZE; blockIDIndex++)
	{
		unsigned int count = blockIDCount[blockIDIndex];

		if (count == 0)				continue;

		BlockDefinition* blockDefinition = BlockDefinition::GetByID((BlockID)blockIDIndex);
		if (!blockDefinition)		continue;

		g_engine->m_console->AddLine(Stringf("%s: %i", blockDefinition->m_name.c_str(), count), DevConsole::COLOR_INFO_MINOR);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_pos1(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_pos1(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_pos2(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_pos2(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_clearpos(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_clearpos();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_selectioninfo(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_selectioninfo();
	return true;
}

//-----------------------------------------------------------------------------------------------
bool SelectionManager::Command_rotateaxis(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: SelectionManager is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_rotateaxis(args);
	return true;
}

//-------------------------------------------------------------------------
bool SelectionManager::Command_rotateface(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: SelectionManager is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_rotateface(args);
	return true;
}

//-----------------------------------------------------------------------------------------------
bool SelectionManager::Command_replace(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_replace(args);
	return true;
}

//-----------------------------------------------------------------------------------------------
bool SelectionManager::Command_set(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_set(args);
	return true;
}

//-----------------------------------------------------------------------------------------------
bool SelectionManager::Command_setbiome(EventArgs& args)
{
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System not found", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game not found", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_setbiome(args);
	return true;
}

//-------------------------------------------------------------------------
void SelectionManager::OnCommand_move(IntVec3 const& moveOffsetCoords)
{
	if (!m_owner)								return;
	if (!m_owner->m_game)						return;
	if (!m_owner->m_selectionManager)			return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)						return;

	World* world = m_owner->m_game->m_world;
	if (!world)									return;

	ExtractSelection();
	BlockSelection const* blockSelection = GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to move", DevConsole::COLOR_ERROR);
		return;
	}

	if (moveOffsetCoords.x == 0 && moveOffsetCoords.y == 0 && moveOffsetCoords.z == 0) return;

	IntVec3 dimensions = blockSelection->m_dimensions;
	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0 || blockSelection->m_blockProperties.size() != expectedCount) return;

	IntVec3 sourceMins = blockSelection->m_sourceWorldMins;
	IntVec3 destinationMins = sourceMins + moveOffsetCoords;
	BlockState airState;

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "move";

	// Every source coordinate is recorded once. Overlapping destination blocks
	// receive the state from their corresponding original source coordinate.
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				BlockHistoryChange change;
				change.m_globalCoords = sourceMins + localCoords;
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Move failed: source block unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				IntVec3 incomingLocal = localCoords - moveOffsetCoords;
				bool isOverlapping = incomingLocal.x >= 0 && incomingLocal.x < dimensions.x && incomingLocal.y >= 0 && incomingLocal.y < dimensions.y && incomingLocal.z >= 0 && incomingLocal.z < dimensions.z;

				if (isOverlapping)
				{
					int incomingIndex = incomingLocal.x + dimensions.x * incomingLocal.y + dimensions.x * dimensions.y * incomingLocal.z;
					change.m_afterChange = blockSelection->m_blockProperties[incomingIndex];
				}
				else
				{
					change.m_afterChange = airState;
				}

				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	// Destination coordinates outside the source region have not been recorded.
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				IntVec3 destination = destinationMins + localCoords;
				IntVec3 sourceLocal = destination - sourceMins;
				bool isOverlapping = sourceLocal.x >= 0 && sourceLocal.x < dimensions.x && sourceLocal.y >= 0 && sourceLocal.y < dimensions.y && sourceLocal.z >= 0 && sourceLocal.z < dimensions.z;
				if (isOverlapping) continue;

				BlockHistoryChange change;
				change.m_globalCoords = destination;
				if (!world->GetBlockState(destination, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Move failed: destination block unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				int index = x + dimensions.x * y + dimensions.x * dimensions.y * z;
				change.m_afterChange = blockSelection->m_blockProperties[index];
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	if (transaction.m_blockHistoryChanges.empty())	return;
	if (!m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Move transaction failed", DevConsole::COLOR_ERROR);
		return;
	}
	RequestSelectionExtraction();
	g_engine->m_console->AddLine(Stringf("Selection moved by x=%i, y=%i, z=%i", moveOffsetCoords.x, moveOffsetCoords.y, moveOffsetCoords.z), DevConsole::COLOR_INFO_MINOR);
}

//-------------------------------------------------------------------------
bool SelectionManager::Command_move(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		g_engine->m_console->AddLine("Selection did not move, specify which direction the selection should move to", DevConsole::COLOR_ERROR);
		return true;
	}

	int x = args.GetValue("x", 0);
	int y = args.GetValue("y", 0);
	int z = args.GetValue("z", 0);

	if (x == 0 && y == 0 && z == 0)
	{
		g_engine->m_console->AddLine("Selection did not move, specify which direction the selection should move to", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_move(IntVec3(x, y, z));
	return true;
}

//-------------------------------------------------------------------------
unsigned int SelectionManager::GetSelectionRevision() const
{
	return m_selectionRevision;
}

//-------------------------------------------------------------------------
void SelectionManager::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("move", Command_move);
	g_engine->m_events->UnSubscribeEventCallbackFunction("pos1", Command_pos1);
	g_engine->m_events->UnSubscribeEventCallbackFunction("pos2", Command_pos2);
	g_engine->m_events->UnSubscribeEventCallbackFunction("clearpos", Command_clearpos);
	g_engine->m_events->UnSubscribeEventCallbackFunction("selectioninfo", Command_selectioninfo);
	g_engine->m_events->UnSubscribeEventCallbackFunction("replace", Command_replace);
	g_engine->m_events->UnSubscribeEventCallbackFunction("set", Command_set);
	g_engine->m_events->UnSubscribeEventCallbackFunction("setbiome", Command_setbiome);
	g_engine->m_events->UnSubscribeEventCallbackFunction("rotateaxis", Command_rotateaxis);
	g_engine->m_events->UnSubscribeEventCallbackFunction("rotateface", Command_rotateface);
}