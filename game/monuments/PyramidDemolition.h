#pragma once

#include "map/SurfaceTiles.h"

typedef struct PyramidDemolitionContext {
    MapSurfaceContext *surface;
    uint32_t *placedCount; /* 0x00BC971C, shared construction counter */
} PyramidDemolitionContext;

/* Original read-only DWORD tables5700D4/5700E8. Regular size0..4 and
 * mastaba size0..2 are the native producer domains; no invented clamp. */
extern const int32_t pyramidAuxiliaryOffsetsRegular[5];
extern const int32_t pyramidAuxiliaryOffsetsMastaba[3];

/* Whole004F4930. Uses the actual mode5 segment updater and live placement
 * EAAE84 output terminalTile(EAAE9C), followed by all genuine refreshes. */
void PyramidClearComplexTemple(
    const PyramidDemolitionContext *,int32_t building);
/* Whole004F5E70. Native consumes only the reserve argument's BYTE. The real
 * building undo and live IDs/record pool must share the surface context. */
void PyramidUpdateAuxiliaryReservation(
    const PyramidDemolitionContext *,int32_t building,uint8_t reserve);
