#pragma once

#include "Game/BlockState.hpp"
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

	std::vector<BlockState>	m_brushPalette;
	std::vector<BlockState>	m_maskedBlocks;
	BlockState				m_replaceSource;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
constexpr size_t MAX_BRUSH_CANDIDATES = 1000000;
constexpr size_t MAX_STROKE_CHANGES = 1000000;
constexpr long long int MAX_BRUSH_SIZE = 256;

constexpr size_t MAX_PREVIEW_BLOCKS = 10000;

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

	// Configuration and Error Helepr Functions
	bool									TryConfigureBrushSettings(BrushSettings const& settings);
	BrushSettings const& GetSettings() const;
	void									SetEnabled(bool enabled);
	bool									IsEnabled() const;
	bool									IsStrokeActive() const;

	// Preview Helper Functions
	bool									BuildPreview(IntVec3 const& anchor);
	bool									ApplyPreview();
	void									ClearBrushPreview();
	std::vector<BlockHistoryChange> const&	GetPreviewChanges() const;

	// Stroke (Brush Action) Helper Functions
	bool									BeginStroke();
	bool									SampleStroke(IntVec3 const& anchor);
	bool									CommitStroke();
	void									CancelBrushStroke();
	std::vector<BlockHistoryChange> const&	GetStrokeChanges() const;

	// On Command Helper Functions
	void									OnCommand_brush(EventArgs& args);
	void									OnCommand_sphere(EventArgs& args);
	void									OnCommand_cylinder(EventArgs& args);
	void									OnCommand_cube(EventArgs& args);
	void									OnCommand_globalmask(EventArgs& args);

private:
	bool									ValidateBrushSettings(BrushSettings const& settings);
	bool									ParseBlocks(std::string const& text, std::vector<BlockState>& blocks);
	void									ConfigureBrushCommand(EventArgs& args, BrushType shape);
	bool									BuildChanges(IntVec3 const& anchor, std::vector<BlockHistoryChange>& changes);
	bool									CanExecuteChanges(std::vector<BlockHistoryChange> const& changes);
	World* GetWorld() const;
	bool									ContainsOffset(int x, int y, int z) const;
	size_t									GetPaletteIndex(IntVec3 const& coords) const;

	bool									IsGlobalMaskMatchingBlock(BlockState const& state, BlockState const& filter);
	std::string								GetBlocksArgument(EventArgs& args);

public:
	static bool								Command_brush(EventArgs& args);
	static bool								Command_sphere(EventArgs& args);
	static bool								Command_cylinder(EventArgs& args);
	static bool								Command_cube(EventArgs& args);
	static bool								Command_globalmask(EventArgs& args);

private:
	EditorSystem* m_owner = nullptr;
	BrushSettings m_settings;
	bool m_isEnabled = false;
	bool m_isStrokeActive = false;
	std::vector<BlockHistoryChange> m_previewChanges;
	std::vector<BlockHistoryChange> m_strokeChanges;
};