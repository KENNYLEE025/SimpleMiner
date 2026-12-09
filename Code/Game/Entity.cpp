#include "Game/Entity.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/VertexUtils.hpp"
#include "Engine/Math/MathUtils.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
Entity::Entity(Vec3 position, EulerAngles orientation, AABB3 hitbox)
	: m_position(position)
	, m_orientation(orientation)
	, m_hitbox(hitbox)
	, m_previousPhysicsPosition(position)
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Entity::~Entity()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update(float deltaSeconds)
{
	if (deltaSeconds <= 0.f)		return;
	m_physicsAccumulator += deltaSeconds;

	while (m_physicsAccumulator >= ENTITY_PHYSICS_TIMESTEP_SECONDS)
	{
		m_previousPhysicsPosition = m_position;
		if (m_physicsMode == WALKING)
		{
			Update_Walking(ENTITY_PHYSICS_TIMESTEP_SECONDS);
		}
		else
		{
			Update_Flying(ENTITY_PHYSICS_TIMESTEP_SECONDS);
		}
		m_interpolateAlongCollisionAxes = m_physicsMode != NOCLIP && ShouldInterpolateAlongCollisionAxes();
		m_physicsAccumulator -= ENTITY_PHYSICS_TIMESTEP_SECONDS;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Render() const
{
	AABB3 const bounds					= GetInterpolatedBounds();
	Vec3 const origin					= bounds.m_mins - m_hitbox.m_mins;
	Rgba8 const entityHitboxColor		= Rgba8::CYAN;
	float const debugEntityGroundRadius = 0.06f;

	std::vector<Vertex> verts;
	AddVertsForAABB3D(verts, bounds, entityHitboxColor);
	AddVertsForSphere3D(verts, origin, debugEntityGroundRadius, entityHitboxColor);

	DepthMode previousDepth				= g_engine->m_renderer->m_desiredDepthMode;
	RasterizerMode previousRasterizer	= g_engine->m_renderer->m_desiredRasterizerMode;

	g_engine->m_renderer->m_desiredDepthMode = DepthMode::DISABLED;
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::WIREFRAME_CULL_NONE);
	g_engine->m_renderer->SetStatesIfChanged();
	g_engine->m_renderer->SetBindings(nullptr, nullptr);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());

	g_engine->m_renderer->m_desiredDepthMode = previousDepth;
	g_engine->m_renderer->SetRasterizerMode(previousRasterizer);
	g_engine->m_renderer->SetStatesIfChanged();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Update_Walking(float deltaSeconds)
{
	m_jumpCooldownTimer -= deltaSeconds;
	if (m_jumpCooldownTimer < 0.f)		m_jumpCooldownTimer = 0.f;

	// The cutoff applies to carried momentum before this tick's input.
	if (AbsValue(m_velocity.x) < m_velocityCutoff) m_velocity.x = 0.f;
	if (AbsValue(m_velocity.y) < m_velocityCutoff) m_velocity.y = 0.f;
	if (AbsValue(m_velocity.z) < m_velocityCutoff) m_velocity.z = 0.f;

	// Check support without moving the entity.
	if (m_velocity.z <= 0.f)
	{
		m_isMidair = true;

		Vec3 previousPosition = m_position;
		MoveWithCollision(Vec3(0.f, 0.f, -ENTITY_GROUND_CHECK_DISTANCE));
		m_position = previousPosition;
	}

	// Takeoff uses the surface under the player's feet. Landing changes
	// the drag and acceleration for the following tick.
	bool wasGrounded = !m_isMidair;
	float horizontalDrag = wasGrounded ? ENTITY_GROUND_DRAG : ENTITY_FLIGHT_DRAG;
	float accelerationPerTick = ENTITY_AIR_ACCELERATION_PER_TICK;
	if (wasGrounded)
	{
		float dragCubed = horizontalDrag * horizontalDrag * horizontalDrag;
		accelerationPerTick = ENTITY_GROUND_ACCELERATION_PER_TICK * (0.16277136f / dragCubed);
	}
	if (m_isSprinting && !m_isSneaking)
	{
		accelerationPerTick *= ENTITY_SPRINT_SPEED_MULTIPLIER;
	}

	if (m_wantsToJump)
	{
		Jump();
	}
	else
	{
		m_jumpCooldownTimer = 0.f;
	}

	// Stored velocity is in blocks/second. Input and sprint impulse use
	// Minecraft's blocks/tick units.
	float inputScale = m_isSneaking ? 0.3f : 1.f;
	m_velocity += m_walkingInput * (inputScale * accelerationPerTick / ENTITY_PHYSICS_TIMESTEP_SECONDS);
	Vec3 displacement = m_velocity * deltaSeconds;
	if (wasGrounded && m_isSneaking && displacement.z <= 0.f)
	{
		LimitSneakDisplacement(displacement);
	}
	MoveWithCollision(displacement);

	m_velocity.x *= horizontalDrag;
	m_velocity.y *= horizontalDrag;

	if (m_isMidair)
	{
		m_velocity.z = (m_velocity.z - 1.6f) * ENTITY_GRAVITY_ACCELERATION;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Entity::HasSneakSupport(Vec3 const& displacement) const
{
	AABB3 bounds = GetEntityPositionBounds();
	int minX = RoundDownToInt(bounds.m_mins.x + displacement.x);
	int minY = RoundDownToInt(bounds.m_mins.y + displacement.y);
	int minZ = RoundDownToInt(bounds.m_mins.z - 0.6f);

	for (int z = minZ; (float)z < bounds.m_mins.z; ++z)
	{
		for (int y = minY; (float)y < bounds.m_maxs.y + displacement.y; ++y)
		{
			for (int x = minX; (float)x < bounds.m_maxs.x + displacement.x; ++x)
			{
				if (IsSolidAtPosition(Vec3((float)x + 0.5f, (float)y + 0.5f, (float)z + 0.5f)))
				{
					return true;
				}
			}
		}
	}
	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::LimitSneakDisplacement(Vec3& displacement) const
{
	float const EDGE_STEP = 0.05f;
	while (displacement.x != 0.f && !HasSneakSupport(Vec3(displacement.x, 0.f, 0.f)))
	{
		displacement.x -= GetClamped(displacement.x, -EDGE_STEP, EDGE_STEP);
	}
	while (displacement.y != 0.f && !HasSneakSupport(Vec3(0.f, displacement.y, 0.f)))
	{
		displacement.y -= GetClamped(displacement.y, -EDGE_STEP, EDGE_STEP);
	}
	while (displacement.x != 0.f && displacement.y != 0.f && !HasSneakSupport(displacement))
	{
		displacement.x -= GetClamped(displacement.x, -EDGE_STEP, EDGE_STEP);
		displacement.y -= GetClamped(displacement.y, -EDGE_STEP, EDGE_STEP);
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
	ResetPositionInterpolation();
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
Vec3 Entity::GetInterpolatedPosition() const
{
	float fraction = GetClamped(m_physicsAccumulator / ENTITY_PHYSICS_TIMESTEP_SECONDS, 0.f, 1.f);
	Vec3 displacement = m_position - m_previousPhysicsPosition;
	if (!m_interpolateAlongCollisionAxes)
	{
		return m_previousPhysicsPosition + displacement * fraction;
	}

	// Follow the resolved axis path only if the diagonal would hit a block.
	Vec3 distances(AbsValue(displacement.x), AbsValue(displacement.y), AbsValue(displacement.z));
	float distance = (distances.z + distances.x + distances.y) * fraction;
	Vec3 position = m_previousPhysicsPosition;
	position.z += GetEasedAxisDisplacement(displacement.z, distances.z, distance);
	position.x += GetEasedAxisDisplacement(displacement.x, distances.x, distance - distances.z);
	position.y += GetEasedAxisDisplacement(displacement.y, distances.y, (distance - distances.z) - distances.x);
	return position;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
float Entity::GetEasedAxisDisplacement(float displacement, float axisDistance, float distance) const
{
	if (axisDistance == 0.f) return 0.f;

	float progress = GetClamped(distance / axisDistance, 0.f, 1.f);
	return displacement * (progress * progress * (3.f - 2.f * progress));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Entity::ShouldInterpolateAlongCollisionAxes() const
{
	Vec3 displacement = m_position - m_previousPhysicsPosition;
	int movingAxes = (displacement.x != 0.f) + (displacement.y != 0.f) + (displacement.z != 0.f);
	if (movingAxes < 2) return false;

	// The straight path is safe whenever the volume between the two
	// hitboxes is clear. Exact contact with a block face is allowed.
	AABB3 bounds = GetEntityPositionBounds();
	if (displacement.x > 0.f)
	{
		bounds.m_mins.x -= displacement.x;
	}
	else
	{
		bounds.m_maxs.x -= displacement.x;
	}

	if (displacement.y > 0.f)
	{
		bounds.m_mins.y -= displacement.y;
	}
	else
	{
		bounds.m_maxs.y -= displacement.y;
	}

	if (displacement.z > 0.f)
	{
		bounds.m_mins.z -= displacement.z;
	}
	else
	{
		bounds.m_maxs.z -= displacement.z;
	}

	int minX = (int)bounds.m_mins.x;
	int minY = (int)bounds.m_mins.y;
	int minZ = (int)bounds.m_mins.z;
	if ((float)minX > bounds.m_mins.x)		minX--;
	if ((float)minY > bounds.m_mins.y)		minY--;
	if ((float)minZ > bounds.m_mins.z)		minZ--;

	Vec3 boxMins = m_previousPhysicsPosition + m_hitbox.m_mins;
	Vec3 boxMaxs = m_previousPhysicsPosition + m_hitbox.m_maxs;

	for (int z = minZ; (float)z < bounds.m_maxs.z; z++)
	{
		for (int y = minY; (float)y < bounds.m_maxs.y; y++)
		{
			for (int x = minX; (float)x < bounds.m_maxs.x; x++)
			{
				Vec3 blockPosition = Vec3((float)x + 0.5f, (float)y + 0.5f, (float)z + 0.5f);
				if (IsSolidAtPosition(blockPosition))
				{
					// Find when the moving AABB overlaps the voxel on all three axes.
					float enter = 0.f;
					float exit = 1.f;
					if (CanClipSweepInterval(boxMins.x, boxMaxs.x, (float)x, displacement.x, enter, exit)
						&& CanClipSweepInterval(boxMins.y, boxMaxs.y, (float)y, displacement.y, enter, exit)
						&& CanClipSweepInterval(boxMins.z, boxMaxs.z, (float)z, displacement.z, enter, exit))
					{
						return true;
					}
				}
			}
		}
	}
	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool Entity::CanClipSweepInterval(float boxMin, float boxMax, float blockMin, float displacement, float& enter, float& exit) const
{
	float blockMax = blockMin + 1.f;
	if (displacement == 0.f)
	{
		return boxMax > blockMin && boxMin < blockMax;
	}

	float first = (blockMin - boxMax) / displacement;
	float second = (blockMax - boxMin) / displacement;
	float axisEnter = displacement > 0.f ? first : second;
	float axisExit = displacement > 0.f ? second : first;
	if (axisEnter > enter)	enter = axisEnter;
	if (axisExit < exit)	exit = axisExit;
	return enter < exit;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::ResetPositionInterpolation()
{
	m_previousPhysicsPosition = m_position;
	m_interpolateAlongCollisionAxes = false;
	m_physicsAccumulator = 0.f;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::Jump()
{
	if (m_physicsMode != WALKING)								return;
	if (m_isMidair)												return;
	if (m_jumpCooldownTimer > 0.f)								return;

	m_velocity.z = ENTITY_DEFAULT_JUMP_FORCE * m_jumpBoostModifier;
	if (m_isSprinting && !m_isSneaking)
	{
		m_velocity += m_sprintForward * (ENTITY_SPRINT_JUMP_BOOST_PER_TICK / ENTITY_PHYSICS_TIMESTEP_SECONDS);
	}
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

		if (currentAxis == Z_AXIS)		amount = displacement.z;
		else if (currentAxis == X_AXIS)		amount = displacement.x;
		else if (currentAxis == Y_AXIS)		amount = displacement.y;

		if (AbsValue(amount) <= ENTITY_COLLISION_EPSILON)		continue;

		AABB3 entityBounds = GetEntityPositionBounds();
		AABB3 scanningBounds = entityBounds;

		if (currentAxis == Z_AXIS)
		{
			if (amount < 0.f)
			{
				scanningBounds.m_mins.z += amount;
			}
			else
			{
				scanningBounds.m_maxs.z += amount;
			}
		}
		else if (currentAxis == X_AXIS)
		{
			if (amount < 0.f)
			{
				scanningBounds.m_mins.x += amount;
			}
			else
			{
				scanningBounds.m_maxs.x += amount;
			}
		}
		else if (currentAxis == Y_AXIS)
		{
			if (amount < 0.f)
			{
				scanningBounds.m_mins.y += amount;
			}
			else
			{
				scanningBounds.m_maxs.y += amount;
			}
		}

		// Convert to block coordinates, rounding downward for negative positions.
		IntVec3 minBounds = IntVec3((int)scanningBounds.m_mins.x, (int)scanningBounds.m_mins.y, (int)scanningBounds.m_mins.z);
		IntVec3 maxBounds = IntVec3((int)scanningBounds.m_maxs.x, (int)scanningBounds.m_maxs.y, (int)scanningBounds.m_maxs.z);

		if ((float)minBounds.x > scanningBounds.m_mins.x)		minBounds.x--;
		if ((float)minBounds.y > scanningBounds.m_mins.y)		minBounds.y--;
		if ((float)minBounds.z > scanningBounds.m_mins.z)		minBounds.z--;
		if ((float)maxBounds.x > scanningBounds.m_maxs.x)		maxBounds.x--;
		if ((float)maxBounds.y > scanningBounds.m_maxs.y)		maxBounds.y--;
		if ((float)maxBounds.z > scanningBounds.m_maxs.z)		maxBounds.z--;

		// Include the voxel immediately below an exact negative-side contact.
		if (amount < 0.f)
		{
			if (currentAxis == Z_AXIS && (float)minBounds.z == scanningBounds.m_mins.z) --minBounds.z;
			if (currentAxis == X_AXIS && (float)minBounds.x == scanningBounds.m_mins.x) --minBounds.x;
			if (currentAxis == Y_AXIS && (float)minBounds.y == scanningBounds.m_mins.y) --minBounds.y;
		}

		float allowedMovement = amount;
		bool didEntityCollideWithBlocks = false;
		float contactFace = 0.f;
		CheckCollisionWithBlocksAndEntities(currentAxis, entityBounds, minBounds, maxBounds, allowedMovement, didEntityCollideWithBlocks, contactFace);

		bool isVertical = currentAxis == Z_AXIS;
		bool isXAxis = currentAxis == X_AXIS;
		float& coordinate = isVertical ? m_position.z : (isXAxis ? m_position.x : m_position.y);
		float& velocity = isVertical ? m_velocity.z : (isXAxis ? m_velocity.x : m_velocity.y);
		if (didEntityCollideWithBlocks)
		{
			Vec3 const& leadingCorner = amount > 0.f ? m_hitbox.m_maxs : m_hitbox.m_mins;
			float leadingOffset = isVertical ? leadingCorner.z : (isXAxis ? leadingCorner.x : leadingCorner.y);
			
			// Solve from the voxel face and local hitbox offset. Round toward the free side if the closest float would put the hitbox inside.
			double contactPosition = (double)contactFace - (double)leadingOffset;
			coordinate = (float)contactPosition;
			double outwardStep = amount > 0.f ? -ENTITY_COLLISION_EPSILON : ENTITY_COLLISION_EPSILON;
			while ((amount > 0.f && (double)coordinate > contactPosition) || (amount < 0.f && (double)coordinate < contactPosition))
			{
				// Small offsets can round to the same float at large world coordinates.
				coordinate = (float)(contactPosition + outwardStep);
				outwardStep *= 2.0;
			}
			velocity = 0.f;
			if (currentAxis == Z_AXIS && amount < 0.f) m_isMidair = false;
		}
		else
		{
			coordinate += allowedMovement;
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void Entity::CheckCollisionWithBlocksAndEntities(AxisPass currentAxis, AABB3 const& entityBounds, IntVec3 minBounds, IntVec3 maxBounds, float& out_allowedMovement, bool& out_didCollide, float& out_contactFace)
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

				// Recover shallow overlap from a rounded contact without blocking
				// motion away from the wall or pushing out deeply embedded entities.
				float const CONTACT_TOLERANCE = 0.0001f;
				if (amount > 0.f && entityMax <= blockMin + CONTACT_TOLERANCE)
				{
					float distanceToBlock = blockMin - entityMax;

					if (distanceToBlock <= out_allowedMovement)
					{
						out_allowedMovement = distanceToBlock;
						out_didCollide = true;
						out_contactFace = blockMin;
					}
				}
				else if (amount < 0.f && entityMin >= blockMax - CONTACT_TOLERANCE)
				{
					float distanceToBlock = blockMax - entityMin;

					if (distanceToBlock >= out_allowedMovement)
					{
						out_allowedMovement = distanceToBlock;
						out_didCollide = true;
						out_contactFace = blockMax;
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
AABB3 Entity::GetInterpolatedBounds() const
{
	Vec3 position = GetInterpolatedPosition();
	return AABB3(position + m_hitbox.m_mins, position + m_hitbox.m_maxs);
}
