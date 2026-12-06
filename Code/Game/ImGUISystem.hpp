#pragma once

#include "Game/BiomeType.hpp"
#include "Game/BlockRotationUtils.hpp"
#include "Game/Block.hpp"
#include "Game/BlockState.hpp"
#include "Game/BlockRaycastResult.hpp"
#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Renderer/Camera.hpp"

#include "ThirdParty/ImGui/imgui.h"

#include <string>
#include <vector>

class Game;
class InventorySystem;
struct ClipboardImage;

struct InventorySlot;
struct IntVec3;
struct Vec3;

//-------------------------------------------------------------------------
constexpr float SELECTION_BLOCK_RANGE = 1000.f;

constexpr const char* ICON_FONTS = "Data/Fonts/Font Awesome 6 Free-Solid-900.otf";
constexpr const char* IM_GUI_REGULAR_FONT_TTF = "Data/Fonts/Roboto 400.ttf";
constexpr const char* IM_GUI_HEADER_FONT_TTF = "Data/Fonts/Roboto 400.ttf";
constexpr const char* IM_GUI_BOLD_FONT_TTF = "Data/Fonts/Roboto 400.ttf";
constexpr float FONT_SIZE = 40.f;

std::string const		IMPORT_SCHEMATIC_DIALOG_KEY = "ImportSchematicDialogKey";
std::string const		SAVE_SCHEMATIC_DIALOG_KEY = "SaveSchematicDialogKey";
constexpr const char* SCHEMATIC_TAG_FILE_EXTENSION = ".xml";

constexpr int DEFAULT_RADIUS_SIZE = 3;
constexpr int DEFAULT_HEIGHT_SIZE = 5;


//-------------------------------------------------------------------------
// Local BLock Rotation Helper Enum
enum BlockLocalRotations
{
	BLOCK_FACE_NORTH = 0,
	BLOCK_FACE_EAST,
	BLOCK_FACE_SOUTH,
	BLOCK_FACE_WEST,
	BLOCK_FACE_TOP,
	BLOCK_FACE_BOTTOM,

	NUM_BLOCK_FACES
};

//-------------------------------------------------------------------------
enum TransformMode
{

};

//-------------------------------------------------------------------------
enum TransformFace
{

};

enum BrushShape
{

};

//-------------------------------------------------------------------------
struct ImGuiNoiseSettings
{
	int m_noiseType = 0;
	float m_scale = 16.f;
};

//TODO: Make ImGUI resizable ----------------------------------------------
struct ImGuiLayoutContext
{
	Vec2 m_uiMins;
	Vec2 m_uiDimensions;

	ImVec2 m_viewportPosition;
	ImVec2 m_viewportDimensions;
};

//-------------------------------------------------------------------------
// Ruleset Block Helper Struct
struct RulesetBlock
{
	BlockState m_blockState;
	ImGuiTextFilter m_blockSearch;
};

//-------------------------------------------------------------------------
// Replacement Ruleset Helper Struct
struct ReplacementRuleset
{
	RulesetBlock m_fromBlock;
	RulesetBlock m_toBlock;
};

//-------------------------------------------------------------------------
// Ruleset Replacement Framework Helper Struct
struct Ruleset
{
	BiomeType m_biomeTypeRuleset = BiomeType::UNKNOWN;
	std::vector<ReplacementRuleset> m_replacementRuleset;
};

//-------------------------------------------------------------------------
// Dropdown Framework Helper Struct
struct BlockDropdownSettings
{
	char const*			m_label = nullptr;
	BlockState*			m_blockState = nullptr;
	char*				m_blockText = nullptr;
	int					m_bufferSize = 0;
	ImGuiTextFilter*	m_searchFilter = nullptr;
	bool				m_canAppendToList = false;
};

//-------------------------------------------------------------------------
class ImGUISystem
{
public:
	ImGUISystem(Game* owner);
	~ImGUISystem();
	
	void					Update(float deltaSeconds);
	void					OpenSaveSchematicDialog();
	void					CloseEditorDialog();
	void					DrawClipboardImage(ClipboardImage const& clipboardImage, ImVec2 const& clpiboardOrigin, float clipboardWidth, float clpiboardHeight) const;
	void					Update_StampTool();
	void					CopyBiomeRules(BiomeType destination);
	void					ExportRulesets();
	void					ExportCommandHistory();


	// Viewport Helper Functions
	AABB2					GetNormalizedViewport(AABB2 const& viewport) const;
	AABB2					GetSecondaryViewport() const;
	AABB2					GetMainViewport() const;

	bool					WantsPointerCursor() const;
	bool					CanUseWorldBrushViewport() const;
	bool					IsSelectionToolActive() const;

	bool					TryGetBrushViewport(AABB2& viewport) const;
	bool					TryGetSelectionViewport(AABB2& viewport) const;
	bool					TryGetEditorViewport(AABB2& viewport, bool isMainViewport) const;

private:
	void					InitializeFonts();

	void					Update_ImGuiStyle();
	void					Update_EditorUI();

	// Window Popup Functions - (e.g. File directory)
	void					Update_ImGUI_WindowPopups();
	void					Update_ImGUI_ImportSchematicWindow();
	void					Update_ImGUI_SaveSchematicWindow();

	// Icon Update Functions
	void					Update_ImGUI_BrushSettingsIcon();
	void					Update_ImGUI_SelectionSettingsIcon();

	// Icon Helper Functions
	void					ToggleImGUIIconSettingsOff();

	// Brush Helper Functions
	void					Update_ImGUI_BrushSettingsInfo();
	void					Update_BrushPainting();

	// Selection Interaction Helper Functions
	void					Update_ImGUI_SelectionSettingsInfo();
	void					Update_SelectionInteraction();

	void					Update_ImGUI_TransformControls();
	void					ApplyDesignerRotation(int degrees);

	// Menu Bar Helper Functions
	void					Update_MainMenuBar();
	void					Update_ImGUI_File();
	void					Update_ImGUI_Edit();
	void					Update_ImGUI_Tools();
	void					Update_ImGUI_Window();
	void					Update_ImGUI_Accessibility();
	void					Update_ImGUI_Help();

	// Hotbar and Inventory Update Functions
	void					Update_InventoryUI();
	void					Update_ImGUI_Hotbar();
	void					Update_ImGui_Inventory();
	void					Update_ImGui_InventoryCatalog(InventorySystem* inventory, float slotSize);
	void					Update_ImGui_PlayerInventorySlots(InventorySystem* inventory, float slotSize);
	void					Update_ImGui_InventoryCursorSlot(InventorySlot const& cursorSlot, float slotSize);
	void					Update_HotbarSlots(float size);
	void					DrawInventorySlot(InventorySlot const& slot, float size);
	void					DrawInventoryIcon(InventorySlot const& slot, ImVec2 center, float size);
	float					GetInventorySlotSize() const;

	// Gameplay UI Update Functions
	void					Update_ImGui_Rulesets();
	void					ApplyClipboardBiomeRules();
	void					Update_ImGui_ReplacementRuleset(ReplacementRuleset& replacementRuleset, int ruleIndex, ImTextureID textureID, IntVec2 const& atlasDimensions);
	void					Update_ImGui_RulesetBlock(RulesetBlock& rulesetBlock, char const* label, ImTextureID textureID, IntVec2 const& atlasDimensions);

	// ImGUI Section Helper Functions
	void					Update_ImGUI_RotationControls(char const* label, RotationSettings& settings);
	void					Update_ImGUI_Pattern(char const* label, char* paletteText, int bufferSize, ImGuiTextFilter& searchFilter);
	void					Update_ImGUI_NoiseSettings(ImGuiNoiseSettings& settings);
	void					SetNoiseArguments(EventArgs& args, ImGuiNoiseSettings const& settings) const;
	void					Update_ImGui_BlockDropdown();

	
	// Gameplay UI Update Functions
	void					Update_GameplayUI();

	// ImGUI World Management Debug Breakdown Functions
	void					Update_ImGUI_WorldGenerationSettings();

	// ImGUI Widget Functions
	void					Update_ImGui_BlockInfoWidget();
	void					Update_BlockProperties(BlockRaycastResult const& raycastResult);

	// Docker Functions
	void					Update_ImGUI_Docker();
	void					Update_ImGUI_Docker_Tools();
	void					Update_ImGUI_Docker_History();
	void					Update_ImGUI_Docker_SecondaryViewport();
	void					Update_ImGUI_Docker_Clipboard();

	// Shortcut Functions
	void					Update_WorldEditShortcuts();

	// Validation Check Functions - Subsystems
	bool					IsClipboardManagerValid() const;

	// Screen Resizing Helper Functions
	ImGuiLayoutContext		GetImGuiLayoutContext(Camera const& screenCamera);
	ImVec2					ConvertUIPositionToImGui(Vec2 const& uiPosition, ImGuiLayoutContext const& context);
	ImVec2					ConvertUISizeToImGui(Vec2 const& uiSize, ImGuiLayoutContext const& context);
	void					ImGui_SetNextFileDialogBounds(Vec2 const& uiPosition, Vec2 const& uiSize);
	void					ImGui_SetNextWindowBounds(Vec2 const& uiPosition, Vec2 const& uiSize, ImGuiLayoutContext const& layout);

	// Miscellaneous Helper Functions
	ImVec4					ConvertRgba8ToVec4(Rgba8 const& color);
	std::string				GetBlockDisplayName(BlockID blockID, unsigned char variant) const;
	bool					CanUseWorldEditInput() const;
	bool					CanUseWorldEditShortcuts() const;


public:
	Game*					m_owner;

	// Font Variables
	ImFont*					m_regularFont						= nullptr;
	ImFont*					m_boldFont							= nullptr;
	ImFont*					m_headingFont						= nullptr;

public:
	bool					m_isWorldGenerationSettingsEnabled	= false;
	bool					m_isSetTintWindowEnabled			= false;
	bool					m_isWindowPopupDialogEnabled		= false;

public:
	// Ruleset Variables
	bool					m_isRulesetEditorEnabled			= false;
	std::vector<Ruleset>	m_rulesets;
	BiomeType				m_selectedRulesetBiome				= BiomeType::PLAINS;

	bool					m_isSecondaryViewportVisible		= false;
	bool					m_wasInventoryOpen					= false;
	int						m_stampPreset						= 0;

	BlockRaycastResult		m_inspectedBlock;
	bool					m_inspectToolActive					= false;

private:
	bool					m_isDockerInitialized				= false;

	// Viewport Variables
	ImGuiLayoutContext		m_layoutContext;
	AABB2					m_mainViewport;
	AABB2					m_secondaryViewport;
	bool					m_isSecondaryViewportHovered		= false;

	// Rotation Settings Variables
	RotationSettings		m_brushRotation;
	RotationSettings		m_brushSourceRotation;
	RotationSettings		m_brushMaskRotation;
	RotationSettings		m_selectionRotation;
	RotationSettings		m_selectionSourceRotation;

	// Designer Transformations
	int						m_transformMode						= 0;					// TODO: REFACTOR THIS TO BE MORE MEANINGFUL THAN JUST A NUMBER
	int						m_transformFace						= 0;
	int						m_transformAxis						= 2;
	bool					m_hasTransformBlock					= false;
	int						m_transformBlock[3]					= {};
	float					m_transformDragAngle				= 0.f;
	int						m_transformQuarterTurns				= 0;

	// Brush settings
	bool					m_canShowBrushSettings				= false;
	bool					m_canShowSelectionSettings			= false;

	int						m_brushShape						= 0;
	int						m_brushOperation					= 0;
	int						m_brushRadius						= 3;
	int						m_brushHeight						= 5;
	int						m_cubeBrushSize[3]					= { 5, 5, 5 };
	bool					m_isBrushHollow						= false;

	// Selection Text Variables
	int						m_selectionPositionOne[3]			= {};
	int						m_selectionPositionTwo[3]			= {};
	int						m_selectionMoveOffset[3]			= {};

	char					m_selectionBlockText[128]			= "stone";
	char					m_selectionReplaceSourceText[128]	= "dirt";
	char					m_selectionReplaceTargetText[128]	= "stone";

	// Brush Input Text Variables
	ImGuiNoiseSettings		m_brushNoiseSettings;
	ImGuiNoiseSettings		m_selectionNoiseSettings;
	char					m_brushPaletteText[256]				= "stone";
	char					m_brushMaskText[256]				= {};
	char					m_brushSourceText[128]				= "dirt";

	// Buffer from ImGUI for Search
	char					m_inventorySearchBuffer[128]		= {};

	// Independent searches for brush palette/source/mask and selection fill/source/target.
	ImGuiTextFilter			m_blockDropdownSearch[6];
	BlockDropdownSettings	m_blockDropdownSettings;
};