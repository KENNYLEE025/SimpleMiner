#include "Game/BlockPattern.hpp"

#include "Game/BlockDefinition.hpp"
#include "ThirdParty/Noise/RawNoise.hpp"
#include "ThirdParty/Noise/SmoothNoise.hpp"

#include <cmath>
#include <cstdlib>

//-------------------------------------------------------------------------
constexpr double FULL_PALETTE_PERCENTAGE = 100.0;
constexpr double UNSPECIFIED_PERCENTAGE = -1.0;

//-------------------------------------------------------------------------
double BlockPattern::ParseNonnegativeDecimal(std::string const& numberText) const
{
	if (numberText.empty())													return -1.0;
	if (numberText.find_first_not_of("0123456789.") != std::string::npos)	return -1.0;

	char* endOfNumber = nullptr;
	double number = std::strtod(numberText.c_str(), &endOfNumber);
	if (*endOfNumber != '\0')		return -1.0;
	if (!std::isfinite(number))		return -1.0;
	
	return number;
}

//-------------------------------------------------------------------------
PaletteEntry BlockPattern::ParsePaletteEntry(std::string const& entryText) const
{
	PaletteEntry entry;
	entry.m_percentage = UNSPECIFIED_PERCENTAGE;
	entry.m_block.m_blockID = INVALID_BLOCK_ID;

	size_t firstCharacter = entryText.find_first_not_of(" \t");
	if (firstCharacter == std::string::npos) return entry;

	size_t lastCharacter = entryText.find_last_not_of(" \t");
	std::string blockName = entryText.substr(firstCharacter, lastCharacter - firstCharacter + 1);
	size_t percentSign = blockName.find('%');
	if (percentSign != std::string::npos)
	{
		std::string percentageText = blockName.substr(0, percentSign);
		double percentage = ParseNonnegativeDecimal(percentageText);
		if (percentage < 0.0 || percentage > FULL_PALETTE_PERCENTAGE) return entry;

		entry.m_percentage = percentage;
		blockName.erase(0, percentSign + 1);
	}

	entry.m_block = BlockDefinition::GetBlockAndVariantByName(blockName);
	return entry;
}

//-------------------------------------------------------------------------
void BlockPattern::BuildCumulativePercentages(std::vector<double> const& entryPercentages, double unweightedEntryPercentage)
{
	m_cumulativePercentages.clear();
	m_cumulativePercentages.reserve(entryPercentages.size());

	double runningPercentage = 0.0;
	for (double entryPercentage : entryPercentages)
	{
		if (entryPercentage == UNSPECIFIED_PERCENTAGE) entryPercentage = unweightedEntryPercentage;
		runningPercentage += entryPercentage;
		m_cumulativePercentages.push_back(runningPercentage);
	}

	// Scale the cumulative weights to the sampling range.
	for (double& cumulativePercentage : m_cumulativePercentages)
	{
		cumulativePercentage = (cumulativePercentage / runningPercentage) * FULL_PALETTE_PERCENTAGE;
	}
}

//-------------------------------------------------------------------------
void BlockPattern::ParsePalette(std::string paletteText, float perlinScale)
{
	if (paletteText.empty()) return;

	std::vector<BlockState> paletteBlocks;
	std::vector<double> entryPercentages;
	double explicitPercentageTotal = 0.0;
	size_t unweightedEntryCount = 0;
	size_t entryStart = 0;
	while (entryStart <= paletteText.size())
	{
		size_t nextComma = paletteText.find(',', entryStart);
		size_t entryEnd = nextComma;
		if (entryEnd == std::string::npos) entryEnd = paletteText.size();

		std::string entryText = paletteText.substr(entryStart, entryEnd - entryStart);
		PaletteEntry entry = ParsePaletteEntry(entryText);
		if (entry.m_block.m_blockID == INVALID_BLOCK_ID)		return;

		if (entry.m_percentage == UNSPECIFIED_PERCENTAGE)
		{
			unweightedEntryCount++;
		}
		else
		{
			explicitPercentageTotal += entry.m_percentage;
		}
		paletteBlocks.push_back(entry.m_block);
		entryPercentages.push_back(entry.m_percentage);

		if (nextComma == std::string::npos)				break;
		entryStart = nextComma + 1;
	}

	if (unweightedEntryCount == 0 && explicitPercentageTotal == 0.0)	return;

	double unweightedEntryPercentage = 0.0;
	if (unweightedEntryCount > 0 && explicitPercentageTotal < FULL_PALETTE_PERCENTAGE)
	{
		double unassignedPercentage = FULL_PALETTE_PERCENTAGE - explicitPercentageTotal;
		unweightedEntryPercentage = unassignedPercentage / (double)unweightedEntryCount;
	}

	m_blocks.swap(paletteBlocks);
	m_paletteText.swap(paletteText);
	m_perlinScale = perlinScale;
	BuildCumulativePercentages(entryPercentages, unweightedEntryPercentage);
}

//-------------------------------------------------------------------------
void BlockPattern::ParsePattern(std::string blockList, std::string const& noiseType, std::string const& scaleText)
{
	m_blocks.clear();
	m_paletteText.clear();
	m_cumulativePercentages.clear();
	m_perlinScale = 0.f;

	if (noiseType.empty() && scaleText.empty())
	{
		ParsePalette(std::move(blockList), 0.f);
		return;
	}

	if (ToLower(noiseType) != "perlin")	return;

	double perlinScale = 16.0;
	if (!scaleText.empty())	perlinScale = ParseNonnegativeDecimal(scaleText);
	if (perlinScale < 1.0 || perlinScale > 1048576.0)	return;

	ParsePalette(std::move(blockList), (float)perlinScale);
}

//-------------------------------------------------------------------------
double BlockPattern::GetPercentage(size_t paletteIndex) const
{
	if (paletteIndex >= m_cumulativePercentages.size())	return 0.0;

	double previousPercentage = 0.0;
	if (paletteIndex > 0)	previousPercentage = m_cumulativePercentages[paletteIndex - 1];
	return m_cumulativePercentages[paletteIndex] - previousPercentage;
}

//-------------------------------------------------------------------------
double BlockPattern::SampleUnitInterval(IntVec3 const& blockCoords, unsigned int worldSeed) const
{
	if (m_perlinScale <= 0.f)
	{
		unsigned int coordinateHash = Get3dNoiseUint(blockCoords.x, blockCoords.y, blockCoords.z, worldSeed);
		constexpr double UINT32_VALUE_COUNT = 4294967296.0;
		return (double)coordinateHash / UINT32_VALUE_COUNT;
	}

	constexpr unsigned int PERLIN_OCTAVE_COUNT = 1;
	constexpr float PERLIN_OCTAVE_PERSISTENCE = 0.5f;
	constexpr float PERLIN_OCTAVE_SCALE = 2.f;
	constexpr bool RENORMALIZE_PERLIN = true;
	float noiseX = (float)blockCoords.x;
	float noiseY = (float)blockCoords.y;
	float noiseZ = (float)blockCoords.z;
	float perlinNoise = Compute3dPerlinNoise(noiseX, noiseY, noiseZ, m_perlinScale, PERLIN_OCTAVE_COUNT, PERLIN_OCTAVE_PERSISTENCE, PERLIN_OCTAVE_SCALE, RENORMALIZE_PERLIN, worldSeed);

	// Convert signed noise to the palette's half-open sampling range.
	double unitSample = (perlinNoise + 1.0) * 0.5;
	if (unitSample < 0.0)			return 0.0;
	if (unitSample >= 1.0)			return 0.999999999;
	return unitSample;
}

//-------------------------------------------------------------------------
size_t BlockPattern::GetIndex(IntVec3 const& blockCoords, unsigned int worldSeed) const
{
	if (m_blocks.size() <= 1)		return 0;

	double sampledPercentage = SampleUnitInterval(blockCoords, worldSeed) * FULL_PALETTE_PERCENTAGE;
	for (size_t paletteIndex = 0; paletteIndex < m_cumulativePercentages.size(); paletteIndex++)
	{
		if (sampledPercentage < m_cumulativePercentages[paletteIndex]) return paletteIndex;
	}
	return m_cumulativePercentages.size() - 1;
}
