#pragma once

#include "commerce/EmpireQueries.h"

/* Native caller supplies adjacent valid point indices and an allocated sample
 * buffer in route->path; the executable performs no bounds validation. */
int32_t EmpireRouteSegmentGenerateSamples(
    EmpireRouteRecord *route, int32_t from, int32_t to,
    uint32_t firstSample);
