#pragma once

#include "Game/Chunk.hpp"
#include "Engine/JobSystem/Job.hpp"

class ChunkSavingJob : public Job
{
public:
	ChunkSavingJob(Chunk* chunk);
	virtual ~ChunkSavingJob() = default;

	virtual void Execute() override;

public:
	Chunk* m_chunk = nullptr;
	bool m_saveSucceeded = false;
};