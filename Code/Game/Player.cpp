#include "Game/Player.hpp"

#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Window/Window.hpp"
#include "Engine/Math/MathUtils.hpp"

//-------------------------------------------------------------------------
Player::Player(Game* owner)
	: m_game(owner)
{
	InitializeDefaultPlayerProperties();
	InitializeHotbar();
}

//-------------------------------------------------------------------------
Player::~Player()
{

}

//-------------------------------------------------------------------------
void Player::InitializeDefaultPlayerProperties()
{
	m_position = Vec3(0.f, 0.f, 128.f);
	m_orientation = EulerAngles(-45.f, 30.f, 0.f);

	float const fov = 60.f;
	float zNear = 0.1f;
	float zFar = 1000.f;

	m_camera.SetCameraMode(eMode_Perspective);
	float clientX = (float)g_engine->m_window->GetClientDimensions().x;
	float clientY = (float)g_engine->m_window->GetClientDimensions().y;
	float clientAspect = clientX / clientY;
	m_camera.SetPerspectiveView(clientAspect, fov, zNear, zFar);

	Vec3 iBasis = Vec3(1.f, 0.f, 0.f);
	Vec3 jBasis = Vec3(0.f, 1.f, 0.f);
	Vec3 kBasis = Vec3(0.f, 0.f, 1.f);
	Vec3 tBasis = Vec3(0.f, 0.f, 0.f);

	Mat44 cameraToRender;
	cameraToRender.SetIJKT3D(kBasis, -iBasis, jBasis, tBasis);
	m_camera.SetCameraToRenderTransform(cameraToRender);
	m_camera.SetPositionAndOrientation(m_position, m_orientation);
}

//-------------------------------------------------------------------------
void Player::InitializeHotbar()
{
	m_availableBlocks.push_back(new Block(GLOWSTONE));
	m_availableBlocks.push_back(new Block(COBBLESTONE));
	m_availableBlocks.push_back(new Block(CHISELED_STONE_BRICKS));
}

//-------------------------------------------------------------------------
void Player::Update(float deltaSeconds)
{
	ApplyPlayerCameraMovementViaInput(deltaSeconds);
	Update_SpectatorMode();
	m_camera.SetPositionAndOrientation(m_position, m_orientation);
	Update_LookAtBlock();

}

//-------------------------------------------------------------------------
void Player::Render() const
{
}

//-------------------------------------------------------------------------
void Player::Update_BlockSelection()
{
	if (g_engine->m_input->WasKeyJustPressed('1'))
	{
		m_selectedBlock = m_availableBlocks[0];
	}
	if (g_engine->m_input->WasKeyJustPressed('2'))
	{
		m_selectedBlock = m_availableBlocks[1];
	}
	if (g_engine->m_input->WasKeyJustPressed('3'))
	{
		m_selectedBlock = m_availableBlocks[2];
	}
}

//-------------------------------------------------------------------------
void Player::Update_LookAtBlock()
{
	if (!m_game->m_world)	return;

	Vec3 rayStart = m_camera.GetPosition();
	Vec3 rayForward = GetForward();

	BlockRaycastResult result = m_game->m_world->RaycastVsBlocks(rayStart, rayForward, m_lookAtBlockRange);
}

//-------------------------------------------------------------------------
Camera& Player::GetCamera()
{
	return m_camera;
}

//-------------------------------------------------------------------------
Camera const& Player::GetCamera() const
{
	return m_camera;
}

//-------------------------------------------------------------------------
Vec3 Player::GetForward() const
{
	return m_orientation.GetForwardDir_IFwd_JLeft_KUp();
}

//-------------------------------------------------------------------------
void Player::Update_SpectatorMode()
{
	if (!m_game->m_isThesis && g_engine->m_input->WasKeyJustPressed('C'))
	{
		m_spectatorMode = m_spectatorMode == FREECAM_XY ? FREECAM_XYZ : FREECAM_XY;
	}
	if (m_game->m_isThesis)
	{
		m_spectatorMode = FREECAM_XY;
	}
}

//-------------------------------------------------------------------------
void Player::ApplyPlayerCameraMovementViaInput(float deltaSeconds)
{
	if (m_spectatorMode == FREECAM_XYZ)
	{
		Update_PlayerCameraMovementInputXYZ(deltaSeconds);
	}
	else
	{
		Update_PlayerCameraMovementInputXY(deltaSeconds);
	}
	Update_PlayerRotation();
}

//-------------------------------------------------------------------------
void Player::Update_PlayerCameraMovementInputXY(float deltaSeconds)
{
	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;

	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUp = 0.f;

	if (g_engine->m_input->IsKeyDown('W'))				moveForward += 1.f;
	if (g_engine->m_input->IsKeyDown('S'))				moveForward -= 1.f;
	if (g_engine->m_input->IsKeyDown('D'))				moveRight += 1.f;
	if (g_engine->m_input->IsKeyDown('A'))				moveRight -= 1.f;
	if (g_engine->m_input->IsKeyDown('Q'))				moveUp += 1.f;
	if (g_engine->m_input->IsKeyDown('E'))				moveUp -= 1.f;

	float yawDegrees = m_orientation.m_yawDegrees;
	Vec3 forwardXY = Vec3(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
	Vec3 leftXY = Vec3(-SinDegrees(yawDegrees), CosDegrees(yawDegrees), 0.f);
	Vec3 rightXY = -leftXY;

	Vec3 velocity = (forwardXY * moveForward + rightXY * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * moveUp * movementSpeed;

	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void Player::Update_PlayerCameraMovementInputXYZ(float deltaSeconds)
{
	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUpWorld = 0.f;

	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;
	if (g_engine->m_input->IsKeyDown('W'))	moveForward += 1.f;
	if (g_engine->m_input->IsKeyDown('S'))	moveForward -= 1.f;
	if (g_engine->m_input->IsKeyDown('D'))	moveRight	+= 1.f;
	if (g_engine->m_input->IsKeyDown('A'))	moveRight	-= 1.f;
	if (g_engine->m_input->IsKeyDown('Q'))	moveUpWorld += 1.f;
	if (g_engine->m_input->IsKeyDown('E'))	moveUpWorld -= 1.f;

	Mat44 orientation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * movementSpeed);
	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void Player::Update_PlayerRotation()
{
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	m_orientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	m_orientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	m_orientation.m_pitchDegrees = GetClamped(m_orientation.m_pitchDegrees, MIN_PITCH_DEGREES, MAX_PITCH_DEGREES);

	while (m_orientation.m_yawDegrees >= 360.f)
	{
		m_orientation.m_yawDegrees -= 360.f;
	}
	while (m_orientation.m_yawDegrees <= -360.f)
	{
		m_orientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
bool Player::IsSpeedActivated() const
{
	return g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT);
}