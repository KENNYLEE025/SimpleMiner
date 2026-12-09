#include "Game/App.hpp"

#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/Time.hpp"
#include "Engine/Input/InputSystem.hpp"
#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "ThirdParty/ImGui/imgui.h"

#include <vector>
#include <string>

//-------------------------------------------------------------------------
App*					g_app = nullptr;
RandomNumberGenerator*	g_rng = new RandomNumberGenerator;
bool					g_debugDraw = false;

//-------------------------------------------------------------------------
App::App()
{
	EngineConfig config;
	config.m_windowConfig.m_clientAspect = 2.f;
	config.m_windowConfig.m_windowTitle = "Simple Miner";
	config.m_windowConfig.m_isFullscreen = true;

	config.m_renderConfig.m_renderType = RenderingType::DIRECTX11;
	config.m_imguiConfig.m_isEnabled = true;

	config.m_jobSystemConfig.m_isEnabled = true;

	g_app = this;
	g_engine = new Engine(config);
	m_game = new Game();

	SubscribeEventCallbackFunction("quit", App::OnEventQuit);
	AddTextToDevConsole();

	g_engine->m_input->m_cursorState.m_cursorMode = CursorMode::FPS;
	TestNewFunction();
}

//-------------------------------------------------------------------------
App::~App()
{
	delete m_game;
	m_game = nullptr;

	delete g_engine;
	g_engine = nullptr;
}

//-------------------------------------------------------------------------
void App::AddTextToDevConsole()
{
	Rgba8 headerColor = g_engine->m_console->COLOR_INFO_MINOR;
	Rgba8 commandLineColor = g_engine->m_console->COLOR_INFO_MAJOR;
	g_engine->m_console->AddLine("Type help for a list of commands", headerColor);
	g_engine->m_console->AddLine("Mouse x:        Right stick x-axis:	Yaw", commandLineColor);
	g_engine->m_console->AddLine("Mouse y:        Right stick y-axis:	Pitch", commandLineColor);
	g_engine->m_console->AddLine("LMB:            Digs a block", commandLineColor);
	g_engine->m_console->AddLine("RMB:            Places a block", commandLineColor);
	g_engine->m_console->AddLine("A / D:          Move left or right, relative to player orientation", commandLineColor);
	g_engine->m_console->AddLine("W / S:          Move forward or back, relative to player orientation", commandLineColor);
	g_engine->m_console->AddLine("SPACE / SHIFT:  Move down or up, relative to the world", commandLineColor);
	g_engine->m_console->AddLine("LEFT CONTROL:   Increase speed by a factor of 10 while held", commandLineColor);
	g_engine->m_console->AddLine("F2:             Toggle Debug Render Chunk and Info", commandLineColor);
	g_engine->m_console->AddLine("F8:             Regenerate World", commandLineColor);
	g_engine->m_console->AddLine("1:              Select glowstone", commandLineColor);
	g_engine->m_console->AddLine("2:              Select cobblestone", commandLineColor);
	g_engine->m_console->AddLine("3:              Select chiseled brick", commandLineColor);
	g_engine->m_console->AddLine("C:              Cycle game camera mode", commandLineColor);
	g_engine->m_console->AddLine("V:              Cycle player physics mode", commandLineColor);
	g_engine->m_console->AddLine("Y:              Accelerate world time while held", commandLineColor);
	g_engine->m_console->AddLine("SPACE:          Start Game", commandLineColor);
	g_engine->m_console->AddLine("ESC:            Go to Attract Screen / Quit Game", commandLineColor);

	EventArgs args;
	g_engine->m_events->FireEvent("help", args);
}

//-------------------------------------------------------------------------
bool App::OnEventQuit(EventArgs& args)
{
	UNUSED(args);
	if (g_app != nullptr)
	{
		g_app->SetIsQuitting();
	}
	return true;
}

//-------------------------------------------------------------------------
void App::SetIsQuitting()
{
	m_isQuitting = true;
}

//-------------------------------------------------------------------------
void App::RunFrame()
{
	float timeNow = (float)GetCurrentTimeSeconds();
	float deltaSeconds = timeNow - m_timeLastFrame;
	deltaSeconds = GetClamped(deltaSeconds, timeNow - m_timeLastFrame, 0.1f);
	m_timeLastFrame = timeNow;

	ImGUISystem* imGuiSystem = m_game->m_imGuiSystem;
	if (imGuiSystem) imGuiSystem->Update_UISize();

	g_engine->BeginFrame();
	Update();
	ImGui::GetIO().MouseDrawCursor = m_game->m_isImGUIShown && g_engine->m_input->m_cursorState.m_cursorMode == CursorMode::POINTER;
	Render();
	g_engine->EndFrame();
}

//-------------------------------------------------------------------------
bool App::IsQuitting() const
{
	return m_isQuitting;
}

//-------------------------------------------------------------------------
void App::Update()
{
	if (g_engine->m_console->GetMode() != OPEN_FULL)
	{
		m_game->Update();
		UpdateInputFromKeyboard();
		return;
	}

	Player* player = m_game->m_player;
	if (player && m_game->m_isImGUIShown) player->UpdateWithoutInput(0.f);

	ImGUISystem* imGuiSystem = m_game->m_imGuiSystem;
	if (m_game->m_isImGUIShown && imGuiSystem)
	{
		imGuiSystem->Update(0.f);
	}
}

//-------------------------------------------------------------------------
void App::Render() const
{
	// TODO: REFACTOR THIS
	Rgba8 clearColor = Rgba8::BLACK;

	if (m_game && m_game->m_world && (m_game->m_gameState == GAME || m_game->m_gameState == PAUSED_GAME))
	{
		clearColor = m_game->m_world->GetSkyColor();
	}

	g_engine->m_renderer->ClearScreen(clearColor);

	if (m_game)
	{
		m_game->Render();
	}
}

//-------------------------------------------------------------------------
void App::TestNewFunction()
{
 
}

//-------------------------------------------------------------------------
void App::UpdateInputFromKeyboard()
{
	if (g_engine->m_input->IsKeyDown('T'))
	{
		m_game->m_gameClock.SetTimeScale(0.1);
	}
	else
	{
		m_game->m_gameClock.SetTimeScale(1.0);
	}

	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC) && m_game->m_gameState == ATTRACT)
	{
		FireEvent("quit");
	}
}