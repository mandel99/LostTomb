#ifndef PHARAOH_MONUMENTS_UNDO_MAUSOLEUM_PARTS_H
#define PHARAOH_MONUMENTS_UNDO_MAUSOLEUM_PARTS_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/ui/city_undo_live.h"

typedef struct PharaohMausoleumUndoPartsBindings {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint8_t *part_definitions; /* 0x005E2AE4, stride 0x34 */
    PharaohMausoleumImageContext *images;
} PharaohMausoleumUndoPartsBindings;

/* 0x004DF2C0 */
void pharaoh_city_undo_reset_mausoleum_parts(const PharaohMausoleumUndoPartsBindings *c,int32_t building);
#endif
