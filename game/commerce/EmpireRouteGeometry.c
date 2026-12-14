#include "commerce/EmpireRouteGeometry.h"

#include "core/X87Numeric.h"

#include <string.h>

static int16_t RoutePointCoordinate(const EmpireRouteRecord *route,
    int32_t point, uint32_t coordinateOffset)
{
    int16_t value;
    const uint8_t *const source = route->points +
        (uint32_t)point * 6u + coordinateOffset;
    memcpy(&value, source, sizeof(value));
    return value;
}

/* Complete typed translation of Pharaoh.exe 0x00445D10. */
int32_t EmpireRouteSegmentGenerateSamples(
    EmpireRouteRecord *route, int32_t from, int32_t to,
    uint32_t firstSample)
{
    const int32_t x0 = RoutePointCoordinate(route, from, 0);
    const int32_t y0 = RoutePointCoordinate(route, from, 2);
    const int32_t x1 = RoutePointCoordinate(route, to, 0);
    const int32_t y1 = RoutePointCoordinate(route, to, 2);
    const int32_t deltaX = (int32_t)((uint32_t)x1 - (uint32_t)x0);
    const int32_t deltaY = (int32_t)((uint32_t)y1 - (uint32_t)y0);
    const uint32_t length = X87RouteLength(deltaX, deltaY);
    uint8_t *const samples = (uint8_t *)(uintptr_t)route->path;
    uint32_t distance = 0;
    uint32_t sampleOffset = firstSample * 6u;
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

            memcpy(samples + sampleOffset, &xSample, sizeof(xSample));
            memcpy(samples + sampleOffset + 2, &ySample, sizeof(ySample));
            samples[sampleOffset + 4] = (uint8_t)from;
            distance += route->step;
            ++count;
            sampleOffset += 6;
        } while ((X87RouteCompare((int32_t)distance, length) &
            UINT32_C(0x4100)) != 0);
    }

    return count;
}
