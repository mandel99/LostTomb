#include "walker/WalkerMotionIds.h"
#include "walker/WalkerActionIds.h"
#include "monuments/ProgressReports.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerStateIds.h"

uint8_t PyramidPieceHasPendingWork(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const uint8_t *styleOneThreeColumnRows)
{
    const BuildingRecord *building = &buildings[buildingId];
    const uint32_t row = building->pyramidWorkRow;
    const uint32_t height = (uint8_t)building->monumentStage;
    uint32_t columns;
    if (row >= height) return 0;
    if (pyramidStyle == 1u) {
        columns = styleOneThreeColumnRows[
            (uint32_t)building->pyramidSizeVariant * 6u + row] != 0u ?
            3u : 6u;
    } else if (pyramidStyle == 5u && building->subtype == 0) {
        columns = 1u;
    } else {
        columns = 6u;
    }
    return (uint8_t)(building->pyramidWorkColumn != columns ||
        row + 1u != height);
}

int32_t PyramidAvailableWorkerSlot(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const int32_t *descriptorCounts,
    const PyramidWorkDescriptor *descriptorsByVariant)
{
    const BuildingRecord *building = &buildings[buildingId];
    const uint32_t variant = building->pyramidSizeVariant;
    const uint8_t *stageBytes = (const uint8_t *)&building->monumentStage;
    int32_t index;
    int32_t position;
    if (pyramidStyle == 5u) return 0;
    if (building->pyramidWorkPhase == 1u) {
        const int32_t rootId = buildingId - building->subtype;
        if (buildings[rootId].pyramidWorkPhase == 1u) return 0;
    }
    position = (int32_t)building->pyramidWorkColumn +
        (int32_t)building->pyramidWorkRow * 6;
    for (index = 0; index < descriptorCounts[variant]; ++index) {
        const PyramidWorkDescriptor *descriptor =
            &descriptorsByVariant[variant * 48u + (uint32_t)index];
        if (descriptor->part != building->subtype) continue;
        if (descriptor->firstWorkerThreshold > 0 &&
            descriptor->firstWorkerThreshold <= position &&
            stageBytes[1] == 0u) return 1;
        if (descriptor->secondWorkerThreshold <= 0 ||
            position < descriptor->secondWorkerThreshold ||
            stageBytes[2] != 0u) return 0;
        return 2;
    }
    return 0;
}

void PyramidCollectWorkPieces(
    const BuildingRecord buildings[BuildingRecordCount],
    int32_t buildingId, uint32_t pyramidStyle,
    const int32_t *regularPartCounts,
    const int32_t *styleFivePartCounts,
    int32_t *frontierParts, int32_t *frontierCount)
{
    const uint32_t variant = buildings[buildingId].pyramidSizeVariant;
    const int32_t root = buildingId - buildings[buildingId].subtype;
    const int32_t partCount = pyramidStyle == 5u ?
        styleFivePartCounts[variant] : regularPartCounts[variant];
    int32_t best = 0;
    int32_t current;
    *frontierCount = 0;
    for (current = root; current < root + partCount; ++current) {
        const BuildingRecord *candidate = &buildings[current];
        const uint32_t phase = candidate->pyramidWorkPhase;
        const uint32_t column = candidate->pyramidWorkColumn;
        const uint32_t row = candidate->pyramidWorkRow;
        if (phase != 0u &&
            (column == 0u || pyramidStyle == 3u || pyramidStyle == 5u))
            continue;
        if (best != 0) {
            const BuildingRecord *previous = &buildings[best];
            const uint32_t oldPhase = previous->pyramidWorkPhase;
            const uint32_t oldColumn = previous->pyramidWorkColumn;
            const uint32_t oldRow = previous->pyramidWorkRow;
            if (phase != oldPhase) {
                if (phase != 0u) continue;
            } else if (phase != 0u) {
                if (row < oldRow || (row == oldRow && column < oldColumn))
                    continue;
                if (row == oldRow && column == oldColumn) {
                    frontierParts[(*frontierCount)++] = current;
                    continue;
                }
            } else {
                if (row > oldRow || (row == oldRow && column > oldColumn))
                    continue;
                if (row == oldRow && column == oldColumn) {
                    frontierParts[(*frontierCount)++] = current;
                    continue;
                }
            }
        }
        *frontierCount = 0;
        best = current;
        frontierParts[(*frontierCount)++] = current;
    }
}

uint8_t PyramidLinkedWorkerActive(
    const WalkerRecord *walkers,
    int32_t walkerId, int32_t ownerId)
{
    const WalkerRecord *walker = &walkers[walkerId];
    uint32_t state;
    if (walker->state == WalkerStateUnused || walker->type != Laborer) return 0;
    state = walker->actionState;
    if (state == WalkerActionOnFerry || state == WalkerActionWaitingForFerry) state = walker->actionStateBeforeWait;
    switch (state) {
    case LaborerActionGoingToStorage: case LaborerActionAtStorage: case LaborerActionHaulingToPyramid: case LaborerActionWaitingForTeam:
    case LaborerActionWaitingForMason: case LaborerActionOnPyramidRamp: case LaborerActionResting: case LaborerActionTravellingOnPyramid:
        return walker->leadingWalkerId == ownerId;
    default:
        return 0;
    }
}
