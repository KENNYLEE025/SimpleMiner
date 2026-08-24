#pragma once

#include "Game/GameCommon.hpp"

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
class Player;
class Prop;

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

	void			Update();

	void			Update_GameState();
	void			Update_DebugKeyboard();
	void			Update_CursorState();

	void			Render() const;
	void			RenderImGui() const;

	GameStates		m_gameState = ATTRACT;

public:
	Camera*			m_playerViewCamera									= nullptr;
	Camera*			m_screenCamera										= nullptr;

	Game*			m_game												= nullptr;

	bool			m_tempPauseInput									= false;
	Clock			m_gameClock;

protected:
	void			UpdateGameStateFromKeyboard();
	void			CreateDebugObjectFromKeyboard();

	void			RenderUI() const;
	void			RenderDebugScreens() const;
	void			RenderGrid() const;
	void			RenderPlayer() const;
	void			RenderConsole() const;
	void			RenderAttractMode() const;

	void			RenderBasisLabels() const;

protected:
	Player*				m_player											= nullptr;
	std::vector<Prop*>	m_props;
	std::vector<Vertex> m_gridVerts;

	BitmapFont* m_bitmapFont = nullptr;

	// Obj
	std::vector<VertexPCUTBN> m_objVerts;
	Texture* m_objTexture = nullptr;

	bool m_canToggleGrid = true;
	bool m_canRenderBasis = true;
	bool m_canRenderImGUI = false;

	bool m_canInteractWithImGUI = false;
	bool m_isCursorVisible = false;
private:
	float			m_colorTimer = 0.f;

private:
	void			StartupCameras();
	void			ShutdownCameras();
};