#include "map/GridGeometry.h"

uint8_t MapGridIsInside(
    const MapGridGeometry *geometry, int32_t x, int32_t y)
{
    if (x > geometry->diamondXCenter) {
        if (y <= geometry->diamondYCenter) {
            return x - y <= geometry->diamondXMax -
                geometry->diamondYCenter;
        }
        return x + y <= geometry->diamondXMax + 1 +
            geometry->diamondYCenter;
    }
    if (y <= geometry->diamondYCenter) {
        return geometry->diamondXMin + geometry->diamondYCenter <=
            x + y;
    }
    return geometry->diamondXCenter - geometry->diamondYMax <= x - y;
}

bool MapGridSizeReachesOutside(
    const MapGridGeometry *geometry,
    int32_t x, int32_t y, int32_t size)
{
    if (MapGridIsInside(geometry, x, y) == 0) return false;
    if (x <= geometry->diamondXCenter) {
        if (y <= geometry->diamondYCenter) {
            return x - size + y <
                geometry->diamondXMin + geometry->diamondYCenter;
        }
        return x - y - size <
            geometry->diamondXCenter - geometry->diamondYMax;
    }
    if (y <= geometry->diamondYCenter) {
        return geometry->diamondXMax - geometry->diamondYCenter <
            x - y + size;
    }
    return geometry->diamondXMax + 1 + geometry->diamondYCenter <
        x + y + size;
}
