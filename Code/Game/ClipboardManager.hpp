#pragma once

#include "Game/BlockSelection.hpp"
#include "Engine/Core/EventSystem.hpp"

class EditorSystem;

struct IntVec3;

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

	void OnCommand_cut();
	void OnCommand_copy();
	void OnCommand_clearclipboard();
	void OnCommand_paste(IntVec3 const& pastePlayerOrigin);
	void OnCommand_move(IntVec3 const& moveOffsetCoords);

	bool HasClipboard() const;

public:
	static bool Command_cut(EventArgs& args);
	static bool Command_copy(EventArgs& args);
	static bool Command_clearclipboard(EventArgs& args);
	static bool Command_paste(EventArgs& args);
	static bool Command_move(EventArgs& args);

public:
	EditorSystem* m_owner = nullptr;

private:
	BlockSelection m_clipboard;
	IntVec3 m_copyPlayerOrigin = IntVec3::ZERO;

	bool m_hasClipboard = false;
};