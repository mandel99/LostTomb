#include "walker/ServiceChoicesLive.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "map/ServiceVisit.h"
#include "runtime/NativeLeafQueries.h"
#include "monuments/RoyalTombQueries.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
static int Blocked(int16_t type, uint8_t walkerType) {
    return type==Gatehouse || type==GatehouseUp || (type==Roadblock && walkerType!=PlaguedCitizen) || type==FerryLanding;
}
uint32_t WalkerServiceChoicesLive(const ServiceChoicesContext *c,int32_t tile,uint32_t walker) {
    /* 005DC128: original direction offsets, confirmed in EXE. */
    static const int32_t offsets[4]={-228,1,228,-1};
    uint32_t terrain[4], count=0;
    int32_t visits[4],minimum=7;
    uint8_t type=c->walkers[walker].type;
    uint32_t *q=c->choices;
    q[7]=0; q[5]=0;
    terrain[2]=c->terrain[tile+228]; terrain[0]=c->terrain[tile-228];
    q[3]=0; q[1]=0;
    terrain[1]=c->terrain[tile+1]; q[4]=terrain[2]&(TerrainFlagRoad|TerrainFlagAccessRamp);
    terrain[3]=c->terrain[tile-1];
    q[0]=terrain[0]&(TerrainFlagRoad|TerrainFlagAccessRamp); q[2]=terrain[1]&(TerrainFlagRoad|TerrainFlagAccessRamp); q[6]=terrain[3]&(TerrainFlagRoad|TerrainFlagAccessRamp);
    for(int i=0;i<4;i++) {
        if ((terrain[i]&TerrainFlagBuilding) && Blocked(c->buildings[c->buildingIds[tile+offsets[i]]].buildingType,type)) q[i*2]=0;
        count+=(q[i*2]!=0);
    }
    if(count>=3) {
        int32_t service=c->serviceByType[type];
        for(int i=0;i<4;i++) if(q[i*2]) {
            visits[i]=MapServiceVisitGet(c->serviceGrid,service,tile+offsets[i]);
            if(visits[i]<=minimum) minimum=visits[i];
        }
        for(int i=0;i<4;i++) if(q[i*2] && visits[i]>minimum) {q[i*2]=0; --count;}
    }
    return count;
}
_Static_assert(offsetof(BuildingRecord,buildingType)==0x10,"building type");
_Static_assert(sizeof(BuildingRecord)==0x108,"building stride");
int32_t WalkerRobberTargetLive(const RobberTargetContext *c,int32_t walker) {
    /* 00492F9C dispatch table: zero entries are eligible resources. */
    static const uint8_t eligible[30]={1,0,0,0,0,0,0,1,0,1,0,0,1,0,1,0,1,1,1,1,0,0,1,1,1,1,0,1,0,1};
    int32_t any=0,x,y;
    *c->count=0;
    TextSelect(c->text,0x133,*c->warningEntry);
    for(int i=0;i<30;i++) if(eligible[i] && c->resourceAmounts[i+1]>0) {any=1;break;}
    for(int32_t id=1;id<=*c->highest;++id) {
        BuildingRecord *b=&c->buildings[id];
        if(!b->state) continue;
        int16_t type=b->buildingType;
        int32_t slot=*c->count;
        if(type==Mausoleum && (b->serialNumber==-1 || any)) {
            c->buildingTargets[slot]=id; MausoleumEntryTile(c->buildings,id,&x,&y);
        } else if(type==Pyramid && any) {
            c->buildingTargets[slot]=id; PyramidEntryRoadCoordinates(c->pyramid,id,&x,&y);
        } else if(b->subtype==0 && (b->serialNumber==-1 || any)) {
            switch(type) {
            case SmallRoyalTomb: c->buildingTargets[slot]=id; (void)SmallRoyalTombGetAccessTile(c->buildings,id,&x,&y); break;
            case MediumRoyalTomb: c->buildingTargets[slot]=id; (void)MediumRoyalTombGetAccessTile(c->buildings,id,&x,&y); break;
            case LargeRoyalTomb: c->buildingTargets[slot]=id; (void)LargeRoyalTombGetAccessTile(c->buildings,id,&x,&y); break;
            case GrandRoyalTomb: c->buildingTargets[slot]=id; (void)GrandRoyalTombGetAccessTile(c->buildings,id,&x,&y); break;
            default: continue;
            }
        } else continue;
        slot=*c->count;
        c->tiles[slot]=(int32_t)((uint32_t)*c->gridOrigin+(uint32_t)y*228u+(uint32_t)x);
        *c->count=(int32_t)((uint32_t)slot+1u);
    }
    if(*c->count) {
        int32_t i=WalkerRouteToClosest(c->route,walker,c->tiles,*c->count);
        if(i>0) return c->buildingTargets[i-1];
    }
    return 0;
}
