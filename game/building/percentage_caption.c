#include "pharaoh/building/percentage_caption.h"
#include <string.h>
#include "pharaoh/building/type_queries.h"

/* 0x004CA600 */
void pharaoh_building_select_percentage_caption(const PharaohBuildingCaptionBindings *c,int32_t building_id)
{
    const PharaohBuildingTypeRecord *b=(const PharaohBuildingTypeRecord *)(const void *)c->buildings+building_id;
    int32_t entry=0x88;
    if (b->house_size!=0) {
        int32_t value=b->house_malaria_risk;
        value/=10;
        if (value>=85) entry=0x8c;
        else if (value>=60) entry=0x8b;
        else if (value>=45) entry=0x8a;
        else if (value>=1) entry=0x89;
    }
    pharaoh_text_select(c->text,0x42,entry);
}
