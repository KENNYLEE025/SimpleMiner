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
	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}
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

	if (!m_hasSelection)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)	return;
	if (m_owner->m_game->m_mainViewportSpace == VIEWPORT_LOCAL)
	{
		if (player->m_spectatorMode == FREECAM_XYZ)
		{
			Update_PlayerCameraMovementInputXYZ(deltaSeconds);
		}
		else if (player->m_spectatorMode == FREECAM_XY)
		{
			Update_PlayerCameraMovementInputXY(deltaSeconds);
		}

		Update_PlayerRotation();
	}

	m_camera.SetPositionAndOrientation(m_position, m_orientation);

	if (m_isMeshDirty)
	{
		RebuildUserSelectionMesh();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::Render() const
{
	if (!m_hasSelection)	return;
	if (!m_vertexBuffer || !m_indexBuffer || m_indexCount == 0)	return;
	if (!m_owner)		return;

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	g_engine->m_renderer->BindTexture(world->m_texture);
	g_engine->m_renderer->DrawIndexedVertexBuffer(m_vertexBuffer, m_indexBuffer, m_indexCount);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::SetSelection(BlockSelection const& blockSelection)
{
	m_blockSelection = blockSelection;
	m_hasSelection = true;
	m_isMeshDirty = true;

	// TODO: Frame Camera to User Selection
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::ClearSelection()
{
	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}

	m_indexCount = 0;

	m_blockSelection = BlockSelection();

	m_vertexes.clear();
	m_indexes.clear();

	m_hasSelection = false;
	m_isMeshDirty = false;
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
Vec3 SelectionEditor::GetUserSelectionCameraPosition() const
{
	return m_position;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
EulerAngles SelectionEditor::GetUserSelectionCameraOrientation() const
{
	return m_orientation;
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_PlayerCameraMovementInputXY(float deltaSeconds)
{
	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;

	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUp = 0.f;

	if (g_engine->m_input->IsKeyDown('W'))				moveForward += 1.f;
	if (g_engine->m_input->IsKeyDown('S'))				moveForward -= 1.f;
	if (g_engine->m_input->IsKeyDown('D'))				moveRight += 1.f;
	if (g_engine->m_input->IsKeyDown('A'))				moveRight -= 1.f;
	if (g_engine->m_input->IsKeyDown('Q'))				moveUp += 1.f;
	if (g_engine->m_input->IsKeyDown('E'))				moveUp -= 1.f;

	float yawDegrees = m_orientation.m_yawDegrees;
	Vec3 forwardXY = Vec3(CosDegrees(yawDegrees), SinDegrees(yawDegrees), 0.f);
	Vec3 leftXY = Vec3(-SinDegrees(yawDegrees), CosDegrees(yawDegrees), 0.f);
	Vec3 rightXY = -leftXY;

	Vec3 velocity = (forwardXY * moveForward + rightXY * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * moveUp * movementSpeed;

	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_PlayerCameraMovementInputXYZ(float deltaSeconds)
{
	float moveForward = 0.f;
	float moveRight = 0.f;
	float moveUpWorld = 0.f;

	float movementSpeed = IsSpeedActivated() ? SPEED_FACTOR : 1.f;
	if (g_engine->m_input->IsKeyDown('W'))	moveForward += 1.f;
	if (g_engine->m_input->IsKeyDown('S'))	moveForward -= 1.f;
	if (g_engine->m_input->IsKeyDown('D'))	moveRight += 1.f;
	if (g_engine->m_input->IsKeyDown('A'))	moveRight -= 1.f;
	if (g_engine->m_input->IsKeyDown('Q'))	moveUpWorld += 1.f;
	if (g_engine->m_input->IsKeyDown('E'))	moveUpWorld -= 1.f;

	Mat44 orientation = m_orientation.GetAsMatrix_IFwd_JLeft_KUp();
	Vec3 forward = orientation.GetIBasis3D();
	Vec3 left = orientation.GetJBasis3D();
	Vec3 right = -left;

	Vec3 velocity = (forward * moveForward + right * moveRight) * movementSpeed;
	velocity += Vec3(0.f, 0.f, 1.f) * (moveUpWorld * movementSpeed);
	m_position += velocity * deltaSeconds;
}

//-------------------------------------------------------------------------
void SelectionEditor::Update_PlayerRotation()
{
	Vec2 mouseDelta = g_engine->m_input->GetCursorClientDelta();
	m_orientation.m_yawDegrees -= mouseDelta.x * MOUSE_DEGREES_PER_DELTA;
	m_orientation.m_pitchDegrees += mouseDelta.y * MOUSE_DEGREES_PER_DELTA;

	m_orientation.m_pitchDegrees = GetClamped(m_orientation.m_pitchDegrees, MIN_PITCH_DEGREES, MAX_PITCH_DEGREES);

	while (m_orientation.m_yawDegrees >= 360.f)
	{
		m_orientation.m_yawDegrees -= 360.f;
	}
	while (m_orientation.m_yawDegrees <= -360.f)
	{
		m_orientation.m_yawDegrees += 360.f;
	}
}

//-------------------------------------------------------------------------
bool SelectionEditor::IsSpeedActivated() const
{
	return g_engine->m_input->IsKeyDown(KEYCODE_LSHIFT);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
int SelectionEditor::GetIndexFromLocalCoords(IntVec3 const localCoords) const
{
	IntVec3 dimensions = m_blockSelection.m_dimensions;
	int index = localCoords.x + (dimensions.x * localCoords.y) + (dimensions.x * dimensions.y * localCoords.z);
	return index;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SelectionEditor::AreLocalCoordsValid(IntVec3 const& localCoords) const
{
	IntVec3 dimensions = m_blockSelection.m_dimensions;
	if (localCoords.x < 0 || localCoords.y < 0 || localCoords.z < 0)	return false;
	if (localCoords.x >= dimensions.x || localCoords.y >= dimensions.y || localCoords.z >= dimensions.z)	return false;

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockID SelectionEditor::GetBlockIDAtLocalCoords(IntVec3 const& localCoords) const
{
	if (!AreLocalCoordsValid(localCoords))	return AIR;

	int blockIndex = GetIndexFromLocalCoords(localCoords);

	if (blockIndex < 0 || blockIndex >= (int)m_blockSelection.m_blockIDs.size())
	{
		return AIR;
	}
	return m_blockSelection.m_blockIDs[blockIndex];
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::RebuildUserSelectionMesh()
{
	m_vertexes.clear();
	m_indexes.clear();

	if (!m_owner)		return;
	if (!m_owner->m_game)	return;

	World* world = m_owner->m_game->m_world;
	if (!world)		return;

	SpriteSheet* spriteSheet = world->m_spriteSheet;
	if (!spriteSheet)	return;

	int spriteSheetDimensionsX = spriteSheet->GetSpritesPerRow();
	int spriteSheetDimensionsY = spriteSheet->GetSpritesPerColumn();

	IntVec3 dimensions = m_blockSelection.m_dimensions;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 currentLocalCoords = IntVec3(x, y, z);
				BlockID blockID = GetBlockIDAtLocalCoords(currentLocalCoords);
				if (blockID == AIR)		continue;

				IntVec3 eastCoords = currentLocalCoords + IntVec3(1, 0, 0);
				IntVec3 westCoords = currentLocalCoords + IntVec3(-1, 0, 0);
				IntVec3 northCoords = currentLocalCoords + IntVec3(0, 1, 0);
				IntVec3 southCoords = currentLocalCoords + IntVec3(0, -1, 0);
				IntVec3 topCoords = currentLocalCoords + IntVec3(0, 0, 1);
				IntVec3 bottomCoords = currentLocalCoords + IntVec3(0, 0, -1);

				bool canAddEastSide = GetBlockIDAtLocalCoords(eastCoords) == AIR;
				bool canAddWestSide = GetBlockIDAtLocalCoords(westCoords) == AIR;
				bool canAddNorthSide = GetBlockIDAtLocalCoords(northCoords) == AIR;
				bool canAddSouthSide = GetBlockIDAtLocalCoords(southCoords) == AIR;
				bool canAddTopSide = GetBlockIDAtLocalCoords(topCoords) == AIR;
				bool canAddBottomSide = GetBlockIDAtLocalCoords(bottomCoords) == AIR;

				Vec3 blockMins = Vec3((float)currentLocalCoords.x, (float)currentLocalCoords.y, (float)currentLocalCoords.z);
				Vec3 blockMaxs = Vec3(blockMins + Vec3(1.f, 1.f, 1.f));
				AABB3 blockBounds(blockMins, blockMaxs);

				BlockDefinition* blockDefinition = BlockDefinition::GetByID((int)blockID);
				if (!blockDefinition)	continue;

				AddBlockForSelectionMesh(blockBounds, *blockDefinition, spriteSheetDimensionsX, spriteSheetDimensionsY, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide);
			}
		}
	}

	if (m_vertexBuffer)
	{
		delete m_vertexBuffer;
		m_vertexBuffer = nullptr;
	}

	if (m_indexBuffer)
	{
		delete m_indexBuffer;
		m_indexBuffer = nullptr;
	}

	m_indexCount = (unsigned int)m_indexes.size();

	unsigned int vertexBufferSize = sizeof(VertexPCUTBN) * (unsigned int)m_vertexes.size();
	if (vertexBufferSize > 0)
	{
		m_vertexBuffer = g_engine->m_renderer->CreateVertexBuffer(vertexBufferSize, sizeof(VertexPCUTBN), "Selection Editor Vertex Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_vertexes.data(), vertexBufferSize, m_vertexBuffer);
	}

	unsigned int indexBufferSize =sizeof(unsigned int) * (unsigned int)m_indexes.size();
	if (indexBufferSize > 0)
	{
		m_indexBuffer = g_engine->m_renderer->CreateIndexBuffer(indexBufferSize, "Selection Editor Index Buffer");
		g_engine->m_renderer->CopyCPUToGPU(m_indexes.data(), indexBufferSize, m_indexBuffer);
	}

	m_isMeshDirty = false;

	g_engine->m_console->AddLine(
		Stringf(
			"Selection Mesh: Blocks=%i Verts=%i Indices=%i",
			(int)m_blockSelection.m_blockIDs.size(),
			(int)m_vertexes.size(),
			(int)m_indexes.size()),
		DevConsole::COLOR_INFO_MAJOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::AddBlockForSelectionMesh(AABB3 const& blockBounds, BlockDefinition const& blockDefinition, int spriteSheetDimensionsX, int spriteSheetDimensionsY, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide)
{
	Vec2 topMins = Vec2((float)blockDefinition.m_topSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(blockDefinition.m_topSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 topMaxs = Vec2(((float)blockDefinition.m_topSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)((blockDefinition.m_topSpriteCoords.y + 1.f)) / (float)spriteSheetDimensionsY);

	Vec2 bottomMins = Vec2((float)blockDefinition.m_bottomSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(blockDefinition.m_bottomSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 bottomMaxs = Vec2(((float)blockDefinition.m_bottomSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)((blockDefinition.m_bottomSpriteCoords.y + 1.f)) / (float)spriteSheetDimensionsY);

	Vec2 westMins = Vec2((float)blockDefinition.m_westSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(blockDefinition.m_westSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 westMaxs = Vec2(((float)blockDefinition.m_westSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)((blockDefinition.m_westSpriteCoords.y + 1.f)) / (float)spriteSheetDimensionsY);

	Vec2 eastMins = Vec2((float)blockDefinition.m_eastSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(blockDefinition.m_eastSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 eastMaxs = Vec2(((float)blockDefinition.m_eastSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)((blockDefinition.m_eastSpriteCoords.y + 1.f)) / (float)spriteSheetDimensionsY);

	Vec2 northMins = Vec2((float)blockDefinition.m_northSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(blockDefinition.m_northSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 northMaxs = Vec2(((float)blockDefinition.m_northSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)((blockDefinition.m_northSpriteCoords.y + 1.f)) / (float)spriteSheetDimensionsY);

	Vec2 southMins = Vec2((float)blockDefinition.m_southSpriteCoords.x / (float)spriteSheetDimensionsX, (float)(blockDefinition.m_southSpriteCoords.y) / (float)spriteSheetDimensionsY);
	Vec2 southMaxs = Vec2(((float)blockDefinition.m_southSpriteCoords.x + 1) / (float)spriteSheetDimensionsX, (float)((blockDefinition.m_southSpriteCoords.y + 1.f)) / (float)spriteSheetDimensionsY);

	AABB2 topUVs	= AABB2(topMins, topMaxs);
	AABB2 bottomUVs	= AABB2(bottomMins, bottomMaxs);
	AABB2 westUVs	= AABB2(westMins, westMaxs);
	AABB2 eastUVs	= AABB2(eastMins, eastMaxs);
	AABB2 northUVs	= AABB2(northMins, northMaxs);
	AABB2 southUVs	= AABB2(southMins, southMaxs);

	AddSelectionBlockFaces(blockBounds, topUVs, bottomUVs, northUVs, southUVs, westUVs, eastUVs, canAddNorthSide, canAddEastSide, canAddSouthSide, canAddWestSide, canAddTopSide, canAddBottomSide);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SelectionEditor::AddSelectionBlockFaces(AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide)
{
	Vec3 A			= Vec3(block.m_mins.x, block.m_mins.y, block.m_mins.z);
	Vec3 B			= Vec3(block.m_mins.x, block.m_mins.y, block.m_maxs.z);
	Vec3 C			= Vec3(block.m_mins.x, block.m_maxs.y, block.m_mins.z);
	Vec3 D			= Vec3(block.m_mins.x, block.m_maxs.y, block.m_maxs.z);
	Vec3 E			= Vec3(block.m_maxs.x, block.m_mins.y, block.m_mins.z);
	Vec3 F			= Vec3(block.m_maxs.x, block.m_mins.y, block.m_maxs.z);
	Vec3 G			= Vec3(block.m_maxs.x, block.m_maxs.y, block.m_mins.z);
	Vec3 H			= Vec3(block.m_maxs.x, block.m_maxs.y, block.m_maxs.z);

	Vec2 topBL		= Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_mins.y);
	Vec2 topBR		= Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_mins.y);
	Vec2 topTL		= Vec2(topTextureUVBox.m_mins.x, topTextureUVBox.m_maxs.y);
	Vec2 topTR		= Vec2(topTextureUVBox.m_maxs.x, topTextureUVBox.m_maxs.y);

	Vec2 bottomBL	= Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomBR	= Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_mins.y);
	Vec2 bottomTL	= Vec2(bottomTextureUVBox.m_mins.x, bottomTextureUVBox.m_maxs.y);
	Vec2 bottomTR	= Vec2(bottomTextureUVBox.m_maxs.x, bottomTextureUVBox.m_maxs.y);

	Vec2 northBL	= Vec2(northTextureUVBox.m_mins.x, northTextureUVBox.m_mins.y);
	Vec2 northBR	= Vec2(northTextureUVBox.m_maxs.x, northTextureUVBox.m_mins.y);
	Vec2 northTL	= Vec2(northTextureUVBox.m_mins.x, northTextureUVBox.m_maxs.y);
	Vec2 northTR	= Vec2(northTextureUVBox.m_maxs.x, northTextureUVBox.m_maxs.y);

	Vec2 southBL	= Vec2(southTextureUVBox.m_mins.x, southTextureUVBox.m_mins.y);
	Vec2 southBR	= Vec2(southTextureUVBox.m_maxs.x, southTextureUVBox.m_mins.y);
	Vec2 southTL	= Vec2(southTextureUVBox.m_mins.x, southTextureUVBox.m_maxs.y);
	Vec2 southTR	= Vec2(southTextureUVBox.m_maxs.x, southTextureUVBox.m_maxs.y);

	Vec2 westBL		= Vec2(westTextureUVBox.m_mins.x, westTextureUVBox.m_mins.y);
	Vec2 westBR		= Vec2(westTextureUVBox.m_maxs.x, westTextureUVBox.m_mins.y);
	Vec2 westTL		= Vec2(westTextureUVBox.m_mins.x, westTextureUVBox.m_maxs.y);
	Vec2 westTR		= Vec2(westTextureUVBox.m_maxs.x, westTextureUVBox.m_maxs.y);

	Vec2 eastBL		= Vec2(eastTextureUVBox.m_mins.x, eastTextureUVBox.m_mins.y);
	Vec2 eastBR		= Vec2(eastTextureUVBox.m_maxs.x, eastTextureUVBox.m_mins.y);
	Vec2 eastTL		= Vec2(eastTextureUVBox.m_mins.x, eastTextureUVBox.m_maxs.y);
	Vec2 eastTR		= Vec2(eastTextureUVBox.m_maxs.x, eastTextureUVBox.m_maxs.y);

	// Test non-meta tints for now
	// TODO: After first pass, add tint override
	Rgba8 tbColor = Rgba8::WHITE;		// Top + Bottom Color
	Rgba8 weColor = Rgba8(230, 230, 230, 255);	// West + East Color
	Rgba8 nsColor = Rgba8(200, 200, 200, 255);	// North + South Color

	if (canAddWestSide)		AddVertsForQuad3D(m_vertexes, m_indexes, C, A, B, D, weColor, westBL, westBR, westTR, westTL);
	if (canAddEastSide)		AddVertsForQuad3D(m_vertexes, m_indexes, E, G, H, F, weColor, eastBL, eastBR, eastTR, eastTL);
	if (canAddSouthSide)	AddVertsForQuad3D(m_vertexes, m_indexes, A, E, F, B, nsColor, southBL, southBR, southTR, southTL);
	if (canAddNorthSide)	AddVertsForQuad3D(m_vertexes, m_indexes, G, C, D, H, nsColor, northBL, northBR, northTR, northTL);
	if (canAddBottomSide)	AddVertsForQuad3D(m_vertexes, m_indexes, A, C, G, E, tbColor, bottomBL, bottomBR, bottomTR, bottomTL);
	if (canAddTopSide)		AddVertsForQuad3D(m_vertexes, m_indexes, B, F, H, D, tbColor, topBL, topBR, topTR, topTL);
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