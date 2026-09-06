#pragma once

#include "Game/Game.hpp"
#include "Game/BlockRaycastResult.hpp"
#include "Engine/Renderer/Camera.hpp"

//-------------------------------------------------------------------------
static float const MOVE_SPEED = 4.f;
static float const SPEED_FACTOR = 100.f;		//TODO CHANGE TO 20
static float const MOUSE_DEGREES_PER_DELTA = 0.075f;
static float const ROLL_DEGREES_PER_SECOND = 90.f;
static float const MIN_PITCH_DEGREES = -85.f;
static float const MAX_PITCH_DEGREES = 85.f;
static float const MIN_ROLL_DEGREES = -45.f;
static float const MAX_ROLL_DEGREES = 45.f;

class Game;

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

	void InitializeDefaultPlayerProperties();
	void InitializeHotbar();

	void Update(float deltaSeconds);
	void Update_BlockSelection();
	void Update_LookAtBlock();

	void Render() const;

	Camera& GetCamera();
	Camera const& GetCamera() const;

	Vec3 GetForward() const;

	void Update_SpectatorMode();
	
private:
	void ApplyPlayerCameraMovementViaInput(float deltaSeconds);

	void Update_PlayerCameraMovementInputXY(float deltaSeconds);
	void Update_PlayerCameraMovementInputXYZ(float deltaSeconds);
	void Update_PlayerRotation();

	bool IsSpeedActivated() const;

public:
	Game*						m_game;
	std::vector<Block*>			m_availableBlocks;
	Block*						m_selectedBlock = nullptr;
	
	Camera						m_camera;
	SpectatorMode				m_spectatorMode = FREECAM_XYZ;
	
	Vec3						m_position;
	EulerAngles					m_orientation;

	float						m_lookAtBlockRange = 4.f;

	BlockRaycastResult			m_blockRaycastResult;
};