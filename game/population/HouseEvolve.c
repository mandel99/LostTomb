/* Per-type house evolve/devolve functions of table 0x005DA3D4. */
#include "population/HouseEvolve.h"

#include <stddef.h>
#include <string.h>
#include "building/BuildingTypeIds.h"

enum {
    RecordBytes = 0x108,
    HousePopulation = 0x1c, /* int16 */
    ExpansionFlag = 0x04,   /* byte cleared before the 2x2 expansion */
    DevolveDelay = 0x84     /* byte, devolve after it exceeds 1 */
};

static uint8_t *Record(const HouseEvolveContext *c, int32_t house)
{
    return c->buildings + (size_t)house * RecordBytes;
}

static int16_t Population(const HouseEvolveContext *c)
{
    int16_t value;
    memcpy(&value, Record(c, *c->houseId) + HousePopulation, sizeof value);
    return value;
}

/* Desirability first, then requirements for the current level; a passing
   evolve candidate is re-checked against the next level when `recheck`. */
static int32_t Evaluate(const HouseEvolveContext *c, int recheck)
{
    *c->status = c->checkDesirability(c->user, *c->houseId);
    if (c->checkRequirements(c->user, *c->houseId, 0) == 0) {
        *c->status = -1;
        return -1;
    }
    if (recheck && *c->status == 1) {
        *c->status = (int32_t)c->checkRequirements(c->user, *c->houseId, 1);
    }
    return *c->status;
}

/* Devolve after the delay counter has passed 1; returns 1 when it fired. */
static int DevolveDue(const HouseEvolveContext *c)
{
    uint8_t *delay = Record(c, *c->houseId) + DevolveDelay;
    if (*delay <= 1) {
        ++*delay;
        return 0;
    }
    *delay = 0;
    return 1;
}

typedef enum { DevolveType, DevolveSplit2x2, DevolveShrink3x3, DevolveShrink4x4 } Devolve;
typedef enum { EvolveType, Evolve2x2, Evolve3x3, Evolve4x4 } Evolve;

static void Expand(HouseEvolveContext *c, Evolve kind)
{
    const int32_t tiles = kind == Evolve2x2 ? 4 : kind == Evolve3x3 ? 9 : 16;
    int32_t people;
    if (c->canExpand(c->user, *c->houseId, tiles) == 0) return;
    if (kind == Evolve2x2) Record(c, *c->houseId)[ExpansionFlag] = 0;
    c->splitNeighbours(c->user, *c->houseId, tiles);
    people = c->collectStock(c->user, *c->houseId, tiles);
    if (kind == Evolve2x2) c->expand2x2(c->user, *c->houseId, people);
    else if (kind == Evolve3x3) c->expand3x3(c->user, *c->houseId, people);
    else c->expand4x4(c->user, *c->houseId, people);
    *c->routingDirty = 1;
    c->refreshGardens(c->user);
}

/* Shared body of types 11..28. */
static void LocalEvolve(HouseEvolveContext *c, int merge, Devolve down, int32_t lower,
    Evolve up, int32_t higher)
{
    if (merge) (void)c->tryMerge(c->user, *c->houseId);
    if (c->refreshImage(c->user) != 0) return;
    if (Evaluate(c, 1) != -1) {
        Record(c, *c->houseId)[DevolveDelay] = 0;
        if (*c->status == 0) return;
        if (up == EvolveType) c->changeType(c->user, *c->houseId, higher);
        else Expand(c, up);
        return;
    }
    if (!DevolveDue(c)) return;
    switch (down) {
    case DevolveSplit2x2: c->split2x2(c->user, *c->houseId); break;
    case DevolveShrink3x3: c->shrink3x3(c->user, *c->houseId); break;
    case DevolveShrink4x4: c->shrink4x4(c->user, *c->houseId); break;
    default: c->changeType(c->user, *c->houseId, lower); break;
    }
}

void HouseCheckEvolutions10(void *context)
{
    HouseEvolveContext *c = context;
    if (Population(c) <= 0) return;
    (void)c->tryMerge(c->user, *c->houseId);
    if (c->refreshImage(c->user) != 0) return;
    if (Evaluate(c, 1) != 0 && *c->status != -1) c->changeType(c->user, *c->houseId, HouseSturdyHut);
}

void HouseCheckEvolutions11(void *context)
{
    HouseEvolveContext *c = context;
    if (Population(c) <= 0) return;
    LocalEvolve(c, 1, DevolveType, 10, EvolveType, 12);
}

void HouseCheckEvolutions12(void *c) { LocalEvolve(c, 1, DevolveType, 11, EvolveType, 13); }
void HouseCheckEvolutions13(void *c) { LocalEvolve(c, 1, DevolveType, 12, EvolveType, 14); }
void HouseCheckEvolutions14(void *c) { LocalEvolve(c, 1, DevolveType, 13, EvolveType, 15); }
void HouseCheckEvolutions15(void *c) { LocalEvolve(c, 1, DevolveType, 14, EvolveType, 16); }
void HouseCheckEvolutions16(void *c) { LocalEvolve(c, 1, DevolveType, 15, EvolveType, 17); }
void HouseCheckEvolutions17(void *c) { LocalEvolve(c, 1, DevolveType, 16, EvolveType, 18); }
void HouseCheckEvolutions18(void *c) { LocalEvolve(c, 1, DevolveType, 17, EvolveType, 19); }
void HouseCheckEvolutions19(void *c) { LocalEvolve(c, 1, DevolveType, 18, Evolve2x2, 0); }
void HouseCheckEvolutions20(void *c) { LocalEvolve(c, 0, DevolveSplit2x2, 0, EvolveType, 21); }
void HouseCheckEvolutions21(void *c) { LocalEvolve(c, 0, DevolveType, 20, EvolveType, 22); }
void HouseCheckEvolutions22(void *c) { LocalEvolve(c, 0, DevolveType, 21, EvolveType, 23); }
void HouseCheckEvolutions23(void *c) { LocalEvolve(c, 0, DevolveType, 22, Evolve3x3, 0); }
void HouseCheckEvolutions24(void *c) { LocalEvolve(c, 0, DevolveShrink3x3, 0, EvolveType, 25); }
void HouseCheckEvolutions25(void *c) { LocalEvolve(c, 0, DevolveType, 24, EvolveType, 26); }
void HouseCheckEvolutions26(void *c) { LocalEvolve(c, 0, DevolveType, 25, EvolveType, 27); }
void HouseCheckEvolutions27(void *c) { LocalEvolve(c, 0, DevolveType, 26, Evolve4x4, 0); }
void HouseCheckEvolutions28(void *c) { LocalEvolve(c, 0, DevolveShrink4x4, 0, EvolveType, 29); }

/* Top level: no next-level re-check; both outcomes select type 28. */
void HouseCheckEvolutions29(void *context)
{
    HouseEvolveContext *c = context;
    if (c->refreshImage(c->user) != 0) return;
    if (Evaluate(c, 0) != -1) {
        Record(c, *c->houseId)[DevolveDelay] = 0;
        if (*c->status != 0) c->changeType(c->user, *c->houseId, HouseModestEstate);
        return;
    }
    if (DevolveDue(c)) c->changeType(c->user, *c->houseId, HouseModestEstate);
}

void (*const houseEvolveByType[30])(void *context) = {
    NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
    HouseCheckEvolutions10, HouseCheckEvolutions11, HouseCheckEvolutions12,
    HouseCheckEvolutions13, HouseCheckEvolutions14, HouseCheckEvolutions15,
    HouseCheckEvolutions16, HouseCheckEvolutions17, HouseCheckEvolutions18,
    HouseCheckEvolutions19, HouseCheckEvolutions20, HouseCheckEvolutions21,
    HouseCheckEvolutions22, HouseCheckEvolutions23, HouseCheckEvolutions24,
    HouseCheckEvolutions25, HouseCheckEvolutions26, HouseCheckEvolutions27,
    HouseCheckEvolutions28, HouseCheckEvolutions29};
