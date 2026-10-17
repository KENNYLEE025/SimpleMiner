#include "Game/ClipboardManager.hpp"

#include "Game/EditorSystem.hpp"
#include "Engine/Core/DevConsole.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/StringUtils.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
extern ClipboardManager* g_clipboardManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager::ClipboardManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_clipboardManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager::~ClipboardManager()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("cut", Command_cut);
	g_engine->m_events->SubscribeEventCallbackFunction("copy", Command_copy);
	g_engine->m_events->SubscribeEventCallbackFunction("paste", Command_paste);
	g_engine->m_events->SubscribeEventCallbackFunction("clearclipboard", Command_clearclipboard);
	g_engine->m_events->SubscribeEventCallbackFunction("move", Command_move);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_cut()
{
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;
	if (!m_owner->m_selectionManager)	return;
	if (!m_owner->m_historyManager)		return;

	Player* player = m_owner->m_game->m_player;
	if (!player)						return;

	World* world = m_owner->m_game->m_world;
	if (!world)							return;

	BlockSelection const* selection = m_owner->m_selectionManager->GetExtractedSelection();
	if (!selection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to cut", DevConsole::COLOR_ERROR);
		return;
	}

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "cut";
	IntVec3 dimensions = selection->m_dimensions;
	BlockState airState;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				BlockHistoryChange change;
				change.m_globalCoords = selection->m_sourceWorldMins + IntVec3(x, y, z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Cut failed: source block unavailable", DevConsole::COLOR_ERROR);
					return;
				}
				change.m_afterChange = airState;
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	if (!transaction.m_blockHistoryChanges.empty() && !m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Cut transaction failed", DevConsole::COLOR_ERROR);
		return;
	}

	// Clipboard history is intentionally not part of this world-block undo phase.
	m_clipboard = *selection;
	m_copyPlayerOrigin = Chunk::GetGlobalCoords(player->m_position);
	m_hasClipboard = true;
	m_owner->m_selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine("Selection cut to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_copy()
{
	// Copy Selection
	if (!m_owner)						return;
	if (!m_owner->m_selectionEditor)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	BlockSelection const* blockSelection = m_owner->m_selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to copy", DevConsole::COLOR_ERROR);
		return;
	}

	m_clipboard = *blockSelection;
	m_copyPlayerOrigin = Chunk::GetGlobalCoords(player->m_position);
	m_hasClipboard = true;

	g_engine->m_console->AddLine("Selection copied to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_clearclipboard()
{
	m_hasClipboard = false;
	m_copyPlayerOrigin = IntVec3::ZERO;
	m_clipboard = BlockSelection();

	g_engine->m_console->AddLine("Clipboard cleared", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_paste(IntVec3 const& pastePlayerOrigin)
{
	if (!m_hasClipboard)			return;
	if (!m_owner)					return;
	if (!m_owner->m_game)			return;
	if (!m_owner->m_historyManager) return;
	
	World* world = m_owner->m_game->m_world;
	if (!world)						return;

	IntVec3 dimensions = m_clipboard.m_dimensions;
	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)	return;
	if (m_clipboard.m_blockProperties.size() != expectedCount)			return;

	IntVec3 pasteMins = pastePlayerOrigin + (m_clipboard.m_sourceWorldMins - m_copyPlayerOrigin);
	WorldEditTransactionStack transaction;
	transaction.m_commandName = "paste";

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int index = x + dimensions.x * y + dimensions.x * dimensions.y * z;
				BlockHistoryChange change;
				change.m_globalCoords = pasteMins + IntVec3(x, y, z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Paste failed: destination block unavailable", DevConsole::COLOR_ERROR);
					return;
				}
				change.m_afterChange = m_clipboard.m_blockProperties[index];
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	if (transaction.m_blockHistoryChanges.empty())
	{
		g_engine->m_console->AddLine("Paste made no block changes", DevConsole::COLOR_INFO_MINOR);
		return;
	}
	if (!m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Paste transaction failed", DevConsole::COLOR_ERROR);
		return;
	}
	if (m_owner->m_selectionManager) m_owner->m_selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine(Stringf("Selection pasted at x=%i, y=%i, z=%i", pastePlayerOrigin.x, pastePlayerOrigin.y, pastePlayerOrigin.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_move(IntVec3 const& moveOffsetCoords)
{
	if (!m_owner || !m_owner->m_game || !m_owner->m_selectionManager || !m_owner->m_historyManager) return;
	World* world = m_owner->m_game->m_world;
	if (!world) return;

	BlockSelection const* selection = m_owner->m_selectionManager->GetExtractedSelection();
	if (!selection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to move", DevConsole::COLOR_ERROR);
		return;
	}
	if (moveOffsetCoords.x == 0 && moveOffsetCoords.y == 0 && moveOffsetCoords.z == 0) return;

	IntVec3 dimensions = selection->m_dimensions;
	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0 || selection->m_blockProperties.size() != expectedCount) return;

	IntVec3 sourceMins = selection->m_sourceWorldMins;
	IntVec3 destinationMins = sourceMins + moveOffsetCoords;
	BlockState airState;

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "move";

	// Every source coordinate is recorded once. Overlapping destination blocks
	// receive the state from their corresponding original source coordinate.
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				BlockHistoryChange change;
				change.m_globalCoords = sourceMins + localCoords;
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Move failed: source block unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				IntVec3 incomingLocal = localCoords - moveOffsetCoords;
				bool isOverlapping = incomingLocal.x >= 0 && incomingLocal.x < dimensions.x && incomingLocal.y >= 0 && incomingLocal.y < dimensions.y && incomingLocal.z >= 0 && incomingLocal.z < dimensions.z;

				if (isOverlapping)
				{
					int incomingIndex = incomingLocal.x + dimensions.x * incomingLocal.y + dimensions.x * dimensions.y * incomingLocal.z;
					change.m_afterChange = selection->m_blockProperties[incomingIndex];
				}
				else
				{
					change.m_afterChange = airState;
				}

				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	// Destination coordinates outside the source region have not been recorded.
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords(x, y, z);
				IntVec3 destination = destinationMins + localCoords;
				IntVec3 sourceLocal = destination - sourceMins;
				bool isOverlapping = sourceLocal.x >= 0 && sourceLocal.x < dimensions.x && sourceLocal.y >= 0 && sourceLocal.y < dimensions.y && sourceLocal.z >= 0 && sourceLocal.z < dimensions.z;
				if (isOverlapping) continue;

				BlockHistoryChange change;
				change.m_globalCoords = destination;
				if (!world->GetBlockState(destination, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Move failed: destination block unavailable", DevConsole::COLOR_ERROR);
					return;
				}

				int index = x + dimensions.x * y + dimensions.x * dimensions.y * z;
				change.m_afterChange = selection->m_blockProperties[index];
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	if (transaction.m_blockHistoryChanges.empty())	return;
	if (!m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Move transaction failed", DevConsole::COLOR_ERROR);
		return;
	}
	m_owner->m_selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine(Stringf("Selection moved by x=%i, y=%i, z=%i", moveOffsetCoords.x, moveOffsetCoords.y, moveOffsetCoords.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::HasClipboard() const
{
	return m_hasClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection ClipboardManager::GetClipboard() const
{
	return m_clipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::FlipClipboard(char flipDirection)
{
	if (!m_hasClipboard)	return;
	
	BlockSelection originalClipboard = m_clipboard;
	BlockSelection flippedClipboard = originalClipboard;

	IntVec3 dimensions = originalClipboard.m_dimensions;

	// Flip block contents
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int sourceX = x;
				int sourceY = y;
				int sourceZ = z;

				if (flipDirection == 'x')
				{
					sourceX = dimensions.x - 1 - x;
				}
				else if (flipDirection == 'y')
				{
					sourceY = dimensions.y - 1 - y;
				}
				else if (flipDirection == 'z')
				{
					sourceZ = dimensions.z - 1 - z;
				}

				int sourceIndex = sourceX + (dimensions.x * sourceY) + (dimensions.x * dimensions.y * sourceZ);
				int destinationIndex = x + (dimensions.x * y) + (dimensions.x * dimensions.y * z);

				flippedClipboard.m_blockProperties[destinationIndex] = originalClipboard.m_blockProperties[sourceIndex];
			}
		}
	}

	// Mirror the clipboard's position around the player's copy origin.
	IntVec3 oldMins = originalClipboard.m_sourceWorldMins;
	IntVec3 oldMaxs = originalClipboard.m_sourceWorldMaxs;

	IntVec3 newMins = oldMins;
	IntVec3 newMaxs = oldMaxs;

	if (flipDirection == 'x')
	{
		newMins.x = (2 * m_copyPlayerOrigin.x) - oldMaxs.x;
		newMaxs.x = (2 * m_copyPlayerOrigin.x) - oldMins.x;
	}
	else if (flipDirection == 'y')
	{
		newMins.y = (2 * m_copyPlayerOrigin.y) - oldMaxs.y;
		newMaxs.y = (2 * m_copyPlayerOrigin.y) - oldMins.y;
	}
	else if (flipDirection == 'z')
	{
		newMins.z = (2 * m_copyPlayerOrigin.z) - oldMaxs.z;
		newMaxs.z = (2 * m_copyPlayerOrigin.z) - oldMins.z;
	}

	flippedClipboard.m_sourceWorldMins = newMins;
	flippedClipboard.m_sourceWorldMaxs = newMaxs;

	m_clipboard = flippedClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::RotateClipboard(int degrees)
{
	int rotationDegrees = degrees;
	if (rotationDegrees < 0)
	{
		rotationDegrees += 360;
	}
	if (rotationDegrees != 90 && rotationDegrees != 180 && rotationDegrees != 270)
	{
		g_engine->m_console->AddLine("ClipboardManager: Cannot rotate by non-multiples of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}

	BlockSelection originalClipboard = m_clipboard;
	BlockSelection rotatedClipboard = originalClipboard;

	IntVec3 oldDimensions = originalClipboard.m_dimensions;
	IntVec3 newDimensions = oldDimensions;

	if (rotationDegrees == 90 || rotationDegrees == 270)
	{
		newDimensions.x = oldDimensions.y;
		newDimensions.y = oldDimensions.x;
	}

	rotatedClipboard.m_dimensions = newDimensions;
	rotatedClipboard.m_blockProperties.clear();
	rotatedClipboard.m_blockProperties.resize(newDimensions.x * newDimensions.y * newDimensions.z);

	// Rotate block contents
	for (int z = 0; z < oldDimensions.z; z++)
	{
		for (int y = 0; y < oldDimensions.y; y++)
		{
			for (int x = 0; x < oldDimensions.x; x++)
			{
				int sourceIndex = x + (oldDimensions.x * y) + (oldDimensions.x * oldDimensions.y * z);
				int destinationX = x;
				int destinationY = y;

				if (rotationDegrees == 90)
				{
					destinationX = oldDimensions.y - 1 - y;
					destinationY = x;
				}
				else if (rotationDegrees == 180)
				{
					destinationX = oldDimensions.x - 1 - x;
					destinationY = oldDimensions.y - 1 - y;
				}
				else if (rotationDegrees == 270)
				{
					destinationX = y;
					destinationY = oldDimensions.x - 1 - x;
				}

				int destinationIndex = destinationX + (newDimensions.x * destinationY) + (newDimensions.x * newDimensions.y * z);
				rotatedClipboard.m_blockProperties[destinationIndex] = originalClipboard.m_blockProperties[sourceIndex];
			}
		}
	}

	// Rotate clipboard position around the player's copy origin.
	IntVec3 oldOffset = originalClipboard.m_sourceWorldMins - m_copyPlayerOrigin;
	IntVec3 newOffset = oldOffset;

	if (rotationDegrees == 270)
	{
		newOffset.x = -(oldOffset.y + oldDimensions.y - 1);
		newOffset.y = oldOffset.x;
	}
	else if (rotationDegrees == 180)
	{
		newOffset.x = -(oldOffset.x + oldDimensions.x - 1);
		newOffset.y = -(oldOffset.y + oldDimensions.y - 1);
	}
	else if (rotationDegrees == 90)
	{
		newOffset.x = oldOffset.y;
		newOffset.y = -(oldOffset.x + oldDimensions.x - 1);
	}

	IntVec3 newMins = m_copyPlayerOrigin + newOffset;
	IntVec3 newMaxs = IntVec3(newMins.x + newDimensions.x - 1, newMins.y + newDimensions.y - 1, newMins.z + newDimensions.z - 1);

	rotatedClipboard.m_sourceWorldMins = newMins;
	rotatedClipboard.m_sourceWorldMaxs = newMaxs;

	m_clipboard = rotatedClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetClipboard(BlockSelection const& blockSelectionClipboard)
{
	m_clipboard = blockSelectionClipboard;
	m_hasClipboard = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_cut(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	g_clipboardManager->OnCommand_cut();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_copy(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	g_clipboardManager->OnCommand_copy();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_clearclipboard(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}
	g_clipboardManager->OnCommand_clearclipboard();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_paste(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_clipboardManager->m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System does not exist", DevConsole::COLOR_ERROR);
		return true;
	}
	if (!g_clipboardManager->m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	Player* player = g_clipboardManager->m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	IntVec3 pastePlayerPosition;
	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		pastePlayerPosition = Chunk::GetGlobalCoords(player->m_position);

	}
	else if (args.HasKey("x") && args.HasKey("y") && args.HasKey("z"))
	{
		int x = args.GetValue("x", 0);
		int y = args.GetValue("y", 0);
		int z = args.GetValue("z", 0);

		pastePlayerPosition = IntVec3(x, y, z);
	}
	else
	{
		g_engine->m_console->AddLine("ERROR: Either xyz values must be set as parameters or omitted", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: paste", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: paste x=12 y=10 z=5", DevConsole::COLOR_ERROR);
		return true;
	}

	g_clipboardManager->OnCommand_paste(pastePlayerPosition);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_move(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		g_engine->m_console->AddLine("Selection did not move, specify which direction the selection should move to", DevConsole::COLOR_ERROR);
		return true;
	}

	int x = args.GetValue("x", 0);
	int y = args.GetValue("y", 0);
	int z = args.GetValue("z", 0);

	if (x == 0 && y == 0 && z == 0)
	{
		g_engine->m_console->AddLine("Selection did not move, specify which direction the selection should move to", DevConsole::COLOR_ERROR);
		return true;
	}

	g_clipboardManager->OnCommand_move(IntVec3(x, y, z));
	return true;
}