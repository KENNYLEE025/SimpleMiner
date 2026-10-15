#pragma once

#include "Game/Chunk.hpp"
#include "Game/WorldGenerationSettings.hpp"

#include "Engine/JobSystem/Job.hpp"

class ChunkGenerationJob : public Job
{
public:
	ChunkGenerationJob(Chunk* chunk, WorldGenerationSettings const& settings);
	virtual ~ChunkGenerationJob() = default;

	virtual void Execute();

public:
	Chunk* m_chunk = nullptr;

private:
	WorldGenerationSettings m_settings;
};