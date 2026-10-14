#include "Game/HistoryManager.hpp"

#include "Game/BlockState.hpp"
#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
extern HistoryManager* g_historyManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
HistoryManager::HistoryManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_historyManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
HistoryManager::~HistoryManager()
{
	UnsubscribeEvents();

	if (g_historyManager == this)
	{
		g_historyManager = nullptr;
	}
}

//-------------------------------------------------------------------------
void HistoryManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("undo", Command_undo);
	g_engine->m_events->SubscribeEventCallbackFunction("redo", Command_redo);
}

//-------------------------------------------------------------------------
void HistoryManager::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("undo", Command_undo);
	g_engine->m_events->UnSubscribeEventCallbackFunction("redo", Command_redo);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::Render() const
{

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::PushTransaction(WorldEditTransactionStack&& worldeditTransactionStack)
{
	if (worldeditTransactionStack.m_blockHistoryChanges.empty())	return;

	m_redoHistory.clear();
	m_undoHistory.push_back(std::move(worldeditTransactionStack));

	while (m_undoHistory.size() > m_maxHistoryCount)
	{
		m_undoHistory.pop_front();
	}
}

//-------------------------------------------------------------------------
bool HistoryManager::ExecuteTransaction(WorldEditTransactionStack&& worldeditTransactionStack)
{
	if (worldeditTransactionStack.m_blockHistoryChanges.empty())	return false;

	if (!ApplyTransaction(worldeditTransactionStack, false))
	{
		return false;
	}

	PushTransaction(std::move(worldeditTransactionStack));
	return true;
}

//-------------------------------------------------------------------------
void HistoryManager::ClearHistory()
{
	m_undoHistory.clear();
	m_redoHistory.clear();
}

//-------------------------------------------------------------------------
bool HistoryManager::Undo()
{
	if (m_owner && m_owner->m_selectionEditor && m_owner->m_selectionEditor->HasUncommittedChanges())
	{
		g_engine->m_console->AddLine("ERROR: Commit or revert local selection changes before using undo/redo", DevConsole::COLOR_ERROR);
		return false;
	}

	if (!CanUndo())
	{
		return false;
	}

	WorldEditTransactionStack const& transaction = m_undoHistory.back();

	if (!ApplyTransaction(transaction, true))
	{
		return false;
	}

	m_redoHistory.push_back(std::move(m_undoHistory.back()));
	m_undoHistory.pop_back();

	if (m_owner->m_selectionManager)
	{
		m_owner->m_selectionManager->RequestSelectionExtraction();
	}

	return true;
}

//-------------------------------------------------------------------------
bool HistoryManager::Redo()
{
	if (m_owner && m_owner->m_selectionEditor && m_owner->m_selectionEditor->HasUncommittedChanges())
	{
		g_engine->m_console->AddLine("ERROR: Commit or revert local selection changes before using undo/redo", DevConsole::COLOR_ERROR);
		return false;
	}

	if (!CanRedo())
	{
		return false;
	}

	WorldEditTransactionStack const& transaction = m_redoHistory.back();

	if (!ApplyTransaction(transaction, false))
	{
		return false;
	}

	m_undoHistory.push_back(std::move(m_redoHistory.back()));
	m_redoHistory.pop_back();

	if (m_owner->m_selectionManager)
	{
		m_owner->m_selectionManager->RequestSelectionExtraction();
	}

	return true;
}

//-------------------------------------------------------------------------
bool HistoryManager::CanUndo() const
{
	return !m_undoHistory.empty();
}

//-------------------------------------------------------------------------
bool HistoryManager::CanRedo() const
{
	return !m_redoHistory.empty();
}

//-------------------------------------------------------------------------
size_t HistoryManager::GetUndoCount() const
{
	return m_undoHistory.size();
}

//-------------------------------------------------------------------------
size_t HistoryManager::GetRedoCount() const
{
	return m_redoHistory.size();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::OnCommand_undo(int numUndos)
{
	if (numUndos <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Undo count must be greater than zero", DevConsole::COLOR_ERROR);
		return;
	}

	int completedUndos = 0;
	for (int undoIndex = 0; undoIndex < numUndos; undoIndex++)
	{
		if (!Undo())	break;
		completedUndos++;
	}

	g_engine->m_console->AddLine(Stringf("Undid %i WorldEdit operation(s)", completedUndos), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::OnCommand_redo(int numRedos)
{
	if (numRedos <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Redo count must be greater than zero", DevConsole::COLOR_ERROR);
		return;
	}

	int completedRedos = 0;
	for (int redoIndex = 0; redoIndex < numRedos; redoIndex++)
	{
		if (!Redo())	break;
		completedRedos++;
	}

	g_engine->m_console->AddLine(Stringf("Redid %i WorldEdit operation(s)", completedRedos), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool HistoryManager::Command_undo(EventArgs& args)
{
	if (!g_historyManager)
	{
		g_engine->m_console->AddLine("ERROR: g_historyManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	int numUndos = 1;
	if (args.HasKey("count"))
	{
		numUndos = args.GetValue("count", 1);
	}
	
	g_historyManager->OnCommand_undo(numUndos);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool HistoryManager::Command_redo(EventArgs& args)
{
	if (!g_historyManager)
	{
		g_engine->m_console->AddLine("ERROR: g_historyManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	int numRedos = 1;
	if (args.HasKey("count"))
	{
		numRedos = args.GetValue("count", 1);
	}

	g_historyManager->OnCommand_redo(numRedos);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------------------------------------------------------------------
bool HistoryManager::ApplyTransaction(WorldEditTransactionStack const& worldeditTransaction, bool canUseBeforeState)
{
	if (!m_owner)			return false;
	if (!m_owner->m_game)	return false;

	World* world = m_owner->m_game->m_world;
	if (!world)				return false;

	std::vector<BlockHistoryChange> const& blockHistoryChanges = worldeditTransaction.m_blockHistoryChanges;
	if (blockHistoryChanges.empty())	return false;

	// Store the actual world states before modifying anything.
	std::vector<BlockState> originalBlockStates;
	originalBlockStates.reserve(blockHistoryChanges.size());

	// Validate and capture every affected block before applying changes.
	for (int changeIndex = 0; changeIndex < (int)blockHistoryChanges.size(); changeIndex++)
	{
		BlockHistoryChange const& change = blockHistoryChanges[changeIndex];
		
		BlockState const&	expectedState = canUseBeforeState ? change.m_afterChange : change.m_beforeChange;
		BlockState			currentState;

		if (!world->GetBlockState(change.m_globalCoords, currentState))
		{
			g_engine->m_console->AddLine("ERROR: Cannot apply history transaction because an affected block is unavailable", DevConsole::COLOR_ERROR);
			return false;
		}

		if (!AreBlockStatesEqual(currentState, expectedState))
		{
			g_engine->m_console->AddLine(Stringf("ERROR: History conflict at (%i, %i, %i)", change.m_globalCoords.x, change.m_globalCoords.y, change.m_globalCoords.z), DevConsole::COLOR_ERROR);
			return false;
		}

		originalBlockStates.push_back(currentState);
	}

	// Apply all recorded changes.
	for (int changeIndex = 0; changeIndex < (int)blockHistoryChanges.size(); changeIndex++)
	{
		BlockHistoryChange const& change = blockHistoryChanges[changeIndex];
		BlockState const& targetState = canUseBeforeState ? change.m_beforeChange : change.m_afterChange;

		if (!world->SetBlockState(change.m_globalCoords, targetState))
		{
			// Restore the actual states captured before applying this transaction.
			for (int rollbackIndex = changeIndex; rollbackIndex >= 0; rollbackIndex--)
			{
				BlockHistoryChange const& rollbackChange = blockHistoryChanges[rollbackIndex];
				BlockState const& originalState = originalBlockStates[rollbackIndex];

				if (!world->SetBlockState(rollbackChange.m_globalCoords, originalState))
				{
					g_engine->m_console->AddLine("ERROR: Failed to roll back WorldEdit history transaction", DevConsole::COLOR_ERROR);
				}
			}

			g_engine->m_console->AddLine("ERROR: Failed to apply WorldEdit history transaction", DevConsole::COLOR_ERROR);
			return false;
		}
	}

	return true;
}