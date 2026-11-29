#ifndef PHARAOH_COMMERCE_OUR_CITY_RESOURCE_H
#define PHARAOH_COMMERCE_OUR_CITY_RESOURCE_H

#include <stdint.h>

#include "pharaoh/commerce/empire_queries.h"

uint32_t pharaoh_empire_our_city_can_get_resource(
    const PharaohEmpireObjectRecord objects[PHARAOH_EMPIRE_OBJECT_COUNT],
    uint32_t resource_kind);

#endif
