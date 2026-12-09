#pragma once

#include "Game/BrushSystem.hpp"
#include "Game/ClipboardManager.hpp"
#include "Game/Game.hpp"
#include "Game/HistoryManager.hpp"
#include "Game/ImGUISystem.hpp"
#include "Game/SelectionEditor.hpp"
#include "Game/SelectionManager.hpp"
#include "Game/SchematicManager.hpp"

class BrushSystem;
class ClipboardManager;
class Game;
class HistoryManager;
class ImGuiSystem;
class Player;
class SchematicManager;
class SelectionManager;
class World;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class EditorSystem
{
public:
	EditorSystem() = default;
	EditorSystem(Game* game, ImGUISystem* imGuiSystem);
	~EditorSystem();

	void SubscribeEvents();
	void UnsubscribeEvents();

	void Update(float deltaSeconds);
	void Update_SynchronizeSelectionEditor();
	void Render() const;

	// Universal Helper Functions 
	std::vector<Block> GetAllBlocksFromString(std::string const& rawBlocksText);

public:
	// Reference Variables
	Game*				m_game						= nullptr;
	ImGUISystem*		m_imGuiSystem				= nullptr;

	// Ownership Variables
	BrushSystem*		m_brushSystem				= nullptr;
	SelectionManager*	m_selectionManager			= nullptr;
	SelectionEditor*	m_selectionEditor			= nullptr;
	ClipboardManager*	m_clipboardManager			= nullptr;
	HistoryManager*		m_historyManager			= nullptr;
	SchematicManager*	m_schematicManager			= nullptr;

private:
	unsigned int		m_selectionEditorRevision	= 0;
};
