#include "Game/ClipboardManager.hpp"

#include "Game/EditorSystem.hpp"
#include "Game/BlockRenderingUtils.hpp"
#include "Engine/Core/DevConsole.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/StringUtils.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager* g_clipboardManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager::ClipboardManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_clipboardManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager::~ClipboardManager()
{
	UnsubscribeEvents();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("rotate", Command_rotate);
	g_engine->m_events->SubscribeEventCallbackFunction("flip", Command_flip);
	g_engine->m_events->SubscribeEventCallbackFunction("cut", Command_cut);
	g_engine->m_events->SubscribeEventCallbackFunction("copy", Command_copy);
	g_engine->m_events->SubscribeEventCallbackFunction("paste", Command_paste);
	g_engine->m_events->SubscribeEventCallbackFunction("clearclipboard", Command_clearclipboard);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::Render() const
{
	if (!m_hasClipboard)												return;
	if (!m_canShowPreview)												return;
	if (!m_owner)														return;
	if (!m_owner->m_game)												return;

	World* world = m_owner->m_game->m_world;
	if (!world)															return;

	BrushSystem* brushSystem = m_owner->m_brushSystem;
	if (brushSystem && brushSystem->IsEnabled())						return;

	Player* player = m_owner->m_game->m_player;
	if (!player)														return;

	IntVec3 dimensions = m_clipboard.m_dimensions;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)	return;

	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (m_clipboard.m_blockProperties.size() != expectedCount)			return;

	IntVec3 pasteOrigin = Chunk::GetGlobalCoords(player->m_position);
	IntVec3 pasteMins = pasteOrigin + (m_clipboard.m_sourceWorldMins - m_copyPlayerOrigin);
	std::vector<BlockHistoryChange> changes;
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int index = x + dimensions.x * (y + dimensions.y * z);
				BlockState const& state = m_clipboard.m_blockProperties[index];
				if (state.m_blockID == AIR)								continue;

				BlockHistoryChange change;
				change.m_globalCoords = pasteMins + IntVec3(x, y, z);
				
				// An unavailable destination has no reliable change classification.
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					change.m_beforeChange = state;
				}
				change.m_afterChange = state;
				changes.push_back(change);
			}
		}
	}
	BlockRenderingUtils::RenderBlockPreview(world, changes, MAX_PREVIEW_BLOCKS);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_cut()
{
	if (!m_owner)						return;

	if (!m_owner->m_game)				return;

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (!selectionManager)				return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)				return;

	Player* player = m_owner->m_game->m_player;
	if (!player)						return;

	World* world = m_owner->m_game->m_world;
	if (!world)							return;

	selectionManager->ExtractSelection();
	BlockSelection const* blockSelection = selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to cut", DevConsole::COLOR_ERROR);
		return;
	}

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "cut";
	IntVec3 dimensions = blockSelection->m_dimensions;
	BlockState airState;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				BlockHistoryChange change;
				change.m_globalCoords = blockSelection->m_sourceWorldMins + IntVec3(x, y, z);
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

	if (!transaction.m_blockHistoryChanges.empty() && !historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Cut transaction failed", DevConsole::COLOR_ERROR);
		return;
	}

	// Clipboard history is intentionally not part of this world-block undo phase.
	SetClipboard(*blockSelection, Chunk::GetGlobalCoords(player->m_position));
	selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine("Selection cut to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_copy()
{
	// Copy Selection
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (!selectionManager)				return;

	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	selectionManager->ExtractSelection();
	BlockSelection const* blockSelection = selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to copy", DevConsole::COLOR_ERROR);
		return;
	}

	SetClipboard(*blockSelection, Chunk::GetGlobalCoords(player->m_position));

	g_engine->m_console->AddLine("Selection copied to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_clearclipboard()
{
	m_hasClipboard = false;
	m_canShowPreview = false;
	m_copyPlayerOrigin = IntVec3::ZERO;
	m_clipboard = BlockSelection();
	m_clipboardBiomes.clear();

	g_engine->m_console->AddLine("Clipboard cleared", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_paste(IntVec3 const& pastePlayerOrigin)
{
	if (!m_hasClipboard)			return;
	if (!m_owner)					return;

	if (!m_owner->m_game)			return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)			return;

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

	if (!m_clipboardBiomes.empty())
	{
		if (m_clipboardBiomes.size() != (size_t)dimensions.x * (size_t)dimensions.y) return;
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				BiomeHistoryChange change;
				change.m_globalCoords = pasteMins + IntVec3(x, y, 0);
				Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(change.m_globalCoords));
				TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(change.m_globalCoords) : nullptr;
				if (!column)
				{
					g_engine->m_console->AddLine("ERROR: Paste failed: destination biome unavailable", DevConsole::COLOR_ERROR);
					return;
				}
				change.m_beforeChange = column->m_biomeType;
				change.m_afterChange = m_clipboardBiomes[x + dimensions.x * y];
				if (change.m_beforeChange != change.m_afterChange) transaction.m_biomeHistoryChanges.push_back(change);
			}
		}
	}

	if (transaction.m_blockHistoryChanges.empty() && transaction.m_biomeHistoryChanges.empty())
	{
		g_engine->m_console->AddLine("Paste made no block or biome changes", DevConsole::COLOR_INFO_MINOR);
		return;
	}
	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Paste transaction failed", DevConsole::COLOR_ERROR);
		return;
	}
	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (selectionManager) selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine(Stringf("Selection pasted at x=%i, y=%i, z=%i", pastePlayerOrigin.x, pastePlayerOrigin.y, pastePlayerOrigin.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::HasClipboard() const
{
	return m_hasClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection const& ClipboardManager::GetClipboard() const
{
	return m_clipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::FlipClipboard(char flipDirection)
{
	if (!m_hasClipboard) return;
	if (flipDirection != 'x' && flipDirection != 'y' && flipDirection != 'z') return;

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

	if (m_clipboardBiomes.size() == (size_t)dimensions.x * (size_t)dimensions.y)
	{
		std::vector<BiomeType> biomes = m_clipboardBiomes;
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int sourceX = flipDirection == 'x' ? dimensions.x - 1 - x : x;
				int sourceY = flipDirection == 'y' ? dimensions.y - 1 - y : y;
				m_clipboardBiomes[x + dimensions.x * y] = biomes[sourceX + dimensions.x * sourceY];
			}
		}
	}
	m_clipboard = flippedClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::RotateClipboard(int degrees)
{
	if (!m_hasClipboard) return;
	if (degrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}
	int rotationDegrees = ((degrees % 360) + 360) % 360;
	if (rotationDegrees == 0) return;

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
					destinationX = y;
					destinationY = oldDimensions.x - 1 - x;
				}
				else if (rotationDegrees == 180)
				{
					destinationX = oldDimensions.x - 1 - x;
					destinationY = oldDimensions.y - 1 - y;
				}
				else if (rotationDegrees == 270)
				{
					destinationX = oldDimensions.y - 1 - y;
					destinationY = x;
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

	if (m_clipboardBiomes.size() == (size_t)oldDimensions.x * (size_t)oldDimensions.y)
	{
		std::vector<BiomeType> biomes = m_clipboardBiomes;
		for (int y = 0; y < oldDimensions.y; y++)
		{
			for (int x = 0; x < oldDimensions.x; x++)
			{
				int destinationX = x;
				int destinationY = y;
				if (rotationDegrees == 90)
				{
					destinationX = y;
					destinationY = oldDimensions.x - 1 - x;
				}
				else if (rotationDegrees == 180)
				{
					destinationX = oldDimensions.x - 1 - x;
					destinationY = oldDimensions.y - 1 - y;
				}
				else if (rotationDegrees == 270)
				{
					destinationX = oldDimensions.y - 1 - y;
					destinationY = x;
				}
				m_clipboardBiomes[destinationX + newDimensions.x * destinationY] = biomes[x + oldDimensions.x * y];
			}
		}
	}
	m_clipboard = rotatedClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::MoveClipboard(IntVec3 const& moveOffset)
{
	if (!m_hasClipboard)				return;
	if (moveOffset == IntVec3::ZERO)	return;
	m_clipboard.m_sourceWorldMins = m_clipboard.m_sourceWorldMins + moveOffset;
	m_clipboard.m_sourceWorldMaxs = m_clipboard.m_sourceWorldMaxs + moveOffset;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetClipboard(BlockSelection const& blockSelectionClipboard)
{
	IntVec3 origin = blockSelectionClipboard.m_sourceWorldMins;
	if (m_owner && m_owner->m_game && m_owner->m_game->m_player)
	{
		origin = Chunk::GetGlobalCoords(m_owner->m_game->m_player->m_position);
	}
	SetClipboard(blockSelectionClipboard, origin);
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
void ClipboardManager::OnCommand_flip(EventArgs& args)
{
	if (!HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Copy a selection before using flip", DevConsole::COLOR_ERROR);
		return;
	}
	char direction = args.GetValue("flip", ' ');
	if (direction != 'x' && direction != 'y' && direction != 'z')
	{
		g_engine->m_console->AddLine("Usage: flip flip=x (or y, z)", DevConsole::COLOR_ERROR);
		return;
	}
	FlipClipboard(direction);
	g_engine->m_console->AddLine(Stringf("Flipped clipboard on the %c axis", direction), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_rotate(EventArgs& args)
{
	if (!HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Copy a selection before using rotate", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("rotate"))
	{
		g_engine->m_console->AddLine("Usage: rotate rotate=90", DevConsole::COLOR_ERROR);
		return;
	}
	int degrees = args.GetValue("rotate", 0);
	if (degrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}
	RotateClipboard(degrees);
	g_engine->m_console->AddLine(Stringf("Rotated clipboard %i degrees clockwise", degrees), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_flip(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	g_clipboardManager->OnCommand_flip(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_rotate(EventArgs& args)
{
	UNUSED(args);
	if (!g_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	g_clipboardManager->OnCommand_rotate(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetClipboard(BlockSelection const& selection, IntVec3 const& copyOrigin)
{
	IntVec3 dimensions = selection.m_dimensions;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)						return;
	size_t count = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (selection.m_blockProperties.size() != count) return;
	std::vector<BiomeType> biomes;
	if (m_owner && m_owner->m_game && m_owner->m_game->m_world)
	{
		World* world = m_owner->m_game->m_world;
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 coords = selection.m_sourceWorldMins + IntVec3(x, y, 0);
				Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(coords));
				TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(coords) : nullptr;
				if (column) biomes.push_back(column->m_biomeType);
			}
		}
	}
	if (biomes.size() != (size_t)dimensions.x * (size_t)dimensions.y) biomes.clear();
	m_clipboardBiomes.swap(biomes);
	m_clipboard = selection;
	m_copyPlayerOrigin = copyOrigin;
	m_hasClipboard = true;
	m_canShowPreview = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("rotate", Command_rotate);

	g_engine->m_events->UnSubscribeEventCallbackFunction("flip", Command_flip);

	g_engine->m_events->UnSubscribeEventCallbackFunction("cut", Command_cut);
	g_engine->m_events->UnSubscribeEventCallbackFunction("copy", Command_copy);
	g_engine->m_events->UnSubscribeEventCallbackFunction("paste", Command_paste);
	g_engine->m_events->UnSubscribeEventCallbackFunction("clearclipboard", Command_clearclipboard);
}
//-------------------------------------------------------------------------
IntVec3 const& ClipboardManager::GetCopyOrigin() const
{
	return m_copyPlayerOrigin;
}

//-------------------------------------------------------------------------
std::vector<BiomeType> const& ClipboardManager::GetClipboardBiomes() const
{
	return m_clipboardBiomes;
}

//-------------------------------------------------------------------------
bool ClipboardManager::TrySetClipboardBiomes(std::vector<BiomeType> const& biomes)
{
	if (!m_hasClipboard)																								return false;
	if (!biomes.empty() && biomes.size() != (size_t)m_clipboard.m_dimensions.x * (size_t)m_clipboard.m_dimensions.y)	return false;
	for (BiomeType biome : biomes)
	{
		if ((int)biome < 0 || (int)biome >= (int)BiomeType::NUM_BIOME_TYPES)											return false;
	}
	m_clipboardBiomes = biomes;
	return true;
}