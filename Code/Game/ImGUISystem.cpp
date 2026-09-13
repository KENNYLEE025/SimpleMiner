#include "Game/ImGUISystem.hpp"

#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Math/MathUtils.hpp"

#include "ThirdParty/ImGui/imgui_internal.h"

#include <chrono>
#include <iomanip>
#include <sstream>

//-----------------------------------------------------------------------------------------------
ImGUISystem::ImGUISystem(Game* owner)
	: m_owner(owner)
{
	InitializeFonts();
}

//-----------------------------------------------------------------------------------------------
ImGUISystem::~ImGUISystem()
{
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::InitializeFonts()
{
	float defaultFontSize	= 40.f;
	ImGuiIO& io				= ImGui::GetIO();

	m_regularFont	= io.Fonts->AddFontFromFileTTF("Data/Fonts/Roboto 400.ttf", defaultFontSize);
	m_boldFont		= io.Fonts->AddFontFromFileTTF("Data/Fonts/Roboto Bold 700.ttf", defaultFontSize);
	m_headingFont	= io.Fonts->AddFontFromFileTTF("Data/Fonts/Roboto Bold 700.ttf", defaultFontSize);
	
	if (m_regularFont)	io.FontDefault = m_regularFont;
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	Update_ImGuiStyle();
	Update_MainMenuBar();
	Update_ImGui_BlockInfoWidget();
	Update_ImGUI_Docker();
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
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::AddMessageToLog(std::string const& messageText, MessageType type, bool canAddToConsole)
{
	LogContext context;
	context.m_logInfo = type;
	context.m_text = GetCurrentTimestamp() + " " + messageText;
	m_messageLog.push_back(context);

	if (!canAddToConsole)	return;
	
	switch (type)
	{
		case TEXT_MESSAGE_MAJOR:	g_engine->m_console->AddLine(messageText, DevConsole::COLOR_INFO_MAJOR);	break;
		case TEXT_MESSAGE_MINOR:	g_engine->m_console->AddLine(messageText, DevConsole::COLOR_INFO_MINOR);	break;
		case TEXT_WARNING:			g_engine->m_console->AddLine(messageText, DevConsole::COLOR_WARNING);		break;
		case TEXT_ERROR:			g_engine->m_console->AddLine(messageText, DevConsole::COLOR_ERROR);			break;
		default:					g_engine->m_console->AddLine(messageText, DevConsole::COLOR_INFO_MINOR);	break;
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGui_BlockInfoWidget()
{
	Player* player = m_owner->m_player;
	if (!player)		return;
	if (!player->m_blockRaycastResult.m_didImpact)	return;
	
	BlockRaycastResult raycastResult = player->m_blockRaycastResult;
	BlockInfo blockInfo = m_owner->m_world->GetBlockAtLocalCoords(raycastResult.m_impactBlockCoords);
	bool isBlockValid = blockInfo.m_isValid;
	std::string blockWorldCoordinates = std::to_string(blockInfo.m_worldCoords.x) + ", " + std::to_string(blockInfo.m_worldCoords.y) + ", " + std::to_string(blockInfo.m_worldCoords.z);
	
	ImGui::Begin("Block Info");
	ImGui::Text("Block: %s",					isBlockValid ? blockInfo.m_blockName.c_str() : " ");	
	ImGui::Text("ID: %s",						isBlockValid ? std::to_string((int)blockInfo.m_blockID).c_str() : " ");
	ImGui::Text(Stringf("Solid: %s",			isBlockValid ? (blockInfo.m_isSolid ? "true" : "false") : " ").c_str());
	ImGui::Text(Stringf("Opaque: %s",			isBlockValid ? (blockInfo.m_isOpaque ? "true" : "false") : " ").c_str());
	ImGui::Text(Stringf("Visible: %s",			isBlockValid ? (blockInfo.m_isVisible ? "true" : "false") : " ").c_str());
	ImGui::Text("Block Coordinates: %s",		isBlockValid ? blockWorldCoordinates.c_str() : " ");
	ImGui::Text("Impact Coords: %i, %i, %i",	raycastResult.m_impactBlockCoords.x, raycastResult.m_impactBlockCoords.y, raycastResult.m_impactBlockCoords.z);
	ImGui::Text("Previous Coords: %i, %i, %i",	raycastResult.m_previousBlockCoords.x, raycastResult.m_previousBlockCoords.y, raycastResult.m_previousBlockCoords.z);

	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker()
{	
	ImGuiViewport*		viewport		= ImGui::GetMainViewport();
	ImGuiID				dockspaceID		= ImGui::GetID("VoxelEngine Dockspace");
	ImGuiDockNodeFlags	dockspaceFlags	= ImGuiDockNodeFlags_PassthruCentralNode;

	// 1. Submit or create the actual dockspace host FIRST
	ImGui::DockSpaceOverViewport(dockspaceID, viewport, dockspaceFlags);

	// 2. Build the initial layout only once
	if (!m_isDockerInitialized)
	{
		ImGui::DockBuilderRemoveNode(dockspaceID);
		ImGui::DockBuilderAddNode(dockspaceID, ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockspaceID, viewport->Size);

		ImGuiID dockIDMain = dockspaceID;
		ImGuiID dockIDLeft = 0;
		ImGuiID dockIDRight = 0;

		// Left side vertical split
		ImGui::DockBuilderSplitNode(dockIDMain, ImGuiDir_Left, 0.20f, &dockIDLeft, &dockIDMain);

		// Right side vertical split
		ImGui::DockBuilderSplitNode(dockIDMain, ImGuiDir_Right, 0.20f, &dockIDRight, &dockIDMain);
		
		ImGuiID dockIDTopLeft		= 0;
		ImGuiID dockIDBottomLeft	= 0;
		ImGuiID dockIDTopRight		= 0;
		ImGuiID dockIDBottomRight	= 0;

		// Top Left + Bottom Left equal horizontal split on the left side docker
		ImGui::DockBuilderSplitNode(dockIDLeft, ImGuiDir_Up, 0.50f, &dockIDTopLeft, &dockIDBottomLeft);
		
		// Top Right + Bottom Right equal horizontal split on right side of docker
		ImGui::DockBuilderSplitNode(dockIDRight, ImGuiDir_Up, 0.50f, &dockIDTopRight, &dockIDBottomRight);

		// Populate Docker structure for content
		ImGui::DockBuilderDockWindow("Properties", dockIDTopLeft);
		ImGui::DockBuilderDockWindow("Scene", dockIDBottomLeft);
		ImGui::DockBuilderDockWindow("Tools",dockIDTopRight);
		ImGui::DockBuilderDockWindow("History", dockIDBottomRight);

		// Finish docker
		ImGui::DockBuilderFinish(dockspaceID);
		m_isDockerInitialized = true;
	}

	// Center area reserved for the world camera
	ImGuiDockNode* centralNode = ImGui::DockBuilderGetCentralNode(dockspaceID);
	if (centralNode)
	{
		Vec2 viewportMins = Vec2(centralNode->Pos.x, centralNode->Pos.y);
		Vec2 viewportMaxs(centralNode->Pos.x + centralNode->Size.x, centralNode->Pos.y + centralNode->Size.y);
		m_worldViewport = AABB2(viewportMins, viewportMaxs);
	}

	// 3. Submit windows
	ImGui::Begin("Properties");
	ImGui::Text("Properties");
	ImGui::End();

	ImGui::Begin("Scene");
	ImGui::Text("Scene");
	ImGui::End();

	ImGui::Begin("Tools");
	ImGui::Text("Tools");
	ImGui::End();

	Update_ImGUI_Docker_History();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker_History()
{
	ImGuiStyle& style = ImGui::GetStyle();
	ImGui::Begin("History");
	
	for (int messageIndex = 0; messageIndex < (int)m_messageLog.size(); messageIndex++)
	{
		std::string text = m_messageLog[messageIndex].m_text;
		switch (m_messageLog[messageIndex].m_logInfo)
		{
			case TEXT_MESSAGE_MINOR:	style.Colors[ImGuiCol_Text] = ConvertRgba8ToVec4(Rgba8::WHITE);		break;
			case TEXT_WARNING:			style.Colors[ImGuiCol_Text] = ConvertRgba8ToVec4(Rgba8::YELLOW);	break;
			case TEXT_ERROR:			style.Colors[ImGuiCol_Text] = ConvertRgba8ToVec4(Rgba8::RED);		break;
			default:					style.Colors[ImGuiCol_Text] = ConvertRgba8ToVec4(Rgba8::GRAY);
		}
		ImGui::TextWrapped(text.c_str());
	}

	style.Colors[ImGuiCol_Text] = ConvertRgba8ToVec4(Rgba8::WHITE);
	ImGui::End();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Docker_SelectionEditor()
{
	ImGui::Begin("Selection Editor");

	ImVec2 size = ImGui::GetContentRegionAvail();

	ImGui::End();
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
std::string ImGUISystem::GetCurrentTimestamp() const
{
	std::chrono::system_clock::time_point currentTime = std::chrono::system_clock::now();
	std::time_t currentTimeT = std::chrono::system_clock::to_time_t(currentTime);

	std::tm localTime = {};
	localtime_s(&localTime, &currentTimeT);

	std::ostringstream formattedTime;
	formattedTime << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");

	return formattedTime.str();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_MainMenuBar()
{
	if (!ImGui::BeginMainMenuBar())		return;

	Update_ImGUI_File();
	Update_ImGUI_Edit();
	Update_ImGUI_Tools();
	Update_ImGUI_Window();
	Update_ImGUI_Help();

	ImGui::EndMainMenuBar();
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_File()
{
	if (ImGui::BeginMenu("File"))
	{
		if (ImGui::MenuItem("Close GUI"))
		{
			m_owner->m_canToggleImGUI = false;
		}

		if (ImGui::MenuItem("Close Program"))
		{
			g_app->SetIsQuitting();
		}
		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Edit()
{
	if (ImGui::BeginMenu("Edit"))
	{
		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Tools()
{
	if (ImGui::BeginMenu("Tools"))
	{
		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Window()
{
	if (ImGui::BeginMenu("Window"))
	{
		ImGui::EndMenu();
	}
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::Update_ImGUI_Help()
{
	if (ImGui::BeginMenu("Help"))
	{
		ImGui::EndMenu();
	}
}