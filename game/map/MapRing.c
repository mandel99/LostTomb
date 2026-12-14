#include "runtime/MapRing.h"

typedef struct RingCoordinateList {
    const RingTile *tiles;
    int16_t count;
} RingCoordinateList;

#include "MapRingCoordinates.inc"

static const int16_t distanceRingCounts[
    MapRingDistanceCount] = {
        8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96
    };

static RingTile *DistanceTilesAt(RingOffsetTables *tables,
                                           int32_t distanceIndex)
{
    RingTile *const distanceTiles[
        MapRingDistanceCount] = {
            tables->distance1Tiles,
            tables->distance2Tiles,
            tables->distance3Tiles,
            tables->distance4Tiles,
            tables->distance5Tiles,
            tables->distance6Tiles,
            tables->distance7Tiles,
            tables->distance8Tiles,
            tables->distance9Tiles,
            tables->distance10Tiles,
            tables->distance11Tiles,
            tables->distance12Tiles
        };
    return distanceTiles[distanceIndex];
}

void MapRingGenerateTiles(RingOffsetTables *tables)
{
    for (int32_t distanceIndex = 0;
         distanceIndex < MapRingDistanceCount;
         ++distanceIndex) {
        const int32_t distance = distanceIndex + 1;
        RingTile *tile = DistanceTilesAt(tables, distanceIndex);
        for (int32_t y = -distance; y <= distance; ++y) {
            for (int32_t x = -distance; x <= distance; ++x) {
                if (x == -distance || x == distance ||
                    y == -distance || y == distance) {
                    tile->x = (int8_t)x;
                    tile->y = (int8_t)y;
                    ++tile;
                }
            }
        }
    }
}

void MapRingInitialize(const MapRingInitContext *context)
{
    RingOffsetTables *const tables = context->ringOffsets;
    MapRingGenerateTiles(tables);

    int16_t *distanceOffset = context->distanceGridOffsets;
    for (int32_t distanceIndex = 0;
         distanceIndex < MapRingDistanceCount;
         ++distanceIndex) {
        const int16_t count = distanceRingCounts[distanceIndex];
        const RingTile *const tiles =
            DistanceTilesAt(tables, distanceIndex);
        for (int32_t tileIndex = 0; tileIndex < count; ++tileIndex) {
            *distanceOffset++ = (int16_t)(tiles[tileIndex].x +
                tiles[tileIndex].y * MapRingGridWidth);
        }
    }

    int16_t *sizeOffsets[MapRingBuildingSizeCount] = {
        tables->size2Offsets,
        tables->size3Offsets,
        tables->size4Offsets,
        tables->size5Offsets,
        tables->size6Offsets
    };
    for (int32_t sizeIndex = 0;
         sizeIndex < MapRingBuildingSizeCount; ++sizeIndex) {
        int16_t *offset = sizeOffsets[sizeIndex];
        for (int32_t distanceIndex = 0;
             distanceIndex < MapRingBuildingDistanceCount;
             ++distanceIndex) {
            const RingCoordinateList *const list =
                &buildingRingCoordinates[sizeIndex][distanceIndex];
            for (int32_t tileIndex = 0; tileIndex < list->count; ++tileIndex) {
                *offset++ = (int16_t)(list->tiles[tileIndex].x +
                    list->tiles[tileIndex].y * MapRingGridWidth);
            }
        }
    }
}


/* Native00481AA0: the fallback family uses ring rather than ring-1. */
uint8_t MapRingPointIsOutside(const RingOffsetTables *tables,
    int32_t width,int32_t height,int32_t x,int32_t y,
    int32_t family,int32_t ring,int32_t point)
{
    uint32_t row=(uint32_t)family-1u,column;
    const int8_t *bytes;
    if(row<5u){column=(uint32_t)ring-1u;if(column>=5u)column=5u;}
    else{row=5u;column=(uint32_t)ring;if(column>=5u)column=5u;}
    if(!row){
        static const size_t offsets[6]={
            offsetof(RingOffsetTables,distance1Tiles),
            offsetof(RingOffsetTables,distance2Tiles),
            offsetof(RingOffsetTables,distance3Tiles),
            offsetof(RingOffsetTables,distance4Tiles),
            offsetof(RingOffsetTables,distance5Tiles),
            offsetof(RingOffsetTables,distance6Tiles)};
        /* Native distance>6 walks subsequent coordinate storage. */
        bytes=(const int8_t *)tables+offsets[column]+(uint32_t)point*2u;
    }else bytes=(const int8_t *)buildingRingCoordinates[row-1u][column].tiles+(uint32_t)point*2u;
    const int32_t px=(int32_t)((uint32_t)x+(uint32_t)bytes[0]);
    if(px<-1)return 1;
    const int32_t py=(int32_t)((uint32_t)y+(uint32_t)bytes[1]);
    return py<-1 || px>width || py>height;
}
