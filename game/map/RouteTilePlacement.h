#pragma once

#include "map/SurfaceTiles.h"

typedef struct RouteTilePlacementContext {
    MapSurfaceContext *surface;
    const int32_t *worldX; /* 0x00BCA2E8, live DWORD */
    const int32_t *worldY; /* 0x00BCA2EC, live DWORD */
    uint32_t *placedCount; /* 0x00BC971C, live DWORD */
} RouteTilePlacementContext;

/* Whole native0047B310/0047B960, cdecl, logical void. These update the
 * actual terrain/property layers and the shared BC9760/64/68 scan state.
 * Every set value other than1 clears the terrain bit. The placement count
 * increments whenever the old bit is absent, including clearing calls. */
void MapSetRoadTile(const RouteTilePlacementContext *,
    int32_t x,int32_t y,int32_t set);
void MapSetCanalTile(const RouteTilePlacementContext *,
    int32_t x,int32_t y,int32_t alternate,int32_t set);
