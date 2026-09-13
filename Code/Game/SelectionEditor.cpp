#include "Game/SelectionEditor.hpp"

#include "Engine/Core/EngineCommon.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor::SelectionEditor(EditorSystem* owner)
	: m_owner(owner)
{

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor::~SelectionEditor()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Render() const
{

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelection(BlockSelection const& blockSelection)
{
	m_blockSelection = blockSelection;
	m_hasSelection = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::ClearSelection()
{
	m_blockSelection.m_blockIDs.clear();
	m_blockSelection.m_dimensions = IntVec3::ZERO;

	m_hasSelection = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection const& SelectionEditor::GetSelection() const
{
	return m_blockSelection;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection& SelectionEditor::GetSelection()
{
	return m_blockSelection;
}