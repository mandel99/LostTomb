#include "simulation/Disease.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include "scenario/PlayerRecord.h"
#include "building/BuildingStateIds.h"
#include "ui/MessageIds.h"


_Static_assert(offsetof(BuildingTypeRecord, houseDiseaseCountdown)==0xf0 &&
    offsetof(BuildingTypeRecord, housePlagueRisk)==0xfc,
    "native disease fields");

/* Complete C translation of Pharaoh.exe 0x0042FCA0. */
int32_t CityHealthFindPlagueHouse(
    const BuildingTypeRecord buildings[BuildingRecordCount],
    int32_t highestId)
{
    int32_t id;
    int32_t selected = 0;
    int32_t greatestRisk = 0;
    for (id = 1; id <= highestId; ++id) {
        const BuildingTypeRecord *building = &buildings[id];
        if (building->state != BuildingStateUnused && building->housePopulation != 0 &&
            building->houseSize != 0u &&
            greatestRisk < building->housePlagueRisk) {
            selected = id;
            greatestRisk = building->housePlagueRisk;
        }
    }
    return selected;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004E85D0. */
void CityHealthChange(int32_t *health, int32_t amount)
{
    *health = (int32_t)((uint32_t)*health + (uint32_t)amount);
    if (*health > 100) *health = 100;
    if (*health < 0) *health = 0;
}

/* Complete typed translations of the disease branch at 0x0042FF20 through
   0x004302B0. Native map rows have a fixed 228-tile stride. */
void CityHealthPlagueSpread(DiseaseUpdateContext *c,
    int32_t x, int32_t y)
{
    int32_t left=x-2,right=x+2,top=y-2,bottom=y+2,row,column,tile,gap,id;
    BuildingTypeRecord *b;
    if(left<0)left=0;if(top<0)top=0;
    if(right>=*c->mapWidth)right=*c->mapWidth-1;
    if(bottom>=*c->mapHeight)bottom=*c->mapHeight-1;
    *c->scanY=top;tile=*c->mapOrigin+top*228+left;gap=227+left-right;*c->scanTile=tile;
    if(top>bottom)return;
    do{
        *c->scanX=left;
        if(left<=right)do{
            id=c->buildingGrid[tile];b=&c->buildings[id];
            if(id!=0&&b->state!=BuildingStateUnused&&b->buildingType>=HouseCrudeHut&&b->buildingType<=HousePalatialEstate&&
                b->housePopulation!=0&&((const uint8_t *)(const void *)b)[0x87]==0u){
                c->infectHouse(c->userData,id);tile=*c->scanTile;
            }
            column=*c->scanX+1;++tile;*c->scanX=column;*c->scanTile=tile;
        }while(column<=right);
        row=*c->scanY+1;tile+=gap;*c->scanY=row;*c->scanTile=tile;
    }while(row<=bottom);
}

void HouseSpreadMalaria(DiseaseUpdateContext *c,int32_t buildingId)
{
    c->infectHouse(c->userData,buildingId);
    *c->malariaHouse=buildingId;*c->malariaPending=1;
}

/* The native returns AL (0 or 1); its only caller, 0x004E826D, ignores it. */
void CityHealthSpreadPlague(DiseaseUpdateContext *c,
    int32_t buildingId)
{
    BuildingTypeRecord *source=&c->buildings[buildingId],*b;
    int32_t radius,left,right,top,bottom,row,column,tile,gap,id,dx,dy;
    uint32_t month;
    c->infectHouse(c->userData,buildingId);*c->diseasePending=1;*c->diseaseHouse=buildingId;
    radius=(100-*(const int32_t *)((const uint8_t *)c->cityHealth+*c->currentPlayer*sizeof(ScenarioPlayerRuntime)))/20;
    month=*c->currentMonth;
    if(month==9u||month==10u||month==11u)++radius;
    if(radius<1)return;if(radius>4)radius=4;
    left=source->x-radius;right=source->x+radius;top=source->y-radius;bottom=source->y+radius;
    if(left<0)left=0;if(top<0)top=0;
    if(right>=*c->mapWidth)right=*c->mapWidth-1;
    if(bottom>=*c->mapHeight)bottom=*c->mapHeight-1;
    tile=*c->mapOrigin+top*228+left;gap=227+left-right;
    for(row=top;row<=bottom;++row){
        for(column=left;column<=right;++column,++tile){
            id=c->buildingGrid[tile];b=&c->buildings[id];
            if(id!=0&&b->state!=BuildingStateUnused&&b->houseSize!=0u&&b->housePopulation!=0){
                dx=column-source->x;if(dx<0)dx=-dx;dy=row-source->y;if(dy<0)dy=-dy;
                b->houseDiseaseCountdown=dx>dy?dx:dy;
            }
        }
        tile+=gap;
    }
}

void CityHealthDecreasePlagueDistance(DiseaseUpdateContext *c)
{
    int32_t id=1;BuildingTypeRecord *b;uint32_t value;
    if(*c->highestBuildingId<1)return;
    do{
        b=&c->buildings[id];
        /* 0x00430265: state, house size and population gate the countdown at +0xEC. */
        if(b->state!=BuildingStateUnused&&b->houseSize!=0u&&b->housePopulation!=0){
            value=(uint32_t)b->housePlagueDistance;
            if(value!=0u){b->housePlagueDistance=(int32_t)--value;if(value==0u)c->infectHouse(c->userData,id);}
        }
        ++id;
    }while(id<=*c->highestBuildingId);
}

void CityHealthPostDiseaseMessages(DiseaseUpdateContext *c)
{
    int32_t *flags[3]={c->plaguePending,c->malariaPending,c->diseasePending};
    int32_t *sources[3]={c->plagueHouse,c->malariaHouse,c->diseaseHouse};
    static const int32_t messages[3]={MessagePlague,MessageDiseaseStrikes,MessageMalaria};
    int32_t i,id;BuildingTypeRecord *b;
    for(i=0;i<3;++i)if(*flags[i]!=0){
        id=*sources[i];b=&c->buildings[id];*c->messagePopup=1;
        c->publishMessage(c->userData,messages[i],b->buildingType,b->gridOffset,0,0);
        *flags[i]=0;
    }
}
