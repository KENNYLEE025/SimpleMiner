#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"

EditorSystem::EditorSystem(Game* game)
	: m_game(game)
{
}

EditorSystem::~EditorSystem()
{
	delete m_selectionManager;
	m_selectionManager = nullptr;
}

void EditorSystem::Debug_AddBlockInfoInGame()
{
	if (!m_game)						return;
	if (m_game->m_gameState != GAME)	return;
	if (m_game->m_world)				return;

	Player* player = m_game->m_player;
	if (!player)	return;

	ImGui::Begin("Selected Block Info");
	if (g_engine->m_input->WasKeyJustPressed(KEYCODE_LEFT_MOUSE_BUTTON))
	{
		
	}
	ImGui::End();
}
