#pragma once

#include "Engine/JobSystem/Job.hpp"

class Chunk;

class ChunkLoadingJob : public Job
{
public:
	ChunkLoadingJob(Chunk* chunk);
	virtual ~ChunkLoadingJob() = default;

	virtual void Execute() override;

public:
	Chunk* m_chunk = nullptr;
	bool m_loadSucceeded = false;
};