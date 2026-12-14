#include "walker/WalkerMotionIds.h"
#include "monuments/ProgressReports.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include <stddef.h>

/* Native004204A0: zeroes *count, then counts the 13 sun temple work spots
 * whose walker type is walkerType and whose spot holds a walker (the signed
 * WORD at spot+0x12). The host supplies either the walkerId fields or the
 * legacy twelve-WORD spot records (walker at [9]). */
__declspec(noinline) void SunTempleCountSpotWalkers(
    const ComplexProgressContext *c, int32_t walkerType, int32_t *count)
{
    *count = 0;
    for (int32_t index = 0; index < 13; ++index) {
        const int16_t *walkerId = c->referenceWalkerIds != NULL ?
            c->referenceWalkerIds[index] : &c->referenceTargets[index][9];
        if (*walkerId != 0 && c->referenceIds[index] == walkerType) ++*count;
    }
}

_Static_assert(sizeof(ComplexPartDefinition) == 52 &&
    offsetof(BuildingRecord, complexProgressFlags) == 0x64,
    "native complex definition/flags layout");

/* Reuse completed MonumentComplexQueries.c, with actual record state.
 * Port correction: rejected actions of known worker types must clear the
 * DWORD claim too. The earlier generic clean helper returned without clearing. */
static uint8_t ComplexWorker(BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t building, int mausoleum)
{
    BuildingRecord *b = &buildings[building];
    const WalkerRecord *w;
    uint32_t state;
    if (mausoleum && b->buildingType != Mausoleum) return 0;
    if (!b->monumentWorkerId) return 0;
    w = &walkers[b->monumentWorkerId];
    if (!w->state) goto clear;
    state = w->actionState;
    if (state == WalkerActionOnFerry || state == WalkerActionWaitingForFerry) state = w->actionStateBeforeWait;
    if (w->type == Carpenter && (state == CarpenterActionGoingToSite || state == CarpenterActionWorking)) return 1;
    if (w->type == StoneMason && (state == StonemasonActionGoingToSite || state == StonemasonActionWaiting || state == StonemasonActionWorking)) return 1;
    if (w->type == Laborer && (state == LaborerActionGoingToStorage || state == LaborerActionAtStorage ||
        (mausoleum ? (state >= LaborerActionHaulingToMausoleum && state <= LaborerActionWorkingMausoleum) :
                     (state >= LaborerActionHaulingToSunTemple && state <= LaborerActionWorkingSunTemple)))) return 1;
clear:
    b->monumentWorkerId = 0;
    return 0;
}

__declspec(noinline) uint8_t MausoleumMonumentWorkerActive(
    BuildingRecord *buildings, const WalkerRecord *walkers,
    int32_t building)
{
    return ComplexWorker(buildings, walkers, building, 1);
}

__declspec(noinline) uint8_t SunTempleMonumentWorkerActive(
    BuildingRecord *buildings, const WalkerRecord *walkers,
    int32_t building)
{
    return ComplexWorker(buildings, walkers, building, 0);
}

static int CountWorker(ComplexProgressContext *c, int32_t id,
    uint32_t *q, uint32_t *q10, uint32_t *u, uint32_t *o)
{
    const int32_t worker = c->buildings[id].monumentWorkerId;
    const WalkerRecord *w;
    if (!worker) return 0;
    w = &c->walkers[worker];
    if (w->type == Carpenter) ++*o;
    else if (w->type == StoneMason) { if (w->actionState == StonemasonActionWaiting) ++*q10; ++*q; }
    else if (w->type == Laborer) ++*u;
    return 1;
}

/* Native004DF040: output may be null; claim cleanup still occurs. */
int32_t MausoleumProgress(ComplexProgressContext *c,
    int32_t building, int32_t output[12])
{
    const int32_t root = building - c->buildings[building].subtype;
    const uint32_t flags = c->buildings[root].complexProgressFlags;
    uint32_t remaining = 0, phase = 1, missing = 0, empty = 0, tiles = 0;
    uint32_t cost = 0, q = 0, q10 = 0, u = 0, o = 0;
    int32_t percent;
    if (flags & 1u) {
        remaining = (flags & 0x10u) ? 3u : 4u;
        if (flags & 0x20u) --remaining;
        if (flags & 0x40u) --remaining;
        if (flags & 0x80u) --remaining;
    }
    for (int32_t i = 0; i < 116; ++i) {
        const int32_t id = root + i;
        BuildingRecord *b = &c->buildings[id];
        uint32_t kind, stage;
        if (MausoleumMonumentWorkerActive(c->buildings,c->walkers,id) &&
            !CountWorker(c,id,&q,&q10,&u,&o)) return 0;
        kind = (uint8_t)c->mausoleumParts[b->subtype].kind;
        stage = (uint32_t)b->monumentStage;
        if (kind <= 3) {
            uint32_t set = 0;
            for (uint32_t j = 0; j < 16; ++j) if (stage & (1u << j)) ++set;
            tiles += 16u - set; cost += (16u - set) * 400u;
            if (set) phase = 2;
        } else if ((kind >= 4 && kind <= 10) || kind == 12) {
            if (stage == 0) { ++missing; ++empty; }
            else if (stage == 1) ++empty;
        }
    }
    if (!missing && phase == 1) phase = 2;
    if (flags & 3u) phase = 3;
    percent = (int32_t)((288u - empty - tiles - missing) * 100u) / 288;
    if (output) {
        uint32_t *out = (uint32_t *)output;
        out[0]=phase;out[1]=missing;out[2]=tiles;out[3]=empty;
        out[4]=q;out[5]=q10;out[6]=u;out[7]=cost;
        out[8]=(uint32_t)percent;out[9]=0x6400;out[10]=o;out[11]=remaining;
    }
    return percent;
}

/* Native00542AD0: preserve native stage arithmetic and output order. */
int32_t SunTempleProgress(ComplexProgressContext *c,
    int32_t building, int32_t output[14])
{
    const int32_t root = building - c->buildings[building].subtype;
    const uint32_t flag = (c->buildings[root].complexProgressFlags >> 1) & 1u;
    uint32_t phase=1,missing=0,stages=0,cornerstones=0,wallParts=0,columnParts=0,special=0;
    uint32_t cost=0,q=0,q10=0,u=0,o=0;
    int32_t globalO=0,globalQ=0,percent;
    for (int32_t i=0;i<100;++i) {
        const int32_t id=root+i;
        BuildingRecord *b=&c->buildings[id];
        uint32_t stage;
        if (SunTempleMonumentWorkerActive(c->buildings,c->walkers,id) &&
            !CountWorker(c,id,&q,&q10,&u,&o)) return 0;
        stage=(uint32_t)b->monumentStage;
        switch (c->sunTempleParts[b->subtype].kind) {
        case 0:
            stages+=13u-stage;
            if (!stage) phase=flag+1u;
            else if (stage<=3) phase=2;
            else if (stage<=12) phase=3;
            else if (stage==13) phase=4;
            break;
        case 1:
            if (!stage) {++missing;++cornerstones;cost+=400u;}
            else if (stage==1) {++cornerstones;cost+=400u;} break;
        case 2:case 3:case 4:case 5:case 6:case 7:
            if (!stage) {++missing;++wallParts;cost+=400u;}
            else if (stage==1) {++wallParts;cost+=400u;} break;
        case 8:case 9:case 10:case 11:
            if (!stage) {++missing;++columnParts;} else if (stage==1) ++columnParts; break;
        case 12:
            if (stage<=3) {
                const uint32_t amount=stage<=1?3u:4u-stage;
                if (!stage) ++missing;
                special+=amount;cost+=amount*400u;
            } break;
        }
    }
    SunTempleCountSpotWalkers(c,Carpenter,&globalO);
    SunTempleCountSpotWalkers(c,StoneMason,&globalQ);
    percent=(int32_t)((213u-special-columnParts-wallParts-stages-missing)*100u)/213;
    if (output) {
        uint32_t *out=(uint32_t *)output;
        out[0]=phase;out[1]=missing;out[2]=stages;out[3]=cornerstones;out[4]=wallParts;
        out[5]=columnParts;out[6]=special;out[7]=(uint32_t)globalQ+q;out[8]=q10;
        out[9]=u;out[10]=(uint32_t)globalO+o;out[11]=cost;
        out[12]=(uint32_t)percent;out[13]=38000;
    }
    return percent;
}
