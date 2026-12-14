#pragma once

#include <stdint.h>

#include "commerce/EmpireQueries.h"

uint32_t EmpireOurCityCanGetResource(
    const EmpireObjectRecord objects[EmpireObjectCount],
    uint32_t resourceKind);
