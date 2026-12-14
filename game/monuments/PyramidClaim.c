#include "monuments/ProgressReports.h"
#include "walker/WalkerTypeIds.h"

/* Complete Unit02098 C reuse, native004EEA10. AL is the logical result.
 * Recognized but unrelated live actions retain the claim, exactly as native. */
uint8_t PyramidWorkerClaimActive(PyramidSummaryContext *c,
    int32_t building)
{
    BuildingTypeRecord *b = &c->buildings[building];
    const int32_t worker = b->pyramidWorkerId64;
    const WalkerQueryRecord *w;
    uint32_t state;
    if (!worker) return 0;
    w = &c->walkers[worker];
    if (!w->state) goto clear;
    state = w->actionState;
    if (state == 6 || state == 7) state = w->actionStateBefore6_7;
    switch (w->type) {
    case Carpenter: return state == 9 || state == 12 || state == 10;
    case Bricklayer: return state == 10 || state == 13 || state == 15 ||
        state == 12 || state == 14 || state == 11;
    case StoneMason:
        if (PyramidAvailableWorkerSlot(c->buildings, building,
            (uint32_t)*c->style, c->descriptorCounts, c->descriptors))
            goto clear;
        if (state == 9 || state == 13 || state == 15 || state == 11 ||
            state == 14 || state == 16) return 1;
        if (state == 10) {
            if (c->tileBuildingIds[w->destinationGridOffset] == building)
                return 1;
            goto clear;
        }
        return 0;
    case Laborer: return state == 15 || state == 16 || state == 17 ||
        state == 30 || state == 18 || state == 19 || state == 20 ||
        state == 21 || state == 29 || state == 22;
    default: return 0;
    }
clear:
    b->pyramidWorkerId64 = 0;
    return 0;
}
