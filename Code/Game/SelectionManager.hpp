#pragma once

#include "Game/BlockSelection.hpp"
#include "Game/BlockMetadata.hpp"

#include "Engine/Core/EventSystem.hpp"
#include "Engine/Math/AABB3.hpp"
#include "Engine/Math/IntVec3.hpp"
#include "Engine/Math/MathUtils.hpp"

class EditorSystem;

enum class BlockRotationOperation
{
	AXIS,
	FACE
};

enum SelectionPoint
{
	SELECTION_POINT_BOTTOM_SOUTH_WEST = 0,
	SELECTION_POINT_BOTTOM_SOUTH_EAST,
	SELECTION_POINT_BOTTOM_NORTH_EAST,
	SELECTION_POINT_BOTTOM_NORTH_WEST,

	SELECTION_POINT_TOP_SOUTH_WEST,
	SELECTION_POINT_TOP_SOUTH_EAST,
	SELECTION_POINT_TOP_NORTH_EAST,
	SELECTION_POINT_TOP_NORTH_WEST,

	NUM_SELECTION_POINTS
};

class SelectionManager
{
public:
	SelectionManager() = default;
	SelectionManager(EditorSystem* owner);
	~SelectionManager();

	void					SubscribeEvents();
	void					UnsubscribeEvents();

	void					Update(float deltaSeconds);
	void					Render() const;

	// Minecraft's WorldEdit equivalent to //pos1 and //pos2
	void					SetSelectionPositionOne(IntVec3 const& pos1);
	void					SetSelectionPositionTwo(IntVec3 const& pos2);
	void					ClearSelection();

	// Position 1 and 2 Functions
	bool					HasPositionOne() const;
	bool					HasPositionTwo() const;
	bool					HasValidSelection() const;

	// Selection Extraction Helper Functions
	IntVec3					GetSelectionMins() const;
	IntVec3					GetSelectionMaxs() const;
	IntVec3					GetPositionOne() const;
	IntVec3					GetPositionTwo() const;
	AABB3					GetSelectionPointBounds(SelectionPoint point) const;

	// Selection Point Helper Functions
	IntVec3					GetSelectionPoint(SelectionPoint point) const;
	void					SetSelectionPoint(SelectionPoint point, IntVec3 const& newPosition);

	// Selection Point Update Functions
	void					UpdateSelectionExtraction();
	void					UpdateSelectionPointHover();
	void					UpdateInputConsumption_SelectionPointInput();
	void					UpdateSelectedSelectionPoint();


	//TODO: Change from AABB3 WIREFRAME_CULL_NONE to AABB3 SOLID_CULL_NONE outline 
	void					RenderPositionOne() const;
	void					RenderPositionTwo() const;
	void					RenderSelectionOutline() const;
	void					RenderSelectionNodes() const;

	// User Selection Box Extraction Functions
	AABB3					GetUserWorldSelection() const;
	IntVec3					GetUserSelectionDimensions() const;
	unsigned long int		GetTotalVolumeFromPositions() const;		// SOILDS && FLUIDS && AIR
	int						GetTotalSolidVolumeFromPositions() const;				// SOILDS && !FLUIDS && !AIR
	int						GetTotalFluidsFromPositions() const;					// FLUIDS && !SOLIDS && !AIR
	void					DisplaySelectionBoxContents() const;

	// On Command Functions
	void					OnCommand_move(IntVec3 const& moveOffsetCoords);
	void					OnCommand_pos1(EventArgs& args);
	void					OnCommand_pos2(EventArgs& args);
	void					OnCommand_clearpos();
	void					OnCommand_selectioninfo();
	void					OnCommand_rotateaxis(EventArgs& args);
	void					OnCommand_rotateface(EventArgs& args);
	void					OnCommand_replace(EventArgs& args);
	void					OnCommand_set(EventArgs& args);
	void					OnCommand_setbiome(EventArgs& args);




	// Rotation Helper Functions
	void					ApplySelectionRotation(BlockRotationOperation operation, BlockAxis axis, char face, int rotationDegrees);
	void					ApplyBlockRotation(IntVec3 const& coords, BlockRotationOperation operation, int axisIndex, int faceIndex, int degrees);

	// Selection Debug Info
	void					PrintVoxelVolumeSelection();
	void					PrintBoxVolumeDimensions();
	void					PrintBoxPositions();
	void					PrintExtractedBlocksInfo();

	// Selection Block Extraction Functions
	void					ExtractSelection();
	void					ExtractSelectionPoints();
	BlockSelection const* GetExtractedSelection() const;
	bool					HasExtractedSelection() const;

	// Flipped Selection Point Helper Functions
	SelectionPoint			GetSelectionPointFlippedX(SelectionPoint point) const;
	SelectionPoint			GetSelectionPointFlippedY(SelectionPoint point) const;
	SelectionPoint			GetSelectionPointFlippedZ(SelectionPoint point) const;

	// Input Priority Helper Functions
	void					DeselectSelectionPoint();
	bool					IsSelectionPointHovered() const;
	bool					IsSelectionPointSelected() const;

	void					RequestSelectionExtraction();

public:
	static bool				Command_move(EventArgs& args);
	static bool				Command_pos1(EventArgs& args);
	static bool				Command_pos2(EventArgs& args);
	static bool				Command_clearpos(EventArgs& args);
	static bool				Command_selectioninfo(EventArgs& args);
	static bool				Command_rotateaxis(EventArgs& args);
	static bool				Command_rotateface(EventArgs& args);
	static bool				Command_replace(EventArgs& args);
	static bool				Command_set(EventArgs& args);
	static bool				Command_setbiome(EventArgs& args);

private:
	void					ApplySelectionPattern(EventArgs const& args, bool isReplaceCommand);
	int						GetSelectionAxisArgument(EventArgs const& args, std::string const& axisArgument) const;
	char					GetSelectionFaceArgument(EventArgs const& args, std::string const& faceArgument) const;
	int						GetSelectionRotationDegrees(EventArgs const& args, std::string const& rotationArgument, bool allowLeadingPlus) const;
	void					RecordSelectionAction(std::string const& action);


public:
	EditorSystem* m_owner = nullptr;

	bool m_canShowSelection = true;

	bool m_hasPositionOne = false;
	bool m_hasPositionTwo = false;

	bool m_hasExtractedSelection = false;

public:
	unsigned int GetSelectionRevision() const;

private:
	unsigned int m_selectionRevision = 0;
	BlockSelection m_selection;

	IntVec3 m_positionOne = IntVec3::ZERO;
	IntVec3 m_positionTwo = IntVec3::ZERO;

	IntVec3 m_selectionPoints[NUM_SELECTION_POINTS];

	SelectionPoint m_hoveredSelectionPoint = NUM_SELECTION_POINTS;
	SelectionPoint m_selectedSelectionPoint = NUM_SELECTION_POINTS;

	bool m_isSelectionPointHovered = false;
	bool m_isSelectionPointSelected = false;

	bool m_needsSelectionExtraction = false;
	bool m_didConsumeSelectionPointInput = false;

	bool m_hasLoggedExtractionFailure = false;
};