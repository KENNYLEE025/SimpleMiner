#pragma once

#include "Game/BlockSelection.hpp"

#include "Game/BlockDefinition.hpp"
#include "Game/BlockRaycastResult.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Vertex.hpp"
#include "Engine/Math/AABB2.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Renderer/Camera.hpp"
#include "Engine/Renderer/Renderer.hpp"

class EditorSystem;

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum SelectionChangeType
{
	SELECTION_CHANGE_NONE,
	SELECTION_CHANGE_ADDED,
	SELECTION_CHANGE_REMOVED,
	SELECTION_CHANGE_REPLACED,
	SELECTION_CHANGE_METADATA
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class SelectionEditor
{
public:
	SelectionEditor() = default;
	SelectionEditor(EditorSystem* owner);
	~SelectionEditor();

	void					SubscribeCommands();
	void					UnsubscribeCommands();

	// Local Camera Initialization
	void					InitializeSelectionEditorCamera();

	void					Update(float deltaSeconds);
	void					Render() const;

	// Committed Changes Framework and Helper Functios
	void					RenderPreviewChanges() const;
	bool					HasUncommittedChanges() const;
	bool					CommitChanges();
	void					RevertChanges();


	// Selection Helper Functions
	void					SetSelection(BlockSelection const& blockSelection);
	void					ClearSelection();
	bool					HasSelection() const;
	BlockSelection const&	GetSelection() const;
	BlockSelection&			GetSelection();

	// Selection Editor Viewport Helper Functions
	Camera&					GetCamera();
	Camera const&			GetCamera() const;
	BlockRaycastResult		RaycastVsBlocksInLocalSpace(Vec3 const& rayStart, Vec3 const& rayForwardNormal, float rayLength) const;
	bool					CanRenderFaceAgainstNeighbor(BlockState const* neighborBlock) const;
	void					SetSelectionEditorViewport(AABB2 const& viewport);
	void					SetSelectionEditorViewportDimensions(IntVec2 const& dimensions);
	void					FrameCameraToSelection();
	Vec3					GetUserSelectionCameraPosition() const;
	EulerAngles				GetUserSelectionCameraOrientation() const;

	void Update_LookAtBlock();

	// Camera Movement and Interaction Helper Functions - Same as Player (TODO: ENSURE THAT IT IS CONSISTENT WITH THE PLAYER)
	void					Update_CameraMovementInputXY(float deltaSeconds);
	void					Update_CameraMovementInputXYZ(float deltaSeconds);
	void					Update_CameraRotation();
	bool					IsSpeedActivated() const;
	void					Event_OnBlockBreak();
	void					Event_OnBlockPlace();

	// Coordinates Validation
	int						GetIndexFromLocalCoords(IntVec3 const localCoords) const;
	bool					AreLocalCoordsValid(IntVec3 const& localCoords) const;

	// Block related Helper Functions
	BlockID					GetBlockIDAtLocalCoords(IntVec3 const& localCoords) const;

	// Mesh Helper Functions
	void					RebuildUserSelectionMesh();
	void					AddBlockForSelectionMesh(AABB3 const& blockBounds, BlockDefinition const& blockDefinition, unsigned char blockVariant, int spriteSheetDimensionsX, int spriteSheetDimensionsY, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide);
	void					AddSelectionBlockFaces(AABB3 const& block, AABB2 const& topTextureUVBox, AABB2 const& bottomTextureUVBox, AABB2 const& northTextureUVBox, AABB2 const& southTextureUVBox, AABB2 const& westTextureUVBox, AABB2 const& eastTextureUVBox, bool canAddNorthSide, bool canAddEastSide, bool canAddSouthSide, bool canAddWestSide, bool canAddTopSide, bool canAddBottomSide);

	SelectionChangeType		GetChangeType(int blockIndex)	const;
	Rgba8					GetColorFromChange(SelectionChangeType selectionChangeType) const;

	// On Command Helper Functions
	bool					OnCommand_commitchanges();
	void					OnCommand_revertchanges();

	BlockState const* GetBlockPropertiesAtLocalCoords(IntVec3 const& localCoords) const;

public:
	// Sender Command list
	static bool				Command_commitchanges(EventArgs& args);
	static bool				Command_revertchanges(EventArgs& args);

private:
	EditorSystem*			m_owner = nullptr;

	// Block Selection Variables
	BlockSelection m_blockSelection;
	BlockSelection m_originalBlockSelection;

	bool m_hasSelection = false;

	// Default selection editor's camera's perspective view (should be the same as Player)
	float						m_selectionEditorFov = 60.f;
	float						m_selectionEditorZNear = 0.1f;
	float						m_selectionEditorZFar = 1000.f;

	// Standard Block Rendering Variables
	std::vector<VertexPCUTBN>	m_vertexes;
	std::vector<unsigned int>	m_indexes;
	VertexBuffer*				m_vertexBuffer = nullptr;
	IndexBuffer*				m_indexBuffer = nullptr;
	int							m_indexCount = 0;

	// Grass Block Specific Rendering Variables
	std::vector<VertexPCUTBN> m_grassOverlayVertexes;
	std::vector<unsigned int> m_grassOverlayIndexes;
	VertexBuffer* m_grassOverlayVertexBuffer = nullptr;
	IndexBuffer* m_grassOverlayIndexBuffer = nullptr;
	unsigned int m_grassOverlayIndexCount = 0;

	BlockRaycastResult			m_blockRaycastResult;

	bool m_isMeshDirty = true;

	// Camera Properties
	Vec3			m_position;
	EulerAngles		m_orientation;
	Camera			m_camera;
};