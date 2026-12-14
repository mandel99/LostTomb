#pragma once
#include "map/TerrainQueries.h"
typedef struct WalkerTargetSearchContext {
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
    const int16_t *scenarioIndex; /* 0x00784B94 */
    const uint32_t *scenarioMode; /* 0x00784CB0 */
    const uint8_t *rangeTable; /* 0x005E4CD4, stride 0x30 */
    const MapRingActorSearchContext *search;
    int32_t (*targetPredicate)(uint32_t tile, uint32_t context); /* 0x004EAE20 */
    void (*fallback)(int32_t walker); /* 0x004EC7C0 */
} WalkerTargetSearchContext;
void WalkerSearchTarget(const WalkerTargetSearchContext *, int32_t); /* 0x004EC990 */
