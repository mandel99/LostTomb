#pragma once

#include <stdint.h>

#include "map/BuildingTiles.h"

typedef struct HouseImageRefreshContext {
    const int32_t *housesFrozen;             /* 0x00978D70 */
    const int32_t *houseId;                  /* 0x0078D838 */
    const BuildingTypeRecord *buildings;
    MapSurfaceContext *surface;        /* 0x0046CEA0 */
    const HouseImageData *images;
} HouseImageRefreshContext;

/* Complete typed C translation of Pharaoh.exe 0x004539A0: redraw the selected
   house (unless its merged BYTE +4 is set); 0 when refresh is off. */
int32_t HouseRefreshSelectedImage(const HouseImageRefreshContext *c);
