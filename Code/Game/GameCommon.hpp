#pragma once

#include "Engine/Core/VertexUtils.hpp"

//-----------------------------------------------------------------------------
// Camera Size Configuration
constexpr float		WORLD_SIZE_X = 400.f;
constexpr float		WORLD_SIZE_Y = 200.f;

constexpr float		SCREEN_SIZE_X = 1600.f;
constexpr float		SCREEN_SIZE_Y = 800.f;

constexpr float		WORLD_CENTER_X = WORLD_SIZE_X / 2.f;
constexpr float		WORLD_CENTER_Y = WORLD_SIZE_Y / 2.f;

//-------------------------------------------------------------------------------------------
// Debug Draw Functions
void				DebugDrawRing(Vec2 const& center, float radius, float thickness, Rgba8 const& color);
void				DebugDrawLine(Vec2 const& start, Vec2 const& end, float thickness, Rgba8 const& color);