#pragma once

#include "Game/Block.hpp"

#include <vector>

class Player;

//-------------------------------------------------------------------------
struct InventorySlot
{
	unsigned char m_blockID = AIR;
	int m_stackCount = 0;

	bool IsEmpty() const
	{
		return m_blockID == AIR;
	}
};

//-------------------------------------------------------------------------
class InventorySystem
{
public:
	InventorySystem() = default;
	InventorySystem(Player* owner);
	~InventorySystem();

	void LoadBlocksToInventory_Default();

	// void Render_InventoryBackground() const;

	void Update(float deltaSeconds);

	void SelectHotbarSlot(int slotIndex);
	int GetGetSelectedHotbarSlotIndex() const;
	unsigned char GetSelectedBlockID() const;

	InventorySlot const* GetHotbarSlot(int slotIndex) const;
	InventorySlot* GetHotbarSlot(int slotIndex);

	std::vector<InventorySlot> const& GetInventorySlots() const;

	void Render() const;
	void Render_Hotbar() const;
	void Render_BlockList() const;

private:
	void InitializeHotbar();
	void ClearInventory();

	std::vector<unsigned char> GetDefaultBlockIDs() const;

public:
	static int constexpr HOTBAR_SLOT_COUNT = 9;


public:
	Player* m_player = nullptr;

	std::vector<InventorySlot> m_inventorySlots;
	InventorySlot m_hotbarSlots[HOTBAR_SLOT_COUNT];

	int m_selectedHotbarSlotIndex = 0;

	bool m_isOpen = false;
};