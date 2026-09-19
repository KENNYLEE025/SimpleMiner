#pragma once

#include "Engine/Core/Rgba8.hpp"
#include "Engine/Math/AABB2.hpp"

#include "ThirdParty/ImGui/imgui.h"

#include <string>
#include <vector>

enum MessageType
{
	TEXT_MESSAGE_MINOR,
	TEXT_MESSAGE_MAJOR,
	TEXT_WARNING,
	TEXT_ERROR
};

struct LogContext
{
	std::string m_text;
	MessageType m_logInfo = TEXT_MESSAGE_MINOR;
};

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

	// Logging Functions
	void		AddMessageToLog(std::string const& messageText, MessageType type, bool canAddToConsole = true);
	
	// ImGUI Widget
	void		Update_ImGui_BlockInfoWidget();
	
	// Docker history
	void		Update_ImGUI_Docker();
	void		Update_ImGUI_Docker_History();
	void		Update_ImGUI_Docker_SecondaryViewport();

	// Viewport Helper Functions
	AABB2		GetNormalizedViewport(AABB2 const& viewport) const;
	AABB2		GetSecondaryViewport() const;
	AABB2		GetMainViewport() const;

private:
	ImVec4		ConvertRgba8ToVec4(Rgba8 const& color);
	std::string GetCurrentTimestamp() const;


public:
	Game* m_owner;

	ImFont* m_regularFont = nullptr;
	ImFont* m_boldFont = nullptr;
	ImFont* m_headingFont = nullptr;

	bool m_canShowLogs = false;

	std::vector<LogContext> m_messageLog;

private:
	bool m_isDockerInitialized = false;

	AABB2 m_mainViewport;

	// Local space
	AABB2 m_secondaryViewport;
	bool m_isSecondaryViewportHovered = false;
};