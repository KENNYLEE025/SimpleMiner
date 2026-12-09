#pragma once

#include "Game/BlockSelection.hpp"
#include "Game/BlockState.hpp"
#include "Game/BiomeType.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Core/Vertex.hpp"

#include "Engine/Math/IntVec2.hpp"
#include <map>
#include <vector>

class EditorSystem;
class World;
class SpriteSheet;
struct BlockHistoryChange;
struct IntVec3;

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct ClipboardBiomeRule
{
	BlockState m_fromBlock;
	BlockState m_toBlock;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct ClipboardPreviewMesh
{
	SpriteSheet const* m_spriteSheet = nullptr;
	std::vector<VertexPCUTBN> m_vertices;
	std::vector<unsigned int> m_indices;
	std::vector<VertexPCUTBN> m_overlayVertices;
	std::vector<unsigned int> m_overlayIndices;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct ClipboardPreviewData
{
	std::vector<BiomeType> m_pasteBiomes;
	std::vector<BlockHistoryChange> m_changes;
	std::vector<BlockHistoryChange> m_unchangedPreviews;
	std::vector<ClipboardPreviewMesh> m_meshes;
	size_t m_detailedBlockCount = 0;
};


//--------------------------------------------------------------------------------------------------------------------------------------------------
struct ClipboardImage
{
	IntVec3 m_clipboardSize;
	std::vector<BlockState> m_blocks;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct ClipboardEntry
{
	BlockSelection m_selection;
	IntVec3 m_origin;
	std::vector<BiomeType> m_biomes;
	ClipboardImage m_image;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class ClipboardManager
{
public:
	ClipboardManager() = default;
	ClipboardManager(EditorSystem* owner);
	~ClipboardManager();

	void SubscribeEvents();
	void UnsubscribeEvents();

	void Update(float deltaSeconds);
	void Render() const;

	// Clipboard Entry Helper Functions
	int								GetEntryCount() const;
	int								GetActiveEntry() const;
	ClipboardImage const&			GetEntryImage(int index) const;
	void							SelectEntry(int index);
	void							RemoveActiveEntry();
	void							RefreshEntryImage();

	// Stamp Helper Functions 
	void GenerateStamp(int preset);

	// Clipboard Helper Functions
	bool							HasClipboard() const;
	void							SetClipboard(BlockSelection const& blockSelectionClipboard);
	BlockSelection const&			GetClipboard() const;
	void							SetClipboard(BlockSelection const& selection, IntVec3 const& copyOrigin);
	void							FlipClipboard(char flipDirection);
	void							RotateClipboard(int degrees);
	void							MoveClipboard(IntVec3 const& moveOffset);
	IntVec3							GetClipboardOffset() const;
	IntVec3 const&					GetCopyOrigin() const;
	std::vector<BiomeType> const&	GetClipboardBiomes() const;
	void							SetClipboardBiomes(std::vector<BiomeType> const& biomes);

	// Biome Rules Helper Functions
	void							SetBiomeRules(std::map<BiomeType, std::vector<ClipboardBiomeRule>> const& rules);

	// On Command Helper Functions
	void							OnCommand_rotate(EventArgs& args);
	void							OnCommand_flip(EventArgs& args);
	void							OnCommand_cut();
	void							OnCommand_copy();
	void							OnCommand_clearclipboard();
	void							OnCommand_paste(EventArgs& args);
	void							OnCommand_paste(IntVec3 const& pastePlayerOrigin);
	void							OnCommand_paste(IntVec3 const& pastePlayerOrigin, bool overrideBiome, bool stamp = false);

public:
	// Command Helper Functions
	static bool						Command_rotate(EventArgs& args);
	static bool						Command_flip(EventArgs& args);
	static bool						Command_cut(EventArgs& args);
	static bool						Command_copy(EventArgs& args);
	static bool						Command_clearclipboard(EventArgs& args);
	static bool						Command_paste(EventArgs& args);

private:
	// History Management Logging Helper Functions
	void							RecordClipboardAction(std::string const& action);

	// Clipboard Biome Type Extraction Helper Functions
	void							CopySelectionBiomes(BlockSelection const& selection, std::vector<BiomeType>& biomes) const;
	BiomeType						GetPasteBiome(int columnIndex, BiomeType destinationBiome, bool overrideBiome) const;

	// Clipboard Preview Helper Functions
	void							RenderClipboardPreview(World& world, IntVec3 const& pasteMins) const;
	void							BuildClipboardPreviewBiomes(World& world, IntVec3 const& pasteMins, ClipboardPreviewData& out_preview) const;
	void							BuildClipboardPreviewBlocks(World& world, IntVec3 const& pasteMins, ClipboardPreviewData& out_preview) const;
	void							AddClipboardPreviewBlock(World& world, IntVec3 const& coords, BlockState const& state, BiomeType biome, ClipboardPreviewData& out_preview) const;
	void							AddClipboardPreviewMesh(World& world, BlockHistoryChange const& change, BiomeType biome, SpriteSheet const& sheet, ClipboardPreviewData& out_preview) const;
	void							DrawClipboardPreview(World& world, ClipboardPreviewData const& preview) const;
	
	// Biome Rules Helper Functions - Internal
	void							ApplyBiomeRule(BiomeType biome, BlockState& state) const;


public:
	EditorSystem*											m_owner					= nullptr;

	bool													m_canShowPreview		= false;
	IntVec3													m_stampOrigin;
	bool													m_hasStampTarget		= false;
	bool													m_stampToolActive		= false;
	bool													m_overridePasteBiome	= false;

private:
	bool													m_hasClipboard			= false;
	BlockSelection											m_clipboard;
	std::vector<BiomeType>									m_clipboardBiomes;
	IntVec3													m_copyPlayerOrigin		= IntVec3::ZERO;

	std::vector<ClipboardEntry>								m_entries;
	int														m_activeEntry			= -1;

	std::map<BiomeType, std::vector<ClipboardBiomeRule>>	m_biomeRules;
};