#pragma once

#include "Game/Block.hpp"

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/AABB2.hpp"

#include "ThirdParty/ImGui/imgui.h"

#include <string>

class Game;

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

private:
	void		InitializeFonts();

	void		Update_ImGuiStyle();

	// Hotbar Related Update Functions
	void		Update_EditorUI();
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

	// Validation Check Functions - Subsystems
	bool		IsClipboardManagerValid() const;

	// Miscellaneous Helper Functions
	ImVec4		ConvertRgba8ToVec4(Rgba8 const& color);
	std::string GetBlockDisplayName(BlockID blockID, unsigned char variant) const;

public:
	Game* m_owner;

	ImFont* m_regularFont		= nullptr;
	ImFont* m_boldFont			= nullptr;
	ImFont* m_headingFont		= nullptr;

	bool m_canShowLogs			= false;

public:
	bool		m_isWorldGenerationSettingsEnabled = false;

private:
	bool m_isDockerInitialized	= false;

	AABB2 m_mainViewport;

	// Local space
	AABB2 m_secondaryViewport;
	bool m_isSecondaryViewportHovered = false;

	char m_inventorySearchBuffer[128] = {};						// Buffer from ImGUI for Search
};