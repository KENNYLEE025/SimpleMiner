#include "Game/SelectionEditor.hpp"

#include "Game/BlockRenderingUtils.hpp"
#include "Game/BlockState.hpp"
#include "Game/Chunk.hpp"
#include "Game/EditorSystem.hpp"
#include "Game/Player.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EventSystem.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor* g_selectionEditor = nullptr;
constexpr float MAX_PLACE_CLICK_SECONDS = 0.2f;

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
	UnsubscribeEvents();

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
		m_grassOverlayIndexBuffer = nullptr;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("commitchanges", Command_commitchanges);
	g_engine->m_events->SubscribeEventCallbackFunction("revertchanges", Command_revertchanges);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("commitchanges", Command_commitchanges);
	g_engine->m_events->UnSubscribeEventCallbackFunction("revertchanges", Command_revertchanges);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::InitializeSelectionEditorCamera()
{
	if (!m_owner)			return;
	if (!m_owner->m_game)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)			return;

	m_selectionEditorFov	= player->m_fov;
	m_selectionEditorZNear	= player->m_zNear;
	m_selectionEditorZFar	= player->m_zFar;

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

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Update(float deltaSeconds)
{
	if (!m_owner)			return;
	if (!m_owner->m_game)	return;
	if (!m_hasSelection)	return;

	Update_LocalViewportInput(deltaSeconds);
	if (m_isMeshDirty)
	{
		RebuildUserSelectionMesh();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Update_LocalViewportInput(float deltaSeconds)
{
	Player* player = m_owner->m_game->m_player;
	if (!player)							return;

	InventorySystem* inventory = player->m_inventorySystem;
	if (!inventory)							return;

	if (g_engine->m_console->IsOpen() || inventory->IsOpen())
	{
		m_isCameraDragging = false;
		return;
	}

	if (m_owner->m_game->m_isImGUIShown)
	{
		Update_EditorViewportInput(player, deltaSeconds);
		return;
	}

	m_isCameraDragging = false;
	if (m_owner->m_game->m_mainViewportSpace != VIEWPORT_LOCAL)	return;

	bool isPlanarFlight = player->GetGameCameraMode() == SPECTATOR_XY;
	player->Update_SpectatorFlight(m_position, m_orientation, isPlanarFlight, deltaSeconds);
	m_camera.SetPositionAndOrientation(m_position, m_orientation);
	Update_LookAtBlock();

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))		Event_OnBlockBreak();
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))	Event_OnBlockPlace();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Update_EditorViewportInput(Player* player, float deltaSeconds)
{
	if (!m_owner)					return;
	if (!m_owner->m_game)			return;
	if (!player)					return;

	ImGUISystem* imGuiSystem = m_owner->m_game->m_imGuiSystem;
	if (!imGuiSystem)				return;

	if (player->m_isEditorCameraDrag || ImGui::GetIO().WantTextInput || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup)
		|| imGuiSystem->m_isWindowPopupDialogEnabled)
	{
		m_isCameraDragging = false;
		return;
	}

	if (m_isCameraDragging)
	{
		if (!g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON))
		{
			m_isCameraDragging = false;
			g_engine->m_input->SetCursorMode(CursorMode::POINTER);
			if (m_canPlaceOnCameraRelease && g_engine->m_input->WasKeyJustReleased(KEYCODE_RIGHT_MOUSE_BUTTON))
			{
				Event_OnBlockPlace();
			}
			return;
		}

		Vec3 previousPosition = m_position;
		Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
		player->Update_SpectatorFlight(m_position, m_orientation, false, deltaSeconds);
		m_camera.SetPositionAndOrientation(m_position, m_orientation);
		m_cameraDragDuration += deltaSeconds;
		if (m_position != previousPosition || mouseDelta != Vec2::ZERO || m_cameraDragDuration > MAX_PLACE_CLICK_SECONDS)
		{
			m_canPlaceOnCameraRelease = false;
		}
		return;
	}

	AABB2 viewport;
	if (!imGuiSystem->TryGetSelectionViewport(viewport))		return;

	SetSelectionEditorViewport(imGuiSystem->GetNormalizedViewport(viewport));
	ImVec2 mousePosition = ImGui::GetMousePos();
	Vec3 rayDirection = player->GetViewportRayDirection(m_camera, viewport, Vec2(mousePosition.x, mousePosition.y));
	if (rayDirection == Vec3::ZERO)	return;
	m_blockRaycastResult = RaycastVsBlocksInLocalSpace(m_camera.GetPosition(), rayDirection, player->m_lookAtBlockRange);

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		m_isCameraDragging = true;
		m_canPlaceOnCameraRelease = true;
		m_cameraDragDuration = 0.f;
		g_engine->m_input->SetCursorMode(CursorMode::FPS);
		return;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))		Event_OnBlockBreak();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Render() const
{
	if (!m_owner) return;
	if (!m_owner->m_game)												return;
	if (!m_hasSelection)												return;
	if (!m_vertexBuffer || !m_indexBuffer || m_indexCount == 0)			return;

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	g_engine->m_renderer->BindTexture(world->m_spritesheetTexture);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, m_indexCount);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_ONLY_LESS_EQUAL);

	if (m_grassOverlayVertexBuffer && m_grassOverlayIndexBuffer && m_grassOverlayIndexCount > 0)
	{
		g_engine->m_renderer->DrawIndexedVertexBuffer(m_grassOverlayVertexBuffer, m_grassOverlayIndexBuffer, m_grassOverlayIndexCount);
	}
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
}

//---------------------------o----------------------------------------------------------------------------------------------------------------------
void SelectionEditor::RenderPreviewChanges() const
{
	if (!m_owner)					return;
	if (!m_owner->m_game)			return;
	if (!m_hasSelection)			return;

	World* world = m_owner->m_game->m_world;
	if (!world)						return;
	if (m_originalBlockSelection.m_blockProperties.size() != m_blockSelection.m_blockProperties.size())	return;

	std::vector<BlockHistoryChange> previewChanges;
	IntVec3 dimensions = m_blockSelection.m_dimensions;
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				int blockIndex = GetIndexFromLocalCoords(localCoords);
				if (GetChangeType(blockIndex) == SELECTION_CHANGE_NONE)		continue;

				BlockHistoryChange change;
				change.m_globalCoords = m_blockSelection.m_sourceWorldMins + localCoords;
				change.m_beforeChange = m_originalBlockSelection.m_blockProperties[blockIndex];
				change.m_afterChange = m_blockSelection.m_blockProperties[blockIndex];
				previewChanges.push_back(change);
			}
		}
	}

	BlockRenderingUtils::RenderBlockPreview(world, previewChanges, MAX_PREVIEW_BLOCKS);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::HasUncommittedChanges() const
{
	int editedUserSelectionCount	= (int)m_blockSelection.m_blockProperties.size();
	int originalUserSelectionCount	= (int)m_originalBlockSelection.m_blockProperties.size();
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
void SelectionEditor::CommitChanges()
{
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem (owner of SelectionEditor) does not exist", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	World* world = m_owner->m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: History manager is unavailable", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_hasSelection)
	{
		g_engine->m_console->AddLine("ERROR: No selection to commit", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 dimensions = m_blockSelection.m_dimensions;

	if (m_blockSelection.m_blockProperties.size() != m_originalBlockSelection.m_blockProperties.size())
	{
		g_engine->m_console->AddLine("ERROR: Selection block counts do not match", DevConsole::COLOR_ERROR);
		return;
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
					return;
				}

				BlockState const& originalState = m_originalBlockSelection.m_blockProperties[blockIndex];

				if (!AreBlockStatesEqual(change.m_beforeChange, originalState))
				{
					g_engine->m_console->AddLine(Stringf("ERROR: Selection conflict at (%i, %i, %i)", change.m_globalCoords.x, change.m_globalCoords.y, change.m_globalCoords.z), DevConsole::COLOR_ERROR);
					return;
				}

				if (AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange)) continue;
				transaction.m_blockHistoryChanges.push_back(change);
			}
		}
	}

	if (!transaction.HasChanges())
	{
		g_engine->m_console->AddLine("No selection changes to commit", DevConsole::COLOR_INFO_MINOR);
		return;
	}

	historyManager->ExecuteTransaction(std::move(transaction));
	if (transaction.HasChanges())
	{
		g_engine->m_console->AddLine("ERROR: Failed to execute selection commit transaction", DevConsole::COLOR_ERROR);
		return;
	}

	m_originalBlockSelection = m_blockSelection;
	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (selectionManager) selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine("Changes committed", DevConsole::COLOR_INFO_MINOR);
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
	bool shouldFrameCamera = !m_hasSelection || !(m_blockSelection.m_sourceWorldMins == blockSelection.m_sourceWorldMins) || !(m_blockSelection.m_dimensions == blockSelection.m_dimensions);
	m_sourceBiomes.assign(blockSelection.m_dimensions.x * blockSelection.m_dimensions.y, BiomeType::PLAINS);

	CaptureSelectionBiomes(blockSelection);
	m_originalBlockSelection = blockSelection;
	m_blockSelection = blockSelection;

	m_hasSelection = true;
	m_isMeshDirty = true;


	if (shouldFrameCamera)
	{
		m_isCameraDragging = false;
		FrameCameraToSelection();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::CaptureSelectionBiomes(BlockSelection const& blockSelection)
{
	if (!m_owner)			return;
	if (!m_owner->m_game)	return;

	World* world = m_owner->m_game->m_world;
	if (!world)				return;

	for (int y = 0; y < blockSelection.m_dimensions.y; y++)
	{
		for (int x = 0; x < blockSelection.m_dimensions.x; x++)
		{
			IntVec3 source = blockSelection.m_sourceWorldMins + IntVec3(x, y, 0);
			Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(source));
			TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(source) : nullptr;
			if (column) m_sourceBiomes[y * blockSelection.m_dimensions.x + x] = column->m_biomeType;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::ClearSelection()
{
	m_isCameraDragging = false;
	m_blockRaycastResult = BlockRaycastResult();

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

	delete m_grassOverlayVertexBuffer;
	m_grassOverlayVertexBuffer = nullptr;

	delete m_grassOverlayIndexBuffer;
	m_grassOverlayIndexBuffer = nullptr;

	m_grassOverlayIndexCount = 0;

	m_sourceBiomes.clear();

	m_blockSelection = BlockSelection();
	m_originalBlockSelection = BlockSelection();

	m_vertexes.clear();
	m_indexes.clear();

	m_grassOverlayVertexes.clear();
	m_grassOverlayIndexes.clear();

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
	m_camera.SetPerspectiveView(aspect, m_selectionEditorFov, m_selectionEditorZNear, m_selectionEditorZFar);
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::IsCameraDragging() const
{
	return m_hasSelection && m_isCameraDragging;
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
	return m_blockSelection.m_blockProperties[blockIndex].m_blockID;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::RebuildUserSelectionMesh()
{
	m_vertexes.clear();
	m_indexes.clear();

	m_grassOverlayVertexes.clear();
	m_grassOverlayIndexes.clear();

	if (!m_owner)			return;
	if (!m_owner->m_game)	return;

	World* world = m_owner->m_game->m_world;
	if (!world)				return;

	SpriteSheet* spriteSheet = world->m_spriteSheet;
	if (!spriteSheet)		return;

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

				AddBlockForSelectionMesh(blockBounds, *blockDefinition, blockVariant, spriteSheetDimensionsX, spriteSheetDimensionsY, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide, *blockState, m_blockSelection.m_sourceWorldMins + currentLocalCoords);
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

	unsigned int indexBufferSize = sizeof(unsigned int) * (unsigned int)m_indexes.size();
	if (indexBufferSize > 0)
	{
		m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize, "Selection Editor Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);
	}

	delete m_grassOverlayVertexBuffer;
	m_grassOverlayVertexBuffer = nullptr;

	delete m_grassOverlayIndexBuffer;
	m_grassOverlayIndexBuffer = nullptr;

	m_grassOverlayIndexCount = (unsigned int)m_grassOverlayIndexes.size();

	if (m_grassOverlayIndexCount > 0)
	{
		unsigned int overlaySize = (unsigned int)m_grassOverlayVertexes.size() * sizeof(VertexPCUTBN);
		m_grassOverlayVertexBuffer = g_engine->m_renderer->CreateVertexBuffer(overlaySize, sizeof(VertexPCUTBN), "Selection Grass Overlay");
		g_engine->m_renderer->CopyCPUToGPU(m_grassOverlayVertexes.data(), overlaySize, m_grassOverlayVertexBuffer);

		unsigned int overlayIndexSize = m_grassOverlayIndexCount * sizeof(unsigned int);
		m_grassOverlayIndexBuffer = g_engine->m_renderer->CreateIndexBuffer(overlayIndexSize, "Selection Grass Overlay Indices");
		g_engine->m_renderer->CopyCPUToGPU(m_grassOverlayIndexes.data(), overlayIndexSize, m_grassOverlayIndexBuffer);
	}
	m_isMeshDirty = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::AddBlockForSelectionMesh(AABB3 const& blockBounds, BlockDefinition const& blockDefinition, unsigned char blockVariant, int spriteSheetDimensionsX, int spriteSheetDimensionsY, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide, BlockState const& blockState, IntVec3 const& sourceCoords)
{
	if (!m_owner) return;
	if (!m_owner->m_game) return;

	World* world = m_owner->m_game->m_world;
	if (!world) return;

	IntVec2 topSpriteCoords = blockDefinition.m_topSpriteCoords;
	IntVec2 bottomSpriteCoords = blockDefinition.m_bottomSpriteCoords;
	IntVec2 northSpriteCoords = blockDefinition.m_northSpriteCoords;
	IntVec2 southSpriteCoords = blockDefinition.m_southSpriteCoords;
	IntVec2 eastSpriteCoords = blockDefinition.m_eastSpriteCoords;
	IntVec2 westSpriteCoords = blockDefinition.m_westSpriteCoords;

	BlockVariantDefinition const* variantDefinition = blockDefinition.GetByVariant(blockVariant);

	if (variantDefinition)
	{
		topSpriteCoords = variantDefinition->m_topSpriteCoords;
		bottomSpriteCoords = variantDefinition->m_bottomSpriteCoords;
		northSpriteCoords = variantDefinition->m_northSpriteCoords;
		southSpriteCoords = variantDefinition->m_southSpriteCoords;
		eastSpriteCoords = variantDefinition->m_eastSpriteCoords;
		westSpriteCoords = variantDefinition->m_westSpriteCoords;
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

	AABB2 topUVs = AABB2(topMins, topMaxs);
	AABB2 bottomUVs = AABB2(bottomMins, bottomMaxs);
	AABB2 westUVs = AABB2(westMins, westMaxs);
	AABB2 eastUVs = AABB2(eastMins, eastMaxs);
	AABB2 northUVs = AABB2(northMins, northMaxs);
	AABB2 southUVs = AABB2(southMins, southMaxs);

	IntVec3 local = sourceCoords - m_blockSelection.m_sourceWorldMins;
	int columnIndex = local.y * m_blockSelection.m_dimensions.x + local.x;
	BiomeType biomeType = columnIndex >= 0 && columnIndex < (int)m_sourceBiomes.size() ? m_sourceBiomes[columnIndex] : BiomeType::PLAINS;
	Block block;
	block.m_blockID = blockState.m_blockID;
	block.m_variant = blockState.m_variant;
	Rgba8 baseTint, topTint, grassTint;
	BlockRenderingUtils::ResolveBlockTints(*world, block, biomeType, blockState.m_hasMetadata ? &blockState.m_metadata : nullptr, baseTint, topTint, grassTint);
	BlockRenderingUtils::AddBlockFaces(m_vertexes, m_indexes, blockBounds, topUVs, bottomUVs, northUVs, southUVs, westUVs, eastUVs, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide, baseTint, topTint, blockState.m_hasMetadata ? &blockState.m_metadata : nullptr);
	
	if (block.m_blockID == GRASS_BLOCK)
	{
		BlockRenderingUtils::AddGrassSideOverlayVerts(m_grassOverlayVertexes, m_grassOverlayIndexes, blockBounds, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, grassTint, IntVec2(spriteSheetDimensionsX, spriteSheetDimensionsY), blockState.m_hasMetadata ? &blockState.m_metadata : nullptr);
	}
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
	if (!m_owner)							return;
	if (!m_owner->m_game)					return;

	Player* player = m_owner->m_game->m_player;
	if (!player)							return;

	InventorySystem* inventorySystem = player->m_inventorySystem;
	if (!inventorySystem) return;
	if (!m_blockRaycastResult.m_didImpact) return;

	IntVec3 blockCoords = m_blockRaycastResult.m_previousBlockCoords;
	if (!AreLocalCoordsValid(blockCoords))	return;

	int blockIndex = GetIndexFromLocalCoords(blockCoords);
	if (blockIndex < 0 || blockIndex >= (int)m_blockSelection.m_blockProperties.size())	return;

	BlockID selectedBlockID = inventorySystem->GetSelectedBlockID();
	unsigned char selectedVariant = inventorySystem->GetSelectedBlockVariant();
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
void SelectionEditor::OnCommand_commitchanges()
{
	CommitChanges();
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

	g_selectionEditor->OnCommand_commitchanges();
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::CanRenderFaceAgainstNeighbor(BlockState const* neighborBlock) const
{
	if (!neighborBlock)	return true;
	if (neighborBlock->m_blockID == AIR)	return true;

	BlockDefinition* neighborBlockDefinition = BlockDefinition::GetByID((int)neighborBlock->m_blockID);
	if (!neighborBlockDefinition)	return true;

	return !neighborBlockDefinition->m_isOpaque;
}