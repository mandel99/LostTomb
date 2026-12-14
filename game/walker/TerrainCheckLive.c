#include "walker/TerrainCheckLive.h"
#include "walker/WalkerActionIds.h"
#include "walker/WalkerMotionIds.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>
#include "walker/TerrainUsageIds.h"
#include "walker/WalkerStateIds.h"
_Static_assert(sizeof(WalkerRecord)==0x184,"walker stride");
/* Native switch byte maps at 4B3B70 and 4B3BF0; jump targets checked in EXE. */
static const uint8_t ferryKind[108]={0,0,0,1,2,2,2,2,1,2,1,1,1,2,1,1,1,1,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,1,2,2,1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1,2,1,2,2,2,1,1,1,2,2,2,1,2,2,2,2,1,2,2,2,0,2,2,2,2,2,2,2,2,2,2,1,2,2,1};
static const uint8_t fallbackKind[102]={0,4,4,4,4,0,4,1,1,1,4,0,0,0,0,0,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,0,2,4,4,1,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,3,4,0,4,4,4,0,0,0,4,4,4,0,4,4,4,4,0,4,4,4,4,4,4,4,4,4,4,4,4,4,4,0};
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void Relocate(const TerrainCheckLive*c,int32_t id){
    WalkerRecord*w=c->walkers+id;int32_t x=w->x,y=w->y;
    c->nearest(c->user,&x,&y);c->detachTile(c->user,id);
    w->x=(int16_t)x;w->y=(int16_t)y;w->gridOffset=Add(Add(*c->mapOrigin,(int32_t)((uint32_t)y*228u)),x);w->progressOnTile=15;
    c->attachTile(c->user,id);
}
void WalkerCheckNextTerrainLive(const TerrainCheckLive*c,int32_t id){
    WalkerRecord*w=c->walkers+id;int8_t dir=(int8_t)w->direction;
    if(dir>=8||w->terrainUsage==TerrainUsageUnrestricted)return;
    int32_t tile=Add(c->directionOffsets[dir],w->gridOffset),bid=c->buildingIds[tile];uint32_t terrain=c->terrain[tile],masked=terrain&(TerrainMaskNotClear&~(uint32_t)(TerrainFlagGarden|TerrainFlagRubble));
    if(w->isBoat){if(!(masked&TerrainFlagWater)||c->boatRoutes[tile]<0)w->direction=WalkerDirectionReroute;return;}
    uint8_t usage=w->terrainUsage;
    if(usage==TerrainUsageAttack){int8_t v=c->militaryRoutes[tile];if(v<0)w->direction=WalkerDirectionReroute;else if(v!=0&&v!=5&&!(v==2&&(terrain&TerrainFlagAccessRamp))){w->attackDirection=(uint8_t)dir;w->direction=11;if(!(*c->tick&3))c->heat(c->user,tile,(v==1||v==2)?10:v==3?200:400);}return;}
    if(usage==TerrainUsageWalls){if(c->restrictedRoutes[tile]<0)w->direction=WalkerDirectionReroute;return;}
    int8_t land=c->landRoutes[tile];if(usage==TerrainUsageOpenTerrain){if(land==-1&&!(terrain&TerrainMaskWaterFloodplain))w->direction=WalkerDirectionReroute;return;}
    if((land==1||land==3)&&(w->type==WalkerNone||(w->type>Homeless&&w->type!=FuneralWalker))){Relocate(c,id);c->detachSlot(c->user,id);w->direction=WalkerDirectionReroute;}
    const BuildingRecord*b=c->buildings+bid;
    if(masked&(TerrainFlagRoad|TerrainFlagAccessRamp|TerrainFlagMonumentFloor)){if(*c->mode&&(masked&TerrainFlagBuilding)){switch(b->buildingType){case MudGatehouse:case BrickGatehouse:case Gatehouse:case MudGatehouseUp:case BrickGatehouseUp:case GatehouseUp:case Roadblock:w->direction=WalkerDirectionReroute;break;default:break;}}return;}
    if(masked&(TerrainFlagWall|TerrainFlagGatehouse)){w->direction=WalkerDirectionReroute;return;}
    if(!(masked&TerrainFlagBuilding)){if((masked&TerrainFlagWater)||(masked&TerrainFlagRubble))w->direction=WalkerDirectionReroute;return;}
    if(c->terrain[tile]&TerrainFlagMonumentSite)return;
    int16_t type=b->buildingType;if(type==TriumphalArch||(type==FortGround&&w->terrainUsage!=TerrainUsageAny)||(type==Pyramid&&w->terrainUsage==TerrainUsageRoadsOrSite)||type==FestivalSquare)return;
    if(type!=FerryLanding||*c->mode){w->direction=WalkerDirectionReroute;return;}
    uint8_t wt=w->type;if(wt==WalkerNone||wt>TombArtisan){w->direction=WalkerDirectionReroute;return;}uint8_t branch=ferryKind[wt-1];if(branch==0)return;if(branch==2){w->direction=WalkerDirectionReroute;return;}
    int32_t opposite=b->linkedFerryBuildingId;uint8_t q=b->ferryQueueId;int32_t result=c->findFerry(c->user,id,bid);
    if(result==1){int32_t full=c->queueFull(c->user,q);
        if(!full&&b->numWorkers>0&&c->buildings[opposite].numWorkers>0){if(w->actionState==WalkerActionWaitingForFerry)return;c->queuePush(c->user,q,&id);w=c->walkers+id;w->actionStateBeforeWait=w->actionState;w->actionState=WalkerActionWaitingForFerry;c->detachSlot(c->user,id);c->walkers[b->walkerId].waitTicks=0;return;}
        c->detachSlot(c->user,id);Relocate(c,id);wt=w->type;if(wt>=4&&wt<=Zookeeper){switch(fallbackKind[wt-4]){case 0:w->actionState=8;break;case 1:w->state=WalkerStateDead;break;case 2:w->actionState=9;break;case 3:w->actionState=14;break;default:break;}}return;
    }
    if(result!=2){w->direction=WalkerDirectionReroute;return;}
    for(int i=0;i<3;i++){c->routeStep(c->user,id);w->previousDirection=w->direction;w->routeProgress=(int16_t)((uint16_t)w->routeProgress+1u);c->moveNext(c->user,id);if((int8_t)w->direction>=8)return;}
}
