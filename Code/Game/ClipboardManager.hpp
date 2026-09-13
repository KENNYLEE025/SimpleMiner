#pragma once

#include "Game/Block.hpp"
#include "Engine/Core/EventSystem.hpp"

class EditorSystem;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class ClipboardManager
{
public: 
	ClipboardManager() = default;
	ClipboardManager(EditorSystem* owner);
	~ClipboardManager();

	void SubscribeEvents();

	void Update(float deltaSeconds);
	void Render() const;

	void OnCommand_copy();
	void OnCommand_clearclipboard();

public:
	static bool Command_copy(EventArgs& args);
	static bool Command_clearclipboard(EventArgs& args);

public:
	std::vector<Block*> m_blocksInClipboard;
};