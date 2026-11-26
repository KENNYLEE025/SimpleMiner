#pragma once

#include "Engine/Core/XmlUtils.hpp"

#include <string>


class Texture;
struct IntVec2;

struct ModBlock
{
	std::string m_key;
	int m_id = -1;
	XmlElement const* m_element = nullptr;
};

class ModLoader
{
public:
	void LoadModdedBlockDefinitions(std::string const& modDirectory, std::string const& registryPath, std::string const& spriteSheetName, IntVec2 const& spriteGrid, Texture*& out_texture);
};
