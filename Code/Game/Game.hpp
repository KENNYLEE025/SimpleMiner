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
enum GameStates
{
	ATTRACT,
	TERRAIN_GENERATION_MENU,
	GAME,
	NUM_STATES
};

//-----------------------------------------------------------------------------------------------
class App;
class Entity;
class ImGuiSystem;
class EditorSystem;
class Player;
class World;

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum WorldGenerationType
{
	WORLD_DEFAULT,
	WORLD_SUPERFLAT
};

//-----------------------------------------------------------------------------------------------
class Game
{
public:
	Game();
	~Game();

	void			Startup();
	void			Shutdown();

	void			StartGame();
	void			ShutdownGame();

	void			InitializeGrid();
	void			RegenerateWorld();

	void			AddPlayerToScene();
	void			DeletePlayerFromScene();

	void			AddWorld();
	void			DeleteWorld();
	void			ChangeWorldGenerationPreset();

	void			AddTextToConsole();
	
	void			Update();
	void			Update_AttractState(float deltaSeconds);
	void			Update_WorldGenerationMenuState(float deltaSeconds);
	void			Update_InGameState(float deltaSeconds);
	void			Update_DebugKeyboard(float deltaSeconds);
	void			UpdateGameStateFromKeyboard();

	void			Render() const;
	void			Render_AttractState() const;
	void			Render_WorldGenerationMenuState() const;
	void			Render_InGameState() const;
	void			RenderUI() const;
	void			RenderGrid() const;
	void			RenderPlayer() const;
	void			RenderConsole() const;
	void			RenderBasis() const;
	void			RenderBasisLabels() const;
	void			RenderDebugChunkInfo() const;

public:
	/// Make sure to check what class this project is for; SD3 and MT2 go in parallel
	bool					m_isThesis											= false;

public:
	GameStates				m_gameState											= ATTRACT;
	Player*					m_player											= nullptr;

	Camera*					m_playerViewCamera									= nullptr;
	Camera*					m_screenCamera										= nullptr;

	World*					m_world												= nullptr;

	Clock					m_gameClock;

	bool					m_canRenderDebugChunkInfo = false;

	bool					m_canToggleImGUI = false;

	ImGUISystem*			m_imGuiSystem = nullptr;
	EditorSystem*			m_editorSystem = nullptr;

	WorldGenerationType		m_worldGenerationType = WORLD_DEFAULT;

protected:
	std::vector<Vertex>		m_gridVerts;
	std::vector<Vertex>		m_worldArrowBasisVerts;
	std::vector<Vertex>		m_cameraArrowBasisVerts;

	BitmapFont*				m_bitmapFont = nullptr;

private:
	void			StartupCameras();
	void			ShutdownCameras();
};