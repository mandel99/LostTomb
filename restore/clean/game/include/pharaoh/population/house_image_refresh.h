#ifndef PHARAOH_POPULATION_HOUSE_IMAGE_REFRESH_H
#define PHARAOH_POPULATION_HOUSE_IMAGE_REFRESH_H

#include <stdint.h>

#include "pharaoh/map/building_tiles.h"

typedef struct PharaohHouseImageRefreshContext {
    const int32_t *refresh_enabled;           /* 0x00978D70 */
    const int32_t *house_id;                  /* 0x0078D838 */
    const PharaohBuildingTypeRecord *buildings;
    PharaohMapSurfaceContext *surface;        /* 0x0046CEA0 */
    const PharaohHouseImageData *images;
} PharaohHouseImageRefreshContext;

/* Complete typed C translation of Pharaoh.exe 0x004539A0: redraw the selected
   house (unless its merged BYTE +4 is set); 0 when refresh is off. */
int32_t pharaoh_house_refresh_selected_image(const PharaohHouseImageRefreshContext *c);

#endif
