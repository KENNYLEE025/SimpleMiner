#pragma once

#include "Game/Block.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Core/Rgba8.hpp"

#include <string>
#include <vector>

class Player;
struct Vertex;

//-------------------------------------------------------------------------
static int constexpr INVENTORY_COLUMNS = 9;
static int constexpr INVENTORY_ROWS = 3;
static int constexpr INVENTORY_VISIBLE_SLOT_COUNT = INVENTORY_COLUMNS * INVENTORY_ROWS;

//-------------------------------------------------------------------------
struct InventorySlot
{
	BlockID m_blockID = AIR;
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

	void			Update(float deltaSeconds);

	// Inventory Toggle Helper Functions
	bool			IsOpen() const;
	void			Open();
	void			Close();
	void			ToggleOpen();

	void			SetHotbarSlot(int hotbarSlotIndex, BlockID blockID, unsigned char variant, int stackCount);
	void			SetSearchText(std::string const& searchText);

	// Selected Block Helper Functions
	BlockID			GetSelectedBlockID() const;

	// Hotbar Helper Functions
	void					SelectHotbarSlot(int slotIndex);
	int						GetSelectedHotbarSlotIndex() const;
	InventorySlot const*	GetHotbarSlot(int slotIndex) const;
	InventorySlot*			GetHotbarSlot(int slotIndex);
	void					ChangeSelectedHotbarSlot(int mouseWheelDelta);

	// All Slots in Inventory Helper Functions
	std::vector<InventorySlot> const& GetInventorySlots() const;

	// Hovered Slot Helper Functions
	InventorySlot*			GetHoveredInventorySlot();
	InventorySlot const*	GetHoveredInventorySlot() const;

	void				Render() const;
	void				Render_Hotbar() const;
	void				Render_InventoryInfoUI() const;
	void				Render_BlockList() const;
	void				Render_BlockInfoOnCursorHovered() const;

	unsigned char		GetSelectedBlockVariant() const;


	// Inventory Management Helper Functions
	void			InitializeHotbar();
	void			ClearHotbar();
	void			ClearInventory();

	Rgba8			GetInventoryFaceTint(Rgba8 const& inventoryTint, Rgba8 const& faceShade);

private:
	// Startup Helper Functions
	void			ImportBlocksToInventory_Default();

	// Update Functions
	void			Update_InventoryHover();
	void			Update_PlayerSelection();
	void			Update_InventorySearch();

	void			Update_HotbarSelection();

	// Updates called from Player
	void			Update_InventoryUI();
	void			Update_InventoryScrolling();
	void			Update_HotbarScrolling();

	int				GetPressedHotbarSlotIndex() const;

public:
	static int constexpr HOTBAR_SLOT_COUNT = 9;

public:
	Player* m_player = nullptr;

	std::vector<InventorySlot> m_inventorySlots;

	// Search Variables
	std::vector<int>	m_filteredInventorySlotIndexes;
	std::string			m_searchText;							// Actual search

private:
	// Inventory Verts (27 slots for now, will expand more when scrolling feature is created)
	std::vector<Vertex> m_inventoryVerts;
	std::vector<Vertex> m_aetherInventoryVerts;
	
	
	InventorySlot m_hotbarSlots[HOTBAR_SLOT_COUNT];
	unsigned int m_startingInventoryIndex = 0;

	int m_selectedHotbarSlotIndex = 0;
	
	bool m_isOpen = false;
	
private:
	Rgba8 const HOVER_COLOR = Rgba8(255, 255, 0, 127);
	Rgba8 const INVENTORY_BACKGROUND_COLOR = Rgba8(127, 127, 127, 127);
};