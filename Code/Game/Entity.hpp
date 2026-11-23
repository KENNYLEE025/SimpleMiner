#pragma once

#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/Camera.hpp"

#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
/*

Movement related references
	https://www.mcpk.wiki/wiki/Nonrecursive_Movement_Formulas
	https://www.mcpk.wiki/wiki/Collisions

*/
//--------------------------------------------------------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr float ENTITY_PHYSICS_TIMESTEP_SECONDS = 0.05f;

// Gravity Constants
constexpr float ENTITY_GRAVITY_ACCELERATION = 0.98f;

// Jump Constants
constexpr float ENTITY_JUMP_COOLDOWN_SECONDS = 0.5f;
constexpr float ENTITY_DEFAULT_MAX_JUMP_HEIGHT = 1.251f;
constexpr float	ENTITY_DEFAULT_JUMP_FORCE = 8.4f;	// Initial Speed (0.42 * 20 ticks)

// Collision Check Constants
constexpr float ENTITY_COLLISION_EPSILON = 0.00000000011921f;
constexpr float ENTITY_GROUND_CHECK_DISTANCE = 0.0001f;

// Drag Constants
constexpr float ENTITY_GROUND_SLIPPERINESS = 0.6f;
constexpr float ENTITY_GROUND_DRAG = 0.91f * ENTITY_GROUND_SLIPPERINESS;
constexpr float ENTITY_GROUND_ACCELERATION_PER_TICK = 0.1f;
constexpr float ENTITY_AIR_ACCELERATION_PER_TICK = 0.02f;
constexpr float ENTITY_SPRINT_SPEED_MULTIPLIER = 1.3f;
constexpr float ENTITY_SPRINT_JUMP_BOOST_PER_TICK = 0.2f;
constexpr float ENTITY_FLIGHT_DRAG = 0.91f;

constexpr float ENTITY_STOP_EPSILON = 0.00001f;

//--------------------------------------------------------------------------------------------------------------------------------------------------
// STRETCH GOALS:
constexpr float ENTITY_WATER_DRAG = 0.8f;		// TODO: VERIFY
constexpr float ENTITY_LAVA_DRAG = 0.5f;		// TODO: VERIFY

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum AxisPass
{
	Z_AXIS = 0,
	X_AXIS,
	Y_AXIS,
	NUM_AXIS
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum PhysicsMode
{
	WALKING,
	FLYING,
	NOCLIP
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Entity
{
public:
	Entity() = default;
	Entity(Vec3 position, EulerAngles orientation, AABB3 hitbox);
	virtual ~Entity();

	virtual void Update(float deltaSeconds);
	virtual void Render() const;

	void Update_Walking(float deltaSeconds);
	void Update_Flying(float deltaSeconds);
	void Update_CollisionCheck(float deltaSeconds);

	void SetPhysicsMode(PhysicsMode physicsMode);
	PhysicsMode GetPhysicsMode() const;

	virtual bool IsSolidAtPosition(Vec3 const& position) const;


	Vec3 GetEyePosition() const;
	Vec3 GetInterpolatedPosition() const;
	void ResetPositionInterpolation();
	void Jump();

	std::vector<Vec3> GetHitboxNodes() const;

	void MoveWithCollision(Vec3 const& displacement);
	void CheckCollisionWithBlocksAndEntities(AxisPass currentAxis, AABB3 const& entityBounds, IntVec3 minBounds, IntVec3 maxBounds,
		float& out_allowedMovement, bool& out_didCollide, float& out_contactFace);

	AABB3 GetEntityPositionBounds() const;
	AABB3 GetInterpolatedBounds() const;


public:
	bool			m_isControlled = false;

	Vec3			m_position = Vec3::ZERO;
	EulerAngles		m_orientation;

	// Movement Variables
	Vec3			m_velocity = Vec3::ZERO;
	float			m_acceleraton = 0.f;
	float			m_angularVelocity = 0.f;
	Vec3			m_movementVelocity = Vec3::ZERO;
	float			m_velocityCutoff = 0.06f; // 1.9+: 0.003 blocks/tick * 20. Use 0.1 for 1.8.


	AABB3			m_hitbox = AABB3::ZERO_TO_ONE;
	float			m_eyeHeight = 0.f;

protected:
	Vec3			m_previousPhysicsPosition = Vec3::ZERO;
	Vec3			m_walkingInput = Vec3::ZERO;
	Vec3			m_sprintForward = Vec3::ZERO;
	bool			m_isSprinting = false;
	bool			m_isSneaking = false;
	float			m_jumpCooldownTimer = 0.f;
	float			m_physicsAccumulator = 0.f;

	bool			m_wantsToJump = false;
	bool			m_isMidair = false;
	float			m_jumpBoostModifier = 1.f;

	bool			m_interpolateAlongCollisionAxes = false;
	PhysicsMode		m_physicsMode = FLYING;

private:
	bool ShouldInterpolateAlongCollisionAxes() const;
	float GetEasedAxisDisplacement(float displacement, float axisDistance, float distance) const;
	bool CanClipSweepInterval(float boxMin, float boxMax, float blockMin, float displacement, float& enter, float& exit) const;
	bool HasSneakSupport(Vec3 const& displacement) const;
	void LimitSneakDisplacement(Vec3& displacement) const;
};