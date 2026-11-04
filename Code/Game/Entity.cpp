#include "Game/Entity.hpp"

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