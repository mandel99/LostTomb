#pragma once

#include "scenario/SceneRouting.h"
#include <stddef.h>
#include <stdint.h>

/* Actual contiguous native DWORDs BC96F4..BC9703. Volatile preserves the
 * native intermediate direction store and early-rejection length store. */
typedef struct BridgePlacementState {
    volatile uint32_t direction;
    volatile int32_t length;
    volatile int32_t available;
    volatile uint32_t tileStep;
} BridgePlacementState;

_Static_assert(sizeof(BridgePlacementState) == 16 &&
    offsetof(BridgePlacementState, length) == 4 &&
    offsetof(BridgePlacementState, available) == 8 &&
    offsetof(BridgePlacementState, tileStep) == 12 &&
    sizeof(SavedGameGeometry) == 16 &&
    offsetof(SavedGameGeometry, gridStart) == 8 &&
    offsetof(SavedGameGeometry, gridBorder) == 12,
    "native bridge state and routing geometry DWORD layout");

typedef struct BridgePlacementContext {
    BridgePlacementState *state; /* 0x00BC96F4 */
    SceneRouting *routing;
    uint8_t *tileDirection; /* Mutable BYTE grid 0x00ADC36C. */
} BridgePlacementContext;

/* Whole native0047F530, cdecl(x,y,mode), logical void. Mode0 selects a low
 * bridge; every nonzero mode uses ship-bridge pieces, but only mode==1 adds
 * its length>=5 guard and chooses a special middle segment.
 *
 * routing->terrain is the actual AF598C DWORD grid; routing->tileDirection
 * aliases tileDirection. Its live geometry is BCA2D0(width,height,origin,
 * border); routing->mapOrientation is actual BCA2E0. Full bordered arrays,
 * building records and real ferry providers are required by the existing
 * citizen routing child when it encounters active ferries. No callback or
 * routing result is substituted by this owner. */
void MapPlaceBridge(const BridgePlacementContext *context,
    int32_t x,int32_t y,int32_t mode);
