#include "monuments/PyramidDemolition.h"
#include "building/BuildingTypeIds.h"

#include <stddef.h>
#include "building/BuildingStateIds.h"

_Static_assert(sizeof(BuildingTypeRecord)==264 &&
    offsetof(BuildingTypeRecord,buildingType)==16 &&
    offsetof(BuildingTypeRecord,subtype)==18 &&
    offsetof(BuildingTypeRecord,pyramidSizeVariant)==0x54 &&
    offsetof(BuildingTypeRecord,gridOffset)==12,
    "native pyramid root and size fields");

/* Read from the pinned program through the open Ghidra session. */
const int32_t pyramidAuxiliaryOffsetsRegular[5]={
    1368,1822,2276,2730,3184};
const int32_t pyramidAuxiliaryOffsetsMastaba[3]={1366,1822,2276};

/* Complete native004F4930, whole ConstructionBrush algorithm reused. */
void PyramidClearComplexTemple(
    const PyramidDemolitionContext *c,int32_t building)
{
    MapSurfaceContext *s=c->surface;
    if (s->buildings[building].buildingType!=Pyramid) return;
    const uint32_t root=(uint32_t)building-
        (uint32_t)(int32_t)s->buildings[building].subtype;
    const uint32_t size=s->buildings[root].pyramidSizeVariant;
    if (!PyramidHasComplexTemple((int32_t)*s->pyramidStyle,
            s->pyramidComplexOffsets,(int32_t)size)) return;
    uint32_t cell=(uint32_t)s->buildings[root].gridOffset+
        (uint32_t)s->pyramidComplexOffsets[size];
    int32_t relative=(int32_t)(cell-(uint32_t)s->map->origin);
    const int32_t x=relative%228,y=relative/228;
    PyramidMapSegmentUpdate(s,x,y,5,0);
    cell=s->pyramidPlacement->terminalTile;
    relative=(int32_t)(cell-(uint32_t)s->map->origin);
    const int32_t endX=relative%228,endY=relative/228;
    const int32_t width=(int32_t)((uint32_t)endX-(uint32_t)x+2u);
    const int32_t right=(int32_t)((uint32_t)endX+2u);
    const int32_t bottom=(int32_t)((uint32_t)endY+2u);
    MapRefreshEmptyRegion(s,x,y,right,bottom,0,0);
    MapRefreshSurroundingEmpty(s,x,y,width);
    MapRefreshMeadow(s,x,y,right,bottom);
    MapRefreshFloodplain(s,x,y,right,bottom);
    MapRefreshWater(s,x,y,right,bottom,0);
    MapRefreshMarshland(s,x,y,right,bottom);
    MapRefreshRubble(s,x,y,right,bottom);
}

/* Complete native004F5E70, whole ConstructionLines algorithm reused. */
void PyramidUpdateAuxiliaryReservation(
    const PyramidDemolitionContext *c,int32_t building,uint8_t reserve)
{
    MapSurfaceContext *s=c->surface;
    const uint32_t root=(uint32_t)building-
        (uint32_t)(int32_t)s->buildings[building].subtype;
    const uint32_t size=s->buildings[root].pyramidSizeVariant;
    const int32_t *offsets=*s->pyramidStyle==5u?
        pyramidAuxiliaryOffsetsMastaba:
        pyramidAuxiliaryOffsetsRegular;
    const uint32_t cell=(uint32_t)s->buildings[root].gridOffset+
        (uint32_t)offsets[size];
    const int32_t child=s->buildingIds[cell];
    if (child==0 || s->buildings[child].buildingType!=PyramidEntryTile) return;
    if (reserve!=0) {
        (void)MapBuildingUndoCapture(s->undo,child);
        const uint32_t next=*c->placedCount+1u;
        s->buildings[child].state=BuildingStateDeletedByPlayer;
        *c->placedCount=next;
    } else s->buildings[child].state=BuildingStateUndo;
}
