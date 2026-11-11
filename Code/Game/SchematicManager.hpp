#pragma once

#include "Game/BlockState.hpp"
#include "Engine/Core/EventSystem.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <string>
#include <vector>

class EditorSystem;

std::string const DEFAULT_FILE_PATH = "Data/Schematics/";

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

	void SubscribeCommands();
	void UnsubscribeCommands();

	void Update(float deltaSeconds);
	void Render() const;

	void ListSchematics();

	bool TryAddToClipboard();
	bool TryLoadSchematic(std::string filePath);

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
};