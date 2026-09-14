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

	void InitializeSelectionEditorCamera();

	void Update(float deltaSeconds);
	void Render() const;

	void SetSelection(BlockSelection const& blockSelection);
	void ClearSelection();

	bool HasSelection() const;

	BlockSelection const& GetSelection() const;
	BlockSelection& GetSelection();

	void SetSelectionEditorViewport(AABB2 const& viewport);

	Camera& GetCamera();
	Camera const& GetCamera() const;

private:
	EditorSystem* m_owner = nullptr;

	BlockSelection m_blockSelection;
	bool m_hasSelection = false;

	Camera m_camera;

	// Default selection editor's camera's perspective view (should be the same as Player)
	float m_selectionEditorFov		= 60.f;
	float m_selectionEditorZNear	= 0.1f;
	float m_selectionEditorZFar		= 1000.f;

	// Selection Editor Mesh Rendering Variables
	std::vector<VertexPCUTBN> m_vertexes;
	std::vector<unsigned int> m_indexes;
	
	bool m_isMeshDirty = true;
};