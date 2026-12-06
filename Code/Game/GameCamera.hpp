#pragma once

#include "Engine/Renderer/Camera.hpp"

//-------------------------------------------------------------------------
constexpr float OVER_SHOULDER_DISTANCE = 4.f;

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
	void				EnterEditorSpectator(EulerAngles const& entityOrientation);
	void				RestoreGameplayMode();
	void				CycleMode(EulerAngles const& entityOrientation);
	void				UpdateView(Vec3 const& eyePosition, EulerAngles const& entityOrientation);

	bool				IsSpectatorMode() const;
	GameCameraMode		GetMode() const;
	GameCameraMode		GetModeBeforeEditor() const;
	char const*			GetModeName() const;
	Vec3&				GetDetachedPosition();
	EulerAngles&		GetDetachedOrientation();

private:
	GameCameraMode		m_modeBeforeEditor = NUM_GAME_CAMERA_MODES;
	GameCameraMode		m_cameraMode = FIRST_PERSON;
	Vec3				m_detachedPosition = Vec3::ZERO;
	EulerAngles			m_detachedOrientation;
};
