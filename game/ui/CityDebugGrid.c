#include "ui/CityDebugGrid.h"
#include "map/ServiceVisit.h"

#include <stddef.h>
#include <string.h>
#include "ui/DebugGridIds.h"

_Static_assert(sizeof(BuildingRecord)==264,"Native building stride");
_Static_assert(offsetof(BuildingRecord,farmWaterAccess)==0x35,"water BYTE");
_Static_assert(offsetof(BuildingRecord,housesCovered)==0x18,"coverage WORD");
_Static_assert(offsetof(BuildingRecord,distanceFromEntry)==0x20,"distance WORD");
_Static_assert(offsetof(BuildingRecord,housePopulation)==0x1c,"population WORD");
_Static_assert(offsetof(BuildingRecord,reserved6)==0x44,"damage overlay WORD+46");

static int32_t SignedBits(uint32_t value)
{
    int32_t result;
    memcpy(&result,&value,sizeof(result));
    return result;
}

void CityDebugDrawGridValue(
    const CityDebugGridDrawContext *c,int32_t x,int32_t y)
{
    const CityDebugGridValues *const g=c->grids;
    const uint32_t tile=*c->tile;
    const int32_t building=g->buildingIds[tile];
    uint32_t value=(uint32_t)building;
    uint16_t color=UINT16_C(0xffff);
    switch(*c->mode) {
    case DebugGridNone:break;
    case DebugGridTerrain:value=g->terrain[tile];break;
    case DebugGridBitfields:value=g->bitfields[tile];break;
    case DebugGridImages:value=g->images[tile];break;
    case DebugGridEdges:value=g->edges[tile];break;
    case DebugGridCanals:value=g->canals[tile];break;
    case DebugGridRandom:value=g->random[tile];break;
    case DebugGridWalkers:value=(uint32_t)g->walkerIds[tile];break;
    case DebugGridSprites:value=g->sprites[tile];break;
    case DebugGridLandCitizen:value=(uint32_t)g->landCitizen[tile];break;
    case DebugGridRoutingDistance:value=g->routingDistance[tile];break;
    case DebugGridFarmWaterAccess:value=c->buildings[building].farmWaterAccess;break;
    case DebugGridHousesCovered:value=(uint32_t)c->buildings[building].housesCovered;break;
    case DebugGridDistanceFromEntry:value=(uint32_t)c->buildings[building].distanceFromEntry;break;
    case DebugGridDamageRisk: {
        int16_t damageRisk;
        /* Actual WORD+46 overlaps the type-specific service bytes in the
         * shared264-byte record. Do not reinterpret that word as a BYTE. */
        memcpy(&damageRisk,&c->buildings[building].damageRisk,sizeof(damageRisk));
        value=(uint32_t)damageRisk;
        break;
    }
    case DebugGridHousePopulation:value=(uint32_t)c->buildings[building].housePopulation;break;
    case DebugGridDesirability:value=(uint32_t)g->desirability[tile];break;
    case DebugGridElevation:value=g->elevation[tile];break;
    case DebugGridWater:value=(uint32_t)g->water[tile];break;
    case DebugGridLandNoncitizen:value=(uint32_t)g->landNoncitizen[tile];break;
    case DebugGridBuildingDamage:value=(uint32_t)g->buildingDamage[tile];break;
    case DebugGridWalkersOnTile:value=(uint32_t)WalkerChainCount(c->walkers,g->walkerIds,SignedBits(tile));break;
    case DebugGridOldTypes:value=g->oldTypes[tile];break;
    case DebugGridSoldierStrength:value=g->soldierStrength[tile];break;
    case DebugGridWalls:value=(uint32_t)g->walls[tile];break;
    case DebugGridRoadNetwork:value=g->roadNetwork[tile];break;
    case DebugGridRoadSegment:value=g->roadSegment[tile];break;
    case DebugGridServiceVisits:value=(uint32_t)MapServiceVisitGet(g->serviceVisits,1,SignedBits(tile));break;
    default:return;
    }
    if(value==0)return;
    if((value&UINT32_C(0x80000000))!=0) {
        value=0u-value;
        color=UINT16_C(0xf800);
    }
    BitmapTextDrawNumberNative(c->font,c->text,c->numberText,
        SignedBits(value),' ',c->suffix,SignedBits((uint32_t)x+24u),
        SignedBits((uint32_t)y+10u),*c->fontId,color);
}

int32_t CityDebugGridBoundForCurrentMode(
    const CityDebugGridDrawContext *c)
{
    if(!c||!c->tile||!c->mode||!c->grids||!c->grids->buildingIds)return 0;
    const CityDebugGridValues *const g=c->grids;
    const int32_t mode=*c->mode;
    if(mode<DebugGridNone||mode>DebugGridServiceVisits)return 1;
    if(!c->font||!c->text||!c->numberText||!c->fontId||!c->suffix)return 0;
    switch(mode) {
    case DebugGridNone:return 1;
    case DebugGridTerrain:return g->terrain!=NULL;
    case DebugGridBitfields:return g->bitfields!=NULL;
    case DebugGridImages:return g->images!=NULL;
    case DebugGridEdges:return g->edges!=NULL;
    case DebugGridCanals:return g->canals!=NULL;
    case DebugGridRandom:return g->random!=NULL;
    case DebugGridWalkers:return g->walkerIds!=NULL;
    case DebugGridSprites:return g->sprites!=NULL;
    case DebugGridLandCitizen:return g->landCitizen!=NULL;
    case DebugGridRoutingDistance:return g->routingDistance!=NULL;
    case DebugGridFarmWaterAccess:case DebugGridHousesCovered:case DebugGridDistanceFromEntry:case DebugGridDamageRisk:case DebugGridHousePopulation:return c->buildings!=NULL;
    case DebugGridDesirability:return g->desirability!=NULL;
    case DebugGridElevation:return g->elevation!=NULL;
    case DebugGridWater:return g->water!=NULL;
    case DebugGridLandNoncitizen:return g->landNoncitizen!=NULL;
    case DebugGridBuildingDamage:return g->buildingDamage!=NULL;
    case DebugGridWalkersOnTile:return g->walkerIds&&c->walkers;
    case DebugGridOldTypes:return g->oldTypes!=NULL;
    case DebugGridSoldierStrength:return g->soldierStrength!=NULL;
    case DebugGridWalls:return g->walls!=NULL;
    case DebugGridRoadNetwork:return g->roadNetwork!=NULL;
    case DebugGridRoadSegment:return g->roadSegment!=NULL;
    case DebugGridServiceVisits:return g->serviceVisits!=NULL;
    default:return 0;
    }
}
