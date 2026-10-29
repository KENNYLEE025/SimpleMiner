#pragma once

#include "Engine/Core/EventSystem.hpp"

#include <vector>

//--------------------------------------------------------------------------------------------------------------------------------------------------
class Block;
class EditorSystem;

//--------------------------------------------------------------------------------------------------------------------------------------------------
enum BrushType
{
	NONE,
	SPHERE,
	CYLINDER,
	CUBE,
};

//--------------------------------------------------------------------------------------------------------------------------------------------------
class BrushSystem
{
public:
	BrushSystem() = default;
	BrushSystem(EditorSystem* owner);
	~BrushSystem();

	void				SubscribeEvents();
	void				UnsubscribeEvents();

	void				Update(float deltaSeconds);
	void				Render() const;

	void				OnCommand_brush(EventArgs& args);
	
	void				OnCommand_sphere(EventArgs& args);
	void				OnCommand_cylinder(EventArgs& args);
	void				OnCommand_cube(EventArgs& args);
	void				OnCommand_globalmask(EventArgs& args);

public:
	static bool			Command_brush(EventArgs& args);

	static bool			Command_sphere(EventArgs& args);
	static bool			Command_cylinder(EventArgs& args);
	static bool			Command_cube(EventArgs& args);
	static bool			Command_globalmask(EventArgs& args);

public:
	EditorSystem*		m_owner = nullptr;

	BrushType			m_brushType = NONE;

private:
	bool				m_isEnabled = false;

	std::vector<Block>	m_affectedBlocks;
	std::vector<Block>	m_maskedBlocks;
	bool				m_isHollow = false;

	int					m_radius	= 0;			// Radius of a cylinder/sphere
	int					m_height	= 0;			// Height of a cylinder
	int					m_sizeX		= 0;			// Size of face X
	int					m_sizeY		= 0;			// Size of face Y
	int					m_sizeZ		= 0;			// Size of face Z
};