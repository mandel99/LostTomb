#include "simulation/FloodTileLive.h"
#include "map/TerrainFlags.h"
#include "map/TileAdjacency.h"
#include "ui/CityUndoLive.h"
#include "building/BuildingStateIds.h"
#include <stddef.h>
#include "walker/WalkerTypeIds.h"
#include "scenario/PlayerRecord.h"

_Static_assert(sizeof(BuildingRecord)==0x108,"building stride");
_Static_assert(offsetof(BuildingRecord,demolitionMarked)==0xbf,"flood marker");
_Static_assert(sizeof(WalkerRecord)==0x184,"walker stride");
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(offsetof(FloodTile,gridOffset)==8 && offsetof(FloodTile,isFloodplain)==0x18,"native tile layout");
_Static_assert(offsetof(FloodList,depth)==8,"native list depth");
#endif

/* Read coordinates anew before each native owner call. */
#define RECT(t,r) (t)->x-(r),(t)->y-(r),(t)->x+(r),(t)->y+(r)
static void RefreshRoutes(FloodTileLiveContext *c,const FloodTile *t)
{
    SceneRouting *r=c->routing;
    const SavedGameGeometry *g=r->geometry;
    MapRoutingUpdateWaterRect(r,RECT(t,1));
    MapRoutingUpdateCitizenRect(r,RECT(t,1),0);
    g=r->geometry;
    MapRoutingUpdateLandNoncitizenRect(r,RECT(t,1));
}
static int32_t FarmOrigin(const FloodTileLiveContext *c,const BuildingRecord *b)
{
    return *c->mapOrigin+b->x+228*b->y;
}
static int ExemptBuilding(int16_t type)
{
    switch(type) {
    case BurningRuin: case NativeHut: case NativeMeeting: case NativeCrops: case ArchitectPost: case WaterLift: case Roadblock: return 1;
    default: return 0;
    }
}
static int StrandedType(uint8_t type)
{
    switch(type) { /* byte dispatch table at 0x004BE054 */
    case TradeShip: case FishingBoat: case Transport: case Warship: case EgyptianWarship: case EgyptianTransport: return 1;
    default: return 0;
    }
}
static int32_t DryDirection(const uint32_t *a)
{
    int32_t best=0,bestStart=-1,start=-1,len=0;
    for(int32_t i=0;i<16;++i) {
        if(a[i&7]!=0) {
            if(start<0) start=i;
            ++len;
            if(i!=15) continue;
        }
        /* Native resets the run ONLY when it establishes a new record. */
        if(len>best) { best=len; bestStart=start; start=-1; len=0; }
    }
    return (best/2+bestStart)&7;
}
static int16_t Add16(int16_t a,int32_t b)
{
    return (int16_t)(uint16_t)((uint32_t)(uint16_t)a+(uint32_t)b);
}
static void MoveStranded(FloodTileLiveContext *c,int32_t offset)
{
    /* 0x004BE0A8: direction switch, grid stride 228. */
    static const int8_t dx[8]={0,1,1,1,0,-1,-1,-1};
    static const int8_t dy[8]={-1,-1,0,1,1,1,0,-1};
    int32_t id=c->chain->gridHeads[offset];
    WalkerRecord *w=c->chain->walkers;
    while(w[id].nextWalkerIdOnSameTile!=id && id!=0) {
        WalkerRecord *p=&w[id];
        if(StrandedType(p->type)) {
            *c->adjacentTile=(uint32_t)offset;
            MapAdjacentTerrainAny(c->adjacentFlags,c->terrain,offset,TerrainFlagWater);
            int32_t d=DryDirection(c->adjacentFlags);
            WalkerDetachFromTile(c->chain,id);
            p->crossCountryX=Add16(p->crossCountryX,32*dx[d]);
            p->x=Add16(p->x,2*dx[d]);
            p->crossCountryY=Add16(p->crossCountryY,32*dy[d]);
            p->y=Add16(p->y,2*dy[d]);
            p->gridOffset=(int32_t)((uint32_t)p->gridOffset+(uint32_t)(2*(dx[d]+228*dy[d])));
            WalkerAttachToTile(c->chain,id);
        }
        /* Deliberately read next AFTER detach/attach, just as native does. */
        id=p->nextWalkerIdOnSameTile;
    }
}
void FloodTileUpdateLive(FloodTileLiveContext *c,
    const FloodTile *t,uint8_t flooded)
{
    const int32_t offset=t->gridOffset;
    uint32_t terrain;
    int32_t id;
    if(flooded!=0) {
        terrain=c->terrain[offset];
        c->nativeTileByte[offset]=0;
        terrain=(terrain&~(uint32_t)TerrainFlagRubble)|TerrainFlagWater;
        c->terrain[offset]=terrain;
        uint8_t fertility=0;
        if(t->isFloodplain!=0)
            fertility=c->fertilityX87(c->numericUser,t->list->depth,
                0.03333333333333333,99.0); /* 0x0056F528, 0x0056F660 */
        id=c->buildingIds[offset];
        c->fertility[offset]=fertility;
        uint32_t masked=terrain&TerrainMaskNotClear;
        if(masked&TerrainFlagRoad) c->terrain[offset]=(terrain&~TerrainFlagRoad)|TerrainFlagSubmergedRoad;
        RefreshRoutes(c,t);
        MapRefreshFloodplain(c->surface,RECT(t,1));
        MapRefreshWater(c->surface,RECT(t,2),0);
        MapRefreshRoadRegion(c->surface,RECT(t,2));
        MapRefreshChannelRegion(c->surface,RECT(t,2),0);
        if((masked&TerrainFlagBuilding)!=0 && id!=0) {
            BuildingRecord *b=&c->buildings[id];
            if(!ExemptBuilding(b->buildingType) && b->state!=BuildingStateDeletedByPlayer) {
                if((uint8_t)BuildingIsFarm(c->buildings,id)==0) {
                    b->state=BuildingStateDeletedByPlayer; b->demolitionMarked=1;
                } else {
                    CityRecord *p=&c->players[*c->currentPlayer];
                    if(p->osirisFloodDestroysFarms!=0) { p->osirisFloodDestroysFarms=2; b->state=BuildingStateDeletedByPlayer; }
                    else {
                        int32_t start=FarmOrigin(c,b);
                        int full=1;
                        for(int32_t y=0;y<3 && full;++y) {
                            for(int32_t x=0;x<3;++x) {
                                int32_t i=start+228*y+x;
                                uint32_t a=c->terrain[i];
                                if(a&TerrainFlagBuilding) { c->footprint[i]=0; c->terrain[i]=a&~TerrainFlagBuilding; }
                                else full=0; /* finish current row; stop before next */
                            }
                        }
                        b->farmProgress=0; b->numWorkers=0;
                        b->assignedWalkerCount=0; b->farmLaborDays=0;
                        MapRefreshFloodplain(c->surface,RECT(t,2));
                        MapRefreshWater(c->surface,RECT(t,2),0);
                    }
                }
            }
        }
        int32_t walker=c->chain->gridHeads[offset];
        WalkerRecord *w=c->chain->walkers;
        while(walker!=0 && w[walker].nextWalkerIdOnSameTile!=walker) {
            if(w[walker].type!=StandardBearer && w[walker].type!=Schoolchild)
                WalkerSetStateDead(w,walker);
            walker=w[walker].nextWalkerIdOnSameTile;
        }
        return;
    }
    id=c->buildingIds[offset];
    terrain=c->terrain[offset];
    if(terrain&TerrainFlagWater) {
        terrain &= ~(uint32_t)(TerrainFlagWater|TerrainFlagDeepWater);
        c->terrain[offset]=terrain;
        if(terrain&TerrainFlagSubmergedRoad) c->terrain[offset]=(terrain&~TerrainFlagSubmergedRoad)|TerrainFlagRoad;
        MapUpdateChannelImages(c->surface,RECT(t,3));
        RefreshRoutes(c,t);
        MapRefreshFloodplain(c->surface,RECT(t,2));
        MapRefreshWater(c->surface,RECT(t,2),0);
        MapRefreshRoadRegion(c->surface,RECT(t,3));
        MapRefreshChannelRegion(c->surface,RECT(t,3),0);
        MoveStranded(c,offset);
    } else {
        MapRefreshFloodplain(c->surface,t->x,t->y,t->x+1,t->y+1);
        MapRefreshWater(c->surface,RECT(t,1),0);
        MapRefreshRoadRegion(c->surface,RECT(t,2));
        MapRefreshChannelRegion(c->surface,RECT(t,2),0);
    }
    if((uint8_t)BuildingIsFarm(c->buildings,id)!=0 &&
       (uint8_t)BuildingRegionHasWater(c->occupancy,id)==0) {
        int32_t start=FarmOrigin(c,&c->buildings[id]);
        for(int32_t y=0;y<3;++y) {
            int32_t i=start+y*228;
            c->footprint[i]=2; c->footprint[i+1]=2; c->footprint[i+2]=2;
            for(int32_t x=0;x<3;++x) c->terrain[i+x]|=TerrainFlagBuilding;
        }
        CityUndoPlaceFarm(c->farmDraw,id,0);
    }
}
#undef RECT
