#pragma once

//-------------------------------------------------------------------------
struct WorldGenerationSettings
{
	//-------------------------------------------------------------------------
	// Density Noise
	float			m_densityNoiseScale = 64.f;
	unsigned int	m_densityNoiseOctaves = 4;
	bool			m_isDensityNoiseEnabled = true;

	// Density Noise Bias
	int				m_densityTerrainHeight = 64;
	float			m_densityTerrainAmplitude = 23.f;		// TODO Fix this variable
	float			m_densityBiasPerZ = 0.031f;
	bool			m_isDensityBiasEnabled = true;

	//-------------------------------------------------------------------------
	// Continent
	float			m_continentNoiseScale = 1024.f;
	unsigned int	m_continentNoiseOctaves = 4;
	int				m_continentTerrainHeight = 16;
	float			m_continentSquashingBiasPerZ = 0.031f;
	bool			m_isContinentHeightOffsetEnabled = true;
	bool			m_isContinentSquashingFactorEnabled = true;

	// TODO Add Height Offset Curve and Squashing Factor Curve

	//-------------------------------------------------------------------------
	// Erosion
	float			m_erosionNoiseScale = 256.f;
	unsigned int	m_erosionNoiseOctaves = 4;
	bool			m_isErosionHeightOffsetEnabled = true;
	bool			m_isErosionSquashingFactorEnabled = true;
	int				m_erosionTerrainHeight = 16;
	float			m_erosionSquashingBiasPerZ = 0.008f;

	// TODO Add Height Offset Curve and Squashing Factor Curve

	//-------------------------------------------------------------------------
	// Peaks and Valleys
	float			m_pvNoiseScale = 256.f;
	unsigned int	m_pvNoiseOctaves = 4;
	bool			m_isPVHeightOffsetEnabled = true;
	bool			m_isPVSquashingFactorEnabled = true;
	int				m_pvTerrainHeight = 16;
	float			m_pvSquashingBiasPerZ = 0.008f;

	// TODO Add Height Offset Curve and Squashing Factor Curve

	//-------------------------------------------------------------------------
	// Temperature
	float			m_temperatureNoiseScale = 256.f;
	unsigned int	m_temperatureNoiseOctaves = 2;

	//-------------------------------------------------------------------------
	// Humidity
	float			m_humidityNoiseScale = 256.f;
	unsigned int	m_humidityNoiseOctaves = 3;

	//-------------------------------------------------------------------------
	// Other Settings
	bool			m_isSeaEnabled = true;
	int				m_seaLevel = 63;
	bool			m_isBlockReplacementEnabled = true;
	bool			m_isTreeGenerationEnabled = true;
};