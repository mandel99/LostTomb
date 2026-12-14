#pragma once

#include "monuments/PyramidWorkQueries.h"

_Static_assert(sizeof(BuildingTypeRecord)==0x108 &&
    offsetof(BuildingTypeRecord,monumentWorkerId)==0x5c &&
    offsetof(BuildingTypeRecord,pyramidWorkerId64)==0x64 &&
    sizeof(WalkerQueryRecord)==0x184 &&
    offsetof(WalkerQueryRecord,type)==0x0a &&
    offsetof(WalkerQueryRecord,state)==0x0e &&
    offsetof(WalkerQueryRecord,actionStateBefore6_7)==0x10 &&
    offsetof(WalkerQueryRecord,destinationGridOffset)==0x28 &&
    offsetof(WalkerQueryRecord,actionState)==0x38 &&
    offsetof(WalkerQueryRecord,leadingWalkerId)==0x68,
    "native monument worker record ABI");

typedef struct ComplexPartDefinition {
    uint32_t kind;
    uint8_t reserved04[48];
} ComplexPartDefinition;

typedef struct ComplexProgressContext {
    BuildingTypeRecord *buildings;       /* 0x007999D8 */
    const WalkerQueryRecord *walkers;    /* 0x00BCD5F8 */
    const ComplexPartDefinition *mausoleumParts, *sunTempleParts; /* 0x005E2AE4, 0x00601DE4 */
    const int32_t *referenceIds;
    const int16_t *const *referenceTargets; /*legacy twelve-WORD records, walker at[9]*/
    const int16_t *const *referenceWalkerIds; /*optional actual walkerId WORD fields,13 pointers*/
} ComplexProgressContext;

void SunTempleCountSpotWalkers(
    const ComplexProgressContext *c, int32_t walkerType, int32_t *count); /* 0x004204A0 */

typedef struct PyramidPartLayoutEntry {
    int32_t kind, layers;
} PyramidPartLayoutEntry;

/* Native112-byte report. The UI token's8-field normalized view is separate. */
typedef struct PyramidProgressReport {
    int32_t phase, height, heightNext, layerCount;
    int32_t mainPlaced, casingPlaced, frontierMain, frontierCasing;
    int32_t mainRemaining, casingRemaining, mainTotal, CasingTotal;
    int32_t phasePercent, percent, prepMinStage, prepMaxStage, prepDone, prepTotal;
    int32_t stonemasons, bricklayers, waitingMain, waitingCasing, carpenters;
    int32_t waiting, blockWorkers, laborers, materialMain, materialCasing;
} PyramidProgressReport;

typedef struct PyramidSummaryContext {
    BuildingTypeRecord *buildings;           /* 0x007999D8 */
    const WalkerQueryRecord *walkers;        /* 0x00BCD5F8 */
    const int16_t *tileBuildingIds;               /* 0x00B4E6FC */
    const int32_t *style;                           /* 0x005E4EF4 */
    int32_t *frontierCount, *frontierParts; /*144 entries*/ /* 0x00EAAF58, 0x00EAAC44 */
    const int32_t *partCounts, *mastabaPartCounts; /* 0x0056F7D8, 0x0056F7EC */
    const int32_t *layerCounts, *bentLayerCounts, *mastabaLayerCounts; /* 0x0056F7F8, 0x0056F80C, 0x0056F820 */
    const int32_t *bentCasingTotals;              /* 0x0056F82C */
    const int32_t *blockTotals, *steppedBlockTotals; /* 0x005F5C40, 0x005F5C54 */
    const int32_t *bentBlockTotals, *mastabaBlockTotals; /* 0x005F5C68, 0x005F5C7C */
    const int32_t *prepTotals, *mastabaPrepTotals; /* 0x005F5C88, 0x005F5C9C */
    const PyramidPartLayoutEntry (*pyramidLayout)[144]; /* 0x005E4EF8 */
    const PyramidPartLayoutEntry (*mastabaLayout)[36];  /* 0x005E6578 */
    /* Native BYTE layer index may reach following layout bytes through255. */
    const uint8_t *bentHalfLayerBytes;           /* 0x005E68D8 */
    const int32_t *descriptorCounts;               /* 0x00570070 */
    const PyramidWorkDescriptor *descriptors; /* 0x005F3878, 48 per size */
} PyramidSummaryContext;

uint8_t PyramidWorkerClaimActive(PyramidSummaryContext *c,
    int32_t building);
void PyramidBuildProgressReport(PyramidSummaryContext *c,
    int32_t building, PyramidProgressReport *out);
int32_t MausoleumProgress(ComplexProgressContext *c,
    int32_t building, int32_t out[12]);
int32_t SunTempleProgress(ComplexProgressContext *c,
    int32_t building, int32_t out[14]);
