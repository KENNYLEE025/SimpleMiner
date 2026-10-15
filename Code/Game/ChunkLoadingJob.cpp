#include "Game/ChunkLoadingJob.hpp"

#include "Game/Chunk.hpp"

ChunkLoadingJob::ChunkLoadingJob(Chunk* chunk)
	: m_chunk(chunk)
{
}

void ChunkLoadingJob::Execute()
{
	if (!m_chunk)	return;

	m_chunk->m_state = ChunkState::ACTIVATING_LOADING;
	m_loadSucceeded = m_chunk->LoadChunkFromFile();
	m_chunk->m_state = ChunkState::ACTIVATING_LOAD_COMPLETE;
}
