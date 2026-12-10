#pragma once

#include "Game/Chunk.hpp"
#include "Game/EditorSystem.hpp"
#include "Game/GameCommon.hpp"
#include "Game/ImGUISystem.hpp"
#include "Game/World.hpp"
#include "Engine/Core/Clock.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/BitmapFont.hpp"

//-----------------------------------------------------------------------------------------------
class App;
class Entity;
class ImGuiSystem;
class EditorSystem;
class Player;
class World;

//-----------------------------------------------------------------------------------------------
enum GameStates
{
	ATTRACT,
	TERRAIN_GENERATION_MENU,
	PAUSED_GAME,
	GAME,
	NUM_STATES
};

//-----------------------------------------------------------------------------------------------
enum WorldGenerationType
{
	WORLD_ALPHA,
	WORLD_SUPERFLAT,
	WORLD_DEFAULT,
	WORLD_AETHER,
	MAX_WORLD_COUNT = WORLD_AETHER + 1
};

//-----------------------------------------------------------------------------------------------
enum ViewportSpace
{
	VIEWPORT_WORLD,
	VIEWPORT_LOCAL
};

//-----------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();

	void					Startup();
	void					Shutdown();

	void					StartGame();
	void					ShutdownGame();


	void					AddPlayerToScene();
	void					DeletePlayerFromScene();

	void					AddWorld();
	void					RegenerateWorld();
	void					DeleteWorld();
	void					ChangeWorldGenerationPreset(int direction);

	void					Update();
	void					UpdateGameStateFromKeyboard();

	// Game Related State Update Functions
	void					Update_AttractState(float deltaSeconds);
	void					Update_WorldGenerationMenuState(float deltaSeconds);
	void					Update_InGameState(float deltaSeconds);
	void					Update_PauseGameState(float deltaSeconds);

	// Debug Keyboard Helper Functions
	void					Update_DebugKeyboard(float deltaSeconds);

	void					Render() const;

	// Game Related State Render Functions
	void					Render_AttractState() const;
	void					Render_WorldGenerationMenuState() const;
	void					Render_InGameState() const;
	void					Render_PauseGameState() const;

	// Render Helper Functions
	void					Render_GameStateUI() const;
	void					Render_InGameState_ScreenCameraUI() const;
	void					Render_GameInfoUI() const;
	void					Render_GameInfoUI_ViewportWorld() const;
	void					Render_GameInfoUI_ViewportLocal() const;
	void					RenderGrid() const;
	void					RenderPlayer() const;
	void					RenderConsole() const;
	void					RenderBasis() const;
	void					RenderBasisLabels() const;
	void					RenderDebugGameInfo() const;
	void					Render_MainViewport() const;
	void					Render_SecondaryViewport() const;
	void					RenderWorldViewport(AABB2 const& viewport) const;
	void					RenderLocalViewport(AABB2 const& viewport) const;

	void					RenderViewportBackground(AABB2 const& viewport) const;

	void					SetMainViewportSpace(ViewportSpace viewportSpace);
	void					DeleteLocalSpace();
	void					SetImGUIShown(bool isShown);

	BitmapFont*				GetBitmapFont() const;

	bool					CanPauseGameByEscape() const;

public:
	GameStates				m_gameState											= ATTRACT;
	Player*					m_player											= nullptr;
	World*					m_world												= nullptr;

	bool					m_isImGUIShown										= false;

	Camera*					m_playerViewCamera									= nullptr;
	Camera*					m_screenCamera										= nullptr;

	Clock					m_gameClock;

	bool					m_canRenderDebugInfo							 = false;

	// Game's "Engine" related functions
	ImGUISystem*			m_imGuiSystem = nullptr;
	EditorSystem*			m_editorSystem = nullptr;

	WorldGenerationType		m_worldGenerationType = WORLD_DEFAULT;
	ViewportSpace			m_mainViewportSpace = VIEWPORT_WORLD;

protected:
	std::vector<Vertex>		m_gridVerts;
	std::vector<Vertex>		m_worldArrowBasisVerts;
	std::vector<Vertex>		m_cameraArrowBasisVerts;

	BitmapFont*				m_bitmapFont = nullptr;

private:
	void					StartupCameras();
	void					ShutdownCameras();
};