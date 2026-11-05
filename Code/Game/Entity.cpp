#include "Game/Entity.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
Entity::Entity(Vec3 position, EulerAngles orientation, AABB3 hitbox)
	: m_position(position)
	, m_orientation(orientation)
	, m_hitbox(hitbox)
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Entity::~Entity()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update(float deltaSeconds)
{ 
	UNUSED(deltaSeconds);

	m_acceleraton = 0;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update_Camera(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Render() const
{
	if (!m_isControlled)		return;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Entity::CanJump() const
{
	if (m_jumpCooldownTimer < ENTITY_JUMP_COOLDOWN)		return false;
	if (m_isMidair)										return false;
	return true;
}