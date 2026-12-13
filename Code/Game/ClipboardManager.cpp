#include "Game/ClipboardManager.hpp"

#include "Game/TreeStamp.hpp"
#include "Game/CactusStamp.hpp"
#include "Game/MushroomStamp.hpp"
#include "Game/EditorSystem.hpp"
#include "Game/BlockRenderingUtils.hpp"
#include "Engine/Core/DevConsole.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/StringUtils.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager* g_clipboardManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager::ClipboardManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_clipboardManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
ClipboardManager::~ClipboardManager()
{
	UnsubscribeEvents();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("rotate", Command_rotate);
	g_engine->m_events->SubscribeEventCallbackFunction("flip", Command_flip);
	g_engine->m_events->SubscribeEventCallbackFunction("cut", Command_cut);
	g_engine->m_events->SubscribeEventCallbackFunction("copy", Command_copy);
	g_engine->m_events->SubscribeEventCallbackFunction("paste", Command_paste);
	g_engine->m_events->SubscribeEventCallbackFunction("clearclipboard", Command_clearclipboard);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::Render() const
{
	if (!m_owner) return;
	if (!m_owner->m_game) return;

	World* world = m_owner->m_game->m_world;
	if (!world) return;

	Player* player = m_owner->m_game->m_player;
	if (!player) return;

	if (!m_hasClipboard) return;
	if (!m_canShowPreview) return;

	BrushSystem* brushSystem = m_owner->m_brushSystem;
	if (brushSystem && brushSystem->IsEnabled()) return;

	IntVec3 dimensions = m_clipboard.m_dimensions;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)	return;

	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (m_clipboard.m_blockProperties.size() != expectedCount)			return;

	IntVec3 pasteOrigin = Chunk::GetGlobalCoords(player->m_position);
	if (m_owner->m_game->m_isImGUIShown && m_stampToolActive)
	{
		if (!m_hasStampTarget)											return;
		pasteOrigin = m_stampOrigin;
	}
	IntVec3 pasteMins = pasteOrigin + GetClipboardOffset();
	RenderClipboardPreview(*world, pasteMins);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::RenderClipboardPreview(World& world, IntVec3 const& pasteMins) const
{
	IntVec3 clipboardDimensions = m_clipboard.m_dimensions;
	size_t clipboardColumnCount = (size_t)clipboardDimensions.x * (size_t)clipboardDimensions.y;
	bool isStampPreview = m_owner->m_game->m_isImGUIShown && m_stampToolActive;
	size_t clipboardCopiedBiomeCount = m_overridePasteBiome && !isStampPreview ? m_clipboardBiomes.size() : 0;
	if (clipboardCopiedBiomeCount != 0 && clipboardCopiedBiomeCount != clipboardColumnCount)	return;

	ClipboardPreviewData clipboardRenderingData;
	BuildClipboardPreviewBiomes(world, pasteMins, clipboardRenderingData);
	BuildClipboardPreviewBlocks(world, pasteMins, clipboardRenderingData);
	DrawClipboardPreview(world, clipboardRenderingData);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::BuildClipboardPreviewBiomes(World& world, IntVec3 const& pasteMins, ClipboardPreviewData& out_preview) const
{
	if (!m_owner) return;
	if (!m_owner->m_game) return;

	bool isEditorOpen = m_owner->m_game->m_isImGUIShown;
	bool isStampPreviewActive = isEditorOpen && m_stampToolActive;
	bool shouldOverridePasteBiome = m_overridePasteBiome && !isStampPreviewActive;

	IntVec3 dimensions = m_clipboard.m_dimensions;
	out_preview.m_pasteBiomes.resize((size_t)dimensions.x * dimensions.y, BiomeType::UNKNOWN);

	for (int y = 0; y < dimensions.y; y++)
	{
		for (int x = 0; x < dimensions.x; x++)
		{
			IntVec3 coords = pasteMins + IntVec3(x, y, 0);
			Chunk* chunk = world.GetChunkAtCoords(Chunk::GetChunkCoords(coords));
			if (!chunk)			continue;

			TerrainColumnData const* column = chunk->GetTerrainColumnData(coords);
			if (!column)		continue;

			int index = x + dimensions.x * y;
			BiomeType destinationBiomeType = column->m_biomeType;
			out_preview.m_pasteBiomes[index] = GetPasteBiome(index, destinationBiomeType, shouldOverridePasteBiome);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::BuildClipboardPreviewBlocks(World& world, IntVec3 const& pasteMins, ClipboardPreviewData& out_preview) const
{
	bool isStampPreview = m_owner->m_game->m_isImGUIShown && m_stampToolActive;
	IntVec3 dimensions = m_clipboard.m_dimensions;
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int columnIndex = x + dimensions.x * y;
				int blockStateIndex = columnIndex + dimensions.x * dimensions.y * z;
				BlockState const& state = m_clipboard.m_blockProperties[blockStateIndex];
				if (isStampPreview && state.m_blockID == AIR)			continue;

				BiomeType biome = BiomeType::UNKNOWN;
				if (!out_preview.m_pasteBiomes.empty())
				{
					biome = out_preview.m_pasteBiomes[columnIndex];
				}

				IntVec3 clipboardCoords = IntVec3(x, y, z);
				AddClipboardPreviewBlock(world, pasteMins + clipboardCoords, state, biome, out_preview);
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::AddClipboardPreviewBlock(World& world, IntVec3 const& coords, BlockState const& state, BiomeType biome, ClipboardPreviewData& out_preview) const
{
	BlockHistoryChange change;
	change.m_globalCoords = coords;
	change.m_afterChange = state;
	if (!world.GetBlockState(coords, change.m_beforeChange))
	{
		if (state.m_blockID == AIR) return;

		change.m_beforeChange = state;
		biome = BiomeType::UNKNOWN;
	}
	if (biome != BiomeType::UNKNOWN && state.m_blockID != AIR)
	{
		ApplyBiomeRule(biome, change.m_afterChange);
	}
	if (change.m_beforeChange.m_blockID == AIR && change.m_afterChange.m_blockID == AIR) return;

	out_preview.m_changes.push_back(change);
	if (out_preview.m_detailedBlockCount >= MAX_PREVIEW_BLOCKS) return;

	BlockState const& visibleBlock = change.m_afterChange.m_blockID == AIR ? change.m_beforeChange : change.m_afterChange;
	SpriteSheet const* sheet = world.GetBlockSpriteSheet(visibleBlock.m_blockID);
	if (!sheet || sheet->GetSpritesPerRow() <= 0 || sheet->GetSpritesPerColumn() <= 0) return;

	bool isStampPreview = m_owner->m_game->m_isImGUIShown && m_stampToolActive;
	bool showBiomeAppearance = biome != BiomeType::UNKNOWN && change.m_afterChange.m_blockID != AIR
		&& (!AreBlockStatesEqual(state, change.m_afterChange) || (!isStampPreview && m_overridePasteBiome && !m_clipboardBiomes.empty()));
	AddClipboardPreviewMesh(world, change, biome, *sheet, showBiomeAppearance, out_preview);
	out_preview.m_detailedBlockCount++;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::AddClipboardPreviewMesh(World& world, BlockHistoryChange const& change, BiomeType biome, SpriteSheet const& sheet, bool showBiomeAppearance, ClipboardPreviewData& preview) const
{
	size_t meshIndex = 0;
	while (meshIndex < preview.m_meshes.size())
	{
		if (preview.m_meshes[meshIndex].m_spriteSheet == &sheet) break;
		meshIndex++;
	}

	float const meshOffset = 0.002f;
	if (meshIndex == preview.m_meshes.size()) preview.m_meshes.emplace_back();
	ClipboardPreviewMesh& mesh = preview.m_meshes[meshIndex];
	mesh.m_spriteSheet = &sheet;
	IntVec3 const& coords = change.m_globalCoords;
	Vec3 mins = Vec3((float)coords.x - meshOffset, (float)coords.y - meshOffset, (float)coords.z - meshOffset);
	Vec3 maxs = Vec3((float)coords.x + 1.f + meshOffset, (float)coords.y + 1.f + meshOffset, (float)coords.z + 1.f + meshOffset);
	AABB3 bounds = AABB3(mins, maxs);
	BlockState const& state = change.m_afterChange.m_blockID == AIR ? change.m_beforeChange : change.m_afterChange;
	size_t firstVertex = mesh.m_vertices.size();
	size_t firstOverlayVertex = mesh.m_overlayVertices.size();
	BlockRenderingUtils::AddPreviewBlock(world, state, biome, sheet, bounds, mesh.m_vertices, mesh.m_indices, mesh.m_overlayVertices, mesh.m_overlayIndices);
	if (showBiomeAppearance) return;

	Rgba8 color = BlockRenderingUtils::GetPreviewChangeColor(change);
	for (size_t index = firstVertex; index < mesh.m_vertices.size(); index++)
	{
		mesh.m_vertices[index].m_color = color;
	}
	for (size_t index = firstOverlayVertex; index < mesh.m_overlayVertices.size(); index++)
	{
		mesh.m_overlayVertices[index].m_color = color;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::DrawClipboardPreview(World& world, ClipboardPreviewData const& out_preview) const
{
	if (out_preview.m_changes.size() > MAX_PREVIEW_BLOCKS)
	{
		BlockRenderingUtils::RenderBlockPreview(&world, out_preview.m_changes, MAX_PREVIEW_BLOCKS);
		return;
	}
	if (out_preview.m_meshes.empty())		return;

	g_engine->m_renderer->BindShader(nullptr);
	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8(255, 255, 255, 110));
	g_engine->m_renderer->SetBlendMode(BlendMode::ALPHA);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_ONLY_LESS_EQUAL);
	g_engine->m_renderer->SetRasterizerMode(RasterizerMode::SOLID_CULL_BACK);

	for (ClipboardPreviewMesh const& mesh : out_preview.m_meshes)
	{
		g_engine->m_renderer->BindTexture(&mesh.m_spriteSheet->GetTexture());
		BlockRenderingUtils::DrawPreviewMesh(mesh.m_vertices, mesh.m_indices);
		BlockRenderingUtils::DrawPreviewMesh(mesh.m_overlayVertices, mesh.m_overlayIndices);
	}

	g_engine->m_renderer->SetModelConstants(Mat44(), Rgba8::WHITE);
	g_engine->m_renderer->BindTexture(nullptr);
	g_engine->m_renderer->SetDepthMode(DepthMode::READ_WRITE_LESS_EQUAL);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_cut()
{
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (!selectionManager) return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager) return;

	Player* player = m_owner->m_game->m_player;
	if (!player)						return;

	World* world = m_owner->m_game->m_world;
	if (!world)							return;

	selectionManager->ExtractSelection();
	BlockSelection const* selection = selectionManager->GetExtractedSelection();
	if (!selection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to cut", DevConsole::COLOR_ERROR);
		return;
	}

	WorldEditTransactionStack transaction;
	transaction.m_commandName = "cut";
	IntVec3 dimensions = selection->m_dimensions;
	BlockState airState;

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				BlockHistoryChange change;
				change.m_globalCoords = selection->m_sourceWorldMins + IntVec3(x, y, z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Cut failed: source block unavailable", DevConsole::COLOR_ERROR);
					return;
				}
				change.m_afterChange = airState;
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	if (!transaction.m_blockHistoryChanges.empty())
	{
		historyManager->ExecuteTransaction(std::move(transaction));
		if (transaction.HasChanges())
		{
			g_engine->m_console->AddLine("ERROR: Cut transaction failed", DevConsole::COLOR_ERROR);
			return;
		}
	}

	// Clipboard history is intentionally not part of this world-block undo phase.
	SetClipboard(*selection, Chunk::GetGlobalCoords(player->m_position));
	selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine("Selection cut to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_copy()
{
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (!selectionManager) return;

	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	selectionManager->ExtractSelection();
	BlockSelection const* blockSelection = selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to copy", DevConsole::COLOR_ERROR);
		return;
	}

	SetClipboard(*blockSelection, Chunk::GetGlobalCoords(player->m_position));

	RecordClipboardAction("Copy selection");
	g_engine->m_console->AddLine("Selection copied to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_clearclipboard()
{
	m_entries.clear();
	m_clipboardBiomes.clear();

	m_activeEntry			= -1;
	m_hasClipboard			= false;
	m_canShowPreview		= false;
	m_copyPlayerOrigin		= IntVec3::ZERO;
	m_clipboard				= BlockSelection();

	if (!m_owner)		return;
	
	RecordClipboardAction("Clear clipboard");
	g_engine->m_console->AddLine("Clipboard cleared", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::RecordClipboardAction(std::string const& action)
{
	if (!m_owner) return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager) return;

	historyManager->RecordAction(action);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetBiomeRules(std::map<BiomeType, std::vector<ClipboardBiomeRule>> const& rules)
{
	m_biomeRules = rules;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BiomeType ClipboardManager::GetPasteBiome(int columnIndex, BiomeType destinationBiome, bool overrideBiome) const
{
	return overrideBiome && !m_clipboardBiomes.empty() ? m_clipboardBiomes[columnIndex] : destinationBiome;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::ApplyBiomeRule(BiomeType biome, BlockState& state) const
{
	std::map<BiomeType, std::vector<ClipboardBiomeRule>>::const_iterator biomeRules = m_biomeRules.find(biome);
	if (biomeRules == m_biomeRules.end()) return;

	BlockMetadata defaultMetadata;
	BlockMetadata const& source = state.m_hasMetadata ? state.m_metadata : defaultMetadata;
	for (ClipboardBiomeRule const& rule : biomeRules->second)
	{
		BlockState const& fromBlockState = rule.m_fromBlock;
		if (state.m_blockID != fromBlockState.m_blockID || state.m_variant != fromBlockState.m_variant)								continue;
		if (fromBlockState.m_hasMetadata)
		{
			BlockMetadata const& filter = fromBlockState.m_metadata;
			if (filter.m_hasTintOverride && (!source.m_hasTintOverride || !(source.m_tint == filter.m_tint)))	continue;
			if (source.m_localNorthRotation != filter.m_localNorthRotation)										continue;
			if (source.m_localEastRotation != filter.m_localEastRotation)										continue;
			if (source.m_localSouthRotation != filter.m_localSouthRotation)										continue;
			if (source.m_localWestRotation != filter.m_localWestRotation)										continue;
			if (source.m_localTopRotation != filter.m_localTopRotation)											continue;
			if (source.m_localBottomRotation != filter.m_localBottomRotation)									continue;
		}

		BlockState const& toBlockState = rule.m_toBlock;
		state.m_blockID = toBlockState.m_blockID;
		state.m_variant = toBlockState.m_variant;
		if (!toBlockState.m_hasMetadata)					return;

		BlockMetadata metadata = source;
		BlockMetadata const& overrides		= toBlockState.m_metadata;
		metadata.m_localNorthRotation		= overrides.m_localNorthRotation;
		metadata.m_localEastRotation		= overrides.m_localEastRotation;
		metadata.m_localSouthRotation		= overrides.m_localSouthRotation;
		metadata.m_localWestRotation		= overrides.m_localWestRotation;
		metadata.m_localTopRotation			= overrides.m_localTopRotation;
		metadata.m_localBottomRotation		= overrides.m_localBottomRotation;
		if (overrides.m_hasTintOverride)
		{
			metadata.m_hasTintOverride = true;
			metadata.m_tint = overrides.m_tint;
		}
		state.m_hasMetadata = true;
		state.m_metadata = metadata;
		return;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_paste(IntVec3 const& pastePlayerOrigin)
{
	OnCommand_paste(pastePlayerOrigin, m_overridePasteBiome);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_paste(IntVec3 const& pastePlayerOrigin, bool canOverrideBiome, bool isStamp)
{
	if (!m_owner)					return;
	if (!m_owner->m_game)			return;

	World* world = m_owner->m_game->m_world;
	if (!world)						return;

	if (!m_hasClipboard) return;

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (!historyManager)
	{
		g_engine->m_console->AddLine("ERROR: History manager is unavailable", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 dimensions = m_clipboard.m_dimensions;
	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)	return;
	if (m_clipboard.m_blockProperties.size() != expectedCount)			return;

	IntVec3 pasteMins = pastePlayerOrigin + GetClipboardOffset();
	WorldEditTransactionStack transaction;
	transaction.m_commandName = isStamp ? "stamp" : "paste";

	std::vector<BiomeType> pasteBiomes;
	size_t copiedBiomeCount = canOverrideBiome ? m_clipboardBiomes.size() : 0;
	if (copiedBiomeCount != 0 || !m_biomeRules.empty())
	{
		size_t columnCount = (size_t)dimensions.x * (size_t)dimensions.y;
		if (copiedBiomeCount != 0 && copiedBiomeCount != columnCount) return;
		if (!m_biomeRules.empty()) pasteBiomes.reserve(columnCount);
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				BiomeHistoryChange change;
				change.m_globalCoords = pasteMins + IntVec3(x, y, 0);
				Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(change.m_globalCoords));
				TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(change.m_globalCoords) : nullptr;
				if (!column)
				{
					g_engine->m_console->AddLine("ERROR: Paste failed: destination biome unavailable", DevConsole::COLOR_ERROR);
					return;
				}
				change.m_beforeChange = column->m_biomeType;
				change.m_afterChange = GetPasteBiome(x + dimensions.x * y, change.m_beforeChange, canOverrideBiome);
				if (!m_biomeRules.empty()) pasteBiomes.push_back(change.m_afterChange);
				if (change.m_beforeChange != change.m_afterChange) transaction.m_biomeHistoryChanges.push_back(change);
			}
		}
	}

	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int index = x + dimensions.x * y + dimensions.x * dimensions.y * z;
				if (isStamp && m_clipboard.m_blockProperties[index].m_blockID == AIR) continue;
				
				BlockHistoryChange change;
				change.m_globalCoords = pasteMins + IntVec3(x, y, z);
				if (!world->GetBlockState(change.m_globalCoords, change.m_beforeChange))
				{
					g_engine->m_console->AddLine("ERROR: Paste failed: destination block unavailable", DevConsole::COLOR_ERROR);
					return;
				}
				change.m_afterChange = m_clipboard.m_blockProperties[index];
				if (!pasteBiomes.empty())
				{
					ApplyBiomeRule(pasteBiomes[x + dimensions.x * y], change.m_afterChange);
				}
				if (!AreBlockStatesEqual(change.m_beforeChange, change.m_afterChange))
				{
					transaction.m_blockHistoryChanges.push_back(change);
				}
			}
		}
	}

	if (transaction.m_blockHistoryChanges.empty() && transaction.m_biomeHistoryChanges.empty())
	{
		g_engine->m_console->AddLine("Paste made no block or biome changes", DevConsole::COLOR_INFO_MINOR);
		return;
	}

	historyManager->ExecuteTransaction(std::move(transaction));
	if (transaction.HasChanges())
	{
		g_engine->m_console->AddLine("ERROR: Paste transaction failed", DevConsole::COLOR_ERROR);
		return;
	}

	SelectionManager* selectionManager = m_owner->m_selectionManager;
	if (selectionManager)
	{
		selectionManager->RequestSelectionExtraction();
	}
	g_engine->m_console->AddLine(Stringf("Selection pasted at x=%i, y=%i, z=%i", pastePlayerOrigin.x, pastePlayerOrigin.y, pastePlayerOrigin.z), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::HasClipboard() const
{
	return m_hasClipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BlockSelection const& ClipboardManager::GetClipboard() const
{
	return m_clipboard;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::FlipClipboard(char flipDirection)
{
	if (!m_hasClipboard) return;
	if (flipDirection != 'x' && flipDirection != 'y' && flipDirection != 'z') return;

	BlockSelection originalClipboard = m_clipboard;
	BlockSelection flippedClipboard = originalClipboard;

	IntVec3 dimensions = originalClipboard.m_dimensions;

	// Flip block contents
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int sourceX = x;
				int sourceY = y;
				int sourceZ = z;

				if (flipDirection == 'x')
				{
					sourceX = dimensions.x - 1 - x;
				}
				else if (flipDirection == 'y')
				{
					sourceY = dimensions.y - 1 - y;
				}
				else if (flipDirection == 'z')
				{
					sourceZ = dimensions.z - 1 - z;
				}

				int sourceIndex = sourceX + (dimensions.x * sourceY) + (dimensions.x * dimensions.y * sourceZ);
				int destinationIndex = x + (dimensions.x * y) + (dimensions.x * dimensions.y * z);

				flippedClipboard.m_blockProperties[destinationIndex] = originalClipboard.m_blockProperties[sourceIndex];
			}
		}
	}

	// Mirror the clipboard's position around the player's copy origin.
	IntVec3 oldMins = originalClipboard.m_sourceWorldMins;
	IntVec3 oldMaxs = originalClipboard.m_sourceWorldMaxs;

	IntVec3 newMins = oldMins;
	IntVec3 newMaxs = oldMaxs;

	if (flipDirection == 'x')
	{
		newMins.x = (2 * m_copyPlayerOrigin.x) - oldMaxs.x;
		newMaxs.x = (2 * m_copyPlayerOrigin.x) - oldMins.x;
	}
	else if (flipDirection == 'y')
	{
		newMins.y = (2 * m_copyPlayerOrigin.y) - oldMaxs.y;
		newMaxs.y = (2 * m_copyPlayerOrigin.y) - oldMins.y;
	}
	else if (flipDirection == 'z')
	{
		newMins.z = (2 * m_copyPlayerOrigin.z) - oldMaxs.z;
		newMaxs.z = (2 * m_copyPlayerOrigin.z) - oldMins.z;
	}

	flippedClipboard.m_sourceWorldMins = newMins;
	flippedClipboard.m_sourceWorldMaxs = newMaxs;

	if (m_clipboardBiomes.size() == (size_t)dimensions.x * (size_t)dimensions.y)
	{
		std::vector<BiomeType> biomes = m_clipboardBiomes;
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int sourceX = flipDirection == 'x' ? dimensions.x - 1 - x : x;
				int sourceY = flipDirection == 'y' ? dimensions.y - 1 - y : y;
				m_clipboardBiomes[x + dimensions.x * y] = biomes[sourceX + dimensions.x * sourceY];
			}
		}
	}
	m_clipboard = flippedClipboard;
	RefreshEntryImage();
	RecordClipboardAction(Stringf("Flip clipboard on %c", flipDirection));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::RotateClipboard(int degrees)
{
	if (!m_hasClipboard) return;
	if (degrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}
	int rotationDegrees = ((degrees % 360) + 360) % 360;
	if (rotationDegrees == 0) return;

	BlockSelection originalClipboard = m_clipboard;
	BlockSelection rotatedClipboard = originalClipboard;

	IntVec3 oldDimensions = originalClipboard.m_dimensions;
	IntVec3 newDimensions = oldDimensions;

	if (rotationDegrees == 90 || rotationDegrees == 270)
	{
		newDimensions.x = oldDimensions.y;
		newDimensions.y = oldDimensions.x;
	}

	rotatedClipboard.m_dimensions = newDimensions;
	rotatedClipboard.m_blockProperties.clear();
	rotatedClipboard.m_blockProperties.resize(newDimensions.x * newDimensions.y * newDimensions.z);

	// Rotate block contents
	for (int z = 0; z < oldDimensions.z; z++)
	{
		for (int y = 0; y < oldDimensions.y; y++)
		{
			for (int x = 0; x < oldDimensions.x; x++)
			{
				int sourceIndex = x + (oldDimensions.x * y) + (oldDimensions.x * oldDimensions.y * z);
				int destinationX = x;
				int destinationY = y;

				if (rotationDegrees == 90)
				{
					destinationX = y;
					destinationY = oldDimensions.x - 1 - x;
				}
				else if (rotationDegrees == 180)
				{
					destinationX = oldDimensions.x - 1 - x;
					destinationY = oldDimensions.y - 1 - y;
				}
				else if (rotationDegrees == 270)
				{
					destinationX = oldDimensions.y - 1 - y;
					destinationY = x;
				}

				int destinationIndex = destinationX + (newDimensions.x * destinationY) + (newDimensions.x * newDimensions.y * z);
				rotatedClipboard.m_blockProperties[destinationIndex] = originalClipboard.m_blockProperties[sourceIndex];
			}
		}
	}

	// Rotate clipboard position around the player's copy origin.
	IntVec3 oldOffset = originalClipboard.m_sourceWorldMins - m_copyPlayerOrigin;
	IntVec3 newOffset = oldOffset;

	if (rotationDegrees == 270)
	{
		newOffset.x = -(oldOffset.y + oldDimensions.y - 1);
		newOffset.y = oldOffset.x;
	}
	else if (rotationDegrees == 180)
	{
		newOffset.x = -(oldOffset.x + oldDimensions.x - 1);
		newOffset.y = -(oldOffset.y + oldDimensions.y - 1);
	}
	else if (rotationDegrees == 90)
	{
		newOffset.x = oldOffset.y;
		newOffset.y = -(oldOffset.x + oldDimensions.x - 1);
	}

	IntVec3 newMins = m_copyPlayerOrigin + newOffset;
	IntVec3 newMaxs = IntVec3(newMins.x + newDimensions.x - 1, newMins.y + newDimensions.y - 1, newMins.z + newDimensions.z - 1);

	rotatedClipboard.m_sourceWorldMins = newMins;
	rotatedClipboard.m_sourceWorldMaxs = newMaxs;

	if (m_clipboardBiomes.size() == (size_t)oldDimensions.x * (size_t)oldDimensions.y)
	{
		std::vector<BiomeType> biomes = m_clipboardBiomes;
		for (int y = 0; y < oldDimensions.y; y++)
		{
			for (int x = 0; x < oldDimensions.x; x++)
			{
				int destinationX = x;
				int destinationY = y;
				if (rotationDegrees == 90)
				{
					destinationX = y;
					destinationY = oldDimensions.x - 1 - x;
				}
				else if (rotationDegrees == 180)
				{
					destinationX = oldDimensions.x - 1 - x;
					destinationY = oldDimensions.y - 1 - y;
				}
				else if (rotationDegrees == 270)
				{
					destinationX = oldDimensions.y - 1 - y;
					destinationY = x;
				}
				m_clipboardBiomes[destinationX + newDimensions.x * destinationY] = biomes[x + oldDimensions.x * y];
			}
		}
	}
	m_clipboard = rotatedClipboard;
	RefreshEntryImage();
	RecordClipboardAction(Stringf("Rotate clipboard %i degrees", degrees));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::MoveClipboard(IntVec3 const& moveOffset)
{
	if (!m_hasClipboard)				return;
	if (moveOffset == IntVec3::ZERO)	return;
	m_clipboard.m_sourceWorldMins = m_clipboard.m_sourceWorldMins + moveOffset;
	m_clipboard.m_sourceWorldMaxs = m_clipboard.m_sourceWorldMaxs + moveOffset;
	RecordClipboardAction(Stringf("Move clipboard by (%i, %i, %i)", moveOffset.x, moveOffset.y, moveOffset.z));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetClipboard(BlockSelection const& blockSelectionClipboard)
{
	if (!m_owner)					return;
	if (!m_owner->m_game)			return;
	
	Player* player = m_owner->m_game->m_player;
	if (!player)					return;

	IntVec3 clipboardOriginCoords = Chunk::GetGlobalCoords(player->m_position);
	SetClipboard(blockSelectionClipboard, clipboardOriginCoords);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_cut(EventArgs& args)
{
	UNUSED(args);
	ClipboardManager* clipboardManager = g_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	clipboardManager->OnCommand_cut();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_copy(EventArgs& args)
{
	UNUSED(args);
	ClipboardManager* clipboardManager = g_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}

	clipboardManager->OnCommand_copy();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_clearclipboard(EventArgs& args)
{
	UNUSED(args);
	ClipboardManager* clipboardManager = g_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}
	clipboardManager->OnCommand_clearclipboard();
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_paste(EventArgs& args)
{
	ClipboardManager* clipboardManager = g_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager does not exist", DevConsole::COLOR_ERROR);
		return true;
	}
	clipboardManager->OnCommand_paste(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_paste(EventArgs& args)
{
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: Editor System does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 pastePlayerPosition;
	if (!args.HasKey("x") && !args.HasKey("y") && !args.HasKey("z"))
	{
		pastePlayerPosition = Chunk::GetGlobalCoords(player->m_position);
	}
	else if (args.HasKey("x") && args.HasKey("y") && args.HasKey("z"))
	{
		int x = args.GetValue("x", 0);
		int y = args.GetValue("y", 0);
		int z = args.GetValue("z", 0);

		pastePlayerPosition = IntVec3(x, y, z);
	}
	else
	{
		g_engine->m_console->AddLine("ERROR: Either xyz values must be set as parameters or omitted", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: paste [biomeoverride=true/false]", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: paste x=12 y=10 z=5 [biomeoverride=true/false]", DevConsole::COLOR_ERROR);
		return;
	}

	bool overrideBiome = m_overridePasteBiome;
	if (args.HasKey("biomeoverride"))
	{
		std::string value = args.GetValue("biomeoverride", std::string());
		if (value != "true" && value != "false")
		{
			g_engine->m_console->AddLine("ERROR: biomeoverride must be true or false", DevConsole::COLOR_ERROR);
			return;
		}
		overrideBiome = value == "true";
	}

	OnCommand_paste(pastePlayerPosition, overrideBiome);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_flip(EventArgs& args)
{
	if (!HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Copy a selection before using flip", DevConsole::COLOR_ERROR);
		return;
	}
	char direction = args.GetValue("flip", ' ');
	if (direction != 'x' && direction != 'y' && direction != 'z')
	{
		g_engine->m_console->AddLine("Usage: flip flip=x (or y, z)", DevConsole::COLOR_ERROR);
		return;
	}
	FlipClipboard(direction);
	g_engine->m_console->AddLine(Stringf("Flipped clipboard on the %c axis", direction), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_rotate(EventArgs& args)
{
	if (!HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Copy a selection before using rotate", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("rotate"))
	{
		g_engine->m_console->AddLine("Usage: rotate rotate=90", DevConsole::COLOR_ERROR);
		return;
	}
	int degrees = args.GetValue("rotate", 0);
	if (degrees % 90 != 0)
	{
		g_engine->m_console->AddLine("ERROR: Rotation must be a multiple of 90 degrees", DevConsole::COLOR_ERROR);
		return;
	}
	RotateClipboard(degrees);
	g_engine->m_console->AddLine(Stringf("Rotated clipboard %i degrees clockwise", degrees), DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_flip(EventArgs& args)
{
	UNUSED(args);
	ClipboardManager* clipboardManager = g_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	clipboardManager->OnCommand_flip(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool ClipboardManager::Command_rotate(EventArgs& args)
{
	UNUSED(args);
	ClipboardManager* clipboardManager = g_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: g_clipboardManager is not instantiated", DevConsole::COLOR_ERROR);
		return true;
	}

	clipboardManager->OnCommand_rotate(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetClipboard(BlockSelection const& selection, IntVec3 const& copyOrigin)
{
	IntVec3 dimensions = selection.m_dimensions;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0) return;
	size_t count = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (selection.m_blockProperties.size() != count) return;
	std::vector<BiomeType> biomes;
	CopySelectionBiomes(selection, biomes);

	m_entries.emplace_back();
	SelectEntry((int)m_entries.size() - 1);
	m_clipboardBiomes.swap(biomes);
	m_clipboard = selection;
	m_copyPlayerOrigin = copyOrigin;
	m_hasClipboard = true;
	RefreshEntryImage();
	m_canShowPreview = true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::CopySelectionBiomes(BlockSelection const& selection, std::vector<BiomeType>& biomes) const
{
	biomes.clear();
	if (!m_owner) return;
	if (!m_owner->m_game) return;

	World* world = m_owner->m_game->m_world;
	if (!world) return;

	IntVec3 dimensions = selection.m_dimensions;
	for (int y = 0; y < dimensions.y; y++)
	{
		for (int x = 0; x < dimensions.x; x++)
		{
			IntVec3 coords = selection.m_sourceWorldMins + IntVec3(x, y, 0);
			Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(coords));
			if (!chunk)
			{
				biomes.clear();
				return;
			}

			TerrainColumnData const* column = chunk->GetTerrainColumnData(coords);
			if (!column)
			{
				biomes.clear();
				return;
			}
			biomes.push_back(column->m_biomeType);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("rotate", Command_rotate);

	g_engine->m_events->UnSubscribeEventCallbackFunction("flip", Command_flip);

	g_engine->m_events->UnSubscribeEventCallbackFunction("cut", Command_cut);
	g_engine->m_events->UnSubscribeEventCallbackFunction("copy", Command_copy);
	g_engine->m_events->UnSubscribeEventCallbackFunction("paste", Command_paste);
	g_engine->m_events->UnSubscribeEventCallbackFunction("clearclipboard", Command_clearclipboard);
}
//--------------------------------------------------------------------------------------------------------------------------------------------------
IntVec3 ClipboardManager::GetClipboardOffset() const
{
	return m_clipboard.m_sourceWorldMins - m_copyPlayerOrigin;
}

//-------------------------------------------------------------------------
IntVec3 const& ClipboardManager::GetCopyOrigin() const
{
	return m_copyPlayerOrigin;
}

//-------------------------------------------------------------------------
std::vector<BiomeType> const& ClipboardManager::GetClipboardBiomes() const
{
	return m_clipboardBiomes;
}

//-------------------------------------------------------------------------
void ClipboardManager::SetClipboardBiomes(std::vector<BiomeType> const& biomes)
{
	if (!m_hasClipboard)
	{
		g_engine->m_console->AddLine("ERROR: No clipboard selection to set biomes on", DevConsole::COLOR_ERROR);
		return;
	}

	size_t columnCount = (size_t)m_clipboard.m_dimensions.x * m_clipboard.m_dimensions.y;
	if (!biomes.empty() && biomes.size() != columnCount)
	{
		g_engine->m_console->AddLine("ERROR: Clipboard biome count does not match the selection", DevConsole::COLOR_ERROR);
		return;
	}

	for (BiomeType biome : biomes)
	{
		if ((int)biome < 0 || (int)biome >= (int)BiomeType::NUM_BIOME_TYPES)
		{
			g_engine->m_console->AddLine("ERROR: Invalid clipboard biome", DevConsole::COLOR_ERROR);
			return;
		}
	}
	m_clipboardBiomes = biomes;
}

//-------------------------------------------------------------------------
int ClipboardManager::GetEntryCount() const
{
	return (int)m_entries.size();
}

//-------------------------------------------------------------------------
int ClipboardManager::GetActiveEntry() const
{
	return m_activeEntry;
}

//-------------------------------------------------------------------------
ClipboardImage const& ClipboardManager::GetEntryImage(int index) const
{
	return m_entries[index].m_image;
}

//-------------------------------------------------------------------------
void ClipboardManager::SelectEntry(int index)
{
	if (index == m_activeEntry || index < 0 || index >= GetEntryCount()) return;
	if (m_activeEntry >= 0)
	{
		ClipboardEntry& previous = m_entries[m_activeEntry];
		previous.m_selection = std::move(m_clipboard);
		previous.m_biomes.swap(m_clipboardBiomes);
		previous.m_origin = m_copyPlayerOrigin;
	}

	ClipboardEntry& entry = m_entries[index];
	m_clipboard = std::move(entry.m_selection);
	m_clipboardBiomes.swap(entry.m_biomes);
	m_copyPlayerOrigin = entry.m_origin;
	m_activeEntry = index;
}

//-------------------------------------------------------------------------
void ClipboardManager::RemoveActiveEntry()
{
	if (m_activeEntry < 0) return;
	if (GetEntryCount() == 1)
	{
		OnCommand_clearclipboard();
		return;
	}
	int removed = m_activeEntry;
	m_entries.erase(m_entries.begin() + removed);
	m_activeEntry = -1;
	m_clipboardBiomes.clear();
	SelectEntry(removed < GetEntryCount() ? removed : removed - 1);
}

//-------------------------------------------------------------------------
void ClipboardManager::RefreshEntryImage()
{
	if (m_activeEntry < 0) return;
	ClipboardImage& image = m_entries[m_activeEntry].m_image;
	IntVec3 size = m_clipboard.m_dimensions;
	int longest = size.x > size.y ? size.x : size.y;
	if (size.z > longest) longest = size.z;
	int stride = (longest - 1) / 12 + 1;
	IntVec3 grid((size.x - 1) / stride + 1, (size.y - 1) / stride + 1, (size.z - 1) / stride + 1);
	image.m_clipboardSize = grid;
	image.m_blocks.assign((size_t)grid.x * grid.y * grid.z, BlockState());
	// Retain occupied cells even when a thin feature falls between samples.
	for (int z = 0; z < size.z; z++)
	{
		for (int y = 0; y < size.y; y++)
		{
			for (int x = 0; x < size.x; x++)
			{
				size_t index = x + (size_t)size.x * (y + (size_t)size.y * z);
				BlockState const& block = m_clipboard.m_blockProperties[index];
				if (block.m_blockID == AIR) continue;
				int cell = x / stride + grid.x * (y / stride + grid.y * (z / stride));
				image.m_blocks[cell] = block;
			}
		}
	}
}


//-------------------------------------------------------------------------
void ClipboardManager::GenerateStamp(int preset)
{
	TreeStamp stamp;
	if (preset < 0 || preset > 15) return;
	if (preset <= 12)
	{
		stamp = CreateTreeStamp((TreeType)(preset + 1));
	}
	else if (preset == 13)
	{
		CactusStamp cactus = CreateCactusStamp(3);
		for (CactusStampBlock const& block : cactus.m_blocks) stamp.m_blocks.push_back({ block.m_localCoords, block.m_blockID, 0 });
	}
	else
	{
		MushroomStamp mushroom = CreateMushroomStamp(preset == 14 ? MushroomType::RED : MushroomType::BROWN);
		for (MushroomStampBlock const& block : mushroom.m_blocks) stamp.m_blocks.push_back({ block.m_localCoords, block.m_blockID, block.m_variant });
	}
	if (stamp.m_blocks.empty()) return;
	IntVec3 mins = stamp.m_blocks.front().m_localCoords;
	IntVec3 maxs = mins;
	for (TreeStampBlock const& block : stamp.m_blocks)
	{
		IntVec3 coords = block.m_localCoords;
		if (coords.x < mins.x) mins.x = coords.x;
		if (coords.y < mins.y) mins.y = coords.y;
		if (coords.z < mins.z) mins.z = coords.z;
		if (coords.x > maxs.x) maxs.x = coords.x;
		if (coords.y > maxs.y) maxs.y = coords.y;
		if (coords.z > maxs.z) maxs.z = coords.z;
	}
	BlockSelection selection;
	IntVec3 size = maxs - mins + IntVec3(1, 1, 1);
	selection.m_dimensions = size;
	selection.m_sourceWorldMins = mins;
	selection.m_sourceWorldMaxs = maxs;
	selection.m_blockProperties.resize((size_t)size.x * size.y * size.z);
	for (TreeStampBlock const& block : stamp.m_blocks)
	{
		IntVec3 coords = block.m_localCoords - mins;
		BlockState& state = selection.m_blockProperties[coords.x + size.x * (coords.y + size.y * coords.z)];
		state.m_blockID = block.m_blockID;
		state.m_variant = block.m_variant;
	}
	SetClipboard(selection, IntVec3::ZERO);
	m_clipboardBiomes.clear();
}
