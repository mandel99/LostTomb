#include "walker/WalkerMotionIds.h"
#include "monuments/BaseProgress.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerActionIds.h"
#include "core/X87Numeric.h"
#include "walker/WalkerStateIds.h"

_Static_assert(offsetof(BuildingRecord,abuSimbelStage)==0x54 &&
    offsetof(BuildingRecord,royalTombProgress)==0x60 &&
    offsetof(BuildingRecord,royalTombStock)==0x98,
    "native monument stage overlays");

static uint8_t MonumentWorkerActive(BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId,
    uint8_t masonAction1, uint8_t masonAction2,
    uint8_t masonAction3, int32_t adjustToMain)
{
    int32_t walkerId;
    uint8_t action;
    uint8_t type;
    if (adjustToMain && buildings[buildingId].monumentStage > 2)
        buildingId -= buildings[buildingId].subtype;
    walkerId = buildings[buildingId].monumentWorkerId;
    if (walkerId == 0) return 0;
    if (walkers[walkerId].state == WalkerStateUnused) {
        buildings[buildingId].monumentWorkerId = 0;
        return 0;
    }
    action = walkers[walkerId].actionState;
    if (action == WalkerActionOnFerry || action == WalkerActionWaitingForFerry)
        action = walkers[walkerId].actionStateBeforeWait;
    type = walkers[walkerId].type;
    if (type == Carpenter) return action == CarpenterActionGoingToSite || action == CarpenterActionWorking;
    if (type == StoneMason) return action == StonemasonActionGoingToSite || action == StonemasonActionWorking || action == StonemasonActionWaiting;
    if (type == Laborer)
        return action == LaborerActionGoingToStorage || action == LaborerActionAtStorage ||
            action == masonAction1 ||
            (masonAction2 != 0u && action == masonAction2) ||
            (masonAction3 != 0u && action == masonAction3);
    buildings[buildingId].monumentWorkerId = 0;
    return 0;
}

/* Complete logical-byte C translation of Pharaoh.exe 0x0040EC20. */
uint8_t LibraryMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId)
{
    return MonumentWorkerActive(
        buildings, walkers, buildingId, 31u, 32u, 33u, 1);
}

/* Complete logical-byte C translation of Pharaoh.exe 0x00417590. */
uint8_t CaesareumMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId)
{
    return MonumentWorkerActive(
        buildings, walkers, buildingId, 34u, 0u, 0u, 0);
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x004E6B20. */
uint8_t LighthouseMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId)
{
    return MonumentWorkerActive(
        buildings, walkers, buildingId, 35u, 0u, 0u, 0);
}

/* Complete logical-byte zero-callee C translation of Pharaoh.exe 0x00401B40.
   Abu Simbel always asks its main building; only a carpenter or a
   stonemason counts, and a laborer clears the assignment. */
uint8_t AbuSimbelMonumentWorkerActive(
    BuildingRecord *buildings,
    const WalkerRecord *walkers, int32_t buildingId)
{
    buildingId -= buildings[buildingId].subtype;
    const int32_t walkerId = buildings[buildingId].monumentWorkerId;
    if (walkerId == 0) return 0;
    if (walkers[walkerId].state == WalkerStateUnused) {
        buildings[buildingId].monumentWorkerId = 0;
        return 0;
    }
    uint8_t action = walkers[walkerId].actionState;
    if (action == WalkerActionOnFerry || action == WalkerActionWaitingForFerry)
        action = walkers[walkerId].actionStateBeforeWait;
    const uint8_t type = walkers[walkerId].type;
    if (type == Carpenter) return action == CarpenterActionGoingToSite || action == CarpenterActionWorking;
    if (type == StoneMason) return action == StonemasonActionGoingToSite || action == StonemasonActionWorking;
    buildings[buildingId].monumentWorkerId = 0;
    return 0;
}

typedef uint8_t (*WorkerPredicate)(BuildingRecord *,
    const WalkerRecord *,int32_t);

/* Native immutable vtable slot24h targets are established in Ghidra:
 * library40EC20, caesareum417590, lighthouse4E6B20. Direct typed calls keep
 * their real worker algorithms; no token interpreter or callback stub. */
static int CountWorker(BaseMonumentProgress *c,int32_t root,
    WorkerPredicate active,uint32_t *q,uint32_t *q10,uint32_t *u,uint32_t *o)
{
    if (active(c->buildings,c->walkers,root)) {
        const int32_t worker=c->buildings[root].monumentWorkerId;
        const WalkerRecord *w;
        if (!worker) return 0;
        w=&c->walkers[worker];
        if (w->type==Carpenter) *o=1;
        else if (w->type==StoneMason) {*q=1;if (w->actionState==StonemasonActionWaiting) *q10=1;}
        else if (w->type==Laborer) *u=1;
    }
    return 1;
}

static uint32_t PositiveCost(uint32_t value)
{
    return (value&0x80000000u)?0u:value;
}

/* Complete prior MonumentBaseQueries C reuse, native0040D940. */
int32_t LibraryProgress(BaseMonumentProgress *c,
    int32_t building,int32_t output[14])
{
    const int32_t root=building-c->buildings[building].subtype;
    const uint32_t stage=(uint32_t)c->buildings[root].monumentStage;
    const uint32_t percent=stage==21?100u:(uint32_t)X87ScaledProgress(
        (int32_t)stage,&libraryProgressStep);
    uint32_t cost=14400,q=0,q10=0,u=0,o=0;
    if (!CountWorker(c,root,LibraryMonumentWorkerActive,&q,&q10,&u,&o)) return 0;
    if ((int32_t)stage>3) cost=PositiveCost((36u-(stage-3u)*c->parts)*400u);
    if (output) {
        uint32_t *out=(uint32_t *)output;
        out[11]=cost;out[8]=q10;out[9]=u;out[7]=q;
        out[0]=stage;out[10]=o;out[12]=percent;out[13]=14400;
    }
    return (int32_t)percent;
}

/* Complete prior MonumentBaseQueries C reuse, native00417050. */
int32_t CaesareumProgress(BaseMonumentProgress *c,
    int32_t building,int32_t output[8])
{
    const int32_t root=building-c->buildings[building].subtype;
    const uint32_t stage=(uint32_t)c->buildings[root].monumentStage;
    const uint32_t percent=stage==19?100u:stage*5u+5u;
    const uint32_t cost=PositiveCost((38u-c->parts*stage)*400u);
    uint32_t q=0,q10=0,u=0,o=0;
    if (!CountWorker(c,root,CaesareumMonumentWorkerActive,&q,&q10,&u,&o)) return 0;
    if (output) {
        uint32_t *out=(uint32_t *)output;
        out[0]=stage;out[2]=q10;out[3]=u;out[5]=cost;
        out[1]=q;out[4]=o;out[6]=percent;out[7]=15200;
    }
    return (int32_t)percent;
}

/* Complete prior MonumentBaseQueries C reuse, native004E6710. */
int32_t LighthouseProgress(BaseMonumentProgress *c,
    int32_t building,int32_t output[8])
{
    const int32_t root=building-c->buildings[building].subtype;
    const uint32_t stage=(uint32_t)c->buildings[root].monumentStage;
    const uint32_t percent=stage==9?100u:(stage*5u+5u)*2u;
    const uint32_t cost=PositiveCost((9u-stage)*c->parts*400u);
    uint32_t q=0,q10=0,u=0,o=0;
    if (!CountWorker(c,root,LighthouseMonumentWorkerActive,&q,&q10,&u,&o)) return 0;
    if (output) {
        uint32_t *out=(uint32_t *)output;
        out[0]=stage;out[1]=q;out[2]=q10;out[3]=u;
        out[4]=o;out[5]=cost;out[6]=percent;out[7]=c->parts*3600u;
    }
    return (int32_t)percent;
}

/* Complete prior CampaignScoreNumeric C reuse, native00401540. */
int32_t AbuSimbelProgress(const BuildingRecord *buildings,
    int32_t building,int32_t output[4])
{
    const int32_t root=building-buildings[building].subtype;
    const int32_t stage=buildings[root].abuSimbelStage;
    const int32_t percent=stage==56?100:X87ScaledProgress(
        stage,&abuSimbelProgressStep);
    if (output) {output[0]=stage;output[3]=percent;}
    return percent;
}

/* Complete prior MonumentProgress C leaf, native005477E0, logical AL. */
uint8_t RoyalTombWorkerActive(BuildingRecord *buildings,
    const WalkerRecord *walkers,int32_t building)
{
    BuildingRecord *b=&buildings[building];
    const WalkerRecord *w;
    uint32_t state;
    if (!b->monumentWorkerId) return 0;
    w=&walkers[b->monumentWorkerId];
    if (!w->state) {b->monumentWorkerId=0;return 0;}
    state=w->actionState;
    if (state==WalkerActionOnFerry || state==WalkerActionWaitingForFerry) state=w->actionStateBeforeWait;
    if (w->type==StoneMason) return state==StonemasonActionGoingToSite || state==StonemasonActionWorking;
    if (w->type==TombArtisan) return state==TombArtisanActionGoingToTomb || state==TombArtisanActionWorking;
    b->monumentWorkerId=0;
    return 0;
}

/* Complete prior MonumentProgress C reuse, native00546790. */
int32_t RoyalTombProgress(BaseMonumentProgress *c,
    int32_t building,int32_t count,int32_t output[7])
{
    const int32_t root=building-c->buildings[building].subtype;
    const uint32_t end=(uint32_t)root+(uint32_t)count;
    uint32_t sum=0,q=0,u=0,l=0;
    int32_t percent;
    if (root<(int32_t)end)
        for (uint32_t id=(uint32_t)root;id!=end;++id)
            sum+=(uint32_t)c->buildings[id].royalTombProgress;
    percent=X87TombPercent((int32_t)sum,count);
    for (int32_t i=0;i<count;++i) {
        /* Possible native bug: the worker predicate repeatedly uses ROOT,
         * while the counter advances through individual parts. Keep it. */
        if (RoyalTombWorkerActive(c->buildings,c->walkers,root)) {
            const int32_t worker=c->buildings[root+i].monumentWorkerId;
            uint8_t type;
            if (!worker) break;
            type=c->walkers[worker].type;
            if (type==StoneMason) ++q;else if (type==Laborer) ++u;else if (type==TombArtisan) ++l;
        }
    }
    if (output) {
        output[5]=percent;output[1]=(int32_t)q;output[2]=(int32_t)u;
        output[4]=(int32_t)l;output[6]=c->buildings[root].royalTombStock;
    }
    return percent;
}

#define TOMB_PROGRESS(name,count) \
int32_t name(BaseMonumentProgress *c,int32_t building,int32_t out[7]) \
{return RoyalTombProgress(c,building,count,out);}
TOMB_PROGRESS(SmallRoyalTombProgress,9)
TOMB_PROGRESS(MediumRoyalTombProgress,10)
TOMB_PROGRESS(LargeRoyalTombProgress,21)
TOMB_PROGRESS(GrandRoyalTombProgress,31)
