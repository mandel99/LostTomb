#include "assets/ImageGroups.h"
#include "map/BuildingTiles.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>

_Static_assert(offsetof(BuildingRecord,buildingType)==0x10 &&
    offsetof(BuildingRecord,houseIsMerged)==4 &&
    offsetof(BuildingRecord,gridOffset)==0x0c,
    "native building-tile views");

/* Completed prior MenuDragClearHelpers C; top-left search has no bounds guard. */
uint32_t MapBuildingTilesTopLeft(MapBuildingTilesContext *c,
    int32_t x,int32_t y)
{
    MapSurfaceContext *const s=c->surface;
    uint32_t tile=(uint32_t)s->map->origin+(uint32_t)y*228u+(uint32_t)x;
    const uint32_t access=s->propertyFlags[tile]&15u;
    const uint32_t size=access>=1u && access<=5u?access+1u:1u;
    *c->columns=size;*c->rows=size;
    for (uint32_t i=0;i<size;++i) {if (!(s->edgeFlags[tile]&7u)) break;--tile;}
    for (uint32_t i=0;i<size;++i) {if (!(s->edgeFlags[tile]&56u)) break;tile-=228u;}
    return tile;
}

/* Completed prior MenuDragClearFootprint C with actual map descendants. */
void MapClearBuildingTiles(MapBuildingTilesContext *c,
    int32_t building,int32_t x,int32_t y)
{
    MapSurfaceContext *const s=c->surface;
    const BuildingRecord *const b=&s->buildings[building];
    uint32_t origin,mask=TerrainMaskKeptOnClear|TerrainFlagWater,rows,columns,row=0;
    if (x<0 || y<0 || x>=s->map->width || y>=s->map->height) {
        *s->placementFailed=1;return;
    }
    if (b->buildingType==Pyramid) {
        origin=(uint32_t)b->gridOffset;*c->columns=2;*c->rows=2;
    } else origin=MapBuildingTilesTopLeft(c,x,y);
    if (s->map->terrain[origin]==TerrainFlagRock) return;
    if ((uint8_t)BuildingIsFarm(s->buildings,building)) {
        *c->columns=3;*c->rows=3;
    } else if (b->buildingType==SunTemple) {
        rows=(uint32_t)SunTemplePartSize(s->buildings,building,c->sunParts);
        *c->rows=rows;*c->columns=rows;
    }
    if (b->buildingType==Roadblock) mask|=s->map->terrain[origin]&TerrainMaskRoadCanal;
    rows=*c->rows;
    if ((int32_t)rows>0) {
        columns=*c->columns;
        do {
            if ((int32_t)columns>0) {
                uint32_t column=0;
                do {
                    const uint32_t tile=origin+(uint32_t)s->footprints[row][column].gridOffset;
                    if (!building || s->buildingIds[tile]==building) {
                        if (building && b->buildingType!=BurningRuin)
                            c->rubbleTypes[tile]=(uint8_t)b->buildingType;
                        const uint8_t access=s->propertyFlags[tile];
                        s->buildingIds[tile]=0;s->propertyFlags[tile]=access&0xe0u;
                        const uint8_t edge=s->edgeFlags[tile];
                        c->wallValues[tile]=0;s->canalWater[tile]=0;
                        s->edgeFlags[tile]=(edge&0xc0u)|64u;
                        const uint32_t terrain=s->map->terrain[tile];
                        c->sprites[tile]=0;
                        if ((terrain&TerrainFlagWater) && !(terrain&TerrainFlagFloodplain)) {
                            s->map->terrain[tile]=terrain&TerrainFlagWater;
                            MapSetWaterImage(s,(int32_t)((uint32_t)x+column),
                                (int32_t)((uint32_t)y+row),1);
                        } else {
                            const uint32_t variation=s->random[tile]&7u;
                            const uint32_t base=s->groups[ImageGroupMonumentGround].firstImage;
                            s->imageIds[tile]=base+variation;
                            s->map->terrain[tile]=terrain&mask;
                        }
                    }
                    columns=*c->columns;++column;
                } while ((int32_t)column<(int32_t)columns);
                rows=*c->rows;
            }
            ++row;
        } while ((int32_t)row<(int32_t)rows);
    } else columns=*c->columns;
    MapRefreshEmptyRegion(s,x,y,(int32_t)((uint32_t)x+columns),
        (int32_t)((uint32_t)y+rows),0,0);
    columns=*c->columns;MapRefreshSurroundingEmpty(s,x,y,(int32_t)columns);
    rows=*c->rows;columns=*c->columns;
    MapRefreshMeadow(s,x,y,(int32_t)((uint32_t)x+columns),(int32_t)((uint32_t)y+rows));
    rows=*c->rows;columns=*c->columns;
    MapRefreshFloodplain(s,x,y,(int32_t)((uint32_t)x+columns),(int32_t)((uint32_t)y+rows));
    rows=*c->rows;columns=*c->columns;
    MapRefreshWater(s,x,y,(int32_t)((uint32_t)x+columns),(int32_t)((uint32_t)y+rows),0);
    rows=*c->rows;columns=*c->columns;
    MapRefreshMarshland(s,x,y,(int32_t)((uint32_t)x+columns),(int32_t)((uint32_t)y+rows));
    rows=*c->rows;columns=*c->columns;
    MapRefreshRubble(s,x,y,(int32_t)((uint32_t)x+columns),(int32_t)((uint32_t)y+rows));
}

/* Completed prior BuildingSupport C; type/subtype writes precede selection. */
void HouseChangeTypeImage(MapSurfaceContext *s,
    const HouseImageData *data,int32_t building,int16_t kind)
{
    BuildingRecord *const b=&s->buildings[building];
    b->buildingType=kind;b->subtype=(int16_t)((uint16_t)kind-10u);
    const uint32_t merged=b->houseIsMerged;
    const int32_t index=b->subtype;
    const uint32_t group=data->imageGroups[index];
    uint32_t variants=data->normalVariants[index],image=s->groups[group].firstImage;
    if (merged) {
        variants=data->mergedVariants[index];image+=4u;
        if (variants) ++image;
    } else {
        image+=data->mergedVariants[index];
        if (variants) image+=s->random[b->gridOffset]&(variants-1u);
    }
    MapPlaceSurfaceSquare(s,(uint16_t)building,b->x,b->y,
        b->size,b->size,image,TerrainFlagBuilding);
}
