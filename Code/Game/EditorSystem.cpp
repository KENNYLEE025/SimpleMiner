#include "Game/EditorSystem.hpp"

EditorSystem::EditorSystem(Game* game)
	: m_game(game)
{
	// Construction
	m_selectionManager = new SelectionManager(this);

	// Startup all Game-Related Subsystems
}

EditorSystem::~EditorSystem()
{
	// Shutdown all Game-Related Subsystem

	// Destruction
	if (m_selectionManager)
	{
		delete m_selectionManager;
		m_selectionManager = nullptr;
	}
}
