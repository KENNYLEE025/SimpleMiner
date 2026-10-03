#include "Game/InventorySystem.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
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
	std::vector<unsigned char> defaultBlockIDs = GetDefaultBlockIDs();

	for (int blockIndex = 0; blockIndex < (int)defaultBlockIDs.size(); blockIndex++)
	{
		InventorySlot slot;
		slot.m_blockID = defaultBlockIDs[blockIndex];
		slot.m_stackCount = -1;

		m_inventorySlots.push_back(slot);
	}

	Update_InventorySearch();
}

//-------------------------------------------------------------------------
void InventorySystem::SelectHotbarSlot(int slotIndex)
{
	if (slotIndex < 0)	return;
	if (slotIndex >= HOTBAR_SLOT_COUNT) return;

	m_selectedHotbarSlotIndex = slotIndex;
}

//-------------------------------------------------------------------------
void InventorySystem::Update_InventoryUI()
{
	m_inventoryVerts.clear();

	AABB2 selectionClickBox = AABB2(Vec2(-1.f, -1.f), Vec2(1.f, 1.f));
	float blockScale = 25.f;

	Camera* screenCamera = m_player->m_game->m_screenCamera;
	Vec3 cameraMins			= Vec3(screenCamera->GetOrthoBottomLeft().x, screenCamera->GetOrthoBottomLeft().y, 0.f);
	Vec3 cameraMaxs			= Vec3(screenCamera->GetOrthoTopRight().x, screenCamera->GetOrthoTopRight().y, 0.f);
	Vec3 screenCenter		= Vec3((cameraMaxs - cameraMins) * 0.5f);
	Vec2 screenCenterXY		= Vec2(screenCenter.x, screenCenter.y);

	SpriteSheet* spritesheet = m_player->m_game->m_world->m_spriteSheet;
	GUARANTEE_OR_DIE(spritesheet, "Spritesheet not found; make sure to import it to World.cpp");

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

	Rgba8 tbColor = Rgba8::WHITE;		// Top + Bottom Color
	Rgba8 weColor = Rgba8(230, 230, 230, 255);	// West + East Color
	Rgba8 nsColor = Rgba8(200, 200, 200, 255);	// North + South Color

	Vec2 spacing = Vec2(10.f, 10.f);

	int filteredIndex = 0;
	int filteredInventorySize = (int)m_filteredInventorySlotIndexes.size();

	float spritesPerRow = (float)spritesheet->GetSpritesPerRow();
	float spritesPerColumn = (float)spritesheet->GetSpritesPerColumn();
	
	float iconSize = blockScale * 2.f;

	for (int y = -1; y <= 1; y++)
	{
		for (int x = -4; x <= 4; x++)
		{
			if (filteredIndex >= filteredInventorySize)
			{
				g_engine->m_renderer->BindTexture(nullptr);
				return;
			}

			int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
			InventorySlot& inventorySlot = m_inventorySlots[inventoryIndex];
			unsigned char blockID = inventorySlot.m_blockID;

			BlockDefinition* blockDefinition = BlockDefinition::GetByID(blockID);
			if (!blockDefinition)
			{
				filteredIndex++;
				continue;
			}

			Vec2 northUVMins = Vec2((float)blockDefinition->m_northSpriteCoords.x / spritesPerRow, (float)blockDefinition->m_northSpriteCoords.y / spritesPerColumn);
			Vec2 northUVMaxs = Vec2(((float)blockDefinition->m_northSpriteCoords.x + 1.f) / spritesPerRow, ((float)blockDefinition->m_northSpriteCoords.y + 1.f) / spritesPerColumn);

			Vec2 westUVMins = Vec2((float)blockDefinition->m_westSpriteCoords.x / spritesPerRow, (float)blockDefinition->m_westSpriteCoords.y / spritesPerColumn);
			Vec2 westUVMaxs = Vec2(((float)blockDefinition->m_westSpriteCoords.x + 1.f) / spritesPerRow, ((float)blockDefinition->m_westSpriteCoords.y + 1.f) / spritesPerColumn);

			Vec2 topUVMins = Vec2((float)blockDefinition->m_topSpriteCoords.x / spritesPerRow, (float)blockDefinition->m_topSpriteCoords.y / spritesPerColumn);
			Vec2 topUVMaxs = Vec2(((float)blockDefinition->m_topSpriteCoords.x + 1.f) / spritesPerRow, ((float)blockDefinition->m_topSpriteCoords.y + 1.f) / spritesPerColumn);

			Vec3 offsetSpacing = Vec3((iconSize + spacing.x) * x, (iconSize + spacing.y) * y, 0.f);

			Vec3 bottomLeftPosition_left = left_bl + offsetSpacing;
			Vec3 bottomRightPosition_left = left_br + offsetSpacing;
			Vec3 topRightPosition_left = left_tr + offsetSpacing;
			Vec3 topLeftPosition_left = left_tl + offsetSpacing;

			Vec3 bottomLeftPosition_top = top_bl + offsetSpacing;
			Vec3 bottomRightPosition_top = top_br + offsetSpacing;
			Vec3 topRightPosition_top = top_tr + offsetSpacing;
			Vec3 topLeftPosition_top = top_tl + offsetSpacing;

			Vec3 bottomLeftPosition_north = north_bl + offsetSpacing;
			Vec3 bottomRightPosition_north = north_br + offsetSpacing;
			Vec3 topRightPosition_north = north_tr + offsetSpacing;
			Vec3 topLeftPosition_north = north_tl + offsetSpacing;

			Vec2 localBottomLeft = Vec2(-1.f, -1.f) * blockScale + screenCenterXY + Vec2(offsetSpacing.x, offsetSpacing.y);
			Vec2 localTopRight = Vec2(1.f, 1.f) * blockScale + screenCenterXY + Vec2(offsetSpacing.x, offsetSpacing.y);

			inventorySlot.m_buttonBounds = AABB2(localBottomLeft, localTopRight);

			AddVertsForQuad2D(m_inventoryVerts, bottomLeftPosition_left, bottomRightPosition_left, topRightPosition_left, topLeftPosition_left, weColor, AABB2(westUVMins, westUVMaxs) );
			AddVertsForQuad2D(m_inventoryVerts, bottomLeftPosition_top, bottomRightPosition_top, topRightPosition_top, topLeftPosition_top, tbColor, AABB2(topUVMins, topUVMaxs));
			AddVertsForQuad2D(m_inventoryVerts, bottomLeftPosition_north, bottomRightPosition_north, topRightPosition_north, topLeftPosition_north, nsColor, AABB2(northUVMins, northUVMaxs));

			filteredIndex++;
		}
	}

	g_engine->m_renderer->BindTexture(nullptr);
}

//-------------------------------------------------------------------------
int InventorySystem::GetSelectedHotbarSlotIndex() const
{
	return m_selectedHotbarSlotIndex;
}

//-------------------------------------------------------------------------
unsigned char InventorySystem::GetSelectedBlockID() const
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
void InventorySystem::ClearInventory()
{
	m_inventorySlots.clear();
}

//-------------------------------------------------------------------------
void InventorySystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (!m_isOpen)	return;
	if (!m_player) return;
	if (!m_player->m_game) return;

	Camera* camera = m_player->m_game->m_screenCamera;
	if (!camera) return;

	AABB2 screenBox = AABB2(camera->GetOrthoBottomLeft(), camera->GetOrthoTopRight());
	Vec2 normalizedMouseCursorPosition = g_engine->m_window->GetNormalizedMouseUV();
	Vec2 mousePosition = screenBox.GetPointAtUV(normalizedMouseCursorPosition);

	for (int slotIndex = 0; slotIndex < (int)m_inventorySlots.size(); slotIndex++)
	{
		m_inventorySlots[slotIndex].m_isHovered = false;
	}

	for (int filteredIndex = 0; filteredIndex < (int)m_filteredInventorySlotIndexes.size(); filteredIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];
		InventorySlot& slot = m_inventorySlots[inventoryIndex];
		slot.m_isHovered = slot.m_buttonBounds.IsPointInside(mousePosition);
	}

	Update_PlayerSelection();

	if (m_player->m_game->m_imGuiSystem)
	{
		m_player->m_game->m_imGuiSystem->Update_ImGui_InventorySearch();
	}
}

//-------------------------------------------------------------------------
void InventorySystem::Update_PlayerSelection()
{
	if (!m_isOpen)	return;

	int hoveredInventorySlotIndex = -1;

	for (int filteredIndex = 0; filteredIndex < (int)m_filteredInventorySlotIndexes.size(); filteredIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredIndex];

		if (m_inventorySlots[inventoryIndex].m_isHovered)
		{
			hoveredInventorySlotIndex = inventoryIndex;
			break;
		}
	}

	if (hoveredInventorySlotIndex == -1)	return;

	int hotbarSlotIndex = -1;

	if (g_engine->m_input->WasKeyJustPressed('1'))			hotbarSlotIndex = 0;
	else if (g_engine->m_input->WasKeyJustPressed('2'))		hotbarSlotIndex = 1;
	else if (g_engine->m_input->WasKeyJustPressed('3'))		hotbarSlotIndex = 2;
	else if (g_engine->m_input->WasKeyJustPressed('4'))		hotbarSlotIndex = 3;
	else if (g_engine->m_input->WasKeyJustPressed('5'))		hotbarSlotIndex = 4;
	else if (g_engine->m_input->WasKeyJustPressed('6'))		hotbarSlotIndex = 5;
	else if (g_engine->m_input->WasKeyJustPressed('7'))		hotbarSlotIndex = 6;
	else if (g_engine->m_input->WasKeyJustPressed('8'))		hotbarSlotIndex = 7;
	else if (g_engine->m_input->WasKeyJustPressed('9'))		hotbarSlotIndex = 8;

	if (hotbarSlotIndex == -1)	return;

	InventorySlot const& inventorySlot = m_inventorySlots[hoveredInventorySlotIndex];
	SetHotbarSlot(hotbarSlotIndex, inventorySlot.m_blockID, inventorySlot.m_stackCount);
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
void InventorySystem::SetHotbarSlot(int hotbarSlotIndex, unsigned char blockID, int stackCount)
{
	if (hotbarSlotIndex < 0)	return;
	if (hotbarSlotIndex >= HOTBAR_SLOT_COUNT)	return;

	m_hotbarSlots[hotbarSlotIndex].m_blockID = blockID;
	m_hotbarSlots[hotbarSlotIndex].m_stackCount = stackCount;
}

//-------------------------------------------------------------------------
void InventorySystem::SetSearchText(std::string const& searchText)
{
	m_searchText = searchText;
	Update_InventorySearch();
	Update_InventoryUI();
}

//-------------------------------------------------------------------------
void InventorySystem::Render() const
{
	if (!m_player)	return;
	if (!m_player->m_game)	return;
	if (m_isOpen)	Render_BlockList();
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
	if (!m_player->m_game->m_world)	return;

	Camera* screenCamera = m_player->m_game->m_screenCamera;
	if (!screenCamera)	return;

	SpriteSheet* spritesheet = m_player->m_game->m_world->m_spriteSheet;
	if (!spritesheet)	return;

	std::vector<Vertex> backgroundVerts;
	AABB2 screenCameraBox(screenCamera->GetOrthoBottomLeft(), screenCamera->GetOrthoTopRight());
	AddVertsForAABB2D(backgroundVerts, screenCameraBox, INVENTORY_BACKGROUND_COLOR);

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)backgroundVerts.size(), backgroundVerts.data());

	// Hover Highlights
	std::vector<Vertex> hoverVerts;

	for (int filteredSlotIndex = 0; filteredSlotIndex < (int)m_filteredInventorySlotIndexes.size(); filteredSlotIndex++)
	{
		int inventoryIndex = m_filteredInventorySlotIndexes[filteredSlotIndex];
		InventorySlot const& slot = m_inventorySlots[inventoryIndex];
		if (!slot.m_isHovered)		continue;
		
		AddVertsForAABB2D(hoverVerts, slot.m_buttonBounds, HOVER_COLOR);
	}

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)hoverVerts.size(), hoverVerts.data());

	// Block Icons
	g_engine->m_renderer->BindTexture(&spritesheet->GetTexture());
	g_engine->m_renderer->DrawVertexArray((int)m_inventoryVerts.size(), m_inventoryVerts.data());
	g_engine->m_renderer->BindTexture(nullptr);
}

//-------------------------------------------------------------------------
std::vector<unsigned char> InventorySystem::GetDefaultBlockIDs() const
{
	// If there are new blocks added, ensure that we have them here
	// TODO: Refactor to ensure consistency with BlockID's in Block.hpp
	std::vector<unsigned char> defaultBlockIDs =
	{
		AIR,
		STONE,
		GRASS_BLOCK,
		DIRT,
		COBBLESTONE,
		PLANK,
		BEDROCK,
		WATER,
		LAVA,
		SAND,
		GRAVEL,
		GOLD_ORE,
		IRON_ORE,
		COAL_ORE,
		WOOD,
		LEAVES,
		SPONGE,
		GLASS,
		LAPIS_ORE,
		LAPIS_BLOCK,
		SANDSTONE,
		WOOL,
		GOLD_BLOCK,
		OBSIDIAN,
		DIAMOND_ORE,
		ICE,
		GLOWSTONE,
		CHISELED_STONE_BRICKS
	};

	return defaultBlockIDs;
}