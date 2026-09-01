#include "Game/Chunk.hpp"

#include "Game/App.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/VertexUtils.hpp"

constexpr int COAL_CHANCE_1000		= 50;
constexpr int IRON_CHANCE_1000		= 20;
constexpr int GOLD_CHANCE_1000		= 5;
constexpr int DIAMOND_CHANCE_1000	= 1;

//-------------------------------------------------------------------------
Chunk::Chunk(World* owner, IntVec2 chunkCoords)
	: m_owner(owner)
{
	m_chunkCoords = chunkCoords;
	Vec3 minChunkBounds = Vec3((float)chunkCoords.x * (float)CHUNK_SIZE_X, (float)chunkCoords.y * (float)CHUNK_SIZE_Y, 0.f);
	Vec3 maxChunkBounds = Vec3(((float)chunkCoords.x + 1.f) * (float)CHUNK_SIZE_X, ((float)chunkCoords.y + 1.f) * (float)CHUNK_SIZE_Y, 255.f);
	m_chunkBounds = AABB3(minChunkBounds, maxChunkBounds);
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
	
	// Generate Random Z Height based on the formula: Z(x,y) = 50 + (globalX / 3) + (globalY / 3) + rand(0,1)
	std::vector<int> terrainHeights(CHUNK_SIZE_X * CHUNK_SIZE_Y);
	std::vector<int> dirtLayers(CHUNK_SIZE_X * CHUNK_SIZE_Y);

	for (int y = 0; y < CHUNK_SIZE_Y; y++)
	{
		for (int x = 0; x < CHUNK_SIZE_X; x++)
		{
			int globalX = CHUNK_SIZE_X * chunkCoords.x + x;
			int globalY = CHUNK_SIZE_Y * chunkCoords.y + y;

			int columnIndex = x + (y * CHUNK_SIZE_X);
			int randomHeightModifierZ = g_rng->RollRandomIntInRange(0, 1);

			terrainHeights[columnIndex] = 50 + (globalX / 3) + (globalY / 5) + randomHeightModifierZ;
			dirtLayers[columnIndex] = g_rng->RollRandomIntInRange(3, 4);
		}
	}

	int spriteSheetDimensionsX = m_owner->m_spriteSheet->GetSpritesPerRow();
	int spriteSheetDimensionsY = m_owner->m_spriteSheet->GetSpritesPerColumn();
	IntVec2 spriteSheetDimensions = IntVec2(spriteSheetDimensionsX, spriteSheetDimensionsY);

	for (int z = 0; z < CHUNK_SIZE_Z; z++)
	{
		for (int y = 0; y < CHUNK_SIZE_Y; y++)
		{
			for (int x = 0; x < CHUNK_SIZE_X; x++)
			{
				int columnIndex = x + (y * CHUNK_SIZE_X);
				int terrainHeightZ = terrainHeights[columnIndex];
				int randomDirtLayers = dirtLayers[columnIndex];

				if (z > terrainHeightZ)
				{
					continue;
				}

				int globalX = CHUNK_SIZE_X * chunkCoords.x + x;
				int globalY = CHUNK_SIZE_Y * chunkCoords.y + y;

				int blockIndex = GetIndexFromBlockCoords(IntVec3(x, y, z));
				Vec3 globalBlockMins = Vec3((float)globalX, (float)globalY, (float)z);
				Vec3 globalBlockMaxs = Vec3(globalBlockMins.x + 1.f, globalBlockMins.y + 1.f, globalBlockMins.z + 1.f);
				BlockDefinition* definition = nullptr;

				if (m_blocks[blockIndex] != nullptr)
				{
					continue;
				}

				if (z == terrainHeightZ)
				{
					m_blocks[blockIndex] = new Block(2);
					
					definition = BlockDefinition::GetByName("Grass");
					
				}
				else if (z < terrainHeightZ - randomDirtLayers)
				{
					int oreChance = g_rng->RollRandomIntInRange(0, 1000);

					if (oreChance <= DIAMOND_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(56);
						definition = BlockDefinition::GetByName("Diamond");
						
					}
					else if (oreChance <= GOLD_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(14);
						definition = BlockDefinition::GetByName("Gold");
						
					}
					else if (oreChance <= IRON_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(15);
						definition = BlockDefinition::GetByName("Iron");
					}
					else if (oreChance <= COAL_CHANCE_1000)
					{
						m_blocks[blockIndex] = new Block(16);
						definition = BlockDefinition::GetByName("Coal");
					}
					else
					{
						m_blocks[blockIndex] = new Block(1);
						definition = BlockDefinition::GetByName("Stone");
					}
				}
				else
				{
					m_blocks[blockIndex] = new Block(3);
					definition = BlockDefinition::GetByName("Dirt");
				}

				if (!definition)	continue;

				Vec2 topBlockTextureMins = Vec2((float)definition->m_topSpriteCoords.x / (float)spriteSheetDimensionsX, (float)definition->m_topSpriteCoords.y / (float)spriteSheetDimensionsY);
				Vec2 topBlockTextureMaxs = Vec2((float)(definition->m_topSpriteCoords.x + 1.f) / (float)spriteSheetDimensionsX, (float)(definition->m_topSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);
				
				Vec2 bottomBlockTextureMins = Vec2((float)definition->m_bottomSpriteCoords.x / (float)spriteSheetDimensionsX, (float)definition->m_bottomSpriteCoords.y / (float)spriteSheetDimensionsY);
				Vec2 bottomBlockTextureMaxs = Vec2((float)(definition->m_bottomSpriteCoords.x + 1.f) / (float)spriteSheetDimensionsX, (float)(definition->m_bottomSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);
				
				Vec2 sideBlockTextureMins = Vec2((float)definition->m_sideSpriteCoords.x / (float)spriteSheetDimensionsX, (float)definition->m_sideSpriteCoords.y / (float)spriteSheetDimensionsY);
				Vec2 sideBlockTextureMaxs = Vec2((float)(definition->m_sideSpriteCoords.x + 1.f) / (float)spriteSheetDimensionsX, (float)(definition->m_sideSpriteCoords.y + 1.f) / (float)spriteSheetDimensionsY);

				AddBlocksForChunk(m_vertexes, m_indexes, AABB3(globalBlockMins, globalBlockMaxs), AABB2(topBlockTextureMins, topBlockTextureMaxs), AABB2(bottomBlockTextureMins, bottomBlockTextureMaxs), AABB2(sideBlockTextureMins, sideBlockTextureMaxs));
			}
		}
	}

	// Each chunk owns its own CPU-side vertex array and GPU-side vertex buffer, along with index buffers, drawn with a single draw call per chunk per frame
	unsigned int vertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_vertexes.size();
	unsigned int vertexStride = sizeof(VertexPCUTBN);
	m_vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBufferSize, vertexStride, "Block Vertex Buffer");
	g_engine->m_renderer->CopyCPUToGPU(m_vertexes.data(), vertexBufferSize, m_vertexBuffer);

	unsigned int indexBufferSize = sizeof(unsigned int) * (unsigned int)m_indexes.size();
	m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize, "Block Index Buffer");
	g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);

	m_indexCount = (unsigned int)m_indexes.size();

	// Each chunk also owns a debug CPU-side vertex array and GPU-side vertex buffer, along with index buffers, drawn with a single draw call per chunk per frame.
	AddOutlineAABB3ForChunk(m_debugVertexes, m_debugIndexes, m_chunkBounds);

	unsigned int debugVertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_debugVertexes.size();
	unsigned int debugVertexStride = sizeof(VertexPCUTBN);
	
	m_debugVertexBuffer = g_engine->m_renderer->CreateVertexBuffer(debugVertexBufferSize, debugVertexStride, "Debug Block Vertex Buffer");
	g_engine->m_renderer->CopyCPUToGPU(m_debugVertexes.data(), debugVertexBufferSize, m_debugVertexBuffer);
	
	unsigned int debugIndexBufferSize = sizeof(unsigned int) * (unsigned int)m_debugIndexes.size();

	m_debugIndexBuffer = g_engine->m_renderer->CreateIndexBuffer(debugIndexBufferSize, "Debug Block IndexBuffer");
	g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), debugIndexBufferSize, m_debugIndexBuffer);
	
	m_debugIndexCount = (unsigned int)m_debugIndexes.size();
}

//-------------------------------------------------------------------------
Chunk::~Chunk()
{
	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}
	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}
	if (m_debugIndexBuffer)
	{
		delete m_debugIndexBuffer;
		m_debugIndexBuffer = nullptr;
	}
	if (m_debugVertexBuffer)
	{
		delete m_debugVertexBuffer;
		m_debugVertexBuffer = nullptr;
	}

	for (Block* block : m_blocks)
	{
		delete block;
		block = nullptr;
	}
}

//-------------------------------------------------------------------------
void Chunk::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//-------------------------------------------------------------------------
void Chunk::Render() const
{
	g_engine->m_renderer->BindTexture(m_owner->m_texture);
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, m_indexCount);

	if (m_owner->m_owner->m_canRenderDebugChunkInfo)
	{
		g_engine->m_renderer->BindTexture(nullptr);
		g_engine->m_renderer->DrawIndexedVertexBuffer(m_debugVertexBuffer, m_debugIndexBuffer, m_debugIndexCount);
	}
}

//-------------------------------------------------------------------------
int Chunk::GetIndexFromBlockCoords(IntVec3 const& coords) const
{
	return (coords.z * CHUNK_SIZE_X * CHUNK_SIZE_Y) + (coords.y * CHUNK_SIZE_X) + coords.x;
}

//-------------------------------------------------------------------------
void Chunk::AddBlocksForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& sideTextureUVBox)
{
	Vec3 A = Vec3(block.m_mins.x, block.m_mins.y, block.m_mins.z);	// Bottom Left Near		A		f O ----- O h
	Vec3 B = Vec3(block.m_mins.x, block.m_mins.y, block.m_maxs.z);	// Bottom Left Far		B		 /|		 /|
	Vec3 C = Vec3(block.m_mins.x, block.m_maxs.y, block.m_mins.z);	// Bottom Right Near	C	  e O +---- O | g
	Vec3 D = Vec3(block.m_mins.x, block.m_maxs.y, block.m_maxs.z);	// Bottom Right Far		D		| |		| |
	Vec3 E = Vec3(block.m_maxs.x, block.m_mins.y, block.m_mins.z);	// Top Left Near		E	  b | O ----+ O d
	Vec3 F = Vec3(block.m_maxs.x, block.m_mins.y, block.m_maxs.z);	// Top Left Far			F		|/		|/  
	Vec3 G = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_mins.z);	// Top Right Near		G	  a O ----- O c
	Vec3 H = Vec3(block.m_maxs.x, block.m_maxs.y, block.m_maxs.z);	// Top Right Far						

	Vec2 sideTexturesBottomLeft	 = Vec2(sideTextureUVBox.m_mins.x, sideTextureUVBox.m_mins.y);
	Vec2 sideTexturesBottomRight = Vec2(sideTextureUVBox.m_maxs.x, sideTextureUVBox.m_mins.y);
	Vec2 sideTexturesTopLeft	 = Vec2(sideTextureUVBox.m_mins.x, sideTextureUVBox.m_maxs.y);
	Vec2 sideTexturesTopRight    = Vec2(sideTextureUVBox.m_maxs.x, sideTextureUVBox.m_maxs.y);

	Vec2 topTexturesBottomLeft		= Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_mins.y);
	Vec2 topTexturesBottomRight		= Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_mins.y);
	Vec2 topTexturesTopLeft			= Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_maxs.y);
	Vec2 topTexturesTopRight		= Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_maxs.y);

	Vec2 bottomTexturesBottomLeft	= Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTexturesBottomRight	= Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTexturesTopLeft		= Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_maxs.y);
	Vec2 bottomTexturesTopRight		= Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_maxs.y);

	Rgba8 const tbColor = Rgba8::WHITE;					// Top and bottom block faces should have their vertex colors tinted white(255, 255, 255).
	Rgba8 const weColor = Rgba8(230, 230, 230, 255);	// East and west faces are tinted light grey(230, 230, 230).
	Rgba8 const nsColor = Rgba8(200, 200, 200, 255);	// North and south faces are a slightly darker grey(200, 200, 200).

	// -X (West)
	AddVertsForQuad3D(verts, indexes, C, A, B, D, weColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// +X (East)
	AddVertsForQuad3D(verts, indexes, E, G, H, F, weColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// -Y (South)
	AddVertsForQuad3D(verts, indexes, A, E, F, B, nsColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// +Y (North) 
	AddVertsForQuad3D(verts, indexes, G, C, D, H, nsColor, sideTexturesBottomLeft, sideTexturesBottomRight, sideTexturesTopRight, sideTexturesTopLeft);

	// -Z (Bottom)
	AddVertsForQuad3D(verts, indexes, A, C, G, E, tbColor, bottomTexturesBottomLeft, bottomTexturesBottomRight, bottomTexturesTopRight, bottomTexturesTopLeft);

	// +Z (Top)
	AddVertsForQuad3D(verts, indexes, B, F, H, D, tbColor, topTexturesBottomLeft, topTexturesBottomRight, topTexturesTopRight, topTexturesTopLeft);
}

//-------------------------------------------------------------------------
void Chunk::AddOutlineAABB3ForChunk(std::vector<VertexPCUTBN>& verts, std::vector<unsigned int>& indexes, AABB3 const& chunkBox)
{
	float lineThickness = 0.02f;
	Vec3 minsA = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_mins.z - lineThickness);	// Bottom Left Near		A		d O ----- O h
	Vec3 minsB = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_maxs.z - lineThickness);	// Bottom Left Far		B		 /|		 /|
	Vec3 minsC = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_mins.z - lineThickness);	// Bottom Right Near	C	  b O +---- O | f
	Vec3 minsD = Vec3(chunkBox.m_mins.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_maxs.z - lineThickness);	// Bottom Right Far		D		| |		| |
	Vec3 minsE = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_mins.z - lineThickness);	// Top Left Near		E	  c | O ----+ O g
	Vec3 minsF = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_mins.y - lineThickness, chunkBox.m_maxs.z - lineThickness);	// Top Left Far			F		|/		|/  
	Vec3 minsG = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_mins.z - lineThickness);	// Top Right Near		G	  a O ----- O e
	Vec3 minsH = Vec3(chunkBox.m_maxs.x - lineThickness, chunkBox.m_maxs.y - lineThickness, chunkBox.m_maxs.z - lineThickness);	// Top Right Far			
																			 									
	Vec3 maxsA = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsB = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_maxs.z + lineThickness);
	Vec3 maxsC = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsD = Vec3(chunkBox.m_mins.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_maxs.z + lineThickness);
	Vec3 maxsE = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsF = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_mins.y + lineThickness, chunkBox.m_maxs.z + lineThickness);
	Vec3 maxsG = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_mins.z + lineThickness);
	Vec3 maxsH = Vec3(chunkBox.m_maxs.x + lineThickness, chunkBox.m_maxs.y + lineThickness, chunkBox.m_maxs.z + lineThickness);

	AddVertsForAABB3D(verts, indexes, AABB3(minsA, maxsC));
	AddVertsForAABB3D(verts, indexes, AABB3(minsA, maxsE));
	AddVertsForAABB3D(verts, indexes, AABB3(minsA, maxsB));
	AddVertsForAABB3D(verts, indexes, AABB3(minsB, maxsD));
	AddVertsForAABB3D(verts, indexes, AABB3(minsB, maxsF));
	AddVertsForAABB3D(verts, indexes, AABB3(minsC, maxsD));
	AddVertsForAABB3D(verts, indexes, AABB3(minsC, maxsG));
	AddVertsForAABB3D(verts, indexes, AABB3(minsD, maxsH));
	AddVertsForAABB3D(verts, indexes, AABB3(minsE, maxsF));
	AddVertsForAABB3D(verts, indexes, AABB3(minsE, maxsG));
	AddVertsForAABB3D(verts, indexes, AABB3(minsF, maxsH));
	AddVertsForAABB3D(verts, indexes, AABB3(minsG, maxsH));
}
