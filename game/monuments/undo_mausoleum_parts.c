#include "pharaoh/monuments/undo_mausoleum_parts.h"
#include <string.h>

/* 0x004DF2C0 */
void pharaoh_city_undo_reset_mausoleum_parts(const PharaohMausoleumUndoPartsBindings *c,int32_t building)
{
    int32_t first=building-c->buildings[building].subtype;
    for (int32_t i=0;i<116;i++) {
        PharaohBuildingTypeRecord *part=&c->buildings[first+i];
        uint32_t code=c->part_definitions[i*0x34];
        part->monument_stage=code<4?0xffff:2;
        part->complex_progress_flags=0xffu;
        part->monument_is_root=3; /* the undo stores 3 in every part's root cell */
        part->mausoleum_completion_shown=1;
        part->runtime_value_016=-1;
    }
    pharaoh_city_undo_mausoleum_images(c->images,building);
}
