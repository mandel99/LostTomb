#include "walker/WalkerMotionIds.h"
#include "walker/WalkerActionIds.h"
#include "monuments/ProgressReports.h"
#include "walker/WalkerTypeIds.h"

/* Complete Unit02098 C reuse, native004EEA10. AL is the logical result.
 * Recognized but unrelated live actions retain the claim, exactly as native. */
uint8_t PyramidWorkerClaimActive(PyramidSummaryContext *c,
    int32_t building)
{
    BuildingRecord *b = &c->buildings[building];
    const int32_t worker = b->pyramidWorkerId;
    const WalkerRecord *w;
    uint32_t state;
    if (!worker) return 0;
    w = &c->walkers[worker];
    if (!w->state) goto clear;
    state = w->actionState;
    if (state == WalkerActionOnFerry || state == WalkerActionWaitingForFerry) state = w->actionStateBeforeWait;
    switch (w->type) {
    case Carpenter: return state == CarpenterActionGoingToSite || state == CarpenterActionOnRamp || state == CarpenterActionWorking;
    case Bricklayer: return state == BricklayerActionGoingToSite || state == BricklayerActionOnRamp || state == BricklayerActionTravelling ||
        state == BricklayerActionWorking || state == BricklayerActionSelectingPiece || state == BricklayerActionWaiting;
    case StoneMason:
        if (PyramidAvailableWorkerSlot(c->buildings, building,
            (uint32_t)*c->style, c->descriptorCounts, c->descriptors))
            goto clear;
        if (state == StonemasonActionGoingToSite || state == StonemasonActionOnRamp || state == StonemasonActionTravelling || state == StonemasonActionWorking ||
            state == StonemasonActionSelectingPiece || state == StonemasonActionArrivingAtPiece) return 1;
        if (state == StonemasonActionWaiting) {
            if (c->tileBuildingIds[w->destinationGridOffset] == building)
                return 1;
            goto clear;
        }
        return 0;
    case Laborer: return state == LaborerActionGoingToStorage || state == LaborerActionAtStorage || state == LaborerActionHaulingToPyramid ||
        state == LaborerActionWaitingForTeam || state == LaborerActionWaitingForMason || state == LaborerActionOnPyramidRamp || state == LaborerActionTravellingOnPyramid ||
        state == LaborerActionCrossingToLevel || state == LaborerActionResting || state == LaborerActionWaitingOnLevel;
    default: return 0;
    }
clear:
    b->pyramidWorkerId = 0;
    return 0;
}
