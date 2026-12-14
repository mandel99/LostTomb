#include "commerce/OurCityResource.h"
#include "commerce/EmpireQueries.h"
#include "commerce/ResourceIds.h"

/* Complete PascalCase migration of Pharaoh.exe 0x00443820. The remapped
   resource intentionally remains selected for all subsequent records. */
uint32_t EmpireOurCityCanGetResource(
    const EmpireObjectRecord objects[EmpireObjectCount],
    uint32_t resourceKind)
{
    int32_t i;
    uint32_t remapped;
    for(i=0;i<EmpireObjectCount;++i){
        const EmpireObjectRecord *object=&objects[i];
        if(object->inUse!=0u&&object->kind==EmpireObjectCity&&object->cityType==EmpireCityOurs){
            remapped=1;
            switch(resourceKind){
            case Beer:resourceKind=Barley;break;
            case Linen:resourceKind=Flax;break;
            case Paint:resourceKind=Henna;break;
            case LuxuryGoods:resourceKind=Gems;break;
            case Pottery:resourceKind=Clay;break;
            case Weapons:resourceKind=Copper;break;
            case Chariots:resourceKind=Wood;break;
            case Papyrus:resourceKind=Reeds;break;
            default:remapped=0;break;
            }
            if(remapped!=0u&&EmpireTradeCitySellsResource(objects,resourceKind)!=0u)return 1;
            if(EmpireObjectCitySellsResource(objects,i,resourceKind)!=0u)return 1;
        }
    }
    return 0;
}
