#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"

//-------------------------------------------------------------------------
EditorSystem::EditorSystem(Game* game, ImGUISystem* imGuiSystem)
	: m_game(game)
	, m_imGuiSystem(imGuiSystem)
{
	// Construction
	m_brushSystem		= new BrushSystem(this);
	m_selectionEditor	= new SelectionEditor(this);
	m_selectionManager	= new SelectionManager(this);
	m_clipboardManager	= new ClipboardManager(this);
	m_historyManager	= new HistoryManager(this);
	m_schematicManager	= new SchematicManager(this);

	// Subscribe Events
	SubscribeEvents();
	if (m_brushSystem)			m_brushSystem->SubscribeEvents();
	if (m_selectionManager)		m_selectionManager->SubscribeEvents();
	if (m_selectionEditor)		m_selectionEditor->SubscribeEvents();
	if (m_clipboardManager)		m_clipboardManager->SubscribeEvents();
	if (m_historyManager)		m_historyManager->SubscribeEvents();
	if (m_schematicManager)		m_schematicManager->SubscribeEvents();
}

//-------------------------------------------------------------------------
EditorSystem::~EditorSystem()
{

	// Unsubscribe Events
	UnsubscribeEvents();
	if (m_brushSystem)			m_brushSystem->UnsubscribeEvents();
	if (m_selectionManager)		m_selectionManager->UnsubscribeEvents();
	if (m_selectionEditor)		m_selectionEditor->UnsubscribeEvents();
	if (m_clipboardManager)		m_clipboardManager->UnsubscribeEvents();
	if (m_historyManager)		m_historyManager->UnsubscribeEvents();
	if (m_schematicManager)		m_schematicManager->UnsubscribeEvents();
	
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
	if (m_selectionManager)		m_selectionManager->Update(deltaSeconds);
	Update_SynchronizeSelectionEditor();
	if (m_selectionEditor)		m_selectionEditor->Update(deltaSeconds);

	if (m_clipboardManager)		m_clipboardManager->Update(deltaSeconds);
	if (m_historyManager)		m_historyManager->Update(deltaSeconds);
	if (m_brushSystem)			m_brushSystem->Update(deltaSeconds);
}

//-------------------------------------------------------------------------
void EditorSystem::Render() const
{
	if (m_selectionManager)		m_selectionManager->Render();
	if (m_brushSystem)			m_brushSystem->Render();
	if (m_clipboardManager)		m_clipboardManager->Render();
}

//-------------------------------------------------------------------------
std::vector<Block> EditorSystem::GetAllBlocksFromString(std::string const& rawBlocksText)
{
	std::vector<Block> blocksList;
	Strings splitStrings = SplitStringOnDelimiter(rawBlocksText, ',');
	for (std::string const& stringName : splitStrings)
	{
		BlockState state = BlockDefinition::GetBlockAndVariantByName(stringName);
		if (state.m_blockID == INVALID_BLOCK_ID)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", stringName.c_str()), DevConsole::COLOR_ERROR);
			blocksList.clear();
			return blocksList;
		}

		Block block = Block(state.m_blockID, state.m_variant);
		blocksList.push_back(block);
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

//-------------------------------------------------------------------------
void EditorSystem::Update_SynchronizeSelectionEditor()
{
	if (!m_selectionManager)							return;
	if (!m_selectionEditor)								return;

	unsigned int revision = m_selectionManager->GetSelectionRevision();
	if (revision == m_selectionEditorRevision)			return;
	if (m_selectionEditor->HasUncommittedChanges())		return;

	if (!m_selectionManager->HasValidSelection())
	{
		m_selectionEditor->ClearSelection();
	}
	else
	{
		BlockSelection const* selection = m_selectionManager->GetExtractedSelection();
		if (!selection)									return;
		m_selectionEditor->SetSelection(*selection);
	}
	m_selectionEditorRevision = revision;
}