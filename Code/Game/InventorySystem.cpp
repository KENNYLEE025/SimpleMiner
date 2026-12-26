#include "Game/InventorySystem.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Game/Block.hpp"
#include "Game/Player.hpp"

//-------------------------------------------------------------------------
InventorySystem::InventorySystem(Player* player)
	: m_player(player)
{
	ImportBlocksToInventory_Default();
	InitializeHotbar();
}

//-------------------------------------------------------------------------
InventorySystem::~InventorySystem()
{
}

//-------------------------------------------------------------------------
void InventorySystem::ImportBlocksToInventory_Default()
{
	ClearInventory();
	
	for (BlockDefinition* blockDefinition : BlockDefinition::s_definitions)
	{
		if (!blockDefinition)	continue;
		if (blockDefinition->m_blockID == AIR)	continue;

		// Include the base block when variant zero has no separate entry.
		if (!blockDefinition->GetByVariant(0))
		{
			InventorySlot slot;

			slot.m_blockID = blockDefinition->m_blockID;
			slot.m_variant = 0;
			slot.m_stackCount = -1;

			m_inventorySlots.push_back(slot);
		}

		for (BlockVariantDefinition const& variantDefinition : blockDefinition->m_variants)
		{
			InventorySlot slot;
			slot.m_blockID = blockDefinition->m_blockID;
			slot.m_variant = variantDefinition.m_variant;
			slot.m_stackCount = -1;

			m_inventorySlots.push_back(slot);
		}
	}

	Update_InventorySearch();
}

//-------------------------------------------------------------------------
void InventorySystem::SelectHotbarSlot(int slotIndex)
{
	if (slotIndex < 0)						return;
	if (slotIndex >= HOTBAR_SLOT_COUNT)		return;

	m_selectedHotbarSlotIndex = slotIndex;
}

//-------------------------------------------------------------------------
bool InventorySystem::IsOpen() const
{
	return m_isOpen;
}

//-------------------------------------------------------------------------
void InventorySystem::OpenInventory()
{
	if (m_isOpen)	return;

	m_isOpen = true;
}

//-------------------------------------------------------------------------
void InventorySystem::CloseInventory()
{
	m_isOpen = false;
}

//-------------------------------------------------------------------------
void InventorySystem::ToggleInventory()
{
	if (IsOpen())
	{
		CloseInventory();
	}
	else
	{
		OpenInventory();
	}
}


//-------------------------------------------------------------------------
void InventorySystem::Update_HotbarScrolling()
{
	int mouseWheelDelta = g_engine->m_input->GetMouseWheelDelta();
	if (mouseWheelDelta != 0)
	{
		ChangeSelectedHotbarSlot(mouseWheelDelta);
	}
}

//-------------------------------------------------------------------------
int InventorySystem::GetSelectedHotbarSlotIndex() const
{
	return m_selectedHotbarSlotIndex;
}

//-------------------------------------------------------------------------
BlockID InventorySystem::GetSelectedBlockID() const
{
	InventorySlot const& selectedSlot = m_hotbarSlots[m_selectedHotbarSlotIndex];
	return selectedSlot.m_blockID;
}

//-------------------------------------------------------------------------
InventorySlot const* InventorySystem::GetHotbarSlot(int slotIndex) const
{
	if (slotIndex < 0 || slotIndex >= HOTBAR_SLOT_COUNT)
	{
		return nullptr;
	}

	return &m_hotbarSlots[slotIndex];
}

//-------------------------------------------------------------------------
InventorySlot* InventorySystem::GetHotbarSlot(int slotIndex)
{
	if (slotIndex < 0 || slotIndex >= HOTBAR_SLOT_COUNT)
	{
		return nullptr;
	}

	return &m_hotbarSlots[slotIndex];
}

//-------------------------------------------------------------------------
void InventorySystem::ChangeSelectedHotbarSlot(int mouseWheelDelta)
{
	if (mouseWheelDelta < 0)
	{
		m_selectedHotbarSlotIndex++;
		if (m_selectedHotbarSlotIndex >= HOTBAR_SLOT_COUNT)
		{
			m_selectedHotbarSlotIndex = 0;
		}
	}
	else if (mouseWheelDelta > 0)
	{
		m_selectedHotbarSlotIndex--;
		if (m_selectedHotbarSlotIndex < 0)
		{
			m_selectedHotbarSlotIndex = HOTBAR_SLOT_COUNT - 1;
		}
	}
}

//-------------------------------------------------------------------------
std::vector<InventorySlot> const& InventorySystem::GetInventorySlots() const
{
	return m_inventorySlots;
}

//-------------------------------------------------------------------------
void InventorySystem::InitializeHotbar()
{
	for (int slotIndex = 0; slotIndex < HOTBAR_SLOT_COUNT; slotIndex++)
	{
		m_hotbarSlots[slotIndex] = InventorySlot();
	}

	m_hotbarSlots[0].m_blockID = GLOWSTONE;
	m_hotbarSlots[0].m_stackCount = -1;

	m_hotbarSlots[1].m_blockID = COBBLESTONE;
	m_hotbarSlots[1].m_stackCount = -1;

	m_hotbarSlots[2].m_blockID = CHISELED_STONE_BRICKS;
	m_hotbarSlots[2].m_stackCount = -1;

	m_hotbarSlots[3].m_blockID = ICE;
	m_hotbarSlots[3].m_stackCount = -1;

	m_hotbarSlots[4].m_blockID = SANDSTONE;
	m_hotbarSlots[4].m_stackCount = -1;

	m_hotbarSlots[5].m_blockID = PLANK;
	m_hotbarSlots[5].m_stackCount = -1;

	m_hotbarSlots[6].m_blockID = GLASS;
	m_hotbarSlots[6].m_stackCount = -1;

	m_selectedHotbarSlotIndex = 0;
}

//-------------------------------------------------------------------------
void InventorySystem::ClearHotbar()
{
	for (int slotIndex = 0; slotIndex < HOTBAR_SLOT_COUNT; slotIndex++)
	{
		m_hotbarSlots[slotIndex] = InventorySlot();
	}

	m_hotbarSlots[0].m_blockID = AIR;
	m_hotbarSlots[0].m_stackCount = -1;

	m_hotbarSlots[1].m_blockID = AIR;
	m_hotbarSlots[1].m_stackCount = -1;

	m_hotbarSlots[2].m_blockID = AIR;
	m_hotbarSlots[2].m_stackCount = -1;

	m_hotbarSlots[3].m_blockID = AIR;
	m_hotbarSlots[3].m_stackCount = -1;

	m_hotbarSlots[4].m_blockID = AIR;
	m_hotbarSlots[4].m_stackCount = -1;

	m_hotbarSlots[5].m_blockID = AIR;
	m_hotbarSlots[5].m_stackCount = -1;

	m_hotbarSlots[6].m_blockID = AIR;
	m_hotbarSlots[6].m_stackCount = -1;

	m_hotbarSlots[7].m_blockID = AIR;
	m_hotbarSlots[7].m_stackCount = -1;

	m_hotbarSlots[8].m_blockID = AIR;
	m_hotbarSlots[8].m_stackCount = -1;

	m_selectedHotbarSlotIndex = 0;
}

//-------------------------------------------------------------------------
void InventorySystem::ClearInventory()
{
	m_inventorySlots.clear();
}


//-------------------------------------------------------------------------
void InventorySystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (!m_player) return;
	if (!m_player->m_game) return;

	if (m_isOpen) return;
	if (ImGui::GetIO().WantTextInput) return;

	if (m_player->m_game->m_isImGUIShown)
	{
		if (ImGui::GetIO().WantCaptureKeyboard) return;
		AABB2 viewport;
		if (!m_player->m_game->m_imGuiSystem->TryGetBrushViewport(viewport)) return;
	}
	Update_HotbarSelection();
	Update_HotbarScrolling();
}

//-------------------------------------------------------------------------
void InventorySystem::Update_InventorySearch()
{
	m_filteredInventorySlotIndexes.clear();

	for (int inventoryIndex = 0; inventoryIndex < (int)m_inventorySlots.size(); inventoryIndex++)
	{
		InventorySlot const& inventorySlot = m_inventorySlots[inventoryIndex];
		BlockDefinition* blockDefinition = BlockDefinition::GetByID(inventorySlot.m_blockID);
		if (!blockDefinition)	continue;

		std::string blockName = blockDefinition->m_name;
		BlockVariantDefinition const* variantDefinition = blockDefinition->GetByVariant(inventorySlot.m_variant);
		if (variantDefinition)
		{
			blockName = variantDefinition->m_name;
		}
		
		std::string searchText = m_searchText;

		for (int characterIndex = 0; characterIndex < (int)blockName.size(); characterIndex++)
		{
			blockName[characterIndex] = (char)tolower(blockName[characterIndex]);
		}

		for (int characterIndex = 0; characterIndex < (int)searchText.size(); characterIndex++)
		{
			searchText[characterIndex] = (char)tolower(searchText[characterIndex]);
		}

		// If no input was in the serach text OR if we actually found a match (npos = no position)
		if (searchText.empty() || blockName.find(searchText) != std::string::npos)
		{
			m_filteredInventorySlotIndexes.push_back(inventoryIndex);
		}
	}
}

//-------------------------------------------------------------------------
void InventorySystem::Update_HotbarSelection()
{
	int slotIndex = GetPressedHotbarSlotIndex();
	if (slotIndex == -1)	return;

	SelectHotbarSlot(slotIndex);
}

//-------------------------------------------------------------------------
void InventorySystem::SetHotbarSlot(int hotbarSlotIndex, BlockID blockID, unsigned char variant, int stackCount)
{
	if (hotbarSlotIndex < 0)	return;
	if (hotbarSlotIndex >= HOTBAR_SLOT_COUNT)	return;

	m_hotbarSlots[hotbarSlotIndex].m_blockID = blockID;
	m_hotbarSlots[hotbarSlotIndex].m_variant = variant;
	m_hotbarSlots[hotbarSlotIndex].m_stackCount = stackCount;
}

//-------------------------------------------------------------------------
void InventorySystem::PickBlock(BlockID blockID, unsigned char variant)
{
	for (int slotIndex = 0; slotIndex < HOTBAR_SLOT_COUNT; slotIndex++)
	{
		InventorySlot const& slot = m_hotbarSlots[slotIndex];
		if (slot.m_blockID != blockID || slot.m_variant != variant) continue;

		SelectHotbarSlot(slotIndex);
		return;
	}

	SetHotbarSlot(m_selectedHotbarSlotIndex, blockID, variant, -1);
}

//-------------------------------------------------------------------------
void InventorySystem::SetSearchText(std::string const& searchText)
{
	m_searchText = searchText;
	Update_InventorySearch();
}

//-------------------------------------------------------------------------
unsigned char InventorySystem::GetSelectedBlockVariant() const
{
	InventorySlot const& selectedSLot = m_hotbarSlots[m_selectedHotbarSlotIndex];
	return selectedSLot.m_variant;
}

//-------------------------------------------------------------------------
int InventorySystem::GetPressedHotbarSlotIndex() const
{
	if (g_engine->m_input->WasKeyJustPressed('1'))			return 0;
	else if (g_engine->m_input->WasKeyJustPressed('2'))		return 1;
	else if (g_engine->m_input->WasKeyJustPressed('3'))		return 2;
	else if (g_engine->m_input->WasKeyJustPressed('4'))		return 3;
	else if (g_engine->m_input->WasKeyJustPressed('5'))		return 4;
	else if (g_engine->m_input->WasKeyJustPressed('6'))		return 5;
	else if (g_engine->m_input->WasKeyJustPressed('7'))		return 6;
	else if (g_engine->m_input->WasKeyJustPressed('8'))		return 7;
	else if (g_engine->m_input->WasKeyJustPressed('9'))		return 8;
	return -1;
}

//-------------------------------------------------------------------------
void InventorySystem::AssignHoveredSlot(InventorySlot const& slot)
{
	if (ImGui::GetIO().WantTextInput || slot.m_blockID == AIR) return;
	int index = GetPressedHotbarSlotIndex();
	if (index < 0) return;

	SetHotbarSlot(index, slot.m_blockID, slot.m_variant, slot.m_stackCount);
	SelectHotbarSlot(index);
}

//-------------------------------------------------------------------------
void InventorySystem::ExchangeSlot(InventorySlot& slot)
{
	InventorySlot previous = slot;
	slot = m_cursorSlot;
	m_cursorSlot = previous;
}
