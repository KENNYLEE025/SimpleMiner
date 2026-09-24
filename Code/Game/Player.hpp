#pragma once

#include "Game/Game.hpp"
#include "Game/BlockIterator.hpp"
#include "Game/BlockRaycastResult.hpp"
#include "Game/InventorySystem.hpp"
#include "Engine/Core/EventSystem.hpp"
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

class BlockIterator;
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
	Player() = default;
	Player(Game* owner);
	~Player();

	void SubscribeFunctions();

	void InitializeDefaultPlayerProperties();
	void InitializeInventorySystem();

	void Update(float deltaSeconds);
	void Update_BlockSelection();
	void Update_LookAtBlock();
	void Update_WorldInteraction();
	void Update_InventoryToggle();

	void Update_OnBlockBreak_Raycast();
	void Update_OnBlockPlace_Raycast();
	void Update_OnBlockBreak_BelowPlayer();
	void Update_OnBlockPlace_BelowPlayer();

	void Update_SpectatorMode();

	void Render() const;

	Camera& GetCamera();
	Camera const& GetCamera() const;

	Vec3 GetForward() const;

	void OnCommand_settint(EventArgs& args);
	void OnCommand_setfov(EventArgs& args);

public:
	static bool Command_settint(EventArgs& args);
	static bool Command_setfov(EventArgs& args);

private:
	void ApplyPlayerCameraMovementViaInput(float deltaSeconds);

	void Update_PlayerCameraMovementInputXY(float deltaSeconds);
	void Update_PlayerCameraMovementInputXYZ(float deltaSeconds);
	void Update_PlayerRotation();

	bool IsSpeedActivated() const;

	BlockIterator GetHighestSolidBlockBelowPlayer() const;

public:
	Game*						m_game;

	InventorySystem*			m_inventorySystem			= nullptr;
	std::vector<Block*>			m_availableBlocks;
	Block*						m_selectedBlock				= nullptr;
	
	Rgba8						m_playerPlacementTint		= Rgba8::WHITE;

	Camera						m_camera;
	SpectatorMode				m_spectatorMode				= FREECAM_XYZ;
	
	Vec3						m_position;
	EulerAngles					m_orientation;

	float						m_lookAtBlockRange			= 10.f;

	BlockRaycastResult			m_blockRaycastResult;

	// Default player perspective view
	float						m_fov						= 60.f;
	float						m_zNear						= 0.1f;
	float						m_zFar						= 1000.f;
};