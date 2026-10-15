#include "ChunkGenerationJob.hpp"


ChunkGenerationJob::ChunkGenerationJob(Chunk* chunk, WorldGenerationSettings const& settings)
	: m_chunk(chunk)
{
	m_settings = settings;
}

void ChunkGenerationJob::Execute()
{
	if (!m_chunk)
	{
		return;
	}

	m_chunk->m_state = ChunkState::ACTIVATING_GENERATING;
	m_chunk->GenerateBlocks(m_settings);
	m_chunk->m_state = ChunkState::ACTIVATING_GENERATE_COMPLETE;
}
