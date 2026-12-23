/* Abu Simbel and royal-tomb laborer checks and tomb artisan task finders. */
#include "monuments/MonumentLaborerChecks.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerActionIds.h"

#include <string.h>
#include "scenario/PlayerRecord.h"
#include "walker/WalkerStateIds.h"
#include "walker/TerrainUsageIds.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingStateIds.h"
#include "building/BuildingRecord.h"

enum {
    
    Records = 4000,
    FetchLimit = 400,
    SpotCost = 100
};

static int32_t TombPoints(const BuildingRecord *b)
{
    return b->royalTombStock; /* the tomb root's remaining work points */
}

static void SetTombPoints(BuildingRecord *b, int32_t v)
{
    b->royalTombStock = v;
}

static void SendTo(WalkerRecord *w, const BuildingRecord *target)
{
    w->destinationX = target->roadAccessX;
    w->destinationY = target->roadAccessY;
    w->destinationGridOffset = target->gridOffset;
    w->roamLength = 0;
    w->waitTicks = 0;
}

/* 0x00401D40 (thiscall on the Abu Simbel object). AL is the logical result. */
uint8_t AbuSimbelCheckWorkerAssignment(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign, uint8_t mode)
{
    MonumentJobObject *o = c->abuSimbel;
    const int32_t rootId = buildingId - c->buildings[buildingId].subtype;
    BuildingRecord *root = &c->buildings[rootId];
    WalkerRecord *w = &c->walkers[walkerId];
    const int32_t stage = o->stageByPart[root->subtype * 13];

    if (stage < 0 || stage > 11 || o->blocked(o->self, buildingId) != 0) {
        return 0;
    }
    if (AbuSimbelFindWorkForWalker(c->abuSimbelAssignments, c->buildings,
            c->walkers, buildingId, walkerId) == 0) {
        return 0;
    }
    if (assign == 0) {
        return 1;
    }
    if (w->type == Carpenter) {
        if (mode != 0) {
            w->actionState = CarpenterActionWorking;
        } else {
            w->actionState = CarpenterActionGoingToSite;
            SendTo(w, root);
        }
        w->entertainmentBuildingId = (int16_t)rootId;  /* walker +0x5E */
        root->monumentWorkerId = walkerId;
        w->waitTicks = 0;
    } else if (w->type == StoneMason) {
        root->monumentWorkerId = walkerId;
        w->actionState = StonemasonActionGoingToSite;
        w->entertainmentBuildingId = (int16_t)rootId;
        SendTo(w, root);
    }
    return 1;
}

/* Native 0x00401EB0, Abu Simbel's vtable slot 11: the assignment check of
   0x00401D40 in mode 0. */
uint8_t AbuSimbelCheckWorkForWalker(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign)
{
    return AbuSimbelCheckWorkerAssignment(c, buildingId,
        walkerId, assign, 0);
}

/* 0x00401ED0 */
int32_t AbuSimbelFindBuildingForWalker(MonumentLaborerContext *c,
    int32_t walkerId, uint8_t mode)
{
    int32_t found = 0;

    for (int32_t id = 1; id < Records && found == 0; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        if (b->state == BuildingStateInUse && b->buildingType == AbuSimbel &&
                AbuSimbelCheckWorkerAssignment(c, id, walkerId, 1, mode) != 0) {
            found = id;
        }
    }
    return found;
}

/* 0x00401F30 */
int32_t AbuSimbelFindWorkForLaborer(MonumentLaborerContext *c, int32_t walkerId)
{
    return AbuSimbelFindBuildingForWalker(c, walkerId, 0);
}

/* 0x00547C10 (thiscall on a royal-tomb object): laborers first fetch resource
   0x22 for the root part, otherwise any worker takes a free tomb work spot. */
uint8_t RoyalTombCheckWorkForWalker(MonumentLaborerContext *c,
    MonumentJobObject *tomb, int32_t buildingId, int32_t walkerId, uint8_t assign)
{
    WalkerRecord *w = &c->walkers[walkerId];
    const uint8_t laborer = w->type == Laborer;
    BuildingRecord *b = &c->buildings[buildingId];

    if (tomb->blocked(tomb->self, buildingId) != 0) {
        return 0;
    }
    if (laborer && b->subtype == 0 && *tomb->fetchFlag == 0 && TombPoints(b) < FetchLimit) {
        const int32_t source = StorageFindSource(c->storage, buildingId, Lamps, 1);
        if (source == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        w->carrierStockIndex = Lamps;                 /* +0x7A */
        w->carriedAmount = 0;
        w->entertainmentBuildingId = (int16_t)source;       /* +0x5E */
        w->leadingWalkerId = (int16_t)walkerId;            /* +0x68 */
        w->targetBuildingId = (int16_t)buildingId;
        w->actionState = LaborerActionGoingToStorage;
        w->waitTicks = 0;
        w->destinationX = (int16_t)*c->storage->resultX;
        w->destinationY = (int16_t)*c->storage->resultY;
        w->destinationGridOffset = c->buildings[source].gridOffset;
        w->roamLength = 0;
        *tomb->fetchFlag = 1;
        return 1;
    }
    {
        const int32_t rootId = buildingId - b->subtype;
        BuildingRecord *root = &c->buildings[rootId];
        int32_t spot;

        if (TombPoints(root) < SpotCost) {
            return 0;
        }
        spot = RoyalTombPartFindSpot((const BuildingRecord *)(const void *)c->buildings,
            c->walkers, tomb->entries, buildingId, walkerId);
        if (spot == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        if (w->type == StoneMason || w->type == TombArtisan) {
            w->actionState = StonemasonActionGoingToSite; /* TombArtisanActionGoingToTomb */
        }
        SetTombPoints(root, TombPoints(root) - SpotCost);
        c->buildings[spot].monumentWorkerId = walkerId;
        SendTo(w, &c->buildings[spot]);
        return 1;
    }
}

/* 0x00559110 */
uint8_t RoyalTombCheckWork(MonumentLaborerContext *c,
    MonumentJobObject *tomb, int32_t buildingId, int32_t walkerId, uint8_t assign)
{
    return RoyalTombCheckWorkForWalker(c, tomb, buildingId, walkerId, assign);
}

static MonumentJobObject *TombFor(MonumentLaborerContext *c, int16_t type)
{
    switch (type) {
    case SmallRoyalTomb: return c->tombs[0];
    case MediumRoyalTomb: return c->tombs[1];
    case LargeRoyalTomb: return c->tombs[2];
    case GrandRoyalTomb: return c->tombs[3];
    default: return NULL;
    }
}

static int32_t FindTombTask(MonumentLaborerContext *c, int32_t walkerId, int32_t stage)
{
    int32_t found = 0;

    for (int32_t id = 1; id < Records && found == 0; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        MonumentJobObject *tomb;
        int32_t bStage;

        if (b->state != BuildingStateInUse || (tomb = TombFor(c, b->buildingType)) == NULL) {
            continue;
        }
        bStage = b->royalTombProgress;
        if (bStage == stage && RoyalTombCheckWork(c, tomb, id, walkerId, 1) != 0) {
            found = id;
        }
    }
    return found;
}

/* 0x004BC2E0: royal-tomb stage 2 (painting). */
int32_t TombArtisanFindPaintTask(MonumentLaborerContext *c, int32_t walkerId)
{
    return FindTombTask(c, walkerId, 2);
}

/* 0x004BC3B0: royal-tomb stage 3 (lamps). */
int32_t TombArtisanFindLampTask(MonumentLaborerContext *c, int32_t walkerId)
{
    return FindTombTask(c, walkerId, 3);
}

enum {
    
    MausoleumDone = 0xffff,
    /* Part descriptor DWORD 0x005E2AE4: kind, root block, subtile pair. */
    MausoleumDescriptorKindMask = 0xff,
    MausoleumDescriptorBlockMask = 0xf00,
    MausoleumDescriptorSubtileMask = 0xf000,
    /* Root complexProgressFlags: one done bit per root block. */
    MausoleumBlockDoneMask = 0xf0
};


static void MausoleumSend(MonumentLaborerContext *c, BuildingRecord *b,
    WalkerRecord *w, int32_t walkerId, uint8_t action)
{
    w->actionState = action;
    b->monumentWorkerId = walkerId;
    w->destinationX = b->roadAccessX;
    w->destinationY = b->roadAccessY;
    w->destinationGridOffset = b->gridOffset;
    w->roamLength = 0;
    (void)c;
}

/* 0x004E05F0. Flags come from the root's DWORD +0x64 and the part descriptor
   0x005E2AE4 (13 DWORDs per part, indexed by the building's own part number). */
uint8_t MausoleumCheckWorkForWalker(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign)
{
    BuildingRecord *b = &c->buildings[buildingId];
    WalkerRecord *w = &c->walkers[walkerId];
    const uint8_t isU = w->type == Laborer;
    const uint8_t isO = w->type == Carpenter;
    const uint8_t isQ = w->type == StoneMason;
    const int32_t root = buildingId - b->subtype;
    const uint32_t bits = c->buildings[root].complexProgressFlags;
    const uint8_t bit0 = (uint8_t)(bits & 1u), bit1 = (uint8_t)((bits >> 1) & 1u);
    const uint8_t bit2 = (uint8_t)((bits >> 2) & 1u);
    uint32_t desc, mask;
    int32_t target = 0;

    if (b->subtype == 0 && bit1 != 0) {
        for (int32_t k = 0; k < 4; ++k) {
            BuildingRecord *part = &c->buildings[buildingId + k];
            if (part->monumentStage < MausoleumDone) {
                part->monumentStage = MausoleumDone;
                MausoleumUpdateMap(c->mausoleumImages, buildingId + k);
            }
        }
    }
    if (isO && ((bits & MausoleumBlockDoneMask) == MausoleumBlockDoneMask ||
        bit0 == 0)) {
        return 0;
    }
    desc = c->mausoleumParts[b->subtype * 13];
    switch (desc & MausoleumDescriptorKindMask) {
    case 0: case 1: case 2: case 3: case 0xb: case 0xd:
        return 0;
    default:
        break;
    }
    mask = desc & MausoleumDescriptorBlockMask;
    if (mask == 0 || b->monumentStage < 1 || bit1 != 0) {
        goto finalCheck;
    }
    {
        uint32_t flag;
        int32_t offset;
        switch (mask) {
        case 0x100: flag = 0x10; offset = 0; break;
        case 0x200: flag = 0x20; offset = 1; break;
        case 0x400: flag = 0x40; offset = 2; break;
        case 0x800: flag = 0x80; offset = 3; break;
        default: return 0;
        }
        if ((bits & flag) != 0) {
            if (isO) {
                return 0;
            }
        } else if (isQ && bit0 != 0) {
            return 0;
        }
        target = root + offset;
    }
    if (isU) {
        const int32_t carrier = (int32_t)b->monumentWorkerId;
        WalkerRecord *q;
        int32_t lead;

        if (MausoleumMonumentWorkerActive(c->buildings, c->walkers, buildingId) == 0) {
            return 0;
        }
        q = &c->walkers[carrier];
        if (q->type != StoneMason || q->actionState != StonemasonActionWaiting) {
            return 0;
        }
        lead = q->leadingWalkerId;
        if (lead != 0) {
            const WalkerRecord *l = &c->walkers[lead];
            const uint8_t a = l->actionState;
            if (l->state != WalkerStateUnused && l->type == Laborer &&
                    (a == 6 || a == 7 || a == 15 || a == 16 || a == 26) &&
                    l->leadingWalkerId == carrier) {
                goto finalCheck;
            }
            q->leadingWalkerId = 0;
        }
        if (assign != 0) {
            const int32_t source = StorageFindSource(c->storage, buildingId, Sandstone, 1);
            if (source == 0) {
                w->state = WalkerStateDead;
                return 1;
            }
            w->carrierStockIndex = Sandstone;
            w->carriedAmount = 0;
            w->entertainmentBuildingId = (int16_t)source;
            w->leadingWalkerId = (int16_t)carrier;
            w->actionState = LaborerActionGoingToStorage;
            w->waitTicks = 0;
            w->destinationX = (int16_t)*c->storage->resultX;
            w->destinationY = (int16_t)*c->storage->resultY;
            q->leadingWalkerId = (int16_t)walkerId;
        }
        return 1;
    }
    if (isQ) {
        const int32_t v = c->buildings[target].monumentStage;
        uint32_t low, high;
        switch (desc & MausoleumDescriptorSubtileMask) {
        case 0x1000: low = 0x03; high = 0x0300; break;
        case 0x2000: low = 0x0c; high = 0x0c00; break;
        case 0x4000: low = 0x30; high = 0x3000; break;
        case 0x8000: low = 0xc0; high = 0xc000; break;
        default: return 0;
        }
        if (((uint32_t)v & low) == low) {
            if (((uint32_t)v & high) == high || bit0 == 0) {
                return 0;
            }
        }
    } else if (!isO) {
        return 0;
    }
    if (MausoleumMonumentWorkerActive(c->buildings, c->walkers, buildingId) != 0) {
        return 0;
    }
    if (assign != 0) {
        /* Carpenter and stonemason both use action 9. */
        MausoleumSend(c, b, w, walkerId, CarpenterActionGoingToSite);
    }
    return 1;

finalCheck:
    if (!isU) {
        return 0;
    }
    {
        const int32_t v = b->monumentStage;
        if (v == 2 || (v == 1 && (bit2 == 0 || bit1 == 0))) {
            return 0;
        }
    }
    if (MausoleumMonumentWorkerActive(c->buildings, c->walkers, buildingId) != 0) {
        return 0;
    }
    if (assign != 0) {
        MausoleumSend(c, b, w, walkerId, LaborerActionReturningToMausoleum);
    }
    return 1;
}

/* 0x004E0C00 */
int32_t MausoleumFindWorkForWalker(MonumentLaborerContext *c, int32_t walkerId)
{
    for (int32_t id = 1; id < Records; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        if (b->state == BuildingStateInUse && b->buildingType == Mausoleum &&
                MausoleumCheckWorkForWalker(c, id, walkerId, 1) != 0) {
            return id;
        }
    }
    return 0;
}

#include "monuments/LaborerJobFinders.h"

enum {
    
    ActionFetch = 0x0f,
    ActionBuild = 0x18
};

/* Destination of a monument worker; `wait` also clears the wait ticks. */
static void SunSend(BuildingRecord *b, WalkerRecord *w, int32_t walkerId,
    uint8_t action, int wait)
{
    w->actionState = action;
    b->monumentWorkerId = walkerId;
    w->destinationX = b->roadAccessX;
    w->destinationY = b->roadAccessY;
    w->destinationGridOffset = b->gridOffset;
    w->roamLength = 0;
    if (wait) {
        w->waitTicks = 0;
    }
}

static uint8_t SunActive(MonumentLaborerContext *c, int32_t buildingId)
{
    return SunTempleMonumentWorkerActive(c->buildings, c->walkers, buildingId);
}

/* Laborer fetch of resource 0x1E paired with the part's current carrier. */
static uint8_t SunFetch(MonumentLaborerContext *c, int32_t buildingId, int32_t walkerId,
    uint8_t assign, uint8_t terrainUsage)
{
    WalkerRecord *w = &c->walkers[walkerId];
    const int32_t carrier = (int32_t)c->buildings[buildingId].monumentWorkerId;
    WalkerRecord *q;
    int32_t lead, source;

    if (SunActive(c, buildingId) == 0) {
        return 0;
    }
    q = &c->walkers[carrier];
    lead = q->leadingWalkerId;
    if (lead != 0) {
        const WalkerRecord *l = &c->walkers[lead];
        const uint8_t a = l->actionState;
        if (l->state != WalkerStateUnused && l->type == Laborer &&
                (a == 6 || a == 7 || a == 15 || a == 16 || a == 23) && l->leadingWalkerId == carrier) {
            return 0;
        }
        q->leadingWalkerId = 0;
    }
    if (assign == 0) {
        return 1;
    }
    source = StorageFindSource(c->storage, buildingId, Sandstone, 1);
    if (source == 0) {
        w->state = WalkerStateDead;
        return 1;
    }
    w->carrierStockIndex = Sandstone;
    w->carriedAmount = 0;
    w->entertainmentBuildingId = (int16_t)source;
    w->leadingWalkerId = (int16_t)carrier;
    w->actionState = ActionFetch;
    w->waitTicks = 0;
    w->destinationX = (int16_t)*c->storage->resultX;
    w->destinationY = (int16_t)*c->storage->resultY;
    if (terrainUsage != TerrainUsageAny) {
        w->terrainUsage = terrainUsage;
    }
    q->leadingWalkerId = (int16_t)walkerId;
    return 1;
}

/* Shared rule of descriptor cases 1..7 and 12 once the phase flag is set. */
static uint8_t SunCarrierOrFetch(MonumentLaborerContext *c, BuildingRecord *b,
    int32_t buildingId, int32_t walkerId, uint8_t assign, uint8_t isU, uint8_t terrainUsage)
{
    WalkerRecord *w = &c->walkers[walkerId];

    if (!isU) {
        if (SunActive(c, buildingId) != 0 || w->type != StoneMason) {
            return 0;
        }
        if (assign != 0) {
            SunSend(b, w, walkerId, 9, 0);
        }
        return 1;
    }
    return SunFetch(c, buildingId, walkerId, assign, terrainUsage);
}

static uint8_t SunStart(MonumentLaborerContext *c, BuildingRecord *b,
    int32_t buildingId, int32_t walkerId, uint8_t assign, uint8_t isU)
{
    if (b->monumentStage != 0 || !isU || SunActive(c, buildingId) != 0) {
        return 0;
    }
    if (assign != 0) {
        SunSend(b, &c->walkers[walkerId], walkerId, ActionBuild, 0);
    }
    return 1;
}

/* 0x005421D0: descriptor 0x00601DE4 (by the building's part number) selects the
   rule; root DWORD +0x64 bits 0..4 gate the build phases. */
uint8_t SunTempleCheckWorkForWalker(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign)
{
    BuildingRecord *b = &c->buildings[buildingId];
    WalkerRecord *w = &c->walkers[walkerId];
    const uint8_t isU = w->type == Laborer;
    const uint32_t bits = c->buildings[buildingId - b->subtype].complexProgressFlags;
    const int32_t phase = b->monumentStage;
    const uint32_t kind = c->sunTempleParts[b->subtype * 13];

    switch (kind) {
    case 0:
        if (SunActive(c, buildingId) != 0 ||
                SunTempleFindWorkForWalker(c->sunTempleAssignments, c->buildings,
                    c->walkers, buildingId, walkerId) == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        if (w->type == Carpenter) {
            w->actionState = CarpenterActionWorking;
        } else if (w->type == StoneMason) {
            w->actionState = StonemasonActionWorking;
        }
        SunSend(b, w, walkerId, w->actionState, 1);
        return 1;
    case 1: case 2: case 3: case 4: case 5: case 6: case 7: {
        const uint32_t flag = kind == 1 ? (bits & 1u) : ((bits >> 2) & 1u);
        if (flag == 0 || phase == 0) {
            return SunStart(c, b, buildingId, walkerId, assign, isU);
        }
        if (phase != 1) {
            return 0;
        }
        return SunCarrierOrFetch(c, b, buildingId, walkerId, assign, isU, TerrainUsageAny);
    }
    case 8: case 9: case 10: case 11:
        if (!isU || SunActive(c, buildingId) != 0) {
            return 0;
        }
        if (((bits >> 1) & 1u) == 0) {
            if (phase != 0) {
                return 0;
            }
        } else if ((bits & 1u) == 0 || phase != 1) {
            return 0;
        }
        if (assign != 0) {
            SunSend(b, w, walkerId, ActionBuild, 0);
        }
        return 1;
    case 12:
        if (((bits >> 4) & 1u) == 0 || ((bits >> 3) & 1u) == 0 || phase == 0) {
            return SunStart(c, b, buildingId, walkerId, assign, isU);
        }
        if (phase != 1 && phase != 2 && phase != 3) {
            return 0;
        }
        return SunCarrierOrFetch(c, b, buildingId, walkerId, assign, isU, TerrainUsagePreferRoads);
    default:
        return 0;
    }
}

/* 0x00542A80 */
int32_t SunTempleFindWorkForLaborer(MonumentLaborerContext *c, int32_t walkerId)
{
    for (int32_t id = 1; id < Records; ++id) {
        const BuildingRecord *b = &c->buildings[id];
        if (b->state == BuildingStateInUse && b->buildingType == SunTemple &&
                SunTempleCheckWorkForWalker(c, id, walkerId, 1) != 0) {
            return id;
        }
    }
    return 0;
}

/* 0x004BC140: first monument job in native order. */
int32_t LaborerFindMonumentJob(LaborerDispatchContext *c, int32_t x, int32_t y,
    int32_t walkerId)
{
    MonumentLaborerContext *m = c->monuments;
    int16_t sphinxStage;
    int32_t found;

    /* The native returns EAX of the last finder it called: the first nonzero
       result, or the mausoleum finder's result. */
    found = LaborerFindPyramidRampJob(c->jobs, walkerId);
    if (found != 0) return found;
    sphinxStage = (c->players + *c->currentPlayer)->sphinxStage;
    found = SphinxFindWorkForWalker(c->sphinxEntries, sphinxStage, m->buildings,
        m->walkers, walkerId);
    if (found != 0) return found;
    found = LaborerFindObeliskJob(c->jobs, walkerId);
    if (found != 0) return found;
    found = CaesareumFindBuildingForWalker(c->caesareum, m->buildings, x, y, walkerId,
        c->caesareumCheck);
    if (found != 0) return found;
    found = LighthouseFindBuildingForWalker(c->lighthouse, m->buildings, x, y, walkerId,
        c->lighthouseCheck);
    if (found != 0) return found;
    found = SunTempleFindWorkForLaborer(m, walkerId);
    if (found != 0) return found;
    found = LibraryFindBuildingForWalker(c->library, m->buildings, x, y, walkerId,
        c->libraryCheck);
    if (found != 0) return found;
    found = AbuSimbelFindWorkForLaborer(m, walkerId);
    if (found != 0) return found;
    return MausoleumFindWorkForWalker(m, walkerId);
}
