#pragma once

#include "Engine/Math/RandomNumberGenerator.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Renderer/DebugRenderer.hpp"

//-----------------------------------------------------------------------------------------------
class Game;
class App;
class Camera;

//-----------------------------------------------------------------------------------------------
extern App*						g_app;
extern RandomNumberGenerator*	g_rng;

//-----------------------------------------------------------------------------------------------
extern bool						g_debugDraw;

//-----------------------------------------------------------------------------------------------
class App
{
public:
	App();
	~App();

	void	RunFrame();

	void	Update();
	void	Render() const;

	void	SetIsQuitting();
	bool	IsQuitting() const;

	void	TestNewFunction();
	void	UpdateInputFromKeyboard();

	void	AddTextToDevConsole();

public:
	static bool OnEventQuit(EventArgs& args);

public:
	Game*	m_game = nullptr;
	Camera* m_worldCamera = nullptr;


	float	m_timeLastFrame = 0.f;
	float	m_timer = 0.f;

	bool m_isQuitting = false;
};