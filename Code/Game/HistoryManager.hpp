#pragma once

#include "Game/BiomeType.hpp"
#include "Game/Block.hpp"
#include "Game/BlockMetadata.hpp"
#include "Game/BlockState.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <deque>

class EditorSystem;

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BlockHistoryChange
{ 
	IntVec3		m_globalCoords = IntVec3::ZERO;
	BlockState	m_beforeChange;
	BlockState	m_afterChange;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BiomeHistoryChange
{ 
	IntVec3		m_globalCoords		= IntVec3::ZERO;
	BiomeType	m_beforeChange		= BiomeType::UNKNOWN;
	BiomeType	m_afterChange		= BiomeType::UNKNOWN;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct WorldEditTransactionStack
{
	std::string m_commandName;
	std::vector<BlockHistoryChange> m_blockHistoryChanges;
	std::vector<BiomeHistoryChange> m_biomeHistoryChanges;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class HistoryManager
{
public: 
	HistoryManager() = default;
	HistoryManager(EditorSystem* owner);
	~HistoryManager();

	void SubscribeEvents();
	void UnsubscribeEvents();

	void Update(float deltaSeconds);
	void Render() const;

	void PushTransaction(WorldEditTransactionStack&& worldeditTransactionStack);
	bool ExecuteTransaction(WorldEditTransactionStack&& worldeditTransactionStack);
	
	void ClearHistory();
	void RecordAction(std::string const& action);
	std::deque<std::string> const& GetActions() const;
	void EditBlock(IntVec3 const& coords, BlockState const& state, char const* action);

	// Execute
	bool Undo();
	bool Redo();

	// Check
	bool CanUndo() const;
	bool CanRedo() const;

	size_t GetUndoCount() const;
	size_t GetRedoCount() const;

	void OnCommand_undo(int numUndos);
	void OnCommand_redo(int numRedos);

public:
	static bool Command_undo(EventArgs& args);
	static bool Command_redo(EventArgs& args);

private:
	bool ApplyTransaction(WorldEditTransactionStack const& worldeditTransaction, bool canUseBeforeState);

public:
	EditorSystem* m_owner = nullptr;

private:
	std::deque<WorldEditTransactionStack> m_undoHistory;
	std::deque<WorldEditTransactionStack> m_redoHistory;

	std::deque<std::string> m_actions;
	size_t m_maxHistoryCount = 50;
};