#include "Game/EditorSystem.hpp"

EditorSystem::EditorSystem(Game* game)
	: m_game(game)
{
}

EditorSystem::~EditorSystem()
{
	delete m_selectionManager;
	m_selectionManager = nullptr;
}
