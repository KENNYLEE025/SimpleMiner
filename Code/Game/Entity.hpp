#pragma once

#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/Camera.hpp"

#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr float ENTITY_JUMP_COOLDOWN_SECONDS	= 0.5f;
constexpr float ENTITY_DEFAULT_MAX_JUMP_HEIGHT	= 1.251f;
constexpr float	ENTITY_DEFAULT_JUMP_FORCE		= 8.4f;	// Initial Speed (0.42 * 20 ticks)
constexpr float ENTITY_COLLISION_EPSILON		= 0.00000000011921f;
constexpr float ENTITY_GRAVITY_ACCELERATION		= 0.98f;
constexpr float ENTITY_PHYSICS_TIMESTEP_SECONDS = 0.05f;
constexpr float ENTITY_GROUND_CHECK_DISTANCE	= 0.0001f;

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
	void Update_CollisionCheck(float deltaSeconds);

	void SetPhysicsMode(PhysicsMode physicsMode);
	PhysicsMode GetPhysicsMode() const;

	virtual bool IsSolidAtPosition(Vec3 const& position) const;
	

	Vec3 GetEyePosition() const;
	void Jump();
	
	std::vector<Vec3> GetHitboxNodes() const;

	void MoveWithCollision(Vec3 const& displacement);
	void CheckCollisionWithBlocksAndEntities(AxisPass currentAxis, AABB3 const& entityBounds, IntVec3 minBounds, IntVec3 maxBounds, 
		float& out_allowedMovement, bool& out_didCollide);

	AABB3 GetEntityPositionBounds() const;


public:
	bool			m_isControlled		= false;

	Vec3			m_position			= Vec3::ZERO;
	EulerAngles		m_orientation;

	Vec3			m_velocity			= Vec3::ZERO;
	float			m_acceleraton		= 0.f;
	float			m_angularVelocity	= 0.f;

	AABB3			m_hitbox			= AABB3::ZERO_TO_ONE;
	float			m_eyeHeight			= 0.f;


protected:
	float			m_jumpCooldownTimer = 0.f;
	float			m_physicsAccumulator = 0.f;

	bool			m_wantsToJump		= false;
	bool			m_isMidair			= false;
	float			m_jumpBoostModifier = 1.f;
private:
	PhysicsMode		m_physicsMode		= FLYING;
};