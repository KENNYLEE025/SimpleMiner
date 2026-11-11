#include "Game/SchematicManager.hpp"

#include "Game/EditorSystem.hpp"
#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"
#include "Engine/Core/FileUtils.hpp"

//--------------------------------------------------------------------------------------------------------------------------------------------------
extern SchematicManager* g_schematicManager = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
SchematicManager::SchematicManager(EditorSystem* owner)
	: m_owner(owner)
{

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
SchematicManager::~SchematicManager()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::SubscribeCommands()
{
	g_engine->m_events->SubscribeEventCallbackFunction("schematic", Command_schematic);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::UnsubscribeCommands()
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
	std::string fileContentText;
	int numBytesRead = FileUtils::FileReadToString(fileContentText, filePath);
	if (numBytesRead <= 0)		return false;
	

	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void SchematicManager::OnCommand_schematic(EventArgs& args)
{
	std::string schematicLocation = "Data/Schematics/";
	std::string modeArgs = args.GetValue("mode", "");
	if (modeArgs == "list")
	{
		
	}
	else if (modeArgs == "open")
	{
		// LoadFromFile()
	}
	else if (modeArgs == "load")
	{
		std::string fileNameArgs = args.GetValue("name", "");
		std::string filePath = DEFAULT_FILE_PATH + fileNameArgs;

		bool isSchematicLoadingSuccessful = TryLoadSchematic(filePath);
		
	}
	else if (modeArgs == "save")
	{
		std::string fileNameArgs = args.GetValue("name", "");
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