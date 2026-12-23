#include "map/HouseWater.h"

#include <stddef.h>

_Static_assert(offsetof(BuildingRecord, houseWaterService)==0x77,
    "native house water service");

static int32_t AddI32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t SubI32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a-(uint32_t)b);}

int32_t MapHousesWaterInRadius(
    const MapHouseWaterContext *c,int32_t buildingId,int32_t radius)
{
    int32_t right=AddI32(c->buildings[buildingId].x,radius);
    int32_t left=SubI32(c->buildings[buildingId].x,radius);
    int32_t bottom=AddI32(c->buildings[buildingId].y,radius);
    int32_t y=SubI32(c->buildings[buildingId].y,radius);
    int32_t occupied=0;
    if(left<0)left=0;if(y<0)y=0;
    if(right>=c->mapWidth)right=c->mapWidth-1;
    if(bottom>=c->mapHeight)bottom=c->mapHeight-1;
    *c->resultY=y;
    if(y<=bottom) {
        int32_t tile=AddI32(c->mapOrigin,AddI32(y*228,left));
        do {
            *c->resultX=left;
            if(left<=right) {
                do {
                    const int32_t id=c->buildingIds[tile];
                    if(id>0 && c->buildings[id].houseSize!=0) {
                        ++occupied;
                        if(c->buildings[id].houseWaterService==0)
                            return 0;
                    }
                    ++*c->resultX;++tile;
                } while(*c->resultX<=right);
            }
            tile=AddI32(tile,AddI32(left-right,227));
            ++*c->resultY;
        } while(*c->resultY<=bottom);
        if(occupied!=0)return 1;
    }
    return 2;
}
