#include "ui/BuildingInfoIndustryLive.h"
#include "commerce/ResourceIds.h"
#include "population/FoodSupplyQuery.h"
#include "core/PercentageScale.h"
#include "core/StaticObjects.h"
#include <stddef.h>

_Static_assert(offsetof(BuildingTypeRecord,storageLinkAmount)==0x3c&&
    offsetof(BuildingTypeRecord,numWorkers)==0x40&&
    offsetof(BuildingTypeRecord,farmProgress)==0x54&&
    offsetof(BuildingTypeRecord,assignedWalkerCount)==0xa6&&
    offsetof(BuildingTypeRecord,farmLaborDays)==0xa7&&
    offsetof(BuildingTypeRecord,monumentLaborDays)==0xa8&&
    offsetof(BuildingTypeRecord,industryReserved)==0xab&&
    offsetof(BuildingTypeRecord,secondaryInputStock)==0xcc,
    "native industry WORD stocks/progress and BYTE work-camp/curse overlays");

static const StorageInfoDrawContext *Draw(const InfoIndustryLiveContext *c)
{ return c->content->drawing; }
static BuildingInfoLiveContext *Ui(const InfoIndustryLiveContext *c)
{ return Draw(c)->ui; }
static BuildingTypeRecord *Building(const InfoIndustryLiveContext *c)
{ return &Ui(c)->buildings[Ui(c)->window->buildingId]; }
static int32_t Add32(int32_t a,int32_t b)
{
    const uint32_t v=(uint32_t)a+(uint32_t)b;
    return v<=INT32_MAX?(int32_t)v:(int32_t)(v&INT32_MAX)-INT32_MAX-1;
}
static void Image(const InfoIndustryLiveContext *c,int32_t id,int32_t x,int32_t y)
{ (void)ImageDraw(Draw(c)->layout->innerPanel->drawing,id,x,y); }
static void Language(const InfoIndustryLiveContext *c,int32_t group,int32_t entry,int32_t x,int32_t y)
{
    UiTextDrawLanguage(Draw(c)->text,Draw(c)->fontBlack,group,entry,x,y,
        *Ui(c)->fontBlack,0,Ui(c)->window->x,Ui(c)->window->y);
}
static void line(const InfoIndustryLiveContext *c,int32_t group,int32_t entry,int32_t dy)
{ Language(c,group,entry,Ui(c)->window->x+32+*Ui(c)->textWidth,Ui(c)->window->y+dy); }
static void Multiline(const InfoIndustryLiveContext *c,int32_t group,int32_t entry,int32_t y)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoUiDrawMultiline(Draw(c)->layout,Draw(c)->wrapped,Draw(c)->fontBlack,
        group,entry,w->x+32,y,(w->widthBlocks-4)*16,*Ui(c)->fontBlack,0,w->x,w->y);
}
static void Number(const InfoIndustryLiveContext *c,int32_t value,const char *suffix,int32_t dy)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawNumber(Draw(c)->text,Draw(c)->fontBlack,value,'@',suffix,
        w->x+32+*Ui(c)->textWidth,w->y+dy,*Ui(c)->fontBlack,0,w->x,w->y);
}
static void Title(const InfoIndustryLiveContext *c,int32_t help,int32_t group,int32_t resource)
{
    BuildingInfoLiveState *w=Ui(c)->window;w->helpId=help;
    if(w->firstDraw){(void)NativeReturnZero();w->firstDraw=0;}
    PanelFrameDrawNative(Draw(c)->layout->outerPanel,w->x,w->y,w->widthBlocks,w->heightBlocks);
    if(resource!=ResourceNone)Image(c,Add32(*Ui(c)->resourceImages,resource),w->x+10,w->y+10);
    UiTextDrawCenteredLanguage(Draw(c)->text,Draw(c)->fontTitle,group,0,w->x,w->y+10,
        w->widthBlocks*16,*Ui(c)->fontTitle,0,w->x,w->y);
}
static void Inner(const InfoIndustryLiveContext *c,int32_t y,int32_t height)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoLayoutDrawInnerPanel(Draw(c)->layout,w->x+16,w->y+y,w->widthBlocks-2,height,w->x,w->y);
}
static void Workers(const InfoIndustryLiveContext *c)
{ Inner(c,136,4);InfoDrawEmployment(Draw(c),Ui(c)->window->y+142); }
static void Description(const InfoIndustryLiveContext *c,int32_t group)
{ Multiline(c,group,1,Ui(c)->window->y+Ui(c)->window->heightBlocks*16-113); }
static void NoRoad(const InfoIndustryLiveContext *c,int32_t y)
{ Multiline(c,69,25,y); }
static int32_t Staffing(const InfoIndustryLiveContext *c,int32_t base)
{
    const int32_t percent=Ui(c)->window->details.workerPercentage;
    return base+(percent>=100?0:percent>=75?1:percent>=50?2:percent>=25?3:4);
}
static int Halted(const InfoIndustryLiveContext *c,int32_t resource)
{ return c->players[*c->currentPlayer].resourcePermissions[resource]!=0; }
static int32_t Progress(const InfoIndustryLiveContext *c,int32_t maximum)
{
    /* SignedWORD*100 lies in[-3276800,3276700]. Even denominator-1 cannot
     * reach the Native IDIV overflow boundary; the status is always VALUE. */
    return ScaleValueToPercent(Building(c)->farmProgress,maximum).value;
}
static void Production(const InfoIndustryLiveContext *c,int32_t group,int32_t value,int32_t dy)
{
    *Ui(c)->textWidth=0;line(c,group,2,dy);Number(c,value,c->percentSuffix,dy);line(c,group,3,dy);
}
static void ProducerState(const InfoIndustryLiveContext *c,int32_t group,int32_t resource,
    int canBeBlighted,int32_t y)
{
    if(Ui(c)->window->details.roadAccess<1){NoRoad(c,y);return;}
    int32_t entry;
    if(Halted(c,resource))entry=4;
    else if(canBeBlighted&&Building(c)->industryCurseDays>=5)entry=11;
    else if(Building(c)->numWorkers<1)entry=5;
    else entry=Staffing(c,6);
    Multiline(c,group,entry,y);
}
static void WorkshopState(const InfoIndustryLiveContext *c,int32_t group,int32_t haltResource,
    int32_t noWorkers,int32_t noRaw,int32_t noRaw2,int32_t fullStaff)
{
    const int32_t y=Ui(c)->window->y+86;
    if(Ui(c)->window->details.roadAccess<1){NoRoad(c,y);return;}
    int32_t entry;
    if(haltResource!=0&&Halted(c,haltResource))entry=4;
    else if(Building(c)->numWorkers<1)entry=noWorkers;
    else if(noRaw>=0&&Building(c)->storageLinkAmount<1)entry=noRaw;
    else if(noRaw2>=0&&Building(c)->secondaryInputStock<1)entry=noRaw2;
    else entry=Staffing(c,fullStaff);
    Multiline(c,group,entry,y);
}
static void Stock(const InfoIndustryLiveContext *c,int32_t resource,int32_t group,int32_t entry,
    int32_t iconX,int32_t textX,int32_t dy,int32_t amount)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    Image(c,Add32(*Ui(c)->resourceImages,resource),w->x+iconX,w->y+dy-4);
    *Ui(c)->textWidth=0;Language(c,group,entry,w->x+textX,w->y+dy);
    InfoTextDrawAmount(Draw(c)->text,Draw(c)->fontBlack,Draw(c)->numberSuffix,8,10,
        amount<1?0:amount,w->x+textX+*Ui(c)->textWidth,w->y+dy,*Ui(c)->fontBlack,0);
}

/* Genuine adapters for the existing whole489240/508E00 query algorithms. */
static bool QueryIsFarm(void *data,int32_t id)
{ return BuildingIsFarm(Ui(data)->buildings,id)!=0; }
static bool QueryActiveOccupant(void *data,int32_t id)
{
    const InfoIndustryLiveContext *c=data;
    return (uint8_t)BuildingHasActiveOccupant(c->content->occupancy,id)!=0;
}
static void QueryRaw(void *data,int32_t help,int32_t resource,int32_t group,int32_t showsStock)
{ InfoIndustryDrawRawProducer(data,help,resource,group,showsStock); }
IndustryQueryContext InfoIndustryQueryContext(const InfoIndustryLiveContext *c)
{
    const IndustryQueryContext q={*c->month,*c->floodSeasonMonth,c->harvestMonths,
        Ui(c)->buildings,QueryIsFarm,QueryActiveOccupant,(void *)c};return q;
}
void InfoIndustryDrawQuarry(const InfoIndustryLiveContext *c,int32_t resource)
{
    const QuarryDrawContext q={95,QueryRaw,(void *)c};
    DrawQuarry(&q,resource);
}
/* Whole505C40. The historical floodplain label uses actual4894A0 occupancy;
 * it is not replaced by a terrain-bit test. */
void InfoIndustryDrawFarmCrop(const InfoIndustryLiveContext *c,int32_t group)
{
    BuildingInfoLiveContext *u=Ui(c);
    const IndustryQueryContext q=InfoIndustryQueryContext(c);
    const int32_t month=FarmNextHarvestMonth(&q,u->window->buildingId);
    if(month>=0) {
        *u->textWidth=0;int32_t entry=14;
        if((uint8_t)BuildingHasActiveOccupant(c->content->occupancy,u->window->buildingId))
            {entry=2;group=177;}
        line(c,group,entry,u->window->heightBlocks*16-158);
        line(c,160,month,u->window->heightBlocks*16-158);
    }
    if((uint8_t)BuildingIsCropFarm(u->buildings,u->window->buildingId)) {
        *u->textWidth=0;
        const int32_t entry=FarmHasWaterAccess(u->buildings,u->window->buildingId)?0:1;
        line(c,177,entry,u->window->heightBlocks*16-143);
    }
}
void InfoIndustryDrawFarm(const InfoIndustryLiveContext *c,int32_t help,int32_t resource,int32_t group)
{
    Title(c,help,group,resource);Production(c,group,OverlayFarmProgressPercent(Ui(c)->buildings,Ui(c)->window->buildingId,*c->farmProgressMax),44);
    line(c,112,12,44);
    const int32_t fertility=FoodSupplyFarmQuality(c->food,Ui(c)->window->buildingId);
    Number(c,fertility,c->percentSuffix,44);line(c,112,13,44);
    ProducerState(c,group,resource,1,Ui(c)->window->y+70);
    Inner(c,136,4);InfoDrawFarmWorkers(c->content,Ui(c)->window->y+142);
    InfoIndustryDrawFarmCrop(c,group);Description(c,group);
}
void InfoIndustryDrawRawProducer(const InfoIndustryLiveContext *c,
    int32_t help,int32_t resource,int32_t group,int32_t showsStock)
{
    Title(c,help,group,resource);
    if(showsStock){*Ui(c)->textWidth=0;line(c,group,2,44);
        Number(c,Building(c)->storageLinkAmount,Draw(c)->employeeSuffix,44);line(c,group,3,44);}
    else Production(c,group,Progress(c,200),44);
    ProducerState(c,group,resource,0,Ui(c)->window->y+70);Workers(c);Description(c,group);
}
void InfoIndustryDrawWorkshop(const InfoIndustryLiveContext *c,int32_t help,int32_t product,
    int32_t group,int32_t raw,int32_t raw2,int32_t haltResource)
{
    Title(c,help,group,product);Production(c,group,Progress(c,400),40);
    Stock(c,raw,group,raw2!=0?13:12,32,60,60,Building(c)->storageLinkAmount);
    if(raw2!=0)Stock(c,raw2,group,14,230,260,60,Building(c)->secondaryInputStock);
    WorkshopState(c,group,haltResource,5,11,raw2!=0?12:-1,6);Workers(c);
}
static void Guild(const InfoIndustryLiveContext *c,int32_t group,int32_t resource,int32_t noRaw)
{ Title(c,363,group,resource);WorkshopState(c,group,ResourceNone,5,noRaw,-1,6);Workers(c); }

void InfoIndustryDrawWorkCamp(const InfoIndustryLiveContext *c)
{
    Title(c,8,179,ResourceNone);const int32_t y=Ui(c)->window->y+56;
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,y);
    else if(Building(c)->numWorkers<1)Multiline(c,179,2,y);
    else {
        const int32_t entry=Building(c)->assignedWalkerCount==0?3:
            4+(Building(c)->farmLaborDays!=0)+2*(Building(c)->monumentLaborDays!=0);
        Multiline(c,179,entry,y);
    }
    Inner(c,136,6);InfoDrawEmployment(Draw(c),Ui(c)->window->y+138);
    Multiline(c,179,1,Ui(c)->window->y+Ui(c)->window->heightBlocks*16-105);
}
void InfoIndustryDrawBarleyFarm(const InfoIndustryLiveContext *c) { InfoIndustryDrawFarm(c,89,Barley,181); }
void InfoIndustryDrawGrainFarm(const InfoIndustryLiveContext *c) { InfoIndustryDrawFarm(c,89,Grain,112); }
void InfoIndustryDrawLettuceFarm(const InfoIndustryLiveContext *c) { InfoIndustryDrawFarm(c,90,Lettuce,113); }
void InfoIndustryDrawFlaxFarm(const InfoIndustryLiveContext *c) { InfoIndustryDrawFarm(c,91,Flax,115); }
void InfoIndustryDrawHennaFarm(const InfoIndustryLiveContext *c) { InfoIndustryDrawFarm(c,91,Henna,306); }
void InfoIndustryDrawReedGatherer(const InfoIndustryLiveContext *c)
{
    Title(c,94,116,Reeds);Stock(c,22,116,2,32,60,54,Building(c)->storageLinkAmount);
    ProducerState(c,116,Reeds,1,Ui(c)->window->y+70);Workers(c);Description(c,116);
}
void InfoIndustryDrawCattleRanch(const InfoIndustryLiveContext *c)
{
    Title(c,360,117,Meat);Production(c,112,Progress(c,400),44);
    Stock(c,9,23,9,32,60,100,Building(c)->storageLinkAmount);
    ProducerState(c,117,Meat,1,Ui(c)->window->y+70);Workers(c);Description(c,117);
}
void InfoIndustryDrawStoneQuarry(const InfoIndustryLiveContext *c) { InfoIndustryDrawRawProducer(c,95,PlainStone,118,0); }
void InfoIndustryDrawGoldMine(const InfoIndustryLiveContext *c) { InfoIndustryDrawRawProducer(c,93,Gold,162,0); }
void InfoIndustryDrawCopperMine(const InfoIndustryLiveContext *c) { InfoIndustryDrawRawProducer(c,93,Copper,193,0); }
void InfoIndustryDrawGemstoneMine(const InfoIndustryLiveContext *c) { InfoIndustryDrawRawProducer(c,361,Gems,163,0); }
void InfoIndustryDrawClayPit(const InfoIndustryLiveContext *c) { InfoIndustryDrawRawProducer(c,92,Clay,121,0); }
void InfoIndustryDrawBrewery(const InfoIndustryLiveContext *c) { InfoIndustryDrawWorkshop(c,96,15,122,14,0,Beer); }
void InfoIndustryDrawWeaver(const InfoIndustryLiveContext *c) { InfoIndustryDrawWorkshop(c,60,17,123,16,0,Linen); }
void InfoIndustryDrawWeaponsmith(const InfoIndustryLiveContext *c) { InfoIndustryDrawWorkshop(c,98,10,124,29,0,Weapons); }
void InfoIndustryDrawCarpentersGuild(const InfoIndustryLiveContext *c) { InfoIndustryDrawWorkshop(c,363,20,171,20,0,ResourceNone); }
void InfoIndustryDrawBricklayersGuild(const InfoIndustryLiveContext *c) { Guild(c,172,Bricks,-1); }
void InfoIndustryDrawStonemasonsGuild(const InfoIndustryLiveContext *c) { Guild(c,173,PlainStone,11); }
void InfoIndustryDrawArtisansGuild(const InfoIndustryLiveContext *c)
{
    Title(c,472,312,ResourceNone);*Ui(c)->textWidth=0;
    Stock(c,33,312,10,32,60,60,Building(c)->storageLinkAmount);
    Stock(c,11,312,11,230,260,60,Building(c)->secondaryInputStock);
    WorkshopState(c,312,ResourceNone,2,8,9,3);Workers(c);
}
void InfoIndustryDrawHuntingLodge(const InfoIndustryLiveContext *c)
{
    Title(c,359,154,ResourceNone);Stock(c,8,154,13,32,60,60,Building(c)->storageLinkAmount);
    WorkshopState(c,154,GameMeat,5,11,-1,6);Workers(c);
}
void InfoIndustryDrawWaterLift(const InfoIndustryLiveContext *c)
{
    Title(c,59,107,ResourceNone);const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawCenteredLanguage(Draw(c)->text,Draw(c)->fontBlack,13,1,w->x,
        w->y+w->heightBlocks*16-24,w->widthBlocks*16,*Ui(c)->fontBlack,0,w->x,w->y);
    const int32_t y=w->y+w->heightBlocks*16-193;
    if(w->details.roadAccess<1)NoRoad(c,y);
    else Multiline(c,107,Building(c)->farmWaterAccess==0?3:Building(c)->numWorkers<1?2:1,y);
    Workers(c);
}
void InfoIndustryDrawWaterSupply(const InfoIndustryLiveContext *c)
{
    Title(c,61,108,ResourceNone);const BuildingInfoLiveState *w=Ui(c)->window;
    const int32_t y=w->y+w->heightBlocks*16-193;
    if(w->details.roadAccess<1)NoRoad(c,y);else Multiline(c,108,7-Building(c)->numWorkers,y);
    Workers(c);
}
void InfoIndustryDrawWell(const InfoIndustryLiveContext *c)
{
    Title(c,62,109,ResourceNone);
    const int32_t houses=MapHousesWaterInRadius(c->houseWater,Ui(c)->window->buildingId,2);
    Multiline(c,109,houses==1?2:houses==2?3:1,Ui(c)->window->y+Ui(c)->window->heightBlocks*16-126);
}
