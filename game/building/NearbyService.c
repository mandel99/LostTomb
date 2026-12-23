#include "building/BuildingTypeIds.h"
#include "building/NearbyService.h"
static int32_t ReadService(const BuildingRecord *b)
{
    return b->fireRisk;
}
static void WriteService(BuildingRecord *b,int16_t value)
{
    b->fireRisk=value;
}
int32_t BuildingReduceNearbyServiceValue(const NearbyServiceContext *c,int32_t x,int32_t y)
{
    int32_t left=x-2,right=x+2,top=y-2,bottom=y+2,count=0,result=0;
    *c->maximum=1000;
    if(left<0)left=0;
    if(top<0)top=0;
    if(right>=*c->width)right=*c->width-1;
    if(bottom>=*c->height)bottom=*c->height-1;
    *c->resultY=top;
    *c->cursor=(int32_t)((uint32_t)*c->origin+228u*(uint32_t)top+(uint32_t)left);
    while(*c->resultY<=bottom) {
        *c->resultX=left;
        while(*c->resultX<=right) {
            int32_t id=c->buildingGrid[*c->cursor];
            if(id) {
                id=BuildingFollowLink(c->buildings,id);
                BuildingRecord *b=&c->buildings[id];
                int32_t value=ReadService(b);
                if(value>*c->maximum)*c->maximum=value;
                int16_t next=(int16_t)((uint32_t)value-(uint32_t)c->models[Firehouse].serviceReduction);
                WriteService(b,next);
                if(next<0)WriteService(b,0);
                if(id>0&&b->houseSize&&b->housePopulation>0)++count;
            }
            ++*c->resultX;++*c->cursor;
            result=count;
        }
        ++*c->resultY;*c->cursor+=left-right+227;
    }
    return result;
}
