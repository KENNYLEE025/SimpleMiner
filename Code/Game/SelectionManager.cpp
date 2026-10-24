#include "Game/SelectionManager.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Vertex.hpp"
#include <Engine/Math/RaycastUtils.hpp>

extern SelectionManager* g_selectionManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionManager::SelectionManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_selectionManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionManager::~SelectionManager()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("pos1", Command_pos1);
	g_engine->m_events->SubscribeEventCallbackFunction("pos2", Command_pos2);
	g_engine->m_events->SubscribeEventCallbackFunction("clearpos", Command_clearpos);
	g_engine->m_events->SubscribeEventCallbackFunction("selectioninfo", Command_selectioninfo);
	g_engine->m_events->SubscribeEventCallbackFunction("flip", Command_flip);
	g_engine->m_events->SubscribeEventCallbackFunction("rotate", Command_rotate);
	g_engine->m_events->SubscribeEventCallbackFunction("replace", Command_replace);
	g_engine->m_events->SubscribeEventCallbackFunction("set", Command_set);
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
	if (m_owner && m_owner->m_selectionEditor)
	{
		m_owner->m_selectionEditor->ClearSelection();
	}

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
	// Validation Checks
	if (!HasValidSelection())	return;
	if (!m_owner)				return;
	if (!m_owner->m_game)		return;
	
	World* world = m_owner->m_game->m_world;
	if (!world)	return;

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

	if (m_owner->m_selectionEditor)
	{
		m_owner->m_selectionEditor->SetSelection(m_selection);
	}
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

		g_engine->m_console->AddLine(Stringf("Position 1 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z),  DevConsole::COLOR_INFO_MINOR);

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

		g_engine->m_console->AddLine(Stringf("Position 2 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z),  DevConsole::COLOR_INFO_MINOR);
		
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
		
		g_engine->m_console->AddLine(Stringf("Position 2 set to coords: %i, %i, %i", selectionPosition.x, selectionPosition.y, selectionPosition.z),  DevConsole::COLOR_INFO_MINOR);
		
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
	g_engine->m_console->AddLine("pos1 and pos2 cleared",  DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_selectioninfo()
{
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first (pos1 and pos2) before using this command", DevConsole::COLOR_ERROR);
	}
	m_owner->PrintBars();
	PrintBoxPositions();
	PrintVoxelVolumeSelection();
	PrintBoxVolumeDimensions();
	PrintExtractedBlocksInfo();
	m_owner->PrintBars();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_flip(EventArgs& args)
{
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	ClipboardManager* clipboardManager = m_owner->m_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: ClipboardManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	if (!clipboardManager->HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Provide a region and copy first before using flip", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("flip"))
	{
		g_engine->m_console->AddLine("ERROR: Provide a flip direction", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: flip flip=x", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: flip flip=y", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: flip flip=z", DevConsole::COLOR_ERROR);
		return;
	}
	
	char flipDirection = args.GetValue("flip", ' ');		//TODO: Make this a better name for flip direction
	if (flipDirection != 'x' && flipDirection != 'y' && flipDirection != 'z')
	{
		g_engine->m_console->AddLine("ERROR: Invalid character for flip direction", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: flip flip=x", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: flip flip=y", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: flip flip=z", DevConsole::COLOR_ERROR);
		return;
	}

	clipboardManager->FlipClipboard(flipDirection);
	g_engine->m_console->AddLine(Stringf("Successfully flipped clipboard in the %c axis", flipDirection), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_rotate(EventArgs& args)
{
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	ClipboardManager* clipboardManager = m_owner->m_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: ClipboardManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	if (!clipboardManager->HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Provide a region and copy first before using flip", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("rotate"))
	{
		g_engine->m_console->AddLine("ERROR: Provide a rotation", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: rotate rotate=90", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: rotate rotate=-90", DevConsole::COLOR_ERROR);
		return;
	}

	int rotationDegrees = args.GetValue("rotate", 0);
	if (rotationDegrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}

	clipboardManager->RotateClipboard(rotationDegrees);
	g_engine->m_console->AddLine(Stringf("Successfully rotated the clipboard %i degrees"), DevConsole::COLOR_INFO_MINOR);
	g_engine->m_console->AddLine(Stringf("Note: All rotations are clockwise"), DevConsole::COLOR_INFO_MINOR);
}

//-----------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_localrotate(EventArgs& args)
{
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

	ClipboardManager* clipboardManager = m_owner->m_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: ClipboardManager is not initialized", DevConsole::COLOR_ERROR);
		return;
	}
	if (!clipboardManager->HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Provide a region and copy first before using flip", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("face"))
	{
		g_engine->m_console->AddLine("ERROR: Provide a face to rotate", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: localrotate face=w rotate=90", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Faces: n, e, s, w, t, b", DevConsole::COLOR_ERROR);
	}

	if (!args.HasKey("rotate"))
	{
		g_engine->m_console->AddLine("ERROR: Provide a value of a face to rotate", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: localrotate face=w rotate=90", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Faces: n, e, s, w, t, b", DevConsole::COLOR_ERROR);
	}

	unsigned char faceToRotate = (unsigned char)(std::tolower(args.GetValue("face", ' ')));
	if (faceToRotate != 'n' && faceToRotate != 'e' && faceToRotate != 's' && faceToRotate != 'w' && faceToRotate != 't' && faceToRotate != 'b')
	{
		g_engine->m_console->AddLine("ERROR: Invalid face to rotate", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: localrotate face=w rotate=90", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Faces: n, e, s, w, t, b", DevConsole::COLOR_ERROR);
	}

	int rotationDegrees = args.GetValue("rotate", 0);
	if (rotationDegrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}

	LocalRotateFace(faceToRotate, rotationDegrees);
}

//-----------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_replace(EventArgs& args)
{
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first (pos1 and pos2) before using replace", DevConsole::COLOR_ERROR);
		return;
	}

	if (!m_owner || !m_owner->m_game || !m_owner->m_game->m_world)
	{
		g_engine->m_console->AddLine("ERROR: World is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("from") || !args.HasKey("to"))
	{
		g_engine->m_console->AddLine("ERROR: replace requires from= and to=", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: replace from=Stone to=Dirt", DevConsole::COLOR_ERROR);
		return;
	}

	std::string blockToReplaceName = args.GetValue("from", "");
	std::string newBlockName = args.GetValue("to", "");

	if (blockToReplaceName.empty() || newBlockName.empty())
	{
		g_engine->m_console->AddLine("ERROR: from= and to= cannot be empty", DevConsole::COLOR_ERROR);
		return;
	}

	std::string blockToReplaceNameLower = ToLower(blockToReplaceName);
	std::string newBlockNameLower = ToLower(newBlockName);

	BlockID fromBlockID = AIR;
	unsigned char fromVariant = 0;

	BlockID toBlockID = AIR;
	unsigned char toVariant = 0;

	bool isFromBlockFound = BlockDefinition::GetBlockAndVariantByName(blockToReplaceName, fromBlockID, fromVariant);
	bool isToBlockFound = BlockDefinition::GetBlockAndVariantByName(newBlockName, toBlockID, toVariant);

	if (!isFromBlockFound)
	{
		g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", blockToReplaceName.c_str()), DevConsole::COLOR_ERROR);
		return;
	}

	if (!isToBlockFound)
	{
		g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", newBlockName.c_str()), DevConsole::COLOR_ERROR);
		return;
	}

	World* world = m_owner->m_game->m_world;

	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "replace";

	BlockState newBlockState;
	newBlockState.m_blockID = toBlockID;
	newBlockState.m_variant = toVariant;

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

				if (change.m_beforeChange.m_blockID != fromBlockID) continue;
				if (change.m_beforeChange.m_variant != fromVariant) continue;

				change.m_afterChange = newBlockState;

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

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::OnCommand_set(EventArgs& args)
{
	if (!HasValidSelection())
	{
		g_engine->m_console->AddLine("ERROR: Make a selection first (pos1 and pos2) before using replace", DevConsole::COLOR_ERROR);
		return;
	}

	if (!m_owner || !m_owner->m_game || !m_owner->m_game->m_world)
	{
		g_engine->m_console->AddLine("ERROR: World is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("block"))
	{
		g_engine->m_console->AddLine("ERROR: replace requires block=", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: set block=Stone", DevConsole::COLOR_ERROR);
		return;
	}

	std::string blockToReplaceName = args.GetValue("block", "");
	if (blockToReplaceName.empty())
	{
		g_engine->m_console->AddLine("ERROR: block= cannot be empty", DevConsole::COLOR_ERROR);
		return;
	}

	std::string blockToReplaceNameLowercase = ToLower(blockToReplaceName);

	BlockID replaceBlockID = AIR;
	unsigned char blockVariant = 0;

	bool isBlockFound = BlockDefinition::GetBlockAndVariantByName(blockToReplaceName.c_str(), replaceBlockID, blockVariant);
	if (!isBlockFound)
	{
		g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", blockToReplaceName.c_str()), DevConsole::COLOR_ERROR);
		return;
	}

	World* world = m_owner->m_game->m_world;

	IntVec3 selectionMins = GetSelectionMins();
	IntVec3 selectionMaxs = GetSelectionMaxs();

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "set";

	BlockState newBlockState;
	newBlockState.m_blockID = replaceBlockID;
	newBlockState.m_variant = blockVariant;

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

				change.m_afterChange = newBlockState;

				if (AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))	continue;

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
void SelectionManager::LocalRotateFace(unsigned char faceToRotate, int rotationDegrees)
{
	UNUSED(rotationDegrees);
	switch (faceToRotate)
	{
		case 'n': break;
		case 'e': break;
		case 's': break;
		case 'w': break;
		case 't': break;
		case 'b': break;
	}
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
	g_engine->m_console->AddLine(Stringf("Selection Box Dimensions: %i x %i x %i", selectionDimensions.x, selectionDimensions.y, selectionDimensions.z),  DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::PrintBoxPositions()
{
	if (!HasValidSelection())	return;
	g_engine->m_console->AddLine(Stringf("Position 1 Coords: %i, %i, %i", m_positionOne.x, m_positionOne.y, m_positionOne.z),  DevConsole::COLOR_INFO_MINOR);
	g_engine->m_console->AddLine(Stringf("Position 2 Coords: %i, %i, %i", m_positionTwo.x, m_positionTwo.y, m_positionTwo.z),  DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionManager::PrintExtractedBlocksInfo()
{
	if (!HasExtractedSelection())	return;
	if (m_selection.m_blockProperties.empty())
	{
		g_engine->m_console->AddLine("No blocks extracted",  DevConsole::COLOR_INFO_MINOR);
	}

	int const BLOCK_ID_SIZE = 256;			//TODO Find a way to make this more scalable as we may have more than 256 blockIDs
	int blockIDCount[BLOCK_ID_SIZE] = {0};	// Set ALL to zero
	
	for (BlockState blockProperty : m_selection.m_blockProperties)
	{
		int blockID = blockProperty.m_blockID;
		blockIDCount[blockID]++;
	}

	for (int blockIDIndex = 0; blockIDIndex < BLOCK_ID_SIZE; blockIDIndex++)
	{
		unsigned int count = blockIDCount[blockIDIndex];

		if (count == 0)	continue;

		BlockDefinition* blockDefinition = BlockDefinition::GetByID((BlockID)blockIDIndex);
		if (!blockDefinition)		continue;

		g_engine->m_console->AddLine(Stringf("%s: %i", blockDefinition->m_name.c_str(), count),  DevConsole::COLOR_INFO_MINOR);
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_flip(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_flip(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionManager::Command_rotate(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionManager)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionManager->OnCommand_rotate(args);
	return true;
}

//-----------------------------------------------------------------------------------------------
bool SelectionManager::Command_localrotate(EventArgs& args)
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

	g_selectionManager->OnCommand_localrotate(args);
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