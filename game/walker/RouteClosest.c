#include "walker/RouteClosest.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerTypeIds.h"
#include <string.h>
#include "walker/TerrainUsageIds.h"
_Static_assert(offsetof(WalkerRecord,slotLinkId)==0x3a &&
    offsetof(WalkerRecord,terrainUsage)==0x72 &&
    offsetof(WalkerRecord,isBoat)==0x76,"native route layout");
/* 0x004B28F0 */
int32_t WalkerRouteToClosest(const ClosestRouteContext *c,int32_t walker,const int32_t *targets,int32_t count)
{
    WalkerRecord *w=&c->walkers[walker];
    int32_t slot,choice=0,length=0;
    int eight=1;
    w->slotLinkId=0; w->routeProgress=0; w->routeLength=0;
    if(!WalkerRouteGetFirstAvailable(c->walkers,walker,c->routeOwners,&slot)) return 0;
    if(w->isBoat) {
        if(*c->suppressFlood==1) c->buildWaterDistances(c->userData,*c->riverX,*c->riverY);
        else if(w->isBoat==2) c->buildWaterDistances(c->userData,w->x,w->y);
        else (void)WaterRoutingBuildDistance(c->water,w->x,w->y);
        if(w->isBoat==2) length=c->buildWater(c->userData,slot,w->x,w->y,w->destinationX,w->destinationY,1);
        else {
            if(w->type==Warship && (w->actionState==WarshipActionMovingToAttack || w->shipOrder==9)) {
                const uint32_t payload=(uint32_t)w->fastRunTileLimit;
                length=c->buildSpecialShip(c->userData,slot,w->x,w->y,w->destinationX,w->destinationY,payload);
            }
            if(!length) length=c->buildWater(c->userData,slot,w->x,w->y,w->destinationX,w->destinationY,0);
        }
        choice=length;
    } else {
        switch(w->terrainUsage) {
        case TerrainUsageAttack:
            choice=c->findAttackTarget(c->userData,w->x,w->y,targets,count,0,100000);
            if(!choice) choice=c->findCitizenFallback(c->userData,w->x,w->y,targets,count);
            break;
        case TerrainUsageWalls: eight=0; choice=c->findWallTarget(c->userData,w->x,w->y,targets,count); break;
        case TerrainUsageAny: case TerrainUsageAnimal: choice=MapRoutingCitizenFindFirstOfAny(c->citizen,w->x,w->y,targets,count); break;
        case TerrainUsageRoads: case TerrainUsagePreferRoads: {
            uint8_t mode=w->terrainUsage;
            eight=0; choice=c->findRoad(c->userData,w->x,w->y,targets,count);
            if(!choice && mode==TerrainUsagePreferRoads) { eight=1; choice=c->findLandFallback(c->userData,w->x,w->y,targets,count); }
            break;
        }
        case TerrainUsageLegion: choice=c->findLegionTarget(c->userData,w->x,w->y,targets,count); break;
        case TerrainUsageSoldier: choice=c->findSoldierTarget(c->userData,w->x,w->y,targets,count); break;
        default: return 0;
        }
        if(!choice) return 0;
        int32_t relative=(int32_t)((uint32_t)targets[choice-1]-(uint32_t)*c->gridOrigin);
        w->destinationX=(int16_t)(relative%228);
        w->destinationY=(int16_t)(relative/228);
        if(!eight) length=c->buildLand(c->userData,4,slot,w->x,w->y,w->destinationX,w->destinationY);
        if(eight || length<=0) length=c->buildLand(c->userData,8,slot,w->x,w->y,w->destinationX,w->destinationY);
    }
    /* A target can be selected even when the path cannot be constructed. */
    if(length!=0) {
        WalkerDetachSlotLink(c->walkers,c->routeOwners,walker);
        w->slotLinkId=(int16_t)slot;
        w->routeLength=(int16_t)length;
        c->routeOwners[slot]=(int16_t)walker;
    }
    return choice;
}
int32_t WalkerRouteToClosestCallback(void *c,int32_t walker,const int32_t *targets,int32_t count)
{ return WalkerRouteToClosest(c,walker,targets,count); }
