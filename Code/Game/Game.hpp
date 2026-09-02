#pragma once

#include "Game/Chunk.hpp"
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
	GAME,
	NUM_STATES
};

//-----------------------------------------------------------------------------------------------
struct ModelRenderPart
{
	std::string m_materialName;
	std::vector<VertexPCUTBN> m_verts;
	Texture* m_texture = nullptr;
	Rgba8 m_color = Rgba8::WHITE;
};

//-----------------------------------------------------------------------------------------------
class App;
class Entity;
class ImGuiSystem;
class Player;
class World;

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

	void			AddPlayerToScene();
	void			DeletePlayerFromScene();

	void			AddWorld();
	void			DeleteWorld();

	void			Update();
	void			Update_InGameState(float deltaSeconds);
	void			Update_AttractState(float deltaSeconds);
	void			Update_DebugKeyboard(float deltaSeconds);

	void			RegenerateWorld();

	void			Render() const;
	void			RenderImGui() const;

public:
	GameStates		m_gameState = ATTRACT;
	Player*			m_player											= nullptr;

	Camera*			m_playerViewCamera									= nullptr;
	Camera*			m_screenCamera										= nullptr;

	World*			m_world												= nullptr;

	bool			m_tempPauseInput									= false;
	Clock			m_gameClock;

	bool			m_canRenderDebugChunkInfo = false;

	bool			m_isThesis = false;
	bool			m_canToggleImGUI = false;

	ImGUISystem*	m_imGuiSystem = nullptr;

protected:
	void			UpdateGameStateFromKeyboard();
	void			CreateDebugObjectFromKeyboard();

	void			RenderUI() const;
	void			RenderDebugScreens() const;
	void			RenderGrid() const;
	void			RenderPlayer() const;
	void			RenderConsole() const;
	void			RenderAttractMode() const;

	void			RenderBasis() const;
	void			RenderBasisLabels() const;
	void			RenderDebugChunkInfo() const;

protected:
	std::vector<Vertex> m_gridVerts;
	std::vector<Vertex> m_worldArrowBasisVerts;
	std::vector<Vertex> m_cameraArrowBasisVerts;

	BitmapFont*			m_bitmapFont = nullptr;


private:
	void			StartupCameras();
	void			ShutdownCameras();
};