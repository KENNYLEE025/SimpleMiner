#pragma once

#include "Game/BiomeType.hpp"
#include "Game/BlockState.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <string>
#include <vector>

class EditorSystem;

std::string const SCHEMATIC_DEFAULT_FILE_PATH = "Data/Schematics/";
std::string const SCHEMATIC_TAG_NAME = "Schematic";
constexpr char const* SCHEMATIC_TAG_FILE_EXTENSION = ".xml";

constexpr int MAX_SCHEMATIC_BLOCK_COUNT = 1024 * 1024;
constexpr int MAX_SCHEMATIC_VARIANT = 255;
constexpr int MAX_SCHEMATIC_BLOCK_ID = MAX_BLOCK_ID;
constexpr int INVALID_SCHAMTIC_INT = -MAX_SCHEMATIC_BLOCK_COUNT - 1;

//--------------------------------------------------------------------------------------------------------------------------------------------------
struct SchematicBlock
{
	BlockState m_block;
	IntVec3 m_blockCoords = IntVec3::ZERO;
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class SchematicManager
{
public:
	SchematicManager() = default;
	SchematicManager(EditorSystem* owner);
	~SchematicManager();

	void SubscribeEvents();
	void UnsubscribeEvents();

	void Update(float deltaSeconds);
	void Render() const;

	// Schematic Management Helper Functions
	void ListSchematics();
	void ExportSchematic(std::string const& fileName);
	void LoadSchematic(std::string filePath);

	// Schematic to Clipboard Helper Functions
	void AddToClipboard();

	// On Command Helper Functions
	void OnCommand_schematic(EventArgs& args);

private:
	int			GetBlockCount(IntVec3 const& dimensions) const;
	std::string GetFilePath(std::string const& fileName) const;
	std::string GetBlockStateError(BlockState const& state) const;
	
	// STRETCH: FIND A WAY TO CONVERT XML TO SCHEM FILE
	// bool TryConvertXMLToSCHEM()

public:
	static bool Command_schematic(EventArgs& args);

public:
	EditorSystem* m_owner;
	
private:
	std::vector<SchematicBlock> m_blocks;
	std::vector<BiomeType> m_biomes;

	std::string m_fileName;

	IntVec3 m_playerOffset = IntVec3::ZERO;
	IntVec3 m_dimensions = IntVec3::ZERO;

private:
	IntVec3 const INVALID_COORDS = IntVec3(-INVALID_SCHAMTIC_INT, -INVALID_SCHAMTIC_INT, -INVALID_SCHAMTIC_INT);
};