#include "commerce/OurCityResource.h"
#include "commerce/EmpireQueries.h"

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
            case 15:resourceKind=14;break;
            case 17:resourceKind=16;break;
            case 33:resourceKind=32;break;
            case 19:resourceKind=18;break;
            case 13:resourceKind=11;break;
            case 10:resourceKind=29;break;
            case 28:resourceKind=20;break;
            case 23:resourceKind=22;break;
            default:remapped=0;break;
            }
            if(remapped!=0u&&EmpireTradeCitySellsResource(objects,resourceKind)!=0u)return 1;
            if(EmpireObjectCitySellsResource(objects,i,resourceKind)!=0u)return 1;
        }
    }
    return 0;
}
