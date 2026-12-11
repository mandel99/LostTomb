#include "pharaoh/building/nearby_service.h"
static int32_t read_service(const PharaohBuildingTypeRecord *b)
{
    return b->fire_risk;
}
static void write_service(PharaohBuildingTypeRecord *b,int16_t value)
{
    b->fire_risk=value;
}
int32_t pharaoh_building_reduce_nearby_service_value(const PharaohNearbyServiceContext *c,int32_t x,int32_t y)
{
    int32_t left=x-2,right=x+2,top=y-2,bottom=y+2,count=0,result=0;
    *c->maximum=1000;
    if(left<0)left=0;
    if(top<0)top=0;
    if(right>=*c->width)right=*c->width-1;
    if(bottom>=*c->height)bottom=*c->height-1;
    *c->result_y=top;
    *c->cursor=(int32_t)((uint32_t)*c->origin+228u*(uint32_t)top+(uint32_t)left);
    while(*c->result_y<=bottom) {
        *c->result_x=left;
        while(*c->result_x<=right) {
            int32_t id=c->building_grid[*c->cursor];
            if(id) {
                id=pharaoh_building_follow_link(c->buildings,id);
                PharaohBuildingTypeRecord *b=&c->buildings[id];
                int32_t value=read_service(b);
                if(value>*c->maximum)*c->maximum=value;
                int16_t next=(int16_t)((uint32_t)value-(uint32_t)c->models[0xa7].service_reduction);
                write_service(b,next);
                if(next<0)write_service(b,0);
                if(id>0&&b->house_size&&b->house_population>0)++count;
            }
            ++*c->result_x;++*c->cursor;
            result=count;
        }
        ++*c->result_y;*c->cursor+=left-right+227;
    }
    return result;
}
