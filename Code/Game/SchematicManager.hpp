#pragma once

#include "Game/BlockState.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <string>
#include <vector>

class EditorSystem;

std::string const SCHEMATIC_DEFAULT_FILE_PATH = "Data/Schematics";
std::string const SCHEMATIC_TAG_NAME = "Schematic";

constexpr int MAX_SCHEMATIC_BLOCK_COUNT = 1024 * 1024;

struct SchematicBlock
{
	BlockState m_block;
	IntVec3 m_blockCoords = IntVec3::ZERO;
};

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

	void ListSchematics();
	bool TryExportSchematic();
	bool TryLoadSchematic(std::string filePath);

	bool TryAddToClipboard();

	void OnCommand_schematic(EventArgs& args);

	// STRETCH: FIND A WAY TO CONVERT XML TO SCHEM FILE
	// bool TryConvertXMLToSCHEM()

public:
	static bool Command_schematic(EventArgs& args);

public:
	EditorSystem* m_owner;
	
private:
	std::vector<SchematicBlock> m_blocks;
	std::string m_fileName;

	IntVec3 m_playerOffset = IntVec3::ZERO;

private:
	IntVec3 const INVALID_COORDS = IntVec3(-999, -999, -999);
};