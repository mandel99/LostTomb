#pragma once
#include "rendering/Minimap.h"
#include "building/TypeQueries.h"

/* One overlay metric owner: building id, or the tile for modes 27/28 and 9. */
typedef int32_t (*MinimapMetric)(void *,int32_t buildingOrTile);

typedef struct MinimapBuilding {
    Minimap *map;
    const BuildingTypeRecord *buildings;
    const uint8_t *footprints;
    const int32_t *typeImageIds; /*237 DWORDs, native5CE008*/
    const int32_t *houseImage,*overlayImage,*gardenImage,*specialImage,*buildingImage;
    uint16_t *tint;
    void *userData;
    void *metricUserData; /* NULL retains userData */
    /* Actual overlay metric owners indexed by overlay. Required for the
     * recognized non-resource modes; modes27/28 and9-terrain receive tile. */
    MinimapMetric height[51];
    int32_t (*terrainDamage)(void *,int32_t tile); /*00433D30*/
    int32_t (*resourceHeight)(void *,int32_t building,int32_t resource,int32_t slot); /*00433AE0*/
    void (*drawSprite)(void *,int32_t image,int32_t x,int32_t y);
} MinimapBuilding;

int32_t MinimapDrawBuilding(MinimapBuilding *c,int32_t building,int32_t x,int32_t y);
void MinimapBindBuildings(Minimap *,MinimapBuilding *);
