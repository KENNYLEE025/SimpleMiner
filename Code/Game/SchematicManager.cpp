#include "Game/SchematicManager.hpp"

#include "Game/EditorSystem.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/XmlUtils.hpp"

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
void SchematicManager::ExportSchematic(std::string const& fileName)
{
	if (!m_owner)				return;
	
	ClipboardManager* clipboardManager = m_owner->m_clipboardManager;
	if (!clipboardManager)		return;

	if (!clipboardManager->HasClipboard())
	{
		g_engine->m_console->AddLine("ERROR: Copy a selection before saving a schematic", DevConsole::COLOR_ERROR);
		return;
	}

	/// Valdiate file path
	std::string filePath = GetFilePath(fileName);
	if (filePath.empty())		return;

	BlockSelection const& selection = clipboardManager->GetClipboard();
	IntVec3 dimensions = selection.m_dimensions;
	int blockCount = GetBlockCount(dimensions);
	if (blockCount == 0)
	{
		g_engine->m_console->AddLine("ERROR: block count is zero", DevConsole::COLOR_ERROR);
		return;
	}

	if ((int)selection.m_blockProperties.size() != blockCount)
	{
		g_engine->m_console->AddLine("ERROR: Clipboard block count does not match its dimensions", DevConsole::COLOR_ERROR);
		return;
	}

	IntVec3 playerOffset = clipboardManager->GetCopyOrigin() - selection.m_sourceWorldMins;
	if (playerOffset.x < -MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.x > MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.y < -MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.y > MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.z < -MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.z > MAX_SCHEMATIC_BLOCK_COUNT)
	{
		g_engine->m_console->AddLine("ERROR: Clipboard player offset exceeds supported range", DevConsole::COLOR_ERROR);
		return;
	}

	XmlDocument doc;
	doc.InsertEndChild(doc.NewDeclaration());

	XmlElement* root = doc.NewElement(SCHEMATIC_TAG_NAME.c_str());
	root->SetAttribute("name", std::filesystem::path(filePath).stem().string().c_str());
	root->SetAttribute("version", 1);
	root->SetAttribute("size", Stringf("%i,%i,%i", dimensions.x, dimensions.y, dimensions.z).c_str());
	root->SetAttribute("playerOffset", Stringf("%i,%i,%i", playerOffset.x, playerOffset.y, playerOffset.z).c_str());
	doc.InsertEndChild(root);

	char const* rotationNames[6] = { "localNorthRotation", "localSouthRotation", "localWestRotation", "localEastRotation", "localTopRotation", "localBottomRotation" };
	for (int z = 0; z < dimensions.z; z++)
	{
		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				int index = x + dimensions.x * (y + dimensions.y * z);
				BlockState const& state = selection.m_blockProperties[index];
				if (!GetBlockStateError(state).empty())
				{
					g_engine->m_console->AddLine("ERROR: Clipboard contains an invalid block state", DevConsole::COLOR_ERROR);
					return;
				}

				XmlElement* block = doc.NewElement("Block");
				block->SetAttribute("coords", Stringf("%i,%i,%i", x, y, z).c_str());
				block->SetAttribute("id", (int)state.m_blockID);
				block->SetAttribute("variant", (int)state.m_variant);
				root->InsertEndChild(block);
				if (!state.m_hasMetadata)		continue;

				BlockMetadata const& metadata = state.m_metadata;
				XmlElement* element = doc.NewElement("Metadata");
				element->SetAttribute("tintOverride", metadata.m_hasTintOverride);
				element->SetAttribute("tint", Stringf("%i,%i,%i,%i", metadata.m_tint.r, metadata.m_tint.g, metadata.m_tint.b, metadata.m_tint.a).c_str());
				
				char const* axis = metadata.m_axis == BLOCK_AXIS_X ? "x" : (metadata.m_axis == BLOCK_AXIS_Y ? "y" : "z");
				element->SetAttribute("axis", axis);
				
				BlockFaceRotation rotations[6] = { metadata.m_localNorthRotation, metadata.m_localSouthRotation, metadata.m_localWestRotation, metadata.m_localEastRotation, metadata.m_localTopRotation, metadata.m_localBottomRotation };
				for (int face = 0; face < 6; face++)
				{
					const char* rotationName = rotationNames[face];
					int rotationValue = (int)rotations[face];
					element->SetAttribute(rotationName, rotationValue);
				}
				block->InsertEndChild(element);
			}
		}
	}

	std::vector<BiomeType> const& biomes = clipboardManager->GetClipboardBiomes();
	if (!biomes.empty())
	{
		if (biomes.size() != (size_t)dimensions.x * (size_t)dimensions.y)
		{
			g_engine->m_console->AddLine("ERROR: Invalid clipboard biome count", DevConsole::COLOR_ERROR);
			return;
		}

		XmlElement* biomeRoot = doc.NewElement("Biomes");
		root->InsertEndChild(biomeRoot);

		for (int y = 0; y < dimensions.y; y++)
		{
			for (int x = 0; x < dimensions.x; x++)
			{
				BiomeType biome = biomes[x + dimensions.x * y];
				if ((int)biome < 0 || (int)biome >= (int)BiomeType::NUM_BIOME_TYPES)
				{
					g_engine->m_console->AddLine("ERROR: Invalid clipboard biome", DevConsole::COLOR_ERROR);
					return;
				}

				XmlElement* column = doc.NewElement("Column");
				column->SetAttribute("coords", Stringf("%i,%i,0", x, y).c_str());
				column->SetAttribute("biome", GetBiomeNameFromBiomeType(biome).c_str());
				biomeRoot->InsertEndChild(column);
			}
		}
	}

	std::error_code error;
	std::filesystem::create_directories(std::filesystem::path(filePath).parent_path(), error);
	if (error)
	{
		g_engine->m_console->AddLine("ERROR: Cannot create schematic directory: " + error.message(), DevConsole::COLOR_ERROR);
		return;
	}
	std::string temporaryPath = filePath + ".tmp";
	std::string backupPath = filePath + ".bak";
	bool temporaryExists = std::filesystem::exists(temporaryPath, error);
	if (error)
	{
		g_engine->m_console->AddLine("ERROR: Cannot inspect temporary schematic path: " + error.message(), DevConsole::COLOR_ERROR);
		return;
	}
	bool doesBackupExist = std::filesystem::exists(backupPath, error);
	if (error)
	{
		g_engine->m_console->AddLine("ERROR: Cannot inspect backup schematic path: " + error.message(), DevConsole::COLOR_ERROR);
		return;
	}
	if (temporaryExists || doesBackupExist)
	{
		g_engine->m_console->AddLine("ERROR: A .tmp or .bak file already exists; inspect it before saving again", DevConsole::COLOR_ERROR);
		return;
	}

	tinyxml2::XMLPrinter printer;
	doc.Print(&printer);

	std::vector<uint8_t> fileBuffer(printer.CStr(), printer.CStr() + printer.CStrSize() - 1);
	int bytesWritten = FileUtils::FileWriteFromBuffer(fileBuffer, temporaryPath);
	if (bytesWritten <= 0 || (size_t)bytesWritten != fileBuffer.size())
	{
		std::filesystem::remove(temporaryPath, error);
		g_engine->m_console->AddLine("ERROR: Cannot write schematic: " + filePath, DevConsole::COLOR_ERROR);
		return;
	}
	bool hasOriginal = std::filesystem::exists(filePath, error);
	if (error)
	{
		std::string message = error.message();
		std::filesystem::remove(temporaryPath, error);
		g_engine->m_console->AddLine("ERROR: Cannot inspect existing schematic: " + message, DevConsole::COLOR_ERROR);
		return;
	}
	if (hasOriginal)
	{
		if (!std::filesystem::is_regular_file(filePath, error) || error)
		{
			std::filesystem::remove(temporaryPath, error);
			g_engine->m_console->AddLine("ERROR: Schematic destination must be a file", DevConsole::COLOR_ERROR);
			return;
		}

		std::filesystem::rename(filePath, backupPath, error);
		if (error)
		{
			std::string message = error.message();
			std::filesystem::remove(temporaryPath, error);
			g_engine->m_console->AddLine("ERROR: Cannot preserve existing schematic: " + message, DevConsole::COLOR_ERROR);
			return;
		}
	}
	std::filesystem::rename(temporaryPath, filePath, error);
	if (error)
	{
		std::string message = error.message();
		if (hasOriginal)
		{
			std::filesystem::rename(backupPath, filePath, error);
			if (error) g_engine->m_console->AddLine("ERROR: Restore failed; original schematic remains at " + backupPath, DevConsole::COLOR_ERROR);
		}
		std::filesystem::remove(temporaryPath, error);
		g_engine->m_console->AddLine("ERROR: Cannot finish saving schematic: " + message, DevConsole::COLOR_ERROR);
		return;
	}
	if (hasOriginal)
	{
		std::filesystem::remove(backupPath, error);
		if (error) g_engine->m_console->AddLine("ERROR: Schematic saved, but backup could not be removed: " + backupPath, DevConsole::COLOR_ERROR);
	}
	m_fileName = std::filesystem::path(filePath).filename().string();
	if (m_owner && m_owner->m_historyManager) m_owner->m_historyManager->RecordAction("Save schematic " + m_fileName);
	g_engine->m_console->AddLine("Saved schematic: " + m_fileName, DevConsole::COLOR_INFO_MAJOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::AddToClipboard()
{
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	if (!m_owner->m_game)
	{
		g_engine->m_console->AddLine("ERROR: Game is not initialized", DevConsole::COLOR_ERROR);
		return;
	}

	ClipboardManager* clipboardManager = m_owner->m_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: SchematicManager requires ClipboardManager", DevConsole::COLOR_ERROR);
		return;
	}
	
	int blockCount = GetBlockCount(m_dimensions);
	if (blockCount == 0)
	{
		g_engine->m_console->AddLine("ERROR: Block count is zero", DevConsole::COLOR_ERROR);
		return;
	}

	if ((int)m_blocks.size() != blockCount)
	{
		g_engine->m_console->AddLine("ERROR: No complete schematic is loaded", DevConsole::COLOR_ERROR);
		return;
	}

	BlockSelection selection;
	selection.m_dimensions = m_dimensions;
	selection.m_sourceWorldMins = IntVec3::ZERO;
	selection.m_sourceWorldMaxs = m_dimensions - IntVec3(1, 1, 1);
	selection.m_blockProperties.resize(blockCount);

	for (SchematicBlock const& block : m_blocks)
	{
		IntVec3 coords = block.m_blockCoords;
		int index = coords.x + m_dimensions.x * (coords.y + m_dimensions.y * coords.z);
		selection.m_blockProperties[index] = block.m_block;
	}
	clipboardManager->SetClipboard(selection, m_playerOffset);

	clipboardManager->SetClipboardBiomes(m_biomes);

	HistoryManager* historyManager = m_owner->m_historyManager;
	if (historyManager) historyManager->RecordAction("Load schematic into clipboard " + m_fileName);
	g_engine->m_console->AddLine("Loaded schematic into clipboard: " + m_fileName, DevConsole::COLOR_INFO_MAJOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::LoadSchematic(std::string filePath)
{
	/// Framework Validation Check
	if (!m_owner)
	{
		g_engine->m_console->AddLine("ERROR: EditorSystem is not instantiated", DevConsole::COLOR_ERROR);
		return;
	}
	ClipboardManager* clipboardManager = m_owner->m_clipboardManager;
	if (!clipboardManager)
	{
		g_engine->m_console->AddLine("ERROR: SchematicManager requires ClipboardManager", DevConsole::COLOR_ERROR);
		return;
	}

	/// Validate successful read
	if (!FileUtils::FileExists(filePath))
	{
		g_engine->m_console->AddLine("ERROR: " + filePath + " does not exist", DevConsole::COLOR_ERROR);
		return;
	}
	std::string fileContentText;
	int numBytesRead = FileUtils::FileReadToString(fileContentText, filePath);
	if (numBytesRead <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Cannot read schematic " + filePath, DevConsole::COLOR_ERROR);
		return;
	}

	/// Validate XML file
	XmlDocument doc;
	if (doc.Parse(fileContentText.c_str()) != tinyxml2::XML_SUCCESS)
	{
		g_engine->m_console->AddLine("ERROR: Invalid schematic XML file: " + filePath, DevConsole::COLOR_ERROR);
		return;
	}
	XmlElement const* root = doc.RootElement();
	if (root == nullptr || root->Name() != SCHEMATIC_TAG_NAME)
	{
		g_engine->m_console->AddLine("ERROR: XML requires a Schematic root element", DevConsole::COLOR_ERROR);
		return;
	}

	/// Validate schematic name
	std::string schematicName = ParseXmlAttribute(*root, "name", "");
	if (schematicName.empty())
	{
		g_engine->m_console->AddLine("ERROR: XML requires a Schematic root element", DevConsole::COLOR_ERROR);
		return;
	}

	/// Validate size values
	Strings sizeValues = ParseXmlAttribute(*root, "size", Strings());
	if (sizeValues.size() != 3)
	{
		g_engine->m_console->AddLine("ERROR: Schematic size require three values", DevConsole::COLOR_ERROR);
		return;
	}
	IntVec3 dimensions = ParseXmlAttribute(*root, "size", IntVec3::ZERO);

	/// Validate offset values
	Strings offsetValues = ParseXmlAttribute(*root, "playerOffset", Strings());
	if (offsetValues.size() != 3)
	{
		g_engine->m_console->AddLine("ERROR: Schematic playerOffset require three values", DevConsole::COLOR_ERROR);
		return;
	}
	IntVec3 playerOffset = ParseXmlAttribute(*root, "playerOffset", INVALID_COORDS);
	if (playerOffset == INVALID_COORDS || playerOffset.x < -MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.x > MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.y < -MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.y > MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.z < -MAX_SCHEMATIC_BLOCK_COUNT || playerOffset.z > MAX_SCHEMATIC_BLOCK_COUNT)
	{
		g_engine->m_console->AddLine("ERROR: Invalid schematic player offset", DevConsole::COLOR_ERROR);
		return;
	}

	/// Validate block count
	int blockCount = GetBlockCount(dimensions);
	if (blockCount == 0)		return;

	/// Successful Header Validation
	std::vector<BiomeType> loadedBiomes;
	std::vector<SchematicBlock> loadedBlocks;
	std::vector<bool> isPositionOccupied(blockCount, false);
	char const* rotationNames[6] = {"localNorthRotation", "localSouthRotation", "localWestRotation", "localEastRotation", "localTopRotation", "localBottomRotation"};

	XmlElement const* blockElement = root->FirstChildElement();
	while (blockElement != nullptr)
	{
		if (std::string(blockElement->Name()) == "Biomes")
		{
			if (!loadedBiomes.empty())
			{
				g_engine->m_console->AddLine("ERROR: Duplicate Biomes section", DevConsole::COLOR_ERROR);
				return;
			}

			int columnCount = dimensions.x * dimensions.y;
			loadedBiomes.resize(columnCount, BiomeType::UNKNOWN);
			std::vector<bool> isColumnOccupied(columnCount, false);
			int loadedColumnCount = 0;

			for (XmlElement const* column = blockElement->FirstChildElement(); column; column = column->NextSiblingElement())
			{
				if (std::string(column->Name()) != "Column" || column->FirstChildElement())
				{
					g_engine->m_console->AddLine("ERROR: Invalid biome column element", DevConsole::COLOR_ERROR);
					return;
				}

				Strings coordValues = ParseXmlAttribute(*column, "coords", Strings());
				if (coordValues.size() != 3)
				{
					g_engine->m_console->AddLine("ERROR: Biome column coords require three values", DevConsole::COLOR_ERROR);
					return;
				}

				IntVec3 coords = ParseXmlAttribute(*column, "coords", INVALID_COORDS);
				if (coords.x < 0 || coords.y < 0 || coords.x >= dimensions.x || coords.y >= dimensions.y || coords.z != 0)
				{
					g_engine->m_console->AddLine("ERROR: Invalid biome column coords", DevConsole::COLOR_ERROR);
					return;
				}

				int index = coords.x + dimensions.x * coords.y;
				if (isColumnOccupied[index])
				{
					g_engine->m_console->AddLine("ERROR: Duplicate biome column coords", DevConsole::COLOR_ERROR);
					return;
				}

				std::string biomeName = ParseXmlAttribute(*column, "biome", "");
				if (biomeName.empty())
				{
					g_engine->m_console->AddLine("ERROR: Missing column biome", DevConsole::COLOR_ERROR);
					return;
				}

				bool isColumnBiomeFound = false;
				for (int biomeIndex = 0; biomeIndex < (int)BiomeType::NUM_BIOME_TYPES; biomeIndex++)
				{
					if (GetBiomeNameFromBiomeType((BiomeType)biomeIndex) != biomeName) continue;
					loadedBiomes[index] = (BiomeType)biomeIndex;
					isColumnBiomeFound = true;
					break;
				}

				if (!isColumnBiomeFound)
				{
					g_engine->m_console->AddLine("ERROR: Unknown column biome: " + std::string(biomeName), DevConsole::COLOR_ERROR);
					return;
				}
				isColumnOccupied[index] = true;
				loadedColumnCount++;
			}
			if (loadedColumnCount != columnCount)
			{
				g_engine->m_console->AddLine("ERROR: Biomes must contain every XY column", DevConsole::COLOR_ERROR);
				return;
			}
			blockElement = blockElement->NextSiblingElement();
			continue;
		}

		if (std::string(blockElement->Name()) != "Block")
		{
			g_engine->m_console->AddLine("ERROR: Unsupported schematic element: " + std::string(blockElement->Name()), DevConsole::COLOR_ERROR);
			return;
		}

		/// Validate Coord Value Framework
		SchematicBlock schematicBlock;
		Strings coordValues = ParseXmlAttribute(*blockElement, "coords", Strings());
		if (coordValues.size() != 3)
		{
			g_engine->m_console->AddLine("ERROR: Block coords require three values", DevConsole::COLOR_ERROR);
			return;
		}

		schematicBlock.m_blockCoords = ParseXmlAttribute(*blockElement, "coords", INVALID_COORDS);
		
		/// Validate Coords
		IntVec3 coords = schematicBlock.m_blockCoords;
		if (coords.x < 0 || coords.y < 0 || coords.z < 0 || coords.x >= dimensions.x || coords.y >= dimensions.y || coords.z >= dimensions.z)
		{
			g_engine->m_console->AddLine("ERROR: Block coords are outside schematic dimensions", DevConsole::COLOR_ERROR);
			return;
		}
		
		/// Validate Unique Block Coords
		int index = coords.x + dimensions.x * (coords.y + dimensions.y * coords.z);
		if (isPositionOccupied[index])
		{
			g_engine->m_console->AddLine("ERROR: Duplicate schematic block coords", DevConsole::COLOR_ERROR);
			return;
		}
		
		/// Validate Block and Variant
		isPositionOccupied[index] = true;
		int blockID = ParseXmlAttribute(*blockElement, "id", -1);
		int variant = ParseXmlAttribute(*blockElement, "variant", 0);
		if (blockID < 0 || blockID > MAX_SCHEMATIC_BLOCK_ID || variant < 0 || variant > MAX_SCHEMATIC_VARIANT)
		{
			g_engine->m_console->AddLine("ERROR: Block id or variant is outside its supported range", DevConsole::COLOR_ERROR);
			return;
		}
		
		BlockState& state = schematicBlock.m_block;
		state.m_blockID = (BlockID)blockID;
		state.m_variant = (unsigned char)variant;

		XmlElement const* element = blockElement->FirstChildElement();
		if (element)
		{
			if (std::string(element->Name()) != "Metadata" || element->NextSiblingElement() || element->FirstChildElement())
			{
				g_engine->m_console->AddLine("ERROR: Block requires at most one Metadata element", DevConsole::COLOR_ERROR);
				return;
			}

			state.m_hasMetadata = true;
			BlockMetadata& metadata = state.m_metadata;
			metadata.m_hasTintOverride = ParseXmlAttribute(*element, "tintOverride", false);
			Strings tintValues = ParseXmlAttribute(*element, "tint", Strings());
			if (element->Attribute("tint") && tintValues.size() != 4)
			{
				g_engine->m_console->AddLine("ERROR: Tint requires four RGBA values", DevConsole::COLOR_ERROR);
				return;
			}
			metadata.m_tint = ParseXmlAttribute(*element, "tint", Rgba8::WHITE);
			std::string axis = ParseXmlAttribute(*element, "axis", "z");
			if (axis != "x" && axis != "y" && axis != "z")
			{
				g_engine->m_console->AddLine("ERROR: Metadata axis must be x, y, or z", DevConsole::COLOR_ERROR);
				return;
			}
			if (axis == "x")
			{
				metadata.m_axis = BLOCK_AXIS_X;
			}
			else if (axis == "y")
			{
				metadata.m_axis = BLOCK_AXIS_Y;
			}
			else
			{
				metadata.m_axis = BLOCK_AXIS_Z;
			}

			BlockFaceRotation* rotations[6] = { &metadata.m_localNorthRotation, &metadata.m_localSouthRotation, &metadata.m_localWestRotation, &metadata.m_localEastRotation, &metadata.m_localTopRotation, &metadata.m_localBottomRotation };
			for (int face = 0; face < 6; face++)
			{
				int rotation = ParseXmlAttribute(*element, rotationNames[face], (int)BLOCK_ROTATION_0);
				if (rotation < BLOCK_ROTATION_0 || rotation > BLOCK_ROTATION_270)
				{
					g_engine->m_console->AddLine("ERROR: Face rotation must be an enum value from 1 to 4", DevConsole::COLOR_ERROR);
					return;
				}
				*rotations[face] = (BlockFaceRotation)rotation;
			}
		}
		std::string blockStateError = GetBlockStateError(state);
		if (!blockStateError.empty())
		{
			g_engine->m_console->AddLine("ERROR: Schematic contains an unknown block definition: " + blockStateError, DevConsole::COLOR_ERROR);
			return;
		}
		loadedBlocks.push_back(schematicBlock);
		blockElement = blockElement->NextSiblingElement();
	}
	if (loadedBlocks.size() != (size_t)blockCount)
	{
		g_engine->m_console->AddLine("ERROR: Schematic must contain every cell, including air", DevConsole::COLOR_ERROR);
		return;
	}

	m_blocks.swap(loadedBlocks);
	m_biomes.swap(loadedBiomes);
	m_dimensions = dimensions;
	m_playerOffset = playerOffset;
	m_fileName = std::filesystem::path(filePath).filename().string();
	AddToClipboard();
	
	g_engine->m_console->AddLine("Schematic " + m_fileName + " loaded. Paste the schematic with command: paste", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::OnCommand_schematic(EventArgs& args)
{
	std::string modeArgs = args.GetValue("mode", "");
	if (modeArgs == "list")
	{
		ListSchematics();
	}
	else if (modeArgs == "load" || modeArgs == "save")
	{
		std::string fileName = args.GetValue("name", "");
		std::filesystem::path path(fileName);
		if (path.has_parent_path() || path.has_root_path())
		{
			g_engine->m_console->AddLine("ERROR: Specify a schematic filename in Data/Schematics", DevConsole::COLOR_ERROR);
			return;
		}

		if (modeArgs == "save")
		{
			ExportSchematic(fileName);
			return;
		}

		std::string filePath = GetFilePath(fileName);
		if (!filePath.empty()) LoadSchematic(filePath);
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

//--------------------------------------------------------------------------------------------------------------------------------------------------
int SchematicManager::GetBlockCount(IntVec3 const& dimensions) const
{
	int blockCount = 1;
	int sizes[3] = { dimensions.x, dimensions.y, dimensions.z };
	for (int axis = 0; axis < 3; axis++)
	{
		if (sizes[axis] <= 0 || sizes[axis] > MAX_SCHEMATIC_BLOCK_COUNT / blockCount)
		{
			g_engine->m_console->AddLine("ERROR: Invalid schematic dimensions or volume exceeds 1048576 blocks", DevConsole::COLOR_ERROR);
			return 0;
		}
		blockCount *= sizes[axis];
	}
	return blockCount;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::string SchematicManager::GetFilePath(std::string const& fileName) const
{
	if (fileName.empty())
	{
		g_engine->m_console->AddLine("ERROR: File name cannot be empty", DevConsole::COLOR_ERROR);
		return "";
	}

	std::filesystem::path path(fileName);
	std::string leaf = path.filename().string();
	if (leaf.empty() || leaf == "." || leaf == ".." || leaf.back() == '.' || leaf.back() == ' ')
	{
		g_engine->m_console->AddLine("ERROR: Invalid schematic filename", DevConsole::COLOR_ERROR);
		return "";
	}

	std::string const invalidCharacters = "/\\:*?\"<>|";
	for (unsigned char character : leaf)
	{
		if (character < 32 || invalidCharacters.find(character) != std::string::npos)
		{
			g_engine->m_console->AddLine("ERROR: Schematic filename contains invalid characters", DevConsole::COLOR_ERROR);
			return "";
		}
	}
	if (!path.is_absolute() && path.has_parent_path())
	{
		g_engine->m_console->AddLine("ERROR: Enter a schematic filename or select a location in the save dialog", DevConsole::COLOR_ERROR);
		return "";
	}

	if (!path.has_extension())
	{
		path += SCHEMATIC_TAG_FILE_EXTENSION;
	}

	if (path.extension() != SCHEMATIC_TAG_FILE_EXTENSION)
	{
		g_engine->m_console->AddLine("ERROR: Schematic files must use .xml", DevConsole::COLOR_ERROR);
		return "";
	}

	if (path.is_absolute()) return path.string();
	return (std::filesystem::path(SCHEMATIC_DEFAULT_FILE_PATH) / path).string();
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
std::string SchematicManager::GetBlockStateError(BlockState const& state) const
{
	if ((int)state.m_blockID < 0 || (int)state.m_blockID > MAX_SCHEMATIC_BLOCK_ID)									return "Block id is outside its supported range";
	if (!BlockDefinition::GetByID(state.m_blockID))																	return "Unknown block definition";
	if (!state.m_hasMetadata)																						return "";

	BlockMetadata const& metadata = state.m_metadata;
	if (metadata.m_axis != BLOCK_AXIS_X && metadata.m_axis != BLOCK_AXIS_Y && metadata.m_axis != BLOCK_AXIS_Z)		return "Invalid block axis";
	
	BlockFaceRotation rotations[6] = { metadata.m_localNorthRotation, metadata.m_localSouthRotation, metadata.m_localWestRotation, metadata.m_localEastRotation, metadata.m_localTopRotation, metadata.m_localBottomRotation };
	for (int face = 0; face < 6; face++)
	{
		if (rotations[face] < BLOCK_ROTATION_0 || rotations[face] > BLOCK_ROTATION_270)								return "Invalid face rotation";
	}
	return "";
}