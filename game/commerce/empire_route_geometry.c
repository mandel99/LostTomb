#include "pharaoh/commerce/empire_route_geometry.h"

#include "pharaoh/core/x87_numeric.h"

#include <string.h>

static int16_t route_point_coordinate(const PharaohEmpireRouteRecord *route,
    int32_t point, uint32_t coordinate_offset)
{
    int16_t value;
    const uint8_t *const source = route->points +
        (uint32_t)point * 6u + coordinate_offset;
    memcpy(&value, source, sizeof(value));
    return value;
}

/* Complete typed translation of Pharaoh.exe 0x00445D10. */
int32_t pharaoh_empire_route_segment_generate_samples(
    PharaohEmpireRouteRecord *route, int32_t from, int32_t to,
    uint32_t first_sample)
{
    const int32_t x0 = route_point_coordinate(route, from, 0);
    const int32_t y0 = route_point_coordinate(route, from, 2);
    const int32_t x1 = route_point_coordinate(route, to, 0);
    const int32_t y1 = route_point_coordinate(route, to, 2);
    const int32_t delta_x = (int32_t)((uint32_t)x1 - (uint32_t)x0);
    const int32_t delta_y = (int32_t)((uint32_t)y1 - (uint32_t)y0);
    const uint32_t length = pharaoh_x87_route_length(delta_x, delta_y);
    uint8_t *const samples = (uint8_t *)(uintptr_t)route->path;
    uint32_t distance = 0;
    uint32_t sample_offset = first_sample * 6u;
    int32_t count = 0;

    if ((length & UINT32_C(0x7fffffff)) == 0 || route->step == 0)
        return 0;

    {
        const uint32_t ratio_y = pharaoh_x87_route_ratio(delta_y, length);
        const uint32_t ratio_x = pharaoh_x87_route_ratio(delta_x, length);

        if ((pharaoh_x87_route_compare(0, length) & UINT32_C(0x4100)) == 0)
            return 0;

        do {
            PharaohFloat80 value;
            uint16_t x_sample;
            uint16_t y_sample;

            pharaoh_x87_route_coordinate(x0, ratio_x, (int32_t)distance,
                &value);
            x_sample = (uint16_t)pharaoh_x87_truncate80(&value);
            pharaoh_x87_route_coordinate(y0, ratio_y, (int32_t)distance,
                &value);
            y_sample = (uint16_t)pharaoh_x87_truncate80(&value);

            memcpy(samples + sample_offset, &x_sample, sizeof(x_sample));
            memcpy(samples + sample_offset + 2, &y_sample, sizeof(y_sample));
            samples[sample_offset + 4] = (uint8_t)from;
            distance += route->step;
            ++count;
            sample_offset += 6;
        } while ((pharaoh_x87_route_compare((int32_t)distance, length) &
            UINT32_C(0x4100)) != 0);
    }

    return count;
}
