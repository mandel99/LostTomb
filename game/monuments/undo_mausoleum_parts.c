#include "pharaoh/monuments/undo_mausoleum_parts.h"
#include <string.h>

/* 0x004DF2C0 */
void pharaoh_city_undo_reset_mausoleum_parts(const PharaohMausoleumUndoPartsBindings *c,int32_t building)
{
    int32_t first=building-c->buildings[building].subtype;
    const uint16_t invalid=0xffffu;
    const uint32_t ff=0xffu, three=3;
    for (int32_t i=0;i<116;i++) {
        uint8_t *part=(uint8_t *)&c->buildings[first+i];
        uint32_t code=c->part_definitions[i*0x34];
        uint32_t state=code<4?0xffffu:2u;
        memcpy(part+0x58,&state,4);
        memcpy(part+0x64,&ff,4);
        memcpy(part+0x60,&three,4);
        part[0x74]=1;
        memcpy(part+0x16,&invalid,2);
    }
    pharaoh_city_undo_mausoleum_images(c->images,building);
}
