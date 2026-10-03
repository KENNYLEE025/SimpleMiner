#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"

//-------------------------------------------------------------------------
EditorSystem::EditorSystem(Game* game, ImGUISystem* imGuiSystem)
	: m_game(game)
	, m_imGuiSystem(imGuiSystem)
{
	// Construction
	m_selectionEditor = new SelectionEditor(this);
	m_selectionManager = new SelectionManager(this);
	m_clipboardManager = new ClipboardManager(this);
	// Startup all Game-Related Subsystems

	// Subscribe 
	SubscribeEvents();
	if (m_selectionManager)		m_selectionManager->SubscribeEvents();
	if (m_selectionEditor)		m_selectionManager->SubscribeEvents();
	if (m_clipboardManager)		m_selectionManager->SubscribeEvents();
}

//-------------------------------------------------------------------------
EditorSystem::~EditorSystem()
{
	// UnSubscribe 


	// Shutdown all Game-Related Subsystem

	// Destruction
	if (m_clipboardManager)
	{
		delete m_clipboardManager;
		m_clipboardManager = nullptr;
	}
	
	if (m_selectionManager)
	{
		delete m_selectionManager;
		m_selectionManager = nullptr;
	}

	if (m_selectionEditor)
	{
		delete m_selectionEditor;
		m_selectionEditor = nullptr;
	}
}

//-------------------------------------------------------------------------
void EditorSystem::Update(float deltaSeconds)
{
	if (m_selectionEditor)		m_selectionEditor->Update(deltaSeconds);
	if (m_selectionManager)		m_selectionManager->Update(deltaSeconds);
	if (m_clipboardManager)		m_clipboardManager->Update(deltaSeconds);
}

//-------------------------------------------------------------------------
void EditorSystem::Render() const
{ 
	if (m_selectionManager)		m_selectionManager->Render();
}

//-------------------------------------------------------------------------
void EditorSystem::PrintBars()
{
	g_engine->m_console->AddLine("----------------------------------------------", DevConsole::COLOR_INFO_MINOR);
}

//-------------------------------------------------------------------------
void EditorSystem::SubscribeEvents()
{
	
}