#include "commerce/EmpireRouteGeometry.h"

#include "core/X87Numeric.h"

#include <string.h>

/* Complete typed translation of Pharaoh.exe 0x00445D10. */
int32_t EmpireRouteSegmentGenerateSamples(
    EmpireRoute *route, int32_t from, int32_t to,
    uint32_t firstSample)
{
    const int32_t x0 = route->points[from].x;
    const int32_t y0 = route->points[from].y;
    const int32_t x1 = route->points[to].x;
    const int32_t y1 = route->points[to].y;
    const int32_t deltaX = (int32_t)((uint32_t)x1 - (uint32_t)x0);
    const int32_t deltaY = (int32_t)((uint32_t)y1 - (uint32_t)y0);
    const uint32_t length = X87RouteLength(deltaX, deltaY);
    EmpireRoutePoint *sample = route->path + firstSample;
    uint32_t distance = 0;
    int32_t count = 0;

    if ((length & UINT32_C(0x7fffffff)) == 0 || route->step == 0)
        return 0;

    {
        const uint32_t ratioY = X87RouteRatio(deltaY, length);
        const uint32_t ratioX = X87RouteRatio(deltaX, length);

        if ((X87RouteCompare(0, length) & UINT32_C(0x4100)) == 0)
            return 0;

        do {
            Float80 value;
            uint16_t xSample;
            uint16_t ySample;

            X87RouteCoordinate(x0, ratioX, (int32_t)distance,
                &value);
            xSample = (uint16_t)X87Truncate80(&value);
            X87RouteCoordinate(y0, ratioY, (int32_t)distance,
                &value);
            ySample = (uint16_t)X87Truncate80(&value);

            sample->x = (int16_t)xSample;
            sample->y = (int16_t)ySample;
            sample->segment = (uint8_t)from;
            distance += route->step;
            ++count;
            ++sample;
        } while ((X87RouteCompare((int32_t)distance, length) &
            UINT32_C(0x4100)) != 0);
    }

    return count;
}
