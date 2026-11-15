#pragma once

#include "Game/BiomeType.hpp"
#include "Game/Block.hpp"
#include "Game/BlockState.hpp"

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/IntVec2.hpp"

#include "ThirdParty/ImGui/imgui.h"

#include <string>
#include <vector>

class Game;

struct IntVec3;
struct Vec3;

constexpr float SELECTION_BLOCK_RANGE = 1000.f;

//-------------------------------------------------------------------------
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
struct RulesetBlock
{
	BlockState m_blockState;
	ImGuiTextFilter m_blockSearch;

	bool m_overrideMetadata = false;
	bool m_overrideTint = false;

	int m_localRotations[NUM_BLOCK_FACES] = {};
};

//-------------------------------------------------------------------------
struct ReplacementRuleset
{
	RulesetBlock m_fromBlock;
	RulesetBlock m_toBlock;
};

//-------------------------------------------------------------------------
struct Ruleset
{
	BiomeType m_biomeTypeRuleset = BiomeType::UNKNOWN;
	std::vector<ReplacementRuleset> m_replacementRuleset;
};

//-------------------------------------------------------------------------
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

	void		Update(float deltaSeconds);

	// Viewport Helper Functions
	AABB2		GetNormalizedViewport(AABB2 const& viewport) const;
	AABB2		GetSecondaryViewport() const;

	bool		WantsPointerCursor() const;
	bool		CanUseWorldBrushViewport() const;
	bool		IsSelectionToolActive() const;


private:
	void		InitializeFonts();

	void		Update_ImGuiStyle();

	void		Update_EditorUI();

	// Icon Update Functions
	void		Update_ImGUI_BrushSettingsIcon();
	void		Update_ImGUI_SelectionSettingsIcon();

	// Icon Helper Functions
	void		ToggleImGUIIconSettingsOff();

	void		Update_ImGUI_BrushSettingsInfo();
	void		Update_BrushPainting();
	bool		TryGetBrushViewport(AABB2& viewport) const;

	void		Update_ImGUI_SelectionSettingsInfo();
	void		Update_SelectionInteraction();

	bool		CanUseWorldEditInput() const;
	bool		CanUseWorldEditShortcuts() const;

	// Menu Bar Helper Functions
	void		Update_MainMenuBar();
	void		Update_ImGUI_File();
	void		Update_ImGUI_Edit();
	void		Update_ImGUI_Tools();
	void		Update_ImGUI_Window();
	void		Update_ImGUI_Help();

	// Hotbar and Inventory Update Functions
	void		Update_InventoryUI();
	void		Update_ImGUI_Hotbar();
	void		Update_ImGui_Inventory();
	void		Update_ImGui_InventorySearch();

	// Gameplay UI Update Functions
	void		Update_ImGui_Rulesets();
	void		Update_ImGui_ReplacementRuleset(ReplacementRuleset& replacementRuleset, int ruleIndex, ImTextureID textureID, IntVec2 const& atlasDimensions);
	void		Update_ImGui_RulesetBlock(RulesetBlock& rulesetBlock, char const* label, ImTextureID textureID, IntVec2 const& atlasDimensions);

	// ImGUI Section Helper Functions
	void		Update_ImGUI_RotationControls(char const* label, int* settings);
	void		Update_ImGui_BlockDropdown();

	
	// Gameplay UI Update Functions
	void		Update_GameplayUI();

	// ImGUI World Management Debug Breakdown Functions
	void		Update_ImGUI_WorldGenerationSettings();

	// ImGUI Widget Functions
	void		Update_ImGui_BlockInfoWidget();

	// Docker Functions
	void		Update_ImGUI_Docker();
	void		Update_ImGUI_Docker_Tools();
	void		Update_ImGUI_Docker_History();
	void		Update_ImGUI_Docker_SecondaryViewport();

	// Shortcut Functions
	void		Update_WorldEditShortcuts();

	// Validation Check Functions - Subsystems
	bool		IsClipboardManagerValid() const;

	// Miscellaneous Helper Functions
	ImVec4		ConvertRgba8ToVec4(Rgba8 const& color);
	std::string GetBlockDisplayName(BlockID blockID, unsigned char variant) const;

public:
	Game* m_owner;

	ImFont* m_regularFont = nullptr;
	ImFont* m_boldFont = nullptr;
	ImFont* m_headingFont = nullptr;

	bool					m_canShowLogs = false;

public:
	bool					m_isWorldGenerationSettingsEnabled = false;
	bool					m_isSetTintWindowEnabled = false;

public:
	// Ruleset Variables
	bool					m_isRulesetEditorEnabled = false;
	std::vector<Ruleset>	m_rulesets;
	BiomeType				m_selectedRulesetBiome = BiomeType::PLAINS;

private:
	bool					m_isDockerInitialized = false;

	// Viewport Variables
	AABB2					m_mainViewport;
	AABB2					m_secondaryViewport;
	bool					m_isSecondaryViewportHovered = false;

	int m_brushRotation[3] = {};
	int m_brushSourceRotation[3] = {};
	int m_brushMaskRotation[3] = {};
	int m_selectionRotation[3] = {};
	int m_selectionSourceRotation[3] = {};

	// Brush settings
	bool					m_canShowBrushSettings = false;
	bool					m_canShowSelectionSettings = false;

	int						m_brushShape = 0;
	int						m_brushOperation = 0;
	int						m_brushRadius = 3;
	int						m_brushHeight = 5;
	int						m_cubeBrushSize[3] = { 5, 5, 5 };
	bool					m_isBrushHollow = false;

	// Selection Text Variables
	int						m_selectionPositionOne[3] = {};
	int						m_selectionPositionTwo[3] = {};
	int						m_selectionMoveOffset[3] = {};

	char					m_selectionBlockText[128] = "stone";
	char					m_selectionReplaceSourceText[128] = "dirt";
	char					m_selectionReplaceTargetText[128] = "stone";

	// Brush Input Text Variables
	char					m_brushPaletteText[256] = "stone";
	char					m_brushMaskText[256] = {};
	char					m_brushSourceText[128] = "dirt";

	// Buffer from ImGUI for Search
	char m_inventorySearchBuffer[128] = {};

	// Independent searches for brush palette/source/mask and selection fill/source/target.
	ImGuiTextFilter			m_blockDropdownSearch[6];
	BlockDropdownSettings	m_blockDropdownSettings;

};