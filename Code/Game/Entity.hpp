#pragma once

#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/EulerAngles.hpp"
#include "Engine/Math/Vec3.hpp"
#include "Engine/Renderer/Camera.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr float ENTITY_JUMP_COOLDOWN			= 0.5f;
constexpr float ENTITY_DEFAULT_MAX_JUMP_HEIGHT	= 1.251f;
constexpr float	ENTITY_DEFAULT_JUMP_FORCE		= 8.4f;	// Initial Speed (0.42 * 20 ticks)

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Entity
{
public:
	Entity() = default;
	Entity(Vec3 position, EulerAngles orientation, AABB3 hitbox); 
	~Entity();

	void Update(float deltaSeconds);
	void Update_Camera(float deltaSeconds);

	void Render() const;

	bool CanJump() const;
	

public:
	bool			m_isControlled		= false;

	Vec3			m_position			= Vec3::ZERO;
	EulerAngles		m_orientation;

	Vec3			m_velocity			= Vec3::ZERO;
	float			m_acceleraton		= 0.f;
	float			m_angularVelocity	= 0.f;

	AABB3			m_hitbox			= AABB3::ZERO_TO_ONE;

	// Default player perspective view
	float						m_fov = 60.f;
	float						m_zNear = 0.1f;
	float						m_zFar = 1000.f;

protected:
	bool			m_isMidair			= false;
	float			m_jumpCooldownTimer = 0.f;

	Camera			m_camera;
};