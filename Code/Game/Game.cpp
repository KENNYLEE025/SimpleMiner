#include "Game/Game.hpp"

#include "Game/Block.hpp"
#include "Game/GameCommon.hpp"
#include "Game/ModLoader.hpp"
#include "Game/Player.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"

#include "ThirdParty/ImGui/imgui.h"

#include <filesystem>

//--------------------------------------------------------------------------------------------------------------------------------------------------
Game::Game()
	: m_gameClock(Clock::GetSystemClock())
{
	Startup();
}

//-------------------------------------------------------------------------------------------------------------------------------------------------- 
Game::~Game()
{
	Shutdown();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Startup()
{
	m_gameState = ATTRACT;

	m_bitmapFont = g_engine->m_renderer->CreateOrGetBitmapFont("Data/Fonts/SquirrelFixedFont");
	StartupCameras();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Shutdown()
{
	delete m_imGuiSystem;
	m_imGuiSystem = nullptr;

	DeleteWorld();
	DeletePlayerFromScene();
	ShutdownCameras();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::StartGame()
{
	BlockDefinition::InitializeDefinitions("Data/Definitions/BlockSpriteSheet_BlockDefinitions_Thesis_Updated.xml");

	std::string saveDirectory = DEFAULT_SAVE_FILEPATH;
	switch (m_worldGenerationType)
	{
		case WORLD_ALPHA:		saveDirectory += "Alpha";		break;
		case WORLD_DEFAULT:		saveDirectory += "World";		break;
		case WORLD_SUPERFLAT:	saveDirectory += "SuperFlat";	break;
		case WORLD_AETHER:		saveDirectory += "Aether";		break;
		default:				saveDirectory += "Unknown";		break;
	}

	std::error_code saveDirectoryError;
	std::filesystem::create_directories(saveDirectory, saveDirectoryError);
	if (saveDirectoryError)
	{
		g_engine->m_console->AddLine("ERROR: Cannot create world save directory: " + saveDirectoryError.message(), DevConsole::COLOR_ERROR);
	}

	ModLoader modLoader;

	Texture* aetherTexture = nullptr;
	IntVec2 aetherSpriteGrid = IntVec2(32, 16);
	std::string registryPath = saveDirectory + "/aether.blocks.xml";
	modLoader.LoadModdedBlockDefinitions("Data/Mods/Aether", registryPath, "AetherSpriteSheet.png", aetherSpriteGrid, aetherTexture);

	AddPlayerToScene();
	AddWorld();

	World* world = m_world;
	if (aetherTexture)
	{
		world->m_aetherSpritesheetTexture = aetherTexture;
		world->m_aetherSpriteSheet = new SpriteSheet(*aetherTexture, aetherSpriteGrid);
		g_engine->m_console->AddLine("Aether loaded", DevConsole::COLOR_INFO_MINOR);
		
	}

	m_imGuiSystem = new ImGUISystem(this);
	m_editorSystem = new EditorSystem(this, m_imGuiSystem);	// Immediately starts up without needing to use Game::Startup() function
	m_gameState = GAME;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownGame()
{
	delete m_imGuiSystem;
	m_imGuiSystem = nullptr;

	delete m_editorSystem;
	m_editorSystem = nullptr;

	DeleteWorld();
	DeletePlayerFromScene();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AddPlayerToScene()
{
	m_player = new Player(this);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeletePlayerFromScene()
{
	delete m_player;
	m_player = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::AddWorld()
{
	if (m_world)
	{
		delete m_world;
		m_world = nullptr;
	}
	m_world = new World(this, m_player);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeleteWorld()
{
	delete m_world;
	m_world = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ChangeWorldGenerationPreset(int direction)
{
	int const presetCount = MAX_WORLD_COUNT;
	int preset = (int)m_worldGenerationType;
	m_worldGenerationType = (WorldGenerationType)((preset + direction + presetCount) % presetCount);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::StartupCameras()
{
	m_screenCamera = new Camera();
	m_screenCamera->SetOrthoView(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownCameras()
{
	delete m_screenCamera;
	m_screenCamera = nullptr;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update()
{
	float deltaSeconds = (float)m_gameClock.GetDeltaSeconds();
	UpdateGameStateFromKeyboard();

	switch (m_gameState)
	{
		case GAME:						Update_InGameState(deltaSeconds);				break;
		case TERRAIN_GENERATION_MENU:	Update_WorldGenerationMenuState(deltaSeconds);	break;
		case ATTRACT:					Update_AttractState(deltaSeconds);				break;
		case PAUSED_GAME:				Update_PauseGameState(deltaSeconds);			break;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_InGameState(float deltaSeconds)
{
	if (!m_player)		return;

	ImGUISystem* imGuiSystem = m_imGuiSystem;
	bool hadOpenPopup = ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup) || (imGuiSystem && imGuiSystem->m_isWindowPopupDialogEnabled);
	// ImGui
	if (imGuiSystem)
	{
		imGuiSystem->Update(deltaSeconds);
	}

	// Player
	bool canProcessPlayerInput = !hadOpenPopup && (!imGuiSystem || !imGuiSystem->m_isWindowPopupDialogEnabled);
	if (m_isImGUIShown && (ImGui::GetIO().WantTextInput || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup)))
	{
		canProcessPlayerInput = false;
	}

	if (canProcessPlayerInput && (m_isImGUIShown || m_mainViewportSpace == VIEWPORT_WORLD))
	{
		m_player->Update(deltaSeconds);
	}
	else
	{
		m_player->UpdateWithoutInput(deltaSeconds);
	}

	if (!m_isImGUIShown)
	{
		if (imGuiSystem && imGuiSystem->WantsPointerCursor())
		{
			g_engine->m_input->SetCursorMode(CursorMode::POINTER);
		}
		else
		{
			g_engine->m_input->SetCursorMode(CursorMode::FPS);
		}
	}

	// Normal Game Update
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F8))
	{
		RegenerateWorld();
	}

	if (m_world)
	{
		m_world->Update(deltaSeconds);
	}

	if (m_editorSystem)
	{
		m_editorSystem->Update(deltaSeconds);
	}

	Update_DebugKeyboard(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_PauseGameState(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC))
	{
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
		m_gameState = GAME;
	}
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_RETURN))
	{
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
		m_gameState = ATTRACT;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_AttractState(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_WorldGenerationMenuState(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	int direction = (int)g_engine->m_input->WasKeyJustPressed('D') - (int)g_engine->m_input->WasKeyJustPressed('A');
	if (direction == 0) return;

	ChangeWorldGenerationPreset(direction);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_DebugKeyboard(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC) && m_isImGUIShown)
	{
		SetImGUIShown(false);
		g_engine->m_input->HandleKeyPressed(KEYCODE_ESC);
	}
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F1))
	{
		SetImGUIShown(!m_isImGUIShown);
	}
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F2))	m_canRenderDebugInfo = !m_canRenderDebugInfo;

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F3))
	{
		if (m_mainViewportSpace == VIEWPORT_WORLD)
		{
			SetMainViewportSpace(VIEWPORT_LOCAL);
		}
		else
		{
			SetMainViewportSpace(VIEWPORT_WORLD);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RegenerateWorld()
{
	if (!m_world) return;

	// Preserve the current generation settings and seed.
	WorldGenerationSettings generationSettings = m_world->m_generationSettings;
	unsigned int worldSeed = m_world->m_seed;

	if (m_editorSystem && m_editorSystem->m_historyManager) m_editorSystem->m_historyManager->ClearHistory();

	// Destroy the old world and finish its outstanding jobs.
	DeleteWorld();

	// Recreate the world with the same seed.
	m_world = new World(this, m_player, worldSeed);

	// Restore settings changed through ImGui.
	m_world->m_generationSettings = generationSettings;

	// Regenerate chunks instead of loading existing files.
	m_world->m_forceGenerateChunks = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateGameStateFromKeyboard()
{
	if (m_gameState == ATTRACT)
	{
		if (g_engine->m_input->WasKeyJustPressed(' '))
		{
			m_gameState = TERRAIN_GENERATION_MENU;
			g_engine->m_input->HandleKeyReleased(' ');

			if (m_gameState == GAME)
			{
				StartGame();
			}
			return;
		}
	}
	else if (m_gameState == TERRAIN_GENERATION_MENU)
	{
		if (g_engine->m_input->WasKeyJustPressed(' '))
		{
			g_engine->m_input->HandleKeyReleased(' ');
			StartGame();
			return;
		}

		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC))
		{
			m_gameState = ATTRACT;
			g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
		}
	}
	else if (m_gameState == GAME)
	{
		bool isInventoryOpen = m_player->m_inventorySystem->IsOpen();
		bool isWindowPopupDialogOpen = m_imGuiSystem->m_isWindowPopupDialogEnabled;
		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC) && !m_isImGUIShown && !isInventoryOpen && !isWindowPopupDialogOpen)
		{
			m_gameState = PAUSED_GAME;
			g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);

			if (m_gameState == ATTRACT)
			{
				ShutdownGame();
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render() const
{
	switch (m_gameState)
	{
		case ATTRACT:					Render_AttractState();				break;
		case TERRAIN_GENERATION_MENU:	Render_WorldGenerationMenuState();	break;
		case GAME:						Render_InGameState();				break;
		case PAUSED_GAME:				Render_PauseGameState();			break;
	}
	Render_GameStateUI();
	RenderConsole();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderPlayer() const
{
	if (m_player)
	{
		m_player->Render();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_GameInfoUI() const
{
	if (!m_player)	return;
	if (m_gameState != GAME)	return;
	g_engine->m_renderer->BeginCamera(*m_screenCamera);

	switch (m_mainViewportSpace)
	{
		case VIEWPORT_WORLD:	Render_GameInfoUI_ViewportWorld();		break;
		case VIEWPORT_LOCAL:	Render_GameInfoUI_ViewportLocal();		break;
	}
	g_engine->m_renderer->EndCamera(*m_screenCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_GameInfoUI_ViewportWorld() const
{

	// Player Info -- Top Left
	std::vector<Vertex> playerPositionVerts;
	std::vector<Vertex> playerOrientationVerts;

	std::string playerPosition = "Player Position: " + Stringf("%.3f", m_player->m_position.x) + ", " + Stringf("%.3f", m_player->m_position.y) + ", " + Stringf("%.3f", m_player->m_position.z);
	std::string playerOrientation = "Player Orientation: " + Stringf("%.2f", m_player->m_orientation.m_yawDegrees) + ", " + Stringf("%.2f", m_player->m_orientation.m_pitchDegrees) + ", " + Stringf("%.3f", m_player->m_orientation.m_rollDegrees);
	float textHeight = 10.f;

	Vec2 playerCoordsPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 60.f);
	Vec2 playerOrientationPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 80.f);

	m_bitmapFont->AddVertsForText2D(playerPositionVerts, playerPosition, playerCoordsPosition, textHeight);
	m_bitmapFont->AddVertsForText2D(playerOrientationVerts, playerOrientation, playerOrientationPosition, textHeight);

	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)playerPositionVerts.size(), playerPositionVerts.data());
	g_engine->m_renderer->DrawVertexArray((int)playerOrientationVerts.size(), playerOrientationVerts.data());

	// System Info - Top Right
	std::vector<Vertex> systemInfoVerts;
	std::string systemInfo = "Time: " + Stringf("%.2f", m_gameClock.GetTotalSeconds()) + " FPS: " + Stringf("%.1f", g_engine->m_systemClock.GetFrameRate()) + " Time Scale: " + Stringf("%.1f", m_gameClock.GetIsPaused() ? 0.0 : m_gameClock.GetTimeScale());
	AABB2 systemDebugBox = AABB2(Vec2(m_screenCamera->GetOrthoTopRight().x - 400.f, m_screenCamera->GetOrthoTopRight().y - 40.f), Vec2(m_screenCamera->GetOrthoTopRight().x - 10.f, m_screenCamera->GetOrthoTopRight().y - 10.f));
	m_bitmapFont->AddVertsForTextInBox2D(systemInfoVerts, systemInfo, systemDebugBox, textHeight);

	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)systemInfoVerts.size(), systemInfoVerts.data());

	// Player block selection
	if (!m_player->m_selectedBlock)		return;

	std::vector<Vertex> blockInteractonVerts;
	std::string blockInteractonText = "[LMB] = Dig | [RMB] = Use ";
	std::string currentBlockText;
	Vec2 blockInteractonTextPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 20.f);
	if (m_player->m_selectedBlock->m_blockID == GLOWSTONE)
	{
		currentBlockText = "Glowstone";
	}
	else if (m_player->m_selectedBlock->m_blockID == COBBLESTONE)
	{
		currentBlockText = "Cobblestone";
	}
	else if (m_player->m_selectedBlock->m_blockID == CHISELED_STONE_BRICKS)
	{
		currentBlockText = "Chiseled Brick";
	}
	m_bitmapFont->AddVertsForText2D(blockInteractonVerts, blockInteractonText + currentBlockText, blockInteractonTextPosition, textHeight);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)blockInteractonVerts.size(), blockInteractonVerts.data());

	// List of blocks to select for player
	if (m_player->m_availableBlocks.empty())	return;

	std::vector<Vertex> availableBlocksVerts;
	std::string availableBlocksText = "[1] = Glowstone | [2] = Cobblestone | [3] = Chiseled Brick";
	Vec2 availableBlocksPosition = Vec2(m_screenCamera->GetOrthoTopRight().x * 0.25f, m_screenCamera->GetOrthoTopRight().y - 20.f);
	m_bitmapFont->AddVertsForText2D(availableBlocksVerts, availableBlocksText, availableBlocksPosition, textHeight);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)availableBlocksVerts.size(), availableBlocksVerts.data());


	g_engine->m_renderer->BindTexture(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_GameInfoUI_ViewportLocal() const
{
	if (!m_editorSystem)		return;
	if (!m_editorSystem->m_selectionEditor)	return;

	std::vector<Vertex> localCameraPositionVerts;
	std::vector<Vertex> localCameraOrientationVerts;

	Vec3 localPosition = m_editorSystem->m_selectionEditor->GetUserSelectionCameraPosition();
	EulerAngles localOrientation = m_editorSystem->m_selectionEditor->GetUserSelectionCameraOrientation();

	std::string localCameraPositionText = "Player Position: " + Stringf("%.2f", localPosition.x) + ", " + Stringf("%.2f", localPosition.y) + ", " + Stringf("%.3f", localPosition.z);
	std::string localCameraOrientationText = "Player Orientation: " + Stringf("%.2f", localOrientation.m_yawDegrees) + ", " + Stringf("%.2f", localOrientation.m_pitchDegrees) + ", " + Stringf("%.3f", localOrientation.m_rollDegrees);
	float textHeight = 10.f;

	Vec2 playerCoordsPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 60.f);
	Vec2 playerOrientationPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 80.f);

	m_bitmapFont->AddVertsForText2D(localCameraPositionVerts, localCameraPositionText, playerCoordsPosition, textHeight);
	m_bitmapFont->AddVertsForText2D(localCameraOrientationVerts, localCameraOrientationText, playerOrientationPosition, textHeight);

	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)localCameraPositionVerts.size(), localCameraPositionVerts.data());
	g_engine->m_renderer->DrawVertexArray((int)localCameraOrientationVerts.size(), localCameraOrientationVerts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderGrid() const
{
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)m_gridVerts.size(), m_gridVerts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderConsole() const
{
	if (g_engine->m_console->GetMode() != OPEN_FULL)	return;

	ImGUISystem* imGuiSystem = m_imGuiSystem;
	Camera consoleCamera = *m_screenCamera;
	AABB2 screenBounds(Vec2::ZERO, m_screenCamera->GetOrthoTopRight());
	if (m_isImGUIShown && imGuiSystem)
	{
		AABB2 viewport = imGuiSystem->GetMainViewport();
		ImVec2 displaySize = ImGui::GetIO().DisplaySize;
		float width = (viewport.m_maxs.x - viewport.m_mins.x) * displaySize.x;
		float height = (viewport.m_maxs.y - viewport.m_mins.y) * displaySize.y;
		if (width <= 0.f || height <= 0.f) return;

		screenBounds.m_maxs.x = screenBounds.m_maxs.y * width / height;
		consoleCamera.SetOrthoView(screenBounds.m_mins, screenBounds.m_maxs);
		consoleCamera.SetViewport(viewport);
	}

	g_engine->m_renderer->BeginCamera(consoleCamera);
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::DISABLED);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_NONE);
	g_engine->m_console->Render(screenBounds);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->EndCamera(consoleCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_AttractState() const
{
	g_engine->m_renderer->BeginCamera(*m_screenCamera);

	BlendMode prevBlend = g_engine->m_renderer->m_desiredBlendMode;
	DepthMode prevDepth = g_engine->m_renderer->m_desiredDepthMode;

	if (m_gameState != ATTRACT)		return;

	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->m_desiredDepthMode = DepthMode::DISABLED;
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);

	std::vector<Vertex> textVerts;
	AddVertsForTextTriangles2D(textVerts, "SimpleMiner attract screen", (Vec2(10.f, 10.f)), 50.f, Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());

	g_engine->m_renderer->SetBlendMode(prevBlend);
	g_engine->m_renderer->m_desiredDepthMode = prevDepth;

	g_engine->m_renderer->EndCamera(*m_screenCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_WorldGenerationMenuState() const
{
	g_engine->m_renderer->BeginCamera(*m_screenCamera);
	std::vector<Vertex> verts;
	std::string worldGenerationTypeText;
	float fontSize = m_screenCamera->GetOrthoTopRight().y * 0.05f;

	Vec2 textPosition = Vec2(m_screenCamera->GetOrthoTopRight().x * 0.1f, m_screenCamera->GetOrthoTopRight().y * 0.5f);

	switch (m_worldGenerationType)
	{
		case WORLD_ALPHA:			worldGenerationTypeText = "Alpha";		break;
		case WORLD_SUPERFLAT:		worldGenerationTypeText = "Superflat";	break;
		case WORLD_DEFAULT:			worldGenerationTypeText = "Default";	break;
		case WORLD_AETHER:			worldGenerationTypeText = "Aether";		break;
	}
	std::string worldGenerationRawText = "World Generation Type: " + worldGenerationTypeText;
	Vec2 controlsPosition = textPosition - Vec2(0.f, fontSize * 2.f);
	m_bitmapFont->AddVertsForText2D(verts, "A / D: Change preset    Space: Start world", controlsPosition, fontSize * 0.5f);

	m_bitmapFont->AddVertsForText2D(verts, worldGenerationRawText, textPosition, fontSize);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->EndCamera(*m_screenCamera);

	g_engine->m_renderer->BindTexture(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_InGameState() const
{
	Render_MainViewport();

	if (m_isImGUIShown && m_imGuiSystem)
	{
		AABB2 secondaryViewport = m_imGuiSystem->GetSecondaryViewport();
		if (secondaryViewport.m_maxs.x > secondaryViewport.m_mins.x && secondaryViewport.m_maxs.y > secondaryViewport.m_mins.y)
		{
			g_engine->m_renderer->ClearDepth();
			RenderViewportBackground(secondaryViewport);

			g_engine->m_renderer->ClearDepth();
			Render_SecondaryViewport();
		}
	}

	Render_InGameState_ScreenCameraUI();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_PauseGameState() const
{
	Render_InGameState();
	g_engine->m_renderer->BeginCamera(*m_screenCamera);

	AABB2 cameraDimensions = AABB2(Vec2::ZERO, m_screenCamera->GetOrthoTopRight());
	float pausedTextFontSize = m_screenCamera->GetOrthoTopRight().y * 0.05f;
	float selectionTextFontSize = m_screenCamera->GetOrthoTopRight().y * 0.01f;
	Vec2 pausedTextPosition = Vec2(m_screenCamera->GetOrthoTopRight().x * 0.05f, m_screenCamera->GetOrthoTopRight().y * 0.5f);
	Vec2 selectionTextPosition = Vec2(m_screenCamera->GetOrthoTopRight().x * 0.05f, m_screenCamera->GetOrthoTopRight().y * 0.45f);

	std::vector<Vertex> translucentBackgroundVerts;
	AddVertsForAABB2D(translucentBackgroundVerts, cameraDimensions, Rgba8(0, 0, 0, 63));
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)translucentBackgroundVerts.size(), translucentBackgroundVerts.data());

	std::vector<Vertex> textVerts;
	std::string gamePausedText = "Game Paused";
	std::string pauseOptionsText = "ESC = Back to Game | Enter = Go to Attract Screen";

	m_bitmapFont->AddVertsForText2D(textVerts, gamePausedText, pausedTextPosition, pausedTextFontSize);
	m_bitmapFont->AddVertsForText2D(textVerts, pauseOptionsText, selectionTextPosition, selectionTextFontSize);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());
	g_engine->m_renderer->EndCamera(*m_screenCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_GameStateUI() const
{
	Render_GameInfoUI();
	if (m_canRenderDebugInfo)
	{
		RenderDebugGameInfo();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_InGameState_ScreenCameraUI() const
{
	if (!m_player || g_engine->m_console->GetMode() == OPEN_FULL) return;
	g_engine->m_renderer->BeginCamera(*m_screenCamera);

	float fontSize = 10.f;
	std::vector<Vertex> cameraModeVerts;
	std::string cameraText = std::string("[C] Camera: ") + m_player->GetGameCameraModeName();
	Vec2 cameraTextPosition = Vec2(m_screenCamera->GetOrthoTopRight().x * 0.5f, m_screenCamera->GetOrthoTopRight().y - 40.f);
	m_bitmapFont->AddVertsForText2D(cameraModeVerts, cameraText, cameraTextPosition, fontSize);

	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)cameraModeVerts.size(), cameraModeVerts.data());

	std::vector<Vertex> physicsModeVerts;
	std::string physicsText = std::string("[V] Physics: ") + m_player->GetPhysicsModeName();
	Vec2 physicsTextPosition = Vec2(m_screenCamera->GetOrthoTopRight().x * 0.75f, m_screenCamera->GetOrthoTopRight().y - 40.f);
	m_bitmapFont->AddVertsForText2D(physicsModeVerts, physicsText, physicsTextPosition, fontSize);
	g_engine->m_renderer->DrawVertexArray((int)physicsModeVerts.size(), physicsModeVerts.data());

	g_engine->m_renderer->BindTexture(nullptr);
	
	g_engine->m_renderer->EndCamera(*m_screenCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderBasis() const
{
	// World Basis
	std::vector<Vertex> localArrowVerts;

	Vec3 arrowWorldStart = Vec3::ZERO;
	Vec3 xWorldEnd = Vec3(1.f, 0.f, 0.f);
	Vec3 yWorldEnd = Vec3(0.f, 1.f, 0.f);
	Vec3 zWorldEnd = Vec3(0.f, 0.f, 1.f);
	float worldArrowRadius = 0.05f;
	float originRadius = 0.015f;

	Rgba8 xColor = Rgba8::RED;
	Rgba8 yColor = Rgba8::LIME;
	Rgba8 zColor = Rgba8::BLUE;
	AddVertsForSphere3D(localArrowVerts, arrowWorldStart, originRadius);
	AddVertsForArrow3D(localArrowVerts, arrowWorldStart, xWorldEnd, worldArrowRadius, xColor);
	AddVertsForArrow3D(localArrowVerts, arrowWorldStart, yWorldEnd, worldArrowRadius, yColor);
	AddVertsForArrow3D(localArrowVerts, arrowWorldStart, zWorldEnd, worldArrowRadius, zColor);

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_engine->m_renderer->SetStatesIfChanged();
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->DrawVertexArray((int)localArrowVerts.size(), localArrowVerts.data());

	// Camera Basis
	if (m_player == nullptr)	return;

	std::vector<Vertex> worldArrowVerts;

	Camera const& camera = m_player->GetCamera();

	Vec3 cameraPos = camera.GetPosition();
	Mat44 camToWorld = camera.GetCameraToWorldTransform();

	Vec3 forward = camToWorld.GetIBasis3D().GetNormalized();

	float distance = 0.2f;
	float arrowLength = 0.01f;
	float localArrowRadius = 0.0015f;
	float sphereRadius = localArrowRadius * 0.3f;
	Vec3 localStart = camera.GetPosition() + (forward * distance);

	// world axes, just translated in front of camera
	Vec3 xLocalEnd = localStart + Vec3(arrowLength, 0.f, 0.f);
	Vec3 yLocalEnd = localStart + Vec3(0.f, arrowLength, 0.f);
	Vec3 zLocalEnd = localStart + Vec3(0.f, 0.f, arrowLength);

	AddVertsForArrow3D(worldArrowVerts, localStart, xLocalEnd, localArrowRadius, xColor);
	AddVertsForArrow3D(worldArrowVerts, localStart, yLocalEnd, localArrowRadius, yColor);
	AddVertsForArrow3D(worldArrowVerts, localStart, zLocalEnd, localArrowRadius, zColor);
	AddVertsForSphere3D(worldArrowVerts, localStart, sphereRadius, Rgba8::WHITE);

	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
	g_engine->m_renderer->SetStatesIfChanged();
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->DrawVertexArray((int)worldArrowVerts.size(), worldArrowVerts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderBasisLabels() const
{
	if (!m_bitmapFont) return;

	std::vector<Vertex> textVerts;
	float textHeight = 0.15f;

	// X label
	std::vector<Vertex> labelXVerts;
	m_bitmapFont->AddVertsForText3DAtOriginXForward(labelXVerts, textHeight, "x - forward", Rgba8::RED);
	Mat44 transformXLabel;
	transformXLabel.SetTranslation3D(Vec3(1.15f, 0.f, 0.2f));
	TransformVertexArray3D(labelXVerts, transformXLabel);
	textVerts.insert(textVerts.end(), labelXVerts.begin(), labelXVerts.end());

	// Y label
	std::vector<Vertex> labelYVerts;
	m_bitmapFont->AddVertsForText3DAtOriginXForward(labelYVerts, textHeight, "y - left", Rgba8::LIME);
	Mat44 transformYLabel;
	transformYLabel.AppendZRotation(-90.f);
	transformYLabel.SetTranslation3D(Vec3(.2f, .75f, 0.2f));
	TransformVertexArray3D(labelYVerts, transformYLabel);
	textVerts.insert(textVerts.end(), labelYVerts.begin(), labelYVerts.end());

	// Z label
	std::vector<Vertex> labelZVerts;
	m_bitmapFont->AddVertsForText3DAtOriginXForward(labelZVerts, textHeight, "z - up", Rgba8::BLUE);
	Mat44 transformZLabel;
	transformZLabel.SetTranslation3D(Vec3(0.f, -.2f, 0.75f));
	transformZLabel.AppendYRotation(-90.f);
	transformZLabel.AppendXRotation(-90.f);
	TransformVertexArray3D(labelZVerts, transformZLabel);
	textVerts.insert(textVerts.end(), labelZVerts.begin(), labelZVerts.end());

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());
	g_engine->m_renderer->BindTexture(nullptr);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderDebugGameInfo() const
{
	std::vector<Vertex> verts;
	AABB2 camera = AABB2(Vec2::ZERO, m_screenCamera->GetOrthoTopRight());
	Vec2 textPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 40.f);
	float fontSize = 10.f;

	int numActiveChunks = (int)m_world->m_activeChunks.size();
	int numVertexes = 0;
	int numIndexes = 0;
	int numChunksWithVertexBuffers = 0;
	int numChunksWithIndexBuffers = 0;

	for (std::pair<IntVec2 const, Chunk*> const& chunkPair : m_world->m_activeChunks)
	{
		Chunk* chunk = chunkPair.second;
		if (!chunk)			continue;

		numVertexes += (int)chunk->m_vertexes.size();
		numIndexes += (int)chunk->m_indexes.size();

		if (chunk->m_vertexBuffer)
		{
			numChunksWithVertexBuffers++;
		}

		if (chunk->m_indexBuffer)
		{
			numChunksWithIndexBuffers++;
		}
	}

	std::string text = Stringf("Active: %i | Verts: %i | Indices: %i | VB: %i | IB: %i", numActiveChunks, numVertexes, numIndexes, numChunksWithVertexBuffers, numChunksWithIndexBuffers);
	m_bitmapFont->AddVertsForText2D(verts, text, textPosition, fontSize, Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_MainViewport() const
{
	AABB2 mainViewport = AABB2::ZERO_TO_ONE;
	if (m_isImGUIShown && m_imGuiSystem) mainViewport = m_imGuiSystem->GetMainViewport();

	if (m_mainViewportSpace == VIEWPORT_WORLD)
	{
		RenderWorldViewport(mainViewport);
	}
	else if (m_mainViewportSpace == VIEWPORT_LOCAL)
	{
		RenderLocalViewport(mainViewport);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render_SecondaryViewport() const
{
	if (!m_isImGUIShown)	return;
	if (!m_imGuiSystem)		return;

	AABB2 secondaryViewport = m_imGuiSystem->GetSecondaryViewport();

	if (m_mainViewportSpace == VIEWPORT_WORLD)
	{
		RenderLocalViewport(secondaryViewport);
	}
	else if (m_mainViewportSpace == VIEWPORT_LOCAL)
	{
		RenderWorldViewport(secondaryViewport);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderWorldViewport(AABB2 const& viewport) const
{
	if (!m_player)												return;
	if (!m_world)												return;

	Camera& camera = m_player->GetCamera();
	ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	float viewportWidth = (viewport.m_maxs.x - viewport.m_mins.x) * displaySize.x;
	float viewportHeight = (viewport.m_maxs.y - viewport.m_mins.y) * displaySize.y;
	if (viewportWidth <= 0.f || viewportHeight <= 0.f)			return;
	camera.SetViewport(viewport);
	camera.SetPerspectiveAspect(viewportWidth / viewportHeight);

	g_engine->m_renderer->BeginCamera(camera);

	m_world->Render();
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	RenderPlayer();

	if (m_editorSystem)
	{
		m_editorSystem->Render();

		if (m_editorSystem->m_selectionEditor)
		{
			m_editorSystem->m_selectionEditor->RenderPreviewChanges();
		}
	}
	RenderBasis();
	RenderBasisLabels();

	g_engine->m_renderer->EndCamera(camera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderLocalViewport(AABB2 const& viewport) const
{
	if (!m_editorSystem)	return;

	SelectionEditor* selectionEditor = m_editorSystem->m_selectionEditor;

	if (!selectionEditor)					return;
	if (!selectionEditor->HasSelection())	return;

	selectionEditor->SetSelectionEditorViewport(viewport);
	Camera& camera = selectionEditor->GetCamera();

	g_engine->m_renderer->BeginCamera(camera);
	selectionEditor->Render();
	g_engine->m_renderer->EndCamera(camera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderViewportBackground(AABB2 const& viewport) const
{
	Vec2 screenDimensions = m_screenCamera->GetOrthoTopRight();

	float screenWidth = screenDimensions.x;
	float screenHeight = screenDimensions.y;

	float minX = viewport.m_mins.x * screenWidth;
	float maxX = viewport.m_maxs.x * screenWidth;

	// Viewport Y is top-down.
	// Screen camera Y is bottom-up.
	float minY = screenHeight - (viewport.m_maxs.y * screenHeight);
	float maxY = screenHeight - (viewport.m_mins.y * screenHeight);

	AABB2 backgroundBounds = AABB2(Vec2(minX, minY), Vec2(maxX, maxY));

	std::vector<Vertex> verts;
	AddVertsForAABB2D(verts, backgroundBounds, Rgba8::BLACK);

	g_engine->m_renderer->BeginCamera(*m_screenCamera);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	g_engine->m_renderer->EndCamera(*m_screenCamera);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SetMainViewportSpace(ViewportSpace viewportSpace)
{
	if (viewportSpace == VIEWPORT_LOCAL)
	{
		if (!m_editorSystem)		return;

		SelectionEditor* selectionEditor = m_editorSystem->m_selectionEditor;
		if (!selectionEditor)					return;
		if (!selectionEditor->HasSelection())	return;
	}

	m_mainViewportSpace = viewportSpace;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::DeleteLocalSpace()
{
	if (!m_editorSystem)	return;

	SelectionEditor* selectionEditor = m_editorSystem->m_selectionEditor;
	if (m_editorSystem->m_selectionEditor)
	{
		selectionEditor->ClearSelection();
	}

	if (m_mainViewportSpace == VIEWPORT_LOCAL)
	{
		m_mainViewportSpace = VIEWPORT_WORLD;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::SetImGUIShown(bool isImGUIShown)
{
	if (m_isImGUIShown == isImGUIShown)	return;
	m_isImGUIShown = isImGUIShown;
	if (m_player) m_player->UpdateWithoutInput(0.f);

	if (m_isImGUIShown)
	{
		g_engine->m_input->SetCursorMode(CursorMode::POINTER);
	}
	else
	{
		// Release ImGui keyboard focus.
		ImGui::SetWindowFocus(nullptr);

		IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
		IntVec2 center = IntVec2(dimensions.x / 2, dimensions.y / 2);
		InputSystem::Cursor_SetCursorClientPosition((HWND)g_engine->m_window->GetHwnd(), center);
		g_engine->m_input->SetCursorMode(CursorMode::FPS);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BitmapFont* Game::GetBitmapFont() const
{
	return m_bitmapFont;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Game::CanPauseGameByEscape() const
{
	if (m_isImGUIShown)										return false;
	if (m_player->m_inventorySystem->IsOpen())				return false;
	if (m_imGuiSystem->m_isWindowPopupDialogEnabled)		return false;

	return true;
}