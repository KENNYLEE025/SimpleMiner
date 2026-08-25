#pragma once

class Block
{
public:
	Block() = default;
	Block(unsigned char blockData);
	~Block();

public:
	unsigned char m_blockData = 0;
};