#include "building/SpecialAccess.h"
#include "monuments/MonumentObjects.h"
#include <string.h>



/* 0x004E7C90 */
uint8_t BuildingSpecialRoadNearby(const SpecialRoadBindings *c,int32_t id)
{
    const BuildingTypeRecord *b=&c->buildings[id];
    int16_t t=b->buildingType;
    if (!((t>=0x3c && t<=0x40) || t==0x2f || t==0xb7 || t==0xde || t==0xe5 || t==0xea || t==0xeb || t==0xec)) return 0;
    return (uint8_t)(MapRoadExistsWithinDistance(c->roads,b->roadAccessX,b->roadAccessY,1,6)!=0);
}

/* 0x004E6610 */
uint32_t ProjectionUpdateSecond(const ProjectionUpdateBindings *c,void *object)
{
    LighthouseObject *const lighthouse=object;
    return c->update(lighthouse->parts,2);
}

