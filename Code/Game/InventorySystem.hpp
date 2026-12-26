#pragma once

#include "Game/Block.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"

#include <string>
#include <vector>

class Player;

//-------------------------------------------------------------------------
constexpr int INVENTORY_COLUMNS = 9;
constexpr int INVENTORY_ROWS = 3;
constexpr int INVENTORY_VISIBLE_SLOT_COUNT = INVENTORY_COLUMNS * INVENTORY_ROWS;
constexpr int HOTBAR_SLOT_COUNT = 9;

//-------------------------------------------------------------------------
struct InventorySlot
{
	BlockID m_blockID = AIR;
	unsigned char m_variant = 0;

	int m_stackCount = 0;
};

//-------------------------------------------------------------------------
class InventorySystem
{
public:
	InventorySystem() = default;
	InventorySystem(Player* owner);
	~InventorySystem();

	void								Update(float deltaSeconds);

	// Inventory Toggle Helper Functions
	bool								IsOpen() const;
	void								OpenInventory();
	void								CloseInventory();
	void								ToggleInventory();

	void								SetHotbarSlot(int hotbarSlotIndex, BlockID blockID, unsigned char variant, int stackCount);
	void								SetSearchText(std::string const& searchText);

	void								PickBlock(BlockID blockID, unsigned char variant);

	// Selected Block Helper Functions
	BlockID								GetSelectedBlockID() const;

	// Hotbar Helper Functions
	void								SelectHotbarSlot(int slotIndex);
	int									GetSelectedHotbarSlotIndex() const;
	InventorySlot const*				GetHotbarSlot(int slotIndex) const;
	InventorySlot*						GetHotbarSlot(int slotIndex);
	void								ChangeSelectedHotbarSlot(int mouseWheelDelta);

	// All Slots in Inventory Helper Functions
	std::vector<InventorySlot> const&	GetInventorySlots() const;

	unsigned char						GetSelectedBlockVariant() const;

	// Inventory Management Helper Functions
	void								InitializeHotbar();
	void								ClearHotbar();
	void								ClearInventory();

private:
	// Startup Helper Functions
	void								ImportBlocksToInventory_Default();

	// Update Functions
	void								Update_InventorySearch();
	void								Update_HotbarSelection();
	void								Update_HotbarScrolling();

	int									GetPressedHotbarSlotIndex() const;

public:


public:
	void AssignHoveredSlot(InventorySlot const& slot);
	void ExchangeSlot(InventorySlot& slot);
	InventorySlot m_storageSlots[INVENTORY_VISIBLE_SLOT_COUNT];
	InventorySlot m_cursorSlot;

	Player* m_player = nullptr;

	std::vector<InventorySlot> m_inventorySlots;

	// Search Variables
	std::vector<int>	m_filteredInventorySlotIndexes;
	std::string			m_searchText;							// Actual search

private:
	InventorySlot m_hotbarSlots[HOTBAR_SLOT_COUNT];

	int m_selectedHotbarSlotIndex = 0;
	
	bool m_isOpen = false;
	
};