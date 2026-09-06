#include "Game/ImGUISystem.hpp"

#include "Game/App.hpp"
#include "Game/Game.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/StringUtils.hpp"
#include "Engine/Math/MathUtils.hpp"

//-----------------------------------------------------------------------------------------------
ImGUISystem::ImGUISystem(Game* owner)
	: m_owner(owner)
{
}

//-----------------------------------------------------------------------------------------------
ImGUISystem::~ImGUISystem()
{
}

//-----------------------------------------------------------------------------------------------
void ImGUISystem::InitializeFonts()
{
	float defaultFontSize	= 20.f;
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
	DebugMenuInfo();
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
void ImGUISystem::DebugMenuInfo()
{
	Player* player = m_owner->m_player;
	if (!player)		return;
	if (!player->m_blockRaycastResult.m_didImpact)	return;
	
	BlockRaycastResult raycastResult = player->m_blockRaycastResult;
	BlockInfo blockInfo = m_owner->m_world->GetBlockAtLocalCoords(raycastResult.m_impactBlockCoords);
	bool isBlockValid = blockInfo.m_isValid;
	std::string blockWorldCoordinates = std::to_string(blockInfo.m_worldCoords.x) + ", " + std::to_string(blockInfo.m_worldCoords.y) + ", " + std::to_string(blockInfo.m_worldCoords.z);
	
	ImGui::Begin("Block Info");
	ImGui::Text("Block: %s",	isBlockValid ? blockInfo.m_blockName.c_str() : " ");	
	ImGui::Text("ID: %s",		isBlockValid ? std::to_string((int)blockInfo.m_blockID).c_str() : " ");
	ImGui::Text(Stringf("Solid: %s",	isBlockValid ? (blockInfo.m_isSolid ? "true" : "false") : " ").c_str());
	ImGui::Text(Stringf("Opaque: %s",	isBlockValid ? (blockInfo.m_isOpaque ? "true" : "false") : " ").c_str());
	ImGui::Text(Stringf("Visible: %s",	isBlockValid ? (blockInfo.m_isVisible ? "true" : "false") : " ").c_str());
	ImGui::Text("Block Coordinates: %s", isBlockValid ? blockWorldCoordinates.c_str() : " ");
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