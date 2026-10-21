#pragma once

#include "Game/Block.hpp"
#include "Engine/Math/IntVec3.hpp"

#include <vector>

//-------------------------------------------------------------------------
enum class TreeType
{
	NONE,

	OAK_NORMAL,
	OAK_BALLOON,
	OAK_SWAMP,

	SPRUCE_NORMAL,
	SPRUCE_MATCHSTICK,
	SPRUCE_LOLLIPOP,
	SPRUCE_LARGE,

	BIRCH_NORMAL,

	JUNGLE_NORMAL,
	JUNGLE_BUSH,
	JUNGLE_LARGE,

	ACACIA_NORMAL,

	DARK_OAK_NORMAL
};

//-------------------------------------------------------------------------
struct TreeStampBlock
{
	IntVec3 m_localCoords = IntVec3::ZERO;

	BlockID m_blockID = AIR;
	unsigned char m_variant = 0;
};

//-------------------------------------------------------------------------
struct TreeStamp
{
	std::vector<TreeStampBlock> m_blocks;
};

//-------------------------------------------------------------------------
TreeStamp CreateTreeStamp(TreeType treeType);

//-------------------------------------------------------------------------
void AddTreeStampBlock(TreeStamp& treeStamp, IntVec3 localCoords, BlockID blockID, unsigned char variant);
void AddTreeTrunk(TreeStamp& treeStamp, IntVec3 localCoords, int trunkHeight, unsigned char woodVariant);
void AddTreeLeafLayer(TreeStamp& treeStamp, IntVec3 localCoords, int radius, unsigned char leafVariant, float cornerChance = 0.f);
void AddTreeLeafLayer2x2(TreeStamp& treeStamp, IntVec3 localCoords, int radius, unsigned char leafVariant);

#pragma region 1x1Trees
//-------------------------------------------------------------------------
// Oak
TreeStamp CreateOakTreeStamp_Normal();
TreeStamp CreateOakTreeStamp_Balloon();
TreeStamp CreateOakTreeStamp_Swamp();

//-------------------------------------------------------------------------
// Birch
TreeStamp CreateBirchTreeStamp_Normal();

//-------------------------------------------------------------------------
// Spruce
TreeStamp CreateSpruceTreeStamp_Normal();
TreeStamp CreateSpruceTreeStamp_Matchstick();
TreeStamp CreateSpruceTreeStamp_Lollipop();

//-------------------------------------------------------------------------
// Jungle
TreeStamp CreateJungleTreeStamp_Normal();
TreeStamp CreateJungleTreeStamp_Bush();

//-------------------------------------------------------------------------
// Acacia
TreeStamp CreateAcaciaTreeStamp_Normal();
#pragma endregion 1x1Trees

#pragma region 2x2Trees

TreeStamp CreateJungleTreeStamp_Large();
TreeStamp CreateDarkOakTreeStamp_Normal();
TreeStamp CreateSpruceTreeStamp_Large();

#pragma endregion 2x2Trees

//-------------------------------------------------------------------------
void RotateTreeStamp(TreeStamp& treeStamp, int quarterTurns, bool has2x2Trunk);