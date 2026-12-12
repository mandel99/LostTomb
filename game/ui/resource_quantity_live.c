#include "pharaoh/ui/resource_quantity_live.h"
#include "pharaoh/commerce/resource_ids.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/commerce/storage_queries.h"
void pharaoh_ui_resource_quantity_text(PharaohResourceQuantityLive *c,int32_t id,int32_t resource,int32_t index,int32_t *length){
    int32_t entry;
    switch(resource){case ResourceGrain:entry=0;break;case ResourceMeat:entry=6;break;case ResourceLettuce:entry=4;break;case ResourceFigs:entry=2;break;case ResourcePottery:entry=8;break;case ResourceLinen:entry=12;break;case ResourceLuxuryGoods:entry=10;break;default:entry=14;break;}
    const PharaohBuildingTypeRecord *b=&c->buildings[id];int32_t amount;
    switch(b->building_type){
        case BuildingBazaar:case BuildingBazaarUp:amount=b->stock_slots[index];break;
        case BuildingGranary:case BuildingGranaryUp:amount=b->stock_slots[resource];break;
        case BuildingStorageYard:case BuildingStorageYardUp:amount=pharaoh_storageyard_resource_amount(c->buildings,id,resource);break;
        case BuildingStorageRoom:amount=pharaoh_storageyard_resource_amount(c->buildings,pharaoh_building_follow_link(c->buildings,id),resource);break;
        default:if(!b->house_size){pharaoh_text_select(c->selection,0x42,0x7e);return;}amount=b->house_inventory[index];break;
    }
    int32_t n=pharaoh_status_log_integer_to_text(c->integer_text,amount,0,0);*length=(int32_t)((uint32_t)*length+(uint32_t)n);
    for(unsigned i=0;;i++){char ch=c->integer_text[i];c->selected_text[i]=ch;if(!ch)break;}
    pharaoh_text_select(c->selection,0x42,entry+(amount==1?0x6f:0x6e));
}
