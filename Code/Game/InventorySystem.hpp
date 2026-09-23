#pragma once

#include "Game/Player.hpp"

#include <vector>

class Block;

//-------------------------------------------------------------------------
class InventorySystem : public Player
{
public:
	InventorySystem() = default;
	InventorySystem(Player* owner);
	~InventorySystem();

	void LoadBlocksToInventory_Default();
	void LoadBlocksToInventory_Preset(std::vector<Block*> blocks);

	void Render_InventoryBackground() const;

	void Update(float deltaSeconds);
	void Render() const;

	void Render_Hotbar() const;
	void Render_BlockList() const;

private:
	void ClearInventory();

public:

	Player* m_player = nullptr;
	std::vector<Block*> m_blocks;

	bool m_isOpen = false;
};