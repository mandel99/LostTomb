#include "walker/RouteToDestinationLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
_Static_assert(sizeof(WalkerQueryRecord)==0x184 && offsetof(WalkerQueryRecord,slotLinkId)==0x3a && offsetof(WalkerQueryRecord,isBoat)==0x76 && offsetof(WalkerQueryRecord,reserved140)==0x140,"walker offsets");
static int32_t LoadDirection(const WalkerQueryRecord *w) {
    const uint8_t *p=w->reserved140;
    return (int32_t)((uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24));
}
static uint32_t Reachable(const RouteDestinationLive *c,const WalkerQueryRecord *w,DestinationReach f) {
    return f(c->user,w->x,w->y,w->destinationX,w->destinationY);
}
static int32_t LandPath(const RouteDestinationLive *c,const WalkerQueryRecord *w,int32_t slot,int32_t directions) {
    return c->landPath(c->user,directions,slot,w->x,w->y,w->destinationX,w->destinationY);
}
void WalkerRouteToDestinationLive(const RouteDestinationLive *c,int32_t id) {
    WalkerQueryRecord *w=&c->walkers[id];
    w->slotLinkId=0;w->routeProgress=0;w->routeLength=0;
    int32_t slot=id;
    if(!WalkerRouteGetFirstAvailable(c->walkers,id,c->routeOwners,&slot))return;
    int32_t length;
    if(w->isBoat) {
        if(*c->suppressFlood==1)c->waterEight(c->user,*c->floodX,*c->floodY);
        else if(w->isBoat==2)c->waterEight(c->user,w->x,w->y);
        else WaterRoutingBuildDistance(c->water,w->x,w->y);
        if(w->isBoat==2) length=c->waterPath(c->user,slot,w->x,w->y,w->destinationX,w->destinationY,1);
        else {
            length=0;
            if(w->type==Warship && (w->actionState==WarshipActionMovingToAttack || w->transportOrder15c==9))
                length=c->directionalPath(c->user,slot,w->x,w->y,w->destinationX,w->destinationY,LoadDirection(w));
            if(!length)length=c->waterPath(c->user,slot,w->x,w->y,w->destinationX,w->destinationY,0);
        }
    } else {
        uint32_t found=0; int four=0;
        switch(w->terrainUsage) {
        case TerrainUsageAttack: found=MapRoutingWeightedDistances(c->animal,w->x,w->y,w->destinationX,w->destinationY,0,100000);if(!found)found=Reachable(c,w,c->citizen);break;
        case TerrainUsageWalls: four=1;found=Reachable(c,w,c->secondaryRoad);break;
        case TerrainUsageAnimal: found=MapRoutingAnimalCanTravel(c->animal,w->x,w->y,w->destinationX,w->destinationY);break;
        case TerrainUsagePreferRoads: found=Reachable(c,w,c->landRoad);if(found)four=1;else found=Reachable(c,w,c->landExtendedExcludeThree);break;
        case TerrainUsageOpenTerrain: found=Reachable(c,w,c->landOpenTerrain);if(!found)found=Reachable(c,w,c->landExtended);break;
        case TerrainUsageRoads: four=1;found=Reachable(c,w,c->landRoad);break;
        case TerrainUsageAny: found=Reachable(c,w,c->landExtended);break;
        case TerrainUsageLegion: found=LegionCitizenRouteNoFerry(c->legion,w->x,w->y,w->destinationX,w->destinationY);break;
        case TerrainUsageSoldier: found=Reachable(c,w,c->landCostSix);break;
        case TerrainUsageRoadsOrSite: found=Reachable(c,w,c->landRoadOrFive);if(found)four=1;else found=Reachable(c,w,c->landExcludeThree);break;
        case TerrainUsageUnrestricted: found=Reachable(c,w,c->unrestricted);break;
        default:return;
        }
        if(!found)return;
        length=four?LandPath(c,w,slot,4):0;
        /* Native signed JG for 4-direction length, but nonzero test for final 8-direction length. */
        if(length<=0)length=LandPath(c,w,slot,8);
    }
    if(length) {w->slotLinkId=(int16_t)slot;w->routeLength=(int16_t)length;c->routeOwners[slot]=(int16_t)id;}
}
