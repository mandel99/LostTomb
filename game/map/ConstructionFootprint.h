#pragma once
#include "map/SurfaceTiles.h"
#include "building/TempleImages.h"

typedef struct ConstructionFootprintTables {
    uint32_t offsetsSize2[4]; /* 5CCCC8 */
    uint32_t waterSize2[4][4]; /* 5DBDA8 */
    int32_t waterBorders[3][4][2]; /* 5DBDE8/5DBE08/5DBE28 */
} ConstructionFootprintTables;
extern const ConstructionFootprintTables constructionFootprintTables;

typedef struct ConstructionFootprintContext {
    MapSurfaceContext *surface;
    uint32_t *rows;                  /* 0x00BC9738, same live scratch as all callers */
    uint32_t *columns;               /* 0x00BC973C */
    int32_t *placementOk;           /* 0x00605994 */
    const uint16_t *blockingObjects; /* 0x00B350DC WORDs */
    int32_t *rawOrientation;        /* 0x00BC96D8 */
    int32_t *adjustedOrientation;   /* 0x00BC96DC */
    const ConstructionFootprintTables *tables;
    const TempleImageTables *templeTables;
} ConstructionFootprintContext;

void ConstructionMarkCurrentFootprint(ConstructionFootprintContext *c);
void ConstructionMarkFootprint(ConstructionFootprintContext *c,
    int32_t size,int32_t x,int32_t y,uint32_t mask,int32_t fixed,uint8_t allow);
int32_t ConstructionFootprintIsFree(ConstructionFootprintContext *c,
    int32_t size,int32_t x,int32_t y,uint32_t mask,uint8_t allow);
int32_t MapWaterDetermineOrientationSize2(ConstructionFootprintContext *c,
    int32_t x,int32_t y,uint32_t rotate,uint8_t allow);
void GatehouseMarkConstruction(ConstructionFootprintContext *c,
    int32_t x,int32_t y,uint32_t layout);
