#include "Game/GameCamera.hpp"

//-------------------------------------------------------------------------
void GameCamera::EnterEditorSpectator(EulerAngles const& entityOrientation)
{
	if (m_modeBeforeEditor != NUM_GAME_CAMERA_MODES) return;

	m_modeBeforeEditor = m_cameraMode;

	m_detachedPosition = GetPosition();
	if (m_cameraMode == FIRST_PERSON || m_cameraMode == OVER_SHOULDER)
	{
		m_detachedOrientation = entityOrientation;
	}
	m_cameraMode = SPECTATOR;
}

//-------------------------------------------------------------------------
void GameCamera::RestoreGameplayMode()
{
	if (m_modeBeforeEditor == NUM_GAME_CAMERA_MODES) return;

	m_cameraMode = m_modeBeforeEditor;
	m_modeBeforeEditor = NUM_GAME_CAMERA_MODES;
}

//-------------------------------------------------------------------------
void GameCamera::CycleMode(EulerAngles const& entityOrientation)
{
	if (m_cameraMode == OVER_SHOULDER)
	{
		m_detachedPosition = GetPosition();
		m_detachedOrientation = entityOrientation;
	}

	int nextMode = ((int)m_cameraMode + 1) % NUM_GAME_CAMERA_MODES;
	m_cameraMode = (GameCameraMode)nextMode;
}

//-------------------------------------------------------------------------
void GameCamera::UpdateView(Vec3 const& eyePosition, EulerAngles const& entityOrientation)
{
	if (IsSpectatorMode() || m_cameraMode == INDEPENDENT)
	{
		SetPositionAndOrientation(m_detachedPosition, m_detachedOrientation);
		return;
	}

	Vec3 cameraPosition = eyePosition;
	if (m_cameraMode == OVER_SHOULDER)
	{
		Vec3 forward = entityOrientation.GetAsMatrix_IFwd_JLeft_KUp().GetIBasis3D();
		cameraPosition = cameraPosition - forward * OVER_SHOULDER_DISTANCE;
	}
	SetPositionAndOrientation(cameraPosition, entityOrientation);
}

//-------------------------------------------------------------------------
bool GameCamera::IsSpectatorMode() const
{
	return m_cameraMode == SPECTATOR || m_cameraMode == SPECTATOR_XY;
}

//-------------------------------------------------------------------------
GameCameraMode GameCamera::GetMode() const
{
	return m_cameraMode;
}

//-------------------------------------------------------------------------
GameCameraMode GameCamera::GetModeBeforeEditor() const
{
	return m_modeBeforeEditor;
}

//-------------------------------------------------------------------------
char const* GameCamera::GetModeName() const
{
	switch (m_cameraMode)
	{
	case FIRST_PERSON:		return "FIRST PERSON";
	case OVER_SHOULDER:		return "OVER SHOULDER";
	case SPECTATOR:			return "SPECTATOR";
	case SPECTATOR_XY:		return "SPECTATOR XY";
	case INDEPENDENT:		return "INDEPENDENT";
	default:				return "UNKNOWN";
	}
}

//-------------------------------------------------------------------------
Vec3& GameCamera::GetDetachedPosition()
{
	return m_detachedPosition;
}

//-------------------------------------------------------------------------
EulerAngles& GameCamera::GetDetachedOrientation()
{
	return m_detachedOrientation;
}