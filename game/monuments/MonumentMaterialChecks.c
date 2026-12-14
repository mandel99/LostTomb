/* Library, caesareum and lighthouse work checks for laborers and workers. */
#include "monuments/MonumentLaborerChecks.h"
#include "walker/WalkerStateIds.h"

enum {
    WalkerLaborer = 0x55,
    WalkerCarrier = 0x51,
    WalkerType4f = 0x4f,
    CarrierWaiting = 0x0a,
    ActionFetch = 0x0f,
    ActionWork = 0x09,
    ActionLibraryPrepare = 0x20,
    WalkerDead = 2,
    PartKinds = 13,         /* DWORDs per part at self + 0x58 */
    LibraryKindLimit = 0x18,
    LibraryPrepared = 2,
    LibraryBuilding = 3,
    Resource23 = 0x23,
    Resource1d = 0x1d,
    Resource1a = 0x1a
};

static int32_t PartKind(const MonumentJobObject *job, int32_t part)
{
    return job->stageByPart[part * PartKinds];
}

/* The laborer's carrier partner must wait (action 0x0A) and must not already
   lead a laborer that is busy with it; a stale lead link is cleared. */
static uint8_t CarrierReady(MonumentLaborerContext *c, int32_t partner,
    uint8_t busyAction)
{
    WalkerQueryRecord *p = &c->walkers[partner];
    const int32_t lead = p->leadingWalkerId;

    if (p->type != WalkerCarrier || p->actionState != CarrierWaiting) {
        return 0;
    }
    if (lead != 0) {
        const WalkerQueryRecord *l = &c->walkers[lead];
        const uint8_t a = l->actionState;
        if (l->state != WalkerStateUnused && l->type == WalkerLaborer &&
                (a == 6 || a == 7 || a == 0x0f || a == 0x10 || a == busyAction) &&
                l->leadingWalkerId == partner) {
            return 0;
        }
        p->leadingWalkerId = 0;
    }
    return 1;
}

/* Send the laborer to the nearest storage holding `resource` for its partner;
   without a source the laborer is removed. Both outcomes report success. */
static uint8_t FetchMaterial(MonumentLaborerContext *c, int32_t buildingId,
    int32_t walkerId, int32_t partner, int32_t resource)
{
    WalkerQueryRecord *w = &c->walkers[walkerId];
    const int32_t source = StorageFindSource(c->storage, buildingId, resource, 1);

    if (source == 0) {
        w->state = WalkerDead;
        return 1;
    }
    w->carrierStockIndex = (uint8_t)resource;
    w->destinationPayload074 = 0;
    w->entertainmentBuildingId = (int16_t)source;
    w->leadingWalkerId = (int16_t)partner;
    w->actionState = ActionFetch;
    w->waitTicks = 0;
    w->destinationX = (int16_t)*c->storage->resultX;
    w->destinationY = (int16_t)*c->storage->resultY;
    c->walkers[partner].leadingWalkerId = (int16_t)walkerId;
    return 1;
}

static void SendWorker(WalkerQueryRecord *w, BuildingTypeRecord *site,
    int32_t walkerId)
{
    if (w->type == WalkerType4f || w->type == WalkerCarrier) {
        w->actionState = ActionWork;
    }
    site->monumentWorkerId = walkerId;
    w->destinationX = site->roadAccessX;
    w->destinationY = site->roadAccessY;
    w->destinationGridOffset = site->gridOffset;
    w->roamLength = 0;
    w->waitTicks = 0;
}

/* 0x0040ED70 */
uint8_t LibraryCheckWorkForWalker(void *object, int32_t buildingId,
    int32_t walkerId, uint8_t assign)
{
    const MonumentCheckObject *o = object;
    MonumentLaborerContext *c = o->c;
    BuildingTypeRecord *b = &c->buildings[buildingId];
    WalkerQueryRecord *w = &c->walkers[walkerId];
    int32_t targetId = buildingId;
    BuildingTypeRecord *t;
    int32_t kind;

    if (b->monumentStage >= LibraryBuilding) {
        targetId = buildingId - b->subtype;
    }
    t = &c->buildings[targetId];
    kind = PartKind(o->job, t->subtype);
    if (kind < 0 || kind > LibraryKindLimit) {
        return 0;
    }
    if (w->type == WalkerLaborer) {
        if (t->monumentStage < LibraryPrepared) {
            if (t->monumentWorkerId != 0) {
                return 0;
            }
            if (assign != 0) {
                t->monumentWorkerId = walkerId;
                w->actionState = ActionLibraryPrepare;
                w->entertainmentBuildingId = (int16_t)targetId;
                w->destinationX = b->roadAccessX;
                w->destinationY = b->roadAccessY;
                w->destinationGridOffset = b->gridOffset;
                w->waitTicks = 0;
                w->roamLength = 0;
            }
            return 1;
        }
        if (t->monumentStage < LibraryBuilding ||
                o->job->blocked(o->job->self, buildingId) == 0) {
            return 0;
        }
        {
            const int32_t partner = t->monumentWorkerId;
            const int32_t stage = t->monumentStage;
            if (CarrierReady(c, partner, 0x1f) == 0) {
                return 0;
            }
            if (assign == 0) {
                return 1;
            }
            /* Stages 0x10..0x13 take resource 0x1D, all others 0x23. */
            return FetchMaterial(c, buildingId, walkerId, partner,
                stage >= 0x10 && stage < 0x14 ? Resource1d : Resource23);
        }
    }
    if (o->job->blocked(o->job->self, buildingId) != 0 ||
            t->monumentStage < LibraryBuilding ||
            LibraryFindWorkForWalker(o->assignments, c->buildings, c->walkers,
                buildingId, walkerId) == 0) {
        return 0;
    }
    if (assign != 0) {
        /* Native stores the target id plus 15 as the destination building. */
        w->entertainmentBuildingId = (int16_t)(targetId + 0x0f);
        SendWorker(w, t, walkerId);
    }
    return 1;
}

/* Shared body of 0x004176A0 and 0x004E6C10: part kind 0 only, the partner is
   the worker of `buildingId`, and other walkers take the found work site.
   The caesareum reads its root stage only when it fetches material: stage
   0x12 fetches resource 0x1A, all others (and the lighthouse) 0x23. */
static uint8_t CheckPartWork(const MonumentCheckObject *o, int32_t buildingId,
    int32_t walkerId, uint8_t assign, uint8_t busyAction, uint8_t rootStageResource,
    int32_t (*findWork)(const MonumentWorkAssignment *,
        const BuildingTypeRecord *, const WalkerQueryRecord *, int32_t, int32_t))
{
    MonumentLaborerContext *c = o->c;
    const BuildingTypeRecord *b = &c->buildings[buildingId];
    WalkerQueryRecord *w = &c->walkers[walkerId];

    if (PartKind(o->job, b->subtype) != 0) {
        return 0;
    }
    if (w->type == WalkerLaborer) {
        const int32_t partner = b->monumentWorkerId;
        if (o->job->blocked(o->job->self, buildingId) == 0 ||
                CarrierReady(c, partner, busyAction) == 0) {
            return 0;
        }
        if (assign == 0) {
            return 1;
        }
        return FetchMaterial(c, buildingId, walkerId, partner,
            rootStageResource != 0 &&
            c->buildings[buildingId - b->subtype].monumentStage == 0x12 ?
            Resource1a : Resource23);
    }
    if (o->job->blocked(o->job->self, buildingId) != 0) {
        return 0;
    }
    {
        const int32_t site = findWork(o->assignments, c->buildings, c->walkers,
            buildingId, walkerId);
        if (site == 0) {
            return 0;
        }
        if (assign != 0) {
            SendWorker(w, &c->buildings[site], walkerId);
        }
    }
    return 1;
}

/* 0x004176A0: root stage 0x12 fetches resource 0x1A, all others 0x23. */
uint8_t CaesareumCheckWorkForWalker(void *object, int32_t buildingId,
    int32_t walkerId, uint8_t assign)
{
    return CheckPartWork(object, buildingId, walkerId, assign, 0x22, 1,
        CaesareumFindWorkForWalker);
}

/* 0x004E6C10 */
uint8_t LighthouseCheckWorkForWalker(void *object, int32_t buildingId,
    int32_t walkerId, uint8_t assign)
{
    return CheckPartWork(object, buildingId, walkerId, assign, 0x23, 0,
        LighthouseFindWorkForWalker);
}
