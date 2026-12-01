#include "Game/ClipboardManager.hpp"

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
	if (!m_hasClipboard)												return;
	if (!m_canShowPreview)												return;
	if (!m_owner)														return;
	if (!m_owner->m_game)												return;

	World* world = m_owner->m_game->m_world;
	if (!world)															return;

	BrushSystem* brushSystem = m_owner->m_brushSystem;
	if (brushSystem && brushSystem->IsEnabled())						return;

	Player* player = m_owner->m_game->m_player;
	if (!player)														return;

	IntVec3 dimensions = m_clipboard.m_dimensions;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)	return;

	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (m_clipboard.m_blockProperties.size() != expectedCount)			return;

	IntVec3 pasteOrigin = Chunk::GetGlobalCoords(player->m_position);
	IntVec3 pasteMins = pasteOrigin + GetClipboardOffset();
	RenderClipboardPreview(*world, pasteMins);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::RenderClipboardPreview(World& world, IntVec3 const& pasteMins) const
{
	IntVec3 dimensions = m_clipboard.m_dimensions;
	size_t columnCount = (size_t)dimensions.x * (size_t)dimensions.y;
	size_t copiedBiomeCount = m_overridePasteBiome ? m_clipboardBiomes.size() : 0;
	if (copiedBiomeCount != 0 && copiedBiomeCount != columnCount) return;

	ClipboardPreviewData preview;
	BuildClipboardPreviewBiomes(world, pasteMins, preview);
	BuildClipboardPreviewBlocks(world, pasteMins, preview);
	DrawClipboardPreview(world, preview);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::BuildClipboardPreviewBiomes(World& world, IntVec3 const& pasteMins, ClipboardPreviewData& out_preview) const
{
	if (m_biomeRules.empty() && (!m_overridePasteBiome || m_clipboardBiomes.empty()))		return;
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
			out_preview.m_pasteBiomes[index] = GetPasteBiome(index, column->m_biomeType, m_overridePasteBiome);
		}
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::BuildClipboardPreviewBlocks(World& world, IntVec3 const& pasteMins, ClipboardPreviewData& out_preview) const
{
	IntVec3 dimensions = m_clipboard.m_dimensions;
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int columnIndex = x + dimensions.x * y;
				BlockState const& state = m_clipboard.m_blockProperties[columnIndex + dimensions.x * dimensions.y * z];
				if (state.m_blockID == AIR)			continue;

				BiomeType biome = BiomeType::UNKNOWN;
				if (!out_preview.m_pasteBiomes.empty())
				{
					biome = out_preview.m_pasteBiomes[columnIndex];
				}

				AddClipboardPreviewBlock(world, pasteMins + IntVec3(x, y, z), state, biome, out_preview);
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
		change.m_beforeChange = state;
		biome = BiomeType::UNKNOWN;
	}
	if (biome != BiomeType::UNKNOWN)
	{
		ApplyBiomeRule(biome, change.m_afterChange);
	}
	out_preview.m_changes.push_back(change);

	SpriteSheet const* sheet = nullptr;
	if (biome != BiomeType::UNKNOWN)
	{
		if (!AreBlockStatesEqual(state, change.m_afterChange))
		{
			sheet = world.GetBlockSpriteSheet(change.m_afterChange.m_blockID);
		}
		else if (m_overridePasteBiome && !m_clipboardBiomes.empty())
		{
			sheet = world.GetBlockSpriteSheet(state.m_blockID);
		}
	}
	if (sheet && sheet->GetSpritesPerRow() > 0 && sheet->GetSpritesPerColumn() > 0)
	{
		if (out_preview.m_detailedBlockCount >= MAX_PREVIEW_BLOCKS) return;
		AddClipboardPreviewMesh(world, change, biome, *sheet, out_preview);
		out_preview.m_detailedBlockCount++;
		return;
	}
	if (out_preview.m_changes.size() <= MAX_PREVIEW_BLOCKS)
	{
		out_preview.m_unchangedPreviews.push_back(change);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::AddClipboardPreviewMesh(World& world, BlockHistoryChange const& change, BiomeType biome, SpriteSheet const& sheet, ClipboardPreviewData& preview) const
{
	size_t meshIndex = 0;
	while (meshIndex < preview.m_meshes.size())
	{
		if (preview.m_meshes[meshIndex].m_spriteSheet == &sheet) break;
		meshIndex++;
	}

	if (meshIndex == preview.m_meshes.size()) preview.m_meshes.emplace_back();
	ClipboardPreviewMesh& mesh = preview.m_meshes[meshIndex];
	mesh.m_spriteSheet = &sheet;
	IntVec3 const& coords = change.m_globalCoords;
	Vec3 mins = Vec3((float)coords.x - 0.002f, (float)coords.y - 0.002f, (float)coords.z - 0.002f);
	Vec3 maxs = Vec3((float)coords.x + 1.002f, (float)coords.y + 1.002f, (float)coords.z + 1.002f);
	AABB3 bounds = AABB3(mins, maxs);
	BlockRenderingUtils::AddPreviewBlock(world, change.m_afterChange, biome, sheet, bounds, mesh.m_vertices, mesh.m_indices, mesh.m_overlayVertices, mesh.m_overlayIndices);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::DrawClipboardPreview(World& world, ClipboardPreviewData const& out_preview) const
{
	if (out_preview.m_changes.size() > MAX_PREVIEW_BLOCKS)
	{
		BlockRenderingUtils::RenderBlockPreview(&world, out_preview.m_changes, MAX_PREVIEW_BLOCKS);
	}
	else
	{
		BlockRenderingUtils::RenderBlockPreview(&world, out_preview.m_unchangedPreviews, MAX_PREVIEW_BLOCKS);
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
	if (!m_owner->m_selectionManager)	return;
	if (!m_owner->m_historyManager)		return;

	Player* player = m_owner->m_game->m_player;
	if (!player)						return;

	World* world = m_owner->m_game->m_world;
	if (!world)							return;

	m_owner->m_selectionManager->ExtractSelection();
	BlockSelection const* selection = m_owner->m_selectionManager->GetExtractedSelection();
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

	if (!transaction.m_blockHistoryChanges.empty() && !m_owner->m_historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Cut transaction failed", DevConsole::COLOR_ERROR);
		return;
	}

	// Clipboard history is intentionally not part of this world-block undo phase.
	SetClipboard(*selection, Chunk::GetGlobalCoords(player->m_position));
	m_owner->m_selectionManager->RequestSelectionExtraction();
	g_engine->m_console->AddLine("Selection cut to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_copy()
{
	// Copy Selection
	if (!m_owner)						return;
	if (!m_owner->m_game)				return;
	if (!m_owner->m_selectionManager)	return;

	Player* player = m_owner->m_game->m_player;
	if (!player)
	{
		g_engine->m_console->AddLine("ERROR: Player does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	m_owner->m_selectionManager->ExtractSelection();
	BlockSelection const* blockSelection = m_owner->m_selectionManager->GetExtractedSelection();
	if (!blockSelection)
	{
		g_engine->m_console->AddLine("ERROR: There is no selection to copy", DevConsole::COLOR_ERROR);
		return;
	}

	SetClipboard(*blockSelection, Chunk::GetGlobalCoords(player->m_position));

	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction("Copy selection");
	g_engine->m_console->AddLine("Selection copied to clipboard", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::OnCommand_clearclipboard()
{
	m_hasClipboard = false;
	m_canShowPreview = false;
	m_copyPlayerOrigin = IntVec3::ZERO;
	m_clipboard = BlockSelection();
	m_clipboardBiomes.clear();

	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction("Clear clipboard");
	g_engine->m_console->AddLine("Clipboard cleared", DevConsole::COLOR_INFO_MINOR);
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
		BlockState const& from = rule.m_fromBlock;
		if (state.m_blockID != from.m_blockID || state.m_variant != from.m_variant) continue;
		if (from.m_hasMetadata)
		{
			BlockMetadata const& filter = from.m_metadata;
			if (filter.m_hasTintOverride && (!source.m_hasTintOverride || !(source.m_tint == filter.m_tint))) continue;
			if (source.m_localNorthRotation != filter.m_localNorthRotation) continue;
			if (source.m_localEastRotation != filter.m_localEastRotation) continue;
			if (source.m_localSouthRotation != filter.m_localSouthRotation) continue;
			if (source.m_localWestRotation != filter.m_localWestRotation) continue;
			if (source.m_localTopRotation != filter.m_localTopRotation) continue;
			if (source.m_localBottomRotation != filter.m_localBottomRotation) continue;
		}

		BlockState const& to = rule.m_toBlock;
		state.m_blockID = to.m_blockID;
		state.m_variant = to.m_variant;
		if (!to.m_hasMetadata) return;

		BlockMetadata metadata = source;
		BlockMetadata const& overrides = to.m_metadata;
		metadata.m_localNorthRotation = overrides.m_localNorthRotation;
		metadata.m_localEastRotation = overrides.m_localEastRotation;
		metadata.m_localSouthRotation = overrides.m_localSouthRotation;
		metadata.m_localWestRotation = overrides.m_localWestRotation;
		metadata.m_localTopRotation = overrides.m_localTopRotation;
		metadata.m_localBottomRotation = overrides.m_localBottomRotation;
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
void ClipboardManager::OnCommand_paste(IntVec3 const& pastePlayerOrigin, bool overrideBiome)
{
	if (!m_hasClipboard)			return;
	EditorSystem* editorSystem = m_owner;
	if (!editorSystem) return;

	Game* game = editorSystem->m_game;
	HistoryManager* historyManager = editorSystem->m_historyManager;
	SelectionManager* selectionManager = editorSystem->m_selectionManager;
	if (!game) return;
	if (!historyManager) return;

	World* world = game->m_world;
	if (!world) return;

	IntVec3 dimensions = m_clipboard.m_dimensions;
	size_t expectedCount = (size_t)dimensions.x * (size_t)dimensions.y * (size_t)dimensions.z;
	if (dimensions.x <= 0 || dimensions.y <= 0 || dimensions.z <= 0)	return;
	if (m_clipboard.m_blockProperties.size() != expectedCount)			return;

	IntVec3 pasteMins = pastePlayerOrigin + GetClipboardOffset();
	WorldEditTransactionStack transaction;
	transaction.m_commandName = "paste";

	std::vector<BiomeType> pasteBiomes;
	size_t copiedBiomeCount = overrideBiome ? m_clipboardBiomes.size() : 0;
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
				change.m_afterChange = GetPasteBiome(x + dimensions.x * y, change.m_beforeChange, overrideBiome);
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
	if (!historyManager->ExecuteTransaction(std::move(transaction)))
	{
		g_engine->m_console->AddLine("ERROR: Paste transaction failed", DevConsole::COLOR_ERROR);
		return;
	}
	if (selectionManager) selectionManager->RequestSelectionExtraction();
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
	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction(Stringf("Flip clipboard on %c", flipDirection));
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
	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction(Stringf("Rotate clipboard %i degrees", degrees));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::MoveClipboard(IntVec3 const& moveOffset)
{
	if (!m_hasClipboard)				return;
	if (moveOffset == IntVec3::ZERO)	return;
	m_clipboard.m_sourceWorldMins = m_clipboard.m_sourceWorldMins + moveOffset;
	m_clipboard.m_sourceWorldMaxs = m_clipboard.m_sourceWorldMaxs + moveOffset;
	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction(Stringf("Move clipboard by (%i, %i, %i)", moveOffset.x, moveOffset.y, moveOffset.z));
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void ClipboardManager::SetClipboard(BlockSelection const& blockSelectionClipboard)
{
	IntVec3 origin = blockSelectionClipboard.m_sourceWorldMins;
	if (m_owner && m_owner->m_game && m_owner->m_game->m_player)
	{
		origin = Chunk::GetGlobalCoords(m_owner->m_game->m_player->m_position);
	}
	SetClipboard(blockSelectionClipboard, origin);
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
	EditorSystem* editorSystem = m_owner;
	if (!editorSystem)
	{
		g_engine->m_console->AddLine("ERROR: Editor System does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	Game* game = editorSystem->m_game;
	if (!game)
	{
		g_engine->m_console->AddLine("ERROR: Game does not exist", DevConsole::COLOR_ERROR);
		return;
	}

	Player* player = game->m_player;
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
	if (m_owner && m_owner->m_game && m_owner->m_game->m_world)
	{
		World* world = m_owner->m_game->m_world;
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				IntVec3 coords = selection.m_sourceWorldMins + IntVec3(x, y, 0);
				Chunk* chunk = world->GetChunkAtCoords(Chunk::GetChunkCoords(coords));
				TerrainColumnData const* column = chunk ? chunk->GetTerrainColumnData(coords) : nullptr;
				if (column) biomes.push_back(column->m_biomeType);
			}
		}
	}
	if (biomes.size() != (size_t)dimensions.x * (size_t)dimensions.y) biomes.clear();
	m_clipboardBiomes.swap(biomes);
	m_clipboard = selection;
	m_copyPlayerOrigin = copyOrigin;
	m_hasClipboard = true;
	m_canShowPreview = true;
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
bool ClipboardManager::TrySetClipboardBiomes(std::vector<BiomeType> const& biomes)
{
	if (!m_hasClipboard) return false;
	if (!biomes.empty() && biomes.size() != (size_t)m_clipboard.m_dimensions.x * (size_t)m_clipboard.m_dimensions.y) return false;
	for (BiomeType biome : biomes)
	{
		if ((int)biome < 0 || (int)biome >= (int)BiomeType::NUM_BIOME_TYPES) return false;
	}
	m_clipboardBiomes = biomes;
	return true;
}
