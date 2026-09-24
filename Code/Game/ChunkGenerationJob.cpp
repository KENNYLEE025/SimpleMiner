#include "ChunkGenerationJob.hpp"


ChunkGenerationJob::ChunkGenerationJob(Chunk* chunk)
	: m_chunk(chunk)
{
}

void ChunkGenerationJob::Execute()
{
	if (!m_chunk)
	{
		return;
	}

	m_chunk->m_state = ChunkState::ACTIVATING_GENERATING;
	m_chunk->GenerateBlocks();
	m_chunk->m_state = ChunkState::ACTIVATING_GENERATE_COMPLETE;
}
