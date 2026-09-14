#include "Game/SelectionEditor.hpp"

#include "Game/Player.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/Engine.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor::SelectionEditor(EditorSystem* owner)
	: m_owner(owner)
{
	InitializeSelectionEditorCamera();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SelectionEditor::~SelectionEditor()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::InitializeSelectionEditorCamera()
{
	Player* player = m_owner->m_game->m_player;
	if (player)
	{
		m_selectionEditorFov = player->m_fov;
		m_selectionEditorZNear = player->m_zNear;
		m_selectionEditorZFar = player->m_zFar;

		m_camera.SetPerspectiveView(1.f, m_selectionEditorFov, m_selectionEditorZNear, m_selectionEditorZFar);

		Vec3 iBasis(1.f, 0.f, 0.f);
		Vec3 jBasis(0.f, 1.f, 0.f);
		Vec3 kBasis(0.f, 0.f, 1.f);
		Vec3 tBasis(0.f, 0.f, 0.f);

		Mat44 cameraToRender;
		cameraToRender.SetIJKT3D(kBasis, -iBasis, jBasis, tBasis);

		m_camera.SetCameraToRenderTransform(cameraToRender);
		m_camera.SetPositionAndOrientation(Vec3(-10.f, -10.f, 10.f), EulerAngles(45.f, 30.f, 0.f));
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Render() const
{
	if (!m_hasSelection)	return;
	std::vector<Vertex> verts;

	AddVertsForAABB3D(verts, AABB3::ZERO_TO_ONE,Rgba8::MAGENTA);

	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->DrawVertexArray((int)verts.size(),verts.data());
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelection(BlockSelection const& blockSelection)
{
	m_blockSelection = blockSelection;
	m_hasSelection = true;
	m_isMeshDirty = true;


}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::ClearSelection()
{
	m_blockSelection.m_blockIDs.clear();
	m_blockSelection.m_dimensions = IntVec3::ZERO;

	m_hasSelection = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::HasSelection() const
{
	return m_hasSelection;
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelectionEditorViewport(AABB2 const& viewport)
{
	m_camera.SetViewport(viewport);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Camera& SelectionEditor::GetCamera()
{
	return m_camera;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
Camera const& SelectionEditor::GetCamera() const
{
	return m_camera;
}