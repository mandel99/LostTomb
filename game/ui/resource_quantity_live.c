#include "pharaoh/ui/resource_quantity_live.h"
#include "pharaoh/commerce/storage_queries.h"
static int32_t word_at(const PharaohBuildingTypeRecord *b,int32_t offset){const uint8_t *p=(const uint8_t *)b+offset;return (int16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
void pharaoh_ui_resource_quantity_text(PharaohResourceQuantityLive *c,int32_t id,int32_t resource,int32_t index,int32_t *length){
    int32_t entry;
    switch(resource){case 1:entry=0;break;case 2:entry=6;break;case 3:entry=4;break;case 6:entry=2;break;case 13:entry=8;break;case 17:entry=12;break;case 19:entry=10;break;default:entry=14;break;}
    const PharaohBuildingTypeRecord *b=&c->buildings[id];int32_t amount;
    switch(b->building_type){
        case 0x46:case 0xbe:amount=word_at(b,0x56+2*index);break;
        case 0x47:case 0xbf:amount=word_at(b,0x56+2*resource);break;
        case 0x48:case 0xc1:amount=pharaoh_storageyard_resource_amount(c->buildings,id,resource);break;
        case 0x49:amount=pharaoh_storageyard_resource_amount(c->buildings,pharaoh_building_follow_link(c->buildings,id),resource);break;
        default:if(!b->house_size){pharaoh_text_select(c->selection,0x42,0x7e);return;}amount=word_at(b,0x54+2*index);break;
    }
    int32_t n=pharaoh_status_log_integer_to_text(c->integer_text,amount,0,0);*length=(int32_t)((uint32_t)*length+(uint32_t)n);
    for(unsigned i=0;;i++){char ch=c->integer_text[i];c->selected_text[i]=ch;if(!ch)break;}
    pharaoh_text_select(c->selection,0x42,entry+(amount==1?0x6f:0x6e));
}
