#pragma once

#include "monuments/Stages.h"
#include "runtime/CityView.h"

typedef struct PyramidWalkerDrawContext {
    const WalkerQueryRecord *walkers;
    const BuildingTypeRecord *buildings;
    const CityViewState *view;
    const CityProjectionLookup *projection; /* 0x0070E40C */
    const CityMapBounds *bounds;           /* 0x00BCA2E8 */
    const MonumentCoordinateTables *tables; /* C tables for 004F08C0 */
    const uint32_t *pyramidStyle;                /* 0x005E4EF4 */
    const uint32_t *anchorOrientation;           /* 0x00E94E04 */
} PyramidWalkerDrawContext;

void PyramidWalkerPixelOffset(PyramidWalkerDrawContext *,
    int32_t walkerId,int32_t *x,int32_t *y); /*004F0D30*/
