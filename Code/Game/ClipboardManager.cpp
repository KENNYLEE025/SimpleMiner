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

	SubscribeEvents();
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
				world->SetBlockAtGlobalCoords(worldCoords, AIR);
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

				BlockID blockID = m_clipboard.m_blockProperties[index].m_blockID;
				IntVec3 worldCoords = pasteMinPosition + localCoords;

				world->SetBlockAtGlobalCoords(worldCoords, blockID);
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

	BlockSelection selectionToMove = *blockSelection;
	IntVec3 dimensions = selectionToMove.m_dimensions;
	IntVec3 sourceMins = selectionToMove.m_sourceWorldMins;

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

	IntVec3 destinationMins = sourceMins + moveOffsetCoords;
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 localCoords = IntVec3(x, y, z);
				int blockIndex = x + dimensions.x * y + dimensions.x * dimensions.y * z;
				BlockID blockID = selectionToMove.m_blockProperties[blockIndex].m_blockID;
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