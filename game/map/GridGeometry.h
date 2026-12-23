#pragma once

#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>

enum { MapGridWidth = 228, MapGridTiles = MapGridWidth * MapGridWidth };

typedef struct CityMapBounds {
    int32_t minimumX, minimumY;
    int32_t maximumX, maximumY;
    int32_t centerX, centerY;
} CityMapBounds;

/* The six derived bounds share storage with city-view queries. */
typedef struct MapGridGeometry {
    int32_t width, height;
    union {
        CityMapBounds bounds;
        struct {
            int32_t diamondXMin, diamondYMin;
            int32_t diamondXMax, diamondYMax;
            int32_t diamondXCenter, diamondYCenter;
        };
    };
} MapGridGeometry;

_Static_assert(sizeof(MapGridGeometry) == 32 &&
    offsetof(MapGridGeometry, bounds) == 8 &&
    offsetof(MapGridGeometry, diamondYCenter) == 28,
    "shared logical map geometry layout");

uint8_t MapGridIsInside(const MapGridGeometry *geometry,int32_t x,int32_t y);
bool MapGridSizeReachesOutside(const MapGridGeometry *geometry,int32_t x,int32_t y,int32_t size);
