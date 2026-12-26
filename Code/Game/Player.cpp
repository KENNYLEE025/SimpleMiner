#include "Game/Player.hpp"

#include "Game/BlockIterator.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Window/Window.hpp"

#include <cmath>

extern Player* g_player = nullptr;

constexpr float PLAYER_FLIGHT_SPEED = 10.92f;
constexpr float PLAYER_SPRINT_FLIGHT_SPEED = 21.6f;

//-------------------------------------------------------------------------
Player::Player(Game* owner)
	: m_game(owner)
{
	InitializeDefaultPlayerProperties();
	InitializeInventorySystem();
	SubscribeFunctions();
	Entity::SetPhysicsMode(FLYING);
	g_player = this;
}

//-------------------------------------------------------------------------
Player::~Player()
{
	delete m_inventorySystem;
	m_inventorySystem = nullptr;
}

//-------------------------------------------------------------------------
void Player::SubscribeFunctions()
{
	g_engine->m_events->SubscribeEventCallbackFunction("settint", Command_settint);
	g_engine->m_events->SubscribeEventCallbackFunction("setfov", Command_setfov);
	g_engine->m_events->SubscribeEventCallbackFunction("wand", Command_wand);
	g_engine->m_events->SubscribeEventCallbackFunction("clearhotbar", Command_clearhotbar);
	g_engine->m_events->SubscribeEventCallbackFunction("tp", Command_teleport);
	g_engine->m_events->SubscribeEventCallbackFunction("teleport", Command_teleport);
	g_engine->m_events->SubscribeEventCallbackFunction("nv", Command_nightvision);
	g_engine->m_events->SubscribeEventCallbackFunction("nightvision", Command_nightvision);
	g_engine->m_events->SubscribeEventCallbackFunction("gamerule", Command_gamerule);
	g_engine->m_events->SubscribeEventCallbackFunction("physicsmode", Command_physicsmode);
}

//-------------------------------------------------------------------------
void Player::UnsubscribeFunctions()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("settint", Command_settint);
	g_engine->m_events->UnSubscribeEventCallbackFunction("setfov", Command_setfov);
	g_engine->m_events->UnSubscribeEventCallbackFunction("wand", Command_wand);
	g_engine->m_events->UnSubscribeEventCallbackFunction("clearhotbar", Command_clearhotbar);
	g_engine->m_events->UnSubscribeEventCallbackFunction("tp", Command_teleport);
	g_engine->m_events->UnSubscribeEventCallbackFunction("teleport", Command_teleport);
	g_engine->m_events->UnSubscribeEventCallbackFunction("nv", Command_nightvision);
	g_engine->m_events->UnSubscribeEventCallbackFunction("nightvision", Command_nightvision);
	g_engine->m_events->UnSubscribeEventCallbackFunction("gamerule", Command_gamerule);
	g_engine->m_events->UnSubscribeEventCallbackFunction("physicsmode", Command_physicsmode);
}

//-------------------------------------------------------------------------
void Player::InitializeDefaultPlayerProperties()
{
	m_eyeHeight = 1.65f;
	float spawnHeight = m_game->m_worldGenerationType == WORLD_SUPERFLAT ? (float)SUPERFLAT_SURFACE_Z + 1.f : 128.f - m_eyeHeight;
	m_position = Vec3(0.f, 0.f, spawnHeight);
	m_hitbox = AABB3(Vec3(-0.3f, -0.3f, 0.f), Vec3(0.3f, 0.3f, 1.8f));
	ResetPositionInterpolation();

	m_orientation = EulerAngles(-45.f, 30.f, 0.f);

	m_camera.SetCameraMode(eMode_Perspective);
	float clientX = (float)g_engine->m_window->GetClientDimensions().x;
	float clientY = (float)g_engine->m_window->GetClientDimensions().y;
	float clientAspect = clientX / clientY;
	m_camera.SetPerspectiveView(clientAspect, m_fov, m_zNear, m_zFar);

	Vec3 iBasis = Vec3(1.f, 0.f, 0.f);
	Vec3 jBasis = Vec3(0.f, 1.f, 0.f);
	Vec3 kBasis = Vec3(0.f, 0.f, 1.f);
	Vec3 tBasis = Vec3(0.f, 0.f, 0.f);

	Mat44 cameraToRender;
	cameraToRender.SetIJKT3D(kBasis, -iBasis, jBasis, tBasis);
	m_camera.SetCameraToRenderTransform(cameraToRender);
	Update_GameplayCamera();
}

//-------------------------------------------------------------------------
void Player::InitializeInventorySystem()
{
	m_inventorySystem = new	InventorySystem(this);
}

//-------------------------------------------------------------------------
void Player::Update(float deltaSeconds)
{
	m_hasBlockSelectionRay = false;
	Update_BrushState(deltaSeconds);
	if (g_engine->m_console->IsOpen())
	{
		CancelBrushPainting();
		Update_GameplayMovement(deltaSeconds, false);
		return;
	}

	Update_Inventory(deltaSeconds);
	if (m_inventorySystem->IsOpen())
	{
		EndEditorCameraDrag();
		CancelBrushPainting();
		Update_GameplayMovement(deltaSeconds, false);
		return;
	}

	if (!m_game->m_isImGUIShown)
	{
		Update_GameplayMovement(deltaSeconds, true);
		Update_Gameplay();
	}
	else
	{
		Update_PlayerMovement_ImGUI(deltaSeconds);
	}
}

//-------------------------------------------------------------------------
void Player::UpdateWithoutInput(float deltaSeconds)
{
	EndEditorCameraDrag();
	m_hasBlockSelectionRay = false;
	CancelBrushPainting();
	Update_GameplayMovement(deltaSeconds, false);
}

//-------------------------------------------------------------------------
void Player::Update_BrushState(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (!m_game)					return;
	if (!m_game->m_editorSystem)	return;

	BrushSystem* brush = m_game->m_editorSystem->m_brushSystem;
	if (!brush)						return;

	bool isBrushEnabled = brush->IsEnabled();
	if (isBrushEnabled && m_playerMode != BRUSH_MODE)
	{
		m_modeBeforeBrush = m_playerMode;
		m_playerMode = BRUSH_MODE;
	}
	else if (!isBrushEnabled && m_playerMode == BRUSH_MODE)
	{
		CancelBrushPainting();
		m_playerMode = m_modeBeforeBrush;
	}
	if (m_brushWasImGuiShown != m_game->m_isImGUIShown)
	{
		CancelBrushPainting();
		m_brushWasImGuiShown = m_game->m_isImGUIShown;
	}

	m_lookAtBlockRange = isBrushEnabled ? PAINTER_BLOCK_RANGE : NORMAL_BLOCK_RANGE;
}

//-------------------------------------------------------------------------
void Player::Update_PlayerMovement_ImGUI(float deltaSeconds)
{
	ImGUISystem* imGuiSystem = m_game->m_imGuiSystem;
	if (m_isEditorCameraDrag)
	{
		if (g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON) && g_engine->m_input->m_cursorState.m_hadFocusLastFrame)
		{
			Update_GameplayMovement(deltaSeconds, true);
			return;
		}

		EndEditorCameraDrag();
	}
	else if (imGuiSystem && g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		AABB2 viewport;
		imGuiSystem->GetWorldCameraInputViewport(viewport);

		ImVec2 mouse = ImGui::GetMousePos();
		if (mouse.x >= viewport.m_mins.x && mouse.x < viewport.m_maxs.x && mouse.y >= viewport.m_mins.y && mouse.y < viewport.m_maxs.y)
		{
			Vec2 mousePosition = g_engine->m_input->GetCursorClientPosition();
			m_editorCameraDragStart = IntVec2((int)mousePosition.x, (int)mousePosition.y);
			IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
			IntVec2 center(dimensions.x / 2, dimensions.y / 2);
			InputSystem::Cursor_SetCursorClientPosition((HWND)g_engine->m_window->GetHwnd(), center);
			g_engine->m_input->SetCursorMode(CursorMode::FPS);
			m_isEditorCameraDrag = true;
			CancelBrushPainting();
		}
	}

	Update_GameplayMovement(deltaSeconds, false);
}

//-------------------------------------------------------------------------
void Player::EndEditorCameraDrag()
{
	if (!m_isEditorCameraDrag) return;

	m_isEditorCameraDrag = false;
	g_engine->m_input->SetCursorMode(CursorMode::POINTER);
	if (g_engine->m_input->m_cursorState.m_hadFocusLastFrame)
	{
		InputSystem::Cursor_SetCursorClientPosition((HWND)g_engine->m_window->GetHwnd(), m_editorCameraDragStart);
	}
}

//-------------------------------------------------------------------------
void Player::Update_GameplayMovement(float deltaSeconds, bool canAllowInput)
{
	ClearPlayerMovementInput();
	if (m_game->m_isImGUIShown)
	{
		m_camera.EnterEditorSpectator(m_orientation);
		if (canAllowInput) Update_SpectatorCameraInput(deltaSeconds);

		Update_GameplayCamera();
		m_position = m_camera.GetPosition() - Vec3(0.f, 0.f, m_eyeHeight);
		m_orientation = m_camera.GetDetachedOrientation();
		m_velocity = Vec3::ZERO;
		m_isMidair = true;
		ResetPositionInterpolation();
		return;
	}

	if (m_camera.GetModeBeforeEditor() != NUM_GAME_CAMERA_MODES)
	{
		m_camera.RestoreGameplayMode();
		m_orientation = m_camera.GetDetachedOrientation();
		Vec3 eyePosition = m_camera.GetPosition();
		if (m_camera.GetMode() == OVER_SHOULDER)
		{
			Vec3 forward = m_orientation.GetAsMatrix_IFwd_JLeft_KUp().GetIBasis3D();
			eyePosition += forward * OVER_SHOULDER_DISTANCE;
		}
		m_position = eyePosition - Vec3(0.f, 0.f, m_eyeHeight);
		m_velocity = Vec3::ZERO;
		m_isMidair = true;
		ResetPositionInterpolation();
		canAllowInput = false;
	}

	if (canAllowInput)
	{
		Debug_UpdatePhysicsModeByInput();
		if (g_engine->m_input->WasKeyJustPressed('C'))
		{
			m_camera.CycleMode(m_orientation);
		}
		if (m_camera.IsSpectatorMode())
		{
			Update_SpectatorCameraInput(deltaSeconds);
		}
		else
		{
			Update_PlayerMovementInput();
		}
	}

	Entity::Update(deltaSeconds);

	float targetEyeHeight = GetPhysicsMode() == WALKING && m_isSneaking ? 1.57f : 1.65f;
	float eyeStep = GetClamped(deltaSeconds, 0.f, 0.1f) * 0.8f;
	m_eyeHeight += GetClamped(targetEyeHeight - m_eyeHeight, -eyeStep, eyeStep);
	Update_GameplayCamera();
}

//-------------------------------------------------------------------------
void Player::Update_GameplayCamera()
{
	Vec3 eyePosition = GetInterpolatedPosition() + (GetEyePosition() - m_position);
	m_camera.UpdateView(eyePosition, m_orientation);
}

//-------------------------------------------------------------------------
void Player::Update_Gameplay()
{
	Update_LookAtBlock();
	if (m_camera.IsSpectatorMode())
	{
		m_blockRaycastResult = BlockRaycastResult();
		CancelBrushPainting();
		return;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_MIDDLE_MOUSE_BUTTON))
	{
		PickLookAtBlock(m_blockRaycastResult);
	}

	if (m_playerMode == BRUSH_MODE)
	{
		bool isLeftMouseButtonDown = g_engine->m_input->IsKeyDown(KEYCODE_LEFT_MOUSE_BUTTON);
		bool wasLeftMouseJustPressed = g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON);
		Update_BrushInteraction(m_blockRaycastResult, isLeftMouseButtonDown, wasLeftMouseJustPressed, true);
	}
	else if (m_playerMode == WAND_MODE)
	{
		Update_WorldEditInteraction();
	}
	else
	{
		Update_WorldInteraction();
	}
}

//-------------------------------------------------------------------------
void Player::Render() const
{
	Render_LookAtBlock_Outline();
	Render_BrushPreview();
	Render_BlockSelectionRaycast();

	if (!m_game->m_isImGUIShown && m_camera.GetMode() != FIRST_PERSON)
	{
		Render_DebugHitbox();
	}
}

//-------------------------------------------------------------------------
void Player::Render_LookAtBlock_Outline() const
{
	if (!m_blockRaycastResult.m_didImpact)		return;

	IntVec3 blockCoords = m_blockRaycastResult.m_impactBlockCoords;
	Vec3 blockMins = Vec3((float)blockCoords.x, (float)blockCoords.y, (float)blockCoords.z);
	Vec3 blockMaxs = blockMins + Vec3(1.f, 1.f, 1.f);
	AABB3 blockBounds = AABB3(blockMins, blockMaxs);

	std::vector<Vertex> verts;
	float lineThickness = 0.01f;

	AddOutlineAABB3VertsForLookAtBlock(verts, blockBounds, lineThickness);

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_BACK);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
}

//-------------------------------------------------------------------------
void Player::Update_LookAtBlock()
{
	if (!m_game)			return;
	if (!m_game->m_world)	return;

	Vec3 rayStart = GetInterpolatedPosition() + (GetEyePosition() - m_position);
	Vec3 rayForward = GetForward();

	m_blockRaycastResult = m_game->m_world->RaycastVsBlocks(rayStart, rayForward, m_lookAtBlockRange);
	m_hasBlockSelectionRay = m_lookAtBlockRange > 0.f;
	m_blockSelectionRayDidImpact = m_blockRaycastResult.m_didImpact;
	m_blockRayStart = rayStart;
	m_blockRayEnd = m_blockSelectionRayDidImpact ? m_blockRaycastResult.m_impactPosition : rayStart + rayForward * m_lookAtBlockRange;
}

//-------------------------------------------------------------------------
void Player::PickLookAtBlock(BlockRaycastResult const& hit)
{
	InventorySystem* inventory = m_inventorySystem;
	World* world = m_game->m_world;
	if (!inventory || !world || !hit.m_didImpact) return;

	BlockState state;
	if (!world->GetBlockState(hit.m_impactBlockCoords, state) || state.m_blockID == AIR) return;

	inventory->PickBlock(state.m_blockID, state.m_variant);
}

//-------------------------------------------------------------------------
void Player::Update_WorldInteraction()
{
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		Update_OnBlockBreak_Raycast();
	}
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		Update_OnBlockPlace_Raycast();
	}
}

//-------------------------------------------------------------------------
void Player::Update_WorldEditInteraction()
{
	if (m_playerMode != WAND_MODE)		return;
	IntVec3 lookAtCoords = GetPlayerLookAtCoords();

	EventArgs args;
	args.SetValue("x", Stringf("%i", lookAtCoords.x));
	args.SetValue("y", Stringf("%i", lookAtCoords.y));
	args.SetValue("z", Stringf("%i", lookAtCoords.z));

	SelectionManager* selectionManager = nullptr;
	if (m_game && m_game->m_editorSystem)
	{
		selectionManager = m_game->m_editorSystem->m_selectionManager;
	}

	if (m_game && m_game->m_editorSystem)
	{
		selectionManager = m_game->m_editorSystem->m_selectionManager;
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		// Selection handles get priority over the WorldEdit wand.
		if (selectionManager)
		{
			if (selectionManager->IsSelectionPointHovered())	return;
			if (selectionManager->IsSelectionPointSelected())	return;
		}

		if (lookAtCoords != NO_RAYCAST_RESULT)
		{
			g_engine->m_events->FireEvent("pos1", args);
		}
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		if (lookAtCoords != NO_RAYCAST_RESULT)
		{
			g_engine->m_events->FireEvent("pos2", args);
		}
	}
}

//-------------------------------------------------------------------------
void Player::Update_Inventory(float deltaSeconds)
{
	if (!m_inventorySystem)		return;

	Update_InventoryToggle();
	m_inventorySystem->Update(deltaSeconds);
}

//-------------------------------------------------------------------------
void Player::Update_InventoryToggle()
{
	if (!m_inventorySystem)		return;

	// Prioritize ImGui input focus before doing any of what is below this check
	ImGuiIO& io = ImGui::GetIO();
	if (io.WantTextInput)	return;

	if (g_engine->m_input->WasKeyJustPressed('E'))
	{
		m_inventorySystem->ToggleInventory();
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC) && m_inventorySystem->IsOpen())
	{
		m_inventorySystem->CloseInventory();
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
	}
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockBreak_Raycast()
{

	if (!m_game)							return;
	if (!m_game->m_world)					return;
	if (!m_blockRaycastResult.m_didImpact)	return;
	m_game->m_editorSystem->m_historyManager->EditBlock(m_blockRaycastResult.m_impactBlockCoords, BlockState(), "break");
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockPlace_Raycast()
{
	if (!m_game)							return;

	World* world = m_game->m_world;
	if (!world)								return;

	if (!m_inventorySystem)					return;
	if (!m_blockRaycastResult.m_didImpact)	return;

	BlockID selectedBlockID = m_inventorySystem->GetSelectedBlockID();
	if (selectedBlockID == AIR)				return;

	IntVec3 const& globalCoords = m_blockRaycastResult.m_previousBlockCoords;

	BlockIterator blockIterator = world->GetBlockIteratorAtGlobalCoords(globalCoords);
	Block* block = blockIterator.GetBlock();
	if (!block)								return;
	if (block->m_blockID != AIR)			return;

	AABB3 playerBounds = GetEntityPositionBounds();

	Vec3 minBlockBounds = Vec3((float)m_blockRaycastResult.m_impactBlockCoords.x, (float)m_blockRaycastResult.m_impactBlockCoords.y, (float)m_blockRaycastResult.m_impactBlockCoords.z);
	Vec3 maxBlockBounds = minBlockBounds + Vec3(1.f, 1.f, 1.f);

	AABB3 placedBlockBounds = AABB3(minBlockBounds, maxBlockBounds);
	AABB3 topBlockBounds = AABB3(minBlockBounds + Vec3(0.f, 0.f, 1.f), maxBlockBounds + Vec3(0.f, 0.f, 1.f));
	
	if (Entity::GetPhysicsMode() == WALKING || Entity::GetPhysicsMode() == FLYING)
	{
		if (DoAABBsOverlap3D(placedBlockBounds, playerBounds))	return;
		if (DoAABBsOverlap3D(topBlockBounds, playerBounds))		return;
	}

	BlockState placedState = {};
	placedState.m_blockID = selectedBlockID;
	placedState.m_variant = m_inventorySystem->GetSelectedBlockVariant();
	placedState.m_hasMetadata = m_playerPlacementTint != Rgba8::WHITE;
	placedState.m_metadata.m_tint = m_playerPlacementTint;
	placedState.m_metadata.m_hasTintOverride = placedState.m_hasMetadata;

	m_game->m_editorSystem->m_historyManager->EditBlock(globalCoords, placedState, "place");
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockBreak_BelowPlayer()
{
	BlockIterator blockIterator = GetHighestSolidBlockBelowPlayer();

	Block* block = blockIterator.GetBlock();
	if (!block)				return;

	IntVec3 coords = Chunk::GetGlobalCoords(blockIterator.m_chunk->m_chunkCoords, blockIterator.m_index);
	m_game->m_editorSystem->m_historyManager->EditBlock(coords, BlockState(), "break");
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockPlace_BelowPlayer()
{
	if (!m_selectedBlock)				return;

	BlockIterator blockIterator = GetHighestSolidBlockBelowPlayer();

	Block* block = blockIterator.GetBlock();
	if (!block)							return;

	BlockIterator aboveIterator = blockIterator.GetTopNeighbor();

	Block* aboveBlock = aboveIterator.GetBlock();
	if (!aboveBlock)					return;
	if (aboveBlock->m_blockID != AIR)	return;

	IntVec3 coords = Chunk::GetGlobalCoords(aboveIterator.m_chunk->m_chunkCoords, aboveIterator.m_index);
	BlockState state;
	state.m_blockID = m_selectedBlock->m_blockID;
	state.m_variant = m_selectedBlock->m_variant;
	m_game->m_editorSystem->m_historyManager->EditBlock(coords, state, "place");
}

//-------------------------------------------------------------------------
void Player::Debug_UpdatePhysicsModeByInput()
{
	if (!g_engine->m_input->WasKeyJustPressed('V'))		return;

	PhysicsMode physicsMode = Entity::GetPhysicsMode();
	if (physicsMode == NOCLIP)
	{
		Entity::SetPhysicsMode(WALKING);
	}
	else
	{
		Entity::SetPhysicsMode((PhysicsMode)(physicsMode + 1));
	}
}

//-------------------------------------------------------------------------
void Player::AddOutlineAABB3VertsForLookAtBlock(std::vector<Vertex>& verts, AABB3 const& block, float const& lineThickness) const
{
	Vec3 minsA = Vec3(block.m_mins.x - lineThickness, block.m_mins.y - lineThickness, block.m_mins.z - lineThickness);
	Vec3 minsB = Vec3(block.m_mins.x - lineThickness, block.m_mins.y - lineThickness, block.m_maxs.z - lineThickness);
	Vec3 minsC = Vec3(block.m_mins.x - lineThickness, block.m_maxs.y - lineThickness, block.m_mins.z - lineThickness);
	Vec3 minsD = Vec3(block.m_mins.x - lineThickness, block.m_maxs.y - lineThickness, block.m_maxs.z - lineThickness);
	Vec3 minsE = Vec3(block.m_maxs.x - lineThickness, block.m_mins.y - lineThickness, block.m_mins.z - lineThickness);
	Vec3 minsF = Vec3(block.m_maxs.x - lineThickness, block.m_mins.y - lineThickness, block.m_maxs.z - lineThickness);
	Vec3 minsG = Vec3(block.m_maxs.x - lineThickness, block.m_maxs.y - lineThickness, block.m_mins.z - lineThickness);
	Vec3 minsH = Vec3(block.m_maxs.x - lineThickness, block.m_maxs.y - lineThickness, block.m_maxs.z - lineThickness);

	Vec3 maxsA = Vec3(block.m_mins.x + lineThickness, block.m_mins.y + lineThickness, block.m_mins.z + lineThickness);
	Vec3 maxsB = Vec3(block.m_mins.x + lineThickness, block.m_mins.y + lineThickness, block.m_maxs.z + lineThickness);
	Vec3 maxsC = Vec3(block.m_mins.x + lineThickness, block.m_maxs.y + lineThickness, block.m_mins.z + lineThickness);
	Vec3 maxsD = Vec3(block.m_mins.x + lineThickness, block.m_maxs.y + lineThickness, block.m_maxs.z + lineThickness);
	Vec3 maxsE = Vec3(block.m_maxs.x + lineThickness, block.m_mins.y + lineThickness, block.m_mins.z + lineThickness);
	Vec3 maxsF = Vec3(block.m_maxs.x + lineThickness, block.m_mins.y + lineThickness, block.m_maxs.z + lineThickness);
	Vec3 maxsG = Vec3(block.m_maxs.x + lineThickness, block.m_maxs.y + lineThickness, block.m_mins.z + lineThickness);
	Vec3 maxsH = Vec3(block.m_maxs.x + lineThickness, block.m_maxs.y + lineThickness, block.m_maxs.z + lineThickness);

	AddVertsForAABB3D(verts, AABB3(minsA, maxsC), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsA, maxsE), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsA, maxsB), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsB, maxsD), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsB, maxsF), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsC, maxsD), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsC, maxsG), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsD, maxsH), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsE, maxsF), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsE, maxsG), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsF, maxsH), Rgba8::BLACK);
	AddVertsForAABB3D(verts, AABB3(minsG, maxsH), Rgba8::BLACK);
}

//-------------------------------------------------------------------------
BlockRaycastResult Player::RaycastLookAtBlock(Vec3 const& rayDirection, float maxDistance) const
{
	if (!m_game)						return BlockRaycastResult();

	World* world = m_game->m_world;
	if (!world)							return BlockRaycastResult();

	if (maxDistance <= 0.f)				return BlockRaycastResult();

	Vec3 cameraPosition = m_camera.GetPosition();
	Vec3 normalizedRayDirection = rayDirection.GetNormalized();

	return world->RaycastVsBlocks(cameraPosition, normalizedRayDirection, maxDistance);
}

//-------------------------------------------------------------------------
BlockRaycastResult Player::RaycastLookAtBlock(AABB2 const& viewport, Vec2 const& pointerPosition, float maxDistance) const
{
	float viewportWidth = viewport.m_maxs.x - viewport.m_mins.x;
	float viewportHeight = viewport.m_maxs.y - viewport.m_mins.y;
	if (viewportWidth <= 0.f || viewportHeight <= 0.f)		return BlockRaycastResult();
	if (m_camera.GetCameraMode() != eMode_Perspective)		return BlockRaycastResult();

	float screenX = ((pointerPosition.x - viewport.m_mins.x) / viewportWidth) * 2.f - 1.f;
	float screenY = 1.f - ((pointerPosition.y - viewport.m_mins.y) / viewportHeight) * 2.f;

	Mat44 projection = m_camera.GetRenderToClipTransform();
	float scaleX = projection.m_values[Mat44::Ix];
	float scaleY = projection.m_values[Mat44::Jy];
	if (scaleX == 0.f || scaleY == 0.f) return BlockRaycastResult();

	Vec3 renderDirection(screenX / scaleX, screenY / scaleY, 1.f);

	Mat44 renderToCamera = m_camera.GetCameraToRenderTransform().GetOrthonormalInverse();
	Vec3 cameraDirection = renderToCamera.TransformVectorQuantity3D(renderDirection);

	Mat44 cameraToWorld = m_camera.GetCameraToWorldTransform();
	Vec3 worldDirection = cameraToWorld.TransformVectorQuantity3D(cameraDirection);

	return RaycastLookAtBlock(worldDirection, maxDistance);
}

//-------------------------------------------------------------------------
Camera& Player::GetCamera()
{
	return m_camera;
}

//-------------------------------------------------------------------------
Camera const& Player::GetCamera() const
{
	return m_camera;
}

//-------------------------------------------------------------------------
Vec3 Player::GetForward() const
{
	return m_orientation.GetForwardDir_IFwd_JLeft_KUp();
}

//-------------------------------------------------------------------------
void Player::OnCommand_settint(EventArgs& args)
{
	unsigned char r = static_cast<unsigned char>(GetClamped(args.GetValue("r", m_playerPlacementTint.r), 0, 255));
	unsigned char g = static_cast<unsigned char>(GetClamped(args.GetValue("g", m_playerPlacementTint.g), 0, 255));
	unsigned char b = static_cast<unsigned char>(GetClamped(args.GetValue("b", m_playerPlacementTint.b), 0, 255));
	unsigned char a = static_cast<unsigned char>(GetClamped(args.GetValue("a", m_playerPlacementTint.a), 0, 255));
	m_playerPlacementTint = Rgba8(r, g, b, a);
	g_engine->m_console->AddLine(Stringf("Override tint changed to Rgba8(%i, %i, %i, %i)", r, g, b, a), DevConsole::COLOR_INFO_MINOR);
}

//-------------------------------------------------------------------------
void Player::OnCommand_setfov(EventArgs& args)
{
	float fov = GetClamped(args.GetValue("fov", m_fov), 30.f, 110.f);	// Minecraft's standard FOV range
	m_fov = fov;
}

//-------------------------------------------------------------------------
void Player::OnCommand_wand(EventArgs& args)
{
	UNUSED(args);
	if (m_game->m_editorSystem && m_game->m_editorSystem->m_brushSystem)
	{
		CancelBrushPainting();
		m_game->m_editorSystem->m_brushSystem->SetBrushEnabled(false);
	}

	if (m_playerMode != WAND_MODE)
	{
		m_playerMode = WAND_MODE;
	}
	else
	{
		m_playerMode = NORMAL_MODE;
	}
	std::string wandModeOutput = m_playerMode == WAND_MODE ? "ON" : "OFF";
	g_engine->m_console->AddLine("Wand Mode: " + wandModeOutput, DevConsole::COLOR_INFO_MINOR);
}

//-------------------------------------------------------------------------
void Player::OnCommand_clearhotbar(EventArgs& args)
{
	UNUSED(args);

	m_inventorySystem->ClearHotbar();
}

//-------------------------------------------------------------------------
void Player::OnCommand_teleport(EventArgs& args)
{
	if (!args.HasKey("x") || !args.HasKey("y") || !args.HasKey("z"))
	{
		g_engine->m_console->AddLine("You must add all coordinates to execute the teleport command", DevConsole::COLOR_ERROR);
		return;
	}

	float x = args.GetValue("x", 0.f);
	float y = args.GetValue("y", 0.f);
	float z = args.GetValue("z", 0.f);

	m_position = Vec3(x, y, z);
	ResetPositionInterpolation();
	Update_GameplayCamera();
}

//-------------------------------------------------------------------------
void Player::OnCommand_nightvision(EventArgs& args)
{
	UNUSED(args);
	m_isNightVisionEnabled = !m_isNightVisionEnabled;
	std::string nightVisionResult = m_isNightVisionEnabled ? "ON" : "OFF";
	g_engine->m_console->AddLine("Night vision: " + nightVisionResult, DevConsole::COLOR_INFO_MINOR);
}

//-------------------------------------------------------------------------
void Player::OnCommand_gamerule(EventArgs& args)
{
	if (!m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return;
	}
	World* world = m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	if (!args.HasKey("rule"))
	{
		g_engine->m_console->AddLine("ERROR: Command gamerule must have rule as an argument", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: gamerule rule=daylightcycle set=false", DevConsole::COLOR_ERROR);
		return;
	}

	std::string gamerule = args.GetValue("rule", "");
	if (gamerule == "dodaylightcycle")
	{
		if (!args.HasKey("set"))
		{
			g_engine->m_console->AddLine("ERROR: dodaylight must have set=<true/false?", DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine("Usage: gamerule rule=daylightcycle set=false", DevConsole::COLOR_ERROR);
			return;
		}

		world->m_canFreezeTime = !(args.GetValue("set", true));

		return;
	}
}

//-------------------------------------------------------------------------
void Player::OnCommand_physicsmode(EventArgs& args)
{
	if (!args.HasKey("mode"))
	{
		g_engine->m_console->AddLine("ERROR: physicsmode must have mode=<value>", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=walk", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=noclip", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=spectator", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=fly", DevConsole::COLOR_ERROR);
		return;
	}

	std::string modeValue = args.GetValue("mode", "");
	if (modeValue.empty())
	{
		g_engine->m_console->AddLine("ERROR: Invalid input for physics mode", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=walk", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=noclip", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=spectator", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: physicsmode mode=fly", DevConsole::COLOR_ERROR);
		return;
	}

	if (modeValue == "walk")
	{
		Entity::SetPhysicsMode(WALKING);
		return;
	}
	if (modeValue == "fly")
	{
		Entity::SetPhysicsMode(FLYING);
		return;
	}
	if (modeValue == "noclip" || modeValue == "spectator")
	{
		Entity::SetPhysicsMode(NOCLIP);
		return;
	}

	g_engine->m_console->AddLine("ERROR: Invalid args for mode", DevConsole::COLOR_ERROR);
	g_engine->m_console->AddLine("Usage: physicsmode mode=walk", DevConsole::COLOR_ERROR);
	g_engine->m_console->AddLine("Usage: physicsmode mode=noclip", DevConsole::COLOR_ERROR);
	g_engine->m_console->AddLine("Usage: physicsmode mode=spectator", DevConsole::COLOR_ERROR);
	g_engine->m_console->AddLine("Usage: physicsmode mode=fly", DevConsole::COLOR_ERROR);
}

//-------------------------------------------------------------------------
GameCameraMode Player::GetGameCameraMode() const
{
	return m_camera.GetMode();
}

//-------------------------------------------------------------------------
char const* Player::GetGameCameraModeName() const
{
	return m_camera.GetModeName();
}

//-------------------------------------------------------------------------
bool Player::Command_settint(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_player->m_game)
	{
		g_engine->m_console->AddLine("ERROR: g_player->m_game is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!args.HasKey("r") || !args.HasKey("g") || !args.HasKey("b") || !args.HasKey("a"))
	{
		g_engine->m_console->AddLine("ERROR: rgba values must be explicitly stated", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: settint r=128 g=122 b=200 a=255", DevConsole::COLOR_ERROR);
		return true;
	}
	g_player->OnCommand_settint(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_setfov(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!args.HasKey("fov"))
	{
		g_engine->m_console->AddLine("ERROR: fov value is missing", DevConsole::COLOR_ERROR);
		return true;
	}

	g_player->OnCommand_setfov(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_wand(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}
	g_player->OnCommand_wand(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_clearhotbar(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}
	g_player->OnCommand_clearhotbar(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_teleport(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}

	g_player->OnCommand_teleport(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_nightvision(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}

	g_player->OnCommand_nightvision(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_gamerule(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}

	g_player->OnCommand_gamerule(args);
	return true;
}

//-------------------------------------------------------------------------
bool Player::Command_physicsmode(EventArgs& args)
{
	if (!g_player)
	{
		g_engine->m_console->AddLine("ERROR: g_player is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}
	g_player->OnCommand_physicsmode(args);
	return true;
}

//-------------------------------------------------------------------------
void Player::ClearPlayerMovementInput()
{
	m_walkingInput = Vec3::ZERO;
	m_movementVelocity = Vec3::ZERO;
	m_wantsToJump = false;
	m_isSprinting = false;
	m_isSneaking = false;
}

//-------------------------------------------------------------------------
void Player::Update_PlayerMovementInput()
{
	Update_PlayerRotation();
	if (GetPhysicsMode() == WALKING)
	{
		float const INPUT_DAMPING = 0.98f;
		float moveForward = 0.f;
		float moveRight = 0.f;

		if (g_engine->m_input->IsKeyDown('W'))		moveForward += 1.f;
		if (g_engine->m_input->IsKeyDown('S'))		moveForward -= 1.f;
		if (g_engine->m_input->IsKeyDown('D'))		moveRight += 1.f;
		if (g_engine->m_input->IsKeyDown('A'))		moveRight -= 1.f;

		moveForward *= INPUT_DAMPING;
		moveRight *= INPUT_DAMPING;
		float inputLength = sqrtf(moveForward * moveForward + moveRight * moveRight);

		if (inputLength > 1.f)
		{
			moveForward /= inputLength;
			moveRight /= inputLength;
		}

		float yawDegrees = m_orientation.m_yawDegrees;

		Vec3 forwardXY = Vec3(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
		Vec3 rightXY = Vec3(SinDegrees(yawDegrees), -CosDegrees(yawDegrees), 0.f);

		m_walkingInput = forwardXY * moveForward + rightXY * moveRight;
		m_sprintForward = forwardXY;
		m_isSneaking = g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT);
		m_isSprinting = !m_isSneaking && moveForward > 0.f && IsSpeedActivated();

		m_wantsToJump = g_engine->m_input->IsKeyDown(KEYCODE_SPACE);
		return;
	}

	float forward = (float)g_engine->m_input->IsKeyDown('W') - (float)g_engine->m_input->IsKeyDown('S');
	float right = (float)g_engine->m_input->IsKeyDown('D') - (float)g_engine->m_input->IsKeyDown('A');
	float moveUp = (float)g_engine->m_input->IsKeyDown(KEYCODE_SPACE) * 2.f;
	if (g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT) || g_engine->m_input->IsKeyDown(KEYCODE_RSHIFT))
	{
		moveUp -= 2.f;
	}

	float speed = IsSpeedActivated() ? PLAYER_SPRINT_FLIGHT_SPEED : PLAYER_FLIGHT_SPEED;

	if (forward != 0.f && right != 0.f)
	{
		forward *= 0.70710678f;
		right *= 0.70710678f;
	}

	float yawDegrees = m_orientation.m_yawDegrees;
	Vec3 forwardXY(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
	Vec3 rightXY(SinDegrees(yawDegrees), -CosDegrees(yawDegrees), 0.f);
	float const FLIGHT_VERTICAL_SPEED = 7.5f;
	m_movementVelocity = (forwardXY * forward + rightXY * right) * speed + Vec3(0.f, 0.f, moveUp * FLIGHT_VERTICAL_SPEED);
}

//-------------------------------------------------------------------------
void Player::Update_SpectatorCameraInput(float deltaSeconds)
{
	Update_OrientationFromMouse(m_camera.GetDetachedOrientation());
	float forward = (float)g_engine->m_input->IsKeyDown('W') - (float)g_engine->m_input->IsKeyDown('S');
	float right = (float)g_engine->m_input->IsKeyDown('D') - (float)g_engine->m_input->IsKeyDown('A');
	
	float speed = IsSpeedActivated() ? PLAYER_SPRINT_FLIGHT_SPEED : PLAYER_FLIGHT_SPEED;
	speed *= m_game->m_isImGUIShown ? 10.f : 1.f;

	float up = (float)g_engine->m_input->IsKeyDown(KEYCODE_SPACE);
	if (g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT) || g_engine->m_input->IsKeyDown(KEYCODE_RSHIFT))
	{
		up -= 1.f;
	}

	if (forward != 0.f && right != 0.f)
	{
		forward *= 0.70710678f;
		right *= 0.70710678f;
	}

	EulerAngles orientation = m_camera.GetDetachedOrientation();
	if (m_camera.GetMode() == SPECTATOR_XY)
	{
		orientation.m_pitchDegrees = 0.f;
		orientation.m_rollDegrees = 0.f;
	}

	Mat44 basis = orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 movement = basis.GetIBasis3D() * forward - basis.GetJBasis3D() * right + Vec3(0.f, 0.f, up);
	m_camera.GetDetachedPosition() += movement * (speed * deltaSeconds);
}

//-------------------------------------------------------------------------
void Player::Update_PlayerRotation()
{
	Update_OrientationFromMouse(m_orientation);
}

//-------------------------------------------------------------------------
void Player::Update_OrientationFromMouse(EulerAngles& orientation)
{
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	orientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	orientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	orientation.m_pitchDegrees = GetClamped(orientation.m_pitchDegrees, MIN_PITCH_DEGREES, MAX_PITCH_DEGREES);

	while (orientation.m_yawDegrees >= 360.f)
	{
		orientation.m_yawDegrees -= 360.f;
	}
	while (orientation.m_yawDegrees <= -360.f)
	{
		orientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
bool Player::IsSpeedActivated() const
{
	return g_engine->m_input->IsKeyDown(KEYCODE_CONTROL) || g_engine->m_input->IsKeyDown(KEYCODE_LCONTROL) || g_engine->m_input->IsKeyDown(KEYCODE_RCONTROL);
}

//-------------------------------------------------------------------------
BlockIterator Player::GetHighestSolidBlockBelowPlayer() const
{
	if (!m_game)				return BlockIterator(nullptr, -1);
	if (!m_game->m_world)		return BlockIterator(nullptr, -1);

	IntVec3 cameraCoords = Chunk::GetGlobalCoords(m_camera.GetPosition());
	int startZ = cameraCoords.z;
	if (startZ >= CHUNK_SIZE_Z)
	{
		startZ = CHUNK_SIZE_Z - 1;
	}

	for (int z = startZ; z >= 0; z--)
	{
		IntVec3 blockCoords = IntVec3(cameraCoords.x, cameraCoords.y, z);
		BlockIterator blockIterator = m_game->m_world->GetBlockIteratorAtGlobalCoords(blockCoords);
		Block* block = blockIterator.GetBlock();

		if (block && block->m_blockID != AIR)
		{
			return blockIterator;
		}
	}

	return BlockIterator(nullptr, -1);
}

//-------------------------------------------------------------------------
IntVec3 Player::GetPlayerLookAtCoords() const
{
	if (!m_blockRaycastResult.m_didImpact)		return NO_RAYCAST_RESULT;
	return m_blockRaycastResult.m_impactBlockCoords;
}

//-------------------------------------------------------------------------
bool Player::IsSolidAtPosition(Vec3 const& position) const
{
	if (!m_game)			return true;
	if (!m_game->m_world)	return true;

	IntVec3 globalCoords = Chunk::GetGlobalCoords(position);
	if (globalCoords.z < 0 || globalCoords.z >= CHUNK_SIZE_Z) return false;

	BlockIterator blockIterator = m_game->m_world->GetBlockIteratorAtGlobalCoords(globalCoords);
	Block* block = blockIterator.GetBlock();

	// Prevent movement into unavailable terrain.
	if (!block)				return true;

	return block->IsSolid();
}

//-------------------------------------------------------------------------
char const* Player::GetPhysicsModeName() const
{
	switch (m_physicsMode)
	{
		case FLYING:		return "FLYING";
		case NOCLIP:		return "NOCLIP";
		case WALKING:		return "WALKING";
		default:			return "UNKNOWN";
	}
}

//-------------------------------------------------------------------------
void Player::CancelBrushPainting()
{
	if (!m_game)					return;
	if (!m_game->m_editorSystem)	return;

	BrushSystem* brushSystem = m_game->m_editorSystem->m_brushSystem;
	if (!brushSystem)				return;

	if (m_isPaintingBrush)
	{
		brushSystem->CancelBrushStroke();
		brushSystem->ClearBrushPreview();
	}
	m_isPaintingBrush = false;
	m_hasBrushAnchor = false;
	m_hasBrushHover = false;
}

//-------------------------------------------------------------------------
void Player::Update_BrushInteraction(BlockRaycastResult const& hit, bool isKeyDown, bool wasKeyJustPressed, bool canPaint)
{
	if (!m_game)					return;
	if (!m_game->m_editorSystem)	return;

	BrushSystem* brushSystem = m_game->m_editorSystem->m_brushSystem;
	if (!brushSystem)
	{
		CancelBrushPainting();
		return;
	}
	if (!brushSystem->IsEnabled())
	{
		CancelBrushPainting();
		return;
	}
	if (!canPaint)
	{
		CancelBrushPainting();
		return;
	}

	// Reset pointer state if the stroke was cancelled elsewhere.
	if (m_isPaintingBrush)
	{
		if (!brushSystem->IsStrokeActive())
		{
			m_isPaintingBrush = false;
			m_hasBrushAnchor = false;
		}
	}

	// Release commits the stroke, even when the ray no longer hits anything.
	if (m_isPaintingBrush)
	{
		if (!isKeyDown)
		{
			brushSystem->CommitStroke();
			if (brushSystem->IsStrokeActive())
			{
				brushSystem->CancelBrushStroke();
			}

			m_isPaintingBrush = false;
			m_hasBrushAnchor = false;
			m_hasBrushHover = false;
		}
	}

	if (!hit.m_didImpact)
	{
		brushSystem->ClearBrushPreview();
		m_hasBrushAnchor = false;
		m_hasBrushHover = false;
		return;
	}

	// Add targets the empty coordinate adjacent to the hit block.
	IntVec3 anchor = hit.m_impactBlockCoords;
	if (brushSystem->GetBrushSettings().m_brushOperation == BrushOperation::ADD)
	{
		anchor = hit.m_previousBlockCoords;
	}

	if (wasKeyJustPressed)
	{
		if (!brushSystem->IsStrokeActive())
		{
			brushSystem->BeginStroke();
			m_isPaintingBrush = brushSystem->IsStrokeActive();
			m_hasBrushAnchor = false;
		}
	}

	// Hover previews only update when the target coordinate changes.
	if (!isKeyDown)
	{
		if (brushSystem->IsStrokeActive())	return;

		if (m_hasBrushHover)
		{
			bool isSameX = anchor.x == m_lastBrushHover.x;
			bool isSameY = anchor.y == m_lastBrushHover.y;
			bool isSameZ = anchor.z == m_lastBrushHover.z;
			if (isSameX && isSameY && isSameZ)	return;
		}

		brushSystem->BuildPreview(anchor);
		m_lastBrushHover = anchor;
		m_hasBrushHover = true;
		return;
	}

	// Holding the button only paints a stroke started by this input path.
	if (!m_isPaintingBrush)	return;

	if (m_hasBrushAnchor)
	{
		bool isSameX = anchor.x == m_lastBrushAnchor.x;
		bool isSameY = anchor.y == m_lastBrushAnchor.y;
		bool isSameZ = anchor.z == m_lastBrushAnchor.z;
		if (isSameX && isSameY && isSameZ)	return;
	}

	IntVec3 start = anchor;
	if (m_hasBrushAnchor)
	{
		start = m_lastBrushAnchor;
	}

	// Calculate distances using wider integers before checking for jumps.
	long long deltaX = static_cast<long long>(anchor.x) - start.x;
	long long deltaY = static_cast<long long>(anchor.y) - start.y;
	long long deltaZ = static_cast<long long>(anchor.z) - start.z;

	bool isJumpX = deltaX < -64 || deltaX > 64;
	bool isJumpY = deltaY < -64 || deltaY > 64;
	bool isJumpZ = deltaZ < -64 || deltaZ > 64;

	if (isJumpX || isJumpY || isJumpZ)
	{
		start = anchor;
	}

	// Sample between nearby anchors at one-block intervals.
	int dx = anchor.x - start.x;
	int dy = anchor.y - start.y;
	int dz = anchor.z - start.z;

	int distanceX = dx < 0 ? -dx : dx;
	int distanceY = dy < 0 ? -dy : dy;
	int distanceZ = dz < 0 ? -dz : dz;

	int steps = distanceX;
	if (distanceY > steps)	steps = distanceY;
	if (distanceZ > steps)	steps = distanceZ;
	if (steps == 0)			steps = 1;

	for (int step = 1; step <= steps; step++)
	{
		int sampleX = start.x + dx * step / steps;
		int sampleY = start.y + dy * step / steps;
		int sampleZ = start.z + dz * step / steps;
		IntVec3 sample = IntVec3(sampleX, sampleY, sampleZ);

		brushSystem->SampleStroke(sample, true);
		if (!brushSystem->IsStrokeActive())
		{
			CancelBrushPainting();
			return;
		}
	}

	m_lastBrushAnchor = anchor;
	m_hasBrushAnchor = true;
}

//-------------------------------------------------------------------------
void Player::Render_BrushPreview() const
{
	if (!m_game)					return;
	if (!m_game->m_editorSystem)	return;

	BrushSystem* brushSystem = m_game->m_editorSystem->m_brushSystem;
	if (!brushSystem)				return;
	if (!brushSystem->IsEnabled())	return;

	std::vector<BlockHistoryChange> const* changes = &brushSystem->GetPreviewChanges();
	if (brushSystem->IsStrokeActive())
	{
		changes = &brushSystem->GetStrokeChanges();
	}
	if (changes->empty())	return;

	// Sample the change list to draw at most 1024 block outlines.
	size_t changeSize = changes->size();
	size_t stride = (changeSize + MAX_PREVIEW_BLOCKS - 1) / MAX_PREVIEW_BLOCKS;

	std::vector<Vertex> verts;
	for (size_t index = 0; index < changes->size(); index += stride)
	{
		BlockHistoryChange const& change = (*changes)[index];
		IntVec3 const& coords = change.m_globalCoords;
		float minOffset = 0.01f;
		float minX = static_cast<float>(coords.x) - minOffset;
		float minY = static_cast<float>(coords.y) - minOffset;
		float minZ = static_cast<float>(coords.z) - minOffset;

		Vec3 mins(minX, minY, minZ);
		Vec3 maxs = mins + Vec3(1.02f, 1.02f, 1.02f);
		AABB3 bounds(mins, maxs);

		Rgba8 color(255, 130, 200, 255);
		if (change.m_afterChange.m_blockID == AIR)
		{
			color = Rgba8(255, 80, 80, 255);
		}
		else if (change.m_beforeChange.m_blockID == AIR)
		{
			color = Rgba8(100, 200, 255, 255);
		}

		AddVertsForAABB3D(verts, bounds, color);
	}

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_BACK);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
}

//-------------------------------------------------------------------------
void Player::Render_DebugHitbox() const
{
	Entity::Render();
}

//-------------------------------------------------------------------------
void Player::Render_BlockSelectionRaycast() const
{
	if (!m_hasBlockSelectionRay) return;

	std::vector<Vertex> verts;
	Rgba8 color = m_blockSelectionRayDidImpact ? Rgba8::LIME : Rgba8::RED;
	Vec3 rayDisplacement = m_blockRayEnd - m_blockRayStart;
	if (rayDisplacement.GetLengthSquared() > 0.0001f)
	{
		AddVertsForArrow3D(verts, m_blockRayStart, m_blockRayEnd, 0.008f, color);
	}
	AddVertsForSphere3D(verts, m_blockRayEnd, 0.025f, color);

	DepthMode previousDepth = g_engine->m_renderer->m_desiredDepthMode;
	RasterizerMode previousRasterizer = g_engine->m_renderer->m_desiredRasterizerMode;

	g_engine->m_renderer->m_desiredDepthMode = DepthMode::DISABLED;
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_engine->m_renderer->SetStatesIfChanged();
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->m_desiredDepthMode = previousDepth;
	g_engine->m_renderer->SetRasterizerMode(previousRasterizer);
	g_engine->m_renderer->SetStatesIfChanged();
}
