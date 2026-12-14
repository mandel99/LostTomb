#pragma once

#include <stdint.h>

#include "monuments/AbuSimbelWork.h"
#include "monuments/ObeliskQueries.h"
#include "monuments/ProgressReports.h"
#include "monuments/PyramidConstruction.h"
#include "monuments/PyramidWorkers.h"

typedef struct LaborerJobContext {
    PyramidSummaryContext *summary;     /* buildings, style, part counts, worker claims */
    WalkerQueryRecord *walkers;
    const int32_t *rampCounts;                /* 0x00570070 */
    const PyramidRampEntry (*ramps)[48]; /* 0x005F3878 */
    const int32_t *mastabaFirstPartBySize, *pyramidFirstPartBySize; /* 0x005F5498, 0x005F3878 */
    const ScenarioPlayerRuntime *players;
    const int32_t *currentPlayer;
    const AbuSimbelWorkEntry *obeliskSingleEntries; /* 0x00586B08, 10 rows, type 0xCF */
    const AbuSimbelWorkEntry *obeliskPairEntries;   /* 0x0058FE48, 18 rows */
    PyramidWorkerSelectionContext *pyramidSelection;
} LaborerJobContext;

/* Complete typed C translations of Pharaoh.exe entries (native x/y arguments unused). */
int32_t LaborerFindPyramidRampJob(LaborerJobContext *c, int32_t walkerId); /* 0x004F01E0 */
int32_t LaborerFindObeliskJob(LaborerJobContext *c, int32_t walkerId);      /* 0x004E5C00 */
uint8_t LaborerPartnerIsWorking(LaborerJobContext *c, int32_t walkerId);     /* 0x004A9730 */
