#pragma once

#include "Game/Game.hpp"
#include "Game/SelectionEditor.hpp"
#include "Game/SelectionManager.hpp"
#include "Game/ImGuiSystem.hpp"

class Game;
class ImGuiSystem;
class Player;
class SelectionEditor;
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

	void Update(float deltaSeconds);
	void Render() const;

	void PrintBars();

public:
	// Reference Variables
	Game* m_game = nullptr;
	ImGUISystem* m_imGuiSystem = nullptr;

	// Ownership Variables
	SelectionManager* m_selectionManager = nullptr;
	SelectionEditor* m_selectionEditor = nullptr;
};