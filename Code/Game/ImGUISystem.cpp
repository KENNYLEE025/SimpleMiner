#include "Game/ImGUISystem.hpp"

#include "Game/App.hpp"
#include "Game/BlockPattern.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/ErrorWarningAssert.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/MathUtils.hpp"

#include "ThirdParty/ImGui/imgui_internal.h"
#include "ThirdParty/ImGui/ImGuiFileDialog.h"
#include "ThirdParty/IconFontCpp/IconsFontAwesome6.h"

#include <filesystem>
#include <fstream>

constexpr char const* EXPORT_RULESETS_DIALOG_KEY = "ExportRulesetsDialogKey";

#pragma region Static Helper Functions
//-----------------------------------------------------------------------------------------------
static ImU32 GetImGuiInventoryColor(Rgba8 const& tint, int shade)
{
	return IM_COL32((int)tint.r * shade / 255, (int)tint.g * shade / 255, (int)tint.b * shade / 255, tint.a);
}

//-----------------------------------------------------------------------------------------------
static void AddImGuiInventoryFace(ImDrawList* drawList, ImTextureID textureID, ImVec2 const& bottomLeft, ImVec2 const& bottomRight, ImVec2 const& topRight, ImVec2 const& topLeft, IntVec2 const& spriteCoords, IntVec2 const& atlasDimensions, ImU32 color)
{
	// Positions are passed in the same BL, BR, TR, TL order as AddVertsForQuad2D.
	// Convert the inventory's bottom-left UV convention to ImGui's top-left UVs.

	float uBottom = (float)spriteCoords.x / (float)atlasDimensions.x;
	float uTop = (float)(spriteCoords.x + 1) / (float)atlasDimensions.x;
	float vBottom = 1.f - (float)spriteCoords.y / (float)atlasDimensions.y;
	float vTop = 1.f - (float)(spriteCoords.y + 1) / (float)atlasDimensions.y;
	drawList->AddImageQuad(textureID, bottomLeft, bottomRight, topRight, topLeft, ImVec2(uBottom, vBottom), ImVec2(uTop, vBottom), ImVec2(uTop, vTop), ImVec2(uBottom, vTop), color);
}

//-----------------------------------------------------------------------------------------------
static void DrawImGuiInventoryBlock(World const* world, ImTextureID textureID, IntVec2 atlasDimensions, BlockID blockID, unsigned char variant, ImVec2 const& center, float halfSize)
{
	if (blockID == AIR || halfSize <= 0.f)						return;

	// Validate modded Block IDs if applicable
	if (blockID > 255)
	{
		SpriteSheet const* spriteSheet = world ? world->GetBlockSpriteSheet(blockID) : nullptr;
		if (!spriteSheet) return;

		Texture const& texture = spriteSheet->GetTexture();
		ID3D11ShaderResourceView* shaderResourceView = texture.GetShaderResourceView();
		if (!shaderResourceView) return;

		atlasDimensions = IntVec2(spriteSheet->GetSpritesPerRow(), spriteSheet->GetSpritesPerColumn());
		textureID = (ImTextureID)(intptr_t)shaderResourceView;
	}

	if (atlasDimensions.x <= 0 || atlasDimensions.y <= 0)		return;

	BlockDefinition const* definition = BlockDefinition::GetByID(blockID);
	if (!definition)			return;

	BlockVariantDefinition const* variantDefinition = definition->GetByVariant(variant);

	IntVec2 topCoords = definition->m_topSpriteCoords;
	IntVec2 westCoords = definition->m_westSpriteCoords;
	IntVec2 northCoords = definition->m_northSpriteCoords;
	BlockInventoryTint const* tint = &definition->m_inventoryTint;

	if (variantDefinition)
	{
		topCoords = variantDefinition->m_topSpriteCoords;
		westCoords = variantDefinition->m_westSpriteCoords;
		northCoords = variantDefinition->m_northSpriteCoords;
		tint = &variantDefinition->m_inventoryTint;
	}

	// ImGui screen coordinates increase downward.
	ImVec2 top			= ImVec2(center.x, center.y - halfSize);
	ImVec2 leftTop		= ImVec2(center.x - halfSize, center.y - halfSize * 0.5f);
	ImVec2 rightTop		= ImVec2(center.x + halfSize, center.y - halfSize * 0.5f);
	ImVec2 middle		= ImVec2(center.x, center.y);
	ImVec2 leftBottom	= ImVec2(center.x - halfSize, center.y + halfSize * 0.5f);
	ImVec2 rightBottom	= ImVec2(center.x + halfSize, center.y + halfSize * 0.5f);
	ImVec2 bottom		= ImVec2(center.x, center.y + halfSize);

	ImDrawList* drawList = ImGui::GetWindowDrawList();

	// The west texture is visible on the right-hand face.
	ImU32 westTint = GetImGuiInventoryColor(tint->m_westTint, 230);
	AddImGuiInventoryFace(drawList, textureID, bottom, rightBottom, rightTop, middle, westCoords, atlasDimensions, westTint);

	IntVec2 overlayCoords = definition->m_inventorySideOverlaySpriteCoords;

	bool hasOverlay = overlayCoords.x >= 0 && overlayCoords.y >= 0 && overlayCoords.x < atlasDimensions.x && overlayCoords.y < atlasDimensions.y;
	if (hasOverlay)
	{
		ImU32 topTintOverlay = GetImGuiInventoryColor(tint->m_topTint, 230);
		AddImGuiInventoryFace(drawList, textureID, bottom, rightBottom, rightTop, middle, overlayCoords, atlasDimensions, topTintOverlay);
	}

	ImU32 topTint = GetImGuiInventoryColor(tint->m_topTint, 255);
	AddImGuiInventoryFace(drawList, textureID, leftTop, middle, rightTop, top, topCoords, atlasDimensions, topTint);

	ImU32 northTint = GetImGuiInventoryColor(tint->m_northTint, 200);
	AddImGuiInventoryFace(drawList, textureID, leftBottom, bottom, middle, leftTop, northCoords, atlasDimensions, northTint);

	if (hasOverlay)
	{
		ImU32 northTintOverlay = GetImGuiInventoryColor(tint->m_topTint, 200);
		AddImGuiInventoryFace(drawList, textureID, leftBottom, bottom, middle, leftTop, overlayCoords, atlasDimensions, northTintOverlay);
	}
}
#pragma endregion Static Helper Functions

//-----------------------------------------------------------------------------------------------
ImGUISystem::ImGUISystem(Game* owner)
	: m_owner(owner)
{
	InitializeFonts();
	Update_ImGuiStyle();
}

//-----------------------------------------------------------------------------------------------
ImGUISystem::~ImGUISystem()
{
	ImGui::GetStyle() = m_baseStyle;
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::InitializeFonts()
{
	ImGuiIO& io = ImGui::GetIO();
	m_regularFont = io.Fonts->AddFontFromFileTTF(IM_GUI_REGULAR_FONT_TTF, FONT_SIZE);

	if (!m_regularFont)
	{
		m_regularFont = io.Fonts->AddFontDefault();
	}

	ImFontConfig iconConfig;
	iconConfig.MergeMode = true;
	iconConfig.PixelSnapH = true;
	iconConfig.GlyphMinAdvanceX = FONT_SIZE;

	static ImWchar const iconRanges[] =
	{
		ICON_MIN_FA,
		ICON_MAX_16_FA,
		0
	};

	ImFont* iconFont = io.Fonts->AddFontFromFileTTF(ICON_FONTS, FONT_SIZE, &iconConfig, iconRanges);

	GUARANTEE_OR_DIE(iconFont != nullptr, "Icon fonts not loaded");

	m_boldFont		= io.Fonts->AddFontFromFileTTF(IM_GUI_BOLD_FONT_TTF, FONT_SIZE);
	m_headingFont	= io.Fonts->AddFontFromFileTTF(IM_GUI_HEADER_FONT_TTF, FONT_SIZE);
	io.FontDefault	= m_regularFont;
	ImGui::GetStyle().FontSizeBase = FONT_SIZE;
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGuiStyle()
{
	ImGuiStyle& style = ImGui::GetStyle();
	style.Colors[ImGuiCol_WindowBg]			= ConvertRgba8ToVec4(Rgba8(25, 25, 50, 255));
	style.Colors[ImGuiCol_TitleBg]			= ConvertRgba8ToVec4(Rgba8(37, 37, 75, 255));
	style.Colors[ImGuiCol_TitleBgActive]	= ConvertRgba8ToVec4(Rgba8(50, 50, 100, 255));
	style.Colors[ImGuiCol_FrameBg]			= ConvertRgba8ToVec4(Rgba8(50, 50, 100, 255));
	style.Colors[ImGuiCol_FrameBgHovered]	= ConvertRgba8ToVec4(Rgba8(100, 100, 100, 255));
	style.Colors[ImGuiCol_FrameBgActive]	= ConvertRgba8ToVec4(Rgba8(75, 75, 75, 255));
	style.Colors[ImGuiCol_Header]			= ConvertRgba8ToVec4(Rgba8(50, 50, 100, 255));
	style.Colors[ImGuiCol_HeaderHovered]	= ConvertRgba8ToVec4(Rgba8(125, 125, 255, 255));
	style.Colors[ImGuiCol_HeaderActive]		= ConvertRgba8ToVec4(Rgba8(75, 75, 75, 255));
	style.Colors[ImGuiCol_Button]			= ConvertRgba8ToVec4(Rgba8(50, 50, 75, 255));
	style.Colors[ImGuiCol_ButtonHovered]	= ConvertRgba8ToVec4(Rgba8(100, 100, 150, 255));
	style.Colors[ImGuiCol_ButtonActive]		= ConvertRgba8ToVec4(Rgba8(75, 75, 130, 255));
	
	m_baseStyle = style;
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_UISize()
{
	if (m_appliedUISizePercent == m_uiSizePercent)		return;

	float scale = (float)m_uiSizePercent * 0.01f;
	ImGuiStyle& style = ImGui::GetStyle();
	style = m_baseStyle;
	style.ScaleAllSizes(scale);
	style.FontScaleMain = scale;
	style.MouseCursorScale = m_baseStyle.MouseCursorScale;

	m_appliedUISizePercent = m_uiSizePercent;
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);

	if (!m_owner)				return;
	if (!m_owner->m_player)		return;

	if (m_wasEditorShown && !m_owner->m_isImGUIShown)
	{
		CloseEditorDialog();
	}
	
	m_wasEditorShown = m_owner->m_isImGUIShown;

	if (g_engine->m_console->IsOpen())
	{
		if (!m_owner->m_isImGUIShown) return;

		ImGui::GetIO().ClearInputKeys();
		ImGui::GetIO().ClearInputMouse();
		ImGui::ClearActiveID();
		Update_EditorUI();
		return;
	}

	InventorySystem* inventorySystem = m_owner->m_player->m_inventorySystem;
	if (m_owner->m_isImGUIShown)
	{
		if (!inventorySystem || !inventorySystem->IsOpen())
		{
			Update_SaveSchematicShortcut();
		}

		Update_EditorUI();
		return;
	}

	Update_ImGUI_WindowPopups();
	if (inventorySystem && inventorySystem->IsOpen())
	{
		Update_InventoryUI();
		return;
	}

	Update_SaveSchematicShortcut();
	Update_GameplayUI();
}

#pragma region Update_MainFramework
//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_EditorUI()
{
	Update_MainMenuBar();
	if (!m_owner->m_isImGUIShown)
	{
		CloseEditorDialog();
		return;
	}

	Update_ImGUI_Docker();
	Update_ImGUI_WindowPopups();
	Update_ImGUI_Docker_History();
	Update_ImGUI_Docker_Clipboard();
	Update_ImGUI_Docker_SecondaryViewport();

	Player* player = m_owner->m_player;
	if (!player)				return;

	Camera& worldCamera = player->GetCamera();
	AABB2 worldViewport = m_owner->m_mainViewportSpace == VIEWPORT_WORLD ? GetMainViewport() : GetSecondaryViewport();
	ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	float worldWidth = (worldViewport.m_maxs.x - worldViewport.m_mins.x) * displaySize.x;
	float worldHeight = (worldViewport.m_maxs.y - worldViewport.m_mins.y) * displaySize.y;
	worldCamera.SetViewport(worldViewport);
	if (worldWidth > 0.f && worldHeight > 0.f)
	{
		worldCamera.SetPerspectiveAspect(worldWidth / worldHeight);
	}

	Update_ImGUI_WorldGenerationSettings();
	Update_ImGui_Rulesets();

	Update_ImGUI_BrushSettingsInfo();

	Update_ImGUI_SelectionSettingsInfo();
	Update_ImGUI_TransformControls();
	Update_StampTool();
	Update_ImGUI_Hotbar();

	InventorySystem* inventorySystem = player->m_inventorySystem;
	if (inventorySystem && inventorySystem->IsOpen())
	{
		Update_InventoryUI();
		return;
	}

	if (g_engine->m_console->IsOpen()) return;
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Middle) && CanUseWorldEditInput())
	{
		AABB2 viewport;
		if (TryGetBrushViewport(viewport))
		{
			ImVec2 mouse = ImGui::GetMousePos();
			BlockRaycastResult hit = player->RaycastLookAtBlock(viewport, Vec2(mouse.x, mouse.y), SELECTION_BLOCK_RANGE);
			player->PickLookAtBlock(hit);
		}
	}
	if (m_inspectToolActive && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && CanUseWorldEditInput())
	{
		AABB2 viewport;
		if (TryGetBrushViewport(viewport))
		{
			ImVec2 mouse = ImGui::GetMousePos();
			m_inspectedBlock = player->RaycastLookAtBlock(viewport, Vec2(mouse.x, mouse.y), SELECTION_BLOCK_RANGE);
		}
	}
	if (m_transformMode == 0 && !m_inspectToolActive)
	{
		Update_BrushPainting();
		Update_SelectionInteraction();
	}
	else
	{
		player->CancelBrushPainting();
	}

	Update_WorldEditShortcuts();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_WindowPopups()
{
	if (m_isWindowPopupDialogEnabled && g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC))
	{
		CloseEditorDialog();
		g_engine->m_input->HandleKeyReleased(KEYCODE_ESC);
		return;
	}

	Update_ImGUI_ImportSchematicWindow();
	Update_ImGUI_SaveSchematicWindow();
	Update_ImGUI_ExportRulesetsWindow();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_ImportSchematicWindow()
{
	if (!m_owner)																return;
	if (!ImGuiFileDialog::Instance()->IsOpened(IMPORT_SCHEMATIC_DIALOG_KEY))	return;

	if (!m_owner->m_isImGUIShown)
	{
		ImGuiLayoutContext layoutContext	= GetImGuiLayoutContext(*m_owner->m_screenCamera);
		Vec2 cameraSize						= layoutContext.m_uiDimensions;
		Vec2 dialogPosition					= Vec2(cameraSize.x * 0.25f, cameraSize.y * 0.75f);
		ImGui_SetNextFileDialogBounds(dialogPosition, cameraSize * 0.5f);
	}

	if (ImGuiFileDialog::Instance()->Display(IMPORT_SCHEMATIC_DIALOG_KEY))
	{
		if (ImGuiFileDialog::Instance()->IsOk())
		{
			std::string filePath = ImGuiFileDialog::Instance()->GetFilePathName();
			
			SchematicManager* schematicManager = m_owner->m_editorSystem->m_schematicManager;
			if (!schematicManager)
			{
				g_engine->m_console->AddLine("ERROR: SchematicManager is not initialized", DevConsole::COLOR_ERROR);
			}
			else
			{
				schematicManager->LoadSchematic(filePath);
			}
		}
		CloseEditorDialog();
	}
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_SaveSchematicWindow()
{
	if (!m_owner)															return;
	if (!ImGuiFileDialog::Instance()->IsOpened(SAVE_SCHEMATIC_DIALOG_KEY))	return;

	if (!m_owner->m_isImGUIShown)
	{
		ImGuiLayoutContext layoutContext	= GetImGuiLayoutContext(*m_owner->m_screenCamera);
		Vec2 cameraSize						= layoutContext.m_uiDimensions;
		Vec2 dialogPosition					= Vec2(cameraSize.x * 0.25f, cameraSize.y * 0.75f);
		ImGui_SetNextFileDialogBounds(dialogPosition, cameraSize * 0.5f);
	}

	if (ImGuiFileDialog::Instance()->Display(SAVE_SCHEMATIC_DIALOG_KEY))
	{
		if (ImGuiFileDialog::Instance()->IsOk())
		{
			std::string selectedPath = ImGuiFileDialog::Instance()->GetFilePathName();
			std::error_code pathError;
			std::filesystem::path filePath = std::filesystem::absolute(selectedPath, pathError);

			SchematicManager* schematicManager = m_owner->m_editorSystem->m_schematicManager;
			if (pathError)
			{
				g_engine->m_console->AddLine("ERROR: Invalid schematic path: " + pathError.message(), DevConsole::COLOR_ERROR);
			}
			else if (!schematicManager)
			{
				g_engine->m_console->AddLine("ERROR: SchematicManager is not initialized", DevConsole::COLOR_ERROR);
			}
			else
			{
				schematicManager->ExportSchematic(filePath.string());
			}
		}
		CloseEditorDialog();
	}
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_SaveSchematicShortcut()
{
	if (m_isWindowPopupDialogEnabled || ImGui::GetIO().WantTextInput)								return;
	if (ImGui::IsAnyItemActive() || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))			return;
	if (g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON))									return;
	if (g_engine->m_input->IsKeyDown(KEYCODE_LALT) || g_engine->m_input->IsKeyDown(KEYCODE_RALT))	return;
	if (!g_engine->m_input->IsKeyDown(KEYCODE_CONTROL) && !g_engine->m_input->IsKeyDown(KEYCODE_LCONTROL) && !g_engine->m_input->IsKeyDown(KEYCODE_RCONTROL)) return;
	if (!g_engine->m_input->WasKeyJustPressed('S')) return;

	OpenSaveSchematicDialog();
}

//-------------------------------------------------------------------------
void ImGUISystem::OpenSaveSchematicDialog()
{
	if (!m_owner)							return;
	if (m_isWindowPopupDialogEnabled)		return;
	if (g_engine->m_console->IsOpen())		return;
	
	ClipboardManager* clipboardManager = m_owner->m_editorSystem->m_clipboardManager;
	if (!clipboardManager || !clipboardManager->HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Copy a selection before saving a schematic", DevConsole::COLOR_ERROR);
		return;
	}

	// Valid file directory (if an error is returned, mark as invalid)
	std::error_code directoryError;
	std::filesystem::create_directories(SCHEMATIC_DEFAULT_FILE_PATH, directoryError);
	if (directoryError)
	{
		g_engine->m_console->AddLine("ERROR: Cannot create schematic directory: " + directoryError.message(), DevConsole::COLOR_ERROR);
		return;
	}

	IGFD::FileDialogConfig dialogConfig;
	dialogConfig.path = SCHEMATIC_DEFAULT_FILE_PATH;
	dialogConfig.flags |= ImGuiFileDialogFlags_ConfirmOverwrite;
	if (!m_owner->m_isImGUIShown)
	{
		dialogConfig.flags |= ImGuiFileDialogFlags_Modal;
	}
	
	ImGuiFileDialog::Instance()->OpenDialog(SAVE_SCHEMATIC_DIALOG_KEY, "Save Schematic", SCHEMATIC_TAG_FILE_EXTENSION, dialogConfig);
	m_isWindowPopupDialogEnabled = true;
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_ExportRulesetsWindow()
{
	if (!ImGuiFileDialog::Instance()->IsOpened(EXPORT_RULESETS_DIALOG_KEY))		return;

	if (!m_owner->m_isImGUIShown)
	{
		ImGuiLayoutContext layoutContext	= GetImGuiLayoutContext(*m_owner->m_screenCamera);
		Vec2 cameraSize						= layoutContext.m_uiDimensions;
		Vec2 uiPosition						= Vec2(cameraSize.x * 0.25f, cameraSize.y * 0.75f);
		Vec2 uiSize							= cameraSize * 0.5f;
		ImGui_SetNextFileDialogBounds(uiPosition, uiSize);
	}

	if (!ImGuiFileDialog::Instance()->Display(EXPORT_RULESETS_DIALOG_KEY)) return;
	if (ImGuiFileDialog::Instance()->IsOk())
	{
		ExportRulesets(ImGuiFileDialog::Instance()->GetFilePathName());
	}

	CloseEditorDialog();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_InventoryUI()
{
	Update_ImGui_Inventory();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_GameplayUI()
{
	Update_ImGui_BlockInfoWidget();
	Update_ImGUI_Hotbar();
}
#pragma endregion Update_MainFramework

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_BlockInfoWidget()
{
	Player* player = m_owner->m_player;
	if (!player)					return;

	BlockRaycastResult raycastResult = player->m_blockRaycastResult;
	if (!raycastResult.m_didImpact) return;

	ImGuiViewport const* viewport = ImGui::GetMainViewport();
	float margin = 12.f;
	ImVec2 position = ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - margin, viewport->WorkPos.y + margin);

	ImGui::SetNextWindowPos(position, ImGuiCond_Always, ImVec2(1.f, 0.f));

	ImGuiWindowFlags windowFlags = ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoDocking;

	if (!ImGui::Begin("Block Info", nullptr, windowFlags))
	{
		ImGui::End();
		return;
	}

	Update_BlockProperties(raycastResult);
	ImGui::End();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_BlockProperties(BlockRaycastResult const& raycastResult)
{
	if (!m_owner)					return;
	if (!m_owner->m_world)			return;
	if (!raycastResult.m_didImpact) return;

	IntVec3 impactCoords = raycastResult.m_impactBlockCoords;
	BlockInfo blockInfo = m_owner->m_world->GetBlockAtLocalCoords(impactCoords);
	if (!blockInfo.m_isValid)		return;

	BlockIterator blockIterator = m_owner->m_world->GetBlockIteratorAtGlobalCoords(impactCoords);
	Chunk* chunk = blockIterator.m_chunk;

	TerrainColumnData const* terrainData = nullptr;
	BlockMetadata const* blockMetadata = nullptr;

	if (chunk)
	{
		terrainData = chunk->GetTerrainColumnData(impactCoords);
		blockMetadata = chunk->GetBlockMetadata(blockIterator.m_index);
	}

	// Block Information
	ImGui::Text("Name: %s", blockInfo.m_blockName.c_str());
	ImGui::Text("ID: %i:%i", (int)blockInfo.m_blockID, (int)blockInfo.m_variant);
	ImGui::Text("Coordinates: %i, %i, %i", blockInfo.m_worldCoords.x, blockInfo.m_worldCoords.y, blockInfo.m_worldCoords.z);
	ImGui::Text("Solid: %s", blockInfo.m_isSolid ? "true" : "false");
	ImGui::Text("Opaque: %s", blockInfo.m_isOpaque ? "true" : "false");
	ImGui::Text("Visible: %s", blockInfo.m_isVisible ? "true" : "false");
	ImGui::Separator();

	Block* targetBlock = blockIterator.GetBlock();
	ImGui::TextUnformatted("Lighting (0-15)");
	if (targetBlock)
	{
		ImGui::Text("Target indoor: %i | outdoor: %i", (int)targetBlock->GetIndoorLight(), (int)targetBlock->GetOutdoorLight());
		ImGui::Text("Emitted indoor: %i", (int)targetBlock->GetLightEmitted());
		ImGui::Text("Sky: %s | Light dirty: %s", targetBlock->IsSky() ? "true" : "false", targetBlock->IsLightDirty() ? "true" : "false");
	}

	BlockIterator faceIterator = m_owner->m_world->GetBlockIteratorAtGlobalCoords(raycastResult.m_previousBlockCoords);
	Block* faceBlock = faceIterator.GetBlock();
	if (faceBlock)
	{
		ImGui::Text("Outside face indoor: %i | outdoor: %i", (int)faceBlock->GetIndoorLight(), (int)faceBlock->GetOutdoorLight());
	}
	else
	{
		ImGui::TextUnformatted("Outside face: unavailable");
	}

	ImGui::Separator();

	// Raycast Information
	ImGui::Text("Impact Coords: %i, %i, %i", raycastResult.m_impactBlockCoords.x, raycastResult.m_impactBlockCoords.y, raycastResult.m_impactBlockCoords.z);
	ImGui::Text("Previous Coords: %i, %i, %i", raycastResult.m_previousBlockCoords.x, raycastResult.m_previousBlockCoords.y, raycastResult.m_previousBlockCoords.z);
	ImGui::Separator();

	// Terrain Information
	if (terrainData)
	{
		ImGui::Text("Continentalness Category: %i", (int)terrainData->m_continentalnessCategory);
		ImGui::Text("Erosion Category: E%i", (int)terrainData->m_erosionCategory);
		ImGui::Text("Temperature Category: T%i", (int)terrainData->m_temperatureCategory);
		ImGui::Text("Humidity Category: H%i", (int)terrainData->m_humidityCategory);
		ImGui::Text("Peaks and Valleys Category: %i", (int)terrainData->m_peaksAndValleysCategory);
		ImGui::Separator();

		ImGui::Text("Biome: %s", terrainData->m_biome.c_str());
		ImGui::Text("Biome Type ID: %i", (int)terrainData->m_biomeType);
		ImGui::Separator();

		ImGui::Text("Temperature: %.3f", terrainData->m_temperature);
		ImGui::Text("Humidity: %.3f", terrainData->m_humidity);
		ImGui::Text("Terrain Height: %i", terrainData->m_terrainHeight);
		ImGui::Text("Dirt Depth: %i", terrainData->m_dirtDepth);
		ImGui::Separator();

		ImGui::Text("Density: %.3f", terrainData->m_density);
		ImGui::Text("Continentalness: %.3f", terrainData->m_continentalness);
		ImGui::Text("Erosion: %.3f", terrainData->m_erosion);
		ImGui::Text("Weirdness: %.3f", terrainData->m_weirdness);
		ImGui::Text("Peaks and Valleys: %.3f", terrainData->m_peaksAndValleys);
	}
	else
	{
		ImGui::TextDisabled("No terrain column data available");
	}
	ImGui::Separator();

	// Block Metadata
	if (blockMetadata != nullptr)
	{
		ImGui::Text("Tint: %i, %i, %i, %i", blockMetadata->m_tint.r, blockMetadata->m_tint.g, blockMetadata->m_tint.b, blockMetadata->m_tint.a);
		ImGui::Text("North Rotation: %i", (int)blockMetadata->m_localNorthRotation);
		ImGui::Text("South Rotation: %i", (int)blockMetadata->m_localSouthRotation);
		ImGui::Text("West Rotation: %i", (int)blockMetadata->m_localWestRotation);
		ImGui::Text("East Rotation: %i", (int)blockMetadata->m_localEastRotation);
		ImGui::Text("Top Rotation: %i", (int)blockMetadata->m_localTopRotation);
		ImGui::Text("Bottom Rotation: %i", (int)blockMetadata->m_localBottomRotation);
	}
	else
	{
		ImGui::TextDisabled("No metadata override");
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker()
{
	ImGuiViewport* viewport				= ImGui::GetMainViewport();
	ImGuiID				dockspaceID		= ImGui::GetID("VoxelEngine Dockspace");
	ImGuiDockNodeFlags	dockspaceFlags	= ImGuiDockNodeFlags_PassthruCentralNode | ImGuiDockNodeFlags_NoDockingOverCentralNode | ImGuiDockNodeFlags_NoUndocking;

	// Build the initial layout before submitting the host.
	if (!m_isDockerInitialized)
	{
		ImGui::DockBuilderRemoveNode(dockspaceID);
		ImGui::DockBuilderAddNode(dockspaceID, ImGuiDockNodeFlags_DockSpace | dockspaceFlags);
		ImGui::DockBuilderSetNodeSize(dockspaceID, viewport->Size);

		ImGuiID dockIDMain = dockspaceID;
		ImGuiID dockIDLeft = 0;
		ImGuiID dockIDRight = 0;

		// Left side vertical split
		ImGui::DockBuilderSplitNode(dockIDMain, ImGuiDir_Left, 0.20f, &dockIDLeft, &dockIDMain);

		// Right side vertical split
		ImGui::DockBuilderSplitNode(dockIDMain, ImGuiDir_Right, 0.20f, &dockIDRight, &dockIDMain);

		ImGuiID dockIDHotbar = 0;
		ImGui::DockBuilderSplitNode(dockIDMain, ImGuiDir_Down, 0.12f, &dockIDHotbar, &dockIDMain);

		// Components on Left and Bottom
		ImGuiID dockIDTopLeft = 0;
		ImGuiID dockIDBottomLeft = 0;
		ImGuiID dockIDTopRight = 0;
		ImGuiID dockIDBottomRight = 0;

		// Top Left + Bottom Left equal horizontal split on the left side docker
		ImGui::DockBuilderSplitNode(dockIDLeft, ImGuiDir_Up, 0.50f, &dockIDTopLeft, &dockIDBottomLeft);

		// Top Right + Bottom Right equal horizontal split on right side of docker
		ImGui::DockBuilderSplitNode(dockIDRight, ImGuiDir_Up, 0.50f, &dockIDTopRight, &dockIDBottomRight);

		// Populate Docker structure for content
		ImGui::DockBuilderDockWindow("Properties", dockIDTopLeft);
		ImGui::DockBuilderDockWindow("Brush Settings", dockIDTopLeft);
		ImGui::DockBuilderDockWindow("Selection Settings", dockIDTopLeft);
		ImGui::DockBuilderDockWindow("Transform Properties", dockIDTopLeft);
		ImGui::DockBuilderDockWindow("Selection Editor###SecondaryViewport", dockIDBottomLeft);
		ImGui::DockBuilderDockWindow("Tools", dockIDTopRight);
		ImGui::DockBuilderDockWindow("World Generation Settings", dockIDTopRight);
		ImGui::DockBuilderDockWindow("Rulesets", dockIDTopRight);
		ImGui::DockBuilderDockWindow("History", dockIDBottomRight);
		ImGui::DockBuilderDockWindow("Clipboard", dockIDBottomRight);
		ImGui::DockBuilderDockWindow("Stamp", dockIDTopRight);
		ImGui::DockBuilderDockWindow("Hotbar###EditorHotbar", dockIDHotbar);
		ImGui::DockBuilderDockWindow(("Choose Schematic##" + IMPORT_SCHEMATIC_DIALOG_KEY).c_str(), dockIDBottomRight);
		ImGui::DockBuilderDockWindow(("Save Schematic##" + SAVE_SCHEMATIC_DIALOG_KEY).c_str(), dockIDBottomRight);
		ImGui::DockBuilderDockWindow((std::string("Export Rulesets##") + EXPORT_RULESETS_DIALOG_KEY).c_str(), dockIDTopRight);

		// Finish docker
		ImGui::DockBuilderFinish(dockspaceID);
		m_isDockerInitialized = true;
	}

	ImGui::DockSpaceOverViewport(dockspaceID, viewport, dockspaceFlags);

	// Center area reserved for the world camera
	ImGuiDockNode* centralNode = ImGui::DockBuilderGetCentralNode(dockspaceID);
	if (centralNode)
	{
		Vec2 viewportMins = Vec2(centralNode->Pos.x, centralNode->Pos.y);
		Vec2 viewportMaxs(centralNode->Pos.x + centralNode->Size.x, centralNode->Pos.y + centralNode->Size.y);
		m_mainViewport = AABB2(viewportMins, viewportMaxs);
	}

	// Submit windows
	if (ImGui::Begin("Properties"))
	{
		Update_BlockProperties(m_inspectedBlock);
	}
	ImGui::End();

	Update_ImGUI_Docker_Tools();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker_Tools()
{
	float iconExtent = 50.f * ImGui::GetStyle().FontScaleMain;
	ImVec2 iconSize = ImVec2(iconExtent, iconExtent);

	if (!ImGui::Begin("Tools"))
	{
		ImGui::End();
		return;
	}

	ImGui::Text("Tools");

	if (ImGui::Button(ICON_FA_HAND_POINTER, iconSize))
	{
		ToggleImGUIIconSettingsOff();
		m_inspectToolActive = true;
		m_transformMode = 0;
		m_owner->m_player->CancelBrushPainting();
	}

	ImGui::SetItemTooltip("Inspect block (left-click in the world)");
	if (ImGui::Button(ICON_FA_PAINTBRUSH, iconSize))
	{
		Update_ImGUI_BrushSettingsIcon();
	}

	ImGui::SetItemTooltip("Brush settings");
	if (ImGui::Button(ICON_FA_CUBE, iconSize))
	{
		m_canShowBrushSettings = false;
		Update_ImGUI_SelectionSettingsIcon();
	}

	ImGui::SetItemTooltip("Selection settings");
	if (ImGui::Button(ICON_FA_STAMP, iconSize))
	{
		ActivateStampTool();
	}

	ImGui::SetItemTooltip("Stamp");
	if (ImGui::Button(ICON_FA_STOPWATCH, iconSize))
	{
		if (!m_owner)
		{
			g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
			ImGui::End();
			return;
		}

		World* world = m_owner->m_world;
		if (!world)
		{
			g_engine->m_console->AddLine("ERROR: World does not exist", DevConsole::COLOR_ERROR);
			ImGui::End();
			return;
		}

		world->m_canFreezeTime = !world->m_canFreezeTime;
	}

	ImGui::SetItemTooltip("Freeze or resume world time");

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker_History()
{
	if (!ImGui::Begin("History"))
	{
		ImGui::End();
		return;
	}

	HistoryManager* historyManager = m_owner->m_editorSystem->m_historyManager;
	if (historyManager && ImGui::CollapsingHeader("Edit history", ImGuiTreeNodeFlags_DefaultOpen))
	{
		std::deque<std::string> const& actions = historyManager->GetActions();
		ImGui::BeginChild("Edits", ImVec2(0.f, ImGui::GetTextLineHeightWithSpacing() * 5.f));
		for (size_t index = actions.size(); index > 0; index--)
		{
			ImGui::TextUnformatted(actions[index - 1].c_str());
		}
		ImGui::EndChild();
	}

	std::vector<DevConsoleLine> const& consoleLines = g_engine->m_console->GetLines();

	// Reserve enough room at the bottom for one input row.
	float inputHeight = ImGui::GetFrameHeightWithSpacing();

	// Console History
	if (ImGui::BeginChild("ConsoleHistory", ImVec2(0.f, -inputHeight), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar))
	{
		ImGuiListClipper clipper;
		clipper.Begin((int)consoleLines.size(), ImGui::GetTextLineHeightWithSpacing());
		while (clipper.Step())
		{
			for (int lineIndex = clipper.DisplayStart; lineIndex < clipper.DisplayEnd; lineIndex++)
			{
				DevConsoleLine const& line = consoleLines[lineIndex];
				ImVec4 textColor = ConvertRgba8ToVec4(line.m_textColor);
				std::string formattedText = g_engine->m_console->GetFormattedLine(line);
				ImGui::TextColored(textColor, "%s", formattedText.c_str());
			}
		}
	}

	ImGui::EndChild();

	// Console Input
	static char commandBuffer[256] = "";

	ImGui::SetNextItemWidth(-1.f);

	bool isCommandSubmitted = ImGui::InputTextWithHint("##ConsoleInput", "Enter command...", commandBuffer, sizeof(commandBuffer), ImGuiInputTextFlags_EnterReturnsTrue);

	if (isCommandSubmitted)
	{
		if (commandBuffer[0] != '\0')
		{
			g_engine->m_console->SubmitCommand(commandBuffer);
			commandBuffer[0] = '\0';
		}
	}

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker_SecondaryViewport()
{
	char const* windowName = nullptr;

	if (m_owner->m_mainViewportSpace == VIEWPORT_WORLD)
	{
		windowName = "Selection Editor###SecondaryViewport";
	}
	else
	{
		windowName = "World###SecondaryViewport";
	}

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoBackground;

	if (!ImGui::Begin(windowName, nullptr, flags))
	{
		m_secondaryViewport = AABB2(Vec2::ZERO, Vec2::ZERO);
		m_isSecondaryViewportHovered = false;
		ImGui::End();
		return;
	}

	ImVec2 contentMins = ImGui::GetCursorScreenPos();
	ImVec2 contentSize = ImGui::GetContentRegionAvail();
	ImVec2 contentMaxs = ImVec2(contentMins.x + contentSize.x, contentMins.y + contentSize.y);

	m_secondaryViewport = AABB2(Vec2(contentMins.x, contentMins.y), Vec2(contentMaxs.x, contentMaxs.y));
	m_isSecondaryViewportHovered = ImGui::IsWindowHovered();

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_WorldEditShortcuts()
{
	if (!CanUseWorldEditShortcuts())				return;

	EditorSystem* editorSystem = m_owner->m_editorSystem;
	if (!editorSystem) return;

	SelectionManager* selectionManager = editorSystem->m_selectionManager;
	if (!selectionManager)							return;

	ClipboardManager* clipboardManager = editorSystem->m_clipboardManager;
	if (!clipboardManager)							return;

	Player* player = m_owner->m_player;
	if (!player)									return;

	HistoryManager* historyManager = editorSystem->m_historyManager;

	// Escape Input Check
	if (g_engine->m_input->IsKeyDown(KEYCODE_LALT))	return;
	if (g_engine->m_input->IsKeyDown(KEYCODE_RALT))	return;
	if (g_engine->m_input->IsKeyDown(KEYCODE_LWIN))	return;
	if (g_engine->m_input->IsKeyDown(KEYCODE_RWIN))	return;

	bool IsEscapeKeyPressed = g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC);
	bool IsDeleteKeyPressed = g_engine->m_input->WasKeyJustPressed(KEYCODE_DELETE);
	bool IsControlKeyDown	= g_engine->m_input->IsKeyDown(KEYCODE_CONTROL) || g_engine->m_input->IsKeyDown(KEYCODE_LCONTROL) || g_engine->m_input->IsKeyDown(KEYCODE_RCONTROL);
	bool IsShiftKeyDown		= g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT) || g_engine->m_input->IsKeyDown(KEYCODE_RSHIFT);

	bool IsCopyKeyPressed	= g_engine->m_input->WasKeyJustPressed('C');
	bool IsCutKeyPressed	= g_engine->m_input->WasKeyJustPressed('X');
	bool IsPasteKeyPressed	= g_engine->m_input->WasKeyJustPressed('V');
	bool IsZKeyPressed		= g_engine->m_input->WasKeyJustPressed('Z');
	bool IsRedoKeyPressed	= g_engine->m_input->WasKeyJustPressed('Y');

	if (IsControlKeyDown)
	{
		if (IsCopyKeyPressed && selectionManager->HasValidSelection() && IsClipboardManagerValid())
		{
			clipboardManager->OnCommand_copy();
		}
		else if (IsCutKeyPressed && selectionManager->HasValidSelection() && IsClipboardManagerValid())
		{
			clipboardManager->OnCommand_cut();
		}
		else if (IsPasteKeyPressed && IsClipboardManagerValid())
		{
			IntVec3 pasteCoords = Chunk::GetGlobalCoords(player->m_position);
			clipboardManager->OnCommand_paste(pasteCoords);
		}
		else if (historyManager && (IsRedoKeyPressed || (IsZKeyPressed && IsShiftKeyDown)))
		{
			historyManager->Redo();
		}
		else if (historyManager && IsZKeyPressed)
		{
			historyManager->Undo();
		}
		return;
	}

	if (m_transformMode == 3 && clipboardManager->HasClipboard() && clipboardManager->m_canShowPreview)
	{
		int moveForwardValue	= g_engine->m_input->WasKeyJustPressed(KEYCODE_UPARROW)	- g_engine->m_input->WasKeyJustPressed(KEYCODE_DOWNARROW);
		int moveRightValue		= g_engine->m_input->WasKeyJustPressed(KEYCODE_RIGHTARROW)- g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFTARROW);
		int moveUpValue			= g_engine->m_input->WasKeyJustPressed(KEYCODE_PAGE_UP)	- g_engine->m_input->WasKeyJustPressed(KEYCODE_PAGE_DOWN);

		if (moveForwardValue != 0 || moveRightValue != 0 || moveUpValue != 0)
		{
			Vec3 forward = player->GetForward();
			if (AbsValue(forward.x) >= AbsValue(forward.y))
			{
				int direction = forward.x >= 0.f ? 1 : -1;
				IntVec3 moveOffset(moveForwardValue * direction, -moveRightValue * direction, moveUpValue);
				clipboardManager->MoveClipboard(moveOffset);
				return;
			}

			int direction = forward.y >= 0.f ? 1 : -1;
			IntVec3 moveOffset(moveRightValue * direction, moveForwardValue * direction, moveUpValue);
			clipboardManager->MoveClipboard(moveOffset);
			return;
		}
	}

	if (!IsSelectionToolActive())	return;

	if (IsEscapeKeyPressed)
	{
		selectionManager->DeselectSelectionPoint();
	}
	else if (IsDeleteKeyPressed)
	{
		EventArgs args;
		args.SetValue("block", "air");
		g_engine->m_events->FireEvent("set", args);
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Hotbar()
{
	ImGuiViewport const* viewport = ImGui::GetMainViewport();
	ImGuiStyle const& style = ImGui::GetStyle();
	float slotSize = GetInventorySlotSize(viewport->WorkSize);
	if (m_owner->m_isImGUIShown)
	{
		if (ImGui::Begin("Hotbar###EditorHotbar"))
		{
			ImVec2 available = ImGui::GetContentRegionAvail();
			float spacing = (HOTBAR_SLOT_COUNT - 1) * style.ItemSpacing.x;
			float columnWidth = (available.x - spacing) / HOTBAR_SLOT_COUNT;
			slotSize = ImMax(1.f, ImMin(slotSize, ImMin(columnWidth, available.y)));
			Update_HotbarSlots(slotSize);
		}
		ImGui::End();
		return;
	}

	float width = INVENTORY_COLUMNS * slotSize + (INVENTORY_COLUMNS - 1) * style.ItemSpacing.x + 2.f * style.WindowPadding.x;
	ImVec2 anchor = ImVec2(viewport->WorkPos.x + viewport->WorkSize.x * 0.5f, viewport->WorkPos.y + viewport->WorkSize.y * 0.98f);
	ImGui::SetNextWindowPos(anchor, ImGuiCond_Always, ImVec2(0.5f, 1.f));
	float height = slotSize + 2.f * style.WindowPadding.y;
	ImGui::SetNextWindowSize(ImVec2(width, height));

	if (ImGui::Begin("Hotbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings))
	{
		Update_HotbarSlots(slotSize);
	}
	ImGui::End();
}

//-------------------------------------------------------------------------
float ImGUISystem::GetInventorySlotSize(ImVec2 const& size) const
{
	ImGuiStyle const& style = ImGui::GetStyle();
	float usableWidth = size.x * 0.9f - 2.f * style.WindowPadding.x - style.ScrollbarSize;
	float width = (usableWidth - (INVENTORY_COLUMNS - 1) * style.ItemSpacing.x) / INVENTORY_COLUMNS;
	float preferredSize = 70.f * (float)m_uiSizePercent * 0.01f;
	return ImMax(1.f, ImMin(preferredSize, ImMin(width, size.y * 0.065f)));
}

//-------------------------------------------------------------------------
bool ImGUISystem::DrawInventorySlot(InventorySlot const& slot, float size)
{
	bool clicked = ImGui::Button("##Slot", ImVec2(size, size));
	ImVec2 center = ImGui::GetItemRectMin();
	center.x += size * 0.5f;
	center.y += size * 0.5f;
	DrawInventoryIcon(slot, center, size);
	return clicked;
}

//-------------------------------------------------------------------------
void ImGUISystem::DrawInventoryIcon(InventorySlot const& slot, ImVec2 center, float size)
{
	World* world = m_owner->m_world;
	if (!world || slot.m_blockID == AIR)		return;

	SpriteSheet const* sheet = world->GetBlockSpriteSheet(slot.m_blockID);
	if (!sheet)									return;

	ImTextureID texture = (ImTextureID)(intptr_t)sheet->GetTexture().GetShaderResourceView();
	if (!texture)								return;

	IntVec2 dimensions = IntVec2(sheet->GetSpritesPerRow(), sheet->GetSpritesPerColumn());
	DrawImGuiInventoryBlock(world, texture, dimensions, slot.m_blockID, slot.m_variant, center, size * 0.36f);
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_HotbarSlots(float size)
{
	InventorySystem* inventory = m_owner->m_player->m_inventorySystem;
	if (!inventory) return;

	ImGui::PushID("Hotbar");
	for (int index = 0; index < HOTBAR_SLOT_COUNT; index++)
	{
		if (index > 0)
		{
			ImGui::SameLine();
		}
		
		ImGui::PushID(index);
		
		InventorySlot* slot = inventory->GetHotbarSlot(index);
		bool isInventoryHotbarSelected = inventory->GetSelectedHotbarSlotIndex() == index;
		if (isInventoryHotbarSelected)
		{
			ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.90f, 1.f));
		}

		if (DrawInventorySlot(*slot, size))
		{
			if (inventory->IsOpen()) inventory->ExchangeSlot(*slot);
			inventory->SelectHotbarSlot(index);
		}
		
		if (isInventoryHotbarSelected)
		{
			ImGui::PopStyleColor();
		}
		
		ImGui::GetWindowDrawList()->AddText(ImGui::GetItemRectMin(), IM_COL32_WHITE, std::to_string(index + 1).c_str());
		if (ImGui::IsItemHovered() && slot->m_blockID != AIR && inventory->m_cursorSlot.m_blockID == AIR)
		{
			ImGui::SetTooltip("%s", GetBlockDisplayName(slot->m_blockID, slot->m_variant).c_str());
		}
		ImGui::PopID();
	}
	ImGui::PopID();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_Inventory()
{
	InventorySystem* inventory = m_owner->m_player->m_inventorySystem;
	if (!inventory) return;

	ImGuiViewport const* viewport = ImGui::GetMainViewport();
	ImGuiStyle const& style = ImGui::GetStyle();
	float size = GetInventorySlotSize(viewport->Size);
	float width = INVENTORY_COLUMNS * size + (INVENTORY_COLUMNS - 1) * style.ItemSpacing.x + 2.f * style.WindowPadding.x + style.ScrollbarSize;
	ImGui::SetNextWindowPos(viewport->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSize(ImVec2(width, viewport->Size.y * 0.88f));
	ImGuiWindowFlags flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings;
	if (ImGui::Begin("Inventory", nullptr, flags))
	{
		ImGui::SetNextItemWidth(-1.f);
		bool isSearchChanged = ImGui::InputTextWithHint("##Search", "Search blocks...", m_inventorySearchBuffer, sizeof(m_inventorySearchBuffer));
		if (isSearchChanged)
		{
			inventory->SetSearchText(m_inventorySearchBuffer);
		}

		float reserved = (size + style.ItemSpacing.y) * (INVENTORY_ROWS + 1) + ImGui::GetTextLineHeightWithSpacing() * 2.f;
		float catalogHeight = ImMax(size, ImGui::GetContentRegionAvail().y - reserved);
		if (ImGui::BeginChild("Catalog", ImVec2(0.f, catalogHeight)))
		{
			if (isSearchChanged) ImGui::SetScrollY(0.f);
			for (int index = 0; index < (int)inventory->m_filteredInventorySlotIndexes.size(); index++)
			{
				if (index % INVENTORY_COLUMNS != 0)
				{
					ImGui::SameLine();
				}
				
				int catalogIndex = inventory->m_filteredInventorySlotIndexes[index];
				
				InventorySlot const& slot = inventory->m_inventorySlots[catalogIndex];
				ImGui::PushID(catalogIndex);
				if (DrawInventorySlot(slot, size))
				{
					inventory->m_cursorSlot = slot;
				}
				if (ImGui::IsItemHovered())
				{
					inventory->AssignHoveredSlot(slot);
					if (inventory->m_cursorSlot.m_blockID == AIR)
					{
						ImGui::SetTooltip("%s", GetBlockDisplayName(slot.m_blockID, slot.m_variant).c_str());
					}
				}
				ImGui::PopID();
			}
		}
		ImGui::EndChild();

		ImGui::TextUnformatted("Player inventory");
		for (int index = 0; index < INVENTORY_VISIBLE_SLOT_COUNT; index++)
		{
			if (index % INVENTORY_COLUMNS != 0)
			{
				ImGui::SameLine();
			}
			
			InventorySlot& slot = inventory->m_storageSlots[index];
			ImGui::PushID(index);
			if (DrawInventorySlot(slot, size))
			{
				inventory->ExchangeSlot(slot);
			}
			if (ImGui::IsItemHovered() && slot.m_blockID != AIR)
			{
				inventory->AssignHoveredSlot(slot);
				if (inventory->m_cursorSlot.m_blockID == AIR)
				{
					ImGui::SetTooltip("%s", GetBlockDisplayName(slot.m_blockID, slot.m_variant).c_str());
				}
			}
			ImGui::PopID();
		}
		ImGui::TextUnformatted("Hotbar");
		Update_HotbarSlots(size);
		if (inventory->m_cursorSlot.m_blockID != AIR && ImGui::BeginTooltip())
		{
			ImVec2 center = ImGui::GetCursorScreenPos();
			center.x += size * 0.5f;
			center.y += size * 0.5f;
			ImGui::Dummy(ImVec2(size, size));
			DrawInventoryIcon(inventory->m_cursorSlot, center, size);
			ImGui::EndTooltip();
		}
	}
	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_Rulesets()
{
	if (!m_isRulesetEditorEnabled)					return;
	if (!m_owner)									return;
	if (!m_owner->m_world)							return;
	if (!m_owner->m_world->m_spritesheetTexture)	return;

	SpriteSheet* spriteSheet = m_owner->m_world->m_spriteSheet;
	if (!spriteSheet)								return;

	IntVec2 atlasDimensions = IntVec2(spriteSheet->GetSpritesPerRow(), spriteSheet->GetSpritesPerColumn());
	Texture const& atlasTexture = spriteSheet->GetTexture();
	ID3D11ShaderResourceView* shaderResourceView = atlasTexture.GetShaderResourceView();
	if (!shaderResourceView)							return;

	ImTextureID textureID = (ImTextureID)(intptr_t)shaderResourceView;

	if (!ImGui::Begin("Rulesets", &m_isRulesetEditorEnabled, ImGuiWindowFlags_HorizontalScrollbar))
	{
		ImGui::End();
		return;
	}

	if (ImGui::Button("Clear Paste Rules"))
	{
		m_rulesets.clear();
	}
	ImGui::SameLine();
	ImGui::BeginDisabled(m_rulesets.empty() || m_isWindowPopupDialogEnabled);
	if (ImGui::Button("Export Rulesets"))
	{
		ExportRulesets();
	}
	ImGui::EndDisabled();

	ImGui::SeparatorText("Biome Types");
	Update_RulesetBiomeCombo("Source biome", m_selectedRulesetBiome);
	ImGui::SameLine();

	if (ImGui::Button(ICON_FA_PLUS "##AddRuleset"))
	{
		Ruleset ruleset;
		ruleset.m_biomeTypeRuleset = m_selectedRulesetBiome;
		ruleset.m_replacementRuleset.push_back(ReplacementRuleset());

		m_rulesets.push_back(ruleset);
	}

	Update_RulesetBiomeCombo("Destination biome", m_rulesetCopyDestination);
	ImGui::SameLine();
	ImGui::BeginDisabled(m_selectedRulesetBiome == m_rulesetCopyDestination);
	if (ImGui::Button("Copy to Destination"))
	{
		CopyBiomeRules(m_rulesetCopyDestination);
	}
	ImGui::SetItemTooltip("Appends copies after the destination's existing rules.");
	ImGui::EndDisabled();

	ImGui::Separator();

	for (int rulesetIndex = 0; rulesetIndex < (int)m_rulesets.size(); rulesetIndex++)
	{
		Ruleset& ruleset = m_rulesets[rulesetIndex];
		ImGui::PushID(rulesetIndex);

		std::string biomeName = GetBiomeNameFromBiomeType(ruleset.m_biomeTypeRuleset);
		if (ImGui::CollapsingHeader(biomeName.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
		{
			for (int ruleIndex = 0; ruleIndex < (int)ruleset.m_replacementRuleset.size(); ruleIndex++)
			{
				ReplacementRuleset& replacementRuleset = ruleset.m_replacementRuleset[ruleIndex];
				Update_ImGui_ReplacementRuleset(replacementRuleset, ruleIndex, textureID, atlasDimensions);
			}

			if (ImGui::Button(ICON_FA_PLUS " Add Replacement"))
			{
				ruleset.m_replacementRuleset.push_back(ReplacementRuleset());
			}
		}

		ImGui::PopID();
	}

	ApplyClipboardBiomeRules();
	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_RulesetBiomeCombo(char const* label, BiomeType& selectedBiome)
{
	ImGui::SetNextItemWidth(350.f * ImGui::GetStyle().FontScaleMain);
	std::string biomeName = GetBiomeNameFromBiomeType(selectedBiome);
	if (!ImGui::BeginCombo(label, biomeName.c_str())) return;

	for (int biomeIndex = (int)BiomeType::UNKNOWN + 1; biomeIndex < (int)BiomeType::NUM_BIOME_TYPES; biomeIndex++)
	{
		BiomeType biome = (BiomeType)biomeIndex;
		std::string name = GetBiomeNameFromBiomeType(biome);
		if (ImGui::Selectable(name.c_str(), selectedBiome == biome))
		{
			selectedBiome = biome;
		}
		if (selectedBiome == biome)
		{
			ImGui::SetItemDefaultFocus();
		}
	}
	ImGui::EndCombo();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::CopyBiomeRulesets(BiomeType source, BiomeType destination)
{
	if (source == destination) return;

	std::vector<Ruleset> copies;
	for (Ruleset const& ruleset : m_rulesets)
	{
		if (ruleset.m_biomeTypeRuleset != source) continue;

		Ruleset copy;
		copy.m_biomeTypeRuleset = destination;
		copy.m_replacementRuleset.reserve(ruleset.m_replacementRuleset.size());
		for (ReplacementRuleset const& rule : ruleset.m_replacementRuleset)
		{
			ReplacementRuleset replacement;
			replacement.m_fromBlock.m_blockState = rule.m_fromBlock.m_blockState;
			replacement.m_toBlock.m_blockState = rule.m_toBlock.m_blockState;
			copy.m_replacementRuleset.push_back(replacement);
		}

		copies.push_back(std::move(copy));
	}

	if (copies.empty())
	{
		g_engine->m_console->AddLine("No rulesets to copy for " + GetBiomeNameFromBiomeType(source), DevConsole::COLOR_INFO_MINOR);
		return;
	}

	for (Ruleset& copy : copies)
	{
		m_rulesets.push_back(std::move(copy));
	}
	g_engine->m_console->AddLine("Copied rulesets to " + GetBiomeNameFromBiomeType(destination), DevConsole::COLOR_INFO_MAJOR);
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::ExportRulesets(std::string const& fileName) const
{
	if (fileName.empty() || m_rulesets.empty()) return;

	std::filesystem::path path(fileName);
	if (!path.has_extension())
	{
		path += SCHEMATIC_TAG_FILE_EXTENSION;
	}
	if (path.extension() != SCHEMATIC_TAG_FILE_EXTENSION)
	{
		g_engine->m_console->AddLine("ERROR: Ruleset files must use .xml", DevConsole::COLOR_ERROR);
		return;
	}

	XmlDocument doc;
	doc.InsertEndChild(doc.NewDeclaration());
	XmlElement* root = doc.NewElement("Rulesets");
	root->SetAttribute("version", 1);
	doc.InsertEndChild(root);

	for (Ruleset const& ruleset : m_rulesets)
	{
		XmlElement* biome = doc.NewElement("Ruleset");
		biome->SetAttribute("biome", GetBiomeNameFromBiomeType(ruleset.m_biomeTypeRuleset).c_str());
		root->InsertEndChild(biome);

		for (ReplacementRuleset const& replacement : ruleset.m_replacementRuleset)
		{
			XmlElement* rule = doc.NewElement("Replacement");
			biome->InsertEndChild(rule);

			BlockState const* states[2] = { &replacement.m_fromBlock.m_blockState, &replacement.m_toBlock.m_blockState };
			char const* blockNames[2] = { "From", "To" };
			for (int stateIndex = 0; stateIndex < 2; stateIndex++)
			{
				BlockState const& state = *states[stateIndex];
				XmlElement* block = doc.NewElement(blockNames[stateIndex]);
				block->SetAttribute("name", GetBlockDisplayName(state.m_blockID, state.m_variant).c_str());
				block->SetAttribute("id", (int)state.m_blockID);
				block->SetAttribute("variant", (int)state.m_variant);
				rule->InsertEndChild(block);
				if (!state.m_hasMetadata) continue;

				BlockMetadata const& metadata = state.m_metadata;
				XmlElement* element = doc.NewElement("Metadata");
				element->SetAttribute("axis", (int)metadata.m_axis);
				element->SetAttribute("tintOverride", metadata.m_hasTintOverride);
				element->SetAttribute("tint", Stringf("%i,%i,%i,%i", metadata.m_tint.r, metadata.m_tint.g, metadata.m_tint.b, metadata.m_tint.a).c_str());
				element->SetAttribute("localNorthRotation", (int)metadata.m_localNorthRotation);
				element->SetAttribute("localEastRotation", (int)metadata.m_localEastRotation);
				element->SetAttribute("localSouthRotation", (int)metadata.m_localSouthRotation);
				element->SetAttribute("localWestRotation", (int)metadata.m_localWestRotation);
				element->SetAttribute("localTopRotation", (int)metadata.m_localTopRotation);
				element->SetAttribute("localBottomRotation", (int)metadata.m_localBottomRotation);
				block->InsertEndChild(element);
			}
		}
	}

	std::string filePath = path.string();
	if (doc.SaveFile(filePath.c_str()) != tinyxml2::XML_SUCCESS)
	{
		g_engine->m_console->AddLine("ERROR: Cannot write rulesets: " + filePath, DevConsole::COLOR_ERROR);
		return;
	}

	g_engine->m_console->AddLine("Saved rulesets: " + filePath, DevConsole::COLOR_INFO_MAJOR);
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::ApplyClipboardBiomeRules()
{
	if (!m_owner) return;

	EditorSystem* editorSystem = m_owner->m_editorSystem;
	if (!editorSystem) return;

	ClipboardManager* clipboardManager = editorSystem->m_clipboardManager;
	if (!clipboardManager) return;

	std::map<BiomeType, std::vector<ClipboardBiomeRule>> biomeRules;
	for (Ruleset const& ruleset : m_rulesets)
	{
		for (ReplacementRuleset const& replacement : ruleset.m_replacementRuleset)
		{
			BlockState const& from = replacement.m_fromBlock.m_blockState;
			BlockState const& to = replacement.m_toBlock.m_blockState;
			if (from.m_blockID == AIR)		continue;
			if (to.m_blockID == AIR)		continue;

			BlockDefinition const* target = BlockDefinition::GetByID(to.m_blockID);
			if (!target)					continue;
			if (!target->m_isVisible)		continue;
			if (to.m_variant != 0 && !target->GetByVariant(to.m_variant)) continue;

			ClipboardBiomeRule rule;
			rule.m_fromBlock = from;
			rule.m_toBlock = to;
			biomeRules[ruleset.m_biomeTypeRuleset].push_back(rule);
		}
	}

	clipboardManager->SetBiomeRules(biomeRules);
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_ReplacementRuleset(ReplacementRuleset& replacementRuleset, int ruleIndex, ImTextureID textureID, IntVec2 const& atlasDimensions)
{
	ImGui::PushID(ruleIndex);

	if (ImGui::BeginTable("##ReplacementRuleset", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingStretchSame))
	{
		ImGui::TableNextRow();

		ImGui::TableSetColumnIndex(0);
		ImGui::SeparatorText("From");
		Update_ImGui_RulesetBlock(replacementRuleset.m_fromBlock, "From", textureID, atlasDimensions);

		ImGui::TableSetColumnIndex(1);
		ImGui::SeparatorText("To");
		Update_ImGui_RulesetBlock(replacementRuleset.m_toBlock, "To", textureID, atlasDimensions);

		ImGui::EndTable();
	}

	ImGui::PopID();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_RulesetBlock(RulesetBlock& rulesetBlock, char const* label, ImTextureID textureID, IntVec2 const& atlasDimensions)
{
	ImGui::PushID(label);

	BlockState& blockState = rulesetBlock.m_blockState;
	BlockID blockID = (BlockID)blockState.m_blockID;
	unsigned char variant = blockState.m_variant;

	ImGui::Dummy(ImVec2(100.f, 100.f));
	ImVec2 iconMins = ImGui::GetItemRectMin();
	ImVec2 iconMaxs = ImGui::GetItemRectMax();
	ImVec2 iconCenter = ImVec2((iconMins.x + iconMaxs.x) * 0.5f, (iconMins.y + iconMaxs.y) * 0.5f);
	DrawImGuiInventoryBlock(m_owner->m_world, textureID, atlasDimensions, blockID, variant, iconCenter, 35.f);

	m_blockDropdownSettings.m_label = "Block";
	m_blockDropdownSettings.m_blockState = &blockState;
	rulesetBlock.m_blockSearch.Build();
	m_blockDropdownSettings.m_searchFilter = &rulesetBlock.m_blockSearch;
	Update_ImGui_BlockDropdown();

	if (ImGui::CollapsingHeader("Advanced"))
	{
		BlockMetadata& metadata = blockState.m_metadata;
		bool isSource = label[0] == 'F';
		ImGui::Checkbox(isSource ? "Match Metadata" : "Override Metadata", &blockState.m_hasMetadata);

		if (blockState.m_hasMetadata)
		{
			ImGui::Checkbox(isSource ? "Match Tint" : "Override Tint", &metadata.m_hasTintOverride);
			if (metadata.m_hasTintOverride)
			{
				float tintColor[4] = { metadata.m_tint.r / 255.f, metadata.m_tint.g / 255.f, metadata.m_tint.b / 255.f, metadata.m_tint.a / 255.f };
				if (ImGui::ColorEdit4("Tint Color", tintColor))
				{
					unsigned char r = (unsigned char)(tintColor[0] * 255.f + 0.5f);
					unsigned char g = (unsigned char)(tintColor[1] * 255.f + 0.5f);
					unsigned char b = (unsigned char)(tintColor[2] * 255.f + 0.5f);
					unsigned char a = (unsigned char)(tintColor[3] * 255.f + 0.5f);
					metadata.m_tint = Rgba8(r, g, b, a);
				}
			}

			ImGui::SeparatorText("Local Rotation");

			char const* faceNames[NUM_BLOCK_FACES] = { "North", "East", "South", "West", "Top", "Bottom" };
			char const* rotationNames[] = { "0", "90", "180", "270" };
			BlockFaceRotation* rotations[NUM_BLOCK_FACES] = {
				&metadata.m_localNorthRotation, &metadata.m_localEastRotation, &metadata.m_localSouthRotation,
				&metadata.m_localWestRotation, &metadata.m_localTopRotation, &metadata.m_localBottomRotation
			};

			for (int faceIndex = 0; faceIndex < NUM_BLOCK_FACES; faceIndex++)
			{
				ImGui::PushID(faceIndex);

				ImGui::Text("%s", faceNames[faceIndex]);
				ImGui::SameLine(170.f);

				ImGui::SetNextItemWidth(160.f * ImGui::GetStyle().FontScaleMain);

				int rotationIndex = (int)*rotations[faceIndex] - (int)BLOCK_ROTATION_0;
				if (rotationIndex < 0 || rotationIndex > 3)
				{
					rotationIndex = 0;
				}

				if (ImGui::Combo("##LocalRotation", &rotationIndex, rotationNames, 4))
				{
					*rotations[faceIndex] = (BlockFaceRotation)((int)BLOCK_ROTATION_0 + rotationIndex);
				}

				ImGui::PopID();
			}
		}
	}

	ImGui::PopID();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_MainMenuBar()
{
	if (!ImGui::BeginMainMenuBar())		return;

	Update_ImGUI_File();
	Update_ImGUI_Edit();
	Update_ImGUI_Tools();
	Update_ImGUI_Window();
	if (ImGui::BeginMenu("Accessibility"))
	{
		ImGui::SliderInt("UI Size", &m_pendingUISizePercent, 75, 150, "%d%%");
		if (!ImGui::IsItemActive())
		{
			m_uiSizePercent = m_pendingUISizePercent;
		}
		ImGui::EndMenu();
	}
	else
	{
		m_uiSizePercent = m_pendingUISizePercent;
	}
	Update_ImGUI_Help();

	ImGui::EndMainMenuBar();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_File()
{
	if (ImGui::BeginMenu(ICON_FA_FOLDER_OPEN " File"))
	{
		if (ImGui::MenuItem("Import Schematic", nullptr, false, !m_isWindowPopupDialogEnabled))
		{
			IGFD::FileDialogConfig dialogConfig;
			std::error_code directoryError;
			if (std::filesystem::is_directory(SCHEMATIC_DEFAULT_FILE_PATH, directoryError))
			{
				dialogConfig.path = SCHEMATIC_DEFAULT_FILE_PATH;
			}
			dialogConfig.flags &= ~ImGuiFileDialogFlags_ConfirmOverwrite;
			ImGuiFileDialog::Instance()->OpenDialog(IMPORT_SCHEMATIC_DIALOG_KEY, "Choose Schematic", SCHEMATIC_TAG_FILE_EXTENSION, dialogConfig);
			m_isWindowPopupDialogEnabled = true;
		}
		if (ImGui::MenuItem("Save Schematic", "Ctrl+S"))
		{
			OpenSaveSchematicDialog();
		}

		ImGui::Separator();

		if (ImGui::MenuItem("Save Logs")) SaveLogsToFile("Console");
		if (ImGui::MenuItem("Export command history")) ExportCommandHistory();
		if (ImGui::MenuItem(ICON_FA_ERASER " Clear Logs"))
		{
			g_engine->m_events->FireEvent("clear");
		}

		ImGui::Separator();

		if (ImGui::MenuItem(ICON_FA_XMARK " Close GUI"))
		{
			m_owner->SetImGUIShown(false);
		}

		ImGui::Separator();

		if (ImGui::MenuItem(ICON_FA_POWER_OFF " Close Program"))
		{
			g_app->SetIsQuitting();
		}

		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Edit()
{
	if (ImGui::BeginMenu(ICON_FA_PEN_TO_SQUARE " Edit"))
	{
		bool hasClipboardManager = IsClipboardManagerValid();
		bool hasPlayer = m_owner && m_owner->m_player;
		bool canEdit = hasClipboardManager && hasPlayer;

		if (ImGui::MenuItem(ICON_FA_SCISSORS " Cut", nullptr, false, canEdit))
		{
			m_owner->m_editorSystem->m_clipboardManager->OnCommand_cut();
		}

		if (ImGui::MenuItem(ICON_FA_COPY " Copy", nullptr, false, canEdit))
		{
			m_owner->m_editorSystem->m_clipboardManager->OnCommand_copy();
		}

		if (ImGui::MenuItem(ICON_FA_PASTE " Paste", nullptr, false, canEdit))
		{
			Player* player = m_owner->m_player;
			if (player)
			{
				IntVec3 pasteCoords = Chunk::GetGlobalCoords(player->m_position);
				m_owner->m_editorSystem->m_clipboardManager->OnCommand_paste(pasteCoords);
			}
		}

		ImGui::Separator();

		HistoryManager* history = m_owner->m_editorSystem->m_historyManager;
		if (ImGui::MenuItem(ICON_FA_ARROW_ROTATE_LEFT " Undo", "Ctrl+Z", false, history && history->CanUndo())) history->Undo();
		if (ImGui::MenuItem(ICON_FA_ARROW_ROTATE_RIGHT " Redo", "Ctrl+Y", false, history && history->CanRedo())) history->Redo();

		ImGui::Separator();

		// Disabled until the move action is implemented.
		ImGui::MenuItem(ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT " Move");
		ImGui::MenuItem(ICON_FA_ARROWS_SPIN " Rotate");
		ImGui::MenuItem("Flip");
		ImGui::MenuItem(ICON_FA_ARROWS_TO_CIRCLE " Scale");
		ImGui::Separator();

		if (ImGui::MenuItem(ICON_FA_TRASH_CAN " Clear Clipboard", nullptr, false, hasClipboardManager))
		{
			ClipboardManager* clipboardManager = m_owner->m_editorSystem->m_clipboardManager;
			if (clipboardManager)		clipboardManager->OnCommand_clearclipboard();
		}

		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Tools()
{
	if (ImGui::BeginMenu(ICON_FA_SCREWDRIVER_WRENCH " Tools"))
	{
		if (ImGui::MenuItem(ICON_FA_WAND_MAGIC " Wand"))
		{
			g_engine->m_events->FireEvent("wand");
		}
		if (ImGui::MenuItem(ICON_FA_PAINTBRUSH " Brush Settings"))
		{
			Update_ImGUI_BrushSettingsIcon();
		}
		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Window()
{
	if (ImGui::BeginMenu(ICON_FA_WINDOW_MAXIMIZE " Window"))
	{
		if (ImGui::MenuItem(ICON_FA_GLOBE " World Generation Settings"))
		{
			m_isWorldGenerationSettingsEnabled = !m_isWorldGenerationSettingsEnabled;
		}
		if (ImGui::MenuItem(ICON_FA_CLIPBOARD_LIST " Rulesets"))
		{
			m_isRulesetEditorEnabled = !m_isRulesetEditorEnabled;
		}

		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Help()
{
	if (ImGui::BeginMenu(ICON_FA_CIRCLE_QUESTION " Help"))
	{
		if (ImGui::MenuItem("About"))
		{

		}
		if (ImGui::MenuItem("How to Use"))
		{

		}

		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_WorldGenerationSettings()
{
	if (!m_owner) return;
	if (!m_owner->m_world) return;
	if (!m_isWorldGenerationSettingsEnabled)		return;

	WorldGenerationSettings& settings = m_owner->m_world->m_generationSettings;

	float const			FLOAT_STEP = 1.f;
	float const			BIAS_STEP = 0.001f;
	int const			INT_STEP = 1;
	unsigned int const	OCTAVE_STEP = 1u;

	if (!ImGui::Begin("World Generation Settings", &m_isWorldGenerationSettingsEnabled, ImGuiWindowFlags_HorizontalScrollbar))
	{
		ImGui::End();
		return;
	}

	ImGui::PushItemWidth(95.f);

	// Density Noise
	if (ImGui::CollapsingHeader("Density Noise", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text("Density Noise");
		ImGui::Separator();
		ImGui::InputFloat("Density Noise Scale", &settings.m_densityNoiseScale, FLOAT_STEP, 0.f, "%.1f");
		ImGui::InputScalar("Density Noise Octaves", ImGuiDataType_U32, &settings.m_densityNoiseOctaves, &OCTAVE_STEP);
		ImGui::Checkbox("Density Noise Enabled", &settings.m_isDensityNoiseEnabled);

		ImGui::Spacing();

		ImGui::Text("Density Noise Bias");
		ImGui::Separator();
		ImGui::InputInt("Terrain Height##Density", &settings.m_densityTerrainHeight, INT_STEP);
		ImGui::InputFloat("Bias Per Z##Density", &settings.m_densityBiasPerZ, BIAS_STEP, 0.f, "%.3f");
		ImGui::Checkbox("Density Noise Bias Enabled", &settings.m_isDensityBiasEnabled);
	}

	// Continent
	if (ImGui::CollapsingHeader("Continent", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::InputFloat("Noise Scale##Continent", &settings.m_continentNoiseScale, FLOAT_STEP, 0.f, "%.1f");
		ImGui::InputScalar("Noise Octaves##Continent", ImGuiDataType_U32, &settings.m_continentNoiseOctaves, &OCTAVE_STEP);
		ImGui::InputInt("Noise Terrain Height##Continent", &settings.m_continentTerrainHeight, INT_STEP);
		ImGui::InputFloat("Squashing Bias Per Z##Continent", &settings.m_continentSquashingBiasPerZ, BIAS_STEP, 0.f, "%.3f");
		ImGui::Checkbox("Height Offset Enabled##Continent", &settings.m_isContinentHeightOffsetEnabled);
		ImGui::Checkbox("Squashing Factor Enabled##Continent", &settings.m_isContinentSquashingFactorEnabled);

		if (ImGui::CollapsingHeader("Height Offset Curve##Continent"))
		{
			ImGui::TextDisabled("Curve editor not implemented");
		}

		if (ImGui::CollapsingHeader("Squashing Factor Curve##Continent"))
		{
			ImGui::TextDisabled("Curve editor not implemented");
		}
	}

	// Erosion
	if (ImGui::CollapsingHeader("Erosion", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::InputFloat("Noise Scale##Erosion", &settings.m_erosionNoiseScale, FLOAT_STEP, 0.f, "%.1f");
		ImGui::InputScalar("Noise Octaves##Erosion", ImGuiDataType_U32, &settings.m_erosionNoiseOctaves, &OCTAVE_STEP);
		ImGui::Checkbox("Height Offset Enabled##Erosion", &settings.m_isErosionHeightOffsetEnabled);
		ImGui::Checkbox("Squashing Factor Enabled##Erosion", &settings.m_isErosionSquashingFactorEnabled);
		ImGui::InputInt("Terrain Height##Erosion", &settings.m_erosionTerrainHeight, INT_STEP);
		ImGui::InputFloat("Squashing Bias Per Z##Erosion", &settings.m_erosionSquashingBiasPerZ, BIAS_STEP, 0.f, "%.3f");

		if (ImGui::CollapsingHeader("Height Offset Curve##Erosion"))
		{
			ImGui::TextDisabled("Curve editor not implemented");
		}

		if (ImGui::CollapsingHeader("Squashing Factor Curve##Erosion"))
		{
			ImGui::TextDisabled("Curve editor not implemented");
		}
	}

	// Peaks and Valleys
	if (ImGui::CollapsingHeader("Peaks and Valleys", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::InputFloat("Noise Scale##PV", &settings.m_pvNoiseScale, FLOAT_STEP, 0.f, "%.1f");
		ImGui::InputScalar("Noise Octaves##PV", ImGuiDataType_U32, &settings.m_pvNoiseOctaves, &OCTAVE_STEP);
		ImGui::Checkbox("Height Offset Enabled##PV", &settings.m_isPVHeightOffsetEnabled);
		ImGui::Checkbox("Squashing Factor Enabled##PV", &settings.m_isPVSquashingFactorEnabled);
		ImGui::InputInt("Terrain Height##PV", &settings.m_pvTerrainHeight, INT_STEP);
		ImGui::InputFloat("Squashing Bias Per Z##PV", &settings.m_pvSquashingBiasPerZ, BIAS_STEP, 0.f, "%.3f");

		if (ImGui::CollapsingHeader("Height Offset Curve##PV"))
		{
			ImGui::TextDisabled("Curve editor not implemented");
		}

		if (ImGui::CollapsingHeader("Squashing Factor Curve##PV"))
		{
			ImGui::TextDisabled("Curve editor not implemented");
		}
	}

	// Temperature
	if (ImGui::CollapsingHeader("Temperature", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::InputFloat("Temperature Noise Scale", &settings.m_temperatureNoiseScale, FLOAT_STEP, 0.f, "%.1f");
		ImGui::InputScalar("Temperature Noise Octaves", ImGuiDataType_U32, &settings.m_temperatureNoiseOctaves, &OCTAVE_STEP);
	}

	// Humidity
	if (ImGui::CollapsingHeader("Humidity", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::InputFloat("Humidity Noise Scale", &settings.m_humidityNoiseScale, FLOAT_STEP, 0.f, "%.1f");
		ImGui::InputScalar("Humidity Noise Octaves", ImGuiDataType_U32, &settings.m_humidityNoiseOctaves, &OCTAVE_STEP);
	}

	// Other Settings
	if (ImGui::CollapsingHeader("Other Settings", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Checkbox("Sea Enabled", &settings.m_isSeaEnabled);
		ImGui::InputInt("Sea Level", &settings.m_seaLevel, INT_STEP);
		ImGui::Checkbox("Block Replacement Enabled", &settings.m_isBlockReplacementEnabled);
		ImGui::Checkbox("Tree Generation Enabled", &settings.m_isTreeGenerationEnabled);
	}

	ImGui::Separator();

	if (ImGui::Button("Regenerate World"))
	{
		m_owner->RegenerateWorld();
	}

	ImGui::PopItemWidth();
	ImGui::End();
}

#pragma region UIResize
//-----------------------------------------------------------------------------------------------
ImGuiLayoutContext ImGUISystem::GetImGuiLayoutContext(Camera const& screenCamera)
{
	// Get Dimensions of ImGUI Viewport
	ImGuiViewport const* viewport = ImGui::GetMainViewport();

	// Get Dimensions of Screen Camera
	Vec2 cameraMins = screenCamera.GetOrthoBottomLeft();
	Vec2 cameraMaxs = screenCamera.GetOrthoTopRight();

	// Set viewport context to store both screen camera and ImGui camera info
	ImGuiLayoutContext imGuiLayoutContext;
	imGuiLayoutContext.m_uiMins = cameraMins;
	imGuiLayoutContext.m_uiDimensions = cameraMaxs - cameraMins;
	imGuiLayoutContext.m_viewportPosition = viewport->WorkPos;
	imGuiLayoutContext.m_viewportDimensions = viewport->WorkSize;

	return imGuiLayoutContext;
}

//-----------------------------------------------------------------------------------------------
ImVec2 ImGUISystem::ConvertUIPositionToImGui(Vec2 const& uiPosition, ImGuiLayoutContext const& context)
{
	float xMinsIn = context.m_uiMins.x;
	float xMaxsIn = context.m_uiMins.x + context.m_uiDimensions.x;
	float xMinsOut = context.m_viewportPosition.x;
	float xMaxsOut = context.m_viewportPosition.x + context.m_viewportDimensions.x;

	float yMinsIn = context.m_uiMins.y;
	float yMaxsIn = context.m_uiMins.y + context.m_uiDimensions.y;
	float yMinsOut = context.m_viewportPosition.y;
	float yMaxsOut = context.m_viewportPosition.y + context.m_viewportDimensions.y;

	float x = RangeMapClamped(uiPosition.x, xMinsIn, xMaxsIn, xMinsOut, xMaxsOut);
	float y = RangeMapClamped(uiPosition.y, yMinsIn, yMaxsIn, yMaxsOut, yMinsOut);

	return ImVec2(x, y);
}

//-----------------------------------------------------------------------------------------------
ImVec2 ImGUISystem::ConvertUISizeToImGui(Vec2 const& uiSize, ImGuiLayoutContext const& context)
{
	float x = (uiSize.x / context.m_uiDimensions.x) * context.m_viewportDimensions.x;
	float y = (uiSize.y / context.m_uiDimensions.y) * context.m_viewportDimensions.y;
	return ImVec2(x, y);
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::ImGui_SetNextFileDialogBounds(Vec2 const& uiPosition, Vec2 const& uiSize)
{
	if (!m_owner)		return;
	Camera* screenCamera = m_owner->m_screenCamera;
	ImGuiLayoutContext layout = GetImGuiLayoutContext(*screenCamera);

	ImVec2 position = ConvertUIPositionToImGui(uiPosition, layout);
	ImVec2 size = ConvertUISizeToImGui(uiSize, layout);

	ImGui::SetNextWindowPos(position, ImGuiCond_Appearing);
	ImGui::SetNextWindowSize(size, ImGuiCond_Appearing);
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::ImGui_SetNextWindowBounds(Vec2 const& uiPosition, Vec2 const& uiSize, ImGuiLayoutContext const& layout)
{
	ImGui::SetNextWindowPos(ConvertUIPositionToImGui(uiPosition, layout), ImGuiCond_Always);
	ImGui::SetNextWindowSize(ConvertUISizeToImGui(uiSize, layout), ImGuiCond_Always);
}
#pragma endregion UIResize

#pragma region HelperFunctions
//-----------------------------------------------------------------------------------------------
bool ImGUISystem::IsClipboardManagerValid() const
{
	if (!m_owner)										return false;
	if (!m_owner->m_editorSystem)						return false;
	if (!m_owner->m_editorSystem->m_clipboardManager)	return false;
	return true;
}

//-----------------------------------------------------------------------------------------------
bool ImGUISystem::IsSelectionToolActive() const
{
	if (!m_owner)					return false;
	if (!m_owner->m_isImGUIShown)	return false;
	return m_canShowSelectionSettings;
}

//-----------------------------------------------------------------------------------------------
bool ImGUISystem::WantsPointerCursor() const
{
	if (!m_owner)										return false;
	if (m_isWindowPopupDialogEnabled)					return true;
	if (m_owner->m_isImGUIShown)						return true;
	if (!m_owner->m_player)								return false;

	InventorySystem* inventorySystem = m_owner->m_player->m_inventorySystem;
	if (inventorySystem && inventorySystem->IsOpen())	return true;

	return false;
}

//-----------------------------------------------------------------------------------------------
std::string ImGUISystem::GetBlockDisplayName(BlockID blockID, unsigned char variant) const
{
	BlockDefinition* const blockDefinition = BlockDefinition::GetByID(blockID);
	if (!blockDefinition)		return "Unknown";

	BlockVariantDefinition const* variantDefinition = blockDefinition->GetByVariant(variant);
	if (variantDefinition)		return variantDefinition->m_name;

	return blockDefinition->m_name;
}

//-----------------------------------------------------------------------------------------------
ImVec4 ImGUISystem::ConvertRgba8ToVec4(Rgba8 const& color)
{
	ImVec4 result;
	result.x = RangeMapClamped((float)color.r, 0.f, 255.f, 0.f, 1.f);
	result.y = RangeMapClamped((float)color.g, 0.f, 255.f, 0.f, 1.f);
	result.z = RangeMapClamped((float)color.b, 0.f, 255.f, 0.f, 1.f);
	result.w = RangeMapClamped((float)color.a, 0.f, 255.f, 0.f, 1.f);
	return result;
}

//-----------------------------------------------------------------------------------------------
AABB2 ImGUISystem::GetNormalizedViewport(AABB2 const& viewport) const
{
	ImVec2 displaySize = ImGui::GetIO().DisplaySize;
	if (displaySize.x <= 0.f || displaySize.y <= 0.f) return AABB2(Vec2(0.f, 0.f), Vec2(0.f, 0.f));
	ImVec2 clientOrigin = ImGui::GetMainViewport()->Pos;
	Vec2 mins((viewport.m_mins.x - clientOrigin.x) / displaySize.x, (viewport.m_mins.y - clientOrigin.y) / displaySize.y);
	Vec2 maxs((viewport.m_maxs.x - clientOrigin.x) / displaySize.x, (viewport.m_maxs.y - clientOrigin.y) / displaySize.y);

	return AABB2(mins, maxs);
}

//-----------------------------------------------------------------------------------------------
AABB2 ImGUISystem::GetSecondaryViewport() const
{
	return GetNormalizedViewport(m_secondaryViewport);
}

//-----------------------------------------------------------------------------------------------
AABB2 ImGUISystem::GetMainViewport() const
{
	return GetNormalizedViewport(m_mainViewport);
}
#pragma endregion HelperFunctions

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_BrushSettingsIcon()
{
	if (!m_owner)					return;
	if (!m_owner->m_editorSystem)	return;

	BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
	if (!brushSystem) return;

	// Only display one icon setting at a time
	ToggleImGUIIconSettingsOff();
	m_canShowBrushSettings = true;
	m_transformMode = 0;
	ImGui::SetWindowFocus("Brush Settings");

	BrushSettings const& brushSettings = brushSystem->GetBrushSettings();
	m_brushShape = brushSettings.m_brushShape == CYLINDER ? 1 : (brushSettings.m_brushShape == CUBE ? 2 : 0);
	m_brushOperation = static_cast<int>(brushSettings.m_brushOperation);
	m_brushRadius = brushSettings.m_radius > 0 ? brushSettings.m_radius : 3;
	m_brushHeight = brushSettings.m_height > 0 ? brushSettings.m_height : 5;
	m_cubeBrushSize[0] = brushSettings.m_sizeX > 0 ? brushSettings.m_sizeX : 5;
	m_cubeBrushSize[1] = brushSettings.m_sizeY > 0 ? brushSettings.m_sizeY : 5;
	m_cubeBrushSize[2] = brushSettings.m_sizeZ > 0 ? brushSettings.m_sizeZ : 5;
	m_isBrushHollow = brushSettings.m_isHollow;

	m_brushNoiseSettings = ImGuiNoiseSettings();
	if (brushSettings.m_pattern.m_perlinScale > 0.f)
	{
		m_brushNoiseSettings.m_noiseType = 1;
		m_brushNoiseSettings.m_scale = brushSettings.m_pattern.m_perlinScale;
	}

	std::string palette = brushSettings.m_pattern.m_paletteText;
	if (palette.empty())
	{
		palette = "stone";
	}

	std::string mask;
	for (BlockState const& state : brushSettings.m_maskedBlocks)
	{
		if (!mask.empty())
		{
			mask += ",";
		}
		mask += GetBlockDisplayName(state.m_blockID, state.m_variant);
	}
	std::string source = GetBlockDisplayName(brushSettings.m_replaceSource.m_blockID, brushSettings.m_replaceSource.m_variant);
	m_brushPaletteText[palette.copy(m_brushPaletteText, sizeof(m_brushPaletteText) - 1)] = '\0';
	m_brushMaskText[mask.copy(m_brushMaskText, sizeof(m_brushMaskText) - 1)] = '\0';
	m_brushSourceText[source.copy(m_brushSourceText, sizeof(m_brushSourceText) - 1)] = '\0';
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_SelectionSettingsIcon()
{
	// Validation Check
	if (!m_owner)										return;
	if (!m_owner->m_editorSystem)						return;

	SelectionManager* selectionManager = m_owner->m_editorSystem->m_selectionManager;
	if (!selectionManager)								return;

	Player* player = m_owner->m_player;
	if (!player)										return;

	player->CancelBrushPainting();

	BrushSystem* brush = m_owner->m_editorSystem->m_brushSystem;
	if (brush)
	{
		brush->SetBrushEnabled(false);
	}

	ToggleImGUIIconSettingsOff();
	m_canShowSelectionSettings = true;
	m_transformMode = 0;
	ImGui::SetWindowFocus("Selection Settings");

	IntVec3 positionOne = selectionManager->GetPositionOne();
	IntVec3 positionTwo = selectionManager->GetPositionTwo();

	m_selectionPositionOne[0] = positionOne.x;
	m_selectionPositionOne[1] = positionOne.y;
	m_selectionPositionOne[2] = positionOne.z;

	m_selectionPositionTwo[0] = positionTwo.x;
	m_selectionPositionTwo[1] = positionTwo.y;
	m_selectionPositionTwo[2] = positionTwo.z;
}

//-------------------------------------------------------------------------
void ImGUISystem::ToggleImGUIIconSettingsOff()
{
	m_inspectToolActive = false;
	m_canShowBrushSettings = false;
	m_canShowSelectionSettings = false;
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_BrushSettingsInfo()
{
	if (!m_canShowBrushSettings)					return;
	if (!m_owner)									return;
	if (!m_owner->m_editorSystem)					return;
	if (!m_owner->m_editorSystem->m_brushSystem)	return;

	BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
	if (!brushSystem)										return;

	if (ImGui::Begin("Brush Settings", &m_canShowBrushSettings, ImGuiWindowFlags_HorizontalScrollbar))
	{
		ImGui::TextUnformatted(brushSystem->IsEnabled() ? "Brush enabled" : "Brush disabled");

		BrushSettings const& brushSettings = brushSystem->GetBrushSettings();
		ImGui::Text("Applied palette entries: %i", static_cast<int>(brushSettings.m_pattern.m_blocks.size()));
		ImGui::TextUnformatted("Edit draft settings:");
		ImGui::Combo("Shape", &m_brushShape, "Sphere\0Cylinder\0Cube\0");
		ImGui::Combo("Operation", &m_brushOperation, "Paint\0Add to air\0Remove\0Replace\0");
		if (m_brushShape == 2)
		{
			ImGui::InputInt3("Size X / Y / Z", m_cubeBrushSize);
		}
		else
		{
			ImGui::InputInt("Radius", &m_brushRadius);
			if (m_brushShape == 1)
			{
				ImGui::InputInt("Height", &m_brushHeight);
			}
		}

		ImGui::Checkbox("Hollow", &m_isBrushHollow);
		if (m_brushOperation != 2)
		{
			Update_ImGUI_Pattern("Palette", m_brushPaletteText, sizeof(m_brushPaletteText), m_blockDropdownSearch[0]);
			Update_ImGUI_NoiseSettings(m_brushNoiseSettings);

			Update_ImGUI_RotationControls("Destination rotation", m_brushRotation);
		}
		if (m_brushOperation == 3)
		{
			ImGui::InputText("Replace source", m_brushSourceText, sizeof(m_brushSourceText));

			m_blockDropdownSettings.m_label = "Replace source: Choose block";
			m_blockDropdownSettings.m_blockText = m_brushSourceText;
			m_blockDropdownSettings.m_bufferSize = sizeof(m_brushSourceText);
			m_blockDropdownSettings.m_searchFilter = &m_blockDropdownSearch[1];
			m_blockDropdownSettings.m_canAppendToList = false;
			Update_ImGui_BlockDropdown();

			Update_ImGUI_RotationControls("Source rotation filter", m_brushSourceRotation);
		}
		ImGui::TextWrapped("Use comma-separated block names, for example stone,dirt.");
		if (ImGui::Button("Apply Settings and Enable"))
		{
			m_owner->m_player->CancelBrushPainting();
			EventArgs args;
			char const* operations[] = { "paint", "add", "remove", "replace" };
			args.SetValue("operation", operations[m_brushOperation]);
			args.SetValue("radius", Stringf("%i", m_brushRadius));
			args.SetValue("height", Stringf("%i", m_brushHeight));
			args.SetValue("x", Stringf("%i", m_cubeBrushSize[0]));
			args.SetValue("y", Stringf("%i", m_cubeBrushSize[1]));
			args.SetValue("z", Stringf("%i", m_cubeBrushSize[2]));
			args.SetValue("hollow", m_isBrushHollow ? "true" : "false");
			args.SetValue("blocks", m_brushPaletteText);
			args.SetValue("source", m_brushSourceText);
			if (m_brushOperation != 2)
			{
				SetNoiseArguments(args, m_brushNoiseSettings);
				if (m_brushRotation[0] != 0)
				{
					char const* axes[] = { "", "x", "y", "z" };
					args.SetValue("axis", axes[m_brushRotation[0]]);
				}
				if (m_brushRotation[1] != 0)
				{
					char const* faces[] = { "", "north", "east", "south", "west", "top", "bottom" };
					args.SetValue("face", faces[m_brushRotation[1]]);
					args.SetValue("rotate", Stringf("%i", m_brushRotation[2]));
				}
			}
			if (m_brushOperation == 3)
			{
				if (m_brushSourceRotation[0] != 0)
				{
					char const* axes[] = { "", "x", "y", "z" };
					args.SetValue("sourceaxis", axes[m_brushSourceRotation[0]]);
				}
				if (m_brushSourceRotation[1] != 0)
				{
					char const* faces[] = { "", "north", "east", "south", "west", "top", "bottom" };
					args.SetValue("sourceface", faces[m_brushSourceRotation[1]]);
					args.SetValue("sourcerotate", Stringf("%i", m_brushSourceRotation[2]));
				}
			}

			if (m_brushShape == 0)
			{
				brushSystem->OnCommand_sphere(args);
			}
			else if (m_brushShape == 1)
			{
				brushSystem->OnCommand_cylinder(args);
			}
			else
			{
				brushSystem->OnCommand_cube(args);
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("Disable Brush"))
		{
			m_owner->m_player->CancelBrushPainting();
			brushSystem->SetBrushEnabled(false);
		}
		ImGui::Separator();
		ImGui::InputText("Global Mask", m_brushMaskText, sizeof(m_brushMaskText));

		m_blockDropdownSettings.m_label = "Global Mask: Add block";
		m_blockDropdownSettings.m_blockText = m_brushMaskText;
		m_blockDropdownSettings.m_bufferSize = sizeof(m_brushMaskText);
		m_blockDropdownSettings.m_searchFilter = &m_blockDropdownSearch[2];
		m_blockDropdownSettings.m_canAppendToList = true;
		Update_ImGui_BlockDropdown();

		Update_ImGUI_RotationControls("Mask rotation filter", m_brushMaskRotation);
		if (ImGui::Button("Apply Mask"))
		{
			m_owner->m_player->CancelBrushPainting();

			EventArgs args;
			if (m_brushMaskText[0] != '\0')
			{
				args.SetValue("blocks", m_brushMaskText);
				if (m_brushMaskRotation[0] != 0)
				{
					char const* axes[] = { "", "x", "y", "z" };
					args.SetValue("axis", axes[m_brushMaskRotation[0]]);
				}
				if (m_brushMaskRotation[1] != 0)
				{
					char const* faces[] = { "", "north", "east", "south", "west", "top", "bottom" };
					args.SetValue("face", faces[m_brushMaskRotation[1]]);
					args.SetValue("rotate", Stringf("%i", m_brushMaskRotation[2]));
				}

			}
			brushSystem->OnCommand_globalmask(args);
		}
		ImGui::SameLine();
		if (ImGui::Button("Clear Mask"))
		{
			m_owner->m_player->CancelBrushPainting();
			m_brushMaskText[0] = '\0';
			EventArgs args;
			brushSystem->OnCommand_globalmask(args);
		}
		ImGui::Text("Current mask entries: %i", static_cast<int>(brushSystem->GetBrushSettings().m_maskedBlocks.size()));
		if (ImGui::Button("Cancel Stroke"))
		{
			m_owner->m_player->CancelBrushPainting();
		}
		ImGui::TextWrapped("Hold LMB over the world to paint. Release to apply one undoable stroke. Hold RMB to fly the camera. Leaving the viewport or opening the console/inventory cancels the stroke.");
		ImGui::TextWrapped("Palette and dimension fields are drafts until Apply Settings. Errors appear in DevConsole. Add anchors outside the hit block; other operations anchor on the hit block.");
	}
	ImGui::End();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_SelectionSettingsInfo()
{
	// Validation Check
	if (!m_canShowSelectionSettings)	return;
	if (!m_owner)						return;
	if (!m_owner->m_editorSystem)		return;

	SelectionManager* selectionManager = m_owner->m_editorSystem->m_selectionManager;
	if (!selectionManager)				return;

	Player* player = m_owner->m_player;
	if (!player)						return;

	if (ImGui::Begin("Selection Settings", &m_canShowSelectionSettings, ImGuiWindowFlags_HorizontalScrollbar))
	{
		IntVec3 positionOne = selectionManager->GetPositionOne();
		IntVec3 positionTwo = selectionManager->GetPositionTwo();

		ImGui::TextUnformatted(selectionManager->HasValidSelection() ? "Selection ready" : "Select both positions");

		if (selectionManager->HasPositionOne())
		{
			ImGui::Text("Position 1: (%i, %i, %i)", positionOne.x, positionOne.y, positionOne.z);
		}
		if (selectionManager->HasPositionTwo())
		{
			ImGui::Text("Position 2: (%i, %i, %i)", positionTwo.x, positionTwo.y, positionTwo.z);
		}

		ImGui::TextUnformatted("Edit draft positions:");
		ImGui::InputInt3("Position 1", m_selectionPositionOne);
		ImGui::InputInt3("Position 2", m_selectionPositionTwo);

		if (ImGui::Button("Apply Positions"))
		{
			selectionManager->SetSelectionPositionOne(IntVec3(m_selectionPositionOne[0], m_selectionPositionOne[1], m_selectionPositionOne[2]));
			selectionManager->SetSelectionPositionTwo(IntVec3(m_selectionPositionTwo[0], m_selectionPositionTwo[1], m_selectionPositionTwo[2]));
		}
		ImGui::SameLine();
		if (ImGui::Button("Read Current Positions"))
		{
			m_selectionPositionOne[0] = positionOne.x;
			m_selectionPositionOne[1] = positionOne.y;
			m_selectionPositionOne[2] = positionOne.z;

			m_selectionPositionTwo[0] = positionTwo.x;
			m_selectionPositionTwo[1] = positionTwo.y;
			m_selectionPositionTwo[2] = positionTwo.z;
		}

		ImGui::Separator();

		ImGui::BeginDisabled(!selectionManager->HasValidSelection());

		Update_ImGUI_RotationControls("Destination rotation", m_selectionRotation);
		Update_ImGUI_NoiseSettings(m_selectionNoiseSettings);
		Update_ImGUI_Pattern("Fill blocks", m_selectionBlockText, sizeof(m_selectionBlockText), m_blockDropdownSearch[3]);

		if (ImGui::Button("Fill Selection"))
		{
			EventArgs args;
			args.SetValue("block", m_selectionBlockText);
			SetNoiseArguments(args, m_selectionNoiseSettings);
			if (m_selectionRotation[0] != 0)
			{
				char const* axes[] = { "", "x", "y", "z" };
				args.SetValue("axis", axes[m_selectionRotation[0]]);
			}
			if (m_selectionRotation[1] != 0)
			{
				char const* faces[] = { "", "north", "east", "south", "west", "top", "bottom" };
				args.SetValue("face", faces[m_selectionRotation[1]]);
				args.SetValue("rotate", Stringf("%i", m_selectionRotation[2]));
			}

			selectionManager->OnCommand_set(args, "Fill selection");
		}

		ImGui::InputText("Replace source", m_selectionReplaceSourceText, sizeof(m_selectionReplaceSourceText));
		m_blockDropdownSettings.m_label = "Replace source: Choose block";
		m_blockDropdownSettings.m_blockText = m_selectionReplaceSourceText;
		m_blockDropdownSettings.m_bufferSize = sizeof(m_selectionReplaceSourceText);
		m_blockDropdownSettings.m_searchFilter = &m_blockDropdownSearch[4];
		m_blockDropdownSettings.m_canAppendToList = false;
		Update_ImGui_BlockDropdown();

		Update_ImGUI_RotationControls("Source rotation filter", m_selectionSourceRotation);

		Update_ImGUI_Pattern("Replace target blocks", m_selectionReplaceTargetText, sizeof(m_selectionReplaceTargetText), m_blockDropdownSearch[5]);

		if (ImGui::Button("Replace Blocks"))
		{
			EventArgs args;
			args.SetValue("from", m_selectionReplaceSourceText);
			args.SetValue("to", m_selectionReplaceTargetText);
			SetNoiseArguments(args, m_selectionNoiseSettings);
			if (m_selectionRotation[0] != 0)
			{
				char const* axes[] = { "", "x", "y", "z" };
				args.SetValue("axis", axes[m_selectionRotation[0]]);
			}
			if (m_selectionRotation[1] != 0)
			{
				char const* faces[] = { "", "north", "east", "south", "west", "top", "bottom" };
				args.SetValue("face", faces[m_selectionRotation[1]]);
				args.SetValue("rotate", Stringf("%i", m_selectionRotation[2]));
			}
			if (m_selectionSourceRotation[0] != 0)
			{
				char const* axes[] = { "", "x", "y", "z" };
				args.SetValue("sourceaxis", axes[m_selectionSourceRotation[0]]);
			}
			if (m_selectionSourceRotation[1] != 0)
			{
				char const* faces[] = { "", "north", "east", "south", "west", "top", "bottom" };
				args.SetValue("sourceface", faces[m_selectionSourceRotation[1]]);
				args.SetValue("sourcerotate", Stringf("%i", m_selectionSourceRotation[2]));
			}

			selectionManager->OnCommand_replace(args);
		}

		ImGui::InputInt3("Move offset", m_selectionMoveOffset);
		if (ImGui::Button("Move Blocks"))
		{
			IntVec3 offset(m_selectionMoveOffset[0], m_selectionMoveOffset[1], m_selectionMoveOffset[2]);
			if (offset != IntVec3::ZERO)
			{
				selectionManager->OnCommand_move(offset);
			}
		}

		ImGui::EndDisabled();

		ImGui::Separator();

		if (ImGui::Button("Clear Selection"))
		{
			selectionManager->ClearSelection();
		}

		ImGui::TextWrapped("LMB sets position 1. Shift + LMB sets position 2. Click a selection handle to adjust it. Hold RMB to fly the camera.");
		ImGui::TextWrapped("Ctrl+C copies, Ctrl+X cuts, Ctrl+V pastes, and Ctrl+Z undoes while the world viewport receives keyboard input.");
		ImGui::TextWrapped("Position fields are drafts until Apply Positions. Read Current Positions refreshes them after viewport edits. Errors appear in DevConsole.");
	}
	ImGui::End();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_SelectionInteraction()
{
	if (!IsSelectionToolActive())			return;
	if (!CanUseWorldEditInput())			return;

	SelectionManager* selectionManager = m_owner->m_editorSystem->m_selectionManager;
	if (!selectionManager)					return;

	AABB2 viewport;
	if (!TryGetBrushViewport(viewport))		return;

	Player* player = m_owner->m_player;
	ImVec2 mousePosition = ImGui::GetMousePos();
	Vec2 pointerPosition(mousePosition.x, mousePosition.y);

	BlockRaycastResult raycastBlockHit = player->RaycastLookAtBlock(viewport, pointerPosition, SELECTION_BLOCK_RANGE);
	player->m_blockRaycastResult = raycastBlockHit;

	if (!g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))	return;

	bool isControlDown = g_engine->m_input->IsKeyDown(KEYCODE_CONTROL);
	bool isAltDown = g_engine->m_input->IsKeyDown(KEYCODE_ALT);
	bool isSuperDown = g_engine->m_input->IsKeyDown(KEYCODE_LWIN) || g_engine->m_input->IsKeyDown(KEYCODE_RWIN);
	if (isControlDown || isAltDown || isSuperDown)							return;

	if (selectionManager->IsSelectionPointHovered())						return;
	if (selectionManager->IsSelectionPointSelected())						return;
	if (!raycastBlockHit.m_didImpact)										return;

	if (g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT))
	{
		selectionManager->SetSelectionPositionTwo(raycastBlockHit.m_impactBlockCoords);
	}
	else
	{
		selectionManager->SetSelectionPositionOne(raycastBlockHit.m_impactBlockCoords);
	}
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_TransformControls()
{
	if (!m_owner)												return;
	if (!m_owner->m_editorSystem)								return;

	Player* player = m_owner->m_player;
	if (!player)												return;

	if (ImGui::Begin("Transform Properties"))
	{
		if (ImGui::Combo("Tool", &m_transformMode, "Selection\0Block face\0Block axis\0Clipboard\0Stamp\0"))
		{
			m_inspectToolActive = false;
			m_transformQuarterTurns = 0;
			if (m_transformMode == 4)
			{
				ActivateStampTool();
			}
			else if (m_transformMode == 3)
			{
				player->CancelBrushPainting();
				BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
				if (brushSystem)
				{
					brushSystem->SetBrushEnabled(false);
				}
			}
		}
		if (m_transformMode == 1 || m_transformMode == 2)
		{
			ImGui::TextWrapped("Click a world block to select the transform target. RMB moves the camera.");
			if (m_hasTransformBlock)
			{
				ImGui::Text("Block: %i, %i, %i", m_transformBlock[0], m_transformBlock[1], m_transformBlock[2]);
			}
			else
			{
				ImGui::TextDisabled("No target block selected");
			}
		}
		if (m_transformMode == 1 && ImGui::Combo("Face", &m_transformFace, "North\0East\0South\0West\0Top\0Bottom\0"))
		{
			m_transformQuarterTurns = 0;
		}
		if (m_transformMode == 2)
		{
			ImU32 colors[] = { IM_COL32(230, 70, 70, 255), IM_COL32(80, 210, 90, 255), IM_COL32(80, 140, 255, 255) };
			char const* labels[] = { "X", "Y", "Z" };
			ImGui::BeginDisabled(!m_hasTransformBlock);
			for (int axis = 0; axis < 3; axis++)
			{
				if (axis != 0)
				{
					ImGui::SameLine();
				}

				ImGui::PushStyleColor(ImGuiCol_Text, colors[axis]);
				if (ImGui::RadioButton(labels[axis], m_transformAxis == axis))
				{
					m_transformAxis = axis;
					ApplyDesignerRotation(90);
				}
				ImGui::PopStyleColor();
			}
			ImGui::EndDisabled();
		}

		ClipboardManager* clipboardManager = m_owner->m_editorSystem->m_clipboardManager;
		bool canRotate = m_transformMode == 1 ? m_hasTransformBlock : m_transformMode == 3 && clipboardManager && clipboardManager->HasClipboard();
		if (m_transformMode == 3)
		{
			ImGui::TextWrapped("Arrow keys move relative to player facing. Page Up / Down moves vertically. Ctrl+V pastes the preview.");
			if (clipboardManager && clipboardManager->HasClipboard())
			{
				ImGui::Checkbox("Show preview", &clipboardManager->m_canShowPreview);
				ImGui::Checkbox("Override destination biomes", &clipboardManager->m_overridePasteBiome);

				IntVec3 offset = clipboardManager->GetClipboardOffset();
				int offsetValues[3] = { offset.x, offset.y, offset.z };
				if (ImGui::InputInt3("Paste offset X / Y / Z", offsetValues))
				{
					IntVec3 newOffset(offsetValues[0], offsetValues[1], offsetValues[2]);
					clipboardManager->MoveClipboard(newOffset - offset);
				}
			}
		}
		if (m_transformMode == 1 || m_transformMode == 3)
		{
			ImGui::BeginDisabled(!canRotate);
			ImVec2 start = ImGui::GetCursorScreenPos();
			ImGui::InvisibleButton("Rotation ring", ImVec2(160.f, 160.f));

			ImDrawList* drawList = ImGui::GetWindowDrawList();
			ImVec2 center = ImVec2(start.x + 80.f, start.y + 80.f);
			drawList->AddCircle(center, 58.f, IM_COL32(255, 180, 60, 255), 48, 3.f);

			char const* labels[] = { "0", "90", "180", "270" };
			for (int quarter = 0; quarter < 4; quarter++)
			{
				float angle = (float)quarter * 90.f;
				ImVec2 point(center.x + CosDegrees(angle) * 58.f, center.y - SinDegrees(angle) * 58.f);
				drawList->AddCircleFilled(point, 5.f, IM_COL32(255, 220, 140, 255));
				drawList->AddText(ImVec2(point.x + 6.f, point.y), IM_COL32(255, 220, 140, 255), labels[quarter]);
			}
			ImVec2 mouse = ImGui::GetMousePos();
			float pointerAngle = Atan2Degrees(center.y - mouse.y, mouse.x - center.x);
			if (ImGui::IsItemActivated())
			{
				m_transformDragAngle = pointerAngle;
			}

			if (canRotate && ImGui::IsItemActive())
			{
				float delta = pointerAngle - m_transformDragAngle;
				while (delta > 180.f)		delta -= 360.f;
				while (delta < -180.f)		delta += 360.f;

				if (delta >= 90.f || delta <= -90.f)
				{
					int degrees = delta > 0.f ? 90 : -90;
					ApplyDesignerRotation(degrees);
					m_transformDragAngle += (float)degrees;
				}
			}

			float indicatorAngle = (float)m_transformQuarterTurns * 90.f;
			ImVec2 startPosition = center;
			ImVec2 endPosition = ImVec2(center.x + CosDegrees(indicatorAngle) * 48.f, center.y - SinDegrees(indicatorAngle) * 48.f);
			float lineThickness = 3.f;
			drawList->AddLine(center, endPosition, IM_COL32(255, 255, 255, 255), lineThickness);

			ImGui::Text("Relative turn: %i degrees", m_transformQuarterTurns * 90);
			if (ImGui::Button("-90 degrees"))
			{
				ApplyDesignerRotation(-90);
			}

			ImGui::SameLine();
			if (ImGui::Button("+90 degrees"))
			{
				ApplyDesignerRotation(90);
			}
			ImGui::EndDisabled();
		}
	}
	ImGui::End();
	if (m_transformMode != 1 && m_transformMode != 2)		return;
	if (!CanUseWorldEditInput())							return;

	AABB2 viewport;
	if (!TryGetBrushViewport(viewport))						return;
	if (!ImGui::IsMouseClicked(ImGuiMouseButton_Left))		return;

	ImVec2 mouse = ImGui::GetMousePos();
	BlockRaycastResult hit = player->RaycastLookAtBlock(viewport, Vec2(mouse.x, mouse.y), SELECTION_BLOCK_RANGE);
	if (!hit.m_didImpact)									return;

	m_transformBlock[0] = hit.m_impactBlockCoords.x;
	m_transformBlock[1] = hit.m_impactBlockCoords.y;
	m_transformBlock[2] = hit.m_impactBlockCoords.z;
	m_transformQuarterTurns = 0;
	m_hasTransformBlock = true;
}

//-------------------------------------------------------------------------
void ImGUISystem::ApplyDesignerRotation(int degrees)
{
	if (!m_owner->m_editorSystem)	return;
	if (degrees % 90 != 0)			return;
	if (degrees % 360 == 0)			return;
	if (!m_owner)					return;


	if (m_transformMode == 3)
	{
		ClipboardManager* clipboardManager = m_owner->m_editorSystem->m_clipboardManager;
		if (!clipboardManager)		return;
		if (!clipboardManager->HasClipboard()) return;
		clipboardManager->RotateClipboard(degrees);
	}
	else if (m_transformMode == 1 || m_transformMode == 2)
	{
		SelectionManager* selectionManager = m_owner->m_editorSystem->m_selectionManager;
		if (!selectionManager)		return;
		if (!m_hasTransformBlock)	return;

		World* world = m_owner->m_world;
		if (!world)					return;

		IntVec3 blockCoords(m_transformBlock[0], m_transformBlock[1], m_transformBlock[2]);
		BlockState beforeRotation;
		if (!world->GetBlockState(blockCoords, beforeRotation)) return;

		selectionManager->ApplyBlockRotation(blockCoords, m_transformMode == 2 ? BlockRotationOperation::AXIS : BlockRotationOperation::FACE, m_transformAxis, m_transformFace, degrees);

		BlockState afterRotation;
		if (!world->GetBlockState(blockCoords, afterRotation))		return;
		if (AreBlockStatesEqual(beforeRotation, afterRotation))		return;
		if (m_transformMode == 2)									return;
	}
	else
	{
		return;
	}
	m_transformQuarterTurns = ((m_transformQuarterTurns + (degrees % 360) / 90) % 4 + 4) % 4;
}

//-------------------------------------------------------------------------
bool ImGUISystem::CanUseWorldEditInput() const
{
	if (!m_owner)															return false;
	if (!m_owner->m_editorSystem)											return false;
	if (!m_owner->m_player)													return false;
	if (!m_owner->m_isImGUIShown)											return false;
	if (g_engine->m_console->IsOpen())										return false;
	if (g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON))			return false;

	Player* player = m_owner->m_player;
	if (player->m_inventorySystem && player->m_inventorySystem->IsOpen())	return false;

	ImGuiIO const& io = ImGui::GetIO();
	if (io.WantTextInput)													return false;

	BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
	if (brushSystem && brushSystem->IsStrokeActive())						return false;

	AABB2 viewport;
	return TryGetBrushViewport(viewport);
}

//-------------------------------------------------------------------------
bool ImGUISystem::CanUseWorldEditShortcuts() const
{
	if (!m_owner)															return false;
	if (!m_owner->m_editorSystem)											return false;
	if (!m_owner->m_player)													return false;
	if (!m_owner->m_isImGUIShown)											return false;
	if (g_engine->m_console->IsOpen())										return false;
	if (g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON))			return false;

	Player* player = m_owner->m_player;
	if (player->m_inventorySystem && player->m_inventorySystem->IsOpen())	return false;

	ImGuiIO const& io = ImGui::GetIO();
	if (io.WantTextInput)													return false;
	if (m_isWindowPopupDialogEnabled)										return false;
	if (ImGui::IsAnyItemActive())											return false;
	if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))				return false;

	BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
	if (brushSystem && brushSystem->IsStrokeActive())						return false;

	return true;
}

//-------------------------------------------------------------------------
void ImGUISystem::SaveLogsToFile(std::string fileName)
{
	std::filesystem::path folder("Data/Logs");
	std::error_code errorCode;
	std::filesystem::create_directories(folder, errorCode);
	if (errorCode)
	{
		g_engine->m_console->AddLine("ERROR: Could not create log directory: " + errorCode.message(), DevConsole::COLOR_ERROR);
		return;
	}

	std::string timestamp = g_engine->m_console->GetCurrentTimestamp();
	for (char& character : timestamp)
	{
		if (character == ':' || character == ' ') character = '-';
	}

	std::filesystem::path path = folder / (fileName + "-" + timestamp + ".txt");
	int suffix = 1;
	while (std::filesystem::exists(path, errorCode) && !errorCode)
	{
		path = folder / (fileName + "-" + timestamp + "-" + std::to_string(suffix++) + ".txt");
	}

	if (errorCode)
	{
		g_engine->m_console->AddLine("ERROR: Could not resolve log path: " + errorCode.message(), DevConsole::COLOR_ERROR);
		return;
	}

	std::ofstream output(path);
	for (DevConsoleLine const& line : g_engine->m_console->GetLines())
	{
		if (fileName == "Commands")
		{
			if (line.m_text.compare(0, 2, "> ") == 0) output << line.m_text.substr(2) << '\n';
			continue;
		}
		output << g_engine->m_console->GetFormattedLine(line) << '\n';
	}
	output.close();
	if (!output)
	{
		g_engine->m_console->AddLine("ERROR: Could not write " + path.string(), DevConsole::COLOR_ERROR);
		return;
	}
	g_engine->m_console->AddLine("Exported " + path.string(), DevConsole::COLOR_INFO_MINOR);
}

//-------------------------------------------------------------------------
void ImGUISystem::GetWorldCameraInputViewport(AABB2& out_viewport) const
{
	// Reset viewport
	out_viewport = AABB2(Vec2::ZERO, Vec2::ZERO);
	
	if (!m_owner)													return;
	if (!m_owner->m_isImGUIShown)									return;
	if (m_isWindowPopupDialogEnabled)								return;
	if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))		return;
	if (ImGui::IsAnyItemActive())									return;
	if (g_engine->m_input->IsKeyDown(KEYCODE_LEFT_MOUSE_BUTTON))	return;

	if (m_owner->m_mainViewportSpace == VIEWPORT_LOCAL)
	{
		if (m_isSecondaryViewportHovered) out_viewport = m_secondaryViewport;
		return;
	}

	ImGuiContext* context = ImGui::GetCurrentContext();
	if (context->HoveredWindow) return;

	out_viewport = m_mainViewport;
}

//-------------------------------------------------------------------------
bool ImGUISystem::TryGetBrushViewport(AABB2& viewport) const
{
	if (!m_owner)												return false;
	if (!m_owner->m_isImGUIShown)								return false;
	if (m_isWindowPopupDialogEnabled)							return false;
	if (ImGui::IsAnyItemActive())								return false;
	if (ImGui::IsAnyItemHovered())								return false;
	if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))	return false;

	if (m_owner->m_mainViewportSpace == VIEWPORT_WORLD)
	{
		viewport = m_mainViewport;
		if (ImGui::GetIO().WantCaptureMouse)					return false;
	}
	else
	{
		viewport = m_secondaryViewport;
		if (!m_isSecondaryViewportHovered)						return false;
	}
	ImVec2 mousePosition = ImGui::GetMousePos();
	return viewport.m_maxs.x > viewport.m_mins.x && viewport.m_maxs.y > viewport.m_mins.y && mousePosition.x >= viewport.m_mins.x && mousePosition.x < viewport.m_maxs.x && mousePosition.y >= viewport.m_mins.y && mousePosition.y < viewport.m_maxs.y;
}

//-------------------------------------------------------------------------
bool ImGUISystem::CanUseWorldBrushViewport() const
{
	if (!m_owner)													return false;
	if (!m_owner->m_world)											return false;
	if (!m_owner->m_editorSystem)									return false;

	Player* player = m_owner->m_player;
	if (!player)													return false;

	if (g_engine->m_console->IsOpen())								return false;
	if (g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON))	return false;

	ImGuiIO const& io = ImGui::GetIO();
	if (io.WantTextInput || io.WantCaptureKeyboard)					return false;

	BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
	if (brushSystem && brushSystem->IsStrokeActive())				return false;

	AABB2 viewport;
	return TryGetBrushViewport(viewport);
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_BrushPainting()
{
	if (!m_owner)					return;

	World* world = m_owner->m_world;
	if (!world)						return;

	EditorSystem* editorSystem = m_owner->m_editorSystem;
	if (!editorSystem)				return;

	Player* player = m_owner->m_player;
	if (!player)					return;

	BrushSystem* brush = editorSystem->m_brushSystem;
	if (!brush || !brush->IsEnabled())
	{
		player->CancelBrushPainting();
		return;
	}

	// Check whether the viewport can receive brush input.
	AABB2 viewport;
	bool isWorldViewportHovered = TryGetBrushViewport(viewport);
	bool isConsoleOpen			= g_engine->m_console->IsOpen();
	bool isInventoryOpen		= player->m_inventorySystem && player->m_inventorySystem->IsOpen();
	bool isMovingCamera			= g_engine->m_input->IsKeyDown(KEYCODE_RIGHT_MOUSE_BUTTON);
	bool isEscapePressed		= g_engine->m_input->WasKeyJustPressed(KEYCODE_ESC);

	bool canPaint				= isWorldViewportHovered && !isConsoleOpen && !isInventoryOpen && !isMovingCamera;
	bool isPaintHeld			= g_engine->m_input->IsKeyDown(KEYCODE_LEFT_MOUSE_BUTTON);
	bool isPaintPressed			= g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON);

	// Convert the mouse position into a world-space ray.
	BlockRaycastResult blockHitResult;
	if (canPaint)
	{
		ImVec2 mousePosition = ImGui::GetMousePos();
		blockHitResult = player->RaycastLookAtBlock(viewport, Vec2(mousePosition.x, mousePosition.y), PAINTER_BLOCK_RANGE);
	}

	// Update targeting and the current brush stroke.
	player->m_blockRaycastResult = blockHitResult;

	bool canUpdateStroke = canPaint && !isEscapePressed;
	player->Update_BrushInteraction(blockHitResult, isPaintHeld, isPaintPressed, canUpdateStroke);

	/// Draw the brush cursor and proposed change count.
	if (!canPaint || !blockHitResult.m_didImpact)	return;

	ImVec2 mousePosition	= ImGui::GetMousePos();
	ImVec2 viewportMins		= ImVec2(viewport.m_mins.x, viewport.m_mins.y);
	ImVec2 viewportMaxs		= ImVec2(viewport.m_maxs.x, viewport.m_maxs.y);
	float labelOffset		= 12.f;
	ImVec2 labelPosition	= ImVec2(mousePosition.x + labelOffset, mousePosition.y + labelOffset);

	bool isStrokeActive		= brush->IsStrokeActive();
	size_t changeCount		= brush->GetPreviewChanges().size();
	if (isStrokeActive)
	{
		changeCount = brush->GetStrokeChanges().size();
	}

	char const* strokeHint	= isStrokeActive ? " - release to apply" : "";
	std::string label		= Stringf("%i block changes%s", static_cast<int>(changeCount), strokeHint);

	ImU32 cursorColor		= IM_COL32(80, 190, 255, 255);
	ImU32 labelColor		= IM_COL32(255, 255, 255, 255);

	ImDrawList* drawList	= ImGui::GetForegroundDrawList();
	drawList->PushClipRect(viewportMins, viewportMaxs, true);
	drawList->AddCircle(mousePosition, 8.f, cursorColor, 24, 2.f);
	drawList->AddText(labelPosition, labelColor, label.c_str());
	drawList->PopClipRect();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Pattern(char const* label, char* paletteText, int bufferSize, ImGuiTextFilter& searchFilter)
{
	ImGui::PushID(label);
	ImGui::InputText(label, paletteText, bufferSize);
	ImGui::SetItemTooltip("Optional command syntax: 30%stone,60%dirt. Unweighted blocks share any remainder.");

	m_blockDropdownSettings.m_label				= "Add block";
	m_blockDropdownSettings.m_blockText			= paletteText;
	m_blockDropdownSettings.m_bufferSize		= bufferSize;
	m_blockDropdownSettings.m_searchFilter		= &searchFilter;
	m_blockDropdownSettings.m_canAppendToList	= true;
	Update_ImGui_BlockDropdown();

	std::string palette = paletteText;
	if (!palette.empty())
	{
		BlockPattern pattern;
		pattern.ParsePattern(palette);
		if (pattern.m_blocks.empty())	ImGui::TextDisabled("Check the block names and percentage weights.");

		Strings paletteEntries = SplitStringOnDelimiter(palette, ',');
		bool hasEditedPalette = false;
		int removedEntryIndex = -1;
		for (int entryIndex = 0; entryIndex < (int)paletteEntries.size(); entryIndex++)
		{
			std::string& paletteEntry	= paletteEntries[entryIndex];
			size_t percentageMarker		= paletteEntry.find('%');
			bool hasExplicitPercentage	= percentageMarker != std::string::npos;
			std::string blockName		= paletteEntry;
			double appliedPercentage	= pattern.GetPercentage((size_t)entryIndex);
			double enteredPercentage	= appliedPercentage;
			if (hasExplicitPercentage)
			{
				blockName = paletteEntry.substr(percentageMarker + 1);
				enteredPercentage = std::atof(paletteEntry.substr(0, percentageMarker).c_str());
			}

			ImGui::PushID(entryIndex);
			ImGui::SetNextItemWidth(85.f);
			if (ImGui::InputDouble("##Percentage", &enteredPercentage, 0.0, 0.0, "%.6f"))
			{
				enteredPercentage = ImClamp(enteredPercentage, 0.0, 100.0);
				paletteEntry = Stringf("%.6f%%", enteredPercentage) + blockName;
				hasEditedPalette = true;
			}

			ImGui::SetItemTooltip("Percentage weight (0 to 100). The applied weight is normalized.");
			ImGui::SameLine();
			if (hasExplicitPercentage)
			{
				if (ImGui::SmallButton("Auto"))
				{
					paletteEntry = blockName;
					hasEditedPalette = true;
				}
				ImGui::SetItemTooltip("Share any percentage left after the weighted blocks.");
				ImGui::SameLine();
			}

			if (ImGui::SmallButton("Remove"))
			{
				removedEntryIndex = entryIndex;
				hasEditedPalette = true;
			}
			ImGui::SameLine();
			ImGui::Text("%s (%.2f%%)", blockName.c_str(), appliedPercentage);
			ImGui::PopID();
		}

		if (hasEditedPalette)
		{
			std::string updatedPalette;
			for (int entryIndex = 0; entryIndex < (int)paletteEntries.size(); entryIndex++)
			{
				if (entryIndex == removedEntryIndex)	continue;
				if (!updatedPalette.empty())
				{
					updatedPalette += ",";
				}
				updatedPalette += paletteEntries[entryIndex];
			}

			if ((int)updatedPalette.size() < bufferSize)
			{
				updatedPalette.copy(paletteText, updatedPalette.size());
				paletteText[updatedPalette.size()] = '\0';
			}
			else
			{
				ImGui::TextDisabled("Palette text is full. Remove an entry to add more weights.");
			}
		}
	}
	ImGui::PopID();
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_NoiseSettings(ImGuiNoiseSettings& settings)
{
	ImGui::Combo("Noise", &settings.m_noiseType, "None\0Perlin\0");
	if (settings.m_noiseType == 0) return;

	ImGui::InputFloat("Noise Scale", &settings.m_scale, 0.f, 0.f, "%.9g");
	ImGui::SetItemTooltip("Larger values produce broader patches.");
}

//-------------------------------------------------------------------------
void ImGUISystem::SetNoiseArguments(EventArgs& args, ImGuiNoiseSettings const& settings) const
{
	if (settings.m_noiseType == 0) return;

	args.SetValue("noise", "perlin");
	args.SetValue("scale", Stringf("%.9g", settings.m_scale));
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_RotationControls(char const* label, int* settings)
{
	ImGui::PushID(label);
	ImGui::TextUnformatted(label);
	ImGui::Combo("Axis", &settings[0], "Unspecified\0X\0Y\0Z\0");
	ImGui::Combo("Face", &settings[1], "Unspecified\0North\0East\0South\0West\0Top\0Bottom\0");
	if (settings[1] != 0)
	{
		ImGui::InputInt("Rotate (degrees)", &settings[2], 90, 90);
	}
	ImGui::PopID();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_BlockDropdown()
{
	if (!m_owner)																			return;
	if (!m_owner->m_world)																	return;

	SpriteSheet* spriteSheet = m_owner->m_world->m_spriteSheet;
	if (!spriteSheet)																		return;

	BlockDropdownSettings settings = m_blockDropdownSettings;
	m_blockDropdownSettings = BlockDropdownSettings();

	if (!settings.m_label)																	return;
	if (!settings.m_searchFilter)															return;
	if (!settings.m_blockState && (!settings.m_blockText || settings.m_bufferSize <= 0))	return;

	ImGuiContext* context = ImGui::GetCurrentContext();
	if (!context)																			return;
	if (!context->WithinFrameScope)															return;
	if (context->CurrentWindowStack.Size <= 1)												return;
	if (!context->CurrentWindow)															return;
	if (context->CurrentWindow->SkipItems)													return;

	char const* label = settings.m_label;
	ImGuiTextFilter& searchFilter = *settings.m_searchFilter;

	IntVec2 atlasDimensions = IntVec2(spriteSheet->GetSpritesPerRow(), spriteSheet->GetSpritesPerColumn());
	ImTextureID textureID	= (ImTextureID)(intptr_t)spriteSheet->GetTexture().GetShaderResourceView();

	BlockID blockID = AIR;
	unsigned char variant = 0;
	bool hasCurrentBlockSelection = false;

	if (settings.m_blockState)
	{
		blockID = (BlockID)settings.m_blockState->m_blockID;
		variant = settings.m_blockState->m_variant;
		hasCurrentBlockSelection = true;
	}
	else
	{
		BlockState state = BlockDefinition::GetBlockAndVariantByName(settings.m_blockText);
		blockID = state.m_blockID;
		variant = state.m_variant;
		hasCurrentBlockSelection = blockID != INVALID_BLOCK_ID;
		if (settings.m_canAppendToList)		hasCurrentBlockSelection = false;
	}

	bool didUserChangedBlock = false;
	std::string blockPreview;
	if (hasCurrentBlockSelection && BlockDefinition::GetByID(blockID) != nullptr)
	{
		blockPreview = GetBlockDisplayName(blockID, variant);
	}
	else
	{
		blockPreview = "Choose a block...";
	}

	ImGui::PushID(label);
	ImGui::SetNextWindowSizeConstraints(ImVec2(280.f, 0.f), ImVec2(560.f, 420.f));

	if (ImGui::BeginCombo(label, blockPreview.c_str()))
	{
		if (ImGui::IsWindowAppearing())
		{
			ImGui::SetKeyboardFocusHere();
		}
		searchFilter.Draw("Search", -1.f);
		ImGui::Separator();

		int matchCount = 0;

		if (ImGui::BeginChild("##BlockResults", ImVec2(0.f, 280.f)))
		{
			for (BlockDefinition const* definition : BlockDefinition::s_definitions)
			{
				if (!definition)			continue;
				ImGui::PushID((int)definition->m_blockID);

				// Variant zero is already represented by the base row when defined.
				bool hasZeroVariant = definition->GetByVariant(0) != nullptr;
				for (int entryIndex = -1; entryIndex < (int)definition->m_variants.size(); entryIndex++)
				{
					if (entryIndex == -1 && hasZeroVariant) continue;
					unsigned char entryVariant = 0;
					std::string entryName = definition->m_name;
					if (entryIndex >= 0)
					{
						BlockVariantDefinition const& entry = definition->m_variants[entryIndex];
						entryVariant = entry.m_variant;
						entryName = entry.m_name;
					}

					std::string displayName = Stringf("%s (%i:%i)", entryName.c_str(), (int)definition->m_blockID, (int)entryVariant);
					std::string searchText = definition->m_name + " " + displayName;
					if (!searchFilter.PassFilter(searchText.c_str())) continue;

					matchCount++;
					ImGui::PushID(entryIndex);

					bool isCurrentBlockSelected = hasCurrentBlockSelection && blockID == definition->m_blockID && variant == entryVariant;
					ImVec2 rowStart = ImGui::GetCursorScreenPos();

					if (ImGui::Selectable("##Block", isCurrentBlockSelected, 0, ImVec2(0.f, 42.f)))
					{
						didUserChangedBlock = !isCurrentBlockSelected;
						blockID = definition->m_blockID;
						variant = entryVariant;
					}

					if (textureID && atlasDimensions.x > 0 && atlasDimensions.y > 0)
					{
						DrawImGuiInventoryBlock(m_owner->m_world, textureID, atlasDimensions, definition->m_blockID, entryVariant, ImVec2(rowStart.x + 23.f, rowStart.y + 21.f), 17.f);
					}
					if (definition->m_blockID == AIR)
					{
						ImGui::GetWindowDrawList()->AddText(ImVec2(rowStart.x + 9.f, rowStart.y + 13.f), ImGui::GetColorU32(ImGuiCol_TextDisabled), "Air");
					}
					ImGui::GetWindowDrawList()->AddText(ImVec2(rowStart.x + 50.f, rowStart.y + 13.f), ImGui::GetColorU32(ImGuiCol_Text), displayName.c_str());
					ImGui::PopID();
				}
				ImGui::PopID();
			}

			if (matchCount == 0)
			{
				ImGui::TextDisabled("No matching blocks.");
			}
		}
		ImGui::EndChild();
		ImGui::EndCombo();
		ImGui::PopID();

		if (!didUserChangedBlock)		return;

		if (settings.m_blockState)
		{
			settings.m_blockState->m_blockID = blockID;
			settings.m_blockState->m_variant = variant;
			return;
		}

		std::string result;
		if (settings.m_canAppendToList && settings.m_blockText[0] != '\0')
		{
			result = settings.m_blockText;
			result += ",";
		}
		result += GetBlockDisplayName(blockID, variant);
		if ((int)result.size() >= settings.m_bufferSize)
		{
			ImGui::TextDisabled("Block text is full. Remove an entry before adding another.");
			return;
		}
		result.copy(settings.m_blockText, result.size());
		settings.m_blockText[result.size()] = '\0';
	}

	ImGui::PopID();

	if (!didUserChangedBlock) return;
}
//-------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker_Clipboard()
{
	if (!m_owner)					return;
	if (!m_owner->m_editorSystem)	return;
	
	World* world = m_owner->m_world;
	if (!world)						return;
	
	ClipboardManager* clipboardManager = m_owner->m_editorSystem->m_clipboardManager;
	if (!clipboardManager)			return;

	if (ImGui::Begin("Clipboard"))
	{
		if (ImGui::Button("Copy selection")) clipboardManager->OnCommand_copy();
		ImGui::BeginDisabled(!clipboardManager->HasClipboard());
		if (ImGui::Button("Save schematic"))
		{
			OpenSaveSchematicDialog();
		}
		ImGui::SameLine();
		if (ImGui::Button("Remove")) clipboardManager->RemoveActiveEntry();
		ImGui::EndDisabled();

		for (int index = 0; index < clipboardManager->GetEntryCount(); index++)
		{
			ImGui::PushID(index);
			float width = ImMax(1.f, ImGui::GetContentRegionAvail().x);
			float height = index == clipboardManager->GetActiveEntry() ? 145.f : 80.f;
			ImVec2 origin = ImGui::GetCursorScreenPos();
			if (ImGui::Selectable("##Entry", index == clipboardManager->GetActiveEntry(), 0, ImVec2(width, height + ImGui::GetTextLineHeight()))) clipboardManager->SelectEntry(index);
			if (ImGui::IsItemVisible())
			{
				ClipboardImage const& clipboardImage = clipboardManager->GetEntryImage(index);
				ImDrawList* drawList = ImGui::GetWindowDrawList();
				drawList->PushClipRect(origin, ImVec2(origin.x + width, origin.y + height), true);
				DrawClipboardImage(clipboardImage, origin, width, height);
				drawList->PopClipRect();
				std::string label = Stringf("Selection %i", index + 1);
				ImGui::GetWindowDrawList()->AddText(ImVec2(origin.x, origin.y + height), ImGui::GetColorU32(ImGuiCol_Text), label.c_str());
			}
			ImGui::PopID();
		}
	}
	ImGui::End();
}

//-------------------------------------------------------------------------
void ImGUISystem::ActivateStampTool()
{
	if (!m_owner)					return;
	if (!m_owner->m_editorSystem)	return;

	Player* player = m_owner->m_player;
	if (!player)					return;

	ToggleImGUIIconSettingsOff();
	m_transformMode = 4;
	player->CancelBrushPainting();

	BrushSystem* brushSystem = m_owner->m_editorSystem->m_brushSystem;
	if (brushSystem) brushSystem->SetBrushEnabled(false);
	ImGui::SetWindowFocus("Stamp");
}

//-------------------------------------------------------------------------
void ImGUISystem::Update_StampTool()
{
	if (!m_owner)						return;
	if (!m_owner->m_editorSystem)		return;
	
	Player* player = m_owner->m_player;
	if (!player)						return;

	ClipboardManager* clipboardManager = m_owner->m_editorSystem->m_clipboardManager;
	if (!clipboardManager)				return;

	clipboardManager->m_stampToolActive = m_owner->m_isImGUIShown && m_transformMode == 4;
	clipboardManager->m_hasStampTarget = false;
	if (!clipboardManager->m_stampToolActive)	return;
	
	if (ImGui::Begin("Stamp"))
	{
		char const* presets[] = { "Oak", "Balloon oak", "Swamp oak", "Spruce", "Matchstick spruce", "Lollipop spruce", "Large spruce", "Birch", "Jungle", "Jungle bush", "Large jungle", "Acacia", "Dark oak", "Cactus", "Red mushroom", "Brown mushroom" };
		ImGui::Combo("Preset", &m_stampPreset, presets, IM_ARRAYSIZE(presets));
		if (ImGui::Button("Generate stamp"))
		{
			clipboardManager->GenerateStamp(m_stampPreset);
		}
		ImGui::TextWrapped("Click a world face to stamp the active clipboard entry. Empty cells preserve the destination.");
	}
	ImGui::End();

	if (!clipboardManager->HasClipboard())	return;
	if (!CanUseWorldEditInput())			return;
	
	AABB2 viewport;
	if (!TryGetBrushViewport(viewport))		return;

	ImVec2 mousePosition = ImGui::GetMousePos();
	BlockRaycastResult blockHitResult = player->RaycastLookAtBlock(viewport, Vec2(mousePosition.x, mousePosition.y), SELECTION_BLOCK_RANGE);
	if (!blockHitResult.m_didImpact) return;

	IntVec3 clipboardDimensions = clipboardManager->GetClipboard().m_dimensions;
	IntVec3 clipboardMinPosition = blockHitResult.m_previousBlockCoords - IntVec3(clipboardDimensions.x / 2, clipboardDimensions.y / 2, 0);
	if (blockHitResult.m_impactNormal.x > 0.f)		clipboardMinPosition.x = blockHitResult.m_previousBlockCoords.x;
	if (blockHitResult.m_impactNormal.x < 0.f)		clipboardMinPosition.x = blockHitResult.m_previousBlockCoords.x - clipboardDimensions.x + 1;
	if (blockHitResult.m_impactNormal.y > 0.f)		clipboardMinPosition.y = blockHitResult.m_previousBlockCoords.y;
	if (blockHitResult.m_impactNormal.y < 0.f)		clipboardMinPosition.y = blockHitResult.m_previousBlockCoords.y - clipboardDimensions.y + 1;
	if (blockHitResult.m_impactNormal.z < 0.f)		clipboardMinPosition.z -= clipboardDimensions.z - 1;
	
	if (clipboardMinPosition.z < 0)										return;
	if (clipboardMinPosition.z + clipboardDimensions.z > CHUNK_SIZE_Z)	return;

	clipboardManager->m_stampOrigin = clipboardMinPosition - clipboardManager->GetClipboardOffset();
	clipboardManager->m_hasStampTarget = true;
	if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
	{
		clipboardManager->OnCommand_paste(clipboardManager->m_stampOrigin, false, true);
	}
}

//TODO: REFACTOR
//-------------------------------------------------------------------------
void ImGUISystem::DrawClipboardImage(ClipboardImage const& image, ImVec2 const& origin, float width, float height) const
{
	if (!m_owner)		return;

	World* world = m_owner->m_world;
	if (!world)			return;

	SpriteSheet const* sheet = world->m_spriteSheet;
	if (!sheet)			return;

	IntVec2 atlas = IntVec2(sheet->GetSpritesPerRow(), sheet->GetSpritesPerColumn());
	ImTextureID texture = (ImTextureID)(intptr_t)sheet->GetTexture().GetShaderResourceView();
	IntVec3 clipboardSize = image.m_clipboardSize;

	if (clipboardSize.x <= 0 || clipboardSize.y <= 0 || clipboardSize.z <= 0)					return;
	size_t clipboardVolume = (size_t)clipboardSize.x * clipboardSize.y * clipboardSize.z;
	if (image.m_blocks.size() != clipboardVolume)	return;

	float horizontalSize = (float)(clipboardSize.x + clipboardSize.y);
	float verticalSize = horizontalSize * 0.5f + clipboardSize.z;
	float halfSize = ImMin(width / (horizontalSize + 1.f), height / (verticalSize + 0.5f));

	float centerX = origin.x + (width - horizontalSize * halfSize) * 0.5f + clipboardSize.y * halfSize;
	float centerY = origin.y + (height - verticalSize * halfSize) * 0.5f + clipboardSize.z * halfSize;
	ImVec2 center = ImVec2(centerX, centerY);
	for (int z = 0; z < clipboardSize.z; z++)
	{
		for (int y = 0; y < clipboardSize.y; y++)
		{
			for (int x = 0; x < clipboardSize.x; x++)
			{
				int index = x + clipboardSize.x * (y + clipboardSize.y * z);
				BlockState const& block = image.m_blocks[index];
				if (block.m_blockID == AIR)						continue;

				bool hasAllFaceNeighbors = x + 1 < clipboardSize.x && y + 1 < clipboardSize.y && z + 1 < clipboardSize.z;
				bool isBlockHidden = hasAllFaceNeighbors
					&& image.m_blocks[index + 1].m_blockID != AIR
					&& image.m_blocks[index + clipboardSize.x].m_blockID != AIR
					&& image.m_blocks[index + clipboardSize.x * clipboardSize.y].m_blockID != AIR;
				if (isBlockHidden)								continue;
				ImVec2 pos(center.x + (x - y) * halfSize, center.y + ((x + y) * 0.5f - z) * halfSize);
				DrawImGuiInventoryBlock(world, texture, atlas, block.m_blockID, block.m_variant, pos, halfSize);
			}
		}
	}
}

//-------------------------------------------------------------------------
void ImGUISystem::CloseEditorDialog()
{
	if (!m_isWindowPopupDialogEnabled)		return;
	ImGuiFileDialog::Instance()->Close();
	m_isWindowPopupDialogEnabled = false;
}

//-------------------------------------------------------------------------
void ImGUISystem::CopyBiomeRules(BiomeType destination)
{
	CopyBiomeRulesets(m_selectedRulesetBiome, destination);
}

//-------------------------------------------------------------------------
void ImGUISystem::ExportRulesets()
{
	if (m_rulesets.empty())				return; 
	if (m_isWindowPopupDialogEnabled)	return;
	if (g_engine->m_console->IsOpen())	return;

	IGFD::FileDialogConfig dialogConfig;
	dialogConfig.flags |= ImGuiFileDialogFlags_ConfirmOverwrite;
	ImGuiFileDialog::Instance()->OpenDialog(EXPORT_RULESETS_DIALOG_KEY, "Export Rulesets", SCHEMATIC_TAG_FILE_EXTENSION, dialogConfig);
	m_isWindowPopupDialogEnabled = true;
}

//-------------------------------------------------------------------------
void ImGUISystem::ExportCommandHistory()
{
	SaveLogsToFile("Commands");
}