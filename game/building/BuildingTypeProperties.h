#pragma once

#include <stdint.h>

/* What the game knows about one building type besides its model: a row of the
   native table 0x005D06DC, indexed by the building type. */
typedef struct BuildingTypeProperties {
    int32_t size;
    int32_t reserved;
    int32_t imageGroup;
    int32_t imageOffset;
    int32_t laborCategory; /* -1 when the building employs nobody */
} BuildingTypeProperties;

_Static_assert(sizeof(BuildingTypeProperties) == 20, "native building property row");
