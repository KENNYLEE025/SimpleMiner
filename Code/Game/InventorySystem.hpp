#pragma once

#include "Game/Block.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"

#include <string>
#include <vector>

class Player;
struct Vertex;

//-------------------------------------------------------------------------
struct InventorySlot
{
	unsigned char m_blockID = AIR;
	unsigned char m_variant = 0;

	int m_stackCount = 0;

	AABB2 m_buttonBounds;
	bool m_isHovered = false;
};

//-------------------------------------------------------------------------
class InventorySystem
{
public:
	InventorySystem() = default;
	InventorySystem(Player* owner);
	~InventorySystem();

	// Startup Helper Functions
	void			ImportBlocksToInventory_Default();

	// void Render_InventoryBackground() const;

	void			Update(float deltaSeconds);

	void			Update_InventoryHover();
	void			Update_PlayerSelection();
	void			Update_InventorySearch();

	// Updates called from Player
	void			Update_InventoryUI();
	void			Update_InventoryScrolling();
	void			Update_HotbarScrolling();

	void			SetHotbarSlot(int hotbarSlotIndex, unsigned char blockID, unsigned char variant, int stackCount);
	void			SetSearchText(std::string const& searchText);


	// Inventory Helper FUnctions

	// Selected Block Helper Functions
	unsigned char	GetSelectedBlockID() const;

	// Hotbar Helper Functions
	void					SetBlockIndexForHotbarSlot(int slotIndex);
	int						GetSelectedHotbarSlotIndex() const;
	InventorySlot const*	GetHotbarSlot(int slotIndex) const;
	InventorySlot*			GetHotbarSlot(int slotIndex);
	void					ChangeSelectedHotbarSlot(int mouseWheelDelta);

	std::vector<InventorySlot> const& GetInventorySlots() const;

	void Render() const;
	void Render_Hotbar() const;
	void Render_BlockList() const;

	unsigned char GetSelectedBlockVariant() const;

private:
	void InitializeHotbar();
	void ClearInventory();

public:
	static int constexpr HOTBAR_SLOT_COUNT = 9;

public:
	Player* m_player = nullptr;

	std::vector<InventorySlot> m_inventorySlots;

	// Search Variables
	std::vector<int> m_filteredInventorySlotIndexes;
	char m_searchBuffer[128] = {};						// Buffer from ImGUI for Search
	std::string m_searchText;							// Actual search

	InventorySlot m_hotbarSlots[HOTBAR_SLOT_COUNT];
	unsigned int m_startingInventoryIndex = 0;

	int m_selectedHotbarSlotIndex = 0;

	bool m_isOpen = false;

private:
	// Inventory Verts (27 slots for now, will expand more when scrolling feature is created)
	std::vector<Vertex> m_inventoryVerts;
	
private:
	Rgba8 const HOVER_COLOR = Rgba8(255, 255, 0, 127);
	Rgba8 const INVENTORY_BACKGROUND_COLOR = Rgba8(127, 127, 127, 127);
};