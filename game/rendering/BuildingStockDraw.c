#include "rendering/BuildingStockDraw.h"
#include "building/BuildingTypeIds.h"
#include <stddef.h>

_Static_assert(offsetof(BuildingTypeRecord,buildingType)==0x10 &&
    offsetof(BuildingTypeRecord,loadsStoredRender)==0x3c &&
    offsetof(BuildingTypeRecord,industryOrientation)==0xaa &&
    offsetof(BuildingTypeRecord,secondaryInputStock)==0xcc,
    "native workshop-stock fields");

enum StockGroup {StockSchool=329,StockSenet=467,StockMortuary=468,
    StockPotter=469,StockRecruiter=470,StockWood=471,StockWeapons=472,
    StockReeds=473,StockMeat=474,StockPapyrus=475,StockClay=476,
    StockBarley=477,StockFlax=478,StockLinen=479,StockLampsOil=738,
    StockLampsClay=739,StockPaint=740,StockArtisans=744};

static void Stock(BuildingStockDrawContext *c,int32_t level,
    int32_t maximum,int32_t group,int32_t x,int32_t y,int32_t dx,int32_t dy)
{
    if(level<0)return;if(level>maximum)level=maximum;
    (void)ImageDraw(c->draw,
        (int32_t)c->groups[group].firstImage+level,x+dx,y+dy);
}

void BuildingDrawStock(BuildingStockDrawContext *c,
    int32_t id,int32_t x,int32_t y)
{
    const BuildingTypeRecord *b=&c->buildings[id];
    int32_t first=(b->loadsStoredRender-100)/100;
    int32_t second=(b->secondaryInputStock-100)/100;
    switch(b->buildingType){
    case SenetHouse:Stock(c,first,2,StockSenet,x,y,107,5);break;
    case Mortuary:Stock(c,first,4,StockMortuary,x,y,49,16);break;
    case ScribalSchool:Stock(c,first,2,StockSchool,x,y,28,15);break;
    case Library:Stock(c,first,2,StockSchool,x,y,61,-13);break;
    case Shipwright:if(first>=0){static const int16_t places[4][2]={{70,25},{120,-25},{90,10},{40,-5}};int32_t view=b->industryOrientation-(int32_t)*c->orientation/2;if(view<0)view+=4;Stock(c,first,4,StockWood,x,y,places[view][0],places[view][1]);}break;
    case Recruiter:Stock(c,first,1,StockRecruiter,x,y,131,2);Stock(c,second,1,StockFlax,x,y,74,10);break;
    case WoodCutter:Stock(c,first,4,StockWood,x,y,65,3);break;
    case Brewery:Stock(c,first,2,StockBarley,x,y,43,-1);break;
    case Weaver:Stock(c,first,1,StockLinen,x,y,41,1);break;
    case Weaponsmith:Stock(c,first,1,StockWeapons,x,y,69,19);break;
    case Jeweler:Stock(c,first,1,StockPotter,x,y,63,-1);break;
    case Potter:Stock(c,first,1,StockClay,x,y,65,20);break;
    case HuntingLodge:Stock(c,first,4,StockMeat,x,y,61,13);break;
    case CarpentersGuild:Stock(c,first,4,StockWood,x,y,41,8);break;
    case CattleRanch:Stock(c,first,1,StockReeds,x,y,38,7);break;
    case ReedGatherer:Stock(c,first,4,StockPapyrus,x,y,34,17);break;
    case PapyrusMaker:Stock(c,first,4,StockPapyrus,x,y,35,4);break;
    case Brickworks:Stock(c,second,1,StockReeds,x,y,91,2);Stock(c,first,1,StockClay,x,y,52,-17);break;
    case ChariotMaker:Stock(c,first,4,StockWood,x,y,166,-23);break;
    case Zoo:Stock(c,first,2,StockMeat,x,y,200,-10);Stock(c,second,2,StockReeds,x,y,220,10);break;
    case Caesareum:Stock(c,second,4,StockClay,x,y,1,7);Stock(c,first,4,StockArtisans,x,y,46,12);break;
    case Lighthouse:Stock(c,second,1,StockLampsOil,x,y,50,20);Stock(c,first,1,StockLampsClay,x,y,15,8);break;
    case SmallRoyalTomb:Stock(c,first,1,StockPaint,x,y,45,25);break;
    default:break;
    }
}
