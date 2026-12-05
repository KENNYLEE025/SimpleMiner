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
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("undo", Command_undo);
	g_engine->m_events->SubscribeEventCallbackFunction("redo", Command_redo);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("undo", Command_undo);
	g_engine->m_events->UnSubscribeEventCallbackFunction("redo", Command_redo);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
	if (!m_owner)																		return;
	if (!m_owner->m_game)																return; 
	if (m_owner->m_game->m_isImGUIShown)												return;

	Player* player = m_owner->m_game->m_player;
	if (!player)																		return;
	if (player->m_inventorySystem->IsOpen())											return; 

	if (g_engine->m_console->IsOpen())													return;

	if (ImGui::GetIO().WantTextInput)													return; 
	if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))							return;

	if (m_owner->m_brushSystem && m_owner->m_brushSystem->IsStrokeActive())				return;

	if (!g_engine->m_input->IsKeyDown(KEYCODE_CONTROL) && !g_engine->m_input->IsKeyDown(KEYCODE_LCONTROL) && !g_engine->m_input->IsKeyDown(KEYCODE_RCONTROL)) return;
	if (g_engine->m_input->WasKeyJustPressed('Y'))
	{
		Redo();
	}
	else if (g_engine->m_input->WasKeyJustPressed('Z'))
	{
		if (g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT) || g_engine->m_input->IsKeyDown(KEYCODE_RSHIFT))
		{
			Redo();
		}
		else
		{
			Undo();
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::Render() const
{

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::PushTransaction(WorldEditTransactionStack&& worldeditTransactionStack)
{
	if (worldeditTransactionStack.m_blockHistoryChanges.empty() && worldeditTransactionStack.m_biomeHistoryChanges.empty())		return;
	
	std::string commandName			= worldeditTransactionStack.m_commandName;
	size_t blockHistoryChangesSize	= worldeditTransactionStack.m_blockHistoryChanges.size();
	size_t biomeHistoryChangesSize	= worldeditTransactionStack.m_biomeHistoryChanges.size();
	RecordAction(Stringf("%s (%zu blocks, %zu columns)", commandName.c_str(), blockHistoryChangesSize, biomeHistoryChangesSize));

	m_redoHistory.clear();
	m_undoHistory.push_back(std::move(worldeditTransactionStack));

	while (m_undoHistory.size() > m_maxHistoryCount)
	{
		m_undoHistory.pop_front();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool HistoryManager::ExecuteTransaction(WorldEditTransactionStack&& worldeditTransactionStack)
{
	if (worldeditTransactionStack.m_blockHistoryChanges.empty() && worldeditTransactionStack.m_biomeHistoryChanges.empty())
	{
		return false;
	}
	if (!ApplyTransaction(worldeditTransactionStack, false))
	{
		return false;
	}

	PushTransaction(std::move(worldeditTransactionStack));
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::ClearHistory()
{
	m_actions.clear();
	m_undoHistory.clear();
	m_redoHistory.clear();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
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

	RecordAction("Undo " + transaction.m_commandName);
	m_redoHistory.push_back(std::move(m_undoHistory.back()));
	m_undoHistory.pop_back();

	if (m_owner->m_selectionManager)
	{
		m_owner->m_selectionManager->RequestSelectionExtraction();
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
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

	RecordAction("Redo " + transaction.m_commandName);
	m_undoHistory.push_back(std::move(m_redoHistory.back()));
	m_redoHistory.pop_back();

	if (m_owner->m_selectionManager)
	{
		m_owner->m_selectionManager->RequestSelectionExtraction();
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool HistoryManager::CanUndo() const
{
	return !m_undoHistory.empty();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool HistoryManager::CanRedo() const
{
	return !m_redoHistory.empty();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
size_t HistoryManager::GetUndoCount() const
{
	return m_undoHistory.size();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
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
bool HistoryManager::ApplyTransaction(WorldEditTransactionStack const& worldeditTransaction, bool canUseBeforeState)
{
	if (!m_owner)			return false;
	if (!m_owner->m_game)	return false;

	World* world = m_owner->m_game->m_world;
	if (!world)				return false;

	std::vector<BlockHistoryChange> const& blockChanges = worldeditTransaction.m_blockHistoryChanges;
	std::vector<BiomeHistoryChange> const& biomeChanges = worldeditTransaction.m_biomeHistoryChanges;
	if (blockChanges.empty() && biomeChanges.empty())	return false;

	// Store the actual world states before modifying anything.
	std::vector<BlockState> originalBlockStates;
	originalBlockStates.reserve(blockChanges.size());

	std::vector<BiomeType> originalBiomes;
	originalBiomes.reserve(biomeChanges.size());

	for (BlockHistoryChange const& change : blockChanges)
	{
		BlockState currentState;
		BlockState const& expectedState = canUseBeforeState ? change.m_afterChange : change.m_beforeChange;

		if (!world->GetBlockState(change.m_globalCoords, currentState))
		{
			g_engine->m_console->AddLine("ERROR: An affected history block is unavailable", DevConsole::COLOR_ERROR);
			return false;
		}
		if (!AreBlockStatesEqual(currentState, expectedState))
		{
			g_engine->m_console->AddLine(Stringf("ERROR: History conflict at (%i, %i, %i)", change.m_globalCoords.x, change.m_globalCoords.y, change.m_globalCoords.z), DevConsole::COLOR_ERROR);
			return false;
		}

		originalBlockStates.push_back(currentState);
	}

	// Validate all biome changes before modifying the world.
	for (int changeIndex = 0; changeIndex < (int)biomeChanges.size(); changeIndex++)
	{
		BiomeHistoryChange const& change = biomeChanges[changeIndex];
		BiomeType expectedBiome = canUseBeforeState ? change.m_afterChange : change.m_beforeChange;
		BiomeType targetBiome = canUseBeforeState ? change.m_beforeChange : change.m_afterChange;

		// UNKNOWN is valid as an original biome and must be restorable.
		if ((int)targetBiome < 0 || (int)targetBiome >= (int)BiomeType::NUM_BIOME_TYPES)
		{
			g_engine->m_console->AddLine("ERROR: Invalid biome in history transaction", DevConsole::COLOR_ERROR);
			return false;
		}

		// A transaction must contain only one change per X/Y column.
		for (int previousIndex = 0; previousIndex < changeIndex; previousIndex++)
		{
			IntVec3 const& previousCoords = biomeChanges[previousIndex].m_globalCoords;
			if (previousCoords.x == change.m_globalCoords.x && previousCoords.y == change.m_globalCoords.y)
			{
				g_engine->m_console->AddLine("ERROR: Duplicate biome column in history transaction", DevConsole::COLOR_ERROR);
				return false;
			}
		}

		Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(change.m_globalCoords));
		TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(change.m_globalCoords) : nullptr;
		if (!column)
		{
			g_engine->m_console->AddLine("ERROR: An affected history column is unavailable", DevConsole::COLOR_ERROR);
			return false;
		}
		if (column->m_biomeType != expectedBiome)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Biome history conflict at (%i, %i)", change.m_globalCoords.x, change.m_globalCoords.y), DevConsole::COLOR_ERROR);
			return false;
		}

		originalBiomes.push_back(column->m_biomeType);
	}

	int appliedBlockCount = 0;
	int appliedBiomeCount = 0;
	bool didFail = false;

	for (int changeIndex = 0; changeIndex < (int)blockChanges.size(); changeIndex++)
	{
		BlockHistoryChange const& change = blockChanges[changeIndex];
		BlockState const& targetState = canUseBeforeState ? change.m_beforeChange : change.m_afterChange;

		// Include the attempted write in rollback if it fails.
		appliedBlockCount = changeIndex + 1;
		if (!world->SetBlockState(change.m_globalCoords, targetState))
		{
			didFail = true;
			break;
		}
	}

	if (!didFail)
	{
		for (int changeIndex = 0; changeIndex < (int)biomeChanges.size(); changeIndex++)
		{
			BiomeHistoryChange const& change = biomeChanges[changeIndex];
			BiomeType targetBiome = canUseBeforeState ? change.m_beforeChange : change.m_afterChange;

			// Do not treat a recorded no-op as a setter failure.
			if (originalBiomes[changeIndex] == targetBiome) continue;

			Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(change.m_globalCoords));
			appliedBiomeCount = changeIndex + 1;
			if (!chunk || !chunk->TrySetColumnBiome(change.m_globalCoords, targetBiome))
			{
				didFail = true;
				break;
			}
		}
	}

	if (!didFail) return true;

	for (int changeIndex = appliedBiomeCount - 1; changeIndex >= 0; changeIndex--)
	{
		BiomeHistoryChange const& change = biomeChanges[changeIndex];
		Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(change.m_globalCoords));
		TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(change.m_globalCoords) : nullptr;

		if (column && column->m_biomeType == originalBiomes[changeIndex]) continue;
		if (!chunk || !column || !chunk->TrySetColumnBiome(change.m_globalCoords, originalBiomes[changeIndex]))
		{
			g_engine->m_console->AddLine("ERROR: Failed to roll back biome history", DevConsole::COLOR_ERROR);
		}
	}

	for (int changeIndex = appliedBlockCount - 1; changeIndex >= 0; changeIndex--)
	{
		if (!world->SetBlockState(blockChanges[changeIndex].m_globalCoords, originalBlockStates[changeIndex]))
		{
			g_engine->m_console->AddLine("ERROR: Failed to roll back block history", DevConsole::COLOR_ERROR);
		}
	}

	g_engine->m_console->AddLine("ERROR: Failed to apply WorldEdit history transaction", DevConsole::COLOR_ERROR);
	return false;
}
//-------------------------------------------------------------------------
void HistoryManager::RecordAction(std::string const& action)
{
	m_actions.push_back(action);
	if (m_actions.size() > m_maxHistoryCount) m_actions.pop_front();
}

//-------------------------------------------------------------------------
std::deque<std::string> const& HistoryManager::GetActions() const
{
	return m_actions;
}

//-------------------------------------------------------------------------
void HistoryManager::EditBlock(IntVec3 const& coords, BlockState const& state, char const* action)
{
	if (!m_owner || !m_owner->m_game || !m_owner->m_game->m_world) return;
	BlockHistoryChange change;
	change.m_globalCoords = coords;
	if (!m_owner->m_game->m_world->GetBlockState(coords, change.m_beforeChange)) return;
	if (AreBlockStatesEqual(change.m_beforeChange, state)) return;
	change.m_afterChange = state;
	WorldEditTransactionStack transaction;
	transaction.m_commandName = action;
	transaction.m_blockHistoryChanges.push_back(change);
	ExecuteTransaction(std::move(transaction));
}
