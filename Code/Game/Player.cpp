#include "Game/Player.hpp"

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

}

//-------------------------------------------------------------------------
void Player::SubscribeFunctions()
{
	g_engine->m_events->SubscribeEventCallbackFunction("settint", Command_settint);
	g_engine->m_events->SubscribeEventCallbackFunction("setfov", Command_setfov);
	g_engine->m_events->SubscribeEventCallbackFunction("wand", Command_wand);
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
	if (m_inventorySystem->m_isOpen)	return;
	
	Update_Movement(deltaSeconds);
	Update_Gameplay();
}

//-------------------------------------------------------------------------
void Player::Update_Movement(float deltaSeconds)
{
	ApplyPlayerCameraMovementViaInput(deltaSeconds);
	Update_SpectatorMode();

	m_camera.SetPositionAndOrientation(m_position, m_orientation);
}

//-------------------------------------------------------------------------
void Player::Update_Gameplay()
{
	Update_LookAtBlock();

	if (m_isWandMode)
	{
		Update_WorldEditInteraction();
	}
	else
	{
		Update_WorldInteraction();
	}

	Update_BlockSelection();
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
void Player::Update_BlockSelection()
{
	if (!m_inventorySystem)	return;

	if (g_engine->m_input->WasKeyJustPressed('1'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(0);
	}

	if (g_engine->m_input->WasKeyJustPressed('2'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(1);
	}

	if (g_engine->m_input->WasKeyJustPressed('3'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(2);
	}

	if (g_engine->m_input->WasKeyJustPressed('4'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(3);
	}

	if (g_engine->m_input->WasKeyJustPressed('5'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(4);
	}

	if (g_engine->m_input->WasKeyJustPressed('6'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(5);
	}

	if (g_engine->m_input->WasKeyJustPressed('7'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(6);
	}

	if (g_engine->m_input->WasKeyJustPressed('8'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(7);
	}

	if (g_engine->m_input->WasKeyJustPressed('9'))
	{
		m_inventorySystem->SetBlockIndexForHotbarSlot(8);
	}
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
		if (m_game->m_isThesis)
		{
			Update_OnBlockBreak_Raycast();
		}
		else
		{
			Update_OnBlockBreak_BelowPlayer();
		}
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHT_MOUSE_BUTTON))
	{
		if (m_game->m_isThesis)
		{
				Update_OnBlockPlace_Raycast();
		}
		else
		{
			Update_OnBlockPlace_BelowPlayer();
		}
	}
}

//-------------------------------------------------------------------------
void Player::Update_WorldEditInteraction()
{
	if (!m_isWandMode)		return;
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
	Update_InventoryToggle();
	if (m_inventorySystem->m_isOpen)
	{
		m_inventorySystem->Update(deltaSeconds);
	}
}

//-------------------------------------------------------------------------
void Player::Update_InventoryToggle()
{
	// Prioritize ImGui input focus before doing any of what is below this check
	ImGuiIO& io = ImGui::GetIO();
	if (io.WantTextInput)	return;

	if (g_engine->m_input->WasKeyJustPressed('I'))		//TODO CHANGE TO E
	{
		m_inventorySystem->m_isOpen = !m_inventorySystem->m_isOpen;
		if (m_inventorySystem->m_isOpen)
		{
			m_inventorySystem->Update_InventoryUI();
		}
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
	if (!m_game)	return;
	if (!m_game->m_world)	return;
	if (!m_inventorySystem)	return;
	if (!m_blockRaycastResult.m_didImpact)	return;
	
	unsigned char selectedBlockID = m_inventorySystem->GetSelectedBlockID();
	unsigned char selectedVariant = m_inventorySystem->GetSelectedBlockVariant();
	if (selectedBlockID == AIR)		return;

	BlockIterator blockIterator = m_game->m_world->GetBlockIteratorAtGlobalCoords(m_blockRaycastResult.m_previousBlockCoords);

	Block* block = blockIterator.GetBlock();
	if (!block)	return;

	block->m_blockID = selectedBlockID;
	block->m_variant = selectedVariant;

	Chunk* chunk = blockIterator.m_chunk;
	if (chunk)
	{
		if (m_game->m_isThesis)
		{
			BlockMetadata& metadata = chunk->GetOrCreateBlockMetadata(blockIterator.m_index);
			metadata.m_tint = m_playerPlacementTint;
		}
		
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
	unsigned char g = static_cast<unsigned char>(GetClamped(args.GetValue("g", m_playerPlacementTint.r), 0, 255));
	unsigned char b = static_cast<unsigned char>(GetClamped(args.GetValue("b", m_playerPlacementTint.r), 0, 255));
	unsigned char a = static_cast<unsigned char>(GetClamped(args.GetValue("a", m_playerPlacementTint.r), 0, 255));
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
	// std::string rawText = args.GetValue("mode", "");
	// if (rawText.empty())
	// {
	// 	g_engine->m_console->AddLine("Provide a mode for wand mode", DevConsole::COLOR_ERROR);
	// 	g_engine->m_console->AddLine("Usage: wand mode=camerapos", DevConsole::COLOR_ERROR);
	// 	g_engine->m_console->AddLine("Usage: wand mode=lookat", DevConsole::COLOR_ERROR);
	// 	g_engine->m_console->AddLine("Usage: wand mode=off", DevConsole::COLOR_ERROR);
	// 	return;
	// }
	// 
	// if (rawText != "camerapos" && rawText != "lookat" && rawText != "off")
	// {
	// 	g_engine->m_console->AddLine("ERROR: Invalid wand mode", DevConsole::COLOR_ERROR);
	// 	g_engine->m_console->AddLine("Usage: wand mode=camerapos", DevConsole::COLOR_ERROR);
	// 	g_engine->m_console->AddLine("Usage: wand mode=lookat", DevConsole::COLOR_ERROR);
	// 	g_engine->m_console->AddLine("Usage: wand mode=off", DevConsole::COLOR_ERROR);
	// 	return;
	// }

	m_isWandMode = !m_isWandMode;
	g_engine->m_console->AddLine("Wand mode: " + m_isWandMode ? "ON" : "OFF", DevConsole::COLOR_INFO_MINOR);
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