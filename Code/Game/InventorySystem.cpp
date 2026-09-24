#include "Game/InventorySystem.hpp"

#include "Engine/Core/Engine.hpp"
#include "Game/Block.hpp"
#include "Game/Player.hpp"

//-------------------------------------------------------------------------
InventorySystem::InventorySystem(Player* player)
	: m_player(player)
{
	LoadBlocksToInventory_Default();
	InitializeHotbar();
}

//-------------------------------------------------------------------------
InventorySystem::~InventorySystem()
{
}

//-------------------------------------------------------------------------
void InventorySystem::LoadBlocksToInventory_Default()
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
}

//-------------------------------------------------------------------------
void InventorySystem::SelectHotbarSlot(int slotIndex)
{
	if (slotIndex < 0)	return;
	if (slotIndex >= HOTBAR_SLOT_COUNT) return;

	m_selectedHotbarSlotIndex = slotIndex;
}

int InventorySystem::GetGetSelectedHotbarSlotIndex() const
{
	return m_selectedHotbarSlotIndex;
}

unsigned char InventorySystem::GetSelectedBlockID() const
{
	InventorySlot const& selectedSlot = m_hotbarSlots[m_selectedHotbarSlotIndex];
	return selectedSlot.m_blockID;
}

InventorySlot const* InventorySystem::GetHotbarSlot(int slotIndex) const
{
	if (slotIndex < 0 || slotIndex >= HOTBAR_SLOT_COUNT)
	{
		return nullptr;
	}

	return &m_hotbarSlots[slotIndex];
}

InventorySlot* InventorySystem::GetHotbarSlot(int slotIndex)
{
	if (slotIndex < 0 || slotIndex >= HOTBAR_SLOT_COUNT)
	{
		return nullptr;
	}

	return &m_hotbarSlots[slotIndex];
}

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
	
	std::vector<Vertex> verts;
	AABB2 screenCameraBox = AABB2(screenCamera->GetOrthoBottomLeft(), screenCamera->GetOrthoTopRight());
	Vec3 screenCenter = Vec3((screenCameraBox.m_maxs.x - screenCameraBox.m_mins.x) * 0.5f, (screenCameraBox.m_maxs.y - screenCameraBox.m_mins.y) * 0.5f, 0.f);
	
	AABB2 selectionClickBox = AABB2(Vec2(-1.f, -1.f), Vec2(1.f, 1.f));
	float blockScale = 25.f;
	
	std::vector<Vertex> bgVerts;
	AddVertsForAABB2D(bgVerts, screenCameraBox, Rgba8(127, 127, 127, 127));
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)bgVerts.size(), bgVerts.data());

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

	std::vector<unsigned char> defaultBlockIDs = GetDefaultBlockIDs();
	int blockDefinitionIndex = 1;
	int blockDefinitionSize = (int)defaultBlockIDs.size();
	float spritesPerRow		= (float)spritesheet->GetSpritesPerRow();
	float spritesPerColumn	= (float)spritesheet->GetSpritesPerColumn();
	float iconSize = blockScale * 2.f;

	for (int y = -1; y <= 1; y++)
	{
		for (int x = -4; x <= 4; x++)
		{
			if (blockDefinitionIndex >= blockDefinitionSize)
			{
				g_engine->m_renderer->BindTexture(nullptr);
				return;
			}

			BlockDefinition* blockDefinition = BlockDefinition::GetByID(defaultBlockIDs[blockDefinitionIndex]);
			if (!blockDefinition)
			{
				blockDefinitionIndex++;
				continue;
			}

			Vec2 northUVMins = (Vec2((float)blockDefinition->m_northSpriteCoords.x / spritesPerRow, (float)blockDefinition->m_northSpriteCoords.y / spritesPerColumn));
			Vec2 northUVMaxs = (Vec2(((float)blockDefinition->m_northSpriteCoords.x + 1.f) / spritesPerRow, ((float)blockDefinition->m_northSpriteCoords.y + 1.f) / spritesPerColumn));

			Vec2 westUVMins = (Vec2((float)blockDefinition->m_westSpriteCoords.x / spritesPerRow, (float)blockDefinition->m_westSpriteCoords.y / spritesPerColumn));
			Vec2 westUVMaxs = (Vec2(((float)blockDefinition->m_westSpriteCoords.x + 1.f) / spritesPerRow, ((float)blockDefinition->m_westSpriteCoords.y + 1.f) / spritesPerColumn));

			Vec2 topUVMins = (Vec2((float)blockDefinition->m_topSpriteCoords.x / spritesPerRow, (float)blockDefinition->m_topSpriteCoords.y / spritesPerColumn));
			Vec2 topUVMaxs = (Vec2(((float)blockDefinition->m_topSpriteCoords.x + 1.f) / spritesPerRow, ((float)blockDefinition->m_topSpriteCoords.y + 1.f) / spritesPerColumn));

			Vec3 offsetSpacing = Vec3((iconSize + spacing.x) * x, (iconSize + spacing.y) * y, 0.f);

			AddVertsForQuad2D(verts, left_bl + offsetSpacing, left_br + offsetSpacing, left_tr + offsetSpacing, left_tl + offsetSpacing, weColor, AABB2(westUVMins, westUVMaxs));
			AddVertsForQuad2D(verts, top_bl + offsetSpacing, top_br + offsetSpacing, top_tr + offsetSpacing, top_tl + offsetSpacing, tbColor, AABB2(topUVMins, topUVMaxs));
			AddVertsForQuad2D(verts, north_bl + offsetSpacing, north_br + offsetSpacing, north_tr + offsetSpacing, north_tl + offsetSpacing, nsColor, AABB2(northUVMins, northUVMaxs));
			g_engine->m_renderer->BindTexture(&spritesheet->GetTexture());
			g_engine->m_renderer->DrawVertexArray((int)verts.size(), verts.data());
			blockDefinitionIndex++;
		}
	}

	g_engine->m_renderer->BindTexture(nullptr);
}

//-------------------------------------------------------------------------
void InventorySystem::ClearInventory()
{
	m_inventorySlots.clear();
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
		OBSIDIAN,
		DIAMOND_ORE,
		ICE,
		GLOWSTONE,
		CHISELED_STONE_BRICKS
	};

	return defaultBlockIDs;
}