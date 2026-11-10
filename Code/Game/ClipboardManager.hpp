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
	void UnsubscribeEvents();

	void Update(float deltaSeconds);
	void Render() const;

	// Clipboard Helper Functions
	bool						HasClipboard() const;
	void						SetClipboard(BlockSelection const& blockSelectionClipboard);
	BlockSelection const&		GetClipboard() const;
	void						SetClipboard(BlockSelection const& selection, IntVec3 const& copyOrigin);
	void						FlipClipboard(char flipDirection);

	void						RotateClipboard(int degrees);

	void						OnCommand_rotate(EventArgs& args);
	void						OnCommand_flip(EventArgs& args);
	void						OnCommand_cut();
	void						OnCommand_copy();
	void						OnCommand_clearclipboard();
	void						OnCommand_paste(IntVec3 const& pastePlayerOrigin);

public:
	static bool					Command_rotate(EventArgs& args);
	static bool					Command_flip(EventArgs& args);
	static bool					Command_cut(EventArgs& args);
	static bool					Command_copy(EventArgs& args);
	static bool					Command_clearclipboard(EventArgs& args);
	static bool					Command_paste(EventArgs& args);

public:
	EditorSystem* m_owner = nullptr;
	bool			m_canShowPreview = false;

private:
	BlockSelection m_clipboard;
	IntVec3 m_copyPlayerOrigin = IntVec3::ZERO;

	bool m_hasClipboard = false;
};