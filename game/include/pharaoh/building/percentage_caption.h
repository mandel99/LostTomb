#ifndef PHARAOH_BUILDING_PERCENTAGE_CAPTION_H
#define PHARAOH_BUILDING_PERCENTAGE_CAPTION_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/building/record_leaf_queries.h"
#include "pharaoh/building/type_queries.h"

/* Uses the same native building pool and text binding as value caption. */
/* 0x004CA600 */
void pharaoh_building_select_percentage_caption(const PharaohBuildingCaptionBindings *c,int32_t building_id);
#endif
