#include "Game/Game.hpp"

#include "Game/App.hpp"
#include "Game/Player.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/Vec2.hpp"
#include "Engine/Renderer/BitmapFont.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/SimpleTriangleFont.hpp"

#include "ThirdParty/ImGui/imgui.h"

//--------------------------------------------------------------------------------------------------------------------------------------------------
Game::Game()
	: m_gameClock(Clock::GetSystemClock())
{
	BlockDefinition::InitializeDefinitions("Data/Definitions/BlockSpriteSheet_BlockDefinitions.xml");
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
	InitializeGrid();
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
	AddPlayerToScene();
	AddWorld();
	m_imGuiSystem = new ImGUISystem(this);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::ShutdownGame()
{
	DeleteWorld();
	DeletePlayerFromScene();

	delete m_imGuiSystem;
	m_imGuiSystem = nullptr;
}

//---------------------------------------------------------------------------------------------------------------------------------------------------
void Game::InitializeGrid()
{
	const Rgba8 majorGridXColor = Rgba8::LIME;
	const Rgba8 majorGridYColor = Rgba8::RED;
	const Rgba8 minorGridColor = Rgba8::GRAY;

	const int MAX_GRID_COUNT = 100;

	for (int gridIndex = 0; gridIndex < MAX_GRID_COUNT; gridIndex++)
	{
		AddVertsForAABB3D(m_gridVerts, AABB3(-50.f, -50.01f + gridIndex, -0.005f, 50.f, -49.99f + gridIndex, 0.005f), Rgba8::GRAY);
		AddVertsForAABB3D(m_gridVerts, AABB3(-50.01f + gridIndex, -50.0f, -0.005f, -49.99f + gridIndex, 50.f, 0.005f), Rgba8::GRAY);
	}

	for (int x = 0; x < 105; x += 5)
	{
		if (x == 50)
		{
			AddVertsForAABB3D(m_gridVerts, AABB3(-50.05f + x, -50.f, -0.05f, -49.95f + x, 50.f, 0.05f), Rgba8::LIME);
		}
		else
		{
			AddVertsForAABB3D(m_gridVerts, AABB3(-50.05f + x, -50.f, -0.05f, -49.97f + x, 50.f, 0.05f), Rgba8::GREEN);
		}
	}

	// X axis
	for (int y = 0; y < 105; y += 5)
	{
		if (y == 50)
		{
			AddVertsForAABB3D(m_gridVerts, AABB3(-50.f, -50.05f + y, -0.05f, 50.f, -49.95f + y, 0.05f), Rgba8::RED);
		}
		else
		{
			AddVertsForAABB3D(m_gridVerts, AABB3(-50.f, -50.05f + y, -0.05f, 50.f, -49.95f + y, 0.05f), Rgba8::DARK_RED);
		}
	}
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
	if (m_gameState == GAME)
	{
		Update_InGameState(deltaSeconds);
	}
	else if (m_gameState == ATTRACT)
	{
		Update_AttractState(deltaSeconds);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_InGameState(float deltaSeconds)
{
	if (!m_player)	return;
	
	if (m_canToggleImGUI)
	{
		g_engine->m_input->SetCursorMode(CursorMode::POINTER);
		m_imGuiSystem->Update(deltaSeconds);
	}
	else
	{
		g_engine->m_input->SetCursorMode(CursorMode::FPS);
		m_player->Update(deltaSeconds);
		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F7))
		{
			RegenerateWorld();
		}
	}

	if (m_world)	m_world->Update(deltaSeconds);

	Update_DebugKeyboard(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_AttractState(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Update_DebugKeyboard(float deltaSeconds)
{
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F1))	m_canToggleImGUI = !m_canToggleImGUI;
	if (m_canToggleImGUI == false)
	{
		// TODO: Set client cursor to Center on this frame (no snapped movement)
		/*
		IntVec2 dimensions = g_engine->m_window->GetClientDimensions();
		IntVec2 center(dimensions.x / 2, dimensions.y / 2);
		CursorState cursorState = g_engine->m_input->m_cursorState);

		cursorState.m_cursorClientDelta = cursorState.m_cursorClientCurrentPosition - center;
		HWND hwnd = (HWND)g_engine->m_window->GetHwnd();


		g_engine->m_window->Cursor_SetCursorClientPosition(hwnd, center);
		*/
	}

	UNUSED(deltaSeconds);
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_F2))	m_canRenderDebugChunkInfo = !m_canRenderDebugChunkInfo;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RegenerateWorld()
{
	delete m_world;
	m_world = nullptr;

	m_world = new World(this, m_player);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::UpdateGameStateFromKeyboard()
{
	if (m_gameState == ATTRACT)
	{
		if (g_engine->m_input->WasKeyJustPressed(' '))
		{
			m_gameState = GAME;
			g_engine->m_input->HandleKeyReleased(' ');
			StartGame();
			FireEvent("DebugRenderToggle");
			return;
		}
	}
	else if (m_gameState == GAME)
	{
		if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC))
		{
			m_gameState = ATTRACT;
			g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
			ShutdownGame();
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::CreateDebugObjectFromKeyboard()
{
	// Spawn a line from the player along their forward direction 20 units in length. 
	// Duration 10 seconds, radius 0.0625, draw in x-ray mode, color yellow.
	if (g_engine->m_input->WasKeyJustPressed('1'))
	{
		Vec3 playerPositionStart = m_player->m_position;
		Vec3 forward = m_player->GetForward();
		float length = 20.f;
		Vec3 playerPositionEnd = playerPositionStart + (forward * length);
		float radius = 0.0625f;
		float duration = 10.f;
		DebugRenderMode renderMode = DebugRenderMode::X_RAY;
		Rgba8 startColor = Rgba8::YELLOW;
		Rgba8 endColor = Rgba8::YELLOW;
		DebugAddWorldCylinder(playerPositionStart, playerPositionEnd, radius, duration, startColor, endColor, renderMode);
	}

	// Spawn a sphere directly below the player position on the world XY-plane at Z=0. 
	// Duration 60 seconds, draw with depth, color RGB values 150, 75, 0.
	if (g_engine->m_input->IsKeyDown('2'))
	{
		Vec3 playerPositionStart = m_player->m_position;
		Vec3 spherePosition = Vec3(playerPositionStart.x, playerPositionStart.y, 0.f);
		float radius = 1.f;
		float duration = 60.f;
		Rgba8 startColor = Rgba8(150, 75, 0, 255);
		Rgba8 endColor = Rgba8(150, 75, 0, 255);
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		DebugAddWorldSphere(spherePosition, radius, duration, startColor, endColor, renderMode);
	}

	// Spawn a wireframe sphere 2 units in front of the player. 
	// Duration 5 seconds, radius 1, draw with depth, color transitions from green to red.
	if (g_engine->m_input->WasKeyJustPressed('3'))
	{
		Vec3 playerPositionStart = m_player->m_position;
		Vec3 offset = m_player->GetForward() * 2.f;
		Vec3 spherePosition = playerPositionStart + offset;
		float duration = 5.f;
		float radius = 1.f;
		Rgba8 startColor = Rgba8::GREEN;
		Rgba8 endColor = Rgba8::RED;
		DebugAddWorldWireSphere(spherePosition, radius, duration, startColor, endColor);
	}
	
	// Spawn a basis using the player current model matrix. 
	// Duration 20 seconds, draw with depth, color white.
	if (g_engine->m_input->WasKeyJustPressed('4'))
	{
		float duration = 20.f;
		Rgba8 color = Rgba8::WHITE;
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		Mat44 transform = m_player->GetCamera().GetCameraToWorldTransform();
		DebugAddWorldBasis(transform, duration, renderMode);
	}

	// Spawn a full opposing billboarded 3D text showing the player position and orientation. 
	// Duration 10 seconds, height 0.125, draw with depth, color transitions from white to red.
	if (g_engine->m_input->WasKeyJustPressed('5'))
	{
		std::string billboardText = "Position: " + Stringf("%.1f", m_player->m_position.x) + ", " + Stringf("%.1f", m_player->m_position.y) + ", " + Stringf("%.1f", m_player->m_position.z)
			+ "   Orientation: " + Stringf("%.1f", m_player->m_orientation.m_yawDegrees) + ", " + Stringf("%.1f", m_player->m_orientation.m_pitchDegrees) + ", " + Stringf("%.1f", m_player->m_orientation.m_rollDegrees);

		Vec3 origin = m_player->m_position + m_player->GetForward() * 0.75f;
		float textHeight = 0.125f;
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		Vec2 alignment = Vec2(0.5f, 0.5f);
		float duration = 10.f;
		Rgba8 startColor = Rgba8::WHITE;
		Rgba8 endColor = Rgba8::RED;
		DebugAddWorldBillboardText(billboardText, origin, textHeight, alignment, duration, startColor, endColor, renderMode);
	}

	// Spawn a wireframe cylinder at the player position. 
	// Duration 10 seconds, radius 0.5, height 1, draw with depth, color transitions from white to red.
	if (g_engine->m_input->WasKeyJustPressed('6'))
	{
		Vec3 playerPositionStart = m_player->m_position;
		float radius = 0.5f;
		float duration = 10.f;
		DebugRenderMode renderMode = DebugRenderMode::USE_DEPTH;
		Rgba8 startColor = Rgba8::WHITE;
		Rgba8 endColor = Rgba8::RED;

		DebugAddWorldWireCylinder(playerPositionStart, playerPositionStart + Vec3(0.f, 0.f, 1.f), radius, duration, startColor, endColor, renderMode);
	}

	// Add a screen message with the current camera orientation. Duration 5 seconds.
	if (g_engine->m_input->WasKeyJustPressed('7'))
	{
		std::string text = "Test";
		float textHeight = 20.f;
		float duration = 5.f;
		Rgba8 startColor = Rgba8::WHITE;
		Rgba8 endColor = Rgba8::RED;
		Vec2 alignment = Vec2(0.5f, 0.5f);

		Vec2 boxMins = Vec2(50.f, 50.f);
		Vec2 boxMaxs = Vec2(400.f, 100.f);
		AABB2 box = AABB2(boxMins, boxMaxs);
		DebugAddScreenText(text, box, textHeight, alignment, duration, startColor, endColor);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::Render() const
{
	if (m_gameState == ATTRACT)
	{
		g_engine->m_renderer->BeginCamera(*m_screenCamera);
		RenderAttractMode();
		g_engine->m_renderer->EndCamera(*m_screenCamera);
	}

	else if (m_gameState == GAME)
	{
		if (m_player)
		{
			g_engine->m_renderer->BeginCamera(m_player->GetCamera());
			
			RenderPlayer();
			m_world->Render();
			RenderBasis();
			RenderBasisLabels();
			// RenderGrid();
			
			g_engine->m_renderer->EndCamera(m_player->GetCamera());
		}
	}

	RenderDebugScreens();

	g_engine->m_renderer->BeginCamera(*m_screenCamera);
	RenderUI();
	if (m_canRenderDebugChunkInfo && m_gameState == GAME)
	{
		RenderDebugChunkInfo();
	}
	RenderConsole();
	g_engine->m_renderer->EndCamera(*m_screenCamera);	
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderImGui() const
{
	ImGui::Begin("Game Debug");

	ImGui::Text("ImGui Interaction Test");
	ImGui::Separator();

	ImGuiIO& io = ImGui::GetIO();

	ImGui::Text("Mouse Pos: %.1f, %.1f", io.MousePos.x, io.MousePos.y);
	ImGui::Text("WantCaptureMouse: %s", io.WantCaptureMouse ? "true" : "false");
	ImGui::Text("WantCaptureKeyboard: %s", io.WantCaptureKeyboard ? "true" : "false");
	ImGui::Text("Mouse Down Left: %s", io.MouseDown[0] ? "true" : "false");

	static bool testCheckbox = false;
	static float testFloat = 0.5f;

	ImGui::Separator();
	ImGui::Checkbox("Test Checkbox", &testCheckbox);
	ImGui::SliderFloat("Test Slider", &testFloat, 0.0f, 1.0f);

	if (ImGui::Button("Toggle Demo Window"))
	{
		g_engine->m_imgui->ToggleDemoWindow();
	}

	ImGui::End();

	g_engine->m_imgui->RenderDemoWindow();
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
void Game::RenderUI() const
{
	if (m_player && m_gameState == GAME)
	{
		// Player Info -- Top Left
		std::vector<Vertex> playerPositionVerts;
		std::vector<Vertex> playerOrientationVerts;
		std::string playerPosition = "Player Position: " + Stringf("%.2f", m_player->m_position.x) + ", " + Stringf("%.2f", m_player->m_position.y) + ", " + Stringf("%.3f", m_player->m_position.z);
		std::string playerOrientation = "Player Orientation: " + Stringf("%.2f", m_player->m_orientation.m_yawDegrees) + ", " + Stringf("%.2f", m_player->m_orientation.m_pitchDegrees) + ", " + Stringf("%.3f", m_player->m_orientation.m_rollDegrees);
		float textHeight = 10.f;

		Vec2 playerCoordsPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 40.f);
		Vec2 playerOrientationPosition = Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 60.f);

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

		g_engine->m_renderer->BindTexture(nullptr);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderDebugScreens() const
{
	if (m_gameState == GAME)
	{
		DebugRenderWorld(m_player->GetCamera());
		DebugRenderScreen(*m_screenCamera);
	}

	g_engine->m_renderer->SetBlendMode(BlendMode::OPAQUE);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);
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
	if (g_engine->m_console->GetMode() == OPEN_FULL)
	{
		AABB2 screenBounds(Vec2(0.f, 0.f), Vec2(SCREEN_SIZE_X, SCREEN_SIZE_Y));
		g_engine->m_console->Render(screenBounds);
		g_engine->m_renderer->BindTexture(nullptr);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Game::RenderAttractMode() const
{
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
void Game::RenderDebugChunkInfo() const
{
	std::vector<Vertex> verts;
	AABB2 camera		= AABB2(Vec2::ZERO, m_screenCamera->GetOrthoTopRight());
	Vec2 textPosition	= Vec2(10.f, m_screenCamera->GetOrthoTopRight().y - 20.f);
	float fontSize		= 10.f;
	int numActiveChunks = (int)m_world->m_activeChunks.size();
	int numVertexes		= 0;
	int numIndexes		= 0;

	for (Chunk* chunk : m_world->m_activeChunks)
	{
		numVertexes += (int)chunk->m_vertexes.size();
		numIndexes += (int)chunk->m_indexes.size();
	}

	std::string text = Stringf("Active chunks: %i, Num Vertexes: %i, Num Indexes: %i", numActiveChunks, numVertexes, numIndexes);

	m_bitmapFont->AddVertsForText2D(verts, text, textPosition, fontSize, Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(&m_bitmapFont->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
}
