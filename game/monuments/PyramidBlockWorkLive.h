#pragma once
#include "monuments/PyramidWorkers.h"
#include "monuments/PyramidImages.h"
#include "monuments/PyramidDemolition.h"
typedef struct PyramidBlockWorkContext {
    BuildingTypeRecord *buildings;
    WalkerQueryRecord *walkers;
    const int32_t *pyramidStyle; /* 0x005E4EF4 */
    const int32_t *buildDelayA,*buildDelayB,*removeDelay; /* 0x005E4EE8, 0x005E4EEC, 0x005E4EF0 */
    const int32_t *viewOrientation; /* 0x00BCA2E0 */
    const uint8_t *styleOneLayerFlags; /* 0x005E68D8, six bytes per size */
    const int32_t *pyramidParts,*mastabaParts; /* 0x0056F7D8, 0x0056F7EC */
    const PyramidWorkSegment *workSegments; /* 0x005F5CA8, six rows read by 0x004F2190 */
    PyramidSummaryContext *summary;
    PyramidWorkerSelectionContext *selection;
    MonumentWorkerMotionContext *motion;
    PyramidImageContext *image;
    const PyramidDemolitionContext *demolition;
} PyramidBlockWorkContext;
/* 0x004EEB60 */
void PyramidBlockWorkTickLive(const PyramidBlockWorkContext *c,int32_t part,int32_t walker);
