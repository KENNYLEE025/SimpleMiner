#include "Game/SelectionEditor.hpp"

#include "Game/BlockState.hpp"
#include "Game/Player.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EventSystem.hpp"

extern SelectionEditor* g_selectionEditor = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor::SelectionEditor(EditorSystem* owner)
	: m_owner(owner)
{
	InitializeSelectionEditorCamera();
	g_selectionEditor = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor::~SelectionEditor()
{
	UnsubscribeCommands();

	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}

	if (m_grassOverlayVertexBuffer)
	{
		delete m_grassOverlayVertexBuffer;
		m_grassOverlayVertexBuffer = nullptr;
	}

	if (m_grassOverlayIndexBuffer)
	{
		delete m_grassOverlayIndexBuffer;
		m_grassOverlayIndexBuffer;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SubscribeCommands()
{
	g_engine->m_events->SubscribeEventCallbackFunction("commitchanges", Command_commitchanges);
	g_engine->m_events->SubscribeEventCallbackFunction("revertchanges", Command_revertchanges);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::UnsubscribeCommands()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("commitchanges", Command_commitchanges);
	g_engine->m_events->UnSubscribeEventCallbackFunction("revertchanges", Command_revertchanges);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::InitializeSelectionEditorCamera()
{
	Player* player = m_owner->m_game->m_player;
	if (player)
	{
		m_selectionEditorFov = player->m_fov;
		m_selectionEditorZNear = player->m_zNear;
		m_selectionEditorZFar = player->m_zFar;

		m_camera.SetPerspectiveView(1.f, m_selectionEditorFov, m_selectionEditorZNear, m_selectionEditorZFar);

		Vec3 iBasis = Vec3(1.f, 0.f, 0.f);
		Vec3 jBasis = Vec3(0.f, 1.f, 0.f);
		Vec3 kBasis = Vec3(0.f, 0.f, 1.f);
		Vec3 tBasis = Vec3(0.f, 0.f, 0.f);

		Mat44 cameraToRender;
		cameraToRender.SetIJKT3D(kBasis, -iBasis, jBasis, tBasis);

		m_camera.SetCameraToRenderTransform(cameraToRender);
		m_camera.SetPositionAndOrientation(Vec3(-10.f, -10.f, 10.f), EulerAngles(45.f, 30.f, 0.f));
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Update(float deltaSeconds)
{
	if (!m_hasSelection)	return;
	if (!m_owner)			return;
	if (!m_owner->m_game)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)	return;

	if (m_owner->m_game->m_mainViewportSpace == VIEWPORT_LOCAL)
	{
		if (player->m_spectatorMode == FREECAM_XYZ)
		{
			Update_CameraMovementInputXYZ(deltaSeconds);
		}
		else if (player->m_spectatorMode == FREECAM_XY)
		{
			Update_CameraMovementInputXY(deltaSeconds);
		}

		Update_CameraRotation();
		m_camera.SetPositionAndOrientation(m_position, m_orientation);

		Update_LookAtBlock();

		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))
		{
			Event_OnBlockBreak();
		}

		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
		{
			Event_OnBlockPlace();
		}
	}

	if (m_isMeshDirty)
	{
		RebuildUserSelectionMesh();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Render() const
{
	if (!m_hasSelection)	return;
	if (!m_vertexBuffer || !m_indexBuffer || m_indexCount == 0)	return;
	if (!m_owner)		return;

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	g_engine->m_renderer->BindTexture(world->m_spritesheetTexture);
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, m_indexCount);
}

//---------------------------o-----------------------------------------------------------------------------------------------------------------------
void SelectionEditor::RenderPreviewChanges() const
{
	if (!m_hasSelection)	return;
	if (!HasUncommittedChanges())	return;

	std::vector<Vertex> previewChangesVerts;
	IntVec3 dimensions = m_blockSelection.m_dimensions;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				int blockIndex = GetIndexFromLocalCoords(localCoords);

				SelectionChangeType changeType = GetChangeType(blockIndex);

				if (changeType == SELECTION_CHANGE_NONE)	continue;

				IntVec3 worldCoords = m_blockSelection.m_sourceWorldMins + localCoords;
				Vec3 mins = Vec3((float)worldCoords.x, (float)worldCoords.y, (float)worldCoords.z);
				Vec3 maxs = mins + Vec3(1.f, 1.f, 1.f);

				Rgba8 previewColor = GetColorFromChange(changeType);

				AddVertsForAABB3D(previewChangesVerts, AABB3(mins, maxs), previewColor);
			}
		}
	}

	if (previewChangesVerts.empty())	return;

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_renderer->DrawVertexArray((int)previewChangesVerts.size(), previewChangesVerts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::HasUncommittedChanges() const
{
	int editedUserSelectionCount = (int)m_blockSelection.m_blockProperties.size();
	int originalUserSelectionCount = (int)m_originalBlockSelection.m_blockProperties.size();
	if (editedUserSelectionCount != originalUserSelectionCount)		return true;
	
	for (int blockIndex = 0; blockIndex < editedUserSelectionCount; blockIndex++)
	{
		if (GetChangeType(blockIndex) != SELECTION_CHANGE_NONE)
		{
			return true;
		}
	}

	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::CommitChanges()
{
	if (!m_hasSelection)        return false;
	if (!m_owner)               return false;
	if (!m_owner->m_game)       return false;
	if (!m_owner->m_historyManager) return false;

	World* world = m_owner->m_game->m_world;
	if (!world) return false;

	IntVec3 dimensions = m_blockSelection.m_dimensions;

	if (m_blockSelection.m_blockProperties.size() != m_originalBlockSelection.m_blockProperties.size())
	{
		return false;
	}

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "commitchanges";

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				int blockIndex = GetIndexFromLocalCoords(localCoords);

				if (GetChangeType(blockIndex) == SELECTION_CHANGE_NONE) continue;

				BlockHistoryChange change;
				change.m_globalCoords = m_blockSelection.m_sourceWorldMins + localCoords;
				change.m_afterChange = m_blockSelection.m_blockProperties[blockIndex];

				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Cannot commit changes because an affected block is unavailable", DevConsole::COLOR_ERROR);
					return false;
				}

				BlockState const& originalState = m_originalBlockSelection.m_blockProperties[blockIndex];

				if (!AreBlockStatesEqual(change.m_beforeChange, originalState))
				{
					g_engine->m_console->AddLine(Stringf("ERROR: Selection conflict at (%i, %i, %i)", change.m_globalCoords.x, change.m_globalCoords.y, change.m_globalCoords.z), DevConsole::COLOR_ERROR);
					return false;
				}

				if (AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange)) continue;

				transaction.m_blockHistoryChanges.push_back(change);
			}
		}
	}

	if (transaction.m_blockHistoryChanges.empty())
	{
		return false;
	}

	if (!m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Failed to execute selection commit transaction", DevConsole::COLOR_ERROR);
		return false;
	}

	m_originalBlockSelection = m_blockSelection;
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::RevertChanges()
{
	if (!m_hasSelection)		return;
	m_blockSelection = m_originalBlockSelection;
	m_isMeshDirty = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelection(BlockSelection const& blockSelection)
{
	m_originalBlockSelection = blockSelection;
	m_blockSelection = blockSelection;

	m_hasSelection = true;
	m_isMeshDirty = true;


	FrameCameraToSelection();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::ClearSelection()
{
	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}

	m_indexCount = 0;

	m_blockSelection = BlockSelection();
	m_originalBlockSelection = BlockSelection();

	m_vertexes.clear();
	m_indexes.clear();

	m_hasSelection = false;
	m_isMeshDirty = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::HasSelection() const
{
	return m_hasSelection;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection const& SelectionEditor::GetSelection() const
{
	return m_blockSelection;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection& SelectionEditor::GetSelection()
{
	return m_blockSelection;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelectionEditorViewport(AABB2 const& viewport)
{
	m_camera.SetViewport(viewport);

	IntVec2 clientDimensions = g_engine->m_window->GetClientDimensions();

	float viewportWidth = (viewport.m_maxs.x - viewport.m_mins.x) * (float)clientDimensions.x;
	float viewportHeight = (viewport.m_maxs.y - viewport.m_mins.y) * (float)clientDimensions.y;

	if (viewportHeight <= 0.f)	return;

	float aspect = viewportWidth / viewportHeight;

	m_camera.SetPerspectiveView(aspect, m_selectionEditorFov, m_selectionEditorZNear, m_selectionEditorZFar);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelectionEditorViewportDimensions(IntVec2 const& dimensions)
{
	if (dimensions.x <= 0 || dimensions.y <= 0)	return;

	float aspect = (float)dimensions.x / (float)dimensions.y;
	m_camera.SetViewport(AABB2::ZERO_TO_ONE);
	m_camera.SetPerspectiveView(aspect, m_selectionEditorFov, m_selectionEditorZNear, m_selectionEditorZFar
	);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::FrameCameraToSelection()
{
	if (!m_hasSelection)	return;
	
	IntVec3 dimensions = m_blockSelection.m_dimensions;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)
	{
		return;
	}

	Vec3 selectionCenter = Vec3((float)dimensions.x * 0.5f, (float)dimensions.y * 0.5f, (float)dimensions.z * 0.5f);
	float largestDimension = (float)dimensions.x;

	if ((float)dimensions.y > largestDimension)
	{
		largestDimension = (float)dimensions.y;
	}

	if ((float)dimensions.z > largestDimension)
	{
		largestDimension = (float)dimensions.z;
	}
	
	// Frame camera 
	float cameraDistance = largestDimension * 2.f;
	m_orientation = EulerAngles(45.f, 30.f, 0.f);
	Vec3 forward = m_orientation.GetForwardDir_IFwd_JLeft_KUp();
	m_position = selectionCenter - (forward * cameraDistance);
	m_camera.SetPositionAndOrientation(m_position, m_orientation);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Vec3 SelectionEditor::GetUserSelectionCameraPosition() const
{
	return m_position;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
EulerAngles SelectionEditor::GetUserSelectionCameraOrientation() const
{
	return m_orientation;
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_LookAtBlock()
{	
	if (!m_owner)			return;
	if (!m_owner->m_game)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)	return;

	Vec3 rayStart = m_camera.GetPosition();
	Vec3 rayForward = m_orientation.GetForwardDir_IFwd_JLeft_KUp();

	m_blockRaycastResult = RaycastVsBlocksInLocalSpace(rayStart, rayForward, player->m_lookAtBlockRange);
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_CameraMovementInputXY(float deltaSeconds)
{
	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;

	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUp = 0.f;

	if (g_engine->m_input->IsKeyDown('W'))				moveForward += 1.f;
	if (g_engine->m_input->IsKeyDown('S'))				moveForward -= 1.f;
	if (g_engine->m_input->IsKeyDown('D'))				moveRight += 1.f;
	if (g_engine->m_input->IsKeyDown('A'))				moveRight -= 1.f;
	if (g_engine->m_input->IsKeyDown('Q'))				moveUp += 1.f;
	if (g_engine->m_input->IsKeyDown('E'))				moveUp -= 1.f;

	float yawDegrees = m_orientation.m_yawDegrees;
	Vec3 forwardXY = Vec3(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
	Vec3 leftXY = Vec3(-SinDegrees(yawDegrees), CosDegrees(yawDegrees), 0.f);
	Vec3 rightXY = -leftXY;

	Vec3 velocity = (forwardXY * moveForward + rightXY * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * moveUp * movementSpeed;

	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_CameraMovementInputXYZ(float deltaSeconds)
{
	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUpWorld = 0.f;

	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;
	if (g_engine->m_input->IsKeyDown('W'))	moveForward += 1.f;
	if (g_engine->m_input->IsKeyDown('S'))	moveForward -= 1.f;
	if (g_engine->m_input->IsKeyDown('D'))	moveRight += 1.f;
	if (g_engine->m_input->IsKeyDown('A'))	moveRight -= 1.f;
	if (g_engine->m_input->IsKeyDown('Q'))	moveUpWorld += 1.f;
	if (g_engine->m_input->IsKeyDown('E'))	moveUpWorld -= 1.f;

	Mat44 orientation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * movementSpeed);
	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_CameraRotation()
{
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	m_orientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	m_orientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	m_orientation.m_pitchDegrees = GetClamped(m_orientation.m_pitchDegrees, MIN_PITCH_DEGREES, MAX_PITCH_DEGREES);

	while (m_orientation.m_yawDegrees >= 360.f)
	{
		m_orientation.m_yawDegrees -= 360.f;
	}
	while (m_orientation.m_yawDegrees <= -360.f)
	{
		m_orientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
bool SelectionEditor::IsSpeedActivated() const
{
	return g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int SelectionEditor::GetIndexFromLocalCoords(IntVec3 const localCoords) const
{
	IntVec3 dimensions = m_blockSelection.m_dimensions;
	int index = localCoords.x + (dimensions.x * localCoords.y) + (dimensions.x * dimensions.y * localCoords.z);
	return index;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::AreLocalCoordsValid(IntVec3 const& localCoords) const
{
	IntVec3 dimensions = m_blockSelection.m_dimensions;
	if (localCoords.x < 0 || localCoords.y < 0 || localCoords.z < 0)	return false;
	if (localCoords.x >= dimensions.x || localCoords.y >= dimensions.y || localCoords.z >= dimensions.z)	return false;

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockID SelectionEditor::GetBlockIDAtLocalCoords(IntVec3 const& localCoords) const
{
	if (!AreLocalCoordsValid(localCoords))	return AIR;

	int blockIndex = GetIndexFromLocalCoords(localCoords);

	if (blockIndex < 0 || blockIndex >= (int)m_blockSelection.m_blockProperties.size())
	{
		return AIR;
	}
	return (BlockID)m_blockSelection.m_blockProperties[blockIndex].m_blockID;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::RebuildUserSelectionMesh()
{
	m_vertexes.clear();
	m_indexes.clear();

	m_grassOverlayVertexes.clear();
	m_grassOverlayIndexes.clear();

	if (!m_owner)		return;
	if (!m_owner->m_game)	return;

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	SpriteSheet* spriteSheet = world->m_spriteSheet;
	if (!spriteSheet)	return;

	int spriteSheetDimensionsX = spriteSheet->GetSpritesPerRow();
	int spriteSheetDimensionsY = spriteSheet->GetSpritesPerColumn();

	IntVec3 dimensions = m_blockSelection.m_dimensions;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 currentLocalCoords = IntVec3(x, y, z);
				
				BlockState const* blockState = GetBlockPropertiesAtLocalCoords(currentLocalCoords);
				if (!blockState)	continue;

				BlockID blockID = (BlockID)blockState->m_blockID;
				if (blockID == AIR)		continue;

				BlockDefinition* blockDefinition = BlockDefinition::GetByID((int)blockID);
				if (!blockDefinition)	continue;

				unsigned char blockVariant = blockState->m_variant;
				
				IntVec3 eastCoords = currentLocalCoords + IntVec3(1, 0, 0);
				IntVec3 westCoords = currentLocalCoords + IntVec3(-1, 0, 0);
				IntVec3 northCoords = currentLocalCoords + IntVec3(0, 1, 0);
				IntVec3 southCoords = currentLocalCoords + IntVec3(0, -1, 0);
				IntVec3 topCoords = currentLocalCoords + IntVec3(0, 0, 1);
				IntVec3 bottomCoords = currentLocalCoords + IntVec3(0, 0, -1);

				BlockState const* eastBlock = GetBlockPropertiesAtLocalCoords(eastCoords);
				BlockState const* westBlock = GetBlockPropertiesAtLocalCoords(westCoords);
				BlockState const* northBlock = GetBlockPropertiesAtLocalCoords(northCoords);
				BlockState const* southBlock = GetBlockPropertiesAtLocalCoords(southCoords);
				BlockState const* topBlock = GetBlockPropertiesAtLocalCoords(topCoords);
				BlockState const* bottomBlock = GetBlockPropertiesAtLocalCoords(bottomCoords);

				bool canAddEastSide = CanRenderFaceAgainstNeighbor(eastBlock);
				bool canAddWestSide = CanRenderFaceAgainstNeighbor(westBlock);
				bool canAddNorthSide = CanRenderFaceAgainstNeighbor(northBlock);
				bool canAddSouthSide = CanRenderFaceAgainstNeighbor(southBlock);
				bool canAddTopSide = CanRenderFaceAgainstNeighbor(topBlock);
				bool canAddBottomSide = CanRenderFaceAgainstNeighbor(bottomBlock);

				Vec3 blockMins = Vec3((float)currentLocalCoords.x, (float)currentLocalCoords.y, (float)currentLocalCoords.z);
				Vec3 blockMaxs = Vec3(blockMins + Vec3(1.f, 1.f, 1.f));
				AABB3 blockBounds = AABB3(blockMins, blockMaxs);

				AddBlockForSelectionMesh(blockBounds, *blockDefinition, blockVariant, spriteSheetDimensionsX, spriteSheetDimensionsY, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide);
			}
		}
	}

	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}

	m_indexCount = (unsigned int)m_indexes.size();

	unsigned int vertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_vertexes.size();
	if (vertexBufferSize > 0)
	{
		m_vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBufferSize, sizeof(VertexPCUTBN), "Selection Editor Vertex Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_vertexes.data(), vertexBufferSize, m_vertexBuffer);
	}

	unsigned int indexBufferSize =sizeof(unsigned int) * (unsigned int)m_indexes.size();
	if (indexBufferSize > 0)
	{
		m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize, "Selection Editor Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);
	}

	m_isMeshDirty = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::AddBlockForSelectionMesh(AABB3 const& blockBounds, BlockDefinition const& blockDefinition, unsigned char blockVariant, int spriteSheetDimensionsX, int spriteSheetDimensionsY, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide)
{
	IntVec2 topSpriteCoords = blockDefinition.m_topSpriteCoords;
	IntVec2 bottomSpriteCoords = blockDefinition.m_bottomSpriteCoords;
	IntVec2 northSpriteCoords = blockDefinition.m_northSpriteCoords;
	IntVec2 southSpriteCoords = blockDefinition.m_southSpriteCoords;
	IntVec2 eastSpriteCoords = blockDefinition.m_eastSpriteCoords;
	IntVec2 westSpriteCoords = blockDefinition.m_westSpriteCoords;

	BlockVariantDefinition const* variantDefinition = blockDefinition.GetByVariant(blockVariant);

	if (variantDefinition)
	{
		topSpriteCoords		= variantDefinition->m_topSpriteCoords;
		bottomSpriteCoords	= variantDefinition->m_bottomSpriteCoords;
		northSpriteCoords	= variantDefinition->m_northSpriteCoords;
		southSpriteCoords	= variantDefinition->m_southSpriteCoords;
		eastSpriteCoords	= variantDefinition->m_eastSpriteCoords;
		westSpriteCoords	= variantDefinition->m_westSpriteCoords;
	}

	Vec2 topMins = Vec2((float)topSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(topSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 topMaxs = Vec2(((float)topSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)topSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

	Vec2 bottomMins = Vec2((float)bottomSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(bottomSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 bottomMaxs = Vec2(((float)bottomSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)bottomSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

	Vec2 westMins = Vec2((float)westSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(westSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 westMaxs = Vec2(((float)westSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)westSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

	Vec2 eastMins = Vec2((float)eastSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(eastSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 eastMaxs = Vec2(((float)eastSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)eastSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

	Vec2 northMins = Vec2((float)northSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(northSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 northMaxs = Vec2(((float)northSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)northSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

	Vec2 southMins = Vec2((float)southSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(southSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 southMaxs = Vec2(((float)southSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, ((float)southSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

	AABB2 topUVs	= AABB2(topMins, topMaxs);
	AABB2 bottomUVs	= AABB2(bottomMins, bottomMaxs);
	AABB2 westUVs	= AABB2(westMins, westMaxs);
	AABB2 eastUVs	= AABB2(eastMins, eastMaxs);
	AABB2 northUVs	= AABB2(northMins, northMaxs);
	AABB2 southUVs	= AABB2(southMins, southMaxs);

	AddSelectionBlockFaces(blockBounds, topUVs, bottomUVs, northUVs, southUVs, westUVs, eastUVs, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::AddSelectionBlockFaces(AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide)
{
	Vec3 A			= Vec3(block.m_mins.x, block.m_mins.y, block.m_mins.z);
	Vec3 B			= Vec3(block.m_mins.x, block.m_mins.y, block.m_maxs.z);
	Vec3 C			= Vec3(block.m_mins.x, block.m_maxs.y, block.m_mins.z);
	Vec3 D			= Vec3(block.m_mins.x, block.m_maxs.y, block.m_maxs.z);
	Vec3 E			= Vec3(block.m_maxs.x, block.m_mins.y, block.m_mins.z);
	Vec3 F			= Vec3(block.m_maxs.x, block.m_mins.y, block.m_maxs.z);
	Vec3 G			= Vec3(block.m_maxs.x, block.m_maxs.y, block.m_mins.z);
	Vec3 H			= Vec3(block.m_maxs.x, block.m_maxs.y, block.m_maxs.z);

	Vec2 topBL		= Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_mins.y);
	Vec2 topBR		= Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_mins.y);
	Vec2 topTL		= Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_maxs.y);
	Vec2 topTR		= Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_maxs.y);

	Vec2 bottomBL	= Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomBR	= Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTL	= Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_maxs.y);
	Vec2 bottomTR	= Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_maxs.y);

	Vec2 northBL	= Vec2(northTextureUVBox.m_mins.x, northTextureUVBox.m_mins.y);
	Vec2 northBR	= Vec2(northTextureUVBox.m_maxs.x, northTextureUVBox.m_mins.y);
	Vec2 northTL	= Vec2(northTextureUVBox.m_mins.x, northTextureUVBox.m_maxs.y);
	Vec2 northTR	= Vec2(northTextureUVBox.m_maxs.x, northTextureUVBox.m_maxs.y);

	Vec2 southBL	= Vec2(southTextureUVBox.m_mins.x, southTextureUVBox.m_mins.y);
	Vec2 southBR	= Vec2(southTextureUVBox.m_maxs.x, southTextureUVBox.m_mins.y);
	Vec2 southTL	= Vec2(southTextureUVBox.m_mins.x, southTextureUVBox.m_maxs.y);
	Vec2 southTR	= Vec2(southTextureUVBox.m_maxs.x, southTextureUVBox.m_maxs.y);

	Vec2 westBL		= Vec2(westTextureUVBox.m_mins.x, westTextureUVBox.m_mins.y);
	Vec2 westBR		= Vec2(westTextureUVBox.m_maxs.x, westTextureUVBox.m_mins.y);
	Vec2 westTL		= Vec2(westTextureUVBox.m_mins.x, westTextureUVBox.m_maxs.y);
	Vec2 westTR		= Vec2(westTextureUVBox.m_maxs.x, westTextureUVBox.m_maxs.y);

	Vec2 eastBL		= Vec2(eastTextureUVBox.m_mins.x, eastTextureUVBox.m_mins.y);
	Vec2 eastBR		= Vec2(eastTextureUVBox.m_maxs.x, eastTextureUVBox.m_mins.y);
	Vec2 eastTL		= Vec2(eastTextureUVBox.m_mins.x, eastTextureUVBox.m_maxs.y);
	Vec2 eastTR		= Vec2(eastTextureUVBox.m_maxs.x, eastTextureUVBox.m_maxs.y);

	// Test non-meta tints for now
	// TODO: After first pass, add tint override
	Rgba8 tbColor = Rgba8::WHITE;		// Top + Bottom Color
	Rgba8 weColor = Rgba8(230, 230, 230, 255);	// West + East Color
	Rgba8 nsColor = Rgba8(200, 200, 200, 255);	// North + South Color

	if (canAddWestSide)		AddVertsForQuad3D(m_vertexes, m_indexes, C, A, B, D, weColor, westBL, westBR, westTR, westTL);
	if (canAddEastSide)		AddVertsForQuad3D(m_vertexes, m_indexes, E, G, H, F, weColor, eastBL, eastBR, eastTR, eastTL);
	if (canAddSouthSide)	AddVertsForQuad3D(m_vertexes, m_indexes, A, E, F, B, nsColor, southBL, southBR, southTR, southTL);
	if (canAddNorthSide)	AddVertsForQuad3D(m_vertexes, m_indexes, G, C, D, H, nsColor, northBL, northBR, northTR, northTL);
	if (canAddBottomSide)	AddVertsForQuad3D(m_vertexes, m_indexes, A, C, G, E, tbColor, bottomBL, bottomBR, bottomTR, bottomTL);
	if (canAddTopSide)		AddVertsForQuad3D(m_vertexes, m_indexes, B, F, H, D, tbColor, topBL, topBR, topTR, topTL);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Event_OnBlockBreak()
{
	if (!m_blockRaycastResult.m_didImpact)	return;

	IntVec3 blockCoords = m_blockRaycastResult.m_impactBlockCoords;
	if (!AreLocalCoordsValid(blockCoords))	return;

	int blockIndex = GetIndexFromLocalCoords(blockCoords);
	if (blockIndex < 0 || blockIndex >= (int)m_blockSelection.m_blockProperties.size())	return;

	BlockState& blockState = m_blockSelection.m_blockProperties[blockIndex];
	blockState = BlockState();

	m_isMeshDirty = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Event_OnBlockPlace()
{
	if (!m_blockRaycastResult.m_didImpact)	return;
	if (!m_owner)							return;
	if (!m_owner->m_game)					return;

	Player* player = m_owner->m_game->m_player;
	if (!player)							return;

	IntVec3 blockCoords = m_blockRaycastResult.m_previousBlockCoords;
	if (!AreLocalCoordsValid(blockCoords))	return;

	int blockIndex = GetIndexFromLocalCoords(blockCoords);
	if (blockIndex < 0 || blockIndex >= (int)m_blockSelection.m_blockProperties.size())	return;

	BlockID selectedBlockID = player->m_inventorySystem->GetSelectedBlockID();
	unsigned char selectedVariant = player->m_inventorySystem->GetSelectedBlockVariant();
	if (selectedBlockID == AIR)	return;

	BlockState& blockState = m_blockSelection.m_blockProperties[blockIndex];
	blockState = BlockState();
	blockState.m_blockID = selectedBlockID;
	blockState.m_variant = selectedVariant;

	m_isMeshDirty = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionChangeType SelectionEditor::GetChangeType(int blockIndex) const
{
	if (blockIndex < 0 || blockIndex >= (int)m_originalBlockSelection.m_blockProperties.size() || blockIndex >= (int)m_blockSelection.m_blockProperties.size())
	{
		return SELECTION_CHANGE_NONE;
	}

	BlockState const& originalProperties = m_originalBlockSelection.m_blockProperties[blockIndex];
	BlockState const& editedProperties = m_blockSelection.m_blockProperties[blockIndex];

	if (originalProperties.m_blockID == AIR && editedProperties.m_blockID != AIR)
	{
		return SELECTION_CHANGE_ADDED;
	}

	if (originalProperties.m_blockID != AIR && editedProperties.m_blockID == AIR)
	{
		return SELECTION_CHANGE_REMOVED;
	}

	if (originalProperties.m_blockID != editedProperties.m_blockID)
	{
		return SELECTION_CHANGE_REPLACED;
	}

	if (!AreBlockStatesEqual(originalProperties, editedProperties))
	{
		return SELECTION_CHANGE_METADATA;
	}

	return SELECTION_CHANGE_NONE;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Rgba8 SelectionEditor::GetColorFromChange(SelectionChangeType selectionChangeType) const
{
	switch (selectionChangeType)
	{
		case SELECTION_CHANGE_ADDED:	return Rgba8(127, 255, 255, 255);
		case SELECTION_CHANGE_METADATA: return Rgba8::ORANGE;
		case SELECTION_CHANGE_REPLACED: return Rgba8::MAGENTA;
		case SELECTION_CHANGE_REMOVED:	return Rgba8::RED;
		case SELECTION_CHANGE_NONE:		return Rgba8::WHITE;
	}
	return Rgba8::WHITE;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::OnCommand_commitchanges()
{
	return CommitChanges();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::OnCommand_revertchanges()
{
	RevertChanges();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockState const* SelectionEditor::GetBlockPropertiesAtLocalCoords(IntVec3 const& localCoords) const
{
	if (!AreLocalCoordsValid(localCoords))	return nullptr;

	int blockIndex = GetIndexFromLocalCoords(localCoords);
	if (blockIndex < 0 || blockIndex >= (int)m_blockSelection.m_blockProperties.size())		return nullptr;

	return &m_blockSelection.m_blockProperties[blockIndex];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::Command_commitchanges(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionEditor)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionEditor does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionEditor->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem (owner of SelectionEditor) does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionEditor->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionEditor->m_owner->m_game->m_world)
	{
		g_engine->m_console->AddLine("ERROR: World does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (g_selectionEditor->OnCommand_commitchanges())
	{
		g_engine->m_console->AddLine("Changes committed", DevConsole::COLOR_INFO_MINOR);
	}
	else
	{
		g_engine->m_console->AddLine("Changes are not committed (Add logs to find out why)", DevConsole::COLOR_ERROR);
	}
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::Command_revertchanges(EventArgs& args)
{
	UNUSED(args);
	if (!g_selectionEditor)
	{
		g_engine->m_console->AddLine("ERROR: g_selectionEditor does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionEditor->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem (owner of SelectionEditor) does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionEditor->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!g_selectionEditor->m_owner->m_game->m_world)
	{
		g_engine->m_console->AddLine("ERROR: World does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	g_selectionEditor->OnCommand_revertchanges();
	g_engine->m_console->AddLine("Changes reverted", DevConsole::COLOR_INFO_MINOR);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Camera& SelectionEditor::GetCamera()
{
	return m_camera;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Camera const& SelectionEditor::GetCamera() const
{
	return m_camera;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockRaycastResult SelectionEditor::RaycastVsBlocksInLocalSpace(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const
{
	BlockRaycastResult result;
	if (rayLength <= 0.f)	return result;

	Vec3 forwardNormal = rayForwardNormal.GetNormalized();

	VoxelRaycastStepInfo stepInfo;
	if (!VoxelRaycastUtils::InitializeVoxelRaycastStepInfo(rayStart, forwardNormal, stepInfo))
	{
		return result;
	}

	// Check whether the ray begins inside a valid solid block.
	if (AreLocalCoordsValid(stepInfo.m_blockCoords))
	{
		BlockID startingBlockID = GetBlockIDAtLocalCoords(stepInfo.m_blockCoords);

		if (startingBlockID != AIR)
		{
			result.m_didImpact = true;
			result.m_impactDistance = 0.f;
			result.m_impactPosition = rayStart;
			result.m_impactNormal = -forwardNormal;

			result.m_impactBlockCoords = stepInfo.m_blockCoords;
			result.m_previousBlockCoords = stepInfo.m_blockCoords;

			return result;
		}
	}

	IntVec3 previousBlockCoords = stepInfo.m_blockCoords;

	float hitT = 0.f;

	while (hitT <= rayLength)
	{
		Vec3 impactNormal = Vec3::ZERO;

		previousBlockCoords = stepInfo.m_blockCoords;

		VoxelRaycastUtils::PerformNextVoxelRaycastStep(stepInfo, hitT, impactNormal);

		if (hitT > rayLength)
		{
			break;
		}

		// If we're outside the selection volume, there is no block to hit.
		if (!AreLocalCoordsValid(stepInfo.m_blockCoords))
		{
			continue;
		}

		BlockID blockID = GetBlockIDAtLocalCoords(stepInfo.m_blockCoords);

		if (blockID == AIR)
		{
			continue;
		}

		result.m_didImpact = true;
		result.m_impactDistance = hitT;
		result.m_impactPosition = rayStart + (forwardNormal * hitT);
		result.m_impactNormal = impactNormal;

		result.m_impactBlockCoords = stepInfo.m_blockCoords;
		result.m_previousBlockCoords = previousBlockCoords;

		return result;
	}

	return result;
}

//-------------------------------------------------------------------------
bool SelectionEditor::CanRenderFaceAgainstNeighbor(BlockState const* neighborBlock) const
{
	if (!neighborBlock)	return true;
	if (neighborBlock->m_blockID == AIR)	return true;

	BlockDefinition* neighborBlockDefinition = BlockDefinition::GetByID((int)neighborBlock->m_blockID);
	if (!neighborBlockDefinition)	return true;

	return !neighborBlockDefinition->m_isOpaque;
}