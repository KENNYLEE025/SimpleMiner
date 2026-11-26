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

		// Non-variants check
		if (blockDefinition->m_variants.empty())
		{
			InventorySlot slot;

			slot.m_blockID = blockDefinition->m_blockID;
			slot.m_variant = 0;
			slot.m_stackCount = -1;

			m_inventorySlots.push_back(slot);
		}
		// Variant checks
		else
		{
			for (BlockVariantDefinition const& variantDefinition : blockDefinition->m_variants)
			{
				InventorySlot slot;
				slot.m_blockID = blockDefinition->m_blockID;
				slot.m_variant = variantDefinition.m_variant;
				slot.m_stackCount = -1;

				m_inventorySlots.push_back(slot);
			}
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
void InventorySystem::Update_InventoryUI()
{
	m_inventoryVerts.clear();
	m_aetherInventoryVerts.clear();

	if (!m_player)						return;
	if (!m_player->m_game)				return;

	World* world = m_player->m_game->m_world;
	if (!world)							return;

	Camera* screenCamera = m_player->m_game->m_screenCamera;
	if (!screenCamera)					return;

	AABB2 selectionClickBox = AABB2(Vec2(-1.f, -1.f), Vec2(1.f, 1.f));
	float blockScale = 25.f;

	Vec3 cameraMins = Vec3(screenCamera->GetOrthoBottomLeft().x, screenCamera->GetOrthoBottomLeft().y, 0.f);
	Vec3 cameraMaxs = Vec3(screenCamera->GetOrthoTopRight().x, screenCamera->GetOrthoTopRight().y, 0.f);
	Vec3 screenCenter = Vec3((cameraMaxs - cameraMins) * 0.5f);
	Vec2 screenCenterXY = Vec2(screenCenter.x, screenCenter.y);

	// North Face
	Vec3 north_tl = Vec3(-1.f, 0.5f, 0.f) * blockScale + screenCenter;
	Vec3 north_tr = Vec3::ZERO + screenCenter;
	Vec3 north_br = Vec3(0.f, -1.f, 0.f) * blockScale + screenCenter;
	Vec3 north_bl = Vec3(-1.f, -0.5f, 0.f) * blockScale + screenCenter;

	// Left Face
	Vec3 left_tl = Vec3::ZERO + screenCenter;
	Vec3 left_tr = Vec3(1.f, 0.5f, 0.f) * blockScale + screenCenter;
	Vec3 left_br = Vec3(1.f, -0.5f, 0.f) * blockScale + screenCenter;
	Vec3 left_bl = Vec3(0.f, -1.f, 0.f) * blockScale + screenCenter;

	// Top Face
	Vec3 top_tl = Vec3(0.f, 1.f, 0.f) * blockScale + screenCenter;
	Vec3 top_tr = Vec3(1.f, 0.5f, 0.f) * blockScale + screenCenter;
	Vec3 top_br = Vec3::ZERO + screenCenter;
	Vec3 top_bl = Vec3(-1.f, 0.5f, 0.f) * blockScale + screenCenter;

	Rgba8 tbColor = Rgba8::WHITE;                // Top + Bottom Color
	Rgba8 weColor = Rgba8(230, 230, 230, 255);   // West + East Color
	Rgba8 nsColor = Rgba8(200, 200, 200, 255);   // North + South Color

	Vec2 spacing = Vec2(10.f, 10.f);

	int filteredIndex = (int)m_startingInventoryIndex;
	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();

	float iconSize = blockScale * 2.f;

	for (int y = 1; y >= -1; y--)
	{
		for (int x = -4; x <= 4; x++)
		{
			if (filteredIndex >= filteredInventorySize)
			{
				return;
			}

			int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
			InventorySlot& inventorySlot = m_inventorySlots[inventoryIndex];
			BlockID blockID = inventorySlot.m_blockID;

			BlockDefinition* blockDefinition = BlockDefinition::GetByID(blockID);
			SpriteSheet const* spritesheet = world->GetBlockSpriteSheet(blockID);
			if (!blockDefinition || !spritesheet)
			{
				filteredIndex++;
				continue;
			}

			BlockVariantDefinition const* variantDefinition = blockDefinition->GetByVariant(inventorySlot.m_variant);

			// Inventory Tint
			BlockInventoryTint const* inventoryTint = &blockDefinition->m_inventoryTint;

			if (variantDefinition)
			{
				inventoryTint = &variantDefinition->m_inventoryTint;
			}

			Rgba8 topColor = GetInventoryFaceTint(inventoryTint->m_topTint, tbColor);
			Rgba8 westColor = GetInventoryFaceTint(inventoryTint->m_westTint, weColor);
			Rgba8 northColor = GetInventoryFaceTint(inventoryTint->m_northTint, nsColor);

			float spritesPerRow = (float)spritesheet->GetSpritesPerRow();
			float spritesPerColumn = (float)spritesheet->GetSpritesPerColumn();

			// Sprite Coordinates
			IntVec2 northSpriteCoords = blockDefinition->m_northSpriteCoords;
			IntVec2 westSpriteCoords = blockDefinition->m_westSpriteCoords;
			IntVec2 topSpriteCoords = blockDefinition->m_topSpriteCoords;

			if (variantDefinition)
			{
				northSpriteCoords = variantDefinition->m_northSpriteCoords;
				westSpriteCoords = variantDefinition->m_westSpriteCoords;
				topSpriteCoords = variantDefinition->m_topSpriteCoords;
			}

			Vec2 northUVMins = Vec2((float)northSpriteCoords.x / spritesPerRow, (float)northSpriteCoords.y / spritesPerColumn);
			Vec2 northUVMaxs = Vec2(((float)northSpriteCoords.x + 1.f) / spritesPerRow, ((float)northSpriteCoords.y + 1.f) / spritesPerColumn);

			Vec2 westUVMins = Vec2((float)westSpriteCoords.x / spritesPerRow, (float)westSpriteCoords.y / spritesPerColumn);
			Vec2 westUVMaxs = Vec2(((float)westSpriteCoords.x + 1.f) / spritesPerRow, ((float)westSpriteCoords.y + 1.f) / spritesPerColumn);

			Vec2 topUVMins = Vec2((float)topSpriteCoords.x / spritesPerRow, (float)topSpriteCoords.y / spritesPerColumn);
			Vec2 topUVMaxs = Vec2(((float)topSpriteCoords.x + 1.f) / spritesPerRow, ((float)topSpriteCoords.y + 1.f) / spritesPerColumn);

			//-------------------------------------------------------------------------
			// Inventory Side Overlay
			//-------------------------------------------------------------------------
			IntVec2 overlaySpriteCoords = blockDefinition->m_inventorySideOverlaySpriteCoords;
			bool hasInventorySideOverlay = overlaySpriteCoords.x >= 0 && overlaySpriteCoords.y >= 0 && overlaySpriteCoords.x < (int)spritesPerRow && overlaySpriteCoords.y < (int)spritesPerColumn;

			Vec2 overlayUVMins = Vec2::ZERO;
			Vec2 overlayUVMaxs = Vec2::ZERO;

			Rgba8 westOverlayColor = Rgba8::WHITE;
			Rgba8 northOverlayColor = Rgba8::WHITE;

			if (hasInventorySideOverlay)
			{
				overlayUVMins = Vec2((float)overlaySpriteCoords.x / spritesPerRow, (float)overlaySpriteCoords.y / spritesPerColumn);
				overlayUVMaxs = Vec2(((float)overlaySpriteCoords.x + 1.f) / spritesPerRow, ((float)overlaySpriteCoords.y + 1.f) / spritesPerColumn);

				westOverlayColor = GetInventoryFaceTint(inventoryTint->m_topTint, weColor);
				northOverlayColor = GetInventoryFaceTint(inventoryTint->m_topTint, nsColor);
			}

			// Inventory Icon Positions
			Vec3 offsetSpacing = Vec3((iconSize + spacing.x) * x, (iconSize + spacing.y) * y, 0.f);

			Vec3 bottomLeftPosition_left	= left_bl + offsetSpacing;
			Vec3 bottomRightPosition_left	= left_br + offsetSpacing;
			Vec3 topRightPosition_left		= left_tr + offsetSpacing;
			Vec3 topLeftPosition_left		= left_tl + offsetSpacing;

			Vec3 bottomLeftPosition_top		= top_bl + offsetSpacing;
			Vec3 bottomRightPosition_top	= top_br + offsetSpacing;
			Vec3 topRightPosition_top		= top_tr + offsetSpacing;
			Vec3 topLeftPosition_top		= top_tl + offsetSpacing;

			Vec3 bottomLeftPosition_north	= north_bl + offsetSpacing;
			Vec3 bottomRightPosition_north	= north_br + offsetSpacing;
			Vec3 topRightPosition_north		= north_tr + offsetSpacing;
			Vec3 topLeftPosition_north		= north_tl + offsetSpacing;

			Vec2 localBottomLeft			= Vec2(-1.f, -1.f) * blockScale + screenCenterXY + Vec2(offsetSpacing.x, offsetSpacing.y);
			Vec2 localTopRight				= Vec2(1.f, 1.f) * blockScale + screenCenterXY + Vec2(offsetSpacing.x, offsetSpacing.y);

			inventorySlot.m_buttonBounds = AABB2(localBottomLeft, localTopRight);

			std::vector<Vertex>& iconVerts = spritesheet == world->m_aetherSpriteSheet ? m_aetherInventoryVerts : m_inventoryVerts;

			// West Face - Base + Overlay
			AddVertsForQuad2D(iconVerts, bottomLeftPosition_left, bottomRightPosition_left, topRightPosition_left, topLeftPosition_left, westColor, AABB2(westUVMins, westUVMaxs));
			if (hasInventorySideOverlay)
			{
				AddVertsForQuad2D(iconVerts, bottomLeftPosition_left, bottomRightPosition_left, topRightPosition_left, topLeftPosition_left, westOverlayColor, AABB2(overlayUVMins, overlayUVMaxs));
			}

			// Top Face 
			AddVertsForQuad2D(iconVerts, bottomLeftPosition_top, bottomRightPosition_top, topRightPosition_top, topLeftPosition_top, topColor, AABB2(topUVMins, topUVMaxs));

			// North Face - Base + Overlay
			AddVertsForQuad2D(iconVerts, bottomLeftPosition_north, bottomRightPosition_north, topRightPosition_north, topLeftPosition_north, northColor, AABB2(northUVMins, northUVMaxs));

			// North Face
			if (hasInventorySideOverlay)
			{
				AddVertsForQuad2D(iconVerts, bottomLeftPosition_north, bottomRightPosition_north, topRightPosition_north, topLeftPosition_north, northOverlayColor, AABB2(overlayUVMins, overlayUVMaxs));
			}

			filteredIndex++;
		}
	}
}

//-------------------------------------------------------------------------
bool InventorySystem::IsOpen() const
{
	return m_isOpen;
}

//-------------------------------------------------------------------------
void InventorySystem::Open()
{
	if (m_isOpen)	return;

	m_isOpen = true;
	m_startingInventoryIndex = 0;
	Update_InventoryUI();
}

//-------------------------------------------------------------------------
void InventorySystem::Close()
{
	m_isOpen = false;
}

//-------------------------------------------------------------------------
void InventorySystem::ToggleOpen()
{
	if (IsOpen())
	{
		Close();
	}
	else
	{
		Open();
	}
}

//-------------------------------------------------------------------------
void InventorySystem::Update_InventoryScrolling()
{
	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();

	if (filteredInventorySize <= INVENTORY_VISIBLE_SLOT_COUNT)
	{
		m_startingInventoryIndex = 0;
		return;
	}

	int mouseWheelDelta = g_engine->m_input->GetMouseWheelDelta();

	bool scrollUp	= mouseWheelDelta > 0 || g_engine->m_input->WasKeyJustPressed(KEYCODE_UPARROW);
	bool scrollDown = mouseWheelDelta < 0 || g_engine->m_input->WasKeyJustPressed(KEYCODE_DOWNARROW);

	if (!scrollUp && !scrollDown)	return;

	int maxStartingIndex = filteredInventorySize - INVENTORY_VISIBLE_SLOT_COUNT;

	if (scrollDown)
	{
		m_startingInventoryIndex += INVENTORY_COLUMNS;

		if ((int)m_startingInventoryIndex > maxStartingIndex)
		{
			m_startingInventoryIndex = maxStartingIndex;
		}
	}
	else if (scrollUp)
	{
		if (m_startingInventoryIndex >= INVENTORY_COLUMNS)
		{
			m_startingInventoryIndex -= INVENTORY_COLUMNS;
		}
		else
		{
			m_startingInventoryIndex = 0;
		}
	}

	Update_InventoryUI();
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
InventorySlot* InventorySystem::GetHoveredInventorySlot()
{
	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();
	int visibleEndIndex = (int)m_startingInventoryIndex + INVENTORY_VISIBLE_SLOT_COUNT;

	if (visibleEndIndex > filteredInventorySize)
	{
		visibleEndIndex = filteredInventorySize;
	}

	for (int filteredIndex = (int)m_startingInventoryIndex; filteredIndex < visibleEndIndex; filteredIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
		InventorySlot& slot = m_inventorySlots[inventoryIndex];

		if (slot.m_isHovered)
		{
			return &slot;
		}
	}

	return nullptr;
}

//-------------------------------------------------------------------------
InventorySlot const* InventorySystem::GetHoveredInventorySlot() const
{
	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();
	int visibleEndIndex = (int)m_startingInventoryIndex + INVENTORY_VISIBLE_SLOT_COUNT;

	if (visibleEndIndex > filteredInventorySize)
	{
		visibleEndIndex = filteredInventorySize;
	}

	for (int filteredIndex = (int)m_startingInventoryIndex; filteredIndex < visibleEndIndex; filteredIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
		InventorySlot const& slot = m_inventorySlots[inventoryIndex];

		if (slot.m_isHovered)
		{
			return &slot;
		}
	}

	return nullptr;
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
Rgba8 InventorySystem::GetInventoryFaceTint(Rgba8 const& inventoryTint, Rgba8 const& faceShade)
{
	Rgba8 result;

	result.r = (unsigned char)((int)inventoryTint.r * (int)faceShade.r / 255);
	result.g = (unsigned char)((int)inventoryTint.g * (int)faceShade.g / 255);
	result.b = (unsigned char)((int)inventoryTint.b * (int)faceShade.b / 255);
	result.a = inventoryTint.a;

	return result;
}

//-------------------------------------------------------------------------
void InventorySystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (!m_player) return;
	if (!m_player->m_game) return;

	if (m_isOpen)
	{
		Update_InventoryScrolling();
		Update_InventoryHover();
		Update_PlayerSelection();
		return;
	}

	Update_HotbarSelection();
	Update_HotbarScrolling();
}

//-------------------------------------------------------------------------
void InventorySystem::Update_InventoryHover()
{
	Camera* camera = m_player->m_game->m_screenCamera;
	if (!camera) return;

	AABB2 screenBox = AABB2(camera->GetOrthoBottomLeft(), camera->GetOrthoTopRight());
	Vec2 normalizedMouseCursorPosition = g_engine->m_window->GetNormalizedMouseUV();
	Vec2 mousePosition = screenBox.GetPointAtUV(normalizedMouseCursorPosition);

	// Clear Inventory Hover States
	for (int slotIndex = 0; slotIndex < (int)m_inventorySlots.size(); slotIndex++)
	{
		m_inventorySlots[slotIndex].m_isHovered = false;
	}

	
	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();
	int visibleEndIndex = (int)m_startingInventoryIndex + INVENTORY_VISIBLE_SLOT_COUNT;

	if (visibleEndIndex > filteredInventorySize)
	{
		visibleEndIndex = filteredInventorySize;
	}

	// Update Inventory Hover States
	for (int filteredIndex = (int)m_startingInventoryIndex; filteredIndex < visibleEndIndex; filteredIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
		InventorySlot& slot = m_inventorySlots[inventoryIndex];
		slot.m_isHovered = slot.m_buttonBounds.IsPointInside(mousePosition);
	}
}

//-------------------------------------------------------------------------
void InventorySystem::Update_PlayerSelection()
{
	if (!m_isOpen)	return;

	InventorySlot const* hoveredSlot = GetHoveredInventorySlot();
	if (!hoveredSlot)	return;

	int hotbarSlotIndex = GetPressedHotbarSlotIndex();
	if (hotbarSlotIndex == -1)	return;

	SetHotbarSlot(hotbarSlotIndex, hoveredSlot->m_blockID, hoveredSlot->m_variant, hoveredSlot->m_stackCount);
	m_selectedHotbarSlotIndex = hotbarSlotIndex;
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
void InventorySystem::SetSearchText(std::string const& searchText)
{
	m_searchText = searchText;
	m_startingInventoryIndex = 0;
	Update_InventorySearch();
	Update_InventoryUI();
}

//-------------------------------------------------------------------------
void InventorySystem::Render() const
{
	if (!m_player)	return;
	if (!m_player->m_game)	return;
	
	if (m_isOpen)
	{
		Render_BlockList();
		Render_InventoryInfoUI();
		Render_BlockInfoOnCursorHovered();
	}
}

//-------------------------------------------------------------------------
void InventorySystem::Render_Hotbar() const
{

}

//-------------------------------------------------------------------------
void InventorySystem::Render_InventoryInfoUI() const
{
	if (!m_player)	return;
	if (!m_player->m_game)	return;
	if (!m_player->m_game->m_world)	return;

	BitmapFont* font = m_player->m_game->GetBitmapFont();
	if (!font) return;

	std::vector<Vertex> verts;

	Camera* screenCamera = m_player->m_game->m_screenCamera;

	Vec2 inventoryUIInfoPosition = Vec2(screenCamera->GetOrthoTopRight().x * 0.4f, screenCamera->GetOrthoTopRight().y * 0.75f);
	Vec2 navigationInfoPosition = Vec2(screenCamera->GetOrthoTopRight().x * 0.4f, screenCamera->GetOrthoTopRight().y * 0.7f);

	font->AddVertsForText2D(verts, "Inventory: Press 1-9 to add to hotbar.", inventoryUIInfoPosition, 10.f);
	font->AddVertsForText2D(verts, "Arrow Up+Down / Mouse Wheel: Scroll", navigationInfoPosition, 10.f);

	g_engine->m_renderer->BindTexture(&font->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
	
	g_engine->m_renderer->BindTexture(nullptr);
}

//-------------------------------------------------------------------------
void InventorySystem::Render_BlockList() const
{
	if (!m_player)						return;
	if (!m_player->m_game)				return;
	
	World* world = m_player->m_game->m_world;
	if (!world)							return;

	Camera* screenCamera = m_player->m_game->m_screenCamera;
	if (!screenCamera)					return;

	std::vector<Vertex> backgroundVerts;
	AABB2 screenCameraBox(screenCamera->GetOrthoBottomLeft(), screenCamera->GetOrthoTopRight());
	AddVertsForAABB2D(backgroundVerts, screenCameraBox, INVENTORY_BACKGROUND_COLOR);

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)backgroundVerts.size(), backgroundVerts.data());

	// Hover Highlights
	std::vector<Vertex> hoverVerts;

	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();
	int visibleEndIndex = (int)m_startingInventoryIndex + INVENTORY_VISIBLE_SLOT_COUNT;

	if (visibleEndIndex > filteredInventorySize)
	{
		visibleEndIndex = filteredInventorySize;
	}

	for (int filteredIndex = (int)m_startingInventoryIndex; filteredIndex < visibleEndIndex; filteredIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
		InventorySlot const& slot = m_inventorySlots[inventoryIndex];
		if (!slot.m_isHovered)		continue;
		
		AddVertsForAABB2D(hoverVerts, slot.m_buttonBounds, HOVER_COLOR);
	}

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)hoverVerts.size(), hoverVerts.data());

	// Block Icons
	SpriteSheet const* vanillaSpriteSheet = world->m_spriteSheet;
	if (vanillaSpriteSheet && !m_inventoryVerts.empty())
	{
		g_engine->m_renderer->BindTexture(&vanillaSpriteSheet->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)m_inventoryVerts.size(), m_inventoryVerts.data());
	}

	SpriteSheet const* aetherSpriteSheet = world->m_aetherSpriteSheet;
	if (aetherSpriteSheet && !m_aetherInventoryVerts.empty())
	{
		g_engine->m_renderer->BindTexture(&aetherSpriteSheet->GetTexture());
		g_engine->m_renderer->DrawVertexArray((int)m_aetherInventoryVerts.size(), m_aetherInventoryVerts.data());
	}

	g_engine->m_renderer->BindTexture(nullptr);
}

//-------------------------------------------------------------------------
void InventorySystem::Render_BlockInfoOnCursorHovered() const
{
	if (!m_player)					return;
	if (!m_player->m_game)			return;
	if (!m_player->m_game->m_world) return;

	Camera* camera = m_player->m_game->m_screenCamera;
	if (!camera)					return;

	InventorySlot const* hoveredSlot = GetHoveredInventorySlot();
	if (!hoveredSlot)				return;

	BlockDefinition* blockDefinition = BlockDefinition::GetByID(hoveredSlot->m_blockID);
	if (!blockDefinition)			return;

	std::string blockName = blockDefinition->m_name;

	BlockVariantDefinition const* variantDefinition = blockDefinition->GetByVariant(hoveredSlot->m_variant);
	if (variantDefinition)
	{
		blockName = variantDefinition->m_name;
	}

	std::string blockIDText = Stringf("ID: %i:%i", (int)hoveredSlot->m_blockID, (int)hoveredSlot->m_variant);

	// Get Mouse Position In Screen Space
	AABB2 screenBox = AABB2(camera->GetOrthoBottomLeft(), camera->GetOrthoTopRight());
	Vec2 normalizedMouseCursorPosition = g_engine->m_window->GetNormalizedMouseUV();
	Vec2 mousePosition = screenBox.GetPointAtUV(normalizedMouseCursorPosition);

	// Bitmap Font
	BitmapFont* font = m_player->m_game->GetBitmapFont();
	if (!font) return;

	float textHeight = 16.f;
	float padding = 6.f;
	float lineSpacing = 3.f;

	float nameWidth = font->GetTextWidth(textHeight, blockName);
	float idWidth	= font->GetTextWidth(textHeight, blockIDText);

	float textWidth = nameWidth;
	if (idWidth > textWidth)
	{
		textWidth = idWidth;
	}

	float tooltipWidth = textWidth + padding * 2.f;
	float tooltipHeight = textHeight * 2.f + lineSpacing + padding * 2.f;

	// Position Tooltip Below And To The Right Of Cursor
	Vec2 tooltipTopLeft = mousePosition + Vec2(12.f, -12.f);
	Vec2 tooltipMins = Vec2(tooltipTopLeft.x, tooltipTopLeft.y - tooltipHeight);
	Vec2 tooltipMaxs = Vec2(tooltipTopLeft.x + tooltipWidth, tooltipTopLeft.y);

	// Clamp Tooltip To Screen
	if (tooltipMaxs.x > screenBox.m_maxs.x)
	{
		float correction = tooltipMaxs.x - screenBox.m_maxs.x;
		tooltipMins.x -= correction;
		tooltipMaxs.x -= correction;
	}

	if (tooltipMins.x < screenBox.m_mins.x)
	{
		float correction = screenBox.m_mins.x - tooltipMins.x;
		tooltipMins.x += correction;
		tooltipMaxs.x += correction;
	}

	if (tooltipMins.y < screenBox.m_mins.y)
	{
		float correction = screenBox.m_mins.y - tooltipMins.y;
		tooltipMins.y += correction;
		tooltipMaxs.y += correction;
	}

	if (tooltipMaxs.y > screenBox.m_maxs.y)
	{
		float correction = tooltipMaxs.y - screenBox.m_maxs.y;
		tooltipMins.y -= correction;
		tooltipMaxs.y -= correction;
	}

	AABB2 tooltipBounds = AABB2(tooltipMins, tooltipMaxs);

	// Render Tooltip Background
	std::vector<Vertex> backgroundVerts;
	Rgba8 tooltipBackground = Rgba8(16, 0, 16, 230);

	AddVertsForAABB2D(backgroundVerts, tooltipBounds, tooltipBackground);

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)backgroundVerts.size(), backgroundVerts.data());

	// Render Tooltip Text
	std::vector<Vertex> textVerts;

	Vec2 namePosition = Vec2(tooltipMins.x + padding, tooltipMaxs.y - padding - textHeight);
	Vec2 idPosition = Vec2(tooltipMins.x + padding, namePosition.y - textHeight - lineSpacing);

	font->AddVertsForText2D(textVerts, blockName, namePosition, textHeight, Rgba8::WHITE);
	font->AddVertsForText2D(textVerts, blockIDText, idPosition, textHeight, Rgba8(170, 170, 170, 255));

	g_engine->m_renderer->BindTexture(&font->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)textVerts.size(), textVerts.data());
	g_engine->m_renderer->BindTexture(nullptr);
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