#include "pharaoh/commerce/our_city_resource.h"
#include "pharaoh/commerce/empire_queries.h"

/* Complete PascalCase migration of Pharaoh.exe 0x00443820. The remapped
   resource intentionally remains selected for all subsequent records. */
uint32_t pharaoh_empire_our_city_can_get_resource(
    const PharaohEmpireObjectRecord objects[PHARAOH_EMPIRE_OBJECT_COUNT],
    uint32_t resource_kind)
{
    int32_t i;
    uint32_t remapped;
    for(i=0;i<PHARAOH_EMPIRE_OBJECT_COUNT;++i){
        const PharaohEmpireObjectRecord *object=&objects[i];
        if(object->in_use!=0u&&object->kind==EmpireObjectCity&&object->city_type==EmpireCityOurs){
            remapped=1;
            switch(resource_kind){
            case 15:resource_kind=14;break;
            case 17:resource_kind=16;break;
            case 33:resource_kind=32;break;
            case 19:resource_kind=18;break;
            case 13:resource_kind=11;break;
            case 10:resource_kind=29;break;
            case 28:resource_kind=20;break;
            case 23:resource_kind=22;break;
            default:remapped=0;break;
            }
            if(remapped!=0u&&pharaoh_empire_trade_city_sells_resource(objects,resource_kind)!=0u)return 1;
            if(pharaoh_empire_object_city_sells_resource(objects,i,resource_kind)!=0u)return 1;
        }
    }
    return 0;
}
