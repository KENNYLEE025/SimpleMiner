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

	/// Dependency checks
	if (!m_owner)																		return;
	if (!m_owner->m_game)																return; 
	if (m_owner->m_game->m_isImGUIShown)												return;

	Player* player = m_owner->m_game->m_player;
	if (!player)																		return;

	InventorySystem* inventorySystem = player->m_inventorySystem;
	if (inventorySystem && inventorySystem->IsOpen())									return;

	if (g_engine->m_console->IsOpen())													return;

	if (ImGui::GetIO().WantTextInput)													return; 
	if (ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup))							return;

	BrushSystem* brushSystem = m_owner->m_brushSystem;
	if (brushSystem && brushSystem->IsStrokeActive())									return;

	/// Input Checks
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
bool WorldEditTransactionStack::HasChanges() const
{
	return !m_blockHistoryChanges.empty() || !m_biomeHistoryChanges.empty();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::PushTransaction(WorldEditTransactionStack&& worldeditTransactionStack)
{
	if (!worldeditTransactionStack.HasChanges())			return;
	
	std::string commandName			= worldeditTransactionStack.m_commandName;
	size_t blockHistoryChangesSize	= worldeditTransactionStack.m_blockHistoryChanges.size();
	size_t biomeHistoryChangesSize	= worldeditTransactionStack.m_biomeHistoryChanges.size();
	RecordAction(Stringf("%s (%zu blocks, %zu columns)", commandName.c_str(), blockHistoryChangesSize, biomeHistoryChangesSize));

	m_redoHistory.clear();
	m_undoHistory.push_back(std::move(worldeditTransactionStack));
	worldeditTransactionStack.m_blockHistoryChanges.clear();
	worldeditTransactionStack.m_biomeHistoryChanges.clear();

	while (m_undoHistory.size() > m_maxHistoryCount)
	{
		m_undoHistory.pop_front();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::ExecuteTransaction(WorldEditTransactionStack&& transaction)
{
	bool isUsingBeforeState = false;
	bool isNewTransaction = true;
	ApplyTransaction(transaction, isUsingBeforeState, isNewTransaction);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::ClearHistory()
{
	m_actions.clear();
	m_undoHistory.clear();
	m_redoHistory.clear();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::Undo()
{
	ReplayTransaction(true);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::Redo()
{
	ReplayTransaction(false);
}
//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::ReplayTransaction(bool shouldUndo)
{
	if (!m_owner)				return;
	if (!m_owner->m_game)		return;

	SelectionEditor* selectionEditor = m_owner->m_selectionEditor;
	if (selectionEditor)
	{
		if (selectionEditor->HasUncommittedChanges())
		{
			g_engine->m_console->AddLine("ERROR: Commit or revert local selection changes before using undo/redo", DevConsole::COLOR_ERROR);
			return;
		}
	}

	std::deque<WorldEditTransactionStack>& replayStack = shouldUndo ? m_undoHistory : m_redoHistory;
	if (replayStack.empty()) return;

	bool isNewTransaction = false;
	ApplyTransaction(replayStack.back(), shouldUndo, isNewTransaction);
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
		size_t previousUndoCount = GetUndoCount();
		Undo();
		if (GetUndoCount() == previousUndoCount)		break;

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
		size_t previousRedoCount = GetRedoCount();
		Redo();
		if (GetRedoCount() == previousRedoCount)		break;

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
void HistoryManager::ApplyTransaction(WorldEditTransactionStack& transaction, bool canUseBeforeBlockState, bool isNewTransaction)
{
	if (!m_owner)					return;
	if (!m_owner->m_game)			return;

	World* world = m_owner->m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is unavailable for history transaction", DevConsole::COLOR_ERROR);
		return;
	}

	std::vector<BlockHistoryChange> const& blockChanges = transaction.m_blockHistoryChanges;
	std::vector<BiomeHistoryChange> const& biomeChanges = transaction.m_biomeHistoryChanges;
	if (!transaction.HasChanges())	return;

	// Store the actual world states before modifying anything.
	std::vector<BlockState> originalBlockStates;
	originalBlockStates.reserve(blockChanges.size());

	std::vector<BiomeType> originalBiomes;
	originalBiomes.reserve(biomeChanges.size());

	for (BlockHistoryChange const& change : blockChanges)
	{
		BlockState currentState;
		BlockState const& expectedState = canUseBeforeBlockState ? change.m_afterChange : change.m_beforeChange;

		if (!world->GetBlockState(change.m_globalCoords, currentState))
		{
			g_engine->m_console->AddLine("ERROR: An affected history block is unavailable", DevConsole::COLOR_ERROR);
			return;
		}
		if (!AreBlockStatesEqual(currentState, expectedState))
		{
			g_engine->m_console->AddLine(Stringf("ERROR: History conflict at (%i, %i, %i)", change.m_globalCoords.x, change.m_globalCoords.y, change.m_globalCoords.z), DevConsole::COLOR_ERROR);
			return;
		}

		originalBlockStates.push_back(currentState);
	}

	// Validate all biome changes before modifying the world.
	for (int changeIndex = 0; changeIndex < (int)biomeChanges.size(); changeIndex++)
	{
		BiomeHistoryChange const& biomeHistoryChange	= biomeChanges[changeIndex];
		BiomeType expectedBiome							= canUseBeforeBlockState ? biomeHistoryChange.m_afterChange : biomeHistoryChange.m_beforeChange;
		BiomeType targetBiome							= canUseBeforeBlockState ? biomeHistoryChange.m_beforeChange : biomeHistoryChange.m_afterChange;

		// UNKNOWN is valid as an original biome and must be restorable.
		if ((int)targetBiome < 0 || (int)targetBiome >= (int)BiomeType::NUM_BIOME_TYPES)
		{
			g_engine->m_console->AddLine("ERROR: Invalid biome in history transaction", DevConsole::COLOR_ERROR);
			return;
		}

		// A transaction must contain only one change per X/Y column.
		for (int previousIndex = 0; previousIndex < changeIndex; previousIndex++)
		{
			IntVec3 const& previousCoords = biomeChanges[previousIndex].m_globalCoords;
			if (previousCoords.x == biomeHistoryChange.m_globalCoords.x && previousCoords.y == biomeHistoryChange.m_globalCoords.y)
			{
				g_engine->m_console->AddLine("ERROR: Duplicate biome column in history transaction", DevConsole::COLOR_ERROR);
				return;
			}
		}

		IntVec2 chunkCoords = Chunk::GetChunkCoords(biomeHistoryChange.m_globalCoords);
		Chunk* chunk = world->GetChunkAtCoords(chunkCoords);
		TerrainColumnData const* terrainColumnData = chunk ? chunk->GetTerrainColumnData(biomeHistoryChange.m_globalCoords) : nullptr;

		if (!terrainColumnData)
		{
			g_engine->m_console->AddLine("ERROR: An affected history column is unavailable", DevConsole::COLOR_ERROR);
			return;
		}

		if (terrainColumnData->m_biomeType != expectedBiome)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Biome history conflict at (%i, %i)", biomeHistoryChange.m_globalCoords.x, biomeHistoryChange.m_globalCoords.y), DevConsole::COLOR_ERROR);
			return;
		}

		originalBiomes.push_back(terrainColumnData->m_biomeType);
	}

	for (int blockIndex = 0; blockIndex < (int)blockChanges.size(); blockIndex++)
	{
		BlockHistoryChange const& change	= blockChanges[blockIndex];
		BlockState const& targetState		= canUseBeforeBlockState ? change.m_beforeChange : change.m_afterChange;

		if (!world->SetBlockState(change.m_globalCoords, targetState))
		{
			RollBackTransaction(*world, transaction, originalBlockStates, originalBiomes, blockIndex + 1, 0);
			return;
		}
	}

	for (int biomeIndex = 0; biomeIndex < (int)biomeChanges.size(); biomeIndex++)
	{
		BiomeHistoryChange const& change = biomeChanges[biomeIndex];
		BiomeType targetBiome = canUseBeforeBlockState ? change.m_beforeChange : change.m_afterChange;
		if (originalBiomes[biomeIndex] == targetBiome) continue;

		Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(change.m_globalCoords));
		if (!chunk || !chunk->TrySetColumnBiome(change.m_globalCoords, targetBiome))
		{
			RollBackTransaction(*world, transaction, originalBlockStates, originalBiomes, (int)blockChanges.size(), biomeIndex + 1);
			return;
		}
	}

	if (isNewTransaction)
	{
		PushTransaction(std::move(transaction));
		return;
	}

	std::deque<WorldEditTransactionStack>& sourceHistory = canUseBeforeBlockState ? m_undoHistory : m_redoHistory;
	std::deque<WorldEditTransactionStack>& destinationHistory = canUseBeforeBlockState ? m_redoHistory : m_undoHistory;
	std::string action = canUseBeforeBlockState ? "Undo " : "Redo ";
	RecordAction(action + transaction.m_commandName);
	destinationHistory.push_back(std::move(transaction));
	sourceHistory.pop_back();

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (selectionManager)
	{
		selectionManager->RequestSelectionExtraction();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void HistoryManager::RollBackTransaction(World& out_world, WorldEditTransactionStack const& transaction, std::vector<BlockState> const& originalBlockStates, std::vector<BiomeType> const& originalBiomes, int attemptedBlockCount, int attemptedBiomeCount)
{
	std::vector<BlockHistoryChange> const& blockChanges = transaction.m_blockHistoryChanges;
	std::vector<BiomeHistoryChange> const& biomeChanges = transaction.m_biomeHistoryChanges;
	for (int changeIndex = attemptedBiomeCount - 1; changeIndex >= 0; changeIndex--)
	{
		BiomeHistoryChange const& blockHistoryChange = biomeChanges[changeIndex];
		Chunk* chunk = out_world.GetChunkAtCoords(Chunk::GetChunkCoords(blockHistoryChange.m_globalCoords));
		TerrainColumnData const* terrainColumnData = chunk ? chunk->GetTerrainColumnData(blockHistoryChange.m_globalCoords) : nullptr;

		if (terrainColumnData && terrainColumnData->m_biomeType == originalBiomes[changeIndex]) continue;
		if (!chunk)
		{
			g_engine->m_console->AddLine("ERROR: Failed to roll back biome history: chunk does not exist", DevConsole::COLOR_ERROR);
		}
		if (!terrainColumnData)
		{
			g_engine->m_console->AddLine("ERROR: Failed to roll back biome history: terrain column data does not exist", DevConsole::COLOR_ERROR);
		}
		if (!chunk->TrySetColumnBiome(blockHistoryChange.m_globalCoords, originalBiomes[changeIndex]))
		{
			g_engine->m_console->AddLine("ERROR: Failed to roll back biome history: unable to set column biome", DevConsole::COLOR_ERROR);
		}
	}

	for (int changeIndex = attemptedBlockCount - 1; changeIndex >= 0; changeIndex--)
	{
		if (!out_world.SetBlockState(blockChanges[changeIndex].m_globalCoords, originalBlockStates[changeIndex]))
		{
			g_engine->m_console->AddLine("ERROR: Failed to roll back block history", DevConsole::COLOR_ERROR);
		}
	}

	g_engine->m_console->AddLine("ERROR: Failed to apply WorldEdit history transaction", DevConsole::COLOR_ERROR);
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
	if (!m_owner)												return;
	if (!m_owner->m_game)										return;

	World* world = m_owner->m_game->m_world;
	if (!world)													return;

	BlockHistoryChange change;
	change.m_globalCoords = coords;
	if (!world->GetBlockState(coords, change.m_beforeChange))	return;
	if (AreBlockStatesEqual(change.m_beforeChange, state))		return;

	change.m_afterChange = state;
	WorldEditTransactionStack transaction;
	transaction.m_commandName = action;
	transaction.m_blockHistoryChanges.push_back(change);
	ExecuteTransaction(std::move(transaction));
}