#include "Game/ClipboardManager.hpp"

#include "Game/EditorSystem.hpp"
#include "Engine/Core/DevConsole.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/StringUtils.hpp"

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
	if (!m_owner)	return;
	if (!m_owner->m_selectionEditor)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	BlockSelection const* blockSelection = m_owner->m_selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to cut", DevConsole::COLOR_ERROR);
		return;
	}

	m_clipboard = *blockSelection;
	m_copyPlayerOrigin = Chunk::GetGlobalCoords(player->m_position);
	m_hasClipboard = true;

	IntVec3 dimensions = blockSelection->m_dimensions;
	IntVec3 sourceWorldMins = blockSelection->m_sourceWorldMins;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords = IntVec3(x, y, z);
				IntVec3 worldCoords = sourceWorldMins + localCoords;
				
				BlockState airState;
				world->SetBlockState(worldCoords, airState);
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_copy()
{
	// Copy Selection
	if (!m_owner)	return;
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
	if (!m_hasClipboard)	return;
	if (!m_owner)			return;
	if (!m_owner->m_game)	return;

	World* world = m_owner->m_game->m_world;
	if (!world)				return;

	IntVec3 selectionOffset = m_clipboard.m_sourceWorldMins - m_copyPlayerOrigin;
	IntVec3 pasteMinPosition = pastePlayerOrigin + selectionOffset;
	IntVec3 dimensions = m_clipboard.m_dimensions;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords = IntVec3(x, y, z);
				int index = x + dimensions.x * y + dimensions.x * dimensions.y * z;

				BlockState const& blockState = m_clipboard.m_blockProperties[index];
				IntVec3 worldCoords = pasteMinPosition + localCoords;
				world->SetBlockState(worldCoords, blockState);
			}
		}
	}
	g_engine->m_console->AddLine(Stringf("Selection pasted at x=%i,x y=%i, z=%i", pastePlayerOrigin.x, pastePlayerOrigin.y, pastePlayerOrigin.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_move(IntVec3 const& moveOffsetCoords)
{
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;
	if (!m_owner->m_selectionManager)	return;

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	BlockSelection const* blockSelection = m_owner->m_selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to move", DevConsole::COLOR_ERROR);
		return;
	}

	// Get a snapshot of the selection before modifying the world
	BlockSelection selectionToMove = *blockSelection;
	IntVec3 dimensions = selectionToMove.m_dimensions;
	IntVec3 sourceMins = selectionToMove.m_sourceWorldMins;

	// Set to air
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords = IntVec3(x, y, z);
				IntVec3 sourceWorldCoords = sourceMins + localCoords;

				world->SetBlockAtGlobalCoords(sourceWorldCoords, AIR);
			}
		}
	}

	// Calculate and place the saved selection at the new location
	IntVec3 destinationMins = sourceMins + moveOffsetCoords;
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords = IntVec3(x, y, z);
				int blockIndex = x + dimensions.x * y + dimensions.x * dimensions.y * z;
				BlockID blockID = (BlockID)selectionToMove.m_blockProperties[blockIndex].m_blockID;
				IntVec3 destinationWorldCoords = destinationMins + localCoords;
				world->SetBlockAtGlobalCoords(destinationWorldCoords, blockID);
			}
		}
	}

	g_engine->m_console->AddLine(Stringf("Selection moved to x=%i, y=%i, z=%i", moveOffsetCoords.x, moveOffsetCoords.y, moveOffsetCoords.z), DevConsole::COLOR_INFO_MINOR);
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
	if (!m_hasClipboard)
	{
		return;
	}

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