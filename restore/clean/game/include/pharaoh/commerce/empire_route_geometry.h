#ifndef PHARAOH_COMMERCE_EMPIRE_ROUTE_GEOMETRY_H
#define PHARAOH_COMMERCE_EMPIRE_ROUTE_GEOMETRY_H

#include "pharaoh/commerce/empire_queries.h"

/* Native caller supplies adjacent valid point indices and an allocated sample
 * buffer in route->path; the executable performs no bounds validation. */
int32_t pharaoh_empire_route_segment_generate_samples(
    PharaohEmpireRouteRecord *route, int32_t from, int32_t to,
    uint32_t first_sample);

#endif
