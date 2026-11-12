#include "Game/SchematicManager.hpp"

#include "Game/EditorSystem.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/FileUtils.hpp"

#include <filesystem>

//--------------------------------------------------------------------------------------------------------------------------------------------------
extern SchematicManager* g_schematicManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
SchematicManager::SchematicManager(EditorSystem* owner)
	: m_owner(owner)
{
	g_schematicManager = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SchematicManager::~SchematicManager()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("schematic", Command_schematic);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("schematic", Command_schematic);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::Render() const
{
	
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::ListSchematics()
{
	/// Folder Validation Check
	if (!FileUtils::FolderExists(SCHEMATIC_DEFAULT_FILE_PATH))
	{
		g_engine->m_console->AddLine("Folder: " + SCHEMATIC_DEFAULT_FILE_PATH + ", does not exist", DevConsole::COLOR_ERROR);
		return;
	}
	
	std::error_code error;
	std::filesystem::directory_iterator schematicIterator = std::filesystem::directory_iterator(SCHEMATIC_DEFAULT_FILE_PATH, error);
	std::filesystem::directory_iterator endIterator;

	if (error)
	{
		g_engine->m_console->AddLine("ERROR: Cannot open schematic directory " + SCHEMATIC_DEFAULT_FILE_PATH + ": " + error.message(), DevConsole::COLOR_ERROR);
		return;
	}

	Strings schematicFileList;
	while (schematicIterator != endIterator)
	{
		bool isFile = schematicIterator->is_regular_file(error);
		if (error)
		{
			g_engine->m_console->AddLine("ERROR: Cannot inspect schematic entry: " + error.message(), DevConsole::COLOR_ERROR);
			return;
		}

		if (isFile && schematicIterator->path().extension() == ".xml")
		{
			schematicFileList.push_back(schematicIterator->path().filename().string());
		}

		schematicIterator.increment(error);
		if (error)
		{
			g_engine->m_console->AddLine("ERROR: Cannot continue listing schematics: " + error.message(), DevConsole::COLOR_ERROR);
			return;
		}
	}

	if (schematicFileList.empty())
	{
		g_engine->m_console->AddLine("No schematics to display", DevConsole::COLOR_INFO_MINOR);
		return;
	}

	g_engine->m_console->AddLine("List of schematics in " + SCHEMATIC_DEFAULT_FILE_PATH, DevConsole::COLOR_INFO_MAJOR);
	for (std::string const& schematicFileName : schematicFileList)
	{
		g_engine->m_console->AddLine(schematicFileName, DevConsole::COLOR_INFO_MINOR);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SchematicManager::TryExportSchematic()
{
	return false;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SchematicManager::TryAddToClipboard()
{
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return false;
	}

	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game is not initialized", DevConsole::COLOR_ERROR);
		return false;
	}

	if (!m_owner->m_clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: SchematicManager requires ClipboardManager", DevConsole::COLOR_ERROR);
		return false;
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SchematicManager::TryLoadSchematic(std::string filePath)
{
	// Validate successful read
	if (!FileUtils::FileExists(filePath))
	{
		g_engine->m_console->AddLine("ERROR: " + filePath + " does not exist", DevConsole::COLOR_ERROR);
		return false;
	}

	std::string fileContentText;
	int numBytesRead = FileUtils::FileReadToString(fileContentText, filePath);
	if (numBytesRead <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Cannot read schematic " + filePath, DevConsole::COLOR_ERROR);
		return false;
	}

	// Validate XML file
	XmlDocument doc;
	if (doc.Parse(fileContentText.c_str()) != tinyxml2::XML_SUCCESS)
	{
		g_engine->m_console->AddLine("ERROR: Invalid schematic XML file: " + filePath, DevConsole::COLOR_ERROR);
		return false;
	}

	XmlElement const* root = doc.RootElement();
	if (root == nullptr || root->Name() != SCHEMATIC_TAG_NAME)
	{
		g_engine->m_console->AddLine("ERROR: XML requires a Schematic root element", DevConsole::COLOR_ERROR);
		return false;
	}

	/// Validate schematic name
	std::string schematicName = ParseXmlAttribute(*root, "name", "");
	if (schematicName.empty())
	{
		g_engine->m_console->AddLine("ERROR: XML requires a Schematic root element", DevConsole::COLOR_ERROR);
		return false;
	}

	/// Validate schematic dimensions
	IntVec3 dimensions = ParseXmlAttribute(*root, "size", IntVec3::ZERO);

	int blockCount = 1;

	// Check all axis volume count (XYZ)
	for (int axis = 0; axis < 3; axis++)
	{
		int axisDimension = dimensions.x;
		if (axis == 1)		axisDimension = dimensions.y;
		if (axis == 2)		axisDimension = dimensions.z;

		if (axisDimension <= 0)
		{
			g_engine->m_console->AddLine("ERROR: Invalid schematic dimensions - axis dimensions cannot be less than or equal to zero", DevConsole::COLOR_ERROR);
			return false;
		}
		if (axisDimension > MAX_SCHEMATIC_BLOCK_COUNT / blockCount)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Invalid schematic dimensions - volume exceeds %i blocks", MAX_SCHEMATIC_BLOCK_COUNT), DevConsole::COLOR_ERROR);
			return false;
		}
		blockCount *= axisDimension;
	}

	IntVec3 playerOffsetValue = ParseXmlAttribute(*root, "playerOffset", INVALID_COORDS);
	if (playerOffsetValue == INVALID_COORDS)
	{
		g_engine->m_console->AddLine("ERROR: Player offset is missing", DevConsole::COLOR_ERROR);
		return false;
	}

	std::vector<SchematicBlock> loadedBlocks;
	std::vector<bool> isPositionOccupied(blockCount, false);

	XmlElement const* blockElement = root->FirstChildElement("Block");
	while (blockElement != nullptr)
	{
		SchematicBlock schematicBlock;
		schematicBlock.m_blockCoords = ParseXmlAttribute(*blockElement, "coords", INVALID_COORDS);

		// Coords validation check
		IntVec3 coords = schematicBlock.m_blockCoords;
		if (coords.x < 0 || coords.x >= dimensions.x)
		{
			g_engine->m_console->AddLine("ERROR: Schematic block for x axis is outside its dimensions", DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("Coords: (%i, %i, %i): ", coords.x, coords.y, coords.z), DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("X Dimensions: ", dimensions.x), DevConsole::COLOR_ERROR);
			return false;
		}
		if (coords.y < 0 || coords.y >= dimensions.y)
		{
			g_engine->m_console->AddLine("ERROR: Schematic block for y axis is outside its dimensions", DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("Coords: (%i, %i, %i): ", coords.x, coords.y, coords.z), DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("Y Dimensions: ", dimensions.y), DevConsole::COLOR_ERROR);
			return false;
		}
		if (coords.z < 0 || coords.z >= dimensions.z)
		{
			g_engine->m_console->AddLine("ERROR: Schematic block for z axis is outside its dimensions", DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("Coords: (%i, %i, %i): ", coords.x, coords.y, coords.z), DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("Z Dimensions: ", dimensions.z), DevConsole::COLOR_ERROR);
			return false;
		}

		int index = coords.x + dimensions.x * (coords.y + dimensions.y * coords.z);
		if (isPositionOccupied[index])
		{
			g_engine->m_console->AddLine("ERROR: Schematic file contains duplicate block coordinates", DevConsole::COLOR_ERROR);
			g_engine->m_console->AddLine(Stringf("Duplicate coords: (%i, %i, %i", coords.x, coords.y, coords.z), DevConsole::COLOR_ERROR);
			return false;
		}

		isPositionOccupied[index] = true;
		
		int blockID = ParseXmlAttribute(*blockElement, "id", -1);
		int variant = ParseXmlAttribute(*blockElement, "variant", -1);

		//TODO: Refactor this to remove 255 as magic number as we may need to add more later on
		if (blockID < 0 || blockID > 255)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Invalid block ID: %i", blockID), DevConsole::COLOR_ERROR);
			return false;
		}
		if (variant < 0 || variant > 255)
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Invalid variant: %i", variant), DevConsole::COLOR_ERROR);
			return false;
		}

		BlockState& blockState = schematicBlock.m_block;
		blockState.m_blockID = (BlockID)blockID;
		blockState.m_variant = (unsigned char)variant;

		XmlElement const* metadataElement = blockElement->FirstChildElement("Metadata");
		if (metadataElement != nullptr)
		{
			blockState.m_hasMetadata = true;
			BlockMetadata& metadata = blockState.m_metadata;

			metadata.m_hasTintOverride = ParseXmlAttribute(*metadataElement, "tintOverride", false);
			metadata.m_tint = ParseXmlAttribute(*metadataElement, "tint", Rgba8::WHITE);
			
			char axis = ParseXmlAttribute(*metadataElement, "axis", 'z');
			switch (axis)
			{
				case 'x':	metadata.m_axis = BLOCK_AXIS_X;
				case 'y':	metadata.m_axis = BLOCK_AXIS_Y;
				default:	metadata.m_axis = BLOCK_AXIS_Z;
			}
			
			metadata.m_localEastRotation	= (BlockFaceRotation)ParseXmlAttribute(*metadataElement, "localEastRotation", 1);
			metadata.m_localWestRotation	= (BlockFaceRotation)ParseXmlAttribute(*metadataElement, "localWestRotation", 1);
			metadata.m_localNorthRotation	= (BlockFaceRotation)ParseXmlAttribute(*metadataElement, "localNorthRotation", 1);
			metadata.m_localSouthRotation	= (BlockFaceRotation)ParseXmlAttribute(*metadataElement, "localSouthRotation", 1);
			metadata.m_localTopRotation		= (BlockFaceRotation)ParseXmlAttribute(*metadataElement, "localTopRotation", 1);
			metadata.m_localBottomRotation	= (BlockFaceRotation)ParseXmlAttribute(*metadataElement, "localBottomRotation", 1);

			blockState.m_metadata = metadata;
		}
		loadedBlocks.push_back(schematicBlock);
	}

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::OnCommand_schematic(EventArgs& args)
{
	std::string modeArgs = args.GetValue("mode", "");
	if (modeArgs == "list")
	{
		ListSchematics();
	}
	else if (modeArgs == "load")
	{
		std::string fileNameArgs = args.GetValue("name", "");
		std::string filePath = SCHEMATIC_DEFAULT_FILE_PATH + fileNameArgs;

		bool isSchematicLoadingSuccessful = TryLoadSchematic(filePath);
		if (isSchematicLoadingSuccessful)	return;
		
	}
	else if (modeArgs == "save")
	{
		std::string fileNameArgs = args.GetValue("name", "");
	}
	else
	{
		g_engine->m_console->AddLine("Usage: schematic mode=<list/load/save>", DevConsole::COLOR_ERROR);
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool SchematicManager::Command_schematic(EventArgs& args)
{
	if (!g_schematicManager)
	{
		g_engine->m_console->AddLine("ERROR: g_schematicManager is not initialized", DevConsole::COLOR_ERROR);
		return true;
	}

	g_schematicManager->OnCommand_schematic(args);
	return true;
}