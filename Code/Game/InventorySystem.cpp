#include "Game/InventorySystem.hpp"

#include "Game/Block.hpp"

InventorySystem::InventorySystem(Player* player)
	: m_player(player)
{
}

InventorySystem::~InventorySystem()
{
}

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

void InventorySystem::LoadBlocksToInventory_Preset(std::vector<Block*> blocks)
{
	ClearInventory();
	for (Block* block : blocks)
	{
		m_blocks.push_back(block);
	}
}

void InventorySystem::Render_InventoryBackground() const
{

}

void InventorySystem::Render_Hotbar() const
{

}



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
