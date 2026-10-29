#include "Game/BrushSystem.hpp"

#include "Game/EditorSystem.hpp"

#include "Engine/Core/Engine.hpp"
#include "Engine/Core/EngineCommon.hpp"

#include <string>

//--------------------------------------------------------------------------------------------------------------------------------------------------
extern BrushSystem* g_brushSystem = nullptr;

//--------------------------------------------------------------------------------------------------------------------------------------------------
BrushSystem::BrushSystem(EditorSystem* owner)
	: m_owner(owner)
{
	g_brushSystem = this;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
BrushSystem::~BrushSystem()
{
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::SubscribeEvents()
{
	g_engine->m_events->SubscribeEventCallbackFunction("brush", Command_brush);
	g_engine->m_events->SubscribeEventCallbackFunction("cylinder", Command_cylinder);
	g_engine->m_events->SubscribeEventCallbackFunction("cyl", Command_cylinder);
	g_engine->m_events->SubscribeEventCallbackFunction("sphere", Command_sphere);
	g_engine->m_events->SubscribeEventCallbackFunction("cube", Command_cube);
	g_engine->m_events->SubscribeEventCallbackFunction("gmask", Command_globalmask);
	g_engine->m_events->SubscribeEventCallbackFunction("globalmask", Command_globalmask);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::UnsubscribeEvents()
{
	g_engine->m_events->UnSubscribeEventCallbackFunction("brush", Command_brush);
	g_engine->m_events->UnSubscribeEventCallbackFunction("cylinder", Command_cylinder);
	g_engine->m_events->UnSubscribeEventCallbackFunction("cyl", Command_cylinder);
	g_engine->m_events->UnSubscribeEventCallbackFunction("sphere", Command_sphere);
	g_engine->m_events->UnSubscribeEventCallbackFunction("cube", Command_cube);
	g_engine->m_events->UnSubscribeEventCallbackFunction("gmask", Command_globalmask);
	g_engine->m_events->UnSubscribeEventCallbackFunction("globalmask", Command_globalmask);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::Update(float deltaSeconds)
{
	UNUSED(deltaSeconds);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::Render() const
{

}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_brush(EventArgs& args)
{
	UNUSED(args);
	m_isEnabled = !m_isEnabled;
	if (!m_isEnabled)
	{
		m_brushType = NONE;
		m_affectedBlocks.clear();
		m_maskedBlocks.clear();
	}

	std::string brushEnabledText = m_isEnabled ? "Enabled" : "Disabled";
	g_engine->m_console->AddLine(brushEnabledText + " brush", DevConsole::COLOR_INFO_MINOR);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_sphere(EventArgs& args)
{
	if (!args.HasKey("radius"))
	{
		g_engine->m_console->AddLine("ERROR: You must add radius as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: sphere radius=5 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: sphere radius=8 blocks=stone,graywool,coalore", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("block"))
	{
		g_engine->m_console->AddLine("ERROR: You must add block as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: sphere radius=5 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: sphere radius=8 blocks=stone,graywool,coalore", DevConsole::COLOR_ERROR);
		return;
	}

	int sphereRadius = args.GetValue("radius", 0);
	if (sphereRadius <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Radius of a sphere brush cannot be less than or equal to zero", DevConsole::COLOR_ERROR);
		return;
	}
	m_radius = sphereRadius;
	
	if (args.HasKey("hollow"))
	{
		m_isHollow = args.GetValue("hollow", false);
	}
	else
	{
		m_isHollow = false;
	}

	std::string rawBlocksText = args.GetValue("block", "");
	if (rawBlocksText.empty())
	{
		g_engine->m_console->AddLine("ERROR: Invalid block arguments for command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: sphere radius=5 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: sphere radius=8 blocks=stone,graywool,coalore", DevConsole::COLOR_ERROR);
		return;
	}

	m_affectedBlocks.clear();
	Strings splitStrings = SplitStringOnDelimiter(rawBlocksText, ',');
	for (std::string const& stringName : splitStrings)
	{
		BlockID blockID = AIR;
		unsigned char blockVariant = 0;

		if (!BlockDefinition::GetBlockAndVariantByName(stringName, blockID, blockVariant))
		{
			g_engine->m_console->AddLine(Stringf("ERROR: Could not find block '%s'", stringName.c_str()), DevConsole::COLOR_ERROR);
			return;
		}

		Block block = Block(blockID, blockVariant);
		m_affectedBlocks.push_back(block);
	}

	// Reset irrelevant variables
	m_height = 0;
	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;

	m_brushType = SPHERE;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_cylinder(EventArgs& args)
{
	if (!args.HasKey("radius"))
	{
		g_engine->m_console->AddLine("ERROR: You must add radius as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cylinder radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cyl radius=5 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("height"))
	{
		g_engine->m_console->AddLine("ERROR: You must add height as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cylinder radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cyl radius=5 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("block"))
	{
		g_engine->m_console->AddLine("ERROR: You must add block as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cylinder radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cyl radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}

	int sphereRadius = args.GetValue("radius", 0);
	if (sphereRadius <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Radius of a cylinder brush cannot be less than or equal to zero", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cylinder radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cyl radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}

	int height = args.GetValue("height", 0);
	if (height <= 0)
	{
		g_engine->m_console->AddLine("ERROR: Height of a cylinder brush cannot be less than or equal to zero", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cylinder radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cyl radius=5 height=3 blocks=obsidian", DevConsole::COLOR_ERROR);
	}

	if (args.HasKey("hollow"))
	{
		m_isHollow = args.GetValue("hollow", false);
	}
	else
	{
		m_isHollow = false;
	}

	m_radius = sphereRadius;
	m_height = height;
	m_sizeX = 0;
	m_sizeY = 0;
	m_sizeZ = 0;

	// TODO: GET ALL BLOCKS

	m_brushType = CYLINDER;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_cube(EventArgs& args)
{
	if (!args.HasKey("x"))
	{
		g_engine->m_console->AddLine("ERROR: You must add x as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cube x=5 y=3 z=6 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("y"))
	{
		g_engine->m_console->AddLine("ERROR: You must add y as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cube x=5 y=3 z=6 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("z"))
	{
		g_engine->m_console->AddLine("ERROR: You must add z as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cube x=5 y=3 z=6 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}
	if (!args.HasKey("block"))
	{
		g_engine->m_console->AddLine("ERROR: You must add block as a parameter for this command", DevConsole::COLOR_ERROR);
		g_engine->m_console->AddLine("Usage: cube x=5 y=3 z=6 blocks=obsidian", DevConsole::COLOR_ERROR);
		return;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
void BrushSystem::OnCommand_globalmask(EventArgs& args)
{
	if (args.HasKey("block"))
	{

	}
	else
	{
		m_maskedBlocks.clear();
	}
	// TODO: GET ALL BLOCKS
	UNUSED(args);
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_brush(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_brush(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_sphere(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_sphere(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_cylinder(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_cylinder(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_cube(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_cube(args);
	return true;
}

//--------------------------------------------------------------------------------------------------------------------------------------------------
bool BrushSystem::Command_globalmask(EventArgs& args)
{
	if (!g_brushSystem)
	{
		g_engine->m_console->AddLine("ERROR: g_brushSystem is not valid", DevConsole::COLOR_ERROR);
		return true;
	}
	g_brushSystem->OnCommand_globalmask(args);
	return true;
}