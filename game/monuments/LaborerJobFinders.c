/* Laborer monument job finders (pyramid ramps, obelisks). */
#include "monuments/LaborerJobFinders.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerActionIds.h"

#include "monuments/PyramidWorkQueries.h"
#include "building/BuildingStateIds.h"
#include "core/OriginalBugFixes.h"

enum {
    
    ObeliskSingle = 0xcf,
    Records = 4000
};

/* 0x004F01E0: claim the first free ramp part of any pyramid. */
int32_t LaborerFindPyramidRampJob(LaborerJobContext *c, int32_t walkerId)
{
    BuildingRecord *buildings = c->summary->buildings;
    const int32_t style = *c->summary->style;

    if (style == PyramidStyleMastaba) {
        return 0;
    }
    for (int32_t id = 1; id < Records; ++id) {
        const BuildingRecord *root = &buildings[id];
        int32_t count;

        if (root->state != BuildingStateInUse || root->buildingType != Pyramid) {
            continue;
        }
        {
            const uint8_t variant = root->pyramidSizeVariant;
            for (int32_t k = 0; k < c->rampCounts[variant]; ++k) {
                const int32_t part = c->ramps[root->pyramidSizeVariant][k].part + id;
                if (PyramidAvailableWorkerSlot(buildings, part, (uint32_t)*c->summary->style,
                        c->summary->descriptorCounts, c->summary->descriptors) == 0) {
                    continue;
                }
                if (buildings[part].pyramidWorkerId == 0 ||
                        PyramidWorkerClaimActive(c->summary, part) == 0) {
                    buildings[part].pyramidWorkerId = (int16_t)walkerId;
                    return LaborerPyramidSetLayoutTarget(c->walkers, buildings, walkerId,
                        part, *c->summary->style, c->mastabaFirstPartBySize,
                        c->pyramidFirstPartBySize);
                }
                break;
            }
        }
        count = *c->summary->style == PyramidStyleMastaba ?
            c->summary->mastabaPartCounts[root->pyramidSizeVariant] :
            c->summary->partCounts[root->pyramidSizeVariant];
        id += count - 1;
    }
    return 0;
}

/* 0x004E5C00: send the laborer to a free obelisk work spot of the current stage. */
int32_t LaborerFindObeliskJob(LaborerJobContext *c, int32_t walkerId)
{
    const BuildingRecord *buildings = c->summary->buildings;
    const int32_t id = ObeliskFirstUnfinished(buildings, c->players, c->currentPlayer);
    WalkerRecord *w = &c->walkers[walkerId];

    if (id == 0) {
        return 0;
    }
    if (OriginalBugFixes && c->random != NULL) {
        /* Fix of an original game bug: obelisks of one size share one set of work
           spots, filled only when an obelisk is placed. When two were placed, the
           first used up the work of the second, whose construction stopped for
           good. Refill the spots when the current part has none with work left. */
        const int32_t part = BuildingObeliskPartNumber(buildings, id);
        int32_t partSpots = 0, workLeft = 0;
        for (int32_t k = 0; k < (buildings[id].buildingType != ObeliskSingle ? 18 : 10); ++k) {
            const AbuSimbelWorkEntry *e = buildings[id].buildingType != ObeliskSingle ?
                &c->obeliskPairEntries[k] : &c->obeliskSingleEntries[k];
            if (e->stage != part) continue;
            ++partSpots;
            if (e->spot->workRemaining > 0) ++workLeft;
        }
        if (partSpots > 0 && workLeft == 0) {
            ObeliskResetWorkSpots(buildings[id].buildingType, c->smallObeliskBindings,
                c->largeObeliskBindings, c->animationScripts, c->animationScriptCount,
                c->random);
        }
    }
    for (int32_t k = 0; k < (buildings[id].buildingType != ObeliskSingle ? 18 : 10); ++k) {
        const AbuSimbelWorkEntry *e = buildings[id].buildingType != ObeliskSingle ?
            &c->obeliskPairEntries[k] : &c->obeliskSingleEntries[k];

        if (e->spot->walkerId == 0 &&
                e->stage == BuildingObeliskPartNumber(buildings, id) &&
                (uint32_t)e->walkerType == w->type &&
                e->spot->workRemaining > 0) {
            w->destinationX = buildings[id].roadAccessX;
            w->destinationY = buildings[id].roadAccessY;
            w->destinationGridOffset = buildings[id].gridOffset;
            w->roamLength = 0;
            return id;
        }
    }
    return 0;
}

/* 0x004A9730 */
/* The native returns AL only; its caller 0x004AABD5 tests AL. */
uint8_t LaborerPartnerIsWorking(LaborerJobContext *c, int32_t walkerId)
{
    WalkerRecord *const laborer = &c->walkers[walkerId];
    const int32_t masonId = laborer->leadingWalkerId;
    BuildingRecord *const buildings = c->summary->buildings;
    uint8_t active;
    if (masonId == 0) {
        laborer->actionState = LaborerActionIdle;
        return 0;
    }
    const int32_t partId = c->summary->tileBuildingIds[
        c->walkers[masonId].destinationGridOffset];
    BuildingRecord *const part = &buildings[partId];
    switch (part->buildingType) {
    case Pyramid:
        active = PyramidWorkerClaimActive(c->summary, partId);
        break;
    case SunTemple:
        active = SunTempleMonumentWorkerActive(
            buildings, c->walkers, partId);
        break;
    case AlexandriaLibrary:
        active = LibraryMonumentWorkerActive(
            buildings, c->walkers, partId);
        break;
    case Caesareum:
        active = CaesareumMonumentWorkerActive(
            buildings, c->walkers, partId);
        break;
    case Lighthouse:
        active = LighthouseMonumentWorkerActive(
            buildings, c->walkers, partId);
        break;
    case Mausoleum:
        if (MausoleumMonumentWorkerActive(
                buildings, c->walkers, partId) != 0) return 1;
        laborer->actionState = LaborerActionIdle;
        return 0;
    default:
        laborer->actionState = LaborerActionIdle;
        return 0;
    }
    if (active != 0) return 1;
    const int32_t newMason = PyramidFindWaitingMason(
        c->pyramidSelection, partId, 1);
    if (newMason != 0) {
        laborer->leadingWalkerId = (int16_t)newMason;
        c->walkers[newMason].leadingWalkerId = (int16_t)walkerId;
        return 1;
    }
    if (part->monumentRemainingBlocks == 0) laborer->actionState = LaborerActionIdle;
    return 0;
}
