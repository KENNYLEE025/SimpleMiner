#include "Game/BrushSystem.hpp"

#include "Game/BlockRenderingUtils.hpp"
#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"

#include <string>

#define MAX_BRUSH_COORDINATE 2147483647LL
#define MIN_BRUSH_COORDINATE (-MAX_BRUSH_COORDINATE - 1LL)

//--------------------------------------------------------------------------------------------------------------------------------------------------
extern BrushSystem* g_brushSystem = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
BrushSystem::BrushSystem(EditorSystem* owner)
	: m_owner(owner)
{
	g_brushSystem = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BrushSystem::~BrushSystem()
{
	UnsubscribeEvents();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("brush", Command_brush);
	g_engine->m_events->SubscribeEventCallbackFunction("cylinder", Command_cylinder);
	g_engine->m_events->SubscribeEventCallbackFunction("cyl", Command_cylinder);
	g_engine->m_events->SubscribeEventCallbackFunction("sphere", Command_sphere);
	g_engine->m_events->SubscribeEventCallbackFunction("cube", Command_cube);
	g_engine->m_events->SubscribeEventCallbackFunction("gmask", Command_globalmask);
	g_engine->m_events->SubscribeEventCallbackFunction("globalmask", Command_globalmask);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("brush", Command_brush);
	g_engine->m_events->UnSubscribeEventCallbackFunction("cylinder", Command_cylinder);
	g_engine->m_events->UnSubscribeEventCallbackFunction("cyl", Command_cylinder);
	g_engine->m_events->UnSubscribeEventCallbackFunction("sphere", Command_sphere);
	g_engine->m_events->UnSubscribeEventCallbackFunction("cube", Command_cube);
	g_engine->m_events->UnSubscribeEventCallbackFunction("gmask", Command_globalmask);
	g_engine->m_events->UnSubscribeEventCallbackFunction("globalmask", Command_globalmask);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::Render() const
{
	if (!m_isEnabled)					return;
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;

	World* world = m_owner->m_game->m_world;
	if (!world)							return;

	std::vector<BlockHistoryChange> const& blockHistoryChanges = m_isStrokeActive ? m_strokeChanges : m_previewChanges;
	BlockRenderingUtils::RenderBlockPreview(world, blockHistoryChanges, MAX_PREVIEW_BLOCKS);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ConfigureBrushSettings(BrushSettings const& settings, bool isBrushEnabledAfterConfiguration)
{
	if (!m_owner)							return;
	if (!m_owner->m_game)					return;
	
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Commit or cancel the active stroke before changing brush settings", DevConsole::COLOR_ERROR);
		return;
	}

	if (!IsBrushSettingsValid(settings))	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)							return;
	
	player->CancelBrushPainting();
	m_brushSettings = settings;

	/// Optional: Record history
	HistoryManager* historyManager = m_owner->m_historyManager;	
	if (historyManager)
	{
		historyManager->RecordAction("Configure brush");
	}
	
	ClearBrushPreview();

	if (isBrushEnabledAfterConfiguration)
	{
		SetBrushEnabled(true);
		g_engine->m_console->AddLine("Brush configured and enabled", DevConsole::COLOR_INFO_MINOR);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BrushSettings const& BrushSystem::GetBrushSettings() const
{
	return m_brushSettings;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::SetBrushEnabled(bool isEnabled)
{
	if (!m_owner)		return;
	
	bool isStateChangingEnabled = isEnabled != m_isEnabled;
	m_isEnabled = isEnabled;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (isStateChangingEnabled && historyManager)
	{
		historyManager->RecordAction(isEnabled ? "Enable brush" : "Disable brush");
	}

	if (isEnabled)		return;

	ClearBrushPreview();
	CancelBrushStroke();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::IsEnabled() const
{
	return m_isEnabled;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::IsStrokeActive() const
{
	return m_isStrokeActive;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::BuildPreview(IntVec3 const& anchor)
{
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Use SampleStroke while a stroke is active", DevConsole::COLOR_ERROR);
		return;
	}

	BuildChanges(anchor, m_previewChanges, false);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ApplyPreview()
{
	if (!m_isEnabled)
	{
		g_engine->m_console->AddLine("ERROR: Brush is disabled", DevConsole::COLOR_ERROR);
		return;
	}
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Commit or cancel the active stroke first", DevConsole::COLOR_ERROR);
		return;
	}
	ExecuteChanges(m_previewChanges);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ClearBrushPreview()
{
	m_previewChanges.clear();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::vector<BlockHistoryChange> const& BrushSystem::GetPreviewChanges() const
{
	return m_previewChanges;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::BeginStroke()
{
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: A stroke is already active", DevConsole::COLOR_ERROR);
		return;
	}
	if (!m_isEnabled)
	{
		g_engine->m_console->AddLine("ERROR: Brush is disabled", DevConsole::COLOR_ERROR);
		return;
	}

	if (!IsBrushSettingsValid(m_brushSettings)) return;

	ClearBrushPreview();
	m_strokeChanges.clear();
	m_isStrokeActive = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::SampleStroke(IntVec3 const& anchor, bool canCancelStrokeOnFailure)
{
	if (!m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Begin a stroke before sampling", DevConsole::COLOR_ERROR);
		return;
	}

	std::vector<BlockHistoryChange> sampleChanges;
	BuildChanges(anchor, sampleChanges, canCancelStrokeOnFailure);
	if (sampleChanges.empty())			return;

	// Both lists are sorted by Z, then Y, then X. Keep one change per coordinate.
	std::vector<BlockHistoryChange> mergedChanges;
	size_t strokeIndex = 0;
	size_t sampleIndex = 0;
	while (strokeIndex < m_strokeChanges.size() || sampleIndex < sampleChanges.size())
	{
		if (sampleIndex == sampleChanges.size())
		{
			mergedChanges.push_back(m_strokeChanges[strokeIndex]);
			strokeIndex++;
		}
		else if (strokeIndex == m_strokeChanges.size())
		{
			mergedChanges.push_back(sampleChanges[sampleIndex]);
			sampleIndex++;
		}
		else
		{
			BlockHistoryChange const& strokeChange = m_strokeChanges[strokeIndex];
			BlockHistoryChange const& sampleChange = sampleChanges[sampleIndex];
			IntVec3 const& strokeCoords = strokeChange.m_globalCoords;
			IntVec3 const& sampleCoords = sampleChange.m_globalCoords;

			if (strokeCoords == sampleCoords)
			{
				if (!AreBlockStatesEqual(strokeChange.m_beforeChange, sampleChange.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: World changed during this stroke; cancel and retry", DevConsole::COLOR_ERROR);
					if (canCancelStrokeOnFailure)
					{
						CancelBrushStroke();
					}
					return;
				}
				mergedChanges.push_back(strokeChange);
				strokeIndex++;
				sampleIndex++;
			}
			else if (DoesStrokeCoordinatePrecedeSample(strokeCoords, sampleCoords))
			{
				mergedChanges.push_back(strokeChange);
				strokeIndex++;
			}
			else
			{
				mergedChanges.push_back(sampleChange);
				sampleIndex++;
			}
		}
		if (mergedChanges.size() > MAX_STROKE_CHANGES)
		{
			g_engine->m_console->AddLine("ERROR: Stroke exceeds 1000000 changes; commit it before continuing", DevConsole::COLOR_ERROR);
			if (canCancelStrokeOnFailure)
			{
				CancelBrushStroke();
			}
			return;
		}
	}
	m_strokeChanges.swap(mergedChanges);
}
//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::DoesStrokeCoordinatePrecedeSample(IntVec3 const& strokeCoords, IntVec3 const& sampleCoords) const
{
	if (strokeCoords.z != sampleCoords.z)		return strokeCoords.z < sampleCoords.z;
	if (strokeCoords.y != sampleCoords.y)		return strokeCoords.y < sampleCoords.y;
	return strokeCoords.x < sampleCoords.x;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::CommitStroke()
{
	if (!m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: No stroke is active", DevConsole::COLOR_ERROR);
		return;
	}

	if (!m_strokeChanges.empty())
	{
		ExecuteChanges(m_strokeChanges);
	}
	if (m_strokeChanges.empty())
	{
		CancelBrushStroke();
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::CancelBrushStroke()
{
	m_strokeChanges.clear();
	m_isStrokeActive = false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::vector<BlockHistoryChange> const& BrushSystem::GetStrokeChanges() const
{
	return m_strokeChanges;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_brush(EventArgs& args)
{
	std::string action = args.GetValue("action", "toggle");
	if (action == "toggle")
	{
		SetBrushEnabled(!m_isEnabled);
	}
	else if (action == "enable")
	{
		SetBrushEnabled(true);
	}
	else if (action == "disable")
	{
		SetBrushEnabled(false);
	}
	else if (action == "cancel")
	{
		ClearBrushPreview();
		CancelBrushStroke();
	}
	else if (action == "begin")
	{
		BeginStroke();
	}
	else if (action == "commit")
	{
		CommitStroke();
	}
	else if (action == "apply")
	{
		ApplyPreview();
	}
	else if (action == "preview" || action == "sample")
	{
		if (!args.HasKey("x") || !args.HasKey("y") || !args.HasKey("z"))
		{
			g_engine->m_console->AddLine("ERROR: Preview/sample requires x, y, and z world block coordinates", DevConsole::COLOR_ERROR);
			return;
		}
		IntVec3 anchor(args.GetValue("x", 0), args.GetValue("y", 0), args.GetValue("z", 0));
		if (action == "preview")
		{
			BuildPreview(anchor);
		}
		else
		{
			SampleStroke(anchor);
		}
	}
	else
	{
		g_engine->m_console->AddLine("ERROR: Unknown brush action", DevConsole::COLOR_ERROR);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_sphere(EventArgs& args)
{
	ConfigureBrushCommand(args, SPHERE);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_cylinder(EventArgs& args)
{
	ConfigureBrushCommand(args, CYLINDER);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_cube(EventArgs& args)
{
	ConfigureBrushCommand(args, CUBE);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_globalmask(EventArgs& args)
{
	BrushSettings settings = m_brushSettings;
	std::string blocksText = GetBlocksArgument(args);
	if (!args.HasKey("block") && !args.HasKey("blocks"))
	{
		settings.m_maskedBlocks.clear();
	}
	else
	{
		ParseBlocks(blocksText, settings.m_maskedBlocks);
		if (settings.m_maskedBlocks.empty())		return;
	}
	settings.m_maskRotation.ReadRotationValue(args, "");

	// Masks may be set before the initial palette/shape configuration.
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Commit or cancel the active stroke before changing masks", DevConsole::COLOR_ERROR);
		return;
	}
	m_brushSettings.m_maskRotation = settings.m_maskRotation;
	m_brushSettings.m_maskedBlocks = settings.m_maskedBlocks;

	if (m_owner && m_owner->m_historyManager)
	{
		m_owner->m_historyManager->RecordAction("Change brush mask");
	}
	ClearBrushPreview();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::IsBrushSettingsValid(BrushSettings const& settings) const
{
	/// Brush shape check
	bool isSupportedShape = settings.m_brushShape == SPHERE || settings.m_brushShape == CYLINDER || settings.m_brushShape == CUBE;
	if (!isSupportedShape)
	{
		g_engine->m_console->AddLine("ERROR: Select sphere, cylinder, or cube", DevConsole::COLOR_ERROR);
		return false;
	}

	/// Brush operation check
	bool isSupportedOperation = settings.m_brushOperation == BrushOperation::PAINT || settings.m_brushOperation == BrushOperation::ADD || settings.m_brushOperation == BrushOperation::REMOVE || settings.m_brushOperation == BrushOperation::REPLACE;
	if (!isSupportedOperation)
	{
		g_engine->m_console->AddLine("ERROR: Invalid brush operation", DevConsole::COLOR_ERROR);
		return false;
	}
	
	/// Brush removal check (must have blocks)
	if (settings.m_brushOperation != BrushOperation::REMOVE && settings.m_pattern.m_blocks.empty())
	{
		g_engine->m_console->AddLine("ERROR: Brush palette cannot be empty", DevConsole::COLOR_ERROR);
		return false;
	}

	/// Limit dimensions before multiplication or squared-distance calculations.
	long long brushWidth = settings.m_sizeX;
	long long brushDepth = settings.m_sizeY;
	long long brushHeight = settings.m_sizeZ;

	if (settings.m_brushShape != CUBE)
	{
		if (settings.m_radius <= 0 || settings.m_radius > 64)
		{
			g_engine->m_console->AddLine("ERROR: Radius must be between 1 and 64", DevConsole::COLOR_ERROR);
			return false;
		}
		long long brushDiameter = 2LL * settings.m_radius + 1;
		brushWidth = brushDiameter;
		brushDepth = brushDiameter;
		brushHeight = settings.m_brushShape == SPHERE ? brushDiameter : settings.m_height;
	}

	// Brush dimension check
	bool isBrushWidthValid = brushWidth > 0 && brushWidth <= MAX_BRUSH_SIZE;
	bool isBrushDepthValid = brushDepth > 0 && brushDepth <= MAX_BRUSH_SIZE;
	bool isBrushHeightValid = brushHeight > 0 && brushHeight <= MAX_BRUSH_SIZE;
	if (!isBrushWidthValid || !isBrushDepthValid || !isBrushHeightValid)
	{
		g_engine->m_console->AddLine("ERROR: Brush dimensions must be between 1 and 256", DevConsole::COLOR_ERROR);
		return false;
	}

	// Brush volume check
	long long boundingVolume = brushWidth * brushDepth * brushHeight;
	if (boundingVolume > static_cast<long long>(MAX_BRUSH_CANDIDATES))
	{
		g_engine->m_console->AddLine("ERROR: Brush bounding volume exceeds 1000000 blocks", DevConsole::COLOR_ERROR);
		return false;
	}
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ParseBlocks(std::string const& blockText, std::vector<BlockState>& blocks)
{
	blocks.clear();
	std::vector<BlockState> parsedBlocks;
	if (blockText.empty())
	{
		g_engine->m_console->AddLine("ERROR: Specify at least one block name", DevConsole::COLOR_ERROR);
		return;
	}

	Strings blockNames = SplitStringOnDelimiter(blockText, ',');
	for (std::string blockName : blockNames)
	{
		// Find first character that is not space, tab, return character, or new line
		size_t firstNonWhitespace = blockName.find_first_not_of(" \t\r\n");
		if (firstNonWhitespace == std::string::npos)
		{
			g_engine->m_console->AddLine("ERROR: Empty block name in list", DevConsole::COLOR_ERROR);
			return;
		}

		size_t lastNonWhitespace = blockName.find_last_not_of(" \t\r\n");
		blockName = blockName.substr(firstNonWhitespace, lastNonWhitespace - firstNonWhitespace + 1);
		BlockState blockState = BlockDefinition::GetBlockAndVariantByName(blockName);
		if (blockState.m_blockID == INVALID_BLOCK_ID)
		{
			g_engine->m_console->AddLine("ERROR: Unknown block: " + blockName, DevConsole::COLOR_ERROR);
			return;
		}
		parsedBlocks.push_back(blockState);
	}
	blocks.swap(parsedBlocks);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ConfigureBrushCommand(EventArgs& args, BrushType shape)
{
	BrushSettings settings = m_brushSettings;
	settings.m_destinationRotation.ReadRotationValue(args, "");
	settings.m_sourceRotation.ReadRotationValue(args, "source");
	settings.m_brushShape = shape;
	settings.m_isHollow = args.GetValue("hollow", false);
	if (shape == CUBE)
	{
		settings.m_sizeX = args.GetValue("x", 0);
		settings.m_sizeY = args.GetValue("y", 0);
		settings.m_sizeZ = args.GetValue("z", 0);
	}
	else
	{
		settings.m_radius = args.GetValue("radius", 0);
		if (shape == CYLINDER)
		{
			settings.m_height = args.GetValue("height", 0);
		}
	}

	std::string operation = args.GetValue("operation", "paint");
	if (operation == "paint")
	{
		settings.m_brushOperation = BrushOperation::PAINT;
	}
	else if (operation == "add")
	{
		settings.m_brushOperation = BrushOperation::ADD;
	}
	else if (operation == "remove")
	{
		settings.m_brushOperation = BrushOperation::REMOVE;
	}
	else if (operation == "replace")
	{
		settings.m_brushOperation = BrushOperation::REPLACE;
	}
	else
	{
		g_engine->m_console->AddLine("ERROR: Operation must be paint, add, remove, or replace", DevConsole::COLOR_ERROR);
		return;
	}

	if (settings.m_brushOperation == BrushOperation::REMOVE)
	{
		if (args.HasKey("noise") || args.HasKey("scale"))
		{
			g_engine->m_console->AddLine("ERROR: Noise and scale require a destination palette. Remove brushes only place air.", DevConsole::COLOR_ERROR);
			return;
		}
	}
	else
	{
		std::string blocksArgumentText = GetBlocksArgument(args);
		std::string noiseType = args.GetValue("noise", "");
		std::string scaleText = args.GetValue("scale", "");
		settings.m_pattern.ParsePattern(blocksArgumentText, noiseType, scaleText);
		if (settings.m_pattern.m_blocks.empty())
		{
			g_engine->m_console->AddLine("ERROR: Invalid brush pattern. Use noise=perlin with optional scale=1 to 1048576.", DevConsole::COLOR_ERROR);
			return;
		}
	}
	if (settings.m_brushOperation == BrushOperation::REPLACE)
	{
		std::vector<BlockState> sourceBlocks;
		std::string sourceBlockText = args.GetValue("source", "");
		ParseBlocks(sourceBlockText, sourceBlocks);
		if (sourceBlocks.empty())				return;
		if (sourceBlocks.size() != 1)
		{
			g_engine->m_console->AddLine("ERROR: Replace requires exactly one source block", DevConsole::COLOR_ERROR);
			return;
		}
		settings.m_replaceSource = sourceBlocks.front();
	}

	ConfigureBrushSettings(settings, true);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::BuildChanges(IntVec3 const& anchor, std::vector<BlockHistoryChange>& out_blockHistoryChanges, bool cancelStrokeOnFailure)
{
	out_blockHistoryChanges.clear();

	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Brush editor is unavailable", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}
	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Brush game is unavailable", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}

	World* world = m_owner->m_game->m_world;
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is unavailable", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}

	if (!m_isEnabled)
	{
		g_engine->m_console->AddLine("ERROR: Brush is disabled", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}

	if (!IsBrushSettingsValid(m_brushSettings))
	{
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}

	int minX = -m_brushSettings.m_radius;
	int minY = minX;
	int maxX = m_brushSettings.m_radius;
	int maxY = maxX;
	int minZ = minX;
	int maxZ = maxX;
	if (m_brushSettings.m_brushShape == CYLINDER)
	{
		minZ = -(m_brushSettings.m_height / 2);
		maxZ = minZ + m_brushSettings.m_height - 1;
	}
	if (m_brushSettings.m_brushShape == CUBE)
	{
		minX = -(m_brushSettings.m_sizeX / 2);
		minY = -(m_brushSettings.m_sizeY / 2);
		minZ = -(m_brushSettings.m_sizeZ / 2);
		maxX = minX + m_brushSettings.m_sizeX - 1;
		maxY = minY + m_brushSettings.m_sizeY - 1;
		maxZ = minZ + m_brushSettings.m_sizeZ - 1;
	}

	// Reject overflow without relying on signed integer wraparound.
	if (static_cast<long long>(anchor.x) + minX < MIN_BRUSH_COORDINATE || static_cast<long long>(anchor.x) + maxX > MAX_BRUSH_COORDINATE)
	{
		g_engine->m_console->AddLine("ERROR: Brush X coordinates overflow", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}
	if (static_cast<long long>(anchor.y) + minY < MIN_BRUSH_COORDINATE || static_cast<long long>(anchor.y) + maxY > MAX_BRUSH_COORDINATE)
	{
		g_engine->m_console->AddLine("ERROR: Brush Y coordinates overflow", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}
	if (static_cast<long long>(anchor.z) + minZ < MIN_BRUSH_COORDINATE || static_cast<long long>(anchor.z) + maxZ > MAX_BRUSH_COORDINATE)
	{
		g_engine->m_console->AddLine("ERROR: Brush Z coordinates overflow", DevConsole::COLOR_ERROR);
		if (cancelStrokeOnFailure) CancelBrushStroke();
		return;
	}

	for (int z = minZ; z <= maxZ; z++)
	{
		for (int y = minY; y <= maxY; y++)
		{
			for (int x = minX; x <= maxX; x++)
			{
				if (!DoesCoordsContainOffset(x, y, z))		continue;
				if (m_brushSettings.m_isHollow)
				{
					bool isInsideXBounds = x > minX && x < maxX;
					bool isInsideYBounds = y > minY && y < maxY;
					bool isInsideZBounds = z > minZ && z < maxZ;
					bool canHaveAllNeighbors = isInsideXBounds && isInsideYBounds && isInsideZBounds;
					if (canHaveAllNeighbors)
					{
						bool hasBothXNeighbors = DoesCoordsContainOffset(x - 1, y, z) && DoesCoordsContainOffset(x + 1, y, z);
						bool hasBothYNeighbors = DoesCoordsContainOffset(x, y - 1, z) && DoesCoordsContainOffset(x, y + 1, z);
						bool hasBothZNeighbors = DoesCoordsContainOffset(x, y, z - 1) && DoesCoordsContainOffset(x, y, z + 1);
						bool isInteriorBlock = hasBothXNeighbors && hasBothYNeighbors && hasBothZNeighbors;
						if (isInteriorBlock)				continue;
					}
				}
				BlockHistoryChange change;
				change.m_globalCoords = IntVec3(anchor.x + x, anchor.y + y, anchor.z + z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					out_blockHistoryChanges.clear();
					g_engine->m_console->AddLine("ERROR: Brush intersects unavailable blocks; load the region or move the brush", DevConsole::COLOR_ERROR);
					if (cancelStrokeOnFailure)
					{
						CancelBrushStroke();
					}
					return;
				}

				bool hasBlockMask = !m_brushSettings.m_maskedBlocks.empty();
				if (hasBlockMask)
				{
					bool matchesBlockMask = false;
					for (BlockState const& maskBlock : m_brushSettings.m_maskedBlocks)
					{
						if (!IsGlobalMaskMatchingBlock(change.m_beforeChange, maskBlock))	continue;
						
						matchesBlockMask = true;
						break;
					}
					if (!matchesBlockMask)													continue;
					if (!m_brushSettings.m_maskRotation.IsRotationMatching(change.m_beforeChange))			continue;
				}

				if (m_brushSettings.m_brushOperation == BrushOperation::REPLACE && !m_brushSettings.m_sourceRotation.IsRotationMatching(change.m_beforeChange))						continue;
				if (m_brushSettings.m_brushOperation == BrushOperation::ADD && change.m_beforeChange.m_blockID != AIR)												continue;
				if (m_brushSettings.m_brushOperation == BrushOperation::REMOVE && change.m_beforeChange.m_blockID == AIR)											continue;
				if (m_brushSettings.m_brushOperation == BrushOperation::REPLACE && !IsGlobalMaskMatchingBlock(change.m_beforeChange, m_brushSettings.m_replaceSource))	continue;
				
				if (m_brushSettings.m_brushOperation == BrushOperation::REMOVE)
				{
					change.m_afterChange = BlockState();
				}
				else
				{
					int paletteIndex = (int)GetPaletteIndex(change.m_globalCoords, world->m_seed);
					change.m_afterChange = m_brushSettings.m_pattern.m_blocks[paletteIndex];
				}

				if (change.m_afterChange.m_blockID != AIR)
				{
					m_brushSettings.m_destinationRotation.ApplyRotationSettings(change.m_afterChange);
				}
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					out_blockHistoryChanges.push_back(change);
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ExecuteChanges(std::vector<BlockHistoryChange>& out_pendingChanges)
{
	if (!m_owner)		return;
	if (out_pendingChanges.empty())
	{
		g_engine->m_console->AddLine("ERROR: Brush has no changes to apply", DevConsole::COLOR_ERROR);
		return;
	}

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: History manager is unavailable", DevConsole::COLOR_ERROR);
		return;
	}

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "brush";
	transaction.m_blockHistoryChanges = out_pendingChanges;
	historyManager->ExecuteTransaction(std::move(transaction));
	if (transaction.HasChanges())
	{
		g_engine->m_console->AddLine("ERROR: Brush transaction failed; preview may be stale or blocks unavailable", DevConsole::COLOR_ERROR);
		return;
	}

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (selectionManager)
	{
		selectionManager->RequestSelectionExtraction();
	}
	out_pendingChanges.clear();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::DoesCoordsContainOffset(int x, int y, int z) const
{
	if (m_brushSettings.m_brushShape == CUBE)		return true;

	int radius = m_brushSettings.m_radius;
	int distanceSquared = x * x + y * y;
	if (m_brushSettings.m_brushShape == SPHERE)
	{
		distanceSquared += z * z;
	}
	return distanceSquared <= radius * radius;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
size_t BrushSystem::GetPaletteIndex(IntVec3 const& coords, unsigned int worldSeed) const
{
	bool isUsingPerlinNoise = m_brushSettings.m_pattern.m_perlinScale > 0.f;

	// If there is a percentage in the block, that is a weighted pattern (50%block,25%block,25%block)
	bool isUsingWeightedPalette = m_brushSettings.m_pattern.m_paletteText.find('%') != std::string::npos;

	if (isUsingPerlinNoise || isUsingWeightedPalette)
	{
		return m_brushSettings.m_pattern.GetIndex(coords, worldSeed);
	}
	// Cycle through the palette in diagonal bands.
	long long paletteSize = static_cast<long long>(m_brushSettings.m_pattern.m_blocks.size());
	long long position = static_cast<long long>(coords.x) + coords.y + coords.z;
	long long index = position % paletteSize;
	if (index < 0) index += paletteSize;
	return static_cast<size_t>(index);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::IsGlobalMaskMatchingBlock(BlockState const& state, BlockState const& filter)
{
	return state.m_blockID == filter.m_blockID && state.m_variant == filter.m_variant;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::string BrushSystem::GetBlocksArgument(EventArgs& args)
{
	return args.HasKey("blocks") ? args.GetValue("blocks", "") : args.GetValue("block", "");
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_brush(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_brush(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_sphere(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_sphere(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_cylinder(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_cylinder(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_cube(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_cube(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_globalmask(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_globalmask(args);
	return true;
}