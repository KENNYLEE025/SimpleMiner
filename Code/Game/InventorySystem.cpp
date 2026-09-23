#include "Game/InventorySystem.hpp"

#include "Game/Block.hpp"

//-------------------------------------------------------------------------
InventorySystem::InventorySystem(Player* player)
	: m_player(player)
{
}

//-------------------------------------------------------------------------
InventorySystem::~InventorySystem()
{
}

//-------------------------------------------------------------------------
void InventorySystem::LoadBlocksToInventory_Default()
{
	ClearInventory();

	// Load from available blocks in XML
	m_blocks.push_back(new Block(1));
	m_blocks.push_back(new Block(2));
	m_blocks.push_back(new Block(3));
	m_blocks.push_back(new Block(4));
	m_blocks.push_back(new Block(5));
	m_blocks.push_back(new Block(7));
	m_blocks.push_back(new Block(9));
	m_blocks.push_back(new Block(11));
	m_blocks.push_back(new Block(12));
	m_blocks.push_back(new Block(13));
	m_blocks.push_back(new Block(14));
	m_blocks.push_back(new Block(15));
	m_blocks.push_back(new Block(16));
	m_blocks.push_back(new Block(17));
	m_blocks.push_back(new Block(18));
	m_blocks.push_back(new Block(49));
	m_blocks.push_back(new Block(56));
	m_blocks.push_back(new Block(79));
	m_blocks.push_back(new Block(89));
	m_blocks.push_back(new Block(98));
}

//-------------------------------------------------------------------------
void InventorySystem::LoadBlocksToInventory_Preset(std::vector<Block*> blocks)
{
	ClearInventory();
	for (Block* block : blocks)
	{
		m_blocks.push_back(block);
	}
}

//-------------------------------------------------------------------------
void InventorySystem::Render_InventoryBackground() const
{
	std::vector<Vertex> verts;
	// AddVertsForAABB2D(verts, )
}

//-------------------------------------------------------------------------
void InventorySystem::Render_Hotbar() const
{

}

//-------------------------------------------------------------------------
void InventorySystem::Render_BlockList() const
{
	if (!m_player)	return;
	if (!m_player->m_game)	return;
	Camera* screenCamera = m_player->m_game->m_screenCamera;
	if (!screenCamera)	return;

	std::vector<Vertex> verts;
	AABB2 screenCameraBox = AABB2(screenCamera->GetOrthoBottomLeft(), screenCamera->GetOrthoTopRight());
	
	AABB2 selectionClickBox = AABB2(Vec2(-1.f, -1.f), Vec2(1.f, 1.f));

	// North Face
	Vec3 north_tl = Vec3(-1.f, 0.5f, 0.f);
	Vec3 north_tr = Vec3::ZERO;
	Vec3 north_br = Vec3(0.f, -1.f, 0.f);
	Vec3 north_bl = Vec3(-1.f, -0.5f, 0.f);

	// Left Face
	Vec3 left_tl = Vec3::ZERO;
	Vec3 left_tr = Vec3(1.f, 0.5f, 0.f);
	Vec3 left_br = Vec3(1.f, -0.5f, 0.f);
	Vec3 left_bl = Vec3(0.f, -1.f, 0.f);

	// Top Face
	Vec3 top_tl = Vec3(0.f, 1.f, 0.f);
	Vec3 top_tr = Vec3(1.f, 0.5f, 0.f);
	Vec3 top_br = Vec3::ZERO;
	Vec3 top_bl = Vec3(-1.f, 0.5f, 0.f);

	// AddVertsForQuad3D
}

//-------------------------------------------------------------------------
void InventorySystem::ClearInventory()
{
	if (!m_blocks.empty())
	{
		for (Block* block : m_blocks)
		{
			delete block;
			block = nullptr;
		}

		m_blocks.clear();
	}
}