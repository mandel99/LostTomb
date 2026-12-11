#include "pharaoh/building/special_access.h"
#include "pharaoh/monuments/monument_objects.h"
#include <string.h>



/* 0x004E7C90 */
uint8_t pharaoh_building_special_road_nearby(const PharaohSpecialRoadBindings *c,int32_t id)
{
    const PharaohBuildingTypeRecord *b=&c->buildings[id];
    int16_t t=b->building_type;
    if (!((t>=0x3c && t<=0x40) || t==0x2f || t==0xb7 || t==0xde || t==0xe5 || t==0xea || t==0xeb || t==0xec)) return 0;
    return (uint8_t)(pharaoh_map_road_exists_within_distance(c->roads,b->road_access_x,b->road_access_y,1,6)!=0);
}

/* 0x004E6610 */
uint32_t pharaoh_projection_update_second(const PharaohProjectionUpdateBindings *c,void *object)
{
    PharaohLighthouseObject *const lighthouse=object;
    return c->update(lighthouse->parts,2);
}

