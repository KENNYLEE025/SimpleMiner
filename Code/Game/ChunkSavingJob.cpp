#include "Game/ChunkSavingJob.hpp"

ChunkSavingJob::ChunkSavingJob(Chunk* chunk)
	: m_chunk(chunk)
{
}

void ChunkSavingJob::Execute()
{
	if (!m_chunk)
	{
		return;
	}

	m_chunk->m_state = ChunkState::DEACTIVATING_SAVING;

	m_saveSucceeded = m_chunk->SaveChunkToFile();

	m_chunk->m_state = ChunkState::DEACTIVATING_SAVE_COMPLETE;
}
