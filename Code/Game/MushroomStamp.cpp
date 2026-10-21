//#include "Game/MushroomStamp.hpp"
//
//#include <vector>
//
////-------------------------------------------------------------------------
//MushroomStamp CreateMushroomStamp(MushroomType mushroomType)
//{
//	switch (mushroomType)
//	{
//		case MushroomType::RED:		return CreateRedMushroomStamp_Normal();
//		case MushroomType::BROWN:	return CreateBrownMushroomStamp_Normal();
//	}
//
//	return MushroomStamp();
//}
//
////-------------------------------------------------------------------------
//void AddMushroomStampBlock(MushroomStamp& mushroomStamp, IntVec3 localCoords, BlockID blockID, unsigned char variant)
//{
//	MushroomStampBlock block;
//	block.m_localCoords = localCoords;
//	block.m_blockID = blockID;
//	block.m_variant = variant;
//
//	mushroomStamp.m_blocks.push_back(block);
//}
//
////-------------------------------------------------------------------------
//void AddMushroomTrunk(MushroomStamp& mushroomStamp, IntVec3 localCoords, int trunkHeight, unsigned char variant)
//{
//	for (int z = 0; z < trunkHeight; z++)
//	{
//		IntVec3 blockCoords = IntVec3(localCoords.x, localCoords.y, localCoords.z + z);
//		AddMushroomStampBlock(mushroomStamp, blockCoords, RED_MUSHROOM_BLOCK, variant);
//	}
//}
//
////-------------------------------------------------------------------------
//void AddMushroomLayer(MushroomStamp& mushroomStamp, IntVec3 localCoords, int radius, BlockID blockID, unsigned char variant)
//{
//	// Filled square layer with the four outer corners removed.
//	if (radius < 0)
//	{
//		return;
//	}
//
//	for (int y = -radius; y <= radius; y++)
//	{
//		for (int x = -radius; x <= radius; x++)
//		{
//			bool isXEdge = x == -radius || x == radius;
//			bool isYEdge = y == -radius || y == radius;
//
//			if (radius > 0 && isXEdge && isYEdge)
//			{
//				continue;
//			}
//
//			IntVec3 blockCoords(
//				localCoords.x + x,
//				localCoords.y + y,
//				localCoords.z);
//
//			AddMushroomStampBlock(
//				mushroomStamp,
//				blockCoords,
//				blockID,
//				variant);
//		}
//	}
//}
//
////-------------------------------------------------------------------------
//// Hollow square perimeter with the four outer corners removed.
////-------------------------------------------------------------------------
//void AddMushroomRing(MushroomStamp& mushroomStamp, IntVec3 localCoords, int radius, BlockID blockID, unsigned char variant)
//{
//	if (radius < 0)
//	{
//		return;
//	}
//
//	for (int y = -radius; y <= radius; y++)
//	{
//		for (int x = -radius; x <= radius; x++)
//		{
//			bool isXEdge = x == -radius || x == radius;
//			bool isYEdge = y == -radius || y == radius;
//
//			if (!isXEdge && !isYEdge)
//			{
//				continue;
//			}
//
//			if (radius > 0 && isXEdge && isYEdge)
//			{
//				continue;
//			}
//
//			IntVec3 blockCoords(
//				localCoords.x + x,
//				localCoords.y + y,
//				localCoords.z);
//
//			AddMushroomStampBlock(
//				mushroomStamp,
//				blockCoords,
//				blockID,
//				variant);
//		}
//	}
//}
//
////-------------------------------------------------------------------------
//MushroomStamp CreateRedMushroomStamp_Normal()
//{
//	MushroomStamp mushroomStamp;
//
//	// Stem occupies z = 0 through 4.
//	AddMushroomTrunk(
//		mushroomStamp,
//		IntVec3(0, 0, 0),
//		5);
//
//	// Hollow lower cap leaves room for the stem underneath.
//	// Each ring is five blocks wide, excluding its corners.
//	for (int z = 3; z <= 5; z++)
//	{
//		AddMushroomRing(
//			mushroomStamp,
//			IntVec3(0, 0, z),
//			2,
//			RED_MUSHROOM_BLOCK);
//	}
//
//	// Close the dome with a complete 3x3 roof.
//	for (int y = -1; y <= 1; y++)
//	{
//		for (int x = -1; x <= 1; x++)
//		{
//			AddMushroomStampBlock(
//				mushroomStamp,
//				IntVec3(x, y, 6),
//				RED_MUSHROOM_BLOCK);
//		}
//	}
//
//	return mushroomStamp;
//}
//
////-------------------------------------------------------------------------
//MushroomStamp CreateBrownMushroomStamp_Normal()
//{
//	MushroomStamp mushroomStamp;
//
//	// Stem occupies z = 0 through 5.
//	AddMushroomTrunk(
//		mushroomStamp,
//		IntVec3(0, 0, 0),
//		6);
//
//	// Broad, flat 7x7 cap with its four corners removed.
//	AddMushroomLayer(
//		mushroomStamp,
//		IntVec3(0, 0, 6),
//		3,
//		BROWN_MUSHROOM_BLOCK);
//
//	return mushroomStamp;
//}