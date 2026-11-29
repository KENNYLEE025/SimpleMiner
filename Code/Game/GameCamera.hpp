#pragma once

#include "Engine/Renderer/Camera.hpp"

//-------------------------------------------------------------------------
enum GameCameraMode
{
	FIRST_PERSON,
	OVER_SHOULDER,
	SPECTATOR,
	SPECTATOR_XY,
	INDEPENDENT,
	NUM_GAME_CAMERA_MODES
};

//-------------------------------------------------------------------------
class GameCamera : public Camera
{
public:
	void				CycleMode(EulerAngles const& entityOrientation);
	void				UpdateView(Vec3 const& eyePosition, EulerAngles const& entityOrientation);
	void				MoveSpectator(float forwardDistance, float rightDistance, float upDistance = 0.f);

	bool				IsSpectatorMode() const;
	GameCameraMode		GetMode() const;
	char const*			GetModeName() const;
	EulerAngles&		GetDetachedOrientation();

private:
	GameCameraMode		m_cameraMode = FIRST_PERSON;
	Vec3				m_detachedPosition = Vec3::ZERO;
	EulerAngles			m_detachedOrientation;
};
