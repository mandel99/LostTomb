#include "ui/BuildingInfoLive.h"
#include "map/TerrainFlags.h"
#include "walker/WalkerMotionIds.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerTypeIds.h"
#include "building/BuildingTypeIds.h"
#include "ui/WindowIds.h"
#include "core/IntegerClamp.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "core/StaticObjects.h"
#include "military/FormationIds.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"
#include "building/BuildMenuIds.h"
#include "commerce/TradeIds.h"
#include "military/FormationRecord.h"

_Static_assert(sizeof(BuildingInfoLiveState)==224,"native info state");
_Static_assert(offsetof(BuildingInfoLiveState,advisorButtons)==48,"advisor DWORDs");
_Static_assert(offsetof(BuildingInfoLiveState,worstDesirabilityScore)==32,"native score EADCD8");
_Static_assert(offsetof(BuildingInfoLiveState,selectedWalkerIndex)==44,"native selected walker EADCE4");
_Static_assert(offsetof(BuildingInfoLiveState,walkerIds)==108,"walker DWORDs");
_Static_assert(offsetof(BuildingInfoLiveState,mode)==152,"mode DWORD");
_Static_assert(offsetof(BuildingInfoLiveState,buildingId)==180,"building DWORD");
_Static_assert(offsetof(BuildingInfoLiveState,firstDraw)==220,"first draw DWORD");
_Static_assert(offsetof(BuildingRecord,firstResourceRow)==0xe0,"order scroll DWORD");
_Static_assert(offsetof(WalkerRecord,formationIndex)==0x60,"formation WORD");
_Static_assert(offsetof(BuildingModelRecord,laborers)==0x14,"model labor DWORD");

static int32_t SignedBits(uint32_t x)
{ return x<=INT32_MAX?(int32_t)x:(int32_t)(x&INT32_MAX)-INT32_MAX-1; }
static int32_t Add32(int32_t a,int32_t b)
{ return SignedBits((uint32_t)a+(uint32_t)b); }
static int32_t Mul32(int32_t a,uint32_t b)
{ return SignedBits((uint32_t)a*b); }
static BuildingRecord *LocalInfoBuilding(const BuildingInfoLiveContext *c)
{ return &c->buildings[c->window->buildingId]; }
static int32_t VisibleRows(const BuildingInfoLiveContext *c)
{ return StorageOrdersVisibleRows(*c->displayMode); }
static int32_t ShownRows(const BuildingInfoLiveContext *c)
{ int32_t n=VisibleRows(c);return n<*c->resourceCount?VisibleRows(c):*c->resourceCount; }
static int32_t PanelBlocks(int32_t rows)
{ return Int32DivideRoundUp(Mul32(rows,4),3); }
static int32_t PanelBottom(int32_t rows)
{ return Mul32(Add32(PanelBlocks(rows),7),16); }
static int IsGranary(int32_t type) { return type==Granary||type==GranaryUp; }
static int IsBazaar(int32_t type) { return type==Bazaar||type==BazaarUp; }
static int IsStorageYard(int32_t type) { return type==StorageYard||type==StorageYardUp; }
static int32_t BazaarRows(const BuildingInfoLiveContext *c)
{
    int32_t rows=0;
    for(int32_t i=0;i<*c->resourceCount;++i)
        if(NativeResourceIsFood((uint32_t)c->resources[i]))++rows;
    return rows;
}
static const BuildingStorageRecord *InfoStorage(const BuildingInfoLiveContext *c)
{ return &c->storage[LocalInfoBuilding(c)->storageId]; }
static void Label(BuildingInfoLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t font)
{
    c->operations->text(c->operations->userData,group,entry,x,y,font,0,
        c->window->x,c->window->y);
}
static void Border(BuildingInfoLiveContext *c,int32_t x,int32_t y,
    int32_t width,int32_t height,int32_t focused)
{
    c->operations->border(c->operations->userData,0,x,y,width,height,focused,
        c->window->x,c->window->y);
}
static void Centered(BuildingInfoLiveContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t width,int32_t font)
{
    c->operations->centered(c->operations->userData,group,entry,x,y,width,font,0,
        c->window->x,c->window->y);
}
static void ResourceImage(BuildingInfoLiveContext *c,int32_t resource,
    int32_t x,int32_t y)
{
    c->operations->image(c->operations->userData,
        Add32(*c->resourceImages,resource),x,y);
}
static void OrdersBackground(BuildingInfoLiveContext *c,int32_t help,
    int32_t group,int32_t entry,int32_t rows)
{
    const int32_t blocks=PanelBlocks(rows);
    c->window->helpId=help;
    c->operations->outerPanel(c->operations->userData,c->window->x,32,29,blocks+7);
    Centered(c,group,entry,c->window->x,42,c->window->widthBlocks*16,*c->fontTitle);
    c->operations->innerPanel(c->operations->userData,c->window->x+16,74,
        c->window->widthBlocks-2,blocks,c->window->x,c->window->y);
}

/* Complete5013E0/501AD0/5028F0. */
void BuildingInfoLiveDrawBazaarOrders(BuildingInfoLiveContext *c)
{ OrdersBackground(c,2,97,7,BazaarRows(c)); }
void BuildingInfoLiveDrawGranaryOrders(BuildingInfoLiveContext *c)
{ OrdersBackground(c,3,98,6,*c->foodCount); }
void BuildingInfoLiveDrawStorageOrders(BuildingInfoLiveContext *c)
{ OrdersBackground(c,4,99,3,ShownRows(c)); }

/* Complete406300. Native UI publishes one-based ordinals for enabled rows.
 * The availability producer clears36 resource slots; keep that whole scan. */
void BuildingInfoLiveToggleResource(BuildingInfoLiveContext *c)
{
    const uint32_t ordinal=(uint32_t)*c->buttonParameter;
    BuildingRecord *b=LocalInfoBuilding(c);
    const uint8_t owner=b->storageId;
    int32_t resource;
    if(IsStorageYard(b->buildingType)) {
        if(b->firstResourceRow==0)b->firstResourceRow=1;
        else if(b->firstResourceRow>14)b->firstResourceRow=Add32(*c->resourceCount,-13);
        resource=c->resources[(uint32_t)b->firstResourceRow+ordinal-2u];
    } else if(IsBazaar(b->buildingType)) {
        int32_t filtered[36],count=0;
        for(int32_t i=0;i<36;++i)
            if(NativeResourceIsFood((uint32_t)c->resources[i]))
                filtered[count++]=c->resources[i];
        resource=filtered[ordinal-1u];
    } else resource=c->foods[ordinal-1u];
    uint8_t *policy=&c->storage[owner].resourceState[resource];
    switch(*policy) {
    case StorageOrderAccept:*policy=IsBazaar(LocalInfoBuilding(c)->buildingType)?StorageOrderRefuse:StorageOrderGet;break;
    case StorageOrderRefuse:*policy=StorageOrderAccept;break;
    case StorageOrderGet:*policy=StorageOrderEmpty;break;
    case StorageOrderEmpty:*policy=StorageOrderRefuse;break;
    default:break;
    }
    *c->redrawRequested=1;
}

static void AcceptNone(BuildingInfoLiveContext *c,int32_t y)
{
    const int32_t width=(c->window->widthBlocks-10)*16;
    Border(c,c->window->x+80,y,width,20,*c->focusPrimary==1);
    Centered(c,99,7,c->window->x+80,y+4,width,*c->fontBlack);
}
static void RowName(BuildingInfoLiveContext *c,int32_t resource,
    int32_t iconX,int32_t textX,int32_t y)
{
    ResourceImage(c,resource,c->window->x+iconX,y-5);
    Label(c,23,resource,c->window->x+textX,y-1,*c->fontWhite);
}
static void RowFocus(BuildingInfoLiveContext *c,int32_t row,
    int32_t width,int32_t y)
{ if(*c->focusSecondary==row+1)Border(c,c->window->x+180,y-5,width,20,1); }
static int32_t AmountText(int32_t limit,int32_t allText)
{ return limit<=800?25:limit<=1600?26:limit<=2400?27:allText; }
static void OrderLimit(BuildingInfoLiveContext *c,int32_t first,
    int32_t limit,int32_t allText,int32_t storageText,int32_t x,int32_t y)
{
    *c->textWidth=0;
    Label(c,99,first,c->window->x+x,y,*c->fontWhite);
    Label(c,99,AmountText(limit,allText),*c->textWidth+c->window->x+x,y,*c->fontWhite);
    if(limit<=2400)
        Label(c,99,storageText,*c->textWidth+c->window->x+x,y,*c->fontWhite);
}
static void OrderState(BuildingInfoLiveContext *c,
    const BuildingStorageRecord *s,int32_t resource,int32_t x,int32_t y,
    int32_t storageText)
{
    switch(s->resourceState[resource]) {
    case StorageOrderAccept:OrderLimit(c,s->acceptAmount[resource]<=2400?32:18,
        s->acceptAmount[resource],28,storageText,x,y);break;
    case StorageOrderRefuse:Label(c,99,8,c->window->x+x,y,*c->fontRed);break;
    case StorageOrderGet:OrderLimit(c,19,s->getAmount[resource],31,storageText,x,y);break;
    case StorageOrderEmpty:Label(c,99,storageText==30?20:21,c->window->x+x,y,*c->fontRed);break;
    default:break;
    }
}
static void ImageTooltip(BuildingInfoLiveContext *c,int32_t x,int32_t y,
    const ImageButtonRecord *buttons,int32_t count,int32_t first)
{
    ImageButtonsSetTooltip(x,y,buttons,count,first,
        c->imageInput->cursorX,c->imageInput->cursorY,c->imageFocus);
}
static int32_t ImageInput(BuildingInfoLiveContext *c,int32_t x,int32_t y,
    ImageButtonRecord *buttons,int32_t count,int16_t trailing)
{ return ImageButtonsHandleMouse(x,y,buttons,count,trailing,c->imageInput); }
static void OrderButtons(BuildingInfoLiveContext *c,
    const BuildingStorageRecord *s,int32_t resource,int32_t row,int32_t y)
{
    if(s->resourceState[resource]==StorageOrderAccept||s->resourceState[resource]==StorageOrderGet) {
        ImageButtonRecord *buttons=&c->limitButtons[row*2];
        int16_t trailing=row==29?c->limitTrailingTrigger:buttons[2].trigger;
        ImageTooltip(c,c->window->x+200,y-3,buttons,2,10);
        ImageInput(c,c->window->x+200,y-3,buttons,2,trailing);
        c->operations->imageDraw(c->operations->userData,c->window->x+200,y-3,buttons,2);
    }
}

/* Complete5011D0.47D350 is the proven native zero leaf; icon additions vanish. */
void BuildingInfoLiveDrawBazaarOrdersForeground(BuildingInfoLiveContext *c)
{
    const BuildingStorageRecord *s=InfoStorage(c);
    int32_t row=1,y=78;
    for(int32_t i=0;i<*c->resourceCount;++i) {
        const int32_t resource=c->resources[i];
        if(resource==ResourceNone||!NativeResourceIsFood((uint32_t)resource))continue;
        ResourceImage(c,resource,c->window->x+32,y);
        ResourceImage(c,resource,c->window->x+408,y);
        Label(c,23,resource,c->window->x+72,y+4,*c->fontWhite);
        if(*c->focusSecondary==row)Border(c,c->window->x+180,y,210,20,1);
        if(s->resourceState[resource]==StorageOrderAccept)
            Label(c,97,8,c->window->x+260,y+5,*c->fontWhite);
        else if(s->resourceState[resource]==StorageOrderRefuse)
            Label(c,97,9,c->window->x+240,y+5,*c->fontRed);
        ++row;y+=20;
    }
    *c->redrawRequested=1;
}
/* Complete501B60. */
void BuildingInfoLiveDrawGranaryOrdersForeground(BuildingInfoLiveContext *c)
{
    const BuildingStorageRecord *s=InfoStorage(c);
    AcceptNone(c,PanelBottom(*c->foodCount)-8);
    int32_t y=83;
    for(int32_t row=0;row<*c->foodCount;++row,y+=20) {
        const int32_t resource=c->foods[row];
        RowName(c,resource,32,72,y);RowFocus(c,row,250,y);
        OrderState(c,s,resource,250,y,30);OrderButtons(c,s,resource,row,y);
    }
    *c->redrawRequested=1;
}

static void ScrollArrows(BuildingInfoLiveContext *c,int32_t blocks)
{
    const int32_t bottom=blocks*16,x=c->window->x+414;
    SquareButtonInputState *input=c->squareInput;
    SquareButtonsGetFocus(x,bottom-78,c->scrollDown,1,10,
        input->cursorX,input->cursorY,c->imageFocus);
    SquareButtonsHandleMouse(x,bottom-78,c->scrollDown,1,input);
    c->operations->arrowDraw(c->operations->userData,x,bottom-72,c->scrollDown,1);
    SquareButtonsGetFocus(c->window->x+390,82,c->scrollUp,1,10,
        input->cursorX,input->cursorY,c->imageFocus);
    SquareButtonsHandleMouse(c->window->x+390,82,c->scrollUp,1,input);
    c->operations->arrowDraw(c->operations->userData,c->window->x+390,82,c->scrollUp,1);
    c->operations->innerPanel(c->operations->userData,c->window->x+411,106,2,
        blocks==27?16:24,c->window->x,c->window->y);
}
/* Complete502840. */
void BuildingInfoLiveDrawStorageScrollThumb(BuildingInfoLiveContext *c)
{
    const int32_t hidden=*c->resourceCount-VisibleRows(c);
    if(hidden<=0)return;
    const int32_t track=(PanelBlocks(VisibleRows(c))-6)*16;
    const int32_t first=LocalInfoBuilding(c)->firstResourceRow;
    int32_t percentage=0;
    if(first>1) {
        if(*c->resourceCount<VisibleRows(c)+first)percentage=100;
        else percentage=ScaleValueToPercent(first-1,hidden).value;
    }
    c->operations->image(c->operations->userData,*c->panelButtonImages+39,
        c->window->x+414,AdjustByPercentage(track,percentage)+106);
}
/* Complete502990. Native zero resource slots do not advance the list cursor. */
void BuildingInfoLiveDrawStorageOrdersForeground(BuildingInfoLiveContext *c)
{
    const BuildingStorageRecord *s=InfoStorage(c);
    const int32_t blocks=PanelBlocks(ShownRows(c))+7;
    AcceptNone(c,blocks*16);
    int32_t first=LocalInfoBuilding(c)->firstResourceRow;
    if(first==0)first=1;
    if(*c->resourceCount<=first)
        first=VisibleRows(c)+1<*c->resourceCount?*c->resourceCount-VisibleRows(c)-1:1;
    if(VisibleRows(c)<*c->resourceCount)ScrollArrows(c,blocks);
    int32_t index=first-1,y=83;
    for(int32_t row=0;row<VisibleRows(c);++row,y+=20) {
        const int32_t resource=c->resources[index];
        if(resource==ResourceNone)continue;
        RowName(c,resource,25,60,y);RowFocus(c,row,230,y);
        OrderState(c,s,resource,240,y,29);OrderButtons(c,s,resource,row,y);
        ++first;++index;if(*c->resourceCount<first)break;
    }
    *c->redrawRequested=1;
    BuildingInfoLiveDrawStorageScrollThumb(c);
}

/* Complete4F8960; the farm predicate's consumed result is its low BYTE. */
int32_t BuildingInfoLiveHeightClass(const BuildingInfoLiveInitContext *c)
{
    BuildingInfoLiveContext *ui=c->ui;
    if(ui->window->mode==BuildingInfoModeTerrain) {
        switch(ui->window->terrainKind) {
        case TerrainInfoGardens:case TerrainInfoMudWall:case TerrainInfoBrickWall:case TerrainInfoWall:case TerrainInfoRubble:return 1;
        case TerrainInfoIrrigationDitch:return 4;
        default:return 0;
        }
    }
    if(ui->window->mode!=BuildingInfoModeBuilding)return 0;
    int32_t type=LocalInfoBuilding(ui)->buildingType;
    if((type>=ShrineOsiris&&type<=ShrineGod9)||type==TempleOsiris)return 1;
    if((uint8_t)BuildingIsFarm(ui->buildings,ui->window->buildingId))return 5;
    type=LocalInfoBuilding(ui)->buildingType;
    switch(type) {
    case TempleRa:case TemplePtah:case TempleSeth:case TempleBast:case TempleComplexOsiris:case TempleComplexRa:case TempleComplexPtah:
    case TempleComplexSeth:case TempleComplexBast:case SmallStatue:case MediumStatue:case LargeStatue:case Conservatory:case DanceSchool:
    case JugglerSchool:case BullfightSchool:case FestivalSquare:case Apothecary:case Mortuary:case Physician:case Dentist:
    case Oracle:case BurningRuin:case WaterLift:case WaterSupply:case NativeHut:case NativeMeeting:case NativeCrops:
    case MissionPost:case PoliceStation:case ArchitectPost:case ScribalSchool:case Library:case MudGatehouse:case BrickGatehouse:
    case Gatehouse:case MudGatehouseUp:case BrickGatehouseUp:case GatehouseUp:case MudTower:case BrickTower:case Fort:
    case MilitaryAcademy:case MilitaryAcademy2:case MilitaryAcademy3:case Recruiter:case Bazaar:case BazaarUp:case Shipwright:
    case Dock:case DockUp:case FishingWharf:case TransportWharf:case WarshipWharf:case PersonalMansion:case FamilyMansion:
    case DynastyMansion:case VillagePalaceUp:case TownPalaceUp:case CityPalace:case TaxCollector:case TaxCollectorUp:case Brewery:
    case Weaver:case Weaponsmith:case Jeweler:case Potter:case PapyrusMaker:case Brickworks:case LampMaker:
    case PaintMaker:case ChariotMaker:case CarpentersGuild:case BricklayersGuild:case StonemasonsGuild:case ArtisansGuild:return 1;
    case Booth:case SenetHouse:case Zoo:case Pavilion:case Granary:case GranaryUp:case VillagePalace:
    case TownPalace:return 2;
    case Bandstand:return 3;
    case Well:return 4;
    default:return 0;
    }
}

/* Footprint grid 0x00B285CC bit of a plaza or an earthquake tile. */
enum { FootprintPlazaOrEarthquake = 0x80 };

static int32_t TerrainKind(const BuildingInfoLiveInitContext *c,int32_t grid)
{
    const uint32_t t=c->terrain[grid];
    if(c->buildingIds[grid]==0&&c->sprites[grid]!=0)return t&TerrainFlagWater?TerrainInfoBridge:TerrainInfoEmptyLand;
    if(c->bitfields[grid]&FootprintPlazaOrEarthquake) {
        if(t&TerrainFlagDune)return TerrainInfoSandDunes;
        if(t&TerrainFlagRock)return TerrainInfoEarthquake;
        if(t&TerrainFlagRoad)return TerrainInfoPlaza;
        return -1;
    }
    if(t&TerrainFlagTree)return TerrainInfoWoodland;
    if((t&TerrainFlagRock)&&LocalInfoBuilding(c->ui)->buildingType!=Lighthouse) {
        if(grid==*c->entryFlag)return TerrainInfoToCapital;
        if(grid==*c->exitFlag)return TerrainInfoToKingdom;
        const uint32_t rocks=t&TerrainMaskAnyRock;
        if(rocks==TerrainMaskOreRock)return TerrainInfoOreRock;
        if(rocks==TerrainFlagRock)return TerrainInfoNormalRock;
        if(rocks==TerrainMaskMonumentRock)return TerrainInfoCliffs;
        return TerrainInfoRocks;
    }
    const uint32_t walls=t&TerrainMaskAnyWall;
    const int building=(t&TerrainFlagBuilding)!=0;
    if((t&TerrainFlagWater)&&!(t&(TerrainFlagBuilding|TerrainFlagFloodplain)))return TerrainInfoWater;
    if(t&TerrainFlagShrub)return TerrainInfoTrees;
    if(t&TerrainFlagGarden)return TerrainInfoGardens;
    if((t&TerrainFlagRoad)&&!building)return TerrainInfoRoad;
    if(t&TerrainFlagCanal)return TerrainInfoIrrigationDitch;
    if(t&TerrainFlagRubble)return TerrainInfoRubble;
    if(t&TerrainFlagMarshland)return TerrainInfoMarshland;
    if(t&TerrainFlagDune)return TerrainInfoSandDunes;
    if(walls==TerrainFlagWall)return TerrainInfoMudWall;
    if(walls==TerrainMaskBrickWall)return TerrainInfoBrickWall;
    if(walls==TerrainMaskStoneWall)return TerrainInfoWall;
    if((t&(TerrainFlagWater|TerrainFlagFloodplain))==TerrainFlagFloodplain&&!building)return TerrainInfoFloodPlain;
    if((t&TerrainFlagMeadow)&&!building)return TerrainInfoMeadow;
    if((t&TerrainFlagFloodplain)&&!building)return TerrainInfoSubmergedFloodPlain;
    return c->ui->window->buildingId==0?TerrainInfoEmptyLand:-2;
}
static void UseBuildingPosition(BuildingInfoLiveContext *c)
{
    const BuildingRecord *b=LocalInfoBuilding(c);
    c->window->gridOffset=b->gridOffset;c->window->tileX=b->x;c->window->tileY=b->y;
}
static void ProgressReport(const BuildingInfoLiveInitContext *c)
{
    const int32_t building=c->ui->window->buildingId;
    int32_t index;
    switch(LocalInfoBuilding(c->ui)->buildingType) {
    case Pyramid:index=0;break;case SunTemple:index=1;break;case AlexandriaLibrary:index=2;break;
    case AbuSimbel:index=3;break;case Caesareum:index=4;break;case Lighthouse:index=5;break;
    case Mausoleum:index=6;break;case SmallRoyalTomb:index=7;break;case MediumRoyalTomb:index=8;break;
    case LargeRoyalTomb:index=9;break;case GrandRoyalTomb:index=10;break;default:return;
    }
    c->operations->progress[index](c->operations->userData,building);
}
static int NeedsMain(int32_t type)
{
    switch(type) {
    case StorageRoom:case SenetHouse:case Zoo:case Sphinx:case Booth:case Bandstand:case Pavilion:return 1;
    default:return 0;
    }
}
static int TempleComplex(int32_t type)
{ return (type>=TempleComplexOsiris&&type<=TempleComplexBast)||(type>=TempleComplexGod5&&type<=TempleComplexGod9); }
static void BuildingDetails(const BuildingInfoLiveInitContext *c)
{
    BuildingInfoLiveContext *ui=c->ui;
    const BuildingInfoLiveInitOperations *ops=c->operations;
    BuildingRecord *b=LocalInfoBuilding(ui);
    int32_t type=b->buildingType;
    ui->window->mode=BuildingInfoModeBuilding;
    ui->window->details.workerPercentage=ops->percentage(ops->userData,
        b->numWorkers,c->models[type].laborers);
    b=LocalInfoBuilding(ui);type=b->buildingType;
    if(type==FortGround) {
        ui->window->buildingId=b->prevPartBuildingId;UseBuildingPosition(ui);
        ui->window->formationId=LocalInfoBuilding(ui)->formationId;
    } else if(type==Fort)ui->window->formationId=b->formationId;
    else if(NeedsMain(type)) {
        ui->window->buildingId=ops->buildingMain(ops->userData,ui->window->buildingId);
        UseBuildingPosition(ui);
    } else if(b->houseSize) {
        ops->houseWorstDesirability(ops->userData);
        ops->houseEvolveText(ops->userData,ui->window->buildingId);
    } else if(type==Recruiter) {
        ui->window->hasAcademy=Add32(ops->anyLegionWithSoldiers(ops->userData),
            *c->sentryRequest);
    } else if(TempleComplex(type)) {
        ui->window->buildingId=ops->buildingMain(ops->userData,ui->window->buildingId);
        UseBuildingPosition(ui);
    }
    ui->window->details.roadAccess=0;b=LocalInfoBuilding(ui);type=b->buildingType;
    if(IsStorageYard(type)) {
        if(ops->road(ops->userData,b->x,b->y,3))ui->window->details.roadAccess=1;
        ui->window->storageState=StorageyardGetSpaceInfo(ui->buildings,ui->window->buildingId);
        if(VisibleRows(ui)>=*ui->resourceCount)LocalInfoBuilding(ui)->firstResourceRow=1;
    } else {
        int32_t access;
        if(IsGranary(type))access=ops->granaryRoad(ops->userData,b->x,b->y);
        else if(type>=ShrineOsiris&&type<=ShrineGod9)access=ops->nearbyRoad(ops->userData,b->x,b->y);
        else if(type>=TempleComplexOsiris&&type<=TempleComplexBast) {
            access=ops->templeRoad(ops->userData,b->x,b->y,b->industryOrientation);
        } else access=ops->road(ops->userData,b->x,b->y,b->size);
        if(access)ui->window->details.roadAccess=1;
    }
}
static int SelectableWalker(const BuildingInfoLiveContext *c,
    const WalkerRecord *w)
{
    if(w->state==WalkerStateDead||w->actionState==WalkerActionDying)return 0;
    switch(w->type) {
    case WalkerNone:case Explosion:case MapFlag:case Flotsam:case Arrow:case Javelin:case Bolt:case Ballista:case Creature:
    case Seagulls:case Spear:case ChariotRacer:case HunterSpear:return 0;
    case Archer:case Infantry:case Charioteer:case StandardBearer:
        return c->formations[w->formationIndex].requestEventId<0;
    case Transport:case Warship:return w->requestEventId<0&&w->actionState!=TransportShipActionLeaving; /* WarshipActionLeaving */
    default:return 1;
    }
}
static void CollectWalkers(const BuildingInfoLiveInitContext *c,int32_t grid)
{
    BuildingInfoLiveContext *ui=c->ui;
    int32_t count=0;
    ui->window->selectedWalkerIndex=0;ui->window->walkerCount=0;
    for(int32_t i=0;i<7;++i)ui->window->walkerIds[i]=0;
    for(int32_t neighbour=0;neighbour<9;++neighbour) {
        int32_t id=c->walkerIds[Add32(grid,c->neighbours[neighbour])];
        while(id>0) {
            const WalkerRecord *w=&ui->walkers[id];
            if(SelectableWalker(ui,w)) {
                ui->window->walkerIds[count]=id;ui->window->walkerCount=++count;
                c->operations->walkerMessage(c->operations->userData,id);
                count=ui->window->walkerCount;
            }
            id=w->nextWalkerIdOnSameTile;if(count>=7)return;
        }
    }
}
static void SelectMilitary(BuildingInfoLiveContext *c)
{
    for(int32_t i=0;i<7;++i) {
        const int32_t id=c->window->walkerIds[i];
        if(id<=0)continue;
        const uint8_t type=c->walkers[id].type;
        if(type>=Archer&&type<=StandardBearer) {
            c->window->mode=BuildingInfoModeLegion;c->window->formationId=c->walkers[id].formationIndex;return;
        }
        if(type==Transport){c->window->mode=BuildingInfoModeTransport;c->window->transportId=id;return;}
        if(type==Warship){c->window->mode=BuildingInfoModeWarship;c->window->warshipId=id;return;}
    }
}
static void PositionWindow(const BuildingInfoLiveInitContext *c)
{
    BuildingInfoLiveState *w=c->ui->window;
    w->x=8;w->y=32;w->widthBlocks=29;
    switch(BuildingInfoLiveHeightClass(c)) {
    case 1:w->heightBlocks=16;break;case 2:w->heightBlocks=18;break;
    case 3:w->heightBlocks=19;break;case 4:w->heightBlocks=14;break;
    case 5:w->heightBlocks=24;break;default:w->heightBlocks=22;break;
    }
    if(*c->displayHeight==480) {
        w->y=32;w->x=*c->panelPositionMode==1?68:8;
    } else if(*c->displayHeight==600) {
        w->y=*c->mouseY<=312?Mul32(Add32(37,-w->heightBlocks),16):32;
        w->x=*c->panelPositionMode==1?128:68;
    } else if(*c->displayHeight==768) {
        w->y=*c->mouseY<=396?Add32(760,-Mul32(w->heightBlocks,16)):32;
        w->x=*c->panelPositionMode==1?248:188;
    }
}

/* Complete4F7E50. The initial native PUSH ECX is overwritten scratch.
 * Whole prior InfoInit57 algorithm, with actual saved pool views retained. */
int32_t BuildingInfoLiveInitialize(const BuildingInfoLiveInitContext *c)
{
    BuildingInfoLiveContext *ui=c->ui;
    const BuildingInfoLiveInitOperations *ops=c->operations;
    if(*c->editorActive==1)return 0;
    if(*c->pendingWarningCount>0){ops->resetWarning(ops->userData);return 0;}
    ui->window->tileY=*c->cursorTileY;ui->window->tileX=*c->cursorTileX;
    *ui->focusSecondary=0;*ui->focusPrimary=0;*ui->focusBuilding=0;
    ui->window->firstDraw=1;ui->window->ordersShown=0;
    *ui->currentWindow=WindowBuildingInfo;*ui->redrawRequested=1;
    const int32_t grid=Add32(Add32(*c->cursorTileX,Mul32(*c->cursorTileY,228)),*c->gridStart);
    ui->window->buildingId=c->buildingIds[grid];
    ui->window->details.rubbleType=c->rubbleTypes[grid];
    const int16_t type=LocalInfoBuilding(ui)->buildingType;ui->window->gridOffset=grid;
    if(type==MortuaryTemple||type==Causeway||type==ValleyTemple)
        ui->window->buildingId=ops->pyramidFromComplex(ops->userData,ui->window->buildingId);
    if(LocalInfoBuilding(ui)->buildingType==PyramidEntryTile)
        ui->window->buildingId=BuildingSubtype(ui->buildings,ui->window->buildingId);
    ui->window->details.canal=c->canals[grid];ui->window->details.groundwater=(int32_t)(c->terrain[grid]&TerrainFlagGroundwater);
    if(ui->window->buildingId&&LocalInfoBuilding(ui)->state==0){*ui->currentWindow=WindowCity;return 0;}
    ops->rebuildResources(ops->userData);ProgressReport(c);
    ui->window->mode=BuildingInfoModeTerrain;ui->window->selection=0;
    const int32_t kind=TerrainKind(c,grid);
    if(kind==-2)BuildingDetails(c);
    else if(kind!=-1)ui->window->terrainKind=kind;
    CollectWalkers(c,grid);SelectMilitary(ui);PositionWindow(c);
    if(ui->window->mode==BuildingInfoModeBuilding)ops->advisorButtons(ops->userData,ui->window->advisorButtons);
    return 1;
}

static int32_t BottomButtons(const BuildingInfoLiveContext *c)
{ return c->window->heightBlocks*16-40+c->window->y; }
static int32_t OrdersButtonY(const BuildingInfoLiveContext *c)
{ return c->window->heightBlocks*16-34+c->window->y; }
static void RowPosition(const BuildingInfoLiveContext *c,
    enum BuildingInfoLiveRow row,int32_t fixedY,int32_t *x,int32_t *y,int32_t *count)
{
    *x=c->window->x;*y=c->window->y;
    switch(row) {
    case InfoRowPolicies:*x+=250;*y=78;break;
    case InfoRowBack:case InfoRowStorageBack:*x+=80;*y=fixedY;break;
    case InfoRowHouse:*x+=112;*y+=(c->window->heightBlocks-2)*16;break;
    case InfoRowGranary:case InfoRowBazaar:case InfoRowStorage:
        *x+=100;*y=OrdersButtonY(c);break;
    case InfoRowLegionReturn:
        *x=Add32(*x,Mul32(c->window->widthBlocks-20,16)/2);*y=BottomButtons(c);break;
    case InfoRowPhrase:*x+=285;*y+=195;break;
    case InfoRowWalkers:*count=c->window->walkerCount;break;
    default:break;
    }
}
static int32_t GenericRow(BuildingInfoLiveContext *c,
    enum BuildingInfoLiveRow row,int32_t fixedY,int32_t count,int32_t *focus)
{
    BuildingInfoLiveButtonRow *buttons=&c->rows[row];
    int32_t x,y;
    RowPosition(c,row,fixedY,&x,&y,&count);
    int32_t hit=GenericButtonsGetFocus(x,y,buttons->buttons,count,
        c->genericInput->cursorX,c->genericInput->cursorY,c->genericFocus);
    RowPosition(c,row,fixedY,&x,&y,&count);
    *focus=UiLayoutButtons(c->buttonLayout,c->buttonLayoutOperations,
        x,y,buttons->buttons,count,hit);
    RowPosition(c,row,fixedY,&x,&y,&count);
    c->genericInput->originX=x;c->genericInput->originY=y;
    return GenericButtonsHandleMouse(c->genericInput,buttons->buttons,count);
}
static int32_t HelpClose(BuildingInfoLiveContext *c,int32_t y)
{
    ImageTooltip(c,c->window->x,y,c->helpClose.buttons,2,10);
    return ImageInput(c,c->window->x,y,c->helpClose.buttons,2,c->helpClose.trailingTrigger);
}
static int32_t SpecialRows(const BuildingInfoLiveContext *c)
{
    const int32_t type=LocalInfoBuilding(c)->buildingType;
    return IsStorageYard(type)?ShownRows(c):IsBazaar(type)?BazaarRows(c):*c->foodCount;
}
static int32_t WindowButtons(BuildingInfoLiveContext *c)
{
    if(c->window->ordersShown==0) {
        if(c->window->mode==BuildingInfoModeBuilding)c->operations->advisorInput(c->operations->userData);
        return HelpClose(c,BottomButtons(c));
    }
    const int32_t rows=SpecialRows(c);
    if(GenericRow(c,InfoRowPolicies,78,rows,c->focusSecondary))return 1;
    return HelpClose(c,PanelBottom(rows)-8);
}
static void RightClick(BuildingInfoLiveContext *c)
{
    if(c->window->mode==BuildingInfoModeLegion) {
        const FormationRecord *f=&c->formations[c->window->formationId];
        if(f->memberCount) {
            if(f->walkerType==Charioteer&&f->layout==FormationLayoutColumn) {
                *c->currentWindow=WindowFortLegionCommand;*c->redrawRequested=1;return;
            }
            if(f->layout!=FormationLayoutMopUp) {
                switch(f->layout) {
                case FormationLayoutTightLine:case FormationLayoutTightLineTurned:*c->buttonParameter=0;break;
                case FormationLayoutLooseLine:case FormationLayoutLooseLineTurned:*c->buttonParameter=1;break;
                case FormationLayoutCharge:*c->buttonParameter=2;break;
                default:break;
                }
                c->operations->legionOrder(c->operations->userData);
                *c->currentWindow=WindowLegionCommand;*c->redrawRequested=1;return;
            }
        }
    }
    *c->currentWindow=WindowCity;*c->redrawRequested=1;
}
static void WalkerListInput(BuildingInfoLiveContext *c)
{
    if(GenericRow(c,InfoRowWalkers,0,c->window->walkerCount,c->focusPrimary))return;
    if(GenericRow(c,InfoRowPhrase,0,1,c->focusSecondary))return;
    const int32_t id=c->window->walkerIds[c->window->selectedWalkerIndex];
    const uint8_t group=c->walkers[id].phraseGroup;
    if(c->tutorialFlags[group]) {
        ImageTooltip(c,c->window->x+40,BottomButtons(c),c->tutorialButtons[group].buttons,1,group+40);
        const uint8_t reloaded=c->walkers[id].phraseGroup;
        ImageInput(c,c->window->x+40,BottomButtons(c),c->tutorialButtons[reloaded].buttons,
            1,c->tutorialButtons[reloaded].trailingTrigger);
    }
}
static void BuildingButtons(BuildingInfoLiveContext *c)
{
    int32_t type=LocalInfoBuilding(c)->buildingType;
    if(type>=HouseCrudeHut&&type<=HousePalatialEstate)
        if(GenericRow(c,InfoRowHouse,0,1,c->focusSecondary))return;
    if(IsGranary(LocalInfoBuilding(c)->buildingType)) {
        int32_t handled;
        if(c->window->ordersShown==0)
            handled=GenericRow(c,InfoRowGranary,0,1,c->focusPrimary);
        else handled=GenericRow(c,InfoRowBack,PanelBottom(*c->foodCount)-16,1,c->focusPrimary);
        if(handled)return;
    }
    type=LocalInfoBuilding(c)->buildingType;
    if(IsBazaar(type)) {
        if(c->window->ordersShown)
            GenericRow(c,InfoRowBack,436,1,c->focusPrimary);
        else GenericRow(c,InfoRowBazaar,0,1,c->focusPrimary);
    } else if(IsStorageYard(type)) {
        if(c->window->ordersShown==0) {
            GenericRow(c,InfoRowStorage,0,1,c->focusPrimary);return;
        }
        const int32_t rows=ShownRows(c);
        if(!c->operations->storageScrollbar(c->operations->userData))
            GenericRow(c,InfoRowStorageBack,PanelBottom(rows)-24,1,c->focusPrimary);
    } else if(type==FestivalSquare) {
        if(!GenericRow(c,InfoRowFestival,0,1,c->focusPrimary))
            c->operations->festivalInput(c->operations->userData);
    } else if(type==PersonalMansion||type==FamilyMansion||type==DynastyMansion)
        GenericRow(c,InfoRowSalary,0,1,c->focusPrimary);
}

/* Whole4F96E0 including its inline window/building/walker button algorithms. */
void BuildingInfoLiveHandleInput(BuildingInfoLiveContext *c)
{
    *c->focusPrimary=0;
    if(*c->rightReleased){RightClick(c);return;}
    if(WindowButtons(c)||c->window->mode==BuildingInfoModeNone)return;
    if(c->window->mode==BuildingInfoModeLegion) {
        if(GenericRow(c,InfoRowLegion,0,5,c->focusPrimary))return;
        GenericRow(c,InfoRowLegionReturn,0,1,c->focusSecondary);return;
    }
    if(c->window->mode==BuildingInfoModeTransport) {
        GenericRow(c,InfoRowTransport,0,5,c->focusPrimary);return;
    }
    if(c->window->mode==BuildingInfoModeWarship) {
        GenericRow(c,InfoRowWarship,0,5,c->focusPrimary);return;
    }
    if(c->window->selection){WalkerListInput(c);return;}
    if(c->window->mode==BuildingInfoModeBuilding)BuildingButtons(c);
}

static int WalkerSpeaks(uint8_t type)
{
    switch(type) {
    case Citizen:case TaxCollectorWalker:case Fireman:case Juggler:case Musician:case Dancer:case SenetPlayer:case Priest:case Teacher:
    case Librarian:case DentistWalker:case PhysicianWalker:case Embalmer:case Worker:case BazaarBuyer:case Scribe:case WaterCarrier:case Constable:
    case Magistrate:case Zookeeper:return 1;
    default:return 0;
    }
}
static void PhraseButton(BuildingInfoLiveContext *c)
{
    if(!c->window->selection)return;
    const int32_t id=c->window->walkerIds[c->window->selectedWalkerIndex];
    if(!WalkerSpeaks(c->walkers[id].type))return;
    for(int32_t i=0;i<8;++i) {
        if(i!=c->window->walkerPhrase&&c->phraseCounts[i]>1) {
            Border(c,c->window->x+285,c->window->y+195,150,25,*c->focusSecondary==1);
            Centered(c,18,7,c->window->x+285,c->window->y+200,150,*c->fontGreen);return;
        }
    }
}
static void OrdinaryOrderButton(BuildingInfoLiveContext *c,int32_t type)
{
    const StorageOrderForegroundState state={c->window->x,c->window->y,
        c->window->heightBlocks,c->window->widthBlocks,*c->focusPrimary,*c->fontBlack};
    const StorageOrderForegroundOperations ops={c->operations->userData,
        c->operations->border,c->operations->centered};
    if(IsGranary(type))BuildingInfoDrawGranaryForeground(&state,&ops);
    else if(IsBazaar(type))BuildingInfoDrawBazaarForeground(&state,&ops);
    else BuildingInfoDrawStorageYardForeground(&state,&ops);
}
/* Whole4F94A0. */
void BuildingInfoLiveDrawForeground(BuildingInfoLiveContext *c)
{
    const BuildingInfoLiveOperations *ops=c->operations;
    if(c->window->mode==BuildingInfoModeTerrain){PhraseButton(c);return;}
    if(c->window->mode==BuildingInfoModeLegion){ops->legionForeground(ops->userData,c->window->formationId);return;}
    if(c->window->mode!=BuildingInfoModeBuilding)return;
    const int32_t type=LocalInfoBuilding(c)->buildingType;
    if(type>=HouseCrudeHut&&type<=HousePalatialEstate)return;
    if(IsGranary(type)||IsBazaar(type)||IsStorageYard(type)) {
        if(!c->window->ordersShown){OrdinaryOrderButton(c,type);return;}
        if(IsGranary(type))BuildingInfoLiveDrawGranaryOrdersForeground(c);
        else if(IsBazaar(type))BuildingInfoLiveDrawBazaarOrdersForeground(c);
        else BuildingInfoLiveDrawStorageOrdersForeground(c);
    } else if(type==VillagePalaceUp||type==TownPalaceUp||type==CityPalace||type==TaxCollector||type==TaxCollectorUp)
        ops->palaceForeground(ops->userData);
    else if(type==PersonalMansion||type==FamilyMansion)ops->mansionForeground(ops->userData);
}

/* This catalogue is filled from the pinned native selector/table and verified
 * against the whole existing C catalogue; its non-default children are required.
 * Keep it separate from the relocated callable C pointers. */
static const uint8_t buildingBackgroundDefined[237]={
    [WaterLiftTool]=1,[WaterLift]=1,[HouseCrudeHut]=1,[HouseSturdyHut]=1,[HouseMeagerShanty]=1,[HouseCommonShanty]=1,[HouseRoughCottage]=1,[HouseOrdinaryCottage]=1,[HouseModestHomestead]=1,[HouseSpaciousHomestead]=1,
    [HouseModestApartment]=1,[HouseSpaciousApartment]=1,[HouseCommonResidence]=1,[HouseSpaciousResidence]=1,[HouseElegantResidence]=1,[HouseFancyResidence]=1,[HouseCommonManor]=1,[HouseSpaciousManor]=1,[HouseElegantManor]=1,[HouseStatelyManor]=1,
    [HouseModestEstate]=1,[HousePalatialEstate]=1,[Bandstand]=1,[Booth]=1,[SenetHouse]=1,[Pavilion]=1,[Conservatory]=1,[DanceSchool]=1,[JugglerSchool]=1,[BullfightSchool]=1,
    [SmallStatue]=1,[MediumStatue]=1,[LargeStatue]=1,[Apothecary]=1,[Mortuary]=1,[Dentist]=1,[ScribalSchool]=1,[Library]=1,[PoliceStation]=1,[TriumphalArch]=1,
    [Fort]=1,[MudGatehouse]=1,[MudGatehouseUp]=1,[MudTower]=1,[Shipwright]=1,[Dock]=1,[DockUp]=1,[FishingWharf]=1,[PersonalMansion]=1,[FamilyMansion]=1,
    [DynastyMansion]=1,[MissionPost]=1,[ArchitectPost]=1,[VillagePalace]=1,[TownPalace]=1,[VillagePalaceUp]=1,[TownPalaceUp]=1,[CityPalace]=1,[TaxCollector]=1,[TaxCollectorUp]=1,
    [NativeHut]=1,[NativeMeeting]=1,[Well]=1,[NativeCrops]=1,[MilitaryAcademy]=1,[MilitaryAcademy2]=1,[MilitaryAcademy3]=1,[Recruiter]=1,[Oracle]=1,[BurningRuin]=1,
    [BarleyFarm]=1,[FlaxFarm]=1,[GrainFarm]=1,[LettuceFarm]=1,[PomegranatesFarm]=1,[ChickpeasFarm]=1,[StoneQuarry]=1,[WoodCutter]=1,[ClayPit]=1,
    [Brewery]=1,[Weaver]=1,[Weaponsmith]=1,[Jeweler]=1,[Potter]=1,[HuntingLodge]=1,[FerryLanding]=1,[Roadblock]=1,[GoldMine]=1,
    [GemstoneMine]=1,[Firehouse]=1,[BrickGatehouse]=1,[BrickGatehouseUp]=1,[Gatehouse]=1,[GatehouseUp]=1,[BrickTower]=1,[Tower]=1,[CarpentersGuild]=1,
    [BricklayersGuild]=1,[StonemasonsGuild]=1,[WaterSupply]=1,[TransportWharf]=1,[WarshipWharf]=1,[Pyramid]=1,[Courthouse]=1,[CattleRanch]=1,[ReedGatherer]=1,
    [FigFarm]=1,[WorkCamp]=1,[PapyrusMaker]=1,[Brickworks]=1,[ChariotMaker]=1,[Physician]=1,[SmallObelisk]=1,[LargeObelisk]=1,[FestivalSquare]=1,
    [Sphinx]=1,[SunTemple]=1,[CopperMine]=1,[Mausoleum]=1,[HennaFarm]=1,[AlexandriaLibrary]=1,[Zoo]=1,[Caesareum]=1,[Lighthouse]=1,
    [SmallRoyalTomb]=1,[MediumRoyalTomb]=1,[LargeRoyalTomb]=1,[GrandRoyalTomb]=1,[AbuSimbel]=1,[ArtisansGuild]=1,[LampMaker]=1,[PaintMaker]=1
};
static void DrawBuilding(BuildingInfoLiveContext *c)
{
    const BuildingInfoLiveOperations *ops=c->operations;
    const int32_t type=LocalInfoBuilding(c)->buildingType;
    const int orders=c->window->ordersShown!=0;
    if((type>=TempleOsiris&&type<=TempleComplexBast)||(type>=ShrineOsiris&&type<=ShrineBast)) {
        const int32_t index=type>=ShrineOsiris?type-ShrineOsiris:(type-TempleOsiris)%5;
        ops->temple(ops->userData,index);return;
    }
    if(IsBazaar(type)) {
        if(orders)BuildingInfoLiveDrawBazaarOrders(c);else ops->bazaar(ops->userData);
    } else if(IsGranary(type)) {
        if(orders)BuildingInfoLiveDrawGranaryOrders(c);else ops->granary(ops->userData);
    } else if(IsStorageYard(type)) {
        if(orders)BuildingInfoLiveDrawStorageOrders(c);else ops->storageYard(ops->userData);
    } else if(type==LimestoneQuarry)ops->quarry(ops->userData,25);
    else if(type==GraniteQuarry)ops->quarry(ops->userData,26);
    else if(type==SandstoneQuarry)ops->quarry(ops->userData,30);
    else if((uint32_t)type<BuildingTypeCount&&buildingBackgroundDefined[type])
        ops->buildingBackground[type](ops->userData);
}
/* Whole4F8E60 plus its previously unlisted native tail-jump case blocks.
 * The transport/warship branches really read the shared formation field here. */
void BuildingInfoLiveDrawBackground(BuildingInfoLiveContext *c)
{
    const BuildingInfoLiveOperations *ops=c->operations;
    ops->cityBackground(ops->userData);
    const BuildingRecord *b=LocalInfoBuilding(c);
    int32_t type=b->buildingType;
    if(type==Fort) {
        if(b->subtype==Charioteer)type=FortCharioteers;
        if(b->subtype==Archer)type=FortArchers;
        if(b->subtype==Infantry)type=FortInfantry;
    }
    const int32_t channel=c->soundChannels[type*BuildingSoundStride];
    if(channel>-1&&c->window->firstDraw&&*c->soundEnabled&&c->window->mode==BuildingInfoModeBuilding)
        ops->playSample(ops->userData,channel,*c->soundVolume,64,-1,1);
    switch(c->window->mode) {
    case BuildingInfoModeNone:ops->noInfo(ops->userData);break;
    case BuildingInfoModeTerrain:ops->terrain(ops->userData);break;
    case BuildingInfoModeLegion:ops->legion(ops->userData,c->window->formationId);break;
    case BuildingInfoModeTransport:ops->transport(ops->userData,c->window->formationId);break;
    case BuildingInfoModeWarship:ops->warship(ops->userData,c->window->formationId);break;
    case BuildingInfoModeBuilding:DrawBuilding(c);break;
    default:break;
    }
}
