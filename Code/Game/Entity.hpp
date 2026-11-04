#pragma once

#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec3.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr float ENTITY_JUMP_COOLDOWN = 0.5f;
constexpr float ENTITY_DEFAULT_MAX_JUMP_HEIGHT = 1.251f;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Entity
{
public:
	Entity() = default;
	Entity(Vec3 position, EulerAngles orientation, AABB3 hitbox); 
	~Entity();

	void Update(float deltaSeconds);

public:
	Vec3			m_position			= Vec3::ZERO;
	EulerAngles		m_orientation;

	Vec3			m_velocity			= Vec3::ZERO;
	float			m_acceleraton		= 0.f;
	float			m_angularVelocity	= 0.f;

	AABB3			m_hitbox			= AABB3::ZERO_TO_ONE;

	bool			m_canJump			= false;
	float			m_jumpCooldownTimer = 0.f;

};