#pragma once

#include "Game/Chunk.hpp"
#include "Game/GameCommon.hpp"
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
	void			InitializeTextures();

	void			AddPlayerToScene();
	void			DeletePlayerFromScene();

	void			AddWorld();
	void			DeleteWorld();

	void			Update();
	void			Update_GameState(float deltaSeconds);
	void			Update_DebugKeyboard(float deltaSeconds);

	void			RegenerateWorld();

	void			Render() const;
	void			RenderImGui() const;

	GameStates		m_gameState = ATTRACT;

public:
	Camera*			m_playerViewCamera									= nullptr;
	Camera*			m_screenCamera										= nullptr;

	World*			m_world												= nullptr;

	bool			m_tempPauseInput									= false;
	Clock			m_gameClock;

	bool			m_canRenderDebugChunkInfo = false;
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
	Player*				m_player											= nullptr;
	std::vector<Vertex> m_gridVerts;
	std::vector<Vertex> m_worldArrowBasisVerts;
	std::vector<Vertex> m_cameraArrowBasisVerts;

	Texture*			m_texture = nullptr;
	SpriteSheet*		m_spriteSheet = nullptr;

	BitmapFont*			m_bitmapFont = nullptr;


private:
	void			StartupCameras();
	void			ShutdownCameras();
};