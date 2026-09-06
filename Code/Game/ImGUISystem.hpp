#pragma once

#include "Engine/Core/Rgba8.hpp"

#include "ThirdParty/ImGui/imgui.h"

enum ImGui_LogInfo
{
	MESSAGE,
	WARNING,
	ERROR_FATAL
};

class Game;

class ImGUISystem
{
public:
	ImGUISystem(Game* owner);
	~ImGUISystem();

	void InitializeFonts();

	void Update(float deltaSeconds);

	// Hotbar Related Functions
	void Update_ImGuiStyle();
	void Update_MainMenuBar();
	void Update_ImGUI_File();
	void Update_ImGUI_Edit();
	void Update_ImGUI_Tools();
	void Update_ImGUI_Window();
	void Update_ImGUI_Help();

	// Bar Functions
	void AddMessageToLog();
	void DebugMenuInfo();

private:
	ImVec4 ConvertRgba8ToVec4(Rgba8 const& color);


public:
	Game* m_owner;

	ImFont* m_regularFont = nullptr;
	ImFont* m_boldFont = nullptr;
	ImFont* m_headingFont = nullptr;

	bool m_canShowLogs = false;
};