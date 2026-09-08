#pragma once

#include "Game/Game.hpp"
#include "Game/SelectionManager.hpp"

class Game;
class World;
class Player;
class SelectionManager;

class EditorSystem
{
public:
	EditorSystem() = default;
	EditorSystem(Game* game);
	~EditorSystem();

	void SubscribeEvents();

	void Update(float deltaSeconds);
	void Render() const;

	void PrintBars();

public:
	// Reference Variables
	Game* m_game = nullptr;

	// Ownership Variables
	SelectionManager* m_selectionManager = nullptr;
};