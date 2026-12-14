/* Pyramid walker work ticks. */
#include "monuments/PyramidWorkers.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"

#include "monuments/PyramidWorkQueries.h"
#include "core/X87Numeric.h"
#include "ui/UnitCommandUi.h"

#include <stddef.h>
#include <string.h>

#include "monuments/Stages.h"
#include "walker/WalkerStateIds.h"

_Static_assert(offsetof(WalkerQueryRecord, x) == 0x14 &&
    offsetof(WalkerQueryRecord, gridOffset) == 0x20 &&
    offsetof(WalkerQueryRecord, destinationX) == 0x24 &&
    offsetof(WalkerQueryRecord, waitTicks) == 0x36 &&
    offsetof(WalkerQueryRecord, monumentFromBuilding) == 0x4a &&
    offsetof(WalkerQueryRecord, monumentToBuilding) == 0x4e &&
    offsetof(WalkerQueryRecord, monumentToPosition) == 0x50,
    "native monument worker motion fields");

_Static_assert(offsetof(WalkerQueryRecord, monumentTravelProgress) == 0x52 &&
    offsetof(WalkerQueryRecord, monumentTravelLength) == 0x54 &&
    offsetof(WalkerQueryRecord, monumentAction120) == 0x120 &&
    offsetof(BuildingTypeRecord, subtype) == 0x12 &&
    offsetof(BuildingTypeRecord, pyramidSizeVariant) == 0x54,
    "native monument travel fields");

static uint32_t MonumentCell(const MonumentWorkerMotionContext *c,
    int32_t x, int32_t y)
{
    return *c->mapOrigin + (uint32_t)y * 228u + (uint32_t)x;
}

static int32_t MonumentMulDiv(int32_t delta, int32_t progress, int32_t length)
{
    const uint32_t bits = (uint32_t)delta * (uint32_t)progress;
    const int64_t product = (bits & UINT32_C(0x80000000)) != 0
        ? (int64_t)bits - INT64_C(0x100000000) : (int64_t)bits;
    return (int32_t)(product / length);
}

static void MonumentProbeNeighbor(const MonumentWorkerMotionContext *c,
    uint32_t cell, uint32_t row, int32_t first, int32_t last,
    int32_t *x, int32_t *y)
{
    const int32_t *const offsets = c->neighborOffsets + row * 3u;
    for (int32_t i = 0; i < 3; ++i) {
        const uint32_t probe = cell + (uint32_t)offsets[i];
        const int32_t candidate = c->buildingIdGrid[probe];
        if (candidate >= first && candidate <= last) {
            *x = c->buildings[candidate].x;
            *y = c->buildings[candidate].y;
            break;
        }
    }
}

/* 0x004F02F0 */
void MonumentWorkerBeginTravel(
    MonumentWorkerMotionContext *c, int32_t walkerId,
    int32_t buildingId, uint16_t position, uint8_t selectAction)
{
    WalkerQueryRecord *const walker = &c->walkers[walkerId];
    const BuildingTypeRecord *const destination = &c->buildings[buildingId];
    const int32_t oldSource = walker->monumentFromBuilding;
    walker->monumentFromBuilding = walker->monumentToBuilding;
    walker->monumentFromPosition = walker->monumentToPosition;
    walker->monumentToBuilding = (int16_t)buildingId;
    walker->monumentToPosition = (int16_t)position;
    const int32_t x = destination->x;
    const int32_t y = destination->y;
    walker->destinationX = (int16_t)x;
    walker->destinationY = (int16_t)y;
    walker->destinationGridOffset = destination->gridOffset;
    const uint32_t dx = (uint32_t)(int32_t)walker->destinationX -
        (uint32_t)(int32_t)walker->x;
    const uint32_t dy = (uint32_t)(int32_t)walker->destinationY -
        (uint32_t)(int32_t)walker->y;
    walker->monumentTravelProgress = 0;
    const uint32_t length = (uint32_t)X87SqrtTruncateI32(
        (int32_t)(dx * dx + dy * dy));
    walker->monumentTravelLength = (int16_t)(uint16_t)(length * 15u);
    const BuildingTypeRecord *const previous = &c->buildings[oldSource];
    const UnitDirectionResult direction = UnitTargetDirection(
        previous->x, previous->y, x, y);
    walker->direction = direction.direction;
    if (selectAction == 0) {
        return;
    }
    const uint32_t kind = destination->pyramidSizeVariant;
    const uint32_t index = *c->pyramidStyle == 5u
        ? kind * 36u + (uint32_t)destination->subtype
        : kind * 144u + (uint32_t)destination->subtype;
    const int32_t *const shapes = *c->pyramidStyle == 5u
        ? c->mastabaShapes : c->pyramidShapes;
    int32_t shape = shapes[index * 2u];
    const uint32_t rotation = *c->viewOrientation / 2u;
    if (shape < 4) {
        shape = (int32_t)((uint32_t)shape + rotation);
        if (shape >= 4) shape -= 4;
    } else if (shape < 8) {
        shape = (int32_t)((uint32_t)shape + rotation);
        if (shape >= 8) shape -= 4;
    }
    switch (shape) {
    case 0: case 1: case 4: case 7:
        walker->monumentAction120 = 3;
        break;
    default:
        walker->monumentAction120 = 2;
        break;
    }
}

static int32_t MonumentSquaredDistance(int32_t x, int32_t y,
    const BuildingTypeRecord *building)
{
    const uint32_t dx = (uint32_t)x - (uint32_t)(int32_t)building->x;
    const uint32_t dy = (uint32_t)y - (uint32_t)(int32_t)building->y;
    return (int32_t)(dx * dx + dy * dy);
}

static void PyramidSelectFail(WalkerQueryRecord *walker, uint8_t failedState)
{
    walker->actionState = failedState;
    walker->monumentAction120 = 0;
}

/* 0x004F0EF0 */
void PyramidWorkerSelectPiece(
    PyramidWorkerSelectionContext *c, int32_t walkerId,
    uint8_t refreshPosition, uint8_t failedState,
    uint8_t readyState, uint8_t travellingState)
{
    MonumentWorkerMotionContext *const motion = c->motion;
    PyramidSummaryContext *const summary = c->summary;
    WalkerQueryRecord *const walker = &motion->walkers[walkerId];
    int32_t buildingId = motion->buildingIdGrid[walker->gridOffset];
    BuildingTypeRecord *building = &motion->buildings[buildingId];
    int32_t best = 0, bestScore = 0;
    uint8_t bestPair = 0, bestWorker = 0;
    if (building->buildingType != Pyramid) {
        PyramidSelectFail(walker, failedState);
        return;
    }
    int32_t root = buildingId - building->subtype;
    PyramidCollectWorkPieces(summary->buildings, root,
        (uint32_t)*summary->style, summary->partCounts,
        summary->mastabaPartCounts, summary->frontierParts,
        summary->frontierCount);
    if (*summary->frontierCount < 1) {
        PyramidSelectFail(walker, failedState);
        return;
    }
    int32_t anchor = summary->frontierParts[0];
    building = &motion->buildings[anchor];
    anchor -= building->subtype;
    const int32_t position = (int32_t)building->pyramidWorkColumn +
        (int32_t)building->pyramidWorkRow * 6;
    if (refreshPosition != 0) {
        walker->monumentToPosition = (int16_t)position;
    }
    if (position != walker->monumentToPosition) {
        PyramidSelectFail(walker, failedState);
        return;
    }
    const uint32_t kind = motion->buildings[root].pyramidSizeVariant;
    const uint32_t count = *motion->pyramidStyle == 5u ? 16u : 60u;
    const PyramidWorkSelectionEntry *const table =
        (*motion->pyramidStyle == 5u ? c->mastabaSelection : c->pyramidSelection) +
        kind * count;
    root = anchor;
    for (uint32_t i = 0; i < count; ++i) {
        anchor = (int32_t)((uint32_t)root + (uint32_t)table[i].partOffset);
        if (table[i].position >= position) break;
    }
    building = &motion->buildings[anchor];
    const int32_t x = building->x;
    const int32_t y = building->y;
    for (int32_t i = 0; i < *summary->frontierCount; ++i) {
        const int32_t candidate = summary->frontierParts[i];
        uint8_t hasPair = PyramidPieceHasPendingWork(
            summary->buildings, candidate, (uint32_t)*summary->style,
            summary->bentHalfLayerBytes);
        const int32_t mode = *summary->style;
        if (mode == 2) {
            if (walker->type == Bricklayer) {
                if (hasPair == 0) continue;
            } else if (hasPair != 0) {
                continue;
            }
        } else if (mode != 1 && mode != 3 && mode != 4 && mode != 5) {
            continue;
        }
        building = &motion->buildings[candidate];
        int32_t score = MonumentSquaredDistance(x, y, building);
        uint8_t secondSide;
        const int32_t pair = PyramidFindPairedWorkPiece(
            summary->buildings, candidate, (uint32_t)*summary->style,
            c->pyramidPairs, c->mastabaPairs, summary->frontierParts,
            *summary->frontierCount, &secondSide);
        hasPair = (uint8_t)(pair > 0);
        if (hasPair != 0) {
            const int32_t pairedScore = MonumentSquaredDistance(
                x, y, &motion->buildings[pair]);
            if (score < pairedScore) score = pairedScore;
        }
        score = (int32_t)((uint32_t)score * 2u);
        const uint8_t hasWorker = (uint8_t)(PyramidPairWaitingMason(
            summary->buildings, motion->walkers, candidate,
            (uint32_t)*summary->style, c->pyramidPairs, c->mastabaPairs,
            summary->frontierParts, *summary->frontierCount) > 0);
        if (best != 0) {
            const int32_t bestOwner = motion->buildings[best].pyramidWorkerId64;
            const int32_t owner = building->pyramidWorkerId64;
            uint8_t preferUnclaimed = 0;
            if (bestOwner > 0 && bestOwner != walkerId) {
                if (owner == 0 || owner == walkerId) preferUnclaimed = 1;
            } else if (owner != 0 && owner != walkerId) {
                continue;
            }
            if (preferUnclaimed == 0) {
                if (score < bestScore) continue;
                if (score == bestScore && !((hasWorker != 0 && bestWorker == 0) ||
                        (hasPair != 0 && bestPair == 0))) continue;
            }
        }
        best = candidate;
        bestScore = score;
        bestWorker = hasWorker;
        bestPair = hasPair;
    }
    if (best == 0) {
        PyramidSelectFail(walker, failedState);
        return;
    }
    building = &motion->buildings[best];
    const int32_t owner = building->pyramidWorkerId64;
    if (owner != 0 && owner != walkerId &&
            PyramidWorkerClaimActive(summary, best) != 0) {
        PyramidSelectFail(walker, failedState);
        return;
    }
    if (building->pyramidWorkPhase == 1u) {
        building->pyramidWorkerId64 = 0;
        walker->actionState = readyState;
        return;
    }
    building->pyramidWorkerId64 = (int16_t)walkerId;
    walker->monumentAction120 = 4;
    walker->actionState = travellingState;
    MonumentWorkerBeginTravel(motion, walkerId, best,
        (uint16_t)walker->monumentFromPosition, 0);
}

static uint8_t PyramidWaitingMason(const WalkerQueryRecord *walker)
{
    return (uint8_t)((walker->type == StoneMason && walker->actionState == StonemasonActionWaiting) ||
        (walker->type == Bricklayer && walker->actionState == BricklayerActionWaiting));
}

static uint8_t PyramidLaborerOnWay(const WalkerQueryRecord *walker)
{
    uint8_t state = walker->actionState;
    if (state == 6u || state == WalkerActionWaitingForFerry) state = walker->actionStateBefore6_7;
    return (uint8_t)(state == LaborerActionWaitingForMason || state == LaborerActionOnPyramidRamp ||
        state == LaborerActionTravellingOnPyramid || state == LaborerActionResting ||
        state == LaborerActionHaulingToPyramid || state == LaborerActionWaitingForTeam);
}

/* 0x004F29E0 */
int32_t PyramidFindWaitingMason(
    PyramidWorkerSelectionContext *c, int32_t buildingId,
    uint8_t detachWaiting)
{
    PyramidSummaryContext *const summary = c->summary;
    BuildingTypeRecord *const buildings = summary->buildings;
    WalkerQueryRecord *const walkers = c->motion->walkers;
    const int32_t root = buildingId - buildings[buildingId].subtype;
    PyramidCollectWorkPieces(buildings, root,
        (uint32_t)*summary->style, summary->partCounts,
        summary->mastabaPartCounts, summary->frontierParts,
        summary->frontierCount);
    c->frontierSort->buildings =
        (PyramidBuildingRecord *)(void *)buildings;
    c->frontierSort->frontierParts = summary->frontierParts;
    c->frontierSort->frontierCount = *summary->frontierCount;
    c->frontierSort->pyramidStyle = *summary->style;
    c->frontierSort->regularLayouts =
        (const PyramidLayoutEntry *)(const void *)c->pyramidSelection;
    c->frontierSort->mastabaLayouts =
        (const PyramidLayoutEntry *)(const void *)c->mastabaSelection;
    PyramidSortWorkList(c->frontierSort);
    for (int32_t i = 0; i < *summary->frontierCount; ++i) {
        const int32_t piece = summary->frontierParts[i];
        if (PyramidPartIsPairSecond(buildings, piece,
                (uint32_t)*summary->style, c->pyramidPairs, c->mastabaPairs,
                summary->frontierParts, *summary->frontierCount) != 0) {
            continue;
        }
        BuildingTypeRecord *const part = &buildings[piece];
        const int32_t owner = part->pyramidWorkerId64;
        if (owner == 0) continue;
        if (PyramidWorkerClaimActive(summary, piece) == 0) {
            if (part->pyramidWorkerId64 != 0) part->pyramidWorkerId64 = 0;
            continue;
        }
        WalkerQueryRecord *const mason = &walkers[owner];
        if (PyramidWaitingMason(mason) == 0) continue;
        const int32_t linked = mason->leadingWalkerId;
        uint8_t hasLink = 0, busy = 0;
        if (linked != 0 && PyramidLinkedWorkerActive(
                walkers, linked, owner) != 0) {
            hasLink = 1;
            busy = PyramidLaborerOnWay(&walkers[linked]);
        }
        /* Native deliberately treats -1 (no paired piece) as nonzero here. */
        if (PyramidPairWaitingMason(buildings, walkers, piece,
                (uint32_t)*summary->style, c->pyramidPairs, c->mastabaPairs,
                summary->frontierParts, *summary->frontierCount) != 0) {
            if (hasLink == 0) return owner;
            if (busy == 0 && detachWaiting != 0) {
                mason->leadingWalkerId = 0;
                return owner;
            }
        }
    }
    return 0;
}

static uint8_t PyramidPieceAvailable(
    const PyramidWorkerSelectionContext *c, int32_t buildingId)
{
    const int32_t owner = c->motion->buildings[buildingId].pyramidWorkerId64;
    if (owner <= 0) return 1;
    const WalkerQueryRecord *const walker = &c->motion->walkers[owner];
    if (walker->type == StoneMason && walker->actionState == StonemasonActionWorking) return 0;
    if (walker->type == Bricklayer && walker->actionState == BricklayerActionWorking) return 0;
    return 1;
}

/* 0x004F2230 */
void PyramidStonemasonArrivePart(
    PyramidWorkerSelectionContext *c, int32_t walkerId)
{
    WalkerQueryRecord *const walker = &c->motion->walkers[walkerId];
    PyramidSummaryContext *const summary = c->summary;
    if (walker->monumentAction120 < 1) {
        walker->actionState = StonemasonActionGoingHome;
        return;
    }
    if (MonumentWorkerAdvanceTravel(c->motion, walkerId, 1) != 1) return;
    MonumentWorkerSnapToTarget(c->motion, walkerId);
    const int32_t original = walker->monumentToBuilding;
    PyramidCollectWorkPieces(summary->buildings,
        original - summary->buildings[original].subtype,
        (uint32_t)*summary->style, summary->partCounts,
        summary->mastabaPartCounts, summary->frontierParts,
        summary->frontierCount);
    for (int32_t i = 0; i < *summary->frontierCount; ++i) {
        const int32_t piece = summary->frontierParts[i];
        if (piece == original && PyramidPieceAvailable(c, piece) != 0) {
            walker->actionState = StonemasonActionWorking;
            walker->waitTicks = 0;
            summary->buildings[piece].pyramidWorkerId64 = (int16_t)walkerId;
            return;
        }
    }
    int32_t current = original;
    for (;;) {
        for (int32_t i = 0; i < *summary->frontierCount; ++i) {
            const int32_t piece = summary->frontierParts[i];
            if (piece == current && PyramidPieceAvailable(c, piece) != 0) {
                const uint16_t position = (uint16_t)walker->monumentToPosition;
                summary->buildings[piece].pyramidWorkerId64 = (int16_t)walkerId;
                const int32_t next = PyramidNextWorkPiece(
                    summary->buildings, original, c->workSegments);
                MonumentWorkerBeginTravel(c->motion, walkerId,
                    next, position, 1);
                return;
            }
        }
        current = PyramidNextWorkPiece(
            summary->buildings, current, c->workSegments);
        if (current == original) {
            walker->actionState = StonemasonActionGoingHome;
            walker->monumentAction120 = 0;
            return;
        }
    }
}

/* 0x004F2960 */
void PyramidLaborerDeliverBlock(
    PyramidWorkerSelectionContext *c, int32_t walkerId)
{
    WalkerQueryRecord *const walkers = c->motion->walkers;
    PyramidSummaryContext *const summary = c->summary;
    const int32_t part = c->motion->buildingIdGrid[
        walkers[walkerId].destinationGridOffset];
    PyramidCollectWorkPieces(summary->buildings,
        part - summary->buildings[part].subtype, (uint32_t)*summary->style,
        summary->partCounts, summary->mastabaPartCounts,
        summary->frontierParts, summary->frontierCount);
    const int32_t masonId = PyramidPairWaitingMason(
        summary->buildings, walkers, part, (uint32_t)*summary->style,
        c->pyramidPairs, c->mastabaPairs, summary->frontierParts,
        *summary->frontierCount);
    if (masonId > 0) {
        WalkerQueryRecord *const mason = &walkers[masonId];
        if (mason->type == Bricklayer) mason->actionState = BricklayerActionWorking;
        else if (mason->type == StoneMason) mason->actionState = StonemasonActionWorking;
        mason->waitTicks = 0;
    }
}

/* 0x004F1D10 */
uint8_t MonumentWorkerAdvanceTravel(
    MonumentWorkerMotionContext *c, int32_t walkerId, int16_t amount)
{
    WalkerQueryRecord *const walker = &c->walkers[walkerId];
    int32_t progress, length, x, y;
    uint32_t cell;

    if (walker->monumentTravelLength < 1) {
        return 1;
    }
    walker->monumentTravelProgress = (int16_t)(
        (uint16_t)walker->monumentTravelProgress + (uint16_t)amount);
    progress = walker->monumentTravelProgress;
    length = walker->monumentTravelLength;
    const uint8_t complete = (uint8_t)(progress >= length);
    if (complete != 0) {
        walker->monumentTravelProgress = (int16_t)length;
    }

    const int32_t from = walker->monumentFromBuilding;
    const int32_t to = walker->monumentToBuilding;
    const BuildingTypeRecord *const source = &c->buildings[from];
    const BuildingTypeRecord *const destination = &c->buildings[to];
    if (from != 0) {
        const UnitDirectionResult direction = UnitTargetDirection(
            source->x, source->y, destination->x, destination->y);
        walker->direction = direction.direction;
    } else {
        walker->direction = WalkerDirectionTop;
    }

    const uint32_t rotation = *c->viewOrientation / 2u;
    if (from == 0) {
        x = destination->x;
        y = destination->y;
        cell = MonumentCell(c, x, y);
    } else if (walker->monumentAction120 == 4) {
        const int32_t first = from - source->subtype;
        const uint32_t kind = source->pyramidSizeVariant;
        const uint32_t *const counts = *c->pyramidStyle == 5u
            ? c->mastabaPartCounts : c->pyramidPartCounts;
        const int32_t last = (int32_t)(counts[kind] + (uint32_t)first - 1u);
        x = source->x;
        y = source->y;
        progress = walker->monumentTravelProgress;
        length = walker->monumentTravelLength;
        y = (int32_t)((uint32_t)y + (uint32_t)MonumentMulDiv(
            destination->y - y, progress, length));
        x = (int32_t)((uint32_t)x + (uint32_t)MonumentMulDiv(
            destination->x - x, progress, length));
        cell = MonumentCell(c, x, y);
        const BuildingTypeRecord *selected =
            &c->buildings[c->buildingIdGrid[cell]];
        x = selected->x;
        y = selected->y;
        cell = (uint32_t)selected->gridOffset;
        MonumentProbeNeighbor(c, cell, rotation, first, last, &x, &y);
        cell = MonumentCell(c, x, y);
    } else {
        const uint32_t kind = source->pyramidSizeVariant;
        const uint32_t selectedIndex = *c->pyramidStyle == 5u
            ? kind * 36u + (uint32_t)source->subtype
            : kind * 144u + (uint32_t)source->subtype;
        const int32_t *const shapes = *c->pyramidStyle == 5u
            ? c->mastabaShapes : c->pyramidShapes;
        int32_t shape = shapes[selectedIndex * 2u];
        if (shape < 4) {
            shape = (int32_t)((uint32_t)shape + rotation);
            if (shape >= 4) shape -= 4;
        } else if (shape < 8) {
            shape = (int32_t)((uint32_t)shape + rotation);
            if (shape >= 8) shape -= 4;
        }
        int32_t facing = (int32_t)((uint32_t)(int32_t)(int8_t)
            c->walkers[*c->currentWalkerId].direction - *c->viewOrientation + 1u);
        if (facing < 0) facing += 8;
        const BuildingTypeRecord *selected = source;
        if (shape == 1 || shape == 3 ||
                (shape == 5 && facing >= 2 && facing <= 5)) {
            selected = destination;
        }
        x = selected->x;
        y = selected->y;
        cell = (uint32_t)selected->gridOffset;
        if (shape == 0 || shape == 7) {
            const int32_t first = from - source->subtype;
            const uint32_t *const counts = *c->pyramidStyle == 5u
                ? c->mastabaPartCounts : c->pyramidPartCounts;
            const int32_t last = (int32_t)(counts[kind] + (uint32_t)first - 1u);
            MonumentProbeNeighbor(c, (uint32_t)source->gridOffset,
                (rotation - 2u) & 3u, first, last, &x, &y);
            cell = MonumentCell(c, x, y);
        }
    }

    if (walker->x != x || walker->y != y) {
        WalkerDetachFromTile(c->tileChains, walkerId);
        walker->x = (int16_t)x;
        walker->y = (int16_t)y;
        walker->gridOffset = (int32_t)cell;
        WalkerAttachToTile(c->tileChains, walkerId);
    } else {
        walker->x = (int16_t)x;
        walker->y = (int16_t)y;
        walker->gridOffset = (int32_t)cell;
    }
    return complete;
}

/* 0x004F2410 */
void MonumentWorkerSnapToTarget(
    MonumentWorkerMotionContext *c, int32_t walkerId)
{
    WalkerQueryRecord *const walker = &c->walkers[walkerId];
    WalkerDetachFromTile(c->tileChains, walkerId);
    const WalkerQueryRecord *const current =
        &c->walkers[*c->currentWalkerId];
    walker->x = current->destinationX;
    walker->y = current->destinationY;
    walker->gridOffset = current->destinationGridOffset;
    WalkerAttachToTile(c->tileChains, walkerId);
    const BuildingTypeRecord *const target =
        &c->buildings[walker->monumentToBuilding];
    walker->monumentToPosition = (int16_t)(
        target->pyramidWorkColumn + target->pyramidWorkRow * 6u);
    walker->waitTicks = 0;
}

enum { ActionLeave = 0x0b, RampTicks = 0x1e };

void PyramidCarpenterWorkTick(PyramidConstructionContext *c,
    WalkerQueryRecord *walkers, int32_t part, int32_t walkerId)
{
    PyramidSummaryContext *s = c->summary;
    BuildingTypeRecord *b = &s->buildings[part];
    WalkerQueryRecord *w = &walkers[walkerId];

    if (PyramidAvailableWorkerSlot(s->buildings, part, (uint32_t)*s->style,
            s->descriptorCounts, s->descriptors) != 0 &&
            (b->pyramidWorkerId64 == walkerId ||
                PyramidWorkerClaimActive(s, part) == 0)) {
        if (++w->waitTicks >= RampTicks) {
            PyramidBuildRamp(c, part);
            w->actionState = ActionLeave;
            b->pyramidWorkerId64 = 0;
            w->pyramidWalkMode = 0;
        }
        return;
    }
    w->actionState = ActionLeave;
    w->pyramidWalkMode = 0;
}

enum { SunParts = 100, PartStride = 13, WorkTicks = 0x31 };

static int32_t SunKind(const SunTempleWorkContext *c, int32_t part)
{
    return c->partKinds[part * PartStride];
}

static void SetRootFlag(BuildingTypeRecord *root, uint32_t flag)
{
    root->complexProgressFlags |= flag;
}

void SunTempleWalkerWorkTick(SunTempleWorkContext *c, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{
    BuildingTypeRecord *b = &c->buildings[buildingId];
    WalkerQueryRecord *w = &c->walkers[walkerId];
    const int32_t kind = SunKind(c, b->subtype);
    const int32_t stage = b->monumentStage;
    BuildingTypeRecord *root;

    if (kind < 0 || kind > 0x0c) {
        return;
    }
    if (kind == 0) {
        SunTempleWalkerWorkTickSpot(c->spots, buildingId, walkerId, doneAction);
        return;
    }
    if (kind == 1 && w->waitTicks < 0) {
        w->waitTicks = 0;
    }
    if (++w->waitTicks <= WorkTicks) {
        return;
    }
    b->monumentStage = stage + 1;
    SunTempleUpdateMap(c->images, buildingId);
    root = &c->buildings[buildingId - b->subtype];
    if (kind == 1) {
        if (b->monumentStage == 2) {
            SetRootFlag(root, 4);
        }
    } else if (kind <= 7) {
        if (b->monumentStage == 2) {
            int32_t part = 0;
            for (; part < SunParts; ++part) {
                const int32_t k = SunKind(c, part);
                if (k >= 2 && k <= 7 && root[part].monumentStage < 2) {
                    break;
                }
            }
            if (part == SunParts) {
                SetRootFlag(root, 8);
            }
        }
    } else if (kind <= 0x0b) {
        int started = 1, finished = 1;
        for (int32_t part = 0; part < SunParts; ++part) {
            const int32_t k = SunKind(c, part);
            if (k >= 8 && k <= 0x0b) {
                if (root[part].monumentStage == 0) {
                    started = 0;
                }
                if (root[part].monumentStage < 2) {
                    finished = 0;
                }
            }
        }
        if (started) {
            SetRootFlag(root, 2);
        }
        if (finished) {
            SetRootFlag(root, 0x10);
        }
    } else if (b->monumentStage == 4) {
        SetRootFlag(root, 0x20);
    }
    b->monumentWorkerId = 0;
    w->actionState = doneAction;
}

enum {  ObeliskDone = 100 };

static int32_t ObeliskRows(const BuildingTypeRecord *b)
{
    return b->buildingType != SmallObelisk ? 18 : 10;
}

static ObeliskWorkEntry *ObeliskEntries(ObeliskWorkContext *c,
    const BuildingTypeRecord *b)
{
    return b->buildingType != SmallObelisk ? c->largeEntries : c->smallEntries;
}

/* 0x004E5B20 with its inline step 0x004E5AE0 (67 / rows + 0.5, truncated):
   advance the BYTE progress +0x55 to at most 100 and redraw. */
uint8_t ObeliskAddProgress(ObeliskWorkContext *c, int32_t buildingId)
{
    BuildingTypeRecord *b = &c->buildings[buildingId];
    uint8_t progress;

    if (b->pyramidWorkPhase == ObeliskDone) {
        return 1;
    }
    progress = (uint8_t)(b->pyramidWorkPhase +
        (uint8_t)(int32_t)(67.0 / (double)ObeliskRows(b) + 0.5));
    b->pyramidWorkPhase = progress > ObeliskDone ? ObeliskDone : progress;
    ConstructionObeliskUpdateImage(c->support, buildingId, b->x, b->y);
    return b->pyramidWorkPhase == ObeliskDone;
}

/* 0x004E5D10 */
void ObeliskWalkerWorkTick(ObeliskWorkContext *c, int32_t buildingId,
    int32_t walkerId, uint8_t doneAction)
{
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    WalkerQueryRecord *w = &c->walkers[walkerId];
    ObeliskWorkEntry *entry = NULL;

    w->isGhost = 1;
    for (int32_t i = 0; i < ObeliskRows(b); ++i) {
        ObeliskWorkEntry *e = &ObeliskEntries(c, b)[i];
        if (e->spot->walkerId == walkerId) {
            if (e->part != BuildingObeliskPartNumber(c->buildings, buildingId)) {
                w->actionState = doneAction;
                return;
            }
            entry = e;
            break;
        }
    }
    if (entry == NULL) {
        for (int32_t i = 0;; ++i) {
            ObeliskWorkEntry *e;
            if (i >= ObeliskRows(b)) {
                w->actionState = doneAction;
                return;
            }
            e = &ObeliskEntries(c, b)[i];
            if (e->spot->walkerId == 0 &&
                    e->part == BuildingObeliskPartNumber(c->buildings, buildingId) &&
                    e->walkerType == (int32_t)w->type && e->spot->workRemaining > 0) {
                entry = e;
                break;
            }
        }
    }
    if (entry->spot->walkerId == 0) {
        MonumentSpotAttachFigure((MonumentSpotAssignment *)(void *)entry->spot,
            c->walkers, walkerId);
        MonumentSpotStart(entry->spot, 0, c->scripts, c->scriptCount, c->random);
    }
    if (--entry->spot->workRemaining < 1) {
        (void)ObeliskAddProgress(c, buildingId);
        w->actionState = doneAction;
    }
}

static void PairRefreshFrontier(PyramidWorkerSelectionContext *c, int32_t root)
{
    PyramidSummaryContext *const s = c->summary;
    PyramidCollectWorkPieces(s->buildings, root, (uint32_t)*s->style,
        s->partCounts, s->mastabaPartCounts, s->frontierParts, s->frontierCount);
    c->frontierSort->buildings = (PyramidBuildingRecord *)(void *)s->buildings;
    c->frontierSort->frontierParts = s->frontierParts;
    c->frontierSort->frontierCount = *s->frontierCount;
    c->frontierSort->pyramidStyle = *s->style;
    c->frontierSort->regularLayouts =
        (const PyramidLayoutEntry *)(const void *)c->pyramidSelection;
    c->frontierSort->mastabaLayouts =
        (const PyramidLayoutEntry *)(const void *)c->mastabaSelection;
    PyramidSortWorkList(c->frontierSort);
}

static int32_t PairFrontierIndex(const PyramidSummaryContext *s, int32_t part)
{
    for (int32_t i = 0; i < *s->frontierCount; ++i) {
        if (s->frontierParts[i] == part) return i;
    }
    return 999;
}

static uint8_t PairLeadDelivering(const WalkerQueryRecord *lead)
{
    const uint8_t a = lead->actionState;
    return (uint8_t)(lead->type == Laborer &&
        (a == 0x0fu || a == 0x10u || a == 0x1eu || a == 0x11u));
}

/* 0x004F2CF0: a laborer bringing material to a pyramid takes (or keeps) a
   waiting mason, then swaps partners with the mason whose part comes earliest
   in the sorted frontier and whose laborer carries the same resource. */
void PyramidLaborerPairWithMason(
    PyramidWorkerSelectionContext *c, int32_t walkerId)
{
    PyramidSummaryContext *const s = c->summary;
    BuildingTypeRecord *const buildings = s->buildings;
    WalkerQueryRecord *const walkers = c->motion->walkers;
    const int16_t *const grid = c->motion->buildingIdGrid;
    WalkerQueryRecord *const w = &walkers[walkerId];
    const int32_t buildingId = grid[w->destinationGridOffset];
    int32_t root, partner, target, start, best, bestMason = 0, bestLead = 0;
    uint8_t variant;

    if (buildingId == 0 || buildings[buildingId].buildingType != Pyramid) {
        return;
    }
    root = buildingId - buildings[buildingId].subtype;
    variant = buildings[root].pyramidSizeVariant;
    partner = w->leadingWalkerId;
    if (partner == 0 || grid[walkers[partner].destinationGridOffset] == 0 ||
            PyramidWorkerClaimActive(s,
                grid[walkers[partner].destinationGridOffset]) == 0) {
        partner = PyramidFindWaitingMason(c, buildingId, 1);
        if (partner == 0) {
            return;
        }
        w->leadingWalkerId = (int16_t)partner;
        walkers[partner].leadingWalkerId = (int16_t)walkerId;
    }
    target = grid[walkers[partner].destinationGridOffset];
    PairRefreshFrontier(c, root);
    start = -1;
    for (int32_t i = 0; i < *s->frontierCount; ++i) {
        if (s->frontierParts[i] == target) {
            start = i;
            break;
        }
    }
    if (start <= 0) {
        return;
    }
    best = start;
    for (int32_t part = root;; ++part) {
        const int32_t count = *s->style == 5 ? s->mastabaPartCounts[variant] :
            s->partCounts[variant];
        int32_t mason, lead, position;

        if (count + root <= part) {
            break;
        }
        mason = buildings[part].pyramidWorkerId64;
        if (mason == 0 || PyramidPartIsPairSecond(buildings, part,
                (uint32_t)*s->style, c->pyramidPairs, c->mastabaPairs,
                s->frontierParts, *s->frontierCount) != 0 ||
                PyramidWaitingMason(&walkers[mason]) == 0) {
            continue;
        }
        lead = walkers[mason].leadingWalkerId;
        if (lead == walkerId) {
            continue;
        }
        if (lead != 0) {
            if (walkers[lead].leadingWalkerId == mason) {
                if (PairLeadDelivering(&walkers[lead]) == 0) {
                    continue;
                }
            } else {
                lead = 0;
                walkers[mason].leadingWalkerId = 0;
            }
        }
        position = PairFrontierIndex(s, part);
        if (position < best && lead != 0 &&
                w->carrierStockIndex == walkers[lead].carrierStockIndex) {
            best = position;
            bestMason = mason;
            bestLead = lead;
        }
    }
    if (best != start) {
        const int32_t old = w->leadingWalkerId;
        walkers[bestMason].leadingWalkerId = (int16_t)walkerId;
        w->leadingWalkerId = (int16_t)bestMason;
        if (bestLead != 0) {
            walkers[old].leadingWalkerId = (int16_t)bestLead;
            walkers[bestLead].leadingWalkerId = (int16_t)old;
        }
    }
}

static int32_t RampSlot(const PyramidSummaryContext *s, int32_t part)
{
    return PyramidAvailableWorkerSlot(s->buildings, part, (uint32_t)*s->style,
        s->descriptorCounts, s->descriptors);
}

static int32_t RampFirstPosition(const PyramidSummaryContext *s)
{
    const BuildingTypeRecord *first = &s->buildings[s->frontierParts[0]];
    return first->pyramidWorkColumn + first->pyramidWorkRow * 6;
}

/* 0x004F04D0: after a leg on the ramp, a pyramid walker snaps to its target
   tile and picks the next ramp position from the size variant's work table
   (60 rows, or 16 for style 5). Mode 1 checks an owned slot, mode 2 stops
   at a free slot. */
void PyramidWalkerWalkOnRamp(
    PyramidWorkerSelectionContext *c, int32_t walkerId, int32_t mode,
    uint8_t failedState, uint8_t readyState)
{
    MonumentWorkerMotionContext *const m = c->motion;
    PyramidSummaryContext *const s = c->summary;
    BuildingTypeRecord *const buildings = s->buildings;
    WalkerQueryRecord *const w = &m->walkers[walkerId];
    const int32_t buildingId = m->buildingIdGrid[w->destinationGridOffset];
    const BuildingTypeRecord *const b = &buildings[buildingId];
    const PyramidWorkSelectionEntry *table;
    int32_t rows, row = 0, firstPart = 0;

    if (b->buildingType != Pyramid) {
        m->walkers[*m->currentWalkerId].state = WalkerStateDead;
        return;
    }
    if (MonumentWorkerAdvanceTravel(m, walkerId, 1) != 1) {
        return;
    }
    if (*s->style == 5) {
        rows = 0x10;
        table = c->mastabaSelection + b->pyramidSizeVariant * 0x10;
    } else {
        rows = 0x3c;
        table = c->pyramidSelection + b->pyramidSizeVariant * 0x3c;
    }
    WalkerDetachFromTile(m->tileChains, walkerId);
    w->x = w->destinationX;
    w->y = w->destinationY;
    w->gridOffset = w->destinationGridOffset;
    WalkerAttachToTile(m->tileChains, walkerId);
    if (mode == 1) {
        if (b->pyramidWorkerId64 == (int16_t)walkerId) {
            if (RampSlot(s, buildingId) != 0) goto ready;
            goto failed;
        }
        for (int32_t i = 0;; ++i) {
            int32_t part;
            if (i >= rows) goto failed;
            part = buildingId - b->subtype + table[i].partOffset;
            if (buildings[part].pyramidWorkerId64 == (int16_t)walkerId &&
                    RampSlot(s, part) != 0) {
                break;
            }
        }
    }
    if (w->monumentAction120 == 1) {
        PyramidCollectWorkPieces(buildings, buildingId - b->subtype,
            (uint32_t)*s->style, s->partCounts, s->mastabaPartCounts,
            s->frontierParts, s->frontierCount);
        if (*s->frontierCount < 1) goto failed;
        if (w->monumentToPosition < RampFirstPosition(s)) goto travel;
        goto ready;
    }
    if (mode == 0 || mode == 2) {
        PyramidCollectWorkPieces(buildings, buildingId - b->subtype,
            (uint32_t)*s->style, s->partCounts, s->mastabaPartCounts,
            s->frontierParts, s->frontierCount);
        if (*s->frontierCount < 1) {
            w->actionState = failedState;
            w->monumentAction120 = 0;
            return;
        }
        firstPart = s->frontierParts[0];
        if (w->monumentToPosition >= RampFirstPosition(s)) goto ready;
    }
    for (row = 0;; ++row) {
        if (row >= rows) goto failed;
        if (table[row].partOffset == b->subtype &&
                table[row].position == w->monumentToPosition) {
            break;
        }
    }
    ++row;
    if (table[row].partOffset >= 0) goto travel;
    if (mode == 1) goto failed;
    if (mode != 0 || w->type != StoneMason || buildings[firstPart].pyramidWorkPhase != 1) {
        goto ready;
    }
    w->actionState = StonemasonActionArrivingAtPiece;
    MonumentWorkerBeginTravel(m, walkerId,
        PyramidNextWorkPiece(buildings, w->monumentToBuilding, c->workSegments),
        (uint16_t)w->monumentToPosition, 0);
    return;

travel:
    {
        const int32_t part = table[row].partOffset - b->subtype + buildingId;
        uint8_t same;
        if (mode == 2 && RampSlot(s, part) != 0) {
            w->animationFrame = 0;
            return;
        }
        same = (uint8_t)(part == w->monumentToBuilding);
        MonumentWorkerBeginTravel(m, walkerId, part,
            (uint16_t)table[row].position, 1);
        if (same) {
            w->monumentTravelProgress = w->monumentTravelLength;
        }
        return;
    }
ready:
    w->monumentAction120 = 4;
    w->actionState = readyState;
    return;
failed:
    w->actionState = failedState;
    w->monumentAction120 = 0;
}
