#pragma once

#include "Game/BlockSelection.hpp"

#include "Engine/Math/AABB2.hpp"
#include "Engine/Renderer/Camera.hpp"

class EditorSystem;

//--------------------------------------------------------------------------------------------------------------------------------------------------
class SelectionEditor
{
public:
	SelectionEditor() = default;
	SelectionEditor(EditorSystem* owner);
	~SelectionEditor();

	void Update(float deltaSeconds);
	void Render() const;

	void SetSelection(BlockSelection const& blockSelection);
	void ClearSelection();

	bool HasSelection() const;

	BlockSelection const& GetSelection() const;
	BlockSelection& GetSelection();

	void SetViewport(AABB2 const& viewport);

private:
	EditorSystem* m_owner = nullptr;

	BlockSelection m_blockSelection;
	bool m_hasSelection = false;

	Camera m_camera;
};