#include "Game/Entity.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/MathUtils.hpp"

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
	if (deltaSeconds <= 0.f) return;
	m_physicsAccumulator += deltaSeconds;

	while (m_physicsAccumulator >= ENTITY_PHYSICS_TIMESTEP_SECONDS)
	{
		if (m_physicsMode == WALKING)
		{
			Update_Walking(ENTITY_PHYSICS_TIMESTEP_SECONDS);	// TODO: Make this constant instead of it being every 20 ticks
		}
		else
		{
			Update_Flying(ENTITY_PHYSICS_TIMESTEP_SECONDS);
		}
		m_physicsAccumulator -= ENTITY_PHYSICS_TIMESTEP_SECONDS;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Render() const
{
	if (!m_isControlled)		return;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update_Walking(float deltaSeconds)
{
	m_jumpCooldownTimer -= deltaSeconds;
	if (m_jumpCooldownTimer < 0.f)		m_jumpCooldownTimer = 0.f;

	// Vertical Movement Check
	if (m_velocity.z <= 0.f)
	{
		m_isMidair = true;
		
		Vec3 previousPosition = m_position;
		MoveWithCollision(Vec3(0.f, 0.f, -ENTITY_GROUND_CHECK_DISTANCE));
		m_position = previousPosition;
	}

	if (m_wantsToJump)
	{
		Jump();
	}
	else
	{
		m_jumpCooldownTimer = 0.f;
	}

	Update_CollisionCheck(deltaSeconds);

	if (m_isMidair)
	{
		m_velocity.z = (m_velocity.z - 1.6f) * ENTITY_GRAVITY_ACCELERATION;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update_Flying(float deltaSeconds)
{
	m_velocity += m_movementVelocity * (1.f - ENTITY_FLIGHT_DRAG);
	if (m_physicsMode == NOCLIP)
	{
		m_position += m_velocity * deltaSeconds;
	}
	else
	{
		Update_CollisionCheck(deltaSeconds);
	}

	m_velocity *= ENTITY_FLIGHT_DRAG;

	if (AbsValue(m_velocity.x) < ENTITY_STOP_EPSILON)			m_velocity.x = 0.f;
	else if (AbsValue(m_velocity.y) < ENTITY_STOP_EPSILON)		m_velocity.y = 0.f;
	else if (AbsValue(m_velocity.z) < ENTITY_STOP_EPSILON)		m_velocity.z = 0.f;
}


//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update_CollisionCheck(float deltaSeconds)
{
	MoveWithCollision(m_velocity * deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::SetPhysicsMode(PhysicsMode physicsMode)
{
	m_physicsMode = physicsMode;
	m_velocity = Vec3::ZERO;
	m_jumpCooldownTimer = 0.f;
	m_physicsAccumulator = 0.f;
	m_wantsToJump = false;
	m_isMidair = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
PhysicsMode Entity::GetPhysicsMode() const
{
	return m_physicsMode;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Entity::IsSolidAtPosition(Vec3 const& position) const
{
	UNUSED(position);
	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Vec3 Entity::GetEyePosition() const
{
	return m_position + Vec3(0.f, 0.f, m_eyeHeight);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Jump()
{
	if (m_physicsMode != WALKING)								return;
	if (m_isMidair)												return;
	if (m_jumpCooldownTimer > 0.f)								return;

	m_velocity.z = ENTITY_DEFAULT_JUMP_FORCE * m_jumpBoostModifier;
	m_isMidair = true;
	m_jumpCooldownTimer = ENTITY_JUMP_COOLDOWN_SECONDS;

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::vector<Vec3> Entity::GetHitboxNodes() const
{
	// T = Top, B = Bottom, C = Center
	// W = West, E = East, N North, S = South
	float entityCenter = (m_hitbox.m_maxs.z + m_hitbox.m_mins.z) * 0.5f;

	Vec3 ent = Vec3(m_hitbox.m_maxs.x, m_hitbox.m_maxs.y, m_hitbox.m_maxs.z);
	Vec3 est = Vec3(m_hitbox.m_maxs.x, m_hitbox.m_mins.y, m_hitbox.m_maxs.z);
	Vec3 wnt = Vec3(m_hitbox.m_mins.x, m_hitbox.m_maxs.y, m_hitbox.m_maxs.z);
	Vec3 wst = Vec3(m_hitbox.m_mins.x, m_hitbox.m_mins.y, m_hitbox.m_maxs.z);
	Vec3 enc = Vec3(m_hitbox.m_maxs.x, m_hitbox.m_maxs.y, entityCenter);
	Vec3 esc = Vec3(m_hitbox.m_maxs.x, m_hitbox.m_mins.y, entityCenter);
	Vec3 wnc = Vec3(m_hitbox.m_mins.x, m_hitbox.m_maxs.y, entityCenter);
	Vec3 wsc = Vec3(m_hitbox.m_mins.x, m_hitbox.m_mins.y, entityCenter);
	Vec3 enb = Vec3(m_hitbox.m_maxs.x, m_hitbox.m_maxs.y, m_hitbox.m_mins.z);
	Vec3 esb = Vec3(m_hitbox.m_maxs.x, m_hitbox.m_mins.y, m_hitbox.m_mins.z);
	Vec3 wnb = Vec3(m_hitbox.m_mins.x, m_hitbox.m_maxs.y, m_hitbox.m_mins.z);
	Vec3 wsb = Vec3(m_hitbox.m_mins.x, m_hitbox.m_mins.y, m_hitbox.m_mins.z);

	std::vector<Vec3> hitboxNodes = { ent, est, wnt, wst, enc, esc, wnc, wsc, enb, esb, wnb, wsb };
	return hitboxNodes;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::MoveWithCollision(Vec3 const& displacement)
{
	for (int currentAxisPass = 0; currentAxisPass < (int)NUM_AXIS; currentAxisPass++)
	{
		AxisPass currentAxis = (AxisPass)currentAxisPass;
		float amount = 0.f;

		if		(currentAxis == Z_AXIS)		amount = displacement.z;
		else if (currentAxis == X_AXIS)		amount = displacement.x;
		else if (currentAxis == Y_AXIS)		amount = displacement.y;

		if (AbsValue(amount) <= ENTITY_COLLISION_EPSILON)		continue;

		AABB3 entityBounds = GetEntityPositionBounds();
		AABB3 scanningBounds = entityBounds;

		if (currentAxis == Z_AXIS)
		{
			if (amount < 0.f)	scanningBounds.m_mins.z += amount;
			else				scanningBounds.m_maxs.z += amount;
		}
		else if (currentAxis == X_AXIS)
		{
			if (amount < 0.f)	scanningBounds.m_mins.x += amount;
			else				scanningBounds.m_maxs.x += amount;
		}
		else if (currentAxis == Y_AXIS)
		{
			if (amount < 0.f)	scanningBounds.m_mins.y += amount;
			else				scanningBounds.m_maxs.y += amount;
		}

		// Convert to block coordinates, rounding downward for negative positions.
		IntVec3 minBounds = IntVec3((int)scanningBounds.m_mins.x, (int)scanningBounds.m_mins.y, (int)scanningBounds.m_mins.z);
		IntVec3 maxBounds = IntVec3((int)scanningBounds.m_maxs.x, (int)scanningBounds.m_maxs.y, (int)scanningBounds.m_maxs.z);
	
		if ((float)minBounds.x > scanningBounds.m_mins.x) minBounds.x--;
		if ((float)minBounds.y > scanningBounds.m_mins.y) minBounds.y--;
		if ((float)minBounds.z > scanningBounds.m_mins.z) minBounds.z--;
		if ((float)maxBounds.x > scanningBounds.m_maxs.x) maxBounds.x--;
		if ((float)maxBounds.y > scanningBounds.m_maxs.y) maxBounds.y--;
		if ((float)maxBounds.z > scanningBounds.m_maxs.z) maxBounds.z--;

		float allowedMovement = amount;
		bool didEntityCollideWithBlocks = false;
		CheckCollisionWithBlocksAndEntities(currentAxis, entityBounds, minBounds, maxBounds, allowedMovement, didEntityCollideWithBlocks);
		
		if (currentAxis == Z_AXIS)
		{
			m_position.z += allowedMovement;

			if (didEntityCollideWithBlocks)
			{
				m_velocity.z = 0.f;
				if (amount < 0.f)				m_isMidair = false;
			}
		}
		else if (currentAxis == X_AXIS)
		{
			m_position.x += allowedMovement;
			if (didEntityCollideWithBlocks)		m_velocity.x = 0.f;
		}
		else if (currentAxis == Y_AXIS)
		{
			m_position.y += allowedMovement;
			if (didEntityCollideWithBlocks)		m_velocity.y = 0.f;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::CheckCollisionWithBlocksAndEntities(AxisPass currentAxis, AABB3 const& entityBounds, IntVec3 minBounds, IntVec3 maxBounds, float& out_allowedMovement, bool& out_didCollide)
{
	float amount = out_allowedMovement;
	for (int z = minBounds.z; z <= maxBounds.z; z++)
	{
		for (int y = minBounds.y; y <= maxBounds.y; y++)
		{
			for (int x = minBounds.x; x <= maxBounds.x; x++)
			{
				Vec3 blockCenter = Vec3((float)x + 0.5f, (float)y + 0.5f, (float)z + 0.5f);
				if (!IsSolidAtPosition(blockCenter))	continue;

				Vec3 blockMins = Vec3((float)x, (float)y, (float)z);
				AABB3 blockBounds = AABB3(blockMins, blockMins + Vec3(1.f, 1.f, 1.f));

				if (currentAxis != X_AXIS)
				{
					if (entityBounds.m_maxs.x <= blockBounds.m_mins.x || entityBounds.m_mins.x >= blockBounds.m_maxs.x)
					{
						continue;
					}
				}

				if (currentAxis != Y_AXIS)
				{
					if (entityBounds.m_maxs.y <= blockBounds.m_mins.y || entityBounds.m_mins.y >= blockBounds.m_maxs.y)
					{
						continue;
					}
				}

				if (currentAxis != Z_AXIS)
				{
					if (entityBounds.m_maxs.z <= blockBounds.m_mins.z || entityBounds.m_mins.z >= blockBounds.m_maxs.z)
					{
						continue;
					}
				}

				float entityMin = 0.f;
				float entityMax = 0.f;
				float blockMin = 0.f;
				float blockMax = 0.f;

				if (currentAxis == Z_AXIS)
				{
					entityMin = entityBounds.m_mins.z;
					entityMax = entityBounds.m_maxs.z;
					blockMin = blockBounds.m_mins.z;
					blockMax = blockBounds.m_maxs.z;
				}
				else if (currentAxis == X_AXIS)
				{
					entityMin = entityBounds.m_mins.x;
					entityMax = entityBounds.m_maxs.x;
					blockMin = blockBounds.m_mins.x;
					blockMax = blockBounds.m_maxs.x;
				}
				else if (currentAxis == Y_AXIS)
				{
					entityMin = entityBounds.m_mins.y;
					entityMax = entityBounds.m_maxs.y;
					blockMin = blockBounds.m_mins.y;
					blockMax = blockBounds.m_maxs.y;
				}

				if (amount > 0.f && entityMax <= blockMin)
				{
					float distanceToBlock = blockMin - entityMax;

					if (distanceToBlock <= out_allowedMovement)
					{
						out_allowedMovement = distanceToBlock;
						out_didCollide = true;
					}
				}
				else if (amount < 0.f && entityMin >= blockMax)
				{
					float distanceToBlock = blockMax - entityMin;

					if (distanceToBlock >= out_allowedMovement)
					{
						out_allowedMovement = distanceToBlock;
						out_didCollide = true;
					}
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB3 Entity::GetEntityPositionBounds() const
{
	return AABB3(m_position + m_hitbox.m_mins, m_position + m_hitbox.m_maxs);
}