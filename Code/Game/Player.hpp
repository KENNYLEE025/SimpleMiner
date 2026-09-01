#pragma once

#include "Game/Game.hpp"
#include "Engine/Renderer/Camera.hpp"

//-------------------------------------------------------------------------
enum SpectatorMode
{
	FREECAM_XYZ,
	FREECAM_XY
};

//-------------------------------------------------------------------------
class Player
{
public:
	Player(Game* owner);
	~Player();

	void Update(float deltaSeconds);
	void Render() const;

	Camera& GetCamera();
	Camera const& GetCamera() const;

	Vec3 GetForward() const;
	
private:
	void ApplyCameraMovementViaInput(float deltaSeconds);

public:
	Game* m_game;
	
	Camera m_camera;
	Vec3 m_position;
	EulerAngles m_orientation;
	SpectatorMode m_spectatorMode = FREECAM_XYZ;
};