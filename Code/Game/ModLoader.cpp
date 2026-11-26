#include "Game/ModLoader.hpp"

#include "Game/BlockDefinition.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/FileUtils.hpp"
#include "Engine/Core/XmlUtils.hpp"
#include "Engine/Math/IntVec2.hpp"
#include "Engine/Renderer/Renderer.hpp"
#include "ThirdParty/stb/stb_image.h"

#include <filesystem>
#include <vector>


//-------------------------------------------------------------------------
void ModLoader::LoadModdedBlockDefinitions(std::string const& modDirectory, std::string const& registryPath, std::string const& spriteSheetName, IntVec2 const& spriteGrid, Texture*& out_texture)
{
	std::vector<BlockDefinition*>& blockDefinitions = BlockDefinition::s_definitions;
	out_texture = nullptr;

	std::error_code fileError;
	std::filesystem::file_status modStatus = std::filesystem::status(modDirectory, fileError);
	if (modStatus.type() == std::filesystem::file_type::not_found) return;
	if (fileError || !std::filesystem::is_directory(modStatus))
	{
		g_engine->m_console->AddLine("ERROR: Unable to open mod directory " + modDirectory, DevConsole::COLOR_ERROR);
		return;
	}

	if (spriteGrid.x <= 0 || spriteGrid.y <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Unable to initialize mod spritesheet for " + modDirectory, DevConsole::COLOR_ERROR);
		return;
	}

	std::string xmlFilePath = modDirectory + "/BlockDefinitions.xml";
	if (!std::filesystem::is_regular_file(xmlFilePath, fileError))
	{
		g_engine->m_console->AddLine("ERROR: Missing or unreadable mod block definitions " + xmlFilePath, DevConsole::COLOR_ERROR);
		return;
	}

	XmlDocument doc;
	XmlResult docResult = doc.LoadFile(xmlFilePath.c_str());
	XmlElement const* root = doc.RootElement();
	if (docResult != tinyxml2::XML_SUCCESS || !root || std::string(root->Name()) != "Definitions")
	{
		g_engine->m_console->AddLine("ERROR: Invalid mod block definitions " + xmlFilePath, DevConsole::COLOR_ERROR);
		return;
	}

	std::vector<ModBlock> modBlocks;
	XmlDocument registry;
	std::filesystem::file_status registryStatus = std::filesystem::status(registryPath, fileError);
	if (registryStatus.type() != std::filesystem::file_type::not_found)
	{
		if (fileError || !std::filesystem::is_regular_file(registryStatus))
		{
			g_engine->m_console->AddLine("ERROR: Unable to open block registry " + registryPath, DevConsole::COLOR_ERROR);
			return;
		}

		XmlResult registryResult = registry.LoadFile(registryPath.c_str());
		XmlElement const* registryRoot = registry.RootElement();
		if (registryResult != tinyxml2::XML_SUCCESS || !registryRoot ||
			std::string(registryRoot->Name()) != "BlockRegistry")
		{
			g_engine->m_console->AddLine("ERROR: Invalid block registry " + registryPath, DevConsole::COLOR_ERROR);
			return;
		}

		XmlElement const* entry = registryRoot->FirstChildElement("Block");
		while (entry)
		{
			std::string key = ParseXmlAttribute(*entry, "key", std::string());
			int id = ParseXmlAttribute(*entry, "id", -1);
			if (key.empty() || id < 256 || id > MAX_BLOCK_ID)
			{
				g_engine->m_console->AddLine("ERROR: Invalid block mapping in " + registryPath, DevConsole::COLOR_ERROR);
				return;
			}

			for (ModBlock const& block : modBlocks)
			{
				if (block.m_key == key || block.m_id == id)
				{
					g_engine->m_console->AddLine("ERROR: Duplicate block mapping in " + registryPath, DevConsole::COLOR_ERROR);
					return;
				}
			}

			ModBlock block;
			block.m_key = key;
			block.m_id = id;
			modBlocks.push_back(block);
			entry = entry->NextSiblingElement("Block");
		}
	}

	size_t savedBlockCount = modBlocks.size();
	XmlElement const* element = root->FirstChildElement("BlockDefinition");
	if (!element)
	{
		g_engine->m_console->AddLine("ERROR: No mod block definitions in " + xmlFilePath, DevConsole::COLOR_ERROR);
		return;
	}

	while (element)
	{
		std::string key = ParseXmlAttribute(*element, "key", std::string());
		int definitionID = ParseXmlAttribute(*element, "id", -1);
		if (key.empty() || definitionID < 256 || definitionID > MAX_BLOCK_ID)
		{
			g_engine->m_console->AddLine("ERROR: Invalid mod block key or ID in " + xmlFilePath, DevConsole::COLOR_ERROR);
			return;
		}

		ModBlock* modBlock = nullptr;
		for (ModBlock& block : modBlocks)
		{
			if (block.m_key == key)
			{
				modBlock = &block;
				break;
			}
		}

		if (!modBlock)
		{
			for (ModBlock const& block : modBlocks)
			{
				if (block.m_id == definitionID)
				{
					g_engine->m_console->AddLine("ERROR: Duplicate mod block ID for " + key, DevConsole::COLOR_ERROR);
					return;
				}
			}

			ModBlock block;
			block.m_key = key;
			block.m_id = definitionID;
			modBlocks.push_back(block);
			modBlock = &modBlocks.back();
		}

		if (modBlock->m_element)
		{
			g_engine->m_console->AddLine("ERROR: Duplicate mod block key " + key, DevConsole::COLOR_ERROR);
			return;
		}

		BlockDefinition const* existingDefinition = BlockDefinition::GetByID(modBlock->m_id);
		if (existingDefinition)
		{
			g_engine->m_console->AddLine("ERROR: Block ID collision for " + key, DevConsole::COLOR_ERROR);
			return;
		}

		modBlock->m_element = element;
		element = element->NextSiblingElement("BlockDefinition");
	}

	for (ModBlock const& block : modBlocks)
	{
		if (!block.m_element)
		{
			g_engine->m_console->AddLine("ERROR: Missing saved mod block " + block.m_key, DevConsole::COLOR_ERROR);
			return;
		}
	}

	std::string spriteSheetPath = modDirectory + "/Images/" + spriteSheetName;
	if (!std::filesystem::is_regular_file(spriteSheetPath, fileError))
	{
		g_engine->m_console->AddLine("ERROR: Missing or unreadable mod spritesheet " + spriteSheetPath, DevConsole::COLOR_ERROR);
		return;
	}

	std::vector<uint8_t> spriteSheetBytes;
	int bytesRead = FileUtils::FileReadToBuffer(spriteSheetBytes, spriteSheetPath);
	if (bytesRead <= 0 || (size_t)bytesRead != spriteSheetBytes.size())
	{
		g_engine->m_console->AddLine("ERROR: Unable to read mod spritesheet " + spriteSheetPath, DevConsole::COLOR_ERROR);
		return;
	}

	int width = 0;
	int height = 0;
	int channels = 0;
	unsigned char* pixels = stbi_load_from_memory(spriteSheetBytes.data(), bytesRead, &width, &height, &channels, 0);
	if (!pixels)
	{
		g_engine->m_console->AddLine("ERROR: Unable to decode mod spritesheet " + spriteSheetPath, DevConsole::COLOR_ERROR);
		return;
	}
	stbi_image_free(pixels);

	if (width <= 0 || height <= 0 || width % spriteGrid.x != 0 || height % spriteGrid.y != 0)
	{
		g_engine->m_console->AddLine("ERROR: Mod spritesheet dimensions do not match its grid " + spriteSheetPath, DevConsole::COLOR_ERROR);
		return;
	}

	Texture* texture = g_engine->m_renderer->CreateOrGetTextureFromFile(spriteSheetPath.c_str());
	if (!texture)
	{
		g_engine->m_console->AddLine("ERROR: Unable to load mod spritesheet " + spriteSheetPath, DevConsole::COLOR_ERROR);
		return;
	}

	blockDefinitions.reserve(blockDefinitions.size() + modBlocks.size());
	if (modBlocks.size() != savedBlockCount)
	{
		std::filesystem::path registryDirectory = std::filesystem::path(registryPath).parent_path();
		if (!registryDirectory.empty())
		{
			std::filesystem::create_directories(registryDirectory, fileError);
			if (fileError)
			{
				g_engine->m_console->AddLine("ERROR: Unable to create save directory " + registryDirectory.string(), DevConsole::COLOR_ERROR);
				return;
			}
		}

		XmlDocument updatedRegistry;
		XmlElement* registryRoot = updatedRegistry.NewElement("BlockRegistry");
		updatedRegistry.InsertEndChild(registryRoot);

		for (ModBlock const& block : modBlocks)
		{
			XmlElement* entry = updatedRegistry.NewElement("Block");
			entry->SetAttribute("key", block.m_key.c_str());
			entry->SetAttribute("id", block.m_id);
			registryRoot->InsertEndChild(entry);
		}

		std::string tempPath = registryPath + ".tmp.xml";
		XmlResult saveResult = updatedRegistry.SaveFile(tempPath.c_str());
		if (saveResult != tinyxml2::XML_SUCCESS)
		{
			g_engine->m_console->AddLine("ERROR: Unable to save block registry " + registryPath, DevConsole::COLOR_ERROR);
			return;
		}

		std::filesystem::rename(tempPath, registryPath, fileError);
		if (fileError)
		{
			g_engine->m_console->AddLine("ERROR: Unable to replace block registry " + registryPath, DevConsole::COLOR_ERROR);
			return;
		}
	}

	for (ModBlock const& block : modBlocks)
	{
		BlockID blockID = static_cast<BlockID>(block.m_id);
		BlockDefinition* definition = new BlockDefinition(*block.m_element, blockID);
		blockDefinitions.push_back(definition);
	}

	out_texture = texture;
}
