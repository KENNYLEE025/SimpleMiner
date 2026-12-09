#pragma once

#include "Game/BlockPattern.hpp"
#include "Game/BlockRotationUtils.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Game/HistoryManager.hpp"

#include <string>
#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Block;
class EditorSystem;
class World;

struct IntVec3;

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr size_t MAX_BRUSH_CANDIDATES = 1000000;
constexpr size_t MAX_STROKE_CHANGES = 1000000;
constexpr long long int MAX_BRUSH_SIZE = 256;

constexpr int MAX_PREVIEW_BLOCKS = 50000;

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum BrushType
{
	NONE,
	SPHERE,
	CYLINDER,
	CUBE,
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum class BrushOperation
{
	PAINT,
	ADD,
	REMOVE,
	REPLACE,
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct BrushSettings
{
	BrushType				m_brushShape		= SPHERE;
	BrushOperation			m_brushOperation	= BrushOperation::PAINT;

	int						m_radius			= 0;			// Radius of a cylinder/sphere
	int						m_height			= 0;			// Height of a cylinder
	int						m_sizeX				= 0;			// Size of face X
	int						m_sizeY				= 0;			// Size of face Y
	int						m_sizeZ				= 0;			// Size of face Z
	bool					m_isHollow			= false;

	RotationSettings		m_destinationRotation;
	RotationSettings		m_sourceRotation;
	RotationSettings		m_maskRotation;

	BlockPattern			m_pattern;

	std::vector<BlockState>	m_maskedBlocks;

	BlockState				m_replaceSource;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class BrushSystem
{
public:
	BrushSystem() = default;
	BrushSystem(EditorSystem* owner);
	~BrushSystem();

	void									SubscribeEvents();
	void									UnsubscribeEvents();

	void									Update(float deltaSeconds);
	void									Render() const;

	// Brush Settings Management Helper Functions
	void									ConfigureBrushSettings(BrushSettings const& settings, bool isBrushEnabledAfterConfiguration = false);
	void									SetBrushEnabled(bool enabled);
	bool									IsEnabled() const;
	BrushSettings const&					GetBrushSettings() const;
	
	// Preview Helper Functions
	void									BuildPreview(IntVec3 const& anchor);
	void									ApplyPreview();
	void									ClearBrushPreview();
	std::vector<BlockHistoryChange> const&	GetPreviewChanges() const;

	// Stroke (Brush Action) Helper Functions
	bool									IsStrokeActive() const;
	void									BeginStroke();
	void									SampleStroke(IntVec3 const& anchor, bool canCancelStrokeOnFailure = false);
	void									CommitStroke();
	void									CancelBrushStroke();
	std::vector<BlockHistoryChange> const&	GetStrokeChanges() const;

	// On Command Helper Functions
	void									OnCommand_brush(EventArgs& args);
	void									OnCommand_sphere(EventArgs& args);
	void									OnCommand_cylinder(EventArgs& args);
	void									OnCommand_cube(EventArgs& args);
	void									OnCommand_globalmask(EventArgs& args);

private:
	// Brush Settings Helper Functions (Internal)
	bool									IsBrushSettingsValid(BrushSettings const& brushSettings) const;
	void									ConfigureBrushCommand(EventArgs& args, BrushType shape);
	
	// Block Parsing Helper Functions
	void									ParseBlocks(std::string const& blockText, std::vector<BlockState>& out_blockStates);
	
	// Brush Changes Helper Functions
	void									BuildChanges(IntVec3 const& anchor, std::vector<BlockHistoryChange>& out_blockHistoryChanges, bool cancelStrokeOnFailure);
	void									ExecuteChanges(std::vector<BlockHistoryChange>& out_pendingChanges);

	// Miscellaneous Accessor Helper Functions
	bool									DoesCoordsContainOffset(int x, int y, int z) const;
	bool									DoesStrokeCoordinatePrecedeSample(IntVec3 const& strokeCoords, IntVec3 const& sampleCoords) const;
	size_t									GetPaletteIndex(IntVec3 const& coords, unsigned int worldSeed) const;
	bool									IsGlobalMaskMatchingBlock(BlockState const& state, BlockState const& filter);
	std::string								GetBlocksArgument(EventArgs& args);

public:
	// Command Helper Functions
	static bool								Command_brush(EventArgs& args);
	static bool								Command_sphere(EventArgs& args);
	static bool								Command_cylinder(EventArgs& args);
	static bool								Command_cube(EventArgs& args);
	static bool								Command_globalmask(EventArgs& args);

private:
	EditorSystem*							m_owner				= nullptr;
	BrushSettings							m_brushSettings;

	bool									m_isEnabled			= false;
	bool									m_isStrokeActive	= false;

	std::vector<BlockHistoryChange>			m_previewChanges;
	std::vector<BlockHistoryChange>			m_strokeChanges;
};