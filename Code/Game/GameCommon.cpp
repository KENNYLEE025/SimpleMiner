#include "Game/GameCommon.hpp"

#include "Engine/Math/MathUtils.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"

//-------------------------------------------------------------------------
void DebugDrawRing(Vec2 const& center, float radius, float thickness, Rgba8 const& color)
{
	// Draw a ring centered at 'center', with radius 'radius' and thickness 'thickness'
	float halfThickness = thickness * 0.5f;
	float innerRadius = radius - halfThickness;
	float outerRadius = radius + halfThickness;

	constexpr int NUM_SIDES = 32;
	constexpr int NUM_TRIS = 2 * NUM_SIDES;							// Each side is a trapezoid, made of 2 triangles
	constexpr int NUM_VERTS = 3 * NUM_TRIS;							// 3 vertices per triangle
	constexpr float DEGREES_PER_SIDE = 360.f / float(NUM_SIDES);	// 30 degrees per side if NUM_SIDES is 12
	
	Vertex verts[NUM_VERTS];								
	
	for (int sideNum = 0; sideNum < NUM_SIDES; sideNum++)
	{
		// Computer the angle-related terms
		float startDegrees = DEGREES_PER_SIDE* static_cast<float>(sideNum);
		float endDegrees = DEGREES_PER_SIDE * static_cast<float>(sideNum + 1);
		float cosStart = CosDegrees(startDegrees);
		float sinStart = SinDegrees(startDegrees);
		float cosEnd = CosDegrees(endDegrees);
		float sinEnd = SinDegrees(endDegrees);
		
		// Compute the inner and outer positions
		Vec3 innerStartPos(center.x + innerRadius * cosStart, center.y + innerRadius * sinStart, 0.f);
		Vec3 outerStartPos(center.x + outerRadius * cosStart, center.y + outerRadius * sinStart, 0.f);
		Vec3 innerEndPos(center.x + innerRadius * cosEnd, center.y + innerRadius * sinEnd, 0.f);
		Vec3 outerEndPos(center.x + outerRadius * cosEnd, center.y + outerRadius * sinEnd, 0.f);
	
		// Trapezoid is made of two triangles; ABC and DEF
		// A is inner end, B is inner start, C is outer start
		// D is inner end, E is outer start, F is outer end
		int vertIndexA = (6 * sideNum) + 0;
		int vertIndexB = (6 * sideNum) + 1;
		int vertIndexC = (6 * sideNum) + 2;
		int vertIndexD = (6 * sideNum) + 3;
		int vertIndexE = (6 * sideNum) + 4;
		int vertIndexF = (6 * sideNum) + 5;
		
		verts[vertIndexA].m_position = innerEndPos;
		verts[vertIndexB].m_position = innerStartPos;
		verts[vertIndexC].m_position = outerStartPos;
		verts[vertIndexA].m_color = color;
		verts[vertIndexB].m_color = color;
		verts[vertIndexC].m_color = color;

		verts[vertIndexD].m_position = innerEndPos;
		verts[vertIndexE].m_position = outerStartPos;
		verts[vertIndexF].m_position = outerEndPos;
		verts[vertIndexD].m_color = color;
		verts[vertIndexE].m_color = color;
		verts[vertIndexF].m_color = color;

		g_engine->m_renderer->DrawVertexArray(NUM_VERTS, verts);
	}
}

//-------------------------------------------------------------------------
void DebugDrawLine(Vec2 const& start, Vec2 const& end, float thickness, Rgba8 const& color)
{
	constexpr int NUM_TRIS = 2;
	constexpr int NUM_VERTS = 3 * NUM_TRIS;						
	
	// Compute the 4 corners of the thick line
	Vec2 displacement = start - end;
	displacement.Normalize();

	// Extend the line in both directions by half the thickness
	Vec2 extendedVector = displacement * (thickness * 0.5f);
	Vec2 rotatedVector = extendedVector.GetRotated90Degrees();
	
	Vec2 EndLeft = end + extendedVector + rotatedVector;		// End Left of line
	Vec2 EndRight = end + extendedVector - rotatedVector;		// End Right of line
	Vec2 StartLeft = start - extendedVector + rotatedVector;	// Start Left of line
	Vec2 StartRight = start - extendedVector - rotatedVector;	// Start Right of line
	
	Vertex verts[NUM_VERTS];

	// Triangle of first half of line (SL, SR, ER)
	verts[0].m_position = Vec3(StartLeft.x, StartLeft.y, 0.f);
	verts[1].m_position = Vec3(StartRight.x, StartRight.y, 0.f);
	verts[2].m_position = Vec3(EndRight.x, EndRight.y, 0.f);

	// Triangle of second half of line (SL, ER, EL)
	verts[3].m_position = Vec3(StartLeft.x, StartLeft.y, 0.f);
	verts[4].m_position = Vec3(EndRight.x, EndRight.y, 0.f);
	verts[5].m_position = Vec3(EndLeft.x, EndLeft.y, 0.f);

	// Set the color of all vertices
	for (int vertIndex = 0; vertIndex < NUM_VERTS; vertIndex++)
	{
		verts[vertIndex].m_color = color;
	}
	
	g_engine->m_renderer->DrawVertexArray(NUM_VERTS, verts);
}