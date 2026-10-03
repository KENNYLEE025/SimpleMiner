#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/AABB2.hpp"

#include "ThirdParty/ImGui/imgui.h"

#include <string>
#include <vector>

class Game;

class ImGUISystem
{
public:
	ImGUISystem(Game* owner);
	~ImGUISystem();

	void		InitializeFonts();

	void		Update(float deltaSeconds);

	// Hotbar Related Functions
	void		Update_ImGuiStyle();
	void		Update_MainMenuBar();
	void		Update_ImGUI_File();
	void		Update_ImGUI_Edit();
	void		Update_ImGUI_Tools();
	void		Update_ImGUI_Window();
	void		Update_ImGUI_Help();

	// ImGUI World Management Debug Breakdown Functions
	void		Update_ImGUI_WorldGenerationSettings();
	
	// ImGUI Widget
	void		Update_ImGui_BlockInfoWidget();
	
	// Docker history
	void		Update_ImGUI_Docker();
	void		Update_ImGUI_Docker_History();
	void		Update_ImGUI_Docker_SecondaryViewport();

	// Hotbar and Inventory Functions
	void		Update_ImGUI_Hotbar();

	void		Update_ImGui_Inventory();
	void		Update_ImGui_InventorySearch();

	// Viewport Helper Functions
	AABB2		GetNormalizedViewport(AABB2 const& viewport) const;
	AABB2		GetSecondaryViewport() const;
	AABB2		GetMainViewport() const;

private:
	// Validation Check Functions - Subsystems
	bool		IsClipboardManagerValid() const;

	std::string GetBlockDisplayName(unsigned char blockID, unsigned char variant) const;

	// Miscellaneous Helper Functions
	ImVec4		ConvertRgba8ToVec4(Rgba8 const& color);

public:
	Game* m_owner;

	ImFont* m_regularFont = nullptr;
	ImFont* m_boldFont = nullptr;
	ImFont* m_headingFont = nullptr;

	bool m_canShowLogs = false;

public:
	static const Rgba8 IMGUI_USERTEXT;
	static const Rgba8 IMGUI_INFO_MINOR;
	static const Rgba8 IMGUI_INFO_MAJOR;

private:
	bool m_isDockerInitialized = false;

	AABB2 m_mainViewport;

	// Local space
	AABB2 m_secondaryViewport;
	bool m_isSecondaryViewportHovered = false;

};