#include "Game/Chunk.hpp"

#include "Game/App.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/VertexUtils.hpp"

constexpr int COAL_CHANCE_1000		= 50;
constexpr int IRON_CHANCE_1000		= 20;
constexpr int GOLD_CHANCE_1000		= 5;
constexpr int DIAMOND_CHANCE_1000	= 1;

//-------------------------------------------------------------------------
Chunk::Chunk(IntVec2 chunkCoords)
{
	// Note: This is based on Minecraft's legacy IDs
	// Link: https://minecraft-ids.grahamedgecombe.com/
	// 0  = Air
	// 1  = Stone
	// 2  = Grass
	// 3  = Dirt

	// 16 = Coal
	// 15 = Iron
	// 14 = Gold
	// 56 = Diamond
	
	for (int y = 0; y < CHUNK_Y_SIZE; y++)
	{
		for (int x = 0; x < CHUNK_X_SIZE; x++)
		{
			int globalX = CHUNK_X_SIZE * chunkCoords.x + x;
			int globalY = CHUNK_Y_SIZE * chunkCoords.y + y;
			
			int randomHeightModifierZ = g_rng->RollRandomIntInRange(0, 1);
			int terrainHeightZ = 50 + (globalX / 3) + (globalY / 5) + randomHeightModifierZ;

			int randomDirtLayers = g_rng->RollRandomIntInRange(3, 4);

			for (int z = 0; z <= terrainHeightZ; z++)
			{
				int blockIndex = GetIndexFromBlockCoords(IntVec3(x, y, z));
				Vec3 globalBlockMins = Vec3((float)globalX, (float)globalY, (float)z);
				Vec3 globalBlockMaxs = Vec3(globalBlockMins.x + 1.f, globalBlockMins.y + 1.f, globalBlockMins.z + 1.f);

				if (m_blocks[blockIndex] != nullptr)	continue;

				if (z == terrainHeightZ)
				{
					m_blocks[blockIndex] = new Block(2);
					AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::GREEN);
				}
				else if (z < terrainHeightZ - randomDirtLayers)
				{
					int oreChance = g_rng->RollRandomIntInRange(0, 1000);
					if (oreChance <= DIAMOND_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(56);
						AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::TEAL);
					}
					else if (oreChance <= GOLD_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(14);
						AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::YELLOW);
					}
					else if (oreChance <= IRON_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(15);
						AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::WHITE);
					}
					else if (oreChance <= COAL_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(16);
						AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::BLACK);
					}
					else
					{
						m_blocks[blockIndex] = new Block(1);
						AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::GRAY);
					}
				}
				else
				{
					m_blocks[blockIndex] = new Block(3);
					AddVertsForAABB3D(m_vertexes, AABB3(globalBlockMins, globalBlockMaxs), Rgba8::BROWN);
				}
			}
		}
	}
}

//-------------------------------------------------------------------------
Chunk::~Chunk()
{
}

//-------------------------------------------------------------------------
void Chunk::Render() const
{
	g_engine->m_renderer->DrawVertexArray((int)m_vertexes.size(), m_vertexes.data());
}

//-------------------------------------------------------------------------
int Chunk::GetIndexFromBlockCoords(IntVec3 const& coords) const
{
	return (coords.z * CHUNK_X_SIZE * CHUNK_Y_SIZE) + (coords.y * CHUNK_X_SIZE) + coords.x;
}