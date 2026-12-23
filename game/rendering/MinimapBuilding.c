#include "rendering/MinimapBuilding.h"
#include "rendering/OverlayIds.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "rendering/OverlayMetrics.h"
#include <string.h>
#include "commerce/ResourceIds.h"

static int32_t Add(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static void Cell(Minimap *m,int32_t image,int32_t x,int32_t y)
{m->drawImage(m->imageUserData!=0?m->imageUserData:m->userData,image,x,y);}

/* Complete Unit00563 controller00439980; explicit required child metric
 * providers retain the native switch boundaries. It is not a fallback UI. */
int32_t MinimapDrawBuilding(MinimapBuilding *c,int32_t id,int32_t x,int32_t y)
{
    Minimap *m=c->map;
    void *const metricData=c->metricUserData!=0?c->metricUserData:c->userData;
    if((m->edges[m->tile]&0x40u)==0 || (m->terrain[m->tile]&TerrainFlagBuilding)==0) return 0;
    const int32_t mode=*m->overlay;
    int32_t image;
    switch(mode) {
    case OverlayReligion:case OverlayFire:case OverlayCrime:case OverlayEntertainment:case OverlayJuggler:case OverlayMusician:case OverlayDancer:case OverlaySenetPlayers:case OverlayZookeepers:
    case OverlayEducation:case OverlayScribalSchools:case OverlayLibrary:case OverlayDentist:case OverlayPhysician:case OverlayApothecary:case OverlayMortuary:case OverlayTaxIncome:case OverlayBazaarAccess:
    case OverlayLabor:case OverlayNative:case OverlayProblems:case OverlayDisease:case OverlayWater:case OverlayMalaria:case OverlayCityDefenses:case OverlayMagistrate:
        image=c->height[mode](metricData,id);break;
    case OverlayDamage:
        image=(m->terrain[m->tile]&TerrainMaskRoadCanalWall)!=0?
            c->terrainDamage(metricData,(int32_t)m->tile):c->height[OverlayDamage](metricData,id);break;
    case OverlayWaterCrossings:image=0;break; /*0047D350 is native XOR EAX,EAX; RET*/
    case OverlayDesirability:case OverlayFertility:image=c->height[mode](metricData,(int32_t)m->tile);break;
    case OverlayGrain:case OverlayChickpeas:case OverlayPomegranates:case OverlayFigs:case OverlayMeat:case OverlayGame:case OverlayPottery:case OverlayJewelry:case OverlayLinen:case OverlayBeer: {
        static const int32_t resource[10]={Grain,Lettuce,Figs,Meat,Chickpeas,Pomegranates,Pottery,LuxuryGoods,Linen,Beer};
        static const int32_t slot[10]={0,2,5,1,3,4,9,11,10,8};
        image=c->resourceHeight(metricData,id,resource[mode-33],slot[mode-33]);break;
    }
    default:
        image=*c->houseImage;
        if(c->buildings[id].houseSize==0) {
            if(c->buildings[id].buildingType==WaterLift) image=Add(*c->gardenImage,-1);
            else {
                const int32_t kind=BuildingTypeOverlayTileIndex(c->typeImageIds,c->buildings[id].buildingType);
                if(kind<BuildingNone) return 0;
                image=Add(*c->specialImage,(int32_t)((uint32_t)kind*5u));
            }
        }
        *c->tint=c->buildings[id].ruinTimer!=0?0xf863u:0;
        break;
    }
    if(*m->overlay!=OverlayNone && *m->overlay!=OverlayHideCliffs) {
        if(image>10) image=10;
        image=Add(*c->overlayImage,(int32_t)((uint32_t)image*5u));
    }
    const int32_t type=c->buildings[id].buildingType;
    if((type==Booth || type==Bandstand || type==Pavilion || type==FestivalSquare) && (m->terrain[m->tile]&TerrainFlagRoad)!=0)
        image=*c->buildingImage;
    const uint32_t footprint=c->footprints[m->tile]&15u;
    if(footprint==0) Cell(m,image,x,y);
    else if(footprint<=4) c->drawSprite(c->userData,Add(image,(int32_t)footprint),x,Add(y,-(int32_t)footprint));
    else if(footprint==5) {
        image=Add(image,2);
        c->drawSprite(c->userData,image,Add(x,3),Add(y,-5));
        c->drawSprite(c->userData,image,Add(x,3),Add(y,1));
        c->drawSprite(c->userData,image,x,Add(y,-2));
        c->drawSprite(c->userData,image,Add(x,6),Add(y,-2));
    }
    *c->tint=0;return 1;
}
static int32_t Building(void *data,int32_t id,int32_t x,int32_t y)
{return MinimapDrawBuilding(data,id,x,y);}
void MinimapBindBuildings(Minimap *m,MinimapBuilding *c)
{c->map=m;m->drawBuilding=Building;m->buildingUserData=c;}
