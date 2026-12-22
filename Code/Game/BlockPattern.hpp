#pragma once

#include "Game/BlockState.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <string>
#include <vector>

//-------------------------------------------------------------------------
struct PaletteEntry
{
	BlockState m_block;
	double m_percentage;
};

//-------------------------------------------------------------------------
struct BlockPattern
{
	std::vector<BlockState> m_blocks;
	std::string m_paletteText;
	float m_perlinScale = 0.f;

	void ParsePattern(std::string blockList, std::string const& noiseType = "", std::string const& scaleText = "");
	double GetPercentage(size_t paletteIndex) const;
	size_t GetIndex(IntVec3 const& blockCoords, unsigned int worldSeed) const;

private:
	double			ParseNonnegativeDecimal(std::string const& numberText) const;
	void			ParsePalette(std::string paletteText, float perlinScale);
	PaletteEntry	ParsePaletteEntry(std::string const& entryText) const;
	void			BuildCumulativePercentages(std::vector<double> const& entryPercentages, double unweightedEntryPercentage);
	double			SampleUnitInterval(IntVec3 const& blockCoords, unsigned int worldSeed) const;

	std::vector<double> m_cumulativePercentages;
};
