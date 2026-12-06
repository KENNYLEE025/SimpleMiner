#pragma once

#include "Game/Game.hpp"
#include "Game/Entity.hpp"
#include "Game/BlockRaycastResult.hpp"
#include "Game/InventorySystem.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Game/GameCamera.hpp"

//-------------------------------------------------------------------------
constexpr float MOVE_SPEED = 4.f;
constexpr float SPEED_FACTOR = 100.f;		//TODO CHANGE TO 20
constexpr float MOUSE_DEGREES_PER_DELTA = 0.075f;
constexpr float ROLL_DEGREES_PER_SECOND = 90.f;
constexpr float MIN_PITCH_DEGREES = -89.9f;
constexpr float MAX_PITCH_DEGREES = 89.9f;
constexpr float MIN_ROLL_DEGREES = -45.f;
constexpr float MAX_ROLL_DEGREES = 45.f;

constexpr float NORMAL_BLOCK_RANGE = 10.f;
constexpr float PAINTER_BLOCK_RANGE = 1000.f;

class BlockIterator;
class Game;

struct AABB3;

//-------------------------------------------------------------------------
enum PlayerMode
{
	WAND_MODE,
	BRUSH_MODE,
	SELECTION_MODE,
	NORMAL_MODE
};

//-------------------------------------------------------------------------
class Player : public Entity
{
public:
	Player() = default;
	Player(Game* owner);
	~Player();

	// Subscription Helper Functions
	void SubscribeFunctions();
	void UnsubscribeFunctions();

	// Initialization Helper Functions
	void InitializeDefaultPlayerProperties();
	void InitializeInventorySystem();

	// Update + Helper Functions
	void Update(float deltaSeconds) override;
	void UpdateWithoutInput(float deltaSeconds);
	void Update_BrushState(float deltaSeconds);

	void Update_PlayerMovement_ImGUI(float deltaSeconds);
	void Update_BrushInteraction(BlockRaycastResult const& hit, bool isKeyDown, bool wasKeyJustPressed, bool canPaint);

	// Render + Helper Functions
	void Render() const override;
	void Render_LookAtBlock_Outline() const;
	void Render_BrushPreview() const;
	void Render_DebugHitbox() const;
	void Render_BlockSelectionRaycast() const;

	// Outline Block Functions
	// TODO: Maybe make this a centralized function
	void AddOutlineAABB3VertsForLookAtBlock(std::vector<Vertex>& verts, AABB3 const& block, float const& lineThickness) const;
	void CancelBrushPainting();

	// Block Raycast Result Helper Functions
	BlockRaycastResult RaycastLookAtBlock(Vec3 const& rayDirection, float maxDistance) const;
	BlockRaycastResult RaycastLookAtBlock(AABB2 const& viewport, Vec2 const& pointerPosition, float maxDistance) const;

	// Camera Helper Functions
	void Update_SpectatorFlight(Vec3& position, EulerAngles& orientation, bool isPlanarFlight, float deltaSeconds);
	Vec3 GetViewportRayDirection(Camera const& camera, AABB2 const& viewport, Vec2 const& pointerPosition) const;
	Camera& GetCamera();
	Camera const& GetCamera() const;
	GameCameraMode GetGameCameraMode() const;
	char const* GetGameCameraModeName() const;

	// Player Position Helper Functions
	Vec3 GetForward() const;
	IntVec3 GetPlayerLookAtCoords() const;

	// Collision Helper Functions
	bool IsSolidAtPosition(Vec3 const& position) const override;

	// Physics Helper Functions
	char const* GetPhysicsModeName() const;

	// On Command Functions
	void OnCommand_settint(EventArgs& args);
	void OnCommand_setfov(EventArgs& args);
	void OnCommand_wand(EventArgs& args);
	void OnCommand_clearhotbar(EventArgs& args);
	void OnCommand_teleport(EventArgs& args);
	void OnCommand_nightvision(EventArgs& args);
	void OnCommand_gamerule(EventArgs& args);
	void OnCommand_physicsmode(EventArgs& args);

public:
	static bool Command_settint(EventArgs& args);
	static bool Command_setfov(EventArgs& args);
	static bool Command_wand(EventArgs& args);
	static bool Command_clearhotbar(EventArgs& args);
	static bool Command_teleport(EventArgs& args);
	static bool Command_nightvision(EventArgs& args);
	static bool Command_gamerule(EventArgs& args);
	static bool Command_physicsmode(EventArgs& args);

private:
	void Update_PlayerMovementInput();
	void Update_SpectatorCameraInput(float deltaSeconds);
	void ClearPlayerMovementInput();

	// Movement Updates
	void Update_GameplayMovement(float deltaSeconds, bool canAllowInput);
	void Update_GameplayCamera();
	void Update_PlayerRotation();
	void Update_OrientationFromMouse(EulerAngles& orientation);

	// Gameplay Updates
	void Update_Gameplay();
	void Update_LookAtBlock();
	void Update_WorldInteraction();
	void Update_WorldEditInteraction();

	// Inventory Updates
	void Update_Inventory(float deltaSeconds);
	void Update_InventoryToggle();

	// On Event Player Interaction Updates
	void Update_OnBlockBreak_Raycast();
	void Update_OnBlockPlace_Raycast();
	void Update_OnBlockBreak_BelowPlayer();
	void Update_OnBlockPlace_BelowPlayer();

	void Debug_UpdatePhysicsModeByInput();

	// Private Helper Functions
	bool			IsSpeedActivated() const;
	BlockIterator	GetHighestSolidBlockBelowPlayer() const;

public:
	Game* m_game;

	bool						m_isEditorCameraDrag = false;
	InventorySystem*			m_inventorySystem = nullptr;
	std::vector<Block*>			m_availableBlocks;
	Block*						m_selectedBlock = nullptr;

	Rgba8						m_playerPlacementTint = Rgba8::WHITE;


	float						m_lookAtBlockRange = NORMAL_BLOCK_RANGE;

	BlockRaycastResult			m_blockRaycastResult;
	Vec3						m_blockRayStart = Vec3::ZERO;
	Vec3						m_blockRayEnd = Vec3::ZERO;
	bool						m_hasBlockSelectionRay = false;
	bool						m_blockSelectionRayDidImpact = false;

	// Default player perspective view
	float						m_fov = 60.f;
	float						m_zNear = 0.1f;
	float						m_zFar = 1000.f;

	PlayerMode					m_playerMode = NORMAL_MODE;
	bool						m_isNightVisionEnabled = false;

	GameCamera					m_camera;

private:
	bool						m_isPaintingBrush = false;
	bool						m_hasBrushAnchor = false;
	bool						m_hasBrushHover = false;
	IntVec3						m_lastBrushHover;
	bool						m_brushWasImGuiShown = false;
	IntVec3						m_lastBrushAnchor;
	PlayerMode					m_modeBeforeBrush = NORMAL_MODE;

	// This may be good for now but we might make it the same way as 1.18+'s cave generation where the z value may be negative. Ensure that this is maintained properly
	IntVec3 const				NO_RAYCAST_RESULT = IntVec3(-1, -1, -1);
};