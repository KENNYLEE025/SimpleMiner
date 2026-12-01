#include "Game/BrushSystem.hpp"

#include "Game/EditorSystem.hpp"
#include "Game/BlockRenderingUtils.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"

#include <string>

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
	if (!m_isEnabled) return;
	if (!m_owner || !m_owner->m_game) return;
	std::vector<BlockHistoryChange> const& changes = m_isStrokeActive ? m_strokeChanges : m_previewChanges;
	BlockRenderingUtils::RenderBlockPreview(m_owner->m_game->m_world, changes, MAX_PREVIEW_BLOCKS);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::TryConfigureBrushSettings(BrushSettings const& settings)
{
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Commit or cancel the active stroke before changing settings", DevConsole::COLOR_ERROR);
		return false;
	}

	if (!ValidateBrushSettings(settings))	return false;

	if (m_owner && m_owner->m_game && m_owner->m_game->m_player)
	{
		m_owner->m_game->m_player->CancelBrushPainting();
	}
	m_settings = settings;
	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction("Configure brush");
	ClearBrushPreview();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BrushSettings const& BrushSystem::GetSettings() const
{
	return m_settings;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::SetEnabled(bool enabled)
{
	if (enabled != m_isEnabled && m_owner && m_owner->m_historyManager)
	{
		m_owner->m_historyManager->RecordAction(enabled ? "Enable brush" : "Disable brush");
	}
	m_isEnabled = enabled;

	if (!enabled)
	{
		ClearBrushPreview();
		CancelBrushStroke();
	}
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
bool BrushSystem::BuildPreview(IntVec3 const& anchor)
{
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Use SampleStroke while a stroke is active", DevConsole::COLOR_ERROR);
		return false;
	}
	return BuildChanges(anchor, m_previewChanges);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::ApplyPreview()
{
	if (!m_isEnabled)
	{
		g_engine->m_console->AddLine("ERROR: Brush is disabled", DevConsole::COLOR_ERROR);
		return false;
	}
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Commit or cancel the active stroke first", DevConsole::COLOR_ERROR);
		return false;
	}
	if (!CanExecuteChanges(m_previewChanges)) return false;
	ClearBrushPreview();
	return true;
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
bool BrushSystem::BeginStroke()
{
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: A stroke is already active", DevConsole::COLOR_ERROR);
		return false;
	}
	if (!m_isEnabled)
	{
		g_engine->m_console->AddLine("ERROR: Brush is disabled", DevConsole::COLOR_ERROR);
		return false;
	}
	if (!ValidateBrushSettings(m_settings)) return false;
	ClearBrushPreview();
	m_strokeChanges.clear();
	m_isStrokeActive = true;
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::SampleStroke(IntVec3 const& anchor)
{
	if (!m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Begin a stroke before sampling", DevConsole::COLOR_ERROR);
		return false;
	}
	std::vector<BlockHistoryChange> sample;
	if (!BuildChanges(anchor, sample)) return false;

	// BuildChanges emits coordinates in Z/Y/X order. Merge the two ordered
	// vectors to de-duplicate overlaps without an additional lookup container.
	std::vector<BlockHistoryChange> mergedChanges;
	size_t strokeIndex = 0;
	size_t sampleIndex = 0;
	while (strokeIndex < m_strokeChanges.size() || sampleIndex < sample.size())
	{
		if (sampleIndex == sample.size())
		{
			mergedChanges.push_back(m_strokeChanges[strokeIndex++]);
		}
		else if (strokeIndex == m_strokeChanges.size())
		{
			mergedChanges.push_back(sample[sampleIndex++]);
		}
		else
		{
			BlockHistoryChange const& previous = m_strokeChanges[strokeIndex];
			BlockHistoryChange const& current = sample[sampleIndex];
			IntVec3 const& a = previous.m_globalCoords;
			IntVec3 const& b = current.m_globalCoords;
			bool sameCoords = a.x == b.x && a.y == b.y && a.z == b.z;
			bool previousFirst = a.z < b.z || (a.z == b.z && (a.y < b.y || (a.y == b.y && a.x < b.x)));
			if (sameCoords)
			{
				if (!AreBlockStatesEqual(previous.m_beforeChange, current.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: World changed during this stroke; cancel and retry", DevConsole::COLOR_ERROR);
					return false;
				}
				mergedChanges.push_back(previous);
				strokeIndex++;
				sampleIndex++;
			}
			else if (previousFirst)
			{
				mergedChanges.push_back(previous);
				strokeIndex++;
			}
			else
			{
				mergedChanges.push_back(current);
				sampleIndex++;
			}
		}
		if (mergedChanges.size() > MAX_STROKE_CHANGES)
		{
			g_engine->m_console->AddLine("ERROR: Stroke exceeds 1000000 changes; commit it before continuing", DevConsole::COLOR_ERROR);
			return false;
		}
	}
	m_strokeChanges.swap(mergedChanges);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::CommitStroke()
{
	if (!m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: No stroke is active", DevConsole::COLOR_ERROR);
		return false;
	}
	if (m_strokeChanges.empty())
	{
		CancelBrushStroke();
		return true;
	}
	if (!CanExecuteChanges(m_strokeChanges)) return false;
	CancelBrushStroke();
	return true;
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
		SetEnabled(!m_isEnabled);
	}
	else if (action == "enable")
	{
		SetEnabled(true);
	}
	else if (action == "disable")
	{
		SetEnabled(false);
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
		if (action == "preview") BuildPreview(anchor);
		else SampleStroke(anchor);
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
	BrushSettings settings = m_settings;
	if (!args.HasKey("block") && !args.HasKey("blocks"))						settings.m_maskedBlocks.clear();
	else if (!ParseBlocks(GetBlocksArgument(args), settings.m_maskedBlocks))	return;
	// Masks may be set before the initial palette/shape configuration.
	if (m_isStrokeActive)
	{
		g_engine->m_console->AddLine("ERROR: Commit or cancel the active stroke before changing masks", DevConsole::COLOR_ERROR);
		return;
	}
	m_settings.m_maskedBlocks = settings.m_maskedBlocks;
	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction("Change brush mask");
	ClearBrushPreview();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::ValidateBrushSettings(BrushSettings const& settings)
{
	/// Brush Mode Validation Check
	if (settings.m_brushShape != SPHERE && settings.m_brushShape != CYLINDER && settings.m_brushShape != CUBE)
	{
		g_engine->m_console->AddLine("ERROR: Select sphere, cylinder, or cube", DevConsole::COLOR_ERROR);
		return false;
	}
	if (settings.m_brushOperation != BrushOperation::PAINT && settings.m_brushOperation != BrushOperation::ADD && settings.m_brushOperation != BrushOperation::REMOVE && settings.m_brushOperation != BrushOperation::REPLACE)
	{
		g_engine->m_console->AddLine("ERROR: Invalid brush operation", DevConsole::COLOR_ERROR);
		return false;
	}
	if (settings.m_brushOperation != BrushOperation::REMOVE && settings.m_brushPalette.empty())
	{
		g_engine->m_console->AddLine("ERROR: Brush palette cannot be empty", DevConsole::COLOR_ERROR);
		return false;
	}


	// Limit dimensions before multiplication or squared-distance calculations.
	long long x = settings.m_sizeX;
	long long y = settings.m_sizeY;
	long long z = settings.m_sizeZ;

	if (settings.m_brushShape != CUBE)
	{
		if (settings.m_radius <= 0 || settings.m_radius > 64)
		{
			g_engine->m_console->AddLine("ERROR: Radius must be between 1 and 64", DevConsole::COLOR_ERROR);
			return false;
		}
		x = y = 2LL * settings.m_radius + 1;	// 2LL is long long int for 2
		z = settings.m_brushShape == SPHERE ? x : settings.m_height;
	}
	if (x <= 0 || y <= 0 || z <= 0 || x > MAX_BRUSH_SIZE || y > MAX_BRUSH_SIZE || z > MAX_BRUSH_SIZE)
	{
		g_engine->m_console->AddLine("ERROR: Brush dimensions must be between 1 and 256", DevConsole::COLOR_ERROR);
		return false;
	}
	if (x * y * z > static_cast<long long>(MAX_BRUSH_CANDIDATES))
	{
		g_engine->m_console->AddLine("ERROR: Brush bounding volume exceeds 1000000 blocks", DevConsole::COLOR_ERROR);
		return false;
	}
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::ParseBlocks(std::string const& text, std::vector<BlockState>& blocks)
{
	std::vector<BlockState> parsedBlocks;
	if (text.empty())
	{
		g_engine->m_console->AddLine("ERROR: Specify at least one block name", DevConsole::COLOR_ERROR);
		return false;
	}
	Strings names = SplitStringOnDelimiter(text, ',');
	for (std::string name : names)
	{
		size_t first = name.find_first_not_of(" \t\r\n");
		if (first == std::string::npos)
		{
			g_engine->m_console->AddLine("ERROR: Empty block name in list", DevConsole::COLOR_ERROR);
			return false;
		}
		name = name.substr(first, name.find_last_not_of(" \t\r\n") - first + 1);
		BlockState state = BlockDefinition::GetBlockAndVariantByName(name);
		if (state.m_blockID == INVALID_BLOCK_ID)
		{
			g_engine->m_console->AddLine("ERROR: Unknown block: " + name, DevConsole::COLOR_ERROR);
			return false;
		}
		parsedBlocks.push_back(state);
	}
	blocks = parsedBlocks;
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::ConfigureBrushCommand(EventArgs& args, BrushType shape)
{
	BrushSettings settings = m_settings;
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
		if (shape == CYLINDER) settings.m_height = args.GetValue("height", 0);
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

	std::string blocksArgumentText = GetBlocksArgument(args);

	if (settings.m_brushOperation != BrushOperation::REMOVE)
	{
		if (!ParseBlocks(blocksArgumentText, settings.m_brushPalette))	return;
	}
	if (settings.m_brushOperation == BrushOperation::REPLACE)
	{
		std::vector<BlockState> source;
		std::string blocksText = args.GetValue("source", "");
		if (!ParseBlocks(blocksText, source)) return;
		if (source.size() != 1)
		{
			g_engine->m_console->AddLine("ERROR: Replace requires exactly one source block", DevConsole::COLOR_ERROR);
			return;
		}
		settings.m_replaceSource = source.front();
	}

	if (TryConfigureBrushSettings(settings))
	{
		SetEnabled(true);
		g_engine->m_console->AddLine("Brush configured and enabled", DevConsole::COLOR_INFO_MINOR);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::BuildChanges(IntVec3 const& anchor, std::vector<BlockHistoryChange>& changes)
{
	changes.clear();
	if (!m_isEnabled)
	{
		g_engine->m_console->AddLine("ERROR: Brush is disabled", DevConsole::COLOR_ERROR);
		return false;
	}
	if (!ValidateBrushSettings(m_settings)) return false;
	World* world = GetWorld();
	if (!world)
	{
		g_engine->m_console->AddLine("ERROR: World is unavailable", DevConsole::COLOR_ERROR);
		return false;
	}

	int minX = -m_settings.m_radius;
	int minY = minX;
	int minZ = m_settings.m_brushShape == SPHERE ? minX : -(m_settings.m_height / 2);
	int maxX = m_settings.m_radius;
	int maxY = maxX;
	int maxZ = m_settings.m_brushShape == SPHERE ? maxX : minZ + m_settings.m_height - 1;
	if (m_settings.m_brushShape == CUBE)
	{
		minX = -(m_settings.m_sizeX / 2);
		minY = -(m_settings.m_sizeY / 2);
		minZ = -(m_settings.m_sizeZ / 2);
		maxX = minX + m_settings.m_sizeX - 1;
		maxY = minY + m_settings.m_sizeY - 1;
		maxZ = minZ + m_settings.m_sizeZ - 1;
	}

	// Reject overflow without relying on signed integer wraparound.
	// TODO Make this a macro for highest long long 
	if (static_cast<long long>(anchor.x) + minX < (-2147483647LL - 1) || static_cast<long long>(anchor.x) + maxX > 2147483647LL)
	{
		g_engine->m_console->AddLine("ERROR: Brush X coordinates overflow", DevConsole::COLOR_ERROR);
		return false;
	}
	if (static_cast<long long>(anchor.y) + minY < (-2147483647LL - 1) || static_cast<long long>(anchor.y) + maxY > 2147483647LL)
	{
		g_engine->m_console->AddLine("ERROR: Brush Y coordinates overflow", DevConsole::COLOR_ERROR);
		return false;
	}
	if (static_cast<long long>(anchor.z) + minZ < (-2147483647LL - 1) || static_cast<long long>(anchor.z) + maxZ > 2147483647LL)
	{
		g_engine->m_console->AddLine("ERROR: Brush Z coordinates overflow", DevConsole::COLOR_ERROR);
		return false;
	}

	for (int z = minZ; z <= maxZ; z++)
	{
		for (int y = minY; y <= maxY; y++)
		{
			for (int x = minX; x <= maxX; x++)
			{
				if (!ContainsOffset(x, y, z)) continue;
				if (m_settings.m_isHollow)
				{
					bool interior = x > minX && x < maxX && y > minY && y < maxY && z > minZ && z < maxZ;
					interior = interior && ContainsOffset(x - 1, y, z) && ContainsOffset(x + 1, y, z) && ContainsOffset(x, y - 1, z) && ContainsOffset(x, y + 1, z) && ContainsOffset(x, y, z - 1) && ContainsOffset(x, y, z + 1);
					if (interior) continue;
				}
				BlockHistoryChange change;
				change.m_globalCoords = IntVec3(anchor.x + x, anchor.y + y, anchor.z + z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					changes.clear();
					g_engine->m_console->AddLine("ERROR: Brush intersects unavailable blocks; load the region or move the brush", DevConsole::COLOR_ERROR);
					return false;
				}
				bool accepted = m_settings.m_maskedBlocks.empty();
				for (BlockState const& mask : m_settings.m_maskedBlocks)
				{
					if (IsGlobalMaskMatchingBlock(change.m_beforeChange, mask)) accepted = true;
				}
				if (!accepted) continue;
				if (m_settings.m_brushOperation == BrushOperation::ADD && change.m_beforeChange.m_blockID != AIR) continue;
				if (m_settings.m_brushOperation == BrushOperation::REMOVE && change.m_beforeChange.m_blockID == AIR) continue;
				if (m_settings.m_brushOperation == BrushOperation::REPLACE && !IsGlobalMaskMatchingBlock(change.m_beforeChange, m_settings.m_replaceSource)) continue;
				change.m_afterChange = m_settings.m_brushOperation == BrushOperation::REMOVE ? BlockState() : m_settings.m_brushPalette[GetPaletteIndex(change.m_globalCoords)];
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange)) changes.push_back(change);
			}
		}
	}
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::CanExecuteChanges(std::vector<BlockHistoryChange> const& changes)
{
	if (changes.empty())
	{
		g_engine->m_console->AddLine("ERROR: Brush has no changes to apply", DevConsole::COLOR_ERROR);
		return false;
	}
	if (!m_owner || !m_owner->m_historyManager)
	{
		g_engine->m_console->AddLine("ERROR: History manager is unavailable", DevConsole::COLOR_ERROR);
		return false;
	}
	WorldEditTransactionStack transaction;
	transaction.m_commandName = "brush";
	transaction.m_blockHistoryChanges = changes;
	if (!m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Brush transaction failed; preview may be stale or blocks unavailable", DevConsole::COLOR_ERROR);
		return false;
	}
	if (m_owner->m_selectionManager) m_owner->m_selectionManager->RequestSelectionExtraction();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
World* BrushSystem::GetWorld() const
{
	if (!m_owner)			return nullptr;
	if (!m_owner->m_game)	return nullptr;

	World* world = m_owner->m_game->m_world;
	return world;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::ContainsOffset(int x, int y, int z) const
{
	if (m_settings.m_brushShape == CUBE) return true;
	int radius = m_settings.m_radius;
	int distanceSquared = x * x + y * y;
	if (m_settings.m_brushShape == SPHERE) distanceSquared += z * z;
	return distanceSquared <= radius * radius;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
size_t BrushSystem::GetPaletteIndex(IntVec3 const& coords) const
{
	// Cycle through the palette in diagonal bands.
	long long paletteSize = static_cast<long long>(m_settings.m_brushPalette.size());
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