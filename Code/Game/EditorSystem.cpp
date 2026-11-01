#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"

//-------------------------------------------------------------------------
EditorSystem::EditorSystem(Game* game, ImGUISystem* imGuiSystem)
	: m_game(game)
	, m_imGuiSystem(imGuiSystem)
{
	// Construction
	m_brushSystem = new BrushSystem(this);
	m_selectionEditor = new SelectionEditor(this);
	m_selectionManager = new SelectionManager(this);
	m_clipboardManager = new ClipboardManager(this);
	m_historyManager = new HistoryManager(this);
	// Startup all Game-Related Subsystems

	// Subscribe Events
	SubscribeEvents();
	if (m_brushSystem)			m_brushSystem->SubscribeEvents();
	if (m_selectionManager)		m_selectionManager->SubscribeEvents();
	if (m_clipboardManager)		m_clipboardManager->SubscribeEvents();
	if (m_historyManager)		m_historyManager->SubscribeEvents();
}

//-------------------------------------------------------------------------
EditorSystem::~EditorSystem()
{
	// UnSubscribe 
	// if (m_selectionManager)		m_selectionManager->UnsubscribeEvents();
	// if (m_clipboardManager)		m_clipboardManager->UnsubscribeEvents();


	// Shutdown all Game-Related Subsystem

	// Destruction
	if (m_historyManager)
	{
		delete m_historyManager;
		m_historyManager = nullptr;
	}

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

	if (m_brushSystem)
	{
		delete m_brushSystem;
		m_brushSystem = nullptr;
	}
}

//-------------------------------------------------------------------------
void EditorSystem::Update(float deltaSeconds)
{
	if (m_selectionEditor)		m_selectionEditor->Update(deltaSeconds);
	if (m_selectionManager)		m_selectionManager->Update(deltaSeconds);
	if (m_clipboardManager)		m_clipboardManager->Update(deltaSeconds);
	if (m_historyManager)		m_historyManager->Update(deltaSeconds);
	if (m_brushSystem)			m_brushSystem->Update(deltaSeconds);
}

//-------------------------------------------------------------------------
void EditorSystem::Render() const
{ 
	if (m_selectionManager)		m_selectionManager->Render();
	if (m_brushSystem)			m_brushSystem->Render();
}

//-------------------------------------------------------------------------
std::vector<Block> EditorSystem::GetAllBlocksFromString(std::string const& rawBlocksText)
{
	std::vector<Block> blocksList;
	Strings splitStrings = SplitStringOnDelimiter(rawBlocksText, ',');
	for (std::string const& stringName : splitStrings)
	{
		BlockID blockID = AIR;
		unsigned char blockVariant = 0;

		if (!BlockDefinition::GetBlockAndVariantByName(stringName, blockID, blockVariant))
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", stringName.c_str()), DevConsole::COLOR_ERROR);
			blocksList.clear();
			return blocksList;
		}

		Block block = Block(blockID, blockVariant);
		blocksList .push_back(block);
	}
	return blocksList;
}

//-------------------------------------------------------------------------
void EditorSystem::SubscribeEvents()
{
	
}
//-------------------------------------------------------------------------
void EditorSystem::UnsubscribeEvents()
{
	
}