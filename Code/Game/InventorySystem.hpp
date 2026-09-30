#pragma once

#include "Game/Block.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"
#include <vector>

class Player;
struct Vertex;

//-------------------------------------------------------------------------
struct InventorySlot
{
	unsigned char m_blockID = AIR;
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
	void		ImportBlocksToInventory_Default();
	void		InitializeInventoryUI();

	// void Render_InventoryBackground() const;

	void Update(float deltaSeconds);
	void Update_PlayerSelection();

	void SetHotbarSlot(int hotbarSlotIndex, unsigned char blockID, int stackCount);

	// Selected Block Helper Functions
	void			SelectHotbarSlot(int slotIndex);
	int				GetSelectedHotbarSlotIndex() const;
	unsigned char	GetSelectedBlockID() const;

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

private:
	// Inventory Verts (27 slots for now, will expand more when scrolling feature is created)
	std::vector<Vertex> m_inventoryVerts;
	
private:
	Rgba8 const HOVER_COLOR = Rgba8(255, 255, 0, 127);
	Rgba8 const INVENTORY_BACKGROUND_COLOR = Rgba8(127, 127, 127, 127);
};