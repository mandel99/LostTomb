#include "building/SpecialAccess.h"
#include "monuments/MonumentObjects.h"
#include <string.h>
#include "building/BuildingTypeIds.h"



/* 0x004E7C90 */
uint8_t BuildingSpecialRoadNearby(const SpecialRoadBindings *c,int32_t id)
{
    const BuildingRecord *b=&c->buildings[id];
    int16_t t=b->buildingType;
    if (!((t>=TempleOsiris && t<=TempleBast) || t==Mortuary || t==Pyramid || t==Mausoleum || t==SmallRoyalTomb || t==MediumRoyalTomb || t==LargeRoyalTomb || t==GrandRoyalTomb)) return 0;
    return (uint8_t)(MapRoadExistsWithinDistance(c->roads,b->roadAccessX,b->roadAccessY,1,6)!=0);
}

/* 0x004E6610 */
uint32_t ProjectionUpdateSecond(const ProjectionUpdateBindings *c,void *object)
{
    LighthouseObject *const lighthouse=object;
    return c->update(lighthouse->parts,2);
}

