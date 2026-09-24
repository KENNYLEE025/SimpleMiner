#pragma once

#include "Game/Chunk.hpp"

#include "Engine/JobSystem/Job.hpp"

class ChunkGenerationJob : public Job
{
public:
	ChunkGenerationJob(Chunk* chunk);
	virtual ~ChunkGenerationJob() = default;

	virtual void Execute();

public:
	Chunk* m_chunk = nullptr;
};