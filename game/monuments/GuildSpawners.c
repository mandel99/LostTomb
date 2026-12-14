/* Monument guild walker spawners (Pharaoh.exe 0x004612C0..0x00461720). */
#include "monuments/GuildSpawners.h"
#include "walker/WalkerActionIds.h"

#include "building/ModelTypes.h"
#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"
#include "core/PercentageScale.h"
#include "walker/WalkerTypeIds.h"

static BuildingTypeRecord *Building(GuildSpawnContext *c, int32_t id)
{
    return (BuildingTypeRecord *)(void *)c->buildings + id;
}

static WalkerQueryRecord *Walker(GuildSpawnContext *c, int32_t id)
{
    return (WalkerQueryRecord *)(void *)c->walkers + id;
}

/* Common prologue; returns the allowed walker count or 0. minOne keeps the
   0x004612C0 quirk in which 1..24 percent still allows one walker. */
static int32_t AllowedWalkers(GuildSpawnContext *c, BuildingTypeRecord *b, int32_t id, int minOne)
{
    int32_t pct;
    if (b->housesCovered < 1)
        b->problemFlag = 2;
    if (!c->hasRoadAccess(c->user, b->x, b->y,
            b->size))
        return 0;
    if (b->housesCovered <= 0x32)
        c->spawnFloodplainWalker(c->user, id);
    pct = ScaleValueToPercent(b->numWorkers,
        ((const BuildingModelRecord *)(const void *)c->models)[b->buildingType].laborers).value;
    if (pct >= 100) return 4;
    if (pct >= 0x4b) return 3;
    if (pct >= 0x32) return 2;
    if (pct >= 0x19) return 1;
    return minOne && pct >= 1 ? 1 : 0;
}

/* Count gate: the native code clears the spawn delay between two equal checks. */
static int MaySpawn(BuildingTypeRecord *b, int32_t allowed)
{
    if (allowed == 0 || b->assignedWalkerCount >= allowed)
        return 0;
    b->walkerSpawnDelay = 0;
    return b->assignedWalkerCount < allowed;
}

static int32_t Create(GuildSpawnContext *c, BuildingTypeRecord *b, int32_t id, int32_t type)
{
    const int32_t w = c->createWalker(c->user, b->player, type, *c->roadX,
        *c->roadY, WalkerDirectionTop);
    WalkerQueryRecord *r = Walker(c, w);
    r->actionState = 8;
    r->buildingId = (int16_t)id;
    r->waitTicks = 0;
    return w;
}

/* Dispatch tail shared by 0x004612C0 and 0x00461720: claim the job, consume
   100 units of `counter` and clear the current walker's roam length. */
static void Dispatch(GuildSpawnContext *c, BuildingTypeRecord *b, int32_t w,
    int16_t *counter, int clearStock)
{
    Walker(c, w)->actionState = 9;
    c->detachSlotLink(c->user, w);
    if (clearStock)
        b->guildMaterialStock = 0;
    *counter = (int16_t)(*counter - 100);
    Walker(c, *c->currentWalker)->roamLength = 0;
    if (*counter < 0)
        *counter = 0;
}

static void MakeGhost(GuildSpawnContext *c, int32_t w)
{
    Walker(c, w)->isGhost = 1;
    Walker(c, w)->actionState = WalkerActionDying;
}

void GuildSpawnMonumentWorker(GuildSpawnContext *c, int32_t buildingId)
{
    BuildingTypeRecord *b = Building(c, buildingId);
    int32_t w;
    if (!MaySpawn(b, AllowedWalkers(c, b, buildingId, 1)) || b->guildMaterialStock < 400)
        return;
    w = Create(c, b, buildingId, Carpenter);
    b->assignedWalkerCount = (uint8_t)(b->assignedWalkerCount + 1);
    c->setPatrolTarget(c->user, w);
    Walker(c, w)->roamLength = 0;
    if (c->findMonumentJob(c->user, Walker(c, w)->x,
            Walker(c, w)->y, w))
        Dispatch(c, b, w, &b->storageLinkAmount, 1);
    else
        MakeGhost(c, w);
}

static void SpawnSimple(GuildSpawnContext *c, int32_t buildingId, int32_t type,
    int clearLoads)
{
    BuildingTypeRecord *b = Building(c, buildingId);
    int32_t w;
    if (!MaySpawn(b, AllowedWalkers(c, b, buildingId, 0)))
        return;
    w = Create(c, b, buildingId, type);
    c->setPatrolTarget(c->user, w);
    Walker(c, w)->roamLength = 0;
    b->assignedWalkerCount = (uint8_t)(b->assignedWalkerCount + 1);
    b->guildMaterialStock = 0;
    if (clearLoads)
        b->storageLinkAmount = 0;
}

void GuildSpawnWalker51(GuildSpawnContext *c, int32_t buildingId)
{
    SpawnSimple(c, buildingId, StoneMason, 0);
}

void GuildSpawnWalker50(GuildSpawnContext *c, int32_t buildingId)
{
    SpawnSimple(c, buildingId, Bricklayer, 1);
}

void GuildSpawnArtisan(GuildSpawnContext *c, int32_t buildingId)
{
    BuildingTypeRecord *b = Building(c, buildingId);
    int32_t w;
    if (!MaySpawn(b, AllowedWalkers(c, b, buildingId, 0)))
        return;
    w = Create(c, b, buildingId, TombArtisan);
    c->setPatrolTarget(c->user, w);
    Walker(c, w)->roamLength = 0;
    b->assignedWalkerCount = (uint8_t)(b->assignedWalkerCount + 1);
    b->guildMaterialStock = 0;
    if (b->secondaryInputStock > 99 && c->findPaintTask(c->user,
            Walker(c, w)->x, Walker(c, w)->y, w)) {
        Dispatch(c, b, w, &b->secondaryInputStock, 0);
        return;
    }
    if (b->storageLinkAmount > 99 && c->findLampTask(c->user,
            Walker(c, w)->x, Walker(c, w)->y, w)) {
        Dispatch(c, b, w, &b->storageLinkAmount, 0);
        return;
    }
    MakeGhost(c, w);
}
