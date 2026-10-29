#include "Game/Player.hpp"

#include "Game/BlockIterator.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Window/Window.hpp"
#include "Engine/Math/MathUtils.hpp"

extern Player* g_player = nullptr;

//-------------------------------------------------------------------------
Player::Player(Game* owner)
	: m_game(owner)
{
	InitializeDefaultPlayerProperties();
	InitializeInventorySystem();
	SubscribeFunctions();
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
}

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
}

//-------------------------------------------------------------------------
void Player::InitializeDefaultPlayerProperties()
{
	m_position = Vec3(0.f, 0.f, 128.f);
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
	m_camera.SetPositionAndOrientation(m_position, m_orientation);
}

//-------------------------------------------------------------------------
void Player::InitializeInventorySystem()
{
	m_inventorySystem = new	InventorySystem(this);
}

//-------------------------------------------------------------------------
void Player::Update(float deltaSeconds)
{
	Update_Inventory(deltaSeconds);
	if (m_inventorySystem->IsOpen())	return;
	
	if (!m_game->m_isImGUIShown)
	{
		Update_GameplayMovement(deltaSeconds);
		Update_Gameplay();
	}
	else
	{
		UpdatePlayerMovement_ImGUI(deltaSeconds);
	}
}

//-------------------------------------------------------------------------
void Player::UpdatePlayerMovement_ImGUI(float deltaSeconds)
{
	if (g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		g_engine->m_input->SetCursorMode(CursorMode::FPS);
		Update_GameplayMovement(deltaSeconds);
	}
	else
	{
		g_engine->m_input->SetCursorMode(CursorMode::POINTER);
	}

	if (g_engine->m_input->IsKeyDown(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		Update_PlayerRotation();
	}

	int direction = g_engine->m_input->GetMouseWheelDelta();
	if (direction == 0)		return;

	float const MOVE_STEP = 2.f;

	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUpWorld = 0.f;

	if (direction > 0)
	{
		moveForward += 1.f;
	}
	else
	{
		moveForward -= 1.f;
	}

	Mat44 orientation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight);
	velocity += Vec3(0.f, 0.f, 1.f) * moveUpWorld;
	m_position += velocity * MOVE_STEP;
	m_camera.SetPositionAndOrientation(m_position, m_orientation);
}

//-------------------------------------------------------------------------
void Player::Update_GameplayMovement(float deltaSeconds)
{
	ApplyPlayerCameraMovementViaInput(deltaSeconds);
	Update_SpectatorMode();

	m_camera.SetPositionAndOrientation(m_position, m_orientation);
}

//-------------------------------------------------------------------------
void Player::Update_Gameplay()
{
	Update_LookAtBlock();

	if (m_playerMode == WAND_MODE)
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
	if (!m_game->m_world)	return;

	Vec3 rayStart = m_camera.GetPosition();
	Vec3 rayForward = GetForward();

	m_blockRaycastResult = m_game->m_world->RaycastVsBlocks(rayStart, rayForward, m_lookAtBlockRange);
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
			if (selectionManager->IsSelectionPointHovered() || selectionManager->IsSelectionPointSelected())
			{
				return;
			}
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

	if (g_engine->m_input->WasKeyJustPressed('I') || g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC))		//TODO CHANGE TO E INSTEAD OF I
	{
		m_inventorySystem->ToggleOpen();
	}
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockBreak_Raycast()
{
	if (!m_game)	return;
	if (!m_game->m_world)	return;

	if (!m_blockRaycastResult.m_didImpact)	return;

	BlockIterator blockIterator = m_game->m_world->GetBlockIteratorAtGlobalCoords(m_blockRaycastResult.m_impactBlockCoords);

	Block* block = blockIterator.GetBlock();
	if (!block)	return;

	block->m_blockID = AIR;
	block->m_variant = 0;

	Chunk* chunk = blockIterator.m_chunk;
	if (chunk)
	{
		chunk->m_isDirtyChunk = true;
		chunk->m_needsSaving = true;
	}
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockPlace_Raycast()
{
	if (!m_game)							return;
	if (!m_game->m_world)					return;
	if (!m_inventorySystem)					return;
	if (!m_blockRaycastResult.m_didImpact)	return;
	
	BlockID selectedBlockID = m_inventorySystem->GetSelectedBlockID();
	unsigned char selectedVariant = m_inventorySystem->GetSelectedBlockVariant();
	if (selectedBlockID == AIR)				return;

	BlockIterator blockIterator = m_game->m_world->GetBlockIteratorAtGlobalCoords(m_blockRaycastResult.m_previousBlockCoords);

	Block* block = blockIterator.GetBlock();
	if (!block)	return;

	block->m_blockID = selectedBlockID;
	block->m_variant = selectedVariant;

	Chunk* chunk = blockIterator.m_chunk;
	if (chunk)
	{
		BlockMetadata& metadata = chunk->GetOrCreateBlockMetadata(blockIterator.m_index);
		metadata.m_tint = m_playerPlacementTint;
		metadata.m_hasTintOverride = m_playerPlacementTint != Rgba8::WHITE;
	
		chunk->m_isDirtyChunk = true;
		chunk->m_needsSaving = true;
	}
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockBreak_BelowPlayer()
{
	BlockIterator blockIterator = GetHighestSolidBlockBelowPlayer();

	Block* block = blockIterator.GetBlock();
	if (!block)	return;

	block->m_blockID = AIR;
	block->m_variant = 0;

	Chunk* chunk = blockIterator.m_chunk;
	if (chunk)
	{
		chunk->m_isDirtyChunk = true;
		chunk->m_needsSaving = true;
	}
}

//-------------------------------------------------------------------------
void Player::Update_OnBlockPlace_BelowPlayer()
{
	if (!m_selectedBlock)	return;

	BlockIterator blockIterator = GetHighestSolidBlockBelowPlayer();

	Block* block = blockIterator.GetBlock();
	if (!block)	return;

	BlockIterator aboveIterator = blockIterator.GetTopNeighbor();

	Block* aboveBlock = aboveIterator.GetBlock();
	if (!aboveBlock)	return;
	if (aboveBlock->m_blockID != AIR)	return;

	aboveBlock->m_blockID = m_selectedBlock->m_blockID;
	aboveBlock->m_variant = m_selectedBlock->m_variant;

	Chunk* chunk = aboveIterator.m_chunk;
	if (chunk)
	{
		chunk->m_isDirtyChunk = true;
		chunk->m_needsSaving = true;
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

	float x	= args.GetValue("x", 0.f);
	float y	= args.GetValue("y", 0.f);
	float z = args.GetValue("z", 0.f);

	m_position = Vec3(x, y, z);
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
void Player::Update_SpectatorMode()
{
	if (g_engine->m_input->WasKeyJustPressed('C'))
	{
		m_spectatorMode = m_spectatorMode == FREECAM_XY ? FREECAM_XYZ : FREECAM_XY;
	}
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
void Player::ApplyPlayerCameraMovementViaInput(float deltaSeconds)
{
	if (m_spectatorMode == FREECAM_XYZ)
	{
		Update_PlayerCameraMovementInputXYZ(deltaSeconds);
	}
	else
	{
		Update_PlayerCameraMovementInputXY(deltaSeconds);
	}
	Update_PlayerRotation();
}

//-------------------------------------------------------------------------
void Player::Update_PlayerCameraMovementInputXY(float deltaSeconds)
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
void Player::Update_PlayerCameraMovementInputXYZ(float deltaSeconds)
{
	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUpWorld = 0.f;

	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;
	if (g_engine->m_input->IsKeyDown('W'))
	{
		moveForward += 1.f;
	}
	if (g_engine->m_input->IsKeyDown('S'))
	{
		moveForward -= 1.f;
	}
	if (g_engine->m_input->IsKeyDown('D'))
	{
		moveRight += 1.f;
	}
	if (g_engine->m_input->IsKeyDown('A'))
	{
		moveRight -= 1.f;
	}
	if (g_engine->m_input->IsKeyDown('Q'))
	{
		moveUpWorld += 1.f;
	}
	if (g_engine->m_input->IsKeyDown('E'))
	{
		moveUpWorld -= 1.f;
	}

	Mat44 orientation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * movementSpeed);
	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void Player::Update_PlayerRotation()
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
bool Player::IsSpeedActivated() const
{
	return g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT);
}

//-------------------------------------------------------------------------
BlockIterator Player::GetHighestSolidBlockBelowPlayer() const
{
	if (!m_game || !m_game->m_world)
	{
		return BlockIterator(nullptr, -1);
	}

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