#include "ui/BuildingInfoMonumentsLive.h"
#include "commerce/ResourceIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include "core/PercentageScale.h"
#include "runtime/TextLoading.h"
#include "monuments/RoyalTombQueries.h"
#include <stddef.h>
#include <string.h>
#include "simulation/FloodStateIds.h"
#include "walker/WalkerMotionIds.h"
#include "walker/WalkerTypeIds.h"

static const StorageInfoDrawContext *Draw(const InfoMonumentsLiveContext *c)
{ return c->drawing; }
static BuildingInfoLiveContext *Ui(const InfoMonumentsLiveContext *c)
{ return Draw(c)->ui; }
static BuildingTypeRecord *Building(const InfoMonumentsLiveContext *c)
{ return &Ui(c)->buildings[Ui(c)->window->buildingId]; }
static int32_t Signed32(uint32_t v)
{ return v<=INT32_MAX?(int32_t)v:(int32_t)(v&INT32_MAX)-INT32_MAX-1; }
static int32_t Add32(int32_t a,int32_t b)
{ return Signed32((uint32_t)a+(uint32_t)b); }
static void Image(const InfoMonumentsLiveContext *c,int32_t id,int32_t x,int32_t y)
{ (void)ImageDraw(Draw(c)->layout->innerPanel->drawing,id,x,y); }
static void Language(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,int32_t x,int32_t y)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawLanguage(Draw(c)->text,Draw(c)->fontBlack,group,entry,x,y,*Ui(c)->fontBlack,0,w->x,w->y);
}
static void Multiline(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoUiDrawMultiline(Draw(c)->layout,Draw(c)->wrapped,Draw(c)->fontBlack,group,entry,x,y,width,*Ui(c)->fontBlack,0,w->x,w->y);
}
static void Text(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,int32_t dy)
{ Multiline(c,group,entry,Ui(c)->window->x+32,Ui(c)->window->y+dy,(Ui(c)->window->widthBlocks-4)*16); }
static void Number(const InfoMonumentsLiveContext *c,int32_t value,const char *suffix,int32_t x,int32_t y)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawNumber(Draw(c)->text,Draw(c)->fontBlack,value,'@',suffix,x,y,*Ui(c)->fontBlack,0,w->x,w->y);
}
static void Frame(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    PanelFrameDrawNative(Draw(c)->layout->outerPanel,w->x,w->y,w->widthBlocks,w->heightBlocks);
    UiTextDrawCenteredLanguage(Draw(c)->text,Draw(c)->fontTitle,group,entry,w->x,w->y+10,w->widthBlocks*16,*Ui(c)->fontTitle,0,w->x,w->y);
}
static void Start(const InfoMonumentsLiveContext *c,int32_t help,int32_t group)
{
    BuildingInfoLiveState *w=Ui(c)->window;w->helpId=help;
    if(w->firstDraw){(void)NativeReturnZero0047d350();w->firstDraw=0;}
    Frame(c,group,0);
}
static void Workers(const InfoMonumentsLiveContext *c)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    InfoLayoutDrawInnerPanel(Draw(c)->layout,w->x+16,w->y+136,w->widthBlocks-2,4,w->x,w->y);
    InfoDrawEmployment(Draw(c),Ui(c)->window->y+142);
}
static void NoRoad(const InfoMonumentsLiveContext *c,int32_t dy)
{ Text(c,69,25,dy); }
static void Described(const InfoMonumentsLiveContext *c,int32_t help,int32_t group)
{ Start(c,help,group);Text(c,group,1,Ui(c)->window->heightBlocks*16-158); }

/* Existing full algorithms, shared without duplicate Native owners. */
void InfoMonumentsDrawBullfightSchool(const InfoMonumentsLiveContext *c)
{ InfoServicesDrawPerformerSchool(c->services,78); }
void InfoMonumentsDrawFigFarm(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawFarm(c->industry,90,Figs,183); }
void InfoMonumentsDrawPomegranateFarm(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawFarm(c->industry,90,Pomegranates,114); }
void InfoMonumentsDrawChickpeaFarm(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawFarm(c->industry,90,Chickpeas,182); }
void InfoMonumentsDrawWoodCutter(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawRawProducer(c->industry,94,Wood,120,1); }
void InfoMonumentsDrawPapyrusMaker(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,97,23,190,22,0,Papyrus); }
void InfoMonumentsDrawLampMaker(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,473,34,314,31,13,Lamps); }
void InfoMonumentsDrawPaintMaker(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,470,33,313,32,0,Paint); }
void InfoMonumentsDrawChariotMaker(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,98,28,185,20,0,Wood); }
void InfoMonumentsDrawBrickworks(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,364,12,180,11,9,Bricks); }
void InfoMonumentsDrawJeweler(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,99,19,125,18,0,LuxuryGoods); }
void InfoMonumentsDrawPotter(const InfoMonumentsLiveContext *c)
{ InfoIndustryDrawWorkshop(c->industry,1,13,126,11,0,Pottery); }

/* Whole4FFA20..500530 military-building branches. */
void InfoMonumentsDrawFort(const InfoMonumentsLiveContext *c)
{
    const int32_t formation=Ui(c)->window->formationId;
    Start(c,37,89);Text(c,89,Ui(c)->formations[formation].cursedBySeth!=0?1:2,Ui(c)->window->heightBlocks*16-158);
}
void InfoMonumentsDrawMudGatehouse(const InfoMonumentsLiveContext *c)
{ Described(c,85,90); }
void InfoMonumentsDrawBrickGatehouse(const InfoMonumentsLiveContext *c)
{ Described(c,85,167); }
void InfoMonumentsDrawClayGatehouse(const InfoMonumentsLiveContext *c)
{ Described(c,85,168); }
void InfoMonumentsDrawRoadblock(const InfoMonumentsLiveContext *c)
{ Described(c,358,155); }
static void DrawTowerText(const InfoMonumentsLiveContext *c,int32_t group,int32_t dy)
{
    Start(c,85,group);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,dy);
    else Text(c,group,Building(c)->numWorkers<1?2:Building(c)->walkerId<1?4:3,dy);
}
void InfoMonumentsDrawMudTower(const InfoMonumentsLiveContext *c)
{ DrawTowerText(c,91,56);Workers(c); }
void InfoMonumentsDrawBrickTower(const InfoMonumentsLiveContext *c)
{ DrawTowerText(c,169,56);Workers(c); }
void InfoMonumentsDrawClayTower(const InfoMonumentsLiveContext *c)
{ DrawTowerText(c,170,50);Text(c,170,1,220);Workers(c); }
void InfoMonumentsDrawMilitaryAcademy(const InfoMonumentsLiveContext *c)
{
    Start(c,88,135);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,56);
    else Text(c,135,Building(c)->numWorkers<1?2:Building(c)->numWorkers<Draw(c)->models[Building(c)->buildingType].laborers?1:3,56);
    Workers(c);
}
static void RecruiterStock(const InfoMonumentsLiveContext *c,int32_t resource,int32_t loads,
    int32_t one,int32_t more,int32_t iconY,int32_t textY)
{
    const BuildingInfoLiveState *w=Ui(c)->window;const int32_t items=loads/100;
    Image(c,Add32(*Ui(c)->resourceImages,resource),w->x+30,w->y+iconY);
    *Ui(c)->textWidth=0;Number(c,items,Draw(c)->numberSuffix,w->x+58,w->y+textY);
    Language(c,136,items==1?one:more,w->x+58+*Ui(c)->textWidth,w->y+textY);
}
void InfoMonumentsDrawRecruiter(const InfoMonumentsLiveContext *c)
{
    Start(c,88,136);RecruiterStock(c,Weapons,Building(c)->storageLinkAmount,15,2,38,44);
    if(Building(c)->secondaryInputStock!=0)RecruiterStock(c,Chariots,Building(c)->secondaryInputStock,14,13,64,70);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,90);
    else {
        const BuildingTypeRecord *b=Building(c);int32_t entry;
        if(b->numWorkers<1)entry=3;else if(Ui(c)->window->hasAcademy==0)entry=4;
        else {const int32_t p=Ui(c)->window->details.workerPercentage;entry=(b->storageLinkAmount<1?5:9)+(p>=100?0:p>=66?1:p>=33?2:3);}
        Text(c,136,entry,90);
    }
    Workers(c);
}

_Static_assert(offsetof(BuildingTypeRecord,farmProgress)==0x54&&
    offsetof(BuildingTypeRecord,runtimeValueB4)==0xb4&&
    offsetof(BuildingTypeRecord,shipwrightBoatId)==0xb6&&
    offsetof(BuildingTypeRecord,linkedFerryBuildingId)==0xc4,
    "native shipyard progress/order/boat and ferry link fields");
static int32_t HasRoad(const InfoMonumentsLiveContext *c,int32_t id)
{
    const BuildingTypeRecord *b=&Ui(c)->buildings[id];
    return MapHasRoadAccess(c->roadAccess,b->x,b->y,b->size);
}
static int32_t BoatNeeded(const InfoMonumentsLiveContext *c,int32_t *type)
{
    return ShipwrightBoatNeeded((BuildingTypeRecord *)Ui(c)->buildings,Ui(c)->walkers,type);
}
static int32_t ShipwrightState(const InfoMonumentsLiveContext *c)
{
    const int32_t order=Building(c)->runtimeValueB4;
    switch(order&0xf000) {
    case 0: {
        int32_t needed;
        if(BoatNeeded(c,&needed)==0)return 4;
        return Building(c)->storageLinkAmount<100&&needed!=25?9:-1;
    }
    case 0x1000: {
        /* Signed WORD*100/160 cannot encounter an IDIV fault. */
        const int32_t progress=ScaleValueToPercent(Building(c)->farmProgress,160).value;
        const BuildingInfoLiveState *w=Ui(c)->window;
        *Ui(c)->textWidth=0;Language(c,100,2,w->x+32,w->y+62);
        Number(c,progress,c->industry->percentSuffix,w->x+32+*Ui(c)->textWidth,w->y+62);
        Language(c,100,3,w->x+32+*Ui(c)->textWidth,w->y+62);
        return Building(c)->storageLinkAmount<100&&(order&0xfff)!=25?9:5;
    }
    case 0x2000:return Building(c)->storageLinkAmount<1?10:6;
    default:return -1;
    }
}
/* Full replacements of the old semantic ship emitters at502F70..503C00.
 * All children draw/query the actual shared state. No emit fallback. */
void InfoMonumentsDrawShipwright(const InfoMonumentsLiveContext *c)
{
    Start(c,82,100);const BuildingInfoLiveState *w=Ui(c)->window;
    Image(c,Add32(*Ui(c)->resourceImages,20),w->x+30,w->y+38);
    *Ui(c)->textWidth=0;Language(c,100,7,w->x+58,w->y+44);
    const int32_t stock=Building(c)->storageLinkAmount;
    InfoTextDrawAmount(Draw(c)->text,Draw(c)->fontBlack,Draw(c)->numberSuffix,8,10,
        stock<1?0:stock,w->x+58+*Ui(c)->textWidth,w->y+44,*Ui(c)->fontBlack,0);
    if(w->details.roadAccess<1)NoRoad(c,62);
    else {const int32_t entry=ShipwrightState(c);if(entry>=0)Multiline(c,100,entry,w->x+32,w->y+86,(w->widthBlocks-6)*16);}
    Workers(c);
}
void InfoMonumentsDrawDock(const InfoMonumentsLiveContext *c)
{
    Start(c,83,101);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,56);
    else {const int32_t p=Ui(c)->window->details.workerPercentage;
        Text(c,101,(Building(c)->runtimeValueB4==0?6:2)+(p<1?0:p<50?1:p<75?2:3),56);}
    Workers(c);
}
void InfoMonumentsDrawFishingWharf(const InfoMonumentsLiveContext *c)
{
    Start(c,84,102);Image(c,Add32(*Ui(c)->resourceImages,7),Ui(c)->window->x+10,Ui(c)->window->y+10);
    if(Ui(c)->window->details.roadAccess<1)NoRoad(c,56);
    else {
        const int32_t boat=Building(c)->runtimeValueB4;int32_t entry;
        if(c->industry->players[*c->industry->currentPlayer].resourcePermissions[7]!=0)entry=9;
        else if(boat<1)entry=2;
        else switch(Ui(c)->walkers[boat].actionState) {
            case FishingBoatActionSailing:entry=3;break;case FishingBoatActionFishing:entry=4;break;case FishingBoatActionToWharf:entry=5;break;
            case FishingBoatActionReturning:entry=7;break;case FishingBoatActionUnloading:entry=*c->mapSweepCountdown<1?6:10;break;
            default:entry=8;break;
        }
        Text(c,102,entry,56);
    }
    Workers(c);
}
static void Wharf(const InfoMonumentsLiveContext *c,int32_t help,int32_t group)
{ Start(c,help,group);if(HasRoad(c,Ui(c)->window->buildingId)==0)NoRoad(c,40);Text(c,group,1,76);Workers(c); }
void InfoMonumentsDrawTransportWharf(const InfoMonumentsLiveContext *c)
{ Wharf(c,357,174); }
void InfoMonumentsDrawWarshipWharf(const InfoMonumentsLiveContext *c)
{ Wharf(c,356,175); }
void InfoMonumentsDrawFerry(const InfoMonumentsLiveContext *c)
{
    BuildingInfoLiveState *w=Ui(c)->window;w->helpId=58;w->firstDraw=0;
    const int32_t other=Building(c)->linkedFerryBuildingId;Frame(c,159,0);
    if(HasRoad(c,w->buildingId)==0)NoRoad(c,60);
    else {
        int32_t entry;
        if(other<1)entry=1;else if(HasRoad(c,other)==0)entry=2;
        else entry=Ui(c)->buildings[other].numWorkers!=0?-1:3;
        if(entry>=0)Text(c,159,entry,60);
    }
    Workers(c);
}

_Static_assert(sizeof(InfoMonumentPlayerRecord)==0x49d8&&
    offsetof(InfoMonumentPlayerRecord,stockpiled)==0x2a88&&
    offsetof(InfoMonumentPlayerRecord,sphinxStage)==0x433a&&
    offsetof(InfoMonumentPlayerRecord,monumentBuildings)==0x473c&&
    offsetof(InfoMonumentPlayerRecord,available)==0x48f0,"native monument player bank");
_Static_assert(sizeof(InfoMonumentTextResources)==8&&sizeof(InfoScriptedMonumentReport)==32&&
    sizeof(InfoLibraryReport)==56&&sizeof(InfoAbuSimbelReport)==16&&
    sizeof(InfoMausoleumReport)==48&&offsetof(BuildingTypeRecord,runtimeValue016)==0x16&&
    offsetof(BuildingTypeRecord,monumentStage)==0x58&&
    offsetof(BuildingTypeRecord,royalTombProgress)==0x60,
    "native monument report extents and signed sequence/part-stage overlays");
static const InfoMonumentPlayerRecord *MonumentPlayer(const InfoMonumentsLiveContext *c)
{ return &c->players[*c->currentPlayer]; }
static uint8_t ResourceUnavailable(const InfoMonumentsLiveContext *c,int32_t resource,int32_t amount)
{ return MonumentResourceUnavailable(MonumentPlayer(c)->available,MonumentPlayer(c)->stockpiled,resource,amount); }
/* Whole4F5580. The default only clears AL; all Native UI consumers test AL. */
__declspec(noinline) uint8_t InfoMonumentsGuildServes(const InfoMonumentsLiveContext *c,int32_t guild,int32_t definition)
{
    const int32_t *resources;int32_t count;
    static const int32_t carpenter[]={20},bricklayer[]={12},stonemason[]={PlainStone,Limestone,Granite,Sandstone,Lamps},artisan[]={Paint,Clay};
    switch(guild){case CarpentersGuild:resources=carpenter;count=1;break;case BricklayersGuild:resources=bricklayer;count=1;break;
        case StonemasonsGuild:resources=stonemason;count=5;break;case ArtisansGuild:resources=artisan;count=2;break;default:return 0;}
    for(int32_t i=0;i<count;++i)if(MonumentDefinitionUsesResource(c->definitions,definition,resources[i]))return 1;
    return 0;
}
/* Whole4F5BD0, including genuine whole progress children and local reports. */
__declspec(noinline) uint8_t InfoMonumentsNeedsResource(const InfoMonumentsLiveContext *c,int32_t id,int32_t resource)
{
    const int32_t type=Ui(c)->buildings[id].buildingType;
    if(type==Pyramid) {
        PyramidProgressReport report;PyramidBuildProgressReport(c->pyramid,id,&report);
        switch(*c->pyramid->style) {
        case PyramidStyleBent:case PyramidStylePyramid:return resource==Limestone?report.casingRemaining>0:resource==PlainStone&&report.mainRemaining>0;
        case PyramidStyleMudbrick:return resource==Limestone?report.casingRemaining>0:resource==Bricks&&report.mainRemaining>0;
        case PyramidStyleStepped:return resource==PlainStone&&(report.mainRemaining>0||report.casingRemaining>0);
        case PyramidStyleMastaba:return resource==Bricks&&(report.mainRemaining>0||report.casingRemaining>0);
        default:return 0;
        }
    }
    if(type==SunTemple&&resource==Sandstone){int32_t report[14];(void)SunTempleProgress(c->complex,id,report);return report[11]!=0;}
    if(type==Mausoleum&&resource==Sandstone){int32_t report[12];(void)MausoleumProgress(c->complex,id,report);return report[7]!=0;}
    return 0;
}
/* Whole4F56D0. Its historical 'can build next/available' name obscured that
 * Native returns1 for a currently needed material blocked by4F5770. */
__declspec(noinline) uint8_t InfoMonumentsPyramidMaterialBlocked(const InfoMonumentsLiveContext *c,
    int32_t definition,const PyramidProgressReport *report,int32_t id)
{
    for(int32_t k=0;k<3;++k) {
        const int32_t resource=c->definitions[definition].resources[k];
        if(resource==ResourceNone||resource==Wood||!InfoMonumentsNeedsResource(c,id,resource))continue;
        if(ResourceUnavailable(c,resource,resource==Limestone?report->materialCasing:report->materialMain))return 1;
    }
    return 0;
}
/* Whole4F5D10. The loop's logical result is AL; native unused high EAX bits
 * from counts/slot results do not become another argument or return value. */
__declspec(noinline) uint8_t InfoMonumentsHasRampWork(const InfoMonumentsLiveContext *c,int32_t id)
{
    if(*c->pyramid->style==PyramidStyleMastaba)return 0;
    const uint8_t initial=Ui(c)->buildings[id].pyramidSizeVariant;
    for(int32_t i=0;i<c->pyramid->descriptorCounts[initial];++i) {
        const uint8_t variant=Ui(c)->buildings[id].pyramidSizeVariant;
        const int32_t part=Add32(id,c->pyramid->descriptors[(uint32_t)variant*48u+(uint32_t)i].part);
        if(PyramidAvailableWorkerSlot(Ui(c)->buildings,part,(uint32_t)*c->pyramid->style,
            c->pyramid->descriptorCounts,c->pyramid->descriptors)!=0)return 1;
    }
    return 0;
}
typedef MonumentWorkSpot InfoObeliskSlotState;
/* Whole4E6150. Stage/type metadata rows are the actual16-byte rows; their
 * pointer refers to the real mutable slot record, not a copied assignment. */
__declspec(noinline) uint8_t InfoMonumentsObeliskHasFreeSpot(const InfoMonumentsLiveContext *c,int32_t walkerType,int32_t id)
{
    for(int32_t i=0;;++i) {
        const int small=Ui(c)->buildings[id].buildingType==SmallObelisk;
        if(i>=(small?10:18))return 0;
        const MonumentWorkAssignment *spot=&(small?c->smallObeliskSpots:c->largeObeliskSpots)[i];
        const InfoObeliskSlotState *state=(const InfoObeliskSlotState *)spot->building;
        if(state->walkerId==0&&spot->monumentId==BuildingObeliskPartNumber(Ui(c)->buildings,id)&&
            spot->workerType==walkerType&&state->workRemaining>0)return 1;
    }
}

/* Genuine typed ABI adapters used by the existing whole monument UI C. */
static void MonNativeLanguage(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{ UiTextDrawLanguage(Draw(c)->text,Draw(c)->fontBlack,group,entry,x,y,font,color,ox,oy); }
static void MonNativeCentered(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{ UiTextDrawCenteredLanguage(Draw(c)->text,Draw(c)->fontTitle,group,entry,x,y,width,font,color,ox,oy); }
static void MonNativeMultiline(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{ InfoUiDrawMultiline(Draw(c)->layout,Draw(c)->wrapped,Draw(c)->fontBlack,group,entry,x,y,width,font,color,ox,oy); }
static void MonNativeNumber(const InfoMonumentsLiveContext *c,int32_t value,char prefix,const char *suffix,
    int32_t x,int32_t y,int32_t font,uint16_t color,int32_t ox,int32_t oy)
{ UiTextDrawNumber(Draw(c)->text,Draw(c)->fontBlack,value,prefix,suffix,x,y,font,color,ox,oy); }
static void MonNativeAmount(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry,int32_t value,
    int32_t x,int32_t y,int32_t font,uint16_t color)
{ InfoTextDrawAmount(Draw(c)->text,Draw(c)->fontBlack,Draw(c)->numberSuffix,group,entry,value,x,y,font,color); }
static void MonNativeOuter(const InfoMonumentsLiveContext *c,int32_t x,int32_t y,int32_t width,int32_t height)
{ PanelFrameDrawNative(Draw(c)->layout->outerPanel,x,y,width,height); }
static void MonNativeRawText(const InfoMonumentsLiveContext *c,const char *s,int32_t x,int32_t y,
    int32_t width,int32_t font,uint16_t color)
{
    BitmapWrappedNativeContext wrapped=*Draw(c)->wrapped->drawing;
    wrapped.font=Draw(c)->fontBlack;
    BitmapTextDrawWrappedNative(&wrapped,(const uint8_t *)s,x,y,width,font,color);
}
static const char *MonLanguageString(const InfoMonumentsLiveContext *c,int32_t group,int32_t entry)
{
    TextSelection *s=Draw(c)->text->selection;const char *saved=s->current;
    TextSelect(s,group,entry);const char *result=s->current;s->current=saved;return result;
}
static void MonExpand(const InfoMonumentsLiveContext *c,const char *s,char *out,int32_t size)
{ EventTextExpand(c->tokenEntries,c->tokenOperations,s,out,size); }
static int32_t MonBuildingMain(const InfoMonumentsLiveContext *c,int32_t id)
{ return BuildingFollowLink(Ui(c)->buildings,id); }
static int32_t MonMainPart(const InfoMonumentsLiveContext *c,int32_t id)
{ return Add32(id,-(int32_t)Ui(c)->buildings[id].subtype); }
static BuildingTypeRecord *MonGetBuilding(const InfoMonumentsLiveContext *c,int32_t id)
{ return &Ui(c)->buildings[id]; }
static void MonUpdateAccess(const InfoMonumentsLiveContext *c)
{ BuildingUpdateKingdomAccess(c->kingdomAccess); }
static int32_t MonSunProgress(const InfoMonumentsLiveContext *c,int32_t id,int32_t *out)
{ return SunTempleProgress(c->complex,id,out); }
static int32_t MonMausoleumProgress(const InfoMonumentsLiveContext *c,int32_t id,int32_t *out)
{ return MausoleumProgress(c->complex,id,out); }
static int32_t MonLibraryProgress(const InfoMonumentsLiveContext *c,int32_t id,int32_t *out)
{ return LibraryProgress(c->libraryProgress,id,out); }
static int32_t MonAbuProgress(const InfoMonumentsLiveContext *c,int32_t id,int32_t *out)
{ return AbuSimbelProgress(Ui(c)->buildings,id,out); }
static void MonSphinxCount(const InfoMonumentsLiveContext *c,int32_t type,int32_t *count)
{ SphinxCountAssigned(c->sphinxAssignments,type,count); }
static uint8_t MonSphinxWorking(const InfoMonumentsLiveContext *c,uint32_t type)
{ return SphinxWalkerIsWorkingOnBorrowed(Ui(c)->walkers,c->tileBuildingIds,
    &Ui(c)->buildings[0].buildingType,sizeof(BuildingTypeRecord),type); }
static uint8_t MonObeliskWorking(const InfoMonumentsLiveContext *c,uint32_t type,int32_t id)
{ return ObeliskWalkerIsWorkingOnBorrowed(Ui(c)->walkers,c->tileBuildingIds,
    &Ui(c)->buildings[0].buildingType,sizeof(BuildingTypeRecord),type,id); }
static uint8_t MonSphinxFree(const InfoMonumentsLiveContext *c,int32_t type)
{ return SphinxHasFreeSpotForType(c->sphinxAssignments,MonumentPlayer(c)->sphinxStage,type); }
static uint8_t MonSunFree(const InfoMonumentsLiveContext *c,int32_t type,int32_t stage)
{ return SunTempleHasFreeSpotForType(c->sunTempleSpots,stage,type); }
static uint8_t MonLibraryFree(const InfoMonumentsLiveContext *c,int32_t type,int32_t stage)
{ return LibraryHasFreeSpotForType(c->librarySpots,stage,type); }
static uint8_t MonAbuFree(const InfoMonumentsLiveContext *c,int32_t type,int32_t stage)
{ return AbuSimbelHasFreeSpotForType(c->abuSimbelSpots,stage,type); }
static uint8_t MonCaesareumFree(const InfoMonumentsLiveContext *c,int32_t type,int32_t stage)
{ return CaesareumHasFreeSpotForType(c->caesareumSpots,stage,type); }
static uint8_t MonLighthouseFree(const InfoMonumentsLiveContext *c,int32_t type,int32_t stage)
{ return LighthouseHasFreeSpotForType(c->lighthouseSpots,stage,type); }
static void MonSphinxPercentages(const InfoMonumentsLiveContext *c,int32_t *cp,int32_t *mp,
    int32_t *carpenters,int32_t *carpentersDone,int32_t *masons,int32_t *masonsDone)
{ SphinxGetWorkPercentages(c->sphinxPercentSpots,MonumentPlayer(c)->sphinxStage,
    cp,mp,carpenters,carpentersDone,masons,masonsDone); }
static void MonObeliskCount(const InfoMonumentsLiveContext *c,int32_t type,int32_t *count,int32_t id)
{ ObeliskCountAssignedWalkers(type,count,id,Ui(c)->buildings,c->smallObeliskCounts,c->largeObeliskCounts); }
static int32_t MonChambers(const InfoMonumentsLiveContext *c,int32_t type)
{
    (void)c;
    switch(type){case SmallRoyalTomb:return SmallRoyalTombChamberCount();case MediumRoyalTomb:return MediumRoyalTombChamberCount();
        case LargeRoyalTomb:return LargeRoyalTombChamberCount();case GrandRoyalTomb:return GrandRoyalTombChamberCount();default:return 0;}
}
typedef struct InfoTombObjectView { const InfoMonumentsLiveContext *context;int32_t type; } InfoTombObjectView;
static int32_t MonObjectChambers(void *object)
{ const InfoTombObjectView *v=object;return MonChambers(v->context,v->type); }
static uint8_t MonObjectWorker(void *object,int32_t id)
{ const InfoTombObjectView *v=object;return RoyalTombWorkerActive(Ui(v->context)->buildings,Ui(v->context)->walkers,id); }
static int32_t MonTombIdleQuery(const InfoMonumentsLiveContext *c,int32_t main)
{
    const int32_t type=Building(c)->buildingType;
    if(type!=SmallRoyalTomb&&type!=MediumRoyalTomb&&type!=LargeRoyalTomb&&type!=GrandRoyalTomb)return 0;
    InfoTombObjectView object={c,type};
    return RoyalTombIsIdle(&object,Ui(c)->buildings,main,MonObjectChambers,MonObjectWorker);
}
static int32_t MonTombGoalsQuery(const InfoMonumentsLiveContext *c)
{
    const int32_t type=Building(c)->buildingType;
    return (type==SmallRoyalTomb||type==MediumRoyalTomb||type==LargeRoyalTomb||type==GrandRoyalTomb)&&
        MonumentResourcesCompleteThunk(c->victoryStored,c->victoryRequired)!=0;
}

/* Whole existing UIManagerBuildingInfoMonuments C, mechanically bound to the
 * actual typed contexts above. Source debug-only text counting is absent from
 * the pinned Native instructions and is not a replacement callback. */
typedef PyramidProgressReport PyramidProgress;
typedef InfoMonumentTextResources MonumentTextResources;
typedef InfoScriptedMonumentReport ScriptedMonumentInfoProgress;
typedef InfoLibraryProgress LibraryInfoProgress;
typedef InfoLibraryStock LibraryInfoStock;
typedef InfoAbuSimbelReport AbuSimbelInfoProgress;
typedef InfoMausoleumReport MausoleumInfoProgress;
typedef struct PyramidStyleRule { int32_t helpMessage,mainMaterial,casingMaterial,stonemasons,bricklayers; } PyramidStyleRule;
enum { PyramidStyleRuleOther,PyramidStyleRuleBent,PyramidStyleRuleMudbrick,PyramidStyleRuleStepped,PyramidStyleRulePyramid,PyramidStyleRuleMastaba,PyramidStyleRuleCount };
static const PyramidStyleRule pyramidStyleRules[PyramidStyleRuleCount]={
    {38,24,25,0,1},{54,24,25,1,0},{55,12,25,1,1},{375,24,-1,0,0},{38,24,25,1,0},{371,12,-1,0,1}};
static uint8_t MonPyramidBlockedValue(const InfoMonumentsLiveContext *c,int32_t definition,
    PyramidProgressReport report,int32_t id)
{ return InfoMonumentsPyramidMaterialBlocked(c,definition,&report,id); }
enum monumentText {
    MonumentTextComplete = 0,
    MonumentTextFinishingOutside = 1,
    MonumentTextTaskIs = 2,
    MonumentTextClearingPyramidSite = 3,
    MonumentTextGroovesCut = 5,
    MonumentTextSitePrepared = 10,
    MonumentTextRoof = 11,
    MonumentTextForeman = 12,
    MonumentTextNoWorkCamp = 13,
    MonumentTextNoStonemasons = 14,
    MonumentTextNoBricklayers = 15,
    MonumentTextNoCarpenters = 16,
    MonumentTextNoPeasants = 17,
    MonumentTextStonemasonsNotComing = 18,
    MonumentTextBricklayersNotComing = 19,
    MonumentTextCarpentersNotComing = 20,
    MonumentTextWaitingForCarpenter = 21,
    MonumentTextNeedsStone = 22,
    MonumentTextNeedsLimestone = 23,
    MonumentTextNeedsSandstone = 24,
    MonumentTextNeedsGranite = 25,
    MonumentTextNeedsMarble = 26,
    MonumentTextNeedsBricks = 27,
    MonumentTextNeedsCopper = 29,
    MonumentTextObeliskCarpentersFinishing = 42,
    MonumentTextObeliskCarving = 43,
    MonumentTextObeliskComplete = 44,
    MonumentTextSphinxRoughShape = 45,
    MonumentTextSphinxFineCarving = 46,
    MonumentTextSphinxFinishing = 47,
    MonumentTextSphinxComplete = 48,
    MonumentTextCarpentryIs = 49,
    MonumentTextMasonWorkIs = 50,
    MonumentTextPeasantsOnFloodplain = 51,
    MonumentTextStagingAreaBlocked = 52,
    MonumentTextSunTempleBegin = 53,
    MonumentTextSunTempleScaffolding = 54,
    MonumentTextSunTempleObelisk = 55,
    MonumentTextSunTempleVestibule = 56,
    MonumentTextSunTempleComplete = 57,
    MonumentTextMausoleumBegin = 58,
    MonumentTextMausoleumWorking = 59,
    MonumentTextMausoleumComplete = 60,
    MonumentTextPercentComplete = 61,
    MonumentTextNoCourses = 62,
    MonumentTextOneCourse = 63,
    MonumentTextCourses = 64,
    MonumentTextCourseNeedsMain = 65,
    MonumentTextCourseNeedsCasing = 66,
    MonumentTextCourseNeedsBoth = 67,
    MonumentTextRemainderNeedsMain = 68,
    MonumentTextRemainderNeedsCasing = 69,
    MonumentTextRemainderNeedsBoth = 70,
    MonumentTextDoneMain = 71,
    MonumentTextDoneBoth = 72,
    MonumentTextMastaba = 73,
    MonumentTextPyramid = 74,
    MonumentTextSteppedPyramid = 75,
    MonumentTextBentPyramid = 76,
    MonumentTextBrickPyramid = 77,
    MonumentTextObelisk = 78,
    MonumentTextSphinx = 79,
    MonumentTextSunTemple = 80,
    MonumentTextLibrary = 81,
    MonumentTextAbuSimbel = 82,
    MonumentTextSmallRoyalTomb = 83,
    MonumentTextMediumRoyalTomb = 84,
    MonumentTextLargeRoyalTomb = 85,
    MonumentTextGrandRoyalTomb = 86,
    MonumentTextCaesareum = 87,
    MonumentTextLighthouse = 88,
    MonumentTextMausoleum = 89,
    MonumentTextPlainStoneBlocks = 90,
    MonumentTextLimestoneBlocks = 91,
    MonumentTextGraniteBlocks = 92,
    MonumentTextSandstoneBlocks = 93,
    MonumentTextBricks = 94,
    MonumentTextMarbleBlocks = 95,
    MonumentTextCopperIngots = 96,
    MonumentTextMausoleumNeedsCarpenter = 97,
    MonumentTextStoneStockpiled = 98,
    MonumentTextLimestoneStockpiled = 99,
    MonumentTextSandstoneStockpiled = 100,
    MonumentTextMarbleStockpiled = 101,
    MonumentTextGraniteStockpiled = 102,
    MonumentTextBricksStockpiled = 103,
    MonumentTextCopperStockpiled = 104,
    MonumentTextNoArtisans = 105,
    MonumentTextArtisansNotComing = 106,
    MonumentTextLibraryClearing = 114,
    MonumentTextCaesareumClearing = 122,
    MonumentTextLighthouseClearing = 132,
    MonumentTextLighthouseComplete = 140,
    MonumentTextAbuSimbelWorking = 141,
    MonumentTextAbuSimbelWalkers = 142,
    MonumentTextTombRefused = 143,
    MonumentTextTombWorking = 144,
    MonumentTextTombComplete = 145,
    MonumentTextTombReady = 146,
    MonumentTextLamps = 147,
    MonumentTextTombEntranceBlocked = 148,
    MonumentTextMonumentBlocked = 149,
};

enum monumentLayout {
    MonumentTextX = 32,
    MonumentTextY = 56,
    MonumentRequirementsY = 80,
    MonumentLineHeight = 24,
    MonumentTextWidthPerBlock = 15,
    TombLampsY = 60,
    TombLampsAmountX = 60,
    TombLampsWidthPerBlock = 6,
    ExpandedTextSize = 500,
    CoursesLineSize = 1000,
};

enum monumentValues {
    PyramidFirstSiteLevel = 2,
    PyramidLastEarlySiteLevel = 5,
    PyramidLastSiteLevel = 11,
    MastabaLastGrooveLevel = 10,
    SphinxStageComplete = 16,
    SphinxStageFineCarving = 7,
    SphinxStageFinishing = 13,
    MaterialLoadsPerBlock = 400,
    SandstoneBlocksPerMason = 5,
    SandstoneLoadsPerBlock = 80,
    LibraryMarbleStageEnd = 21,
    LibraryCopperStageEnd = 19,
    LibraryCopperStock = 800,
    CaesareumMarbleStageEnd = 18,
    CaesareumGraniteStageEnd = 19,
    CaesareumMarbleStock = 800,
    LighthouseStageDone = 9,
    AbuSimbelWalkersStage = 0x38,
};


static const AbuSimbelInfoProgress *MonumentAbuSimbelReport(const InfoMonumentsLiveContext *c);
static const ScriptedMonumentInfoProgress *MonumentCaesareumReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentCaesareumStageText(const InfoMonumentsLiveContext *c,int32_t stage);
static void MonumentDrawExpanded(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y, int32_t width);
static void MonumentDrawExpandedBelow(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y, int32_t width);
static void MonumentDrawLabel(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y);
static void MonumentDrawPanelTitle(const InfoMonumentsLiveContext *c);
static void MonumentDrawPercentComplete(const InfoMonumentsLiveContext *c,int32_t percentage, int32_t x, int32_t y);
static void MonumentDrawPyramidCourses(const InfoMonumentsLiveContext *c,const PyramidProgress *report, int32_t x, int32_t y, int32_t width);
static void MonumentDrawRequirementsOrDone(const InfoMonumentsLiveContext *c,int32_t percent, int32_t material, int32_t x, int32_t y, int32_t width);
static void MonumentDrawScriptedMonumentText(const InfoMonumentsLiveContext *c,int32_t Text, int32_t x, int32_t y);
static void MonumentDrawText(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y);
static void MonumentDrawWorkLine(const InfoMonumentsLiveContext *c,int32_t label, int32_t percentage, int32_t x, int32_t y);
static void MonumentExpandText(const InfoMonumentsLiveContext *c,int32_t index, char *buffer, int32_t size);
static int32_t MonumentGuildServes(const InfoMonumentsLiveContext *c,int32_t guildType, int32_t def);
static int32_t MonumentGuildText(const InfoMonumentsLiveContext *c,int32_t stonemasonsWanted, int32_t carpentersWanted, int32_t stonemasonsDelivered, int32_t carpentersDelivered);
static int32_t MonumentHasRampWork(const InfoMonumentsLiveContext *c);
static const LibraryInfoProgress *MonumentLibraryReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentLibraryStageText(const InfoMonumentsLiveContext *c,int32_t stage);
static const LibraryInfoStock *MonumentLibraryStock(const InfoMonumentsLiveContext *c);
static const ScriptedMonumentInfoProgress *MonumentLighthouseReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentLighthouseStageText(const InfoMonumentsLiveContext *c,int32_t stage);
static int32_t MonumentMaterialShortageText(const InfoMonumentsLiveContext *c,int32_t resource);
static int32_t MonumentMausoleumBuildingText(const InfoMonumentsLiveContext *c,const MausoleumInfoProgress *report, int32_t sandstoneOk);
static const MausoleumInfoProgress *MonumentMausoleumReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentMausoleumStoneText(const InfoMonumentsLiveContext *c,const MausoleumInfoProgress *report, int32_t sandstoneOk);
static int32_t MonumentMonumentBlocked(const InfoMonumentsLiveContext *c,int32_t BuildingId, int32_t recheckId);
static int32_t MonumentMonumentDefOfInfoBuilding(const InfoMonumentsLiveContext *c);
static int32_t MonumentNoPeasantsText(const InfoMonumentsLiveContext *c);
static int32_t MonumentNoRoadToStagingArea(const InfoMonumentsLiveContext *c,int32_t BuildingId);
static int32_t MonumentObeliskWaitingText(const InfoMonumentsLiveContext *c,int32_t carpentersAssigned, int32_t stonemasonsAssigned, uint8_t carpenterWorking, uint8_t stonemasonWorking,
    uint8_t stonemasonSpotFree, uint8_t carpenterSpotFree);
static int32_t MonumentPyramidBlocksText(const InfoMonumentsLiveContext *c,const PyramidProgress *report, const PyramidStyleRule *rule, int32_t def, int32_t x, int32_t y, int32_t *textY);
static int32_t MonumentPyramidFinishingText(const InfoMonumentsLiveContext *c,const PyramidProgress *report, const PyramidStyleRule *rule, int32_t def, int32_t x, int32_t *y);
static int32_t MonumentPyramidNeedsAvailable(const InfoMonumentsLiveContext *c,int32_t resource, int32_t amount);
static int32_t MonumentPyramidRemainderText(const InfoMonumentsLiveContext *c,const PyramidProgress *report);
static const PyramidProgress *MonumentPyramidReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentPyramidSiteText(const InfoMonumentsLiveContext *c,const PyramidProgress *report, int32_t style);
static const PyramidStyleRule *MonumentPyramidStyleRuleOf(const InfoMonumentsLiveContext *c,int32_t style);
static int32_t MonumentRoadTileBlocked(const InfoMonumentsLiveContext *c,int32_t id);
static int32_t MonumentSandstoneAvailable(const InfoMonumentsLiveContext *c,int32_t stonemasonsWaiting);
static int32_t MonumentSphinxText(const InfoMonumentsLiveContext *c,int32_t carpentersAssigned, int32_t stonemasonsAssigned, uint8_t carpenterWorking, uint8_t stonemasonWorking, int32_t noRoad);
static void MonumentStartMonumentPanel(const InfoMonumentsLiveContext *c,int32_t help);
static const int32_t *MonumentSunTempleReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentSunTempleStoneText(const InfoMonumentsLiveContext *c,uint8_t stonemasonSpotFree, uint8_t carpenterSpotFree);
static int32_t MonumentSunTempleTempleText(const InfoMonumentsLiveContext *c,uint32_t flags, int32_t sandstoneOk, int32_t y, int32_t *textY);
static MonumentTextResources *LocalMonumentTextResources(const InfoMonumentsLiveContext *c);
static int32_t MonumentTextWidth(const InfoMonumentsLiveContext *c);
static int32_t MonumentTombGoalsReached(const InfoMonumentsLiveContext *c);
static int32_t MonumentTombHasChamberAt(const InfoMonumentsLiveContext *c,int32_t mainId, int32_t chambers, int32_t firstStage, int32_t lastStage);
static int32_t MonumentTombIdle(const InfoMonumentsLiveContext *c,int32_t mainId);
static const int32_t *MonumentTombReport(const InfoMonumentsLiveContext *c);
static int32_t MonumentTombWorkText(const InfoMonumentsLiveContext *c,int32_t mainId, int32_t wantsStone, int32_t wantsArtisans);
void InfoMonumentsDrawAbuSimbel(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawCaesareum(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawGreatLibrary(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawLighthouse(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawMausoleum(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawObelisk(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawPyramid(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawRoyalTomb(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawSphinx(const InfoMonumentsLiveContext *c);
void InfoMonumentsDrawSunTemple(const InfoMonumentsLiveContext *c);
static int32_t MonumentWorkCampText(const InfoMonumentsLiveContext *c,int32_t laborersDelivered);
static int32_t MonumentBuilt(const InfoMonumentsLiveContext *c,int32_t type);
static int32_t MonumentWorking(const InfoMonumentsLiveContext *c,int32_t type);

static int32_t MonumentObeliskWaitingText(const InfoMonumentsLiveContext *c,int32_t carpentersAssigned, int32_t stonemasonsAssigned, uint8_t carpenterWorking, uint8_t stonemasonWorking,
    uint8_t stonemasonSpotFree, uint8_t carpenterSpotFree)
{
    (void)c;
    if (!MonumentBuilt(c,StonemasonsGuild)) {
        return MonumentTextNoStonemasons;
    }
    if (!MonumentBuilt(c,CarpentersGuild)) {
        return MonumentTextNoCarpenters;
    }
    if (stonemasonsAssigned == 0 && !stonemasonWorking && stonemasonSpotFree) {
        return MonumentTextStonemasonsNotComing;
    }
    if (carpentersAssigned == 0 && !carpenterWorking && carpenterSpotFree) {
        return MonumentTextCarpentersNotComing;
    }
    return -1;
}

static int32_t MonumentMonumentDefOfInfoBuilding(const InfoMonumentsLiveContext *c)
{
    (void)c;
    /* Native re-resolves the main part for every slot. */
    for (int32_t slot = 0; slot < 3; slot++) {
        if (MonumentPlayer(c)->monumentBuildings[slot] == MonBuildingMain(c,Ui(c)->window->buildingId)) {
            return c->goalDefinitionIds[slot];
        }
    }
    return 0;
}

static int32_t MonumentGuildText(const InfoMonumentsLiveContext *c,int32_t stonemasonsWanted, int32_t carpentersWanted, int32_t stonemasonsDelivered, int32_t carpentersDelivered)
{
    (void)c;
    if (stonemasonsWanted) {
        if (!MonumentBuilt(c,StonemasonsGuild)) {
            return MonumentTextNoStonemasons;
        }
        if (!MonumentWorking(c,StonemasonsGuild) && stonemasonsDelivered == 0) {
            return MonumentTextStonemasonsNotComing;
        }
    }
    if (carpentersWanted) {
        if (!MonumentBuilt(c,CarpentersGuild)) {
            return MonumentTextNoCarpenters;
        }
        if (!MonumentWorking(c,CarpentersGuild) && carpentersDelivered == 0) {
            return MonumentTextCarpentersNotComing;
        }
    }
    return 0;
}

static int32_t MonumentNoRoadToStagingArea(const InfoMonumentsLiveContext *c,int32_t BuildingId)
{
    (void)c;
    return MonumentRoadTileBlocked(c,BuildingId) || MonGetBuilding(c,BuildingId)->distanceFromEntry == 0;
}

static void MonumentDrawExpandedBelow(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y, int32_t width)
{
    (void)c;
    char buffer[ExpandedTextSize];
    MonumentExpandText(c,index, buffer, ExpandedTextSize);
    MonNativeRawText(c,buffer, x, (*c->drawYAccum) + y, width, (*Ui(c)->fontBlack), 0);
}

static int32_t MonumentLibraryStageText(const InfoMonumentsLiveContext *c,int32_t stage)
{
    (void)c;
    static const int32_t stageEnds[] = { 3, 6, 9, 12, 16, 20 };
    for (int32_t i = 0; i < (int32_t) (sizeof(stageEnds) / sizeof(stageEnds[0])); i++) {
        if (stage < stageEnds[i]) {
            return MonumentTextLibraryClearing + i;
        }
    }
    return (stage == 20) ? MonumentTextLibraryClearing + 6 : MonumentTextLibraryClearing + 7;
}

static void MonumentDrawWorkLine(const InfoMonumentsLiveContext *c,int32_t label, int32_t percentage, int32_t x, int32_t y)
{
    (void)c;
    (*Ui(c)->textWidth) = 0;
    MonumentDrawText(c,label, x, y);
    MonumentDrawPercentComplete(c,percentage, x, y);
}

static int32_t MonumentMausoleumStoneText(const InfoMonumentsLiveContext *c,const MausoleumInfoProgress *report, int32_t sandstoneOk)
{
    (void)c;
    if (!MonumentBuilt(c,WorkCamp)) {
        return MonumentTextNoWorkCamp;
    }
    if (!MonumentBuilt(c,StonemasonsGuild)) {
        return MonumentTextNoStonemasons;
    }
    if (report->stonemasons == report->stonemasonsWaiting && !sandstoneOk) {
        return MonumentTextNeedsSandstone;
    }
    if (report->stonemasons == 0) {
        return MonumentTextStonemasonsNotComing;
    }
    if (report->stonemasonsWaiting == 0 || !sandstoneOk || report->material == 0) {
        return MonumentTextMausoleumWorking;
    }
    return (MonumentPlayer(c)->stockpiled[30] == 0) ? MonumentTextNeedsSandstone : MonumentTextSandstoneStockpiled;
}

static MonumentTextResources *LocalMonumentTextResources(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->textResources);
}

static const ScriptedMonumentInfoProgress *MonumentLighthouseReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->lighthouseReport);
}

static void MonumentDrawPyramidCourses(const InfoMonumentsLiveContext *c,const PyramidProgress *report, int32_t x, int32_t y, int32_t width)
{
    (void)c;
    char line[CoursesLineSize];
    char second[ExpandedTextSize];
    int32_t courses = (report->height == 0) ? MonumentTextNoCourses : (report->height == 1) ? MonumentTextOneCourse : MonumentTextCourses;
    MonumentExpandText(c,courses, line, CoursesLineSize);
    int32_t needs = (report->frontierMain != 0) ? ((report->frontierCasing != 0) ? MonumentTextCourseNeedsBoth : MonumentTextCourseNeedsMain)
                                                 : MonumentTextCourseNeedsCasing;
    MonumentExpandText(c,needs, second, ExpandedTextSize);
    /* Exact Native append for the valid nonoverlapping, NUL-terminated
     * catalogue strings; preserve every byte including the final NUL. */
    char *tail=line;
    while(*tail!='\0')++tail;
    const char *part=second;
    do { *tail++=*part; } while(*part++!='\0');
    MonNativeRawText(c,line, x, (*c->drawYAccum) + y, width, (*Ui(c)->fontBlack), 0);
}

static void MonumentDrawExpanded(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y, int32_t width)
{
    (void)c;
    char buffer[ExpandedTextSize];
    MonumentExpandText(c,index, buffer, ExpandedTextSize);
    MonNativeRawText(c,buffer, x, y, width, (*Ui(c)->fontBlack), 0);
}

static int32_t MonumentTombWorkText(const InfoMonumentsLiveContext *c,int32_t mainId, int32_t wantsStone, int32_t wantsArtisans)
{
    (void)c;
    const int32_t *report = MonumentTombReport(c);
    int32_t Text = MonumentWorkCampText(c,report[2]);
    if (Text == 0 && MonumentTombIdle(c,mainId)) {
        Text = MonumentTextTombRefused;
    }
    if (Text == 0 && wantsStone) {
        Text = MonumentGuildText(c,1, 0, report[1], 0);
    }
    if (Text == 0 && wantsArtisans) {
        if (!MonumentBuilt(c,ArtisansGuild)) {
            Text = MonumentTextNoArtisans;
        } else if (!MonumentWorking(c,ArtisansGuild) && report[4] == 0) {
            Text = MonumentTextArtisansNotComing;
        }
    }
    return (Text == 0) ? MonumentTextTombWorking : Text;
}

static int32_t MonumentPyramidFinishingText(const InfoMonumentsLiveContext *c,const PyramidProgress *report, const PyramidStyleRule *rule, int32_t def, int32_t x, int32_t *y)
{
    (void)c;
    if (!MonumentBuilt(c,StonemasonsGuild) && (!rule->bricklayers || rule->stonemasons) && MonumentGuildServes(c,StonemasonsGuild, def)) {
        return MonumentTextNoStonemasons;
    }
    if (report->stonemasons == 0 && MonumentGuildServes(c,StonemasonsGuild, def)) {
        return MonumentTextStonemasonsNotComing;
    }
    (*Ui(c)->textWidth) = 0;
    MonumentDrawLabel(c,MonumentTextFinishingOutside, x, *y);
    *y += MonumentLineHeight;
    (*Ui(c)->textWidth) = 0;
    MonumentDrawLabel(c,MonumentTextTaskIs, x, *y);
    MonumentDrawPercentComplete(c,report->phasePercent, x, *y);
    return -1;
}

static int32_t MonumentWorkCampText(const InfoMonumentsLiveContext *c,int32_t laborersDelivered)
{
    (void)c;
    if (!MonumentBuilt(c,WorkCamp)) {
        return MonumentTextNoWorkCamp;
    }
    if (!MonumentWorking(c,WorkCamp) && laborersDelivered == 0) {
        return MonumentTextNoPeasants;
    }
    return 0;
}

static int32_t MonumentSunTempleStoneText(const InfoMonumentsLiveContext *c,uint8_t stonemasonSpotFree, uint8_t carpenterSpotFree)
{
    (void)c;
    const int32_t *report = MonumentSunTempleReport(c);
    if (stonemasonSpotFree) {
        if (!MonumentBuilt(c,StonemasonsGuild)) {
            return MonumentTextNoStonemasons;
        }
        if (!MonumentWorking(c,StonemasonsGuild) && report[7] == 0) {
            return MonumentTextStonemasonsNotComing;
        }
        return MonumentTextSunTempleObelisk;
    }
    if (!carpenterSpotFree) {
        return MonumentTextSunTempleObelisk;
    }
    if (!MonumentBuilt(c,CarpentersGuild)) {
        return MonumentTextNoCarpenters;
    }
    if (!MonumentWorking(c,CarpentersGuild) && report[10] == 0) {
        return MonumentTextCarpentersNotComing;
    }
    return MonumentTextSunTempleObelisk;
}

static int32_t MonumentBuilt(const InfoMonumentsLiveContext *c,int32_t type)
{
    (void)c;
    return c->buildingCountTotal[type] != 0;
}

static const int32_t *MonumentTombReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return c->tombReport;
}

static int32_t MonumentGuildServes(const InfoMonumentsLiveContext *c,int32_t guildType, int32_t def)
{
    (void)c;
    return (uint8_t) InfoMonumentsGuildServes(c,guildType, def) != 0;
}

static void MonumentDrawLabel(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y)
{
    (void)c;
    MonNativeLanguage(c,178, index, x, y, (*Ui(c)->fontBlack), 0, Ui(c)->window->x, Ui(c)->window->y);
}

static int32_t MonumentTombIdle(const InfoMonumentsLiveContext *c,int32_t mainId)
{
    (void)c; return MonTombIdleQuery(c,mainId); }

static void MonumentDrawPercentComplete(const InfoMonumentsLiveContext *c,int32_t percentage, int32_t x, int32_t y)
{
    (void)c;
    MonNativeNumber(c,percentage, 64, c->industry->percentSuffix, (*Ui(c)->textWidth) + x, y, (*Ui(c)->fontBlack), 0, Ui(c)->window->x, Ui(c)->window->y);
    MonumentDrawLabel(c,MonumentTextComplete, (*Ui(c)->textWidth) + x, y);
}

static const LibraryInfoStock *MonumentLibraryStock(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->libraryReport).stock;
}

static const LibraryInfoProgress *MonumentLibraryReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->libraryReport).progress;
}

static const PyramidProgress *MonumentPyramidReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->pyramidReport);
}

static int32_t MonumentRoadTileBlocked(const InfoMonumentsLiveContext *c,int32_t id)
{
    (void)c; const BuildingTypeRecord *b=MonGetBuilding(c,id); return c->landCitizen[b->roadAccessX+228*b->roadAccessY]<0; }

static int32_t MonumentTombGoalsReached(const InfoMonumentsLiveContext *c)
{
    (void)c; return MonTombGoalsQuery(c); }

static void MonumentStartMonumentPanel(const InfoMonumentsLiveContext *c,int32_t help)
{
    (void)c; Ui(c)->window->helpId=help; if(Ui(c)->window->firstDraw){ if(help!=481&&help!=492)(void)NativeReturnZero0047d350(); Ui(c)->window->firstDraw=0; } MonumentDrawPanelTitle(c); }

static int32_t MonumentLighthouseStageText(const InfoMonumentsLiveContext *c,int32_t stage)
{
    (void)c;
    if (stage < 0) {
        return MonumentTextLighthouseClearing;
    }
    switch (stage) {
        case 0:
            return MonumentTextLighthouseClearing + 1;
        case 1:
            return MonumentTextLighthouseClearing + 2;
        case 2:
        case 3:
            return MonumentTextLighthouseClearing + 3;
        case 4:
            return MonumentTextLighthouseClearing + 4;
        case 5:
        case 6:
            return MonumentTextLighthouseClearing + 5;
        case 7:
            return MonumentTextLighthouseClearing + 6;
        case 8:
            return MonumentTextLighthouseClearing + 7;
        default:
            return -1;
    }
}

static int32_t MonumentPyramidBlocksText(const InfoMonumentsLiveContext *c,const PyramidProgress *report, const PyramidStyleRule *rule, int32_t def, int32_t x, int32_t y, int32_t *textY)
{
    (void)c;
    (*c->drawYAccum) = 0;
    int32_t mainId = MonBuildingMain(c,Ui(c)->window->buildingId);
    PyramidProgress copy;
    memcpy(&copy, &(*c->pyramidReport), sizeof(copy));
    uint8_t canBuild = MonPyramidBlockedValue(c,def, copy, mainId);
    int32_t stonemasonsTested = !rule->bricklayers || rule->stonemasons;
    if (!MonumentBuilt(c,WorkCamp)) {
        return MonumentTextNoWorkCamp;
    }
    if (!MonumentBuilt(c,StonemasonsGuild) && stonemasonsTested && MonumentGuildServes(c,StonemasonsGuild, def)) {
        return MonumentTextNoStonemasons;
    }
    if (!MonumentBuilt(c,BricklayersGuild) && rule->bricklayers && MonumentGuildServes(c,BricklayersGuild, def)) {
        return MonumentTextNoBricklayers;
    }
    if (report->blockWorkers == report->waiting && !canBuild) {
        return MonumentTextNoPeasants;
    }
    int32_t masonsWanted = (!rule->bricklayers && report->frontierMain != 0) || (rule->stonemasons && report->frontierCasing != 0);
    if (report->stonemasons == 0 && masonsWanted && MonumentGuildServes(c,StonemasonsGuild, def)) {
        return MonumentTextStonemasonsNotComing;
    }
    if (report->bricklayers == 0 && rule->bricklayers && report->frontierMain != 0 && MonumentGuildServes(c,BricklayersGuild, def)) {
        return MonumentTextBricklayersNotComing;
    }
    if (!MonumentBuilt(c,CarpentersGuild) && MonumentHasRampWork(c) && MonumentGuildServes(c,CarpentersGuild, def)) {
        return MonumentTextNoCarpenters;
    }
    if (report->carpenters == 0 && MonumentHasRampWork(c) && MonumentGuildServes(c,CarpentersGuild, def)) {
        return MonumentTextWaitingForCarpenter;
    }
    if (report->waiting == 0) {
        return -1;
    }
    if (MonumentPyramidNeedsAvailable(c,rule->mainMaterial, report->materialMain)) {
        MonumentDrawText(c,MonumentMaterialShortageText(c,rule->mainMaterial), x, (*c->drawYAccum) + y);
    }
    if (rule->casingMaterial != -1 && MonumentPyramidNeedsAvailable(c,rule->casingMaterial, report->materialCasing)) {
        *textY = (*c->drawYAccum) + y;
        return MonumentMaterialShortageText(c,rule->casingMaterial);
    }
    return -1;
}

static int32_t MonumentMausoleumBuildingText(const InfoMonumentsLiveContext *c,const MausoleumInfoProgress *report, int32_t sandstoneOk)
{
    (void)c;
    if (MonMausoleumProgress(c,Ui(c)->window->buildingId, 0) >= 100) {
        return MonumentTextMausoleumComplete;
    }
    if (report->material == 0) {
        if (report->partsBelowStage2 == 0) {
            return MonumentTextMausoleumWorking;
        }
        if (!MonumentBuilt(c,WorkCamp)) {
            return MonumentTextNoWorkCamp;
        }
        return (report->laborers == 0) ? MonumentTextNoPeasants : MonumentTextMausoleumWorking;
    }
    if (!MonumentBuilt(c,WorkCamp)) {
        return MonumentTextNoWorkCamp;
    }
    if (!MonumentBuilt(c,StonemasonsGuild)) {
        return MonumentTextNoStonemasons;
    }
    if (report->blocksLeft != 0) {
        return MonumentTextMausoleumNeedsCarpenter;
    }
    if (report->stonemasons == report->stonemasonsWaiting && !sandstoneOk) {
        return MonumentTextNeedsSandstone;
    }
    if (report->stonemasons == 0) {
        return MonumentTextStonemasonsNotComing;
    }
    return (report->stonemasonsWaiting != 0 && sandstoneOk) ? MonumentTextNeedsSandstone : MonumentTextMausoleumWorking;
}

static int32_t MonumentWorking(const InfoMonumentsLiveContext *c,int32_t type)
{
    (void)c;
    return c->buildingCountActive[type] != 0;
}

static int32_t MonumentPyramidRemainderText(const InfoMonumentsLiveContext *c,const PyramidProgress *report)
{
    (void)c;
    if (report->percent >= 100) {
        return (report->CasingTotal != 0) ? MonumentTextDoneBoth : MonumentTextDoneMain;
    }
    if (report->mainRemaining != 0) {
        return (report->casingRemaining != 0) ? MonumentTextRemainderNeedsBoth : MonumentTextRemainderNeedsMain;
    }
    return (report->casingRemaining != 0) ? MonumentTextRemainderNeedsCasing : -1;
}

static const MausoleumInfoProgress *MonumentMausoleumReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->mausoleumReport);
}

static void MonumentDrawScriptedMonumentText(const InfoMonumentsLiveContext *c,int32_t Text, int32_t x, int32_t y)
{
    (void)c;
    if (Text >= 0) {
        MonumentDrawText(c,Text, x, y);
    }
}

static int32_t MonumentTextWidth(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return Ui(c)->window->widthBlocks * 16 - 16;
}

static int32_t MonumentTombHasChamberAt(const InfoMonumentsLiveContext *c,int32_t mainId, int32_t chambers, int32_t firstStage, int32_t lastStage)
{
    (void)c;
    for (int32_t i = 0; i < chambers; i++) {
        int32_t stage = MonGetBuilding(c,mainId + i)->royalTombProgress;
        if (stage >= firstStage && stage <= lastStage) {
            return 1;
        }
    }
    return 0;
}

static const AbuSimbelInfoProgress *MonumentAbuSimbelReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->abuSimbelReport);
}

static int32_t MonumentPyramidSiteText(const InfoMonumentsLiveContext *c,const PyramidProgress *report, int32_t style)
{
    (void)c;
    if (!MonumentBuilt(c,WorkCamp)) {
        return MonumentTextNoWorkCamp;
    }
    if (!MonumentWorking(c,WorkCamp) && report->laborers == 0) {
        return MonumentNoPeasantsText(c);
    }
    int32_t level = report->prepMaxStage;
    if (level == report->prepMinStage) {
        level++;
    }
    if (style == 5 && level > PyramidLastEarlySiteLevel && level <= MastabaLastGrooveLevel) {
        level = PyramidLastEarlySiteLevel;
    }
    if (level >= PyramidFirstSiteLevel && level <= PyramidLastEarlySiteLevel) {
        return MonumentTextClearingPyramidSite + (style == 5);
    }
    if (level > PyramidLastEarlySiteLevel && level <= PyramidLastSiteLevel) {
        return level - 1;
    }
    return MonumentTextRoof;
}

static void MonumentDrawText(const InfoMonumentsLiveContext *c,int32_t index, int32_t x, int32_t y)
{
    (void)c;
    MonNativeMultiline(c,
        178, index, x, y, Ui(c)->window->widthBlocks * MonumentTextWidthPerBlock, (*Ui(c)->fontBlack), 0, Ui(c)->window->x, Ui(c)->window->y);
}

static const ScriptedMonumentInfoProgress *MonumentCaesareumReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return &(*c->caesareumReport);
}

static int32_t MonumentMonumentBlocked(const InfoMonumentsLiveContext *c,int32_t BuildingId, int32_t recheckId)
{
    (void)c;
    if (MonumentRoadTileBlocked(c,BuildingId)) {
        return 1;
    }
    if (MonGetBuilding(c,BuildingId)->distanceFromEntry == 0) {
        MonUpdateAccess(c);
        if (MonGetBuilding(c,recheckId)->distanceFromEntry == 0) {
            return 1;
        }
    }
    return 0;
}

static int32_t MonumentMaterialShortageText(const InfoMonumentsLiveContext *c,int32_t resource)
{
    (void)c;
    int32_t stockpiled = MonumentPlayer(c)->stockpiled[resource] != 0;
    switch (resource) {
        case PlainStone:
            return stockpiled ? MonumentTextStoneStockpiled : MonumentTextNeedsStone;
        case Limestone:
            return stockpiled ? MonumentTextLimestoneStockpiled : MonumentTextNeedsLimestone;
        case Bricks:
            return stockpiled ? MonumentTextBricksStockpiled : MonumentTextNeedsBricks;
        case Sandstone:
            return stockpiled ? MonumentTextSandstoneStockpiled : MonumentTextNeedsSandstone;
        case Marble:
            return stockpiled ? MonumentTextMarbleStockpiled : MonumentTextNeedsMarble;
        case Granite:
            return stockpiled ? MonumentTextGraniteStockpiled : MonumentTextNeedsGranite;
        default:
            return stockpiled ? MonumentTextCopperStockpiled : MonumentTextNeedsCopper;
    }
}

static void MonumentDrawRequirementsOrDone(const InfoMonumentsLiveContext *c,int32_t percent, int32_t material, int32_t x, int32_t y, int32_t width)
{
    (void)c;
    if (percent < 100) {
        MonumentDrawExpanded(c,MonumentTextPercentComplete, x, y, width);
        y += (*c->drawYAccum);
        if (material != 0) {
            (*c->drawYAccum) = 0;
            MonumentDrawExpanded(c,MonumentTextRemainderNeedsMain, x, y, width);
        }
    } else {
        MonumentDrawExpanded(c,MonumentTextDoneMain, x, y, width);
    }
}

static const PyramidStyleRule *MonumentPyramidStyleRuleOf(const InfoMonumentsLiveContext *c,int32_t style)
{
    (void)c;
    return &pyramidStyleRules[(style >= 1 && style <= 5) ? style : 0];
}

static int32_t MonumentSphinxText(const InfoMonumentsLiveContext *c,int32_t carpentersAssigned, int32_t stonemasonsAssigned, uint8_t carpenterWorking, uint8_t stonemasonWorking, int32_t noRoad)
{
    (void)c;
    if (noRoad) {
        return MonumentTextMonumentBlocked;
    }
    if (!MonumentBuilt(c,StonemasonsGuild)) {
        return MonumentTextNoStonemasons;
    }
    if (!MonumentBuilt(c,CarpentersGuild)) {
        return MonumentTextNoCarpenters;
    }
    if (stonemasonsAssigned == 0 && !stonemasonWorking && MonSphinxFree(c,StoneMason) != 0) {
        return MonumentTextStonemasonsNotComing;
    }
    if (carpentersAssigned == 0 && !carpenterWorking && MonSphinxFree(c,Carpenter) != 0) {
        return MonumentTextCarpentersNotComing;
    }
    int16_t stage = MonumentPlayer(c)->sphinxStage;
    if (stage < SphinxStageFineCarving) {
        return MonumentTextSphinxRoughShape;
    }
    return (stage < SphinxStageFinishing) ? MonumentTextSphinxFineCarving : MonumentTextSphinxFinishing;
}

static int32_t MonumentSandstoneAvailable(const InfoMonumentsLiveContext *c,int32_t stonemasonsWaiting)
{
    (void)c;
    return ResourceUnavailable(c,
        Sandstone, (stonemasonsWaiting * SandstoneBlocksPerMason + SandstoneBlocksPerMason) * SandstoneLoadsPerBlock);
}

static int32_t MonumentCaesareumStageText(const InfoMonumentsLiveContext *c,int32_t stage)
{
    (void)c;
    if (stage < 0) {
        return MonumentTextCaesareumClearing;
    }
    if (stage == 0) {
        return MonumentTextCaesareumClearing + 1;
    }
    static const int32_t stageEnds[] = { 6, 9, 12, 14, 17 };
    for (int32_t i = 0; i < (int32_t) (sizeof(stageEnds) / sizeof(stageEnds[0])); i++) {
        if (stage < stageEnds[i]) {
            return MonumentTextCaesareumClearing + 2 + i;
        }
    }
    if (stage == 17) {
        return MonumentTextCaesareumClearing + 7;
    }
    return (stage == 18) ? MonumentTextCaesareumClearing + 8 : MonumentTextCaesareumClearing + 9;
}

static int32_t MonumentSunTempleTempleText(const InfoMonumentsLiveContext *c,uint32_t flags, int32_t sandstoneOk, int32_t y, int32_t *textY)
{
    (void)c;
    const int32_t *report = MonumentSunTempleReport(c);
    if (MonSunProgress(c,Ui(c)->window->buildingId, 0) >= 100) {
        return MonumentTextSunTempleComplete;
    }
    if (!MonumentBuilt(c,WorkCamp)) {
        return MonumentTextNoWorkCamp;
    }
    if (!MonumentBuilt(c,StonemasonsGuild)) {
        return MonumentTextNoStonemasons;
    }
    if (!MonumentWorking(c,WorkCamp) && report[9] == 0 && !(flags & 16)) {
        return MonumentTextNoPeasants;
    }
    int32_t stonemasons = report[7];
    int32_t waiting = report[8];
    if (stonemasons == waiting && !sandstoneOk) {
        return MonumentTextNeedsSandstone;
    }
    if (stonemasons == 0 && (!(flags & 4) || !(flags & 8))) {
        return MonumentTextStonemasonsNotComing;
    }
    if (waiting == 0 || !sandstoneOk || report[11] == 0) {
        return MonumentTextSunTempleVestibule;
    }
    *textY = (*c->drawYAccum) + y;
    return MonumentMaterialShortageText(c,Sandstone);
}

static int32_t MonumentNoPeasantsText(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return (*c->floodState==FloodStateImminent||*c->floodState==FloodStateRising||*c->floodState==FloodStateCrest) ? MonumentTextPeasantsOnFloodplain : MonumentTextNoPeasants;
}

static const int32_t *MonumentSunTempleReport(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return c->sunTempleReport;
}

static void MonumentDrawPanelTitle(const InfoMonumentsLiveContext *c)
{
    (void)c; Frame(c,178,12); }

static void MonumentExpandText(const InfoMonumentsLiveContext *c,int32_t index, char *buffer, int32_t size)
{
    (void)c;
    MonExpand(c,MonLanguageString(c,178, index), buffer, size);
}

static int32_t MonumentHasRampWork(const InfoMonumentsLiveContext *c)
{
    (void)c;
    return (uint8_t) InfoMonumentsHasRampWork(c,MonBuildingMain(c,Ui(c)->window->buildingId)) != 0;
}

static int32_t MonumentPyramidNeedsAvailable(const InfoMonumentsLiveContext *c,int32_t resource, int32_t amount)
{
    (void)c;
    uint8_t available = ResourceUnavailable(c,resource, amount);
    return (uint8_t) InfoMonumentsNeedsResource(c,MonBuildingMain(c,Ui(c)->window->buildingId), resource) != 0 && available;
}

void InfoMonumentsDrawPyramid(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const PyramidProgress *report = MonumentPyramidReport(c);
    int32_t style = (*c->pyramid->style);
    const PyramidStyleRule *rule = MonumentPyramidStyleRuleOf(c,style);
    Ui(c)->window->helpId = rule->helpMessage;
    LocalMonumentTextResources(c)->first = rule->mainMaterial;
    LocalMonumentTextResources(c)->second = rule->casingMaterial;
    if(Ui(c)->window->firstDraw){(void)NativeReturnZero0047d350();Ui(c)->window->firstDraw=0;}
    MonNativeOuter(c,Ui(c)->window->x, Ui(c)->window->y, Ui(c)->window->widthBlocks, Ui(c)->window->heightBlocks);
    int32_t def = MonumentMonumentDefOfInfoBuilding(c);
    int32_t noRoad = MonumentNoRoadToStagingArea(c,Ui(c)->window->buildingId);
    MonNativeCentered(c,178, MonumentTextForeman, Ui(c)->window->x, Ui(c)->window->y + 10,
        Ui(c)->window->widthBlocks * 16, (*Ui(c)->fontTitle), 0, Ui(c)->window->x, Ui(c)->window->y);
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    int32_t Text = -1;
    int32_t textY = -1;
    if (noRoad && report->percent < 100) {
        y += MonumentLineHeight;
        (*Ui(c)->textWidth) = 0;
        (*c->drawYAccum) = 0;
        Text = MonumentTextStagingAreaBlocked;
    } else {
        (*c->drawYAccum) = 0;
        switch (report->phase) {
            case 1:
                Text = MonumentPyramidSiteText(c,report, style);
                break;
            case 2:
                Text = MonumentPyramidBlocksText(c,report, rule, def, x, y, &textY);
                break;
            case 3:
                Text = MonumentPyramidFinishingText(c,report, rule, def, x, &y);
                break;
        }
    }
    if (Text >= 0) {
        MonumentDrawText(c,Text, x, (textY == -1) ? y : textY);
    }
    y += (*c->drawYAccum) + MonumentLineHeight;
    int32_t width = MonumentTextWidth(c);
    (*c->drawYAccum) = 0;
    if (report->percent < 100) {
        MonumentDrawExpandedBelow(c,MonumentTextPercentComplete, x, y, width);
    }
    if (report->frontierMain != 0 || report->frontierCasing != 0) {
        MonumentDrawPyramidCourses(c,report, x, y, width);
    }
    int32_t remainder = MonumentPyramidRemainderText(c,report);
    if (remainder >= 0) {
        MonumentDrawExpandedBelow(c,remainder, x, y, width);
    }
}

void InfoMonumentsDrawSphinx(const InfoMonumentsLiveContext *c)
{
    (void)c;
    MonumentStartMonumentPanel(c,362);
    int32_t top = Ui(c)->window->y;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    int32_t carpentersAssigned;
    int32_t stonemasonsAssigned;
    MonSphinxCount(c,Carpenter, &carpentersAssigned);
    MonSphinxCount(c,StoneMason, &stonemasonsAssigned);
    uint8_t carpenterWorking = (uint8_t) MonSphinxWorking(c,Carpenter);
    uint8_t stonemasonWorking = (uint8_t) MonSphinxWorking(c,StoneMason);
    int32_t noRoad = MonumentNoRoadToStagingArea(c,Ui(c)->window->buildingId);
    (*c->drawYAccum) = 0;
    int32_t complete = MonumentPlayer(c)->sphinxStage >= SphinxStageComplete;
    if (!complete) {
        MonumentDrawText(c,MonumentSphinxText(c,carpentersAssigned, stonemasonsAssigned, carpenterWorking, stonemasonWorking, noRoad), x, y);
    }
    int32_t linesY = top + MonumentRequirementsY + (*c->drawYAccum);
    if (complete) {
        MonumentDrawLabel(c,MonumentTextSphinxComplete, x, linesY);
        return;
    }
    int32_t carpentryPercent = 0;
    int32_t masonPercent = 0;
    int32_t carpenters;
    int32_t carpentersDone;
    int32_t masons;
    int32_t masonsDone;
    (*c->drawYAccum) = 0;
    MonSphinxPercentages(c,&carpentryPercent, &masonPercent, &carpenters, &carpentersDone, &masons, &masonsDone);
    MonumentDrawWorkLine(c,MonumentTextCarpentryIs, carpentryPercent, x, (*c->drawYAccum) + linesY);
    MonumentDrawWorkLine(c,MonumentTextMasonWorkIs, masonPercent, x, (*c->drawYAccum) + linesY);
}

void InfoMonumentsDrawObelisk(const InfoMonumentsLiveContext *c)
{
    (void)c;
    Ui(c)->window->helpId = 372;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    if(Ui(c)->window->firstDraw){(void)NativeReturnZero0047d350();Ui(c)->window->firstDraw=0;}
    MonumentDrawPanelTitle(c);
    int32_t id = Ui(c)->window->buildingId;
    int32_t carpentersAssigned;
    int32_t stonemasonsAssigned;
    MonObeliskCount(c,Carpenter, &carpentersAssigned, id);
    MonObeliskCount(c,StoneMason, &stonemasonsAssigned, Ui(c)->window->buildingId);
    uint8_t carpenterWorking = (uint8_t) MonObeliskWorking(c,Carpenter, Ui(c)->window->buildingId);
    uint8_t stonemasonWorking = (uint8_t) MonObeliskWorking(c,StoneMason, Ui(c)->window->buildingId);
    uint8_t stonemasonSpotFree = (uint8_t) InfoMonumentsObeliskHasFreeSpot(c,StoneMason, Ui(c)->window->buildingId);
    uint8_t carpenterSpotFree = (uint8_t) InfoMonumentsObeliskHasFreeSpot(c,Carpenter, Ui(c)->window->buildingId);
    int32_t Text = MonumentObeliskWaitingText(c,
        carpentersAssigned, stonemasonsAssigned, carpenterWorking, stonemasonWorking, stonemasonSpotFree, carpenterSpotFree);
    if (Text >= 0) {
        MonumentDrawText(c,Text, x, y);
        return;
    }
    /* Native tests the unsigned obelisk progress BYTE at building+0x55. */
    if (Building(c)->pyramidWorkPhase >= 100) {
        MonumentDrawLabel(c,MonumentTextObeliskComplete, x, y);
        return;
    }
    int32_t carpentersOnly = !(stonemasonsAssigned != 0 || stonemasonWorking) && (carpentersAssigned != 0 || carpenterWorking);
    (*c->drawYAccum) = 0;
    MonumentDrawText(c,carpentersOnly ? MonumentTextObeliskCarpentersFinishing : MonumentTextObeliskCarving, x, y);
    int32_t width = Ui(c)->window->widthBlocks * 16;
    y += (*c->drawYAccum);
    (*c->drawYAccum) = 0;
    MonumentDrawExpanded(c,MonumentTextPercentComplete, x, y, width - 16);
}

void InfoMonumentsDrawSunTemple(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const int32_t *report = MonumentSunTempleReport(c);
    MonumentStartMonumentPanel(c,69);
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    const BuildingTypeRecord *b = Building(c);
    uint8_t carpenterSpotFree = (uint8_t) MonSunFree(c,Carpenter, b->monumentStage);
    uint8_t stonemasonSpotFree = (uint8_t) MonSunFree(c,StoneMason, b->monumentStage);
    /* Native still runs the monument slot search here; its slot is unused. */
    for (int32_t slot = 0; slot < 3 &&
        MonumentPlayer(c)->monumentBuildings[slot] != MonBuildingMain(c,Ui(c)->window->buildingId); ++slot) {}
    uint32_t flags = (uint32_t) b->complexProgressFlags;
    int32_t sandstoneOk = MonumentSandstoneAvailable(c,report[8]);
    (*c->drawYAccum) = 0;
    int32_t textY = y;
    int32_t Text;
    switch (report[0]) {
        case 1:
            if (!MonumentBuilt(c,WorkCamp)) {
                Text = MonumentTextNoWorkCamp;
            } else if (!MonumentWorking(c,WorkCamp) && report[9] == 0) {
                Text = MonumentNoPeasantsText(c);
            } else {
                Text = MonumentTextSunTempleBegin;
            }
            break;
        case 2:
            if (!MonumentBuilt(c,CarpentersGuild)) {
                Text = MonumentTextNoCarpenters;
            } else if (!MonumentWorking(c,CarpentersGuild) && report[10] == 0) {
                Text = MonumentTextCarpentersNotComing;
            } else {
                Text = MonumentTextSunTempleScaffolding;
            }
            break;
        case 3:
            Text = MonumentSunTempleStoneText(c,stonemasonSpotFree, carpenterSpotFree);
            break;
        case 4:
            Text = MonumentSunTempleTempleText(c,flags, sandstoneOk, y, &textY);
            break;
        default:
            return;
    }
    MonumentDrawText(c,Text, x, textY);
    y += (*c->drawYAccum);
    LocalMonumentTextResources(c)->first = 30;
    (*c->drawYAccum) = 0;
    MonumentDrawRequirementsOrDone(c,report[12], report[11], x, y, MonumentTextWidth(c));
}

void InfoMonumentsDrawGreatLibrary(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const LibraryInfoProgress *report = MonumentLibraryReport(c);
    const LibraryInfoStock *stock = MonumentLibraryStock(c);
    const ScriptedMonumentInfoProgress *caesareum = MonumentCaesareumReport(c);
    MonumentStartMonumentPanel(c,481);
    int32_t top = Ui(c)->window->y;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    int32_t stage = MonGetBuilding(c,MonMainPart(c,Ui(c)->window->buildingId))->monumentStage;
    uint8_t carpenterSpotFree = MonLibraryFree(c,Carpenter, stage);
    uint8_t stonemasonSpotFree = MonLibraryFree(c,StoneMason, stage);
    MonLibraryProgress(c, Ui(c)->window->buildingId, 0);
    uint8_t resourceOk = 0;
    if (stage < LibraryMarbleStageEnd) {
        resourceOk = ResourceUnavailable(c,Marble, report->stonemasonsWaiting * MaterialLoadsPerBlock);
    } else if (stage < LibraryCopperStageEnd + 1) {
        resourceOk = ResourceUnavailable(c,Copper, report->stonemasonsWaiting * MaterialLoadsPerBlock);
    }
    (*c->drawYAccum) = 0;
    int32_t Text = -1;
    if (MonumentMonumentBlocked(c,Ui(c)->window->buildingId, Ui(c)->window->buildingId)) {
        Text = MonumentTextMonumentBlocked;
    } else if (report->stonemasonsWaiting != 0 && resourceOk && stock->material != 0) {
        if (stage < LibraryMarbleStageEnd) {
            Text = MonumentMaterialShortageText(c,Marble);
            y += (*c->drawYAccum);
        } else if (stage < LibraryCopperStageEnd) {
            Text = MonumentMaterialShortageText(c,Copper);
            y += (*c->drawYAccum);
        }
    } else {
        Text = 0;
        if (stonemasonSpotFree) {
            Text = MonumentWorkCampText(c,report->laborers);
            if (Text == 0) {
                Text = MonumentGuildText(c,1, 0, caesareum->stonemasons, 0);
            }
        }
        if (Text == 0 && carpenterSpotFree) {
            Text = MonumentGuildText(c,0, 1, 0, caesareum->carpenters);
        }
        if (Text == 0) {
            Text = MonumentLibraryStageText(c,report->stage);
        }
    }
    if (Text >= 0) {
        MonumentDrawText(c,Text, x, y);
    }
    int32_t linesY = top + MonumentRequirementsY + (*c->drawYAccum);
    int32_t width = MonumentTextWidth(c);
    LocalMonumentTextResources(c)->first = 35;
    if (stock->percent >= 100) {
        return;
    }
    (*c->drawYAccum) = 0;
    MonumentDrawExpanded(c,MonumentTextPercentComplete, x, linesY, width);
    linesY += (*c->drawYAccum);
    if (stock->material != 0) {
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextRemainderNeedsMain, x, linesY, width);
        linesY += (*c->drawYAccum);
    }
    if (stock->material > LibraryCopperStock) {
        LocalMonumentTextResources(c)->first = 29;
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextRemainderNeedsMain, x, linesY, width);
    }
}

void InfoMonumentsDrawAbuSimbel(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const ScriptedMonumentInfoProgress *caesareum = MonumentCaesareumReport(c);
    MonumentStartMonumentPanel(c,492);
    int32_t top = Ui(c)->window->y;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    int32_t stage = MonGetBuilding(c,MonMainPart(c,Ui(c)->window->buildingId))->abuSimbelStage;
    uint8_t carpenterSpotFree = MonAbuFree(c,Carpenter, stage);
    uint8_t stonemasonSpotFree = MonAbuFree(c,StoneMason, stage);
    MonAbuProgress(c,Ui(c)->window->buildingId,0);
    (*c->drawYAccum) = 0;
    int32_t Text;
    if (MonumentMonumentBlocked(c,Ui(c)->window->buildingId, Ui(c)->window->buildingId)) {
        Text = MonumentTextMonumentBlocked;
    } else {
        Text = MonumentGuildText(c,stonemasonSpotFree, carpenterSpotFree, caesareum->stonemasons, caesareum->carpenters);
        if (Text == 0) {
            Text = (MonumentAbuSimbelReport(c)->stage < AbuSimbelWalkersStage) ? MonumentTextAbuSimbelWorking : MonumentTextAbuSimbelWalkers;
        }
    }
    MonumentDrawText(c,Text, x, y);
    int32_t linesY = top + MonumentRequirementsY + (*c->drawYAccum);
    if (MonumentAbuSimbelReport(c)->percent < 100) {
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextPercentComplete, x, linesY, Ui(c)->window->widthBlocks * 16 - 16);
    }
}

void InfoMonumentsDrawCaesareum(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const ScriptedMonumentInfoProgress *report = MonumentCaesareumReport(c);
    Ui(c)->window->helpId = 482;
    int32_t stage = MonGetBuilding(c,MonMainPart(c,Ui(c)->window->buildingId))->monumentStage;
    if(Ui(c)->window->firstDraw){(void)NativeReturnZero0047d350();Ui(c)->window->firstDraw=0;}
    MonumentDrawPanelTitle(c);
    int32_t top = Ui(c)->window->y;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    uint8_t carpenterSpotFree = MonCaesareumFree(c,Carpenter, stage);
    uint8_t stonemasonSpotFree = MonCaesareumFree(c,StoneMason, stage);
    (*c->drawYAccum) = 0;
    uint8_t resourceOk = 0;
    if (stage < CaesareumMarbleStageEnd) {
        resourceOk = ResourceUnavailable(c,Marble, report->stonemasonsWaiting * MaterialLoadsPerBlock);
    } else if (stage < CaesareumGraniteStageEnd) {
        resourceOk = ResourceUnavailable(c,Granite, report->stonemasonsWaiting * MaterialLoadsPerBlock);
    }
    (*c->drawYAccum) = 0;
    int32_t Text = -1;
    if (MonumentMonumentBlocked(c,Ui(c)->window->buildingId, Ui(c)->window->buildingId)) {
        Text = MonumentTextMonumentBlocked;
    } else if (report->stonemasonsWaiting != 0 && resourceOk && report->material != 0) {
        if (stage < CaesareumMarbleStageEnd) {
            Text = MonumentMaterialShortageText(c,Marble);
            y += (*c->drawYAccum);
        } else if (stage < CaesareumGraniteStageEnd) {
            Text = MonumentMaterialShortageText(c,Granite);
            y += (*c->drawYAccum);
        }
    } else {
        Text = MonumentWorkCampText(c,report->laborers);
        if (Text == 0) {
            Text = MonumentGuildText(c,stonemasonSpotFree, carpenterSpotFree, report->stonemasons, report->carpenters);
        }
        if (Text == 0) {
            Text = MonumentCaesareumStageText(c,stage);
        }
    }
    MonumentDrawScriptedMonumentText(c,Text, x, y);
    LocalMonumentTextResources(c)->first = 35;
    int32_t width = MonumentTextWidth(c);
    int32_t linesY = top + MonumentRequirementsY + (*c->drawYAccum);
    if (report->percent >= 100) {
        return;
    }
    (*c->drawYAccum) = 0;
    MonumentDrawExpanded(c,MonumentTextPercentComplete, x, linesY, width);
    linesY += (*c->drawYAccum);
    if (report->material > CaesareumMarbleStock) {
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextRemainderNeedsMain, x, linesY, width);
        linesY += (*c->drawYAccum);
    }
    if (report->material != 0) {
        LocalMonumentTextResources(c)->first = 26;
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextRemainderNeedsMain, x, linesY, width);
    }
}

void InfoMonumentsDrawLighthouse(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const ScriptedMonumentInfoProgress *report = MonumentLighthouseReport(c);
    Ui(c)->window->helpId = 487;
    int32_t stage = MonGetBuilding(c,MonMainPart(c,Ui(c)->window->buildingId))->monumentStage;
    if(Ui(c)->window->firstDraw){(void)NativeReturnZero0047d350();Ui(c)->window->firstDraw=0;}
    MonumentDrawPanelTitle(c);
    int32_t top = Ui(c)->window->y;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    uint8_t carpenterSpotFree = MonLighthouseFree(c,Carpenter, stage);
    uint8_t stonemasonSpotFree = MonLighthouseFree(c,StoneMason, stage);
    (*c->drawYAccum) = 0;
    uint8_t resourceOk = ResourceUnavailable(c,Marble, report->stonemasonsWaiting * MaterialLoadsPerBlock);
    int32_t blocked = MonumentMonumentBlocked(c,Ui(c)->window->buildingId, Ui(c)->window->buildingId);
    int32_t Text = -1;
    if (stage >= LighthouseStageDone) {
        Text = MonumentTextLighthouseComplete;
    } else if (blocked) {
        Text = MonumentTextMonumentBlocked;
    } else if (report->stonemasonsWaiting != 0 && resourceOk && report->material != 0) {
        Text = MonumentMaterialShortageText(c,Marble);
        y += (*c->drawYAccum);
    } else {
        Text = 0;
        if (stonemasonSpotFree) {
            Text = MonumentWorkCampText(c,report->laborers);
            if (Text == 0) {
                Text = MonumentGuildText(c,1, 0, report->stonemasons, 0);
            }
        }
        if (Text == 0 && carpenterSpotFree) {
            Text = MonumentGuildText(c,0, 1, 0, report->carpenters);
        }
        if (Text == 0) {
            Text = MonumentLighthouseStageText(c,stage);
        }
    }
    MonumentDrawScriptedMonumentText(c,Text, x, y);
    LocalMonumentTextResources(c)->first = 35;
    int32_t linesY = top + MonumentRequirementsY + (*c->drawYAccum);
    int32_t width = MonumentTextWidth(c);
    if (report->percent >= 100) {
        return;
    }
    (*c->drawYAccum) = 0;
    MonumentDrawExpanded(c,MonumentTextPercentComplete, x, linesY, width);
    linesY += (*c->drawYAccum);
    if (report->material != 0) {
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextRemainderNeedsMain, x, linesY, width);
    }
}

void InfoMonumentsDrawRoyalTomb(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const int32_t *report = MonumentTombReport(c);
    int32_t mainId = MonMainPart(c,Ui(c)->window->buildingId);
    Ui(c)->window->helpId = 478;
    const BuildingTypeRecord *main = MonGetBuilding(c,mainId);
    int32_t chambers = MonChambers(c,main->buildingType);
    int32_t wantsStone = MonumentTombHasChamberAt(c,mainId, chambers, 1, 1);
    int32_t wantsArtisans = MonumentTombHasChamberAt(c,mainId, chambers, 1 + 1, 3);
    MonumentDrawPanelTitle(c);
    int32_t top = Ui(c)->window->y;
    int32_t x = Ui(c)->window->x + MonumentTextX;
    (*c->drawYAccum) = 0;
    (*Ui(c)->textWidth) = 0;
    MonNativeMultiline(c,178, MonumentTextLamps, x, Ui(c)->window->y + TombLampsY, Ui(c)->window->widthBlocks * TombLampsWidthPerBlock,
        (*Ui(c)->fontBlack), 0, Ui(c)->window->x, Ui(c)->window->y);
    MonNativeAmount(c,8, 10, report[6], (*Ui(c)->textWidth) + Ui(c)->window->x + TombLampsAmountX,
        Ui(c)->window->y + TombLampsY, (*Ui(c)->fontBlack), 0);
    int32_t y = top + MonumentTextY + (*c->drawYAccum) + MonumentLineHeight;
    if (main->runtimeValue016 == -1) {
        MonumentDrawText(c,MonumentTextTombReady, x, (*c->drawYAccum) + y);
        return;
    }
    int32_t Text;
    int32_t textY = (*c->drawYAccum) + y;
    if (report[5] < 100) {
        if (MonumentMonumentBlocked(c,mainId, Ui(c)->window->buildingId)) {
            Text = MonumentTextTombEntranceBlocked;
            textY = y;
        } else {
            textY = (*c->drawYAccum) + y;
            Text = MonumentTombWorkText(c,mainId, wantsStone, wantsArtisans);
        }
    } else {
        Text = MonumentTombGoalsReached(c) ? MonumentTextTombReady : MonumentTextTombComplete;
    }
    MonumentDrawText(c,Text, x, textY);
    int32_t linesY = y + MonumentLineHeight + (*c->drawYAccum);
    if (report[5] < 100) {
        (*c->drawYAccum) = 0;
        MonumentDrawExpanded(c,MonumentTextPercentComplete, x, linesY, Ui(c)->window->widthBlocks * 16 - 16);
    }
}

void InfoMonumentsDrawMausoleum(const InfoMonumentsLiveContext *c)
{
    (void)c;
    const MausoleumInfoProgress *report = MonumentMausoleumReport(c);
    MonumentStartMonumentPanel(c,368);
    int32_t x = Ui(c)->window->x + MonumentTextX;
    int32_t y = Ui(c)->window->y + MonumentTextY;
    int32_t sandstoneOk = MonumentSandstoneAvailable(c,report->stonemasonsWaiting);
    (*c->drawYAccum) = 0;
    int32_t Text;
    switch (report->status) {
        case 1:
            if (!MonumentBuilt(c,WorkCamp)) {
                Text = MonumentTextNoWorkCamp;
            } else if (MonumentWorking(c,WorkCamp) || report->laborers != 0) {
                Text = MonumentTextMausoleumBegin;
            } else {
                Text = MonumentNoPeasantsText(c);
            }
            break;
        case 2:
            Text = MonumentMausoleumStoneText(c,report, sandstoneOk);
            break;
        case 3:
            Text = MonumentMausoleumBuildingText(c,report, sandstoneOk);
            break;
        default:
            (*c->drawYAccum) = 0;
            return;
    }
    MonumentDrawText(c,Text, x, y);
    y += (*c->drawYAccum);
    LocalMonumentTextResources(c)->first = 30;
    (*c->drawYAccum) = 0;
    MonumentDrawRequirementsOrDone(c,report->percent, report->material, x, y, MonumentTextWidth(c));
}
