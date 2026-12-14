#include "ui/BuildingInfoContentLive.h"
#include "commerce/ResourceIds.h"
#include "walker/WalkerTypeIds.h"
#include "walker/WalkerActionIds.h"
#include "building/BuildingTypeIds.h"
#include "core/StaticObjects.h"
#include "ui/TerrainPanels.h"
#include "commerce/EmpireQueries.h"
#include <stddef.h>
#include "building/BuildingStateIds.h"
#include "commerce/TradeIds.h"

static int32_t SignedBits(uint32_t x)
{ return x<=INT32_MAX?(int32_t)x:(int32_t)(x&INT32_MAX)-INT32_MAX-1; }
static int32_t Add32(int32_t a,int32_t b)
{ return SignedBits((uint32_t)a+(uint32_t)b); }
static int32_t Sub32(int32_t a,int32_t b)
{ return SignedBits((uint32_t)a-(uint32_t)b); }
static int32_t Mul32(int32_t a,uint32_t b)
{ return SignedBits((uint32_t)a*b); }
static void *PassData(const CityRenderOperations *ops,enum CityRenderPass pass)
{ return ops->passUserData[pass]?ops->passUserData[pass]:ops->userData; }

/* Whole430E60. Unlike430D30 this selected-actor pass does not advance the
 * animation tick, invoke overlays/footprints or decay the highlight count. */
__declspec(noinline) void InfoRenderSelectedScene(CityRenderContext *c,
    int32_t x,int32_t y,int32_t gridOrigin,int32_t actor)
{
    const CityRenderLiveBindings *const l=c->live;
    uint32_t *const cameraX=l?l->cameraX:(uint32_t *)(void *)&c->state->cameraX;
    uint32_t *const cameraY=l?l->cameraY:(uint32_t *)(void *)&c->state->cameraY;
    uint32_t *const origin=l?l->gridOrigin:(uint32_t *)(void *)&c->state->gridOrigin;
    int32_t *const left=l?l->clipLeft:&c->clip->left;
    int32_t *const right=l?l->clipRight:&c->clip->right;
    int32_t *const top=l?l->clipTop:&c->clip->top;
    int32_t *const bottom=l?l->clipBottom:&c->clip->bottom;
    CityRenderSyncViewport(c);
    *cameraX=(uint32_t)x;*cameraY=(uint32_t)y;*origin=(uint32_t)gridOrigin;
    *left=c->viewport->screenX;*right=c->viewport->screenRight;
    *top=c->viewport->screenY;*bottom=c->viewport->screenBottom;
    const CityRenderOperations *ops=c->operations;
    ops->drawBase(PassData(ops,CityPassBase));
    ops->drawTop(PassData(ops,CityPassTop),actor);
    ops->drawHighWalkers(PassData(ops,CityPassHighWalkers),0);
    *left=0;*right=*c->screenWidth;*top=0;*bottom=*c->screenHeight;
}
/* Whole4FA330. The three renderer endpoints above are their genuine full
 * city C providers, drawing into the same framebuffer as the normal view. */
__declspec(noinline) void InfoPrepareWalkerPreview(const InfoPreviewContext *c,int32_t grid,int32_t actor)
{
    const int32_t savedX=*c->view->state->cameraX,savedY=*c->view->state->cameraY;
    CityViewGridOffsetToXyView(c->view->projection,grid,c->projectedX,c->projectedY);
    *c->view->state->cameraX=Sub32(*c->projectedX,2);
    *c->view->state->cameraY=Sub32(*c->projectedY,6);
    CityViewCheckCameraBoundaries(c->view);
    CityViewSetEditorViewport(c->view);
    InfoRenderSelectedScene(c->render,*c->view->state->cameraX,
        *c->view->state->cameraY,*c->gridOrigin,actor);
    *c->view->state->cameraY=savedY;*c->view->state->cameraX=savedX;
    if(*c->panelPositionMode==1)CityViewSetViewportWithoutSidebar(c->view);
    else CityViewSetViewportWithSidebar(c->view);
    CityRenderSyncViewport(c->render);
}
_Static_assert(sizeof(SpriteImageRecordContext)==64&&
    offsetof(SpriteImageRecordContext,height)==0x16,"native preview image metadata");
/* Whole4FA3C0: width12 counts96 raw bytes, not12 pixels. */
__declspec(noinline) void InfoPrepareWalkerPictures(const InfoPreviewContext *c)
{
    if(c->ui->window->walkerCount<=0)return;
    int32_t frame=Add32(*c->menuBarImages,8);
    if(frame>=*c->imageCount)frame=0;
    const int32_t minimumY=c->images[frame].height;
    for(int32_t i=0;i<c->ui->window->walkerCount;++i) {
        const int32_t actor=c->ui->window->walkerIds[i];
        InfoPrepareWalkerPreview(c,c->ui->walkers[actor].gridOffset,actor);
        *c->drawX=*c->captureX;*c->drawY=*c->captureY;
        *c->drawWidth=12;*c->drawHeight=48;
        if(*c->captureX<0)*c->drawX=0;
        if(*c->captureY<minimumY)*c->drawY=minimumY;
        const SpriteRawBlitTarget target={c->surfacePixels,*c->surfacePitch,
            *c->drawX,*c->drawY,*c->drawWidth,*c->drawHeight,0,0};
        GraphicsSaveToBuffer(&target,(uint32_t *)(c->previewBase+c->previewOffsets[i]),
            *c->surfacePitch-96,0);
    }
    CityRenderCurrentView(c->render);
}

static BuildingInfoLiveContext *Ui(const InfoContentDrawContext *c)
{ return c->drawing->ui; }
static BuildingTypeRecord *Building(const InfoContentDrawContext *c)
{ return &Ui(c)->buildings[Ui(c)->window->buildingId]; }
static void Outer(const InfoContentDrawContext *c)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    PanelFrameDrawNative(c->drawing->layout->outerPanel,w->x,w->y,w->widthBlocks,w->heightBlocks);
}
static void Label(const InfoContentDrawContext *c,int32_t group,int32_t entry,int32_t x,int32_t y)
{
    const StorageInfoDrawContext *d=c->drawing;
    UiTextDrawLanguage(d->text,d->fontGreen,group,entry,x,y,*Ui(c)->fontGreen,
        0,Ui(c)->window->x,Ui(c)->window->y);
}
static void Number(const InfoContentDrawContext *c,int32_t value,int32_t x,int32_t y)
{
    const StorageInfoDrawContext *d=c->drawing;
    UiTextDrawNumber(d->text,d->fontGreen,value,'@',d->employeeSuffix,x,y,
        *Ui(c)->fontGreen,0,Ui(c)->window->x,Ui(c)->window->y);
}
static void Centered(const InfoContentDrawContext *c,int32_t group,int32_t entry,
    int32_t y,const BitmapFont *font,int32_t fontId)
{
    const BuildingInfoLiveState *w=Ui(c)->window;
    UiTextDrawCenteredLanguage(c->drawing->text,font,group,entry,w->x,y,
        w->widthBlocks*16,fontId,0,w->x,w->y);
}
static void Description(const InfoContentDrawContext *c,int32_t group,int32_t entry,int32_t y)
{
    const StorageInfoDrawContext *d=c->drawing;
    InfoUiDrawMultiline(d->layout,d->wrapped,d->fontBlack,group,entry,
        Ui(c)->window->x+32,y,(Ui(c)->window->widthBlocks-4)*16,*Ui(c)->fontBlack,
        0,Ui(c)->window->x,Ui(c)->window->y);
}
static void ResetFirstDraw(const InfoContentDrawContext *c)
{
    if(Ui(c)->window->firstDraw) {
        (void)NativeReturnZero0047d350();Ui(c)->window->firstDraw=0;
    }
}
/* Whole4FA4A0. Native terrain group is70 and title offset is8. */
void InfoDrawNoInfo(const InfoContentDrawContext *c)
{
    Outer(c);
    Centered(c,70,0,Ui(c)->window->y+8,c->drawing->fontTitle,*Ui(c)->fontTitle);
    Centered(c,13,1,Ui(c)->window->heightBlocks*16-22+Ui(c)->window->y,
        c->drawing->fontGreen,*Ui(c)->fontGreen);
}
/* Whole4FC150. */
__declspec(noinline) void InfoDrawHousePopulation(const InfoContentDrawContext *c,int32_t y)
{
    *Ui(c)->textWidth=0;
    (void)ImageDraw(c->drawing->layout->innerPanel->drawing,*c->drawing->contextIcons+13,
        Ui(c)->window->x+34,y+4);
    y+=14;
    Number(c,Building(c)->housePopulation,Ui(c)->window->x+50+*Ui(c)->textWidth,y);
    Label(c,127,20,Ui(c)->window->x+50+*Ui(c)->textWidth,y);
    const int32_t room=Building(c)->housePopulationRoom;
    if(room<0) {
        Number(c,-room,Ui(c)->window->x+50+*Ui(c)->textWidth,y);
        Label(c,127,21,Ui(c)->window->x+50+*Ui(c)->textWidth,y);
    } else if(room>0) {
        Label(c,127,22,Ui(c)->window->x+50+*Ui(c)->textWidth,y);
        Number(c,Building(c)->housePopulationRoom,Ui(c)->window->x+50+*Ui(c)->textWidth,y);
    }
}
/* Whole4FC2D0. Amount resets its own width; Native restores the saved label
 * advance by addition before drawing the final tax phrase. */
__declspec(noinline) void InfoDrawHouseTaxes(const InfoContentDrawContext *c,int32_t y)
{
    *Ui(c)->textWidth=0;
    if(Building(c)->taxCollectorService==0) {
        Label(c,127,23,Ui(c)->window->x+36,y);return;
    }
    const int32_t income=BuildingHouseTaxIncome(Ui(c)->buildings,Ui(c)->window->buildingId);
    Label(c,127,24,Ui(c)->window->x+36+*Ui(c)->textWidth,y);
    const int32_t width=*Ui(c)->textWidth;
    InfoTextDrawAmount(c->drawing->text,c->drawing->fontGreen,c->drawing->numberSuffix,
        8,0,income,Ui(c)->window->x+36+*Ui(c)->textWidth,y,*Ui(c)->fontGreen,0);
    *Ui(c)->textWidth=Add32(*Ui(c)->textWidth,width);
    Label(c,127,25,Ui(c)->window->x+36+*Ui(c)->textWidth,y);
}
/* Whole4FC3B0: Native sentiment is a signed BYTE at building+C2. */
__declspec(noinline) void InfoDrawHouseCrime(const InfoContentDrawContext *c,int32_t y)
{
    const int32_t sentiment=Building(c)->houseSentiment;
    const int32_t entry=sentiment>=50?26:sentiment>=40?27:sentiment>=30?28:
        sentiment>=20?29:sentiment>=10?30:sentiment>=1?31:32;
    Label(c,127,entry,Ui(c)->window->x+36,y);
}
/* Whole4FC4F0, keeping the genuine48894A0 child and its low-BYTE result. */
void InfoDrawFarmWorkers(const InfoContentDrawContext *c,int32_t y)
{
    if((uint8_t)BuildingHasActiveOccupant(c->occupancy,Ui(c)->window->buildingId)) {
        InfoUiDrawMultiline(c->drawing->layout,c->drawing->wrapped,c->drawing->fontGreen,
            177,Building(c)->numWorkers==0?5:6,Ui(c)->window->x+65,y+10,
            (Ui(c)->window->widthBlocks-4)*16,*Ui(c)->fontGreen,0,Ui(c)->window->x,Ui(c)->window->y);
        (void)ImageDraw(c->drawing->layout->innerPanel->drawing,*c->drawing->contextIcons+14,
            Ui(c)->window->x+40,y+6);
    } else InfoDrawEmployment(c->drawing,y);
}
static void SimpleTerrain(const InfoContentDrawContext *c,int32_t help,int32_t group,
    int32_t title,int32_t entry,int32_t prepare)
{
    Ui(c)->window->helpId=help;ResetFirstDraw(c);
    if(prepare)InfoPrepareWalkerPictures(c->previews);
    Outer(c);Centered(c,group,title,Ui(c)->window->y+10,c->drawing->fontTitle,*Ui(c)->fontTitle);
    Description(c,group,entry,Ui(c)->window->heightBlocks*16-158+Ui(c)->window->y);
}
__declspec(noinline) void InfoDrawMudWall(const InfoContentDrawContext *c)
{ SimpleTerrain(c,85,139,0,1,0); }
void InfoDrawBrickWall(const InfoContentDrawContext *c)
{ SimpleTerrain(c,85,165,0,1,0); }
void InfoDrawStrongWall(const InfoContentDrawContext *c)
{ SimpleTerrain(c,85,166,0,1,0); }
void InfoDrawStatue(const InfoContentDrawContext *c)
{ SimpleTerrain(c,79,80,0,1,1); }
void InfoDrawTriumphalArch(const InfoContentDrawContext *c)
{ SimpleTerrain(c,79,80,2,3,1); }
/* Whole5057F0. */
void InfoDrawBurningRuin(const InfoContentDrawContext *c)
{
    Ui(c)->window->helpId=0;ResetFirstDraw(c);Outer(c);
    Centered(c,111,0,Ui(c)->window->y+10,c->drawing->fontTitle,*Ui(c)->fontTitle);
    UiTextDrawLanguage(c->drawing->text,c->drawing->fontBlack,41,
        Ui(c)->window->details.rubbleType,Ui(c)->window->x+32,
        Ui(c)->window->heightBlocks*16-173+Ui(c)->window->y,*Ui(c)->fontBlack,
        0,Ui(c)->window->x,Ui(c)->window->y);
    Description(c,111,1,Ui(c)->window->heightBlocks*16-143+Ui(c)->window->y);
}

/* Whole50F0F0. Both result fields alias the actual window-state overlays. */
void InfoHouseFindWorstDesirability(const InfoWorstDesirabilityContext *c)
{
    int32_t selected=c->ui->window->buildingId;
    const BuildingTypeRecord *house=&c->ui->buildings[selected];
    int32_t left=house->x-6,right=house->x+6,top=house->y-6,bottom=house->y+6;
    *c->worstDesirabilityScore=0;*c->worstDesirabilityBuilding=0;
    if(left<0)left=0;if(top<0)top=0;
    if(right>=*c->mapWidth)right=*c->mapWidth-1;
    if(bottom>=*c->mapHeight)bottom=*c->mapHeight-1;
    uint32_t cell=(uint32_t)*c->gridOrigin+(uint32_t)top*228u+(uint32_t)left;
    const uint32_t step=(uint32_t)left-(uint32_t)right+227u;
    for(int32_t y=top;y<=bottom;++y) {
        if(left<=right) {
            const uint32_t after=cell+(uint32_t)right-(uint32_t)left+1u;
            for(int32_t x=left;x<=right;++x,++cell) {
                const int32_t id=c->buildingIds[cell];
                if(id<=0)continue;
                const BuildingTypeRecord *b=&c->ui->buildings[id];
                if(b->state!=BuildingStateInUse||id==selected)continue;
                if(b->houseSize&&b->buildingType>=c->ui->buildings[selected].buildingType)continue;
                const int32_t type=b->buildingType;
                int32_t value=c->models[type].desirabilityValue;
                if(value>=0)continue;
                const int32_t change=c->models[type].desirabilityStepSize;
                const int32_t range=c->models[type].desirabilityRange;
                house=&c->ui->buildings[selected];
                const int32_t dx=x>house->x?x-house->x:house->x-x;
                const int32_t dy=y>house->y?y-house->y:house->y-y;
                *c->distanceX=dx;*c->distanceY=dy;
                const int32_t distance=dx<dy?dy:dx;
                if(distance<=range) {
                    if(distance>1)value=Add32(value,Mul32(distance-1,(uint32_t)change));
                    if(value<*c->worstDesirabilityScore) {
                        *c->worstDesirabilityScore=value;
                        *c->worstDesirabilityBuilding=type==FortGround?
                            BuildingFollowLink(c->ui->buildings,id):id;
                    }
                }
                selected=c->ui->window->buildingId;
            }
            cell=after;
        }
        cell+=step;
    }
}
_Static_assert(sizeof(InfoEmpireCulture)==8,"native empire culture stride");
static int TradeLimit(const InfoHouseTradeContext *c,int32_t city)
{
    const ScenarioPlayerRuntime *p=&c->supply->players[*c->supply->currentPlayer];
    return EmpireCityHasTradeLimit(c->supply->cities,c->supply->routeLimits,
        city,LuxuryGoods,p->raTradeBonusMonths,p->raTradePenaltyMonths,p->raTradeMinorPenaltyMonths);
}
/* Whole50E3C0. The import selector is the low BYTE; counters are not reset. */
__declspec(noinline) int32_t InfoHouseTradeGoods(const InfoHouseTradeContext *c,int32_t counts[16],int32_t imports)
{
    if((uint8_t)imports==0) {
        if(EmpireCanProduceResourcePotentially(c->supply,Gems))counts[0]=1;
    } else if(*c->luxuryIndustryCount<1)counts[0]=1;
    for(int32_t id=1;id<61;++id) {
        const EmpireCityRecord *city=&c->supply->cities[id];
        if(city->inUse&&(city->kind==EmpireCityPharaohTrade||city->kind==EmpireCityEgyptianTrade||city->kind==EmpireCityForeignTrade)&&city->sells[19]&&TradeLimit(c,id)) {
            const int32_t slot=c->cultures[city->nameId].luxuryName-38;
            counts[slot]=Add32(counts[slot],1);
        }
    }
    if((uint8_t)imports!=0) {
        for(int32_t id=1;id<61;++id) {
            const EmpireCityRecord *city=&c->supply->cities[id];
            if(city->inUse&&(*c->luxuryImportStatus==TradeStatusImport||*c->luxuryImportStatus==TradeStatusImportAsNeeded)&&
                city->sells[19]&&TradeLimit(c,id)) {
                const int32_t slot=c->cultures[city->nameId].luxuryName-38;
                if(counts[slot]!=0)counts[slot]=0;
            }
        }
    }
    int32_t count=0;for(int32_t i=0;i<16;++i)if(counts[i]!=0)++count;
    return count;
}

_Static_assert(offsetof(WalkerQueryRecord,reserved06e)==0x6e&&
    offsetof(WalkerQueryRecord,destinationPayload074)==0x74&&
    offsetof(WalkerQueryRecord,reserved07c)==0x7c&&
    offsetof(WalkerQueryRecord,reserved131)==0x131,
    "native walker city, signed load, phrase and tutorial overlays");
_Static_assert(sizeof(TraderRecord)==88&&
    offsetof(TraderRecord,boughtResources)==8&&
    offsetof(TraderRecord,soldResources)==44,"native trader information rows");

static BuildingInfoLiveContext *WalkerUi(const InfoWalkerContentContext *c)
{ return Ui(c->content); }
static void WalkerText(const InfoWalkerContentContext *c,int32_t group,
    int32_t entry,int32_t x,int32_t y,int32_t nameFont)
{
    const StorageInfoDrawContext *d=c->content->drawing;
    const BuildingInfoLiveState *w=WalkerUi(c)->window;
    UiTextDrawLanguage(d->text,nameFont?c->fontName:d->fontGreen,
        group,entry,x,y,nameFont?*c->fontNameId:*WalkerUi(c)->fontGreen,0,w->x,w->y);
}
static void WalkerImage(void *data,int32_t image,int32_t x,int32_t y)
{
    const InfoWalkerContentContext *c=data;
    (void)ImageDraw(c->content->drawing->layout->innerPanel->drawing,image,x,y);
}
static void WalkerPortrait(const InfoWalkerContentContext *c,int32_t image)
{
    if(image>=0)WalkerImage((void *)c,image,WalkerUi(c)->window->x+28,
        WalkerUi(c)->window->y+112);
}
static void WalkerName(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f,int32_t x)
{
    if(f->nameGroup!=-1)WalkerText(c,f->nameGroup,f->nameId,x,
        WalkerUi(c)->window->y+108,1);
}
static void WalkerKind(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f,int32_t type)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    *u->textWidth=0;WalkerName(c,f,u->window->x+90);*u->textWidth=0;
    WalkerText(c,64,type,u->window->x+92,u->window->y+139,0);
}
static void WalkerPhrase(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f,int32_t group,int32_t y)
{
    const int32_t phrase=f->reserved07c[1];
    if(group!=-1&&phrase<128) {
        const StorageInfoDrawContext *d=c->content->drawing;
        const BuildingInfoLiveState *w=WalkerUi(c)->window;
        InfoUiDrawMultiline(d->layout,d->wrapped,d->fontGreen,group,phrase,
            w->x+90,w->y+y,(w->widthBlocks-9)*16,*WalkerUi(c)->fontGreen,0,w->x,w->y);
    }
}
static int32_t ResourceIsStone(int32_t resource)
{ return resource==PlainStone||resource==Limestone||resource==Granite||resource==Sandstone||resource==Marble; }
static int32_t ResourceIsUnit(int32_t resource)
{ return ResourceIsStone(resource)||resource==Chariots||resource==Weapons||resource==Deben; }
static int32_t DockerIdle(const WalkerQueryRecord *f)
{ return f->type==Docker&&f->actionState==DockerActionIdle; }
static int32_t CarrierReturning(const WalkerQueryRecord *f)
{
    const int32_t a=f->actionState;
    return (f->type==DeliveryMan&&a==15)||(f->type==Warehouseman&&(a==11||a==14||a==17))||
        (f->type==Docker&&(a==10||a==13||a==14));
}
static void CarrierRoute(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f)
{
    const int32_t home=f->buildingId,destination=f->entertainmentBuildingId;
    if(home==0||destination==0)return;
    BuildingInfoLiveContext *u=WalkerUi(c);*u->textWidth=0;
    const int32_t returning=CarrierReturning(f);
    if(DockerIdle(f))return;
    const int32_t target=returning?home:destination,source=returning?destination:home;
    const int32_t x=u->window->x+40,y=u->window->y+200;
    WalkerText(c,129,returning?16:15,x,y,0);
    WalkerText(c,41,u->buildings[target].buildingType,x+*u->textWidth,y,0);
    WalkerText(c,129,14,x+*u->textWidth,y,0);
    WalkerText(c,41,u->buildings[source].buildingType,x+*u->textWidth,y,0);
}
static void CarrierLoadName(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f,int32_t amount)
{
    if(amount==0)return;
    BuildingInfoLiveContext *u=WalkerUi(c);
    const int32_t r=f->resourceId,x=u->window->x+110,y=u->window->y+152;
    if(ResourceIsStone(r))WalkerText(c,99,amount==1?23:24,x+*u->textWidth,y,0);
    else if(r!=28&&r!=10&&r!=ResourceNone)WalkerText(c,129,20,x+*u->textWidth,y,0);
    WalkerText(c,23,((r==Chariots||r==Weapons)&&amount!=1)?r+54:r,x+*u->textWidth,y,0);
}
static void CarrierInfo(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f,int32_t image,int32_t phrase)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    WalkerPortrait(c,image);*u->textWidth=0;WalkerName(c,f,u->window->x+90);
    *u->textWidth=0;
    WalkerText(c,41,u->buildings[f->buildingId].buildingType,u->window->x+92,u->window->y+139,0);
    WalkerText(c,64,4,u->window->x+92+*u->textWidth,u->window->y+139,0);
    *u->textWidth=0;
    if(!DockerIdle(f)&&f->destinationPayload074!=0&&f->resourceId!=ResourceNone)
        WalkerImage((void *)c,*u->resourceImages+f->resourceId,u->window->x+92,u->window->y+150);
    const uint32_t bits=f->destinationPayload074;
    int32_t amount=bits<=INT16_MAX?(int32_t)bits:(int32_t)bits-65536;
    if(ResourceIsUnit(f->resourceId))amount/=100;
    if(amount!=0)Number(c->content,amount,u->window->x+110+*u->textWidth,u->window->y+152);
    CarrierLoadName(c,f,amount);WalkerPhrase(c,f,phrase,170);CarrierRoute(c,f);
}
static int32_t WalkerTradeLimit(const InfoWalkerContentContext *c,int32_t city,int32_t r)
{
    const EmpireSupplyContext *s=c->supply;
    const ScenarioPlayerRuntime *p=&s->players[*s->currentPlayer];
    return EmpireCityHasTradeLimit(s->cities,s->routeLimits,city,r,
        p->raTradeBonusMonths,p->raTradePenaltyMonths,p->raTradeMinorPenaltyMonths);
}
static void CityTradeRow(const InfoWalkerContentContext *c,
    const uint8_t *trades,int32_t city,int32_t text,int32_t y,int32_t iconY)
{
    BuildingInfoLiveContext *u=WalkerUi(c);*u->textWidth=0;
    WalkerText(c,129,text,u->window->x+40,u->window->y+y,0);
    for(int32_t r=1;r<36;++r)if(trades[r]&&WalkerTradeLimit(c,city,r)) {
        WalkerImage((void *)c,*u->resourceImages+r,u->window->x+40+*u->textWidth,u->window->y+iconY);
        *u->textWidth=Add32(*u->textWidth,25);
    }
}
static void TraderRow(const InfoWalkerContentContext *c,
    const uint8_t *amounts,int32_t text,int32_t y,int32_t iconY)
{
    BuildingInfoLiveContext *u=WalkerUi(c);*u->textWidth=0;
    WalkerText(c,129,text,u->window->x+40,u->window->y+y,0);
    for(int32_t r=1;r<36;++r)if(amounts[r]) {
        const int32_t amount=ResourceIsUnit(r)?amounts[r]:amounts[r]*100;
        Number(c->content,amount,u->window->x+40+*u->textWidth,u->window->y+y);
        WalkerImage((void *)c,*u->resourceImages+r,u->window->x+40+*u->textWidth,u->window->y+iconY);
        *u->textWidth=Add32(*u->textWidth,25);
    }
}
static const WalkerQueryRecord *TraderInfo(const InfoWalkerContentContext *c,
    const WalkerQueryRecord *f,int32_t type)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    if(f->type==CaravanDonkey)f=&u->walkers[f->leadingWalkerId];
    if(f->type==CaravanDonkey)f=&u->walkers[f->leadingWalkerId];
    const int32_t city=f->reserved06e[0];
    *u->textWidth=0;
    WalkerText(c,64,type,u->window->x+40,u->window->y+110,0);
    WalkerText(c,*c->classicalNames?21:195,c->supply->cities[city].nameId,
        u->window->x+40+*u->textWidth,u->window->y+110,0);
    const TraderRecord *t=&c->traders[f->traderRecordId];
    const int32_t traded=t->soldCount!=0||t->boughtCount!=0,a=f->actionState;
    int32_t text;
    if(type==TradeShip)text=a==TradeShipActionAtWaitingPoint?6:a==TradeShipActionDocked?7:a==TradeShipActionLeaving?8:9;
    else text=a==TradeCaravanActionTrading?10:a==TradeCaravanActionLeaving?(traded?8:13):a==TradeCaravanActionToYard?12:8;
    WalkerText(c,129,text,u->window->x+40,u->window->y+150,0);
    if(!traded) {
        CityTradeRow(c,c->supply->cities[city].buys,city,2,170,167);
        CityTradeRow(c,c->supply->cities[city].sells,city,3,200,197);
    } else {
        TraderRow(c,t->boughtResources,4,170,167);
        TraderRow(c,t->soldResources,5,200,197);
    }
    return f;
}
static void WalkerGoods(const InfoWalkerContentContext *c,
    int32_t walker,int32_t delivered,int32_t x,int32_t y)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    if(delivered)BuildingInfoDrawWalkerGoods(u->walkers,walker,x,y,
        *u->resourceImages,u->textWidth,WalkerImage,(void *)c);
    else BuildingInfoDrawCarriedGoods(u->walkers,walker,x,y,
        *u->resourceImages,u->textWidth,WalkerImage,(void *)c);
}
/* Whole4FAB20. The helper split follows the existing complete Window.c;
 * constants, saved-pool overlays and fonts are pinned to the Native body. */
__declspec(noinline) void InfoDrawWalker(const InfoWalkerContentContext *c,int32_t walker)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    const BuildingInfoLiveState *w=u->window;
    const WalkerQueryRecord *f=&u->walkers[walker];
    int32_t type=f->type;
    const int32_t phrase=InfoWalkerPortraitCode(c->portraitCodes,walker);
    if(type==FestivalPriest)type=f->resourceId;
    u->window->helpId=42;
    int32_t image=BuildingInfoWalkerBigImage(u->walkers,u->buildings,
        c->portraitScripts,c->portraitImages,c->portraitCodes->selectedScenario,walker);
    InfoLayoutDrawBorder(c->content->drawing->layout,0,w->x+24,w->y+102,
        (w->widthBlocks-3)*16,122,0,w->x,w->y);
    const int32_t ownType=f->type;
    if(type==TradeCaravan||type==TradeShip||type==CaravanDonkey)f=TraderInfo(c,f,type);
    else if((type>=EnemyArcher&&type<=Enemy53)||type==BedouinInfantry) {
        *u->textWidth=0;WalkerName(c,f,w->x+28);*u->textWidth=0;
        WalkerText(c,37,u->formations[f->formationId60].enemyType+14,w->x+28,w->y+149,0);
    } else if(ownType==EnemyTransport||ownType==EnemyWarship||ownType==EgyptianWarship||ownType==EgyptianTransport) {
        *u->textWidth=0;WalkerText(c,64,ownType,w->x+28,w->y+108,1);
    } else if(ownType==FishingBoat||(ownType>=Shipwreck&&ownType<=Antelope)) {
        WalkerPortrait(c,image);*u->textWidth=0;
        WalkerText(c,64,type,w->x+92,w->y+139,0);
    } else if(type==DeliveryMan||type==Warehouseman||type==Docker)CarrierInfo(c,f,image,phrase);
    else if(type==BazaarBuyer) {
        WalkerPortrait(c,image);WalkerKind(c,f,BazaarBuyer);
        if(f->actionState==MarketBuyerActionToSource||f->actionState==MarketBuyerActionReturnHome) {
            WalkerText(c,129,f->actionState==MarketBuyerActionToSource?17:18,w->x+90+*u->textWidth,w->y+139,0);
            WalkerGoods(c,walker,f->actionState==MarketBuyerActionReturnHome,w->x+90+*u->textWidth,w->y+135);
        }
        WalkerPhrase(c,f,phrase,160);
    } else if(type==DeliveryBoy) {
        static const int32_t resources[12]={Grain,Meat,Lettuce,Chickpeas,Pomegranates,Figs,Fish,GameMeat,Beer,Pottery,Linen,LuxuryGoods};
        WalkerPortrait(c,image);
        const int32_t slot=f->carrierStockIndex,resource=slot<12?resources[slot]:-1;
        WalkerKind(c,f,DeliveryBoy);
        WalkerText(c,129,21,w->x+90+*u->textWidth,w->y+139,0);
        BuildingInfoDrawResourceIcon(resource,w->x+90+*u->textWidth,w->y+135,
            *u->resourceImages,u->textWidth,WalkerImage,(void *)c);
        WalkerPhrase(c,f,phrase,160);
    } else if(type==Hunter) {
        WalkerKind(c,f,Hunter);WalkerPortrait(c,image);
        if(f->actionState==HunterActionReturning) {
            WalkerText(c,129,18,w->x+94+*u->textWidth,w->y+139,0);
            WalkerImage((void *)c,*u->resourceImages+8,w->x+94+*u->textWidth,w->y+135);
        }
        WalkerPhrase(c,f,phrase,160);
    } else {
        if(ownType==Sled)image=-1;
        if(ownType==Laborer)type=f->leadingWalkerId?SledPuller:Laborer;
        WalkerPortrait(c,image);*u->textWidth=0;
        if(f->nameGroup>=0)WalkerText(c,f->nameGroup,f->nameId,w->x+90,w->y+108,1);
        *u->textWidth=0;
        if(type==Priest&&BuildingGroupIndex(u->buildings,f->buildingId)==4)
            WalkerText(c,59,38,w->x+92+*u->textWidth,w->y+139,0);
        else WalkerText(c,64,type,w->x+92+*u->textWidth,w->y+139,0);
        WalkerPhrase(c,f,phrase,160);
    }
    const int32_t button=f->reserved131;
    if(button!=0&&u->tutorialFlags[button]) {
        ImageButtonDrawState buttons=*c->imageButtons;
        buttons.drawSprite=WalkerImage;buttons.userData=(void *)c;
        ImageButtonsDraw(w->x+40,w->y+w->heightBlocks*16-40,
            u->tutorialButtons[button].buttons,1,&buttons);
    }
}

/* Whole4FA780. EADCE4 is the selected list index, independent of the
 * minimum-desirability score atEADCD8. Picture offsets are raw BYTE offsets. */
__declspec(noinline) void InfoDrawWalkerList(const InfoWalkerContentContext *c)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    BuildingInfoLiveState *w=u->window;
    const InfoLayoutDrawContext *layout=c->content->drawing->layout;
    InfoLayoutDrawInnerPanel(layout,w->x+16,w->y+40,w->widthBlocks-2,12,w->x,w->y);
    if(w->walkerCount<=0) {
        Centered(c->content,70,0,w->y+120,c->content->drawing->fontGreen,*u->fontGreen);
        w->selection=1;return;
    }
    const InfoPreviewContext *p=c->content->previews;
    int32_t dx=0;
    for(int32_t i=0;i<w->walkerCount;++i,dx+=60) {
        InfoLayoutDrawBorder(layout,0,w->x+dx+25,w->y+45,52,52,
            i==w->selectedWalkerIndex,w->x,w->y);
        *p->drawX=w->x+dx+27;*p->drawY=w->y+47;
        *p->drawWidth=12;*p->drawHeight=48;
        const SpriteRawBlitTarget target={p->surfacePixels,*p->surfacePitch,
            *p->drawX,*p->drawY,12,48,0,0};
        GraphicsDrawFromBuffer(&target,
            (const uint32_t *)(p->previewBase+p->previewOffsets[i]),
            *p->surfacePitch-96,0);
    }
    InfoDrawWalker(c,w->walkerIds[w->selectedWalkerIndex]);w->selection=1;
}

/* These adapters bind the terrain leaves' native children to the panel,
 * text and walker-list providers; none replaces an artwork operation. */
static void TerrainPanel(void *data,int32_t x,int32_t y,int32_t width,int32_t height)
{
    const InfoWalkerContentContext *c=data;
    PanelFrameDrawNative(c->content->drawing->layout->outerPanel,x,y,width,height);
}
static void TerrainCentered(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color,int32_t originX,int32_t originY)
{
    const InfoWalkerContentContext *c=data;
    UiTextDrawCenteredLanguage(c->content->drawing->text,c->content->drawing->fontTitle,
        group,entry,x,y,width,font,(uint16_t)color,originX,originY);
}
static void TerrainMultiline(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t width,int32_t font,int32_t color,int32_t originX,int32_t originY)
{
    const StorageInfoDrawContext *d=((const InfoWalkerContentContext *)data)->content->drawing;
    InfoUiDrawMultiline(d->layout,d->wrapped,d->fontBlack,group,entry,x,y,width,
        font,(uint16_t)color,originX,originY);
}
static void TerrainLanguage(void *data,int32_t group,int32_t entry,int32_t x,int32_t y,
    int32_t font,int32_t color,int32_t originX,int32_t originY)
{
    const StorageInfoDrawContext *d=((const InfoWalkerContentContext *)data)->content->drawing;
    UiTextDrawLanguage(d->text,d->fontBlack,group,entry,x,y,font,(uint16_t)color,
        originX,originY);
}
static void TerrainPrepare(void *data)
{ InfoPrepareWalkerPictures(((const InfoWalkerContentContext *)data)->content->previews); }
static void TerrainWalkers(void *data)
{ InfoDrawWalkerList(data); }
static void TerrainLeaf(const InfoWalkerContentContext *c,int32_t kind)
{
    BuildingInfoLiveContext *u=WalkerUi(c);
    const TerrainPanelContext p={u->window,u->fontTitle,u->fontBlack,
        TerrainPanel,TerrainCentered,TerrainMultiline,TerrainLanguage,
        TerrainPrepare,TerrainWalkers,(void *)c};
    if(kind==0)DrawGardensPanel(&p);
    else if(kind==1)DrawCanalPanel(&p);
    else if(kind==2)DrawPlazaPanel(&p);
    else DrawRuinsPanel(&p);
}
/* Whole4FA530. All special terrain branches use complete canonical leaves;
 * the first selected voice follows the real speech/sample stream providers. */
void InfoDrawTerrain(const InfoTerrainContentContext *c)
{
    const InfoWalkerContentContext *a=c->walkers;
    BuildingInfoLiveContext *u=WalkerUi(a);
    BuildingInfoLiveState *w=u->window;
    const int32_t kind=w->terrainKind;
    w->helpId=kind==TerrainInfoRoad?57:kind==TerrainInfoIrrigationDitch?59:(kind==TerrainInfoMudWall||kind==TerrainInfoBrickWall||kind==TerrainInfoWall)?85:kind==TerrainInfoBridge?58:0;
    if(kind==TerrainInfoGardens){TerrainLeaf(a,0);return;}
    if(kind==TerrainInfoPlaza&&w->walkerCount<=0){TerrainLeaf(a,2);return;}
    if(kind==TerrainInfoMudWall){InfoDrawMudWall(a->content);return;}
    if(kind==TerrainInfoBrickWall){InfoDrawBrickWall(a->content);return;}
    if(kind==TerrainInfoWall){InfoDrawStrongWall(a->content);return;}
    if(kind==TerrainInfoIrrigationDitch){TerrainLeaf(a,1);return;}
    if(kind==TerrainInfoRubble){TerrainLeaf(a,3);return;}
    if(w->firstDraw) {
        w->firstDraw=0;
        if(w->walkerCount<=0)(void)NativeReturnZero0047d350();
        else InfoWalkerSelectionVoice(c->selectionVoice);
    }
    if(w->walkerCount>0) {
        const int32_t walker=w->walkerIds[w->selectedWalkerIndex];
        if(walker!=0)w->helpId=u->walkers[walker].type<Shipwreck?42:330;
    }
    InfoPrepareWalkerPictures(a->content->previews);Outer(a->content);
    if(w->walkerCount==0)Centered(a->content,70,w->terrainKind+10,w->y+10,
        a->content->drawing->fontTitle,*u->fontTitle);
    if(w->terrainKind!=TerrainInfoRoad&&w->terrainKind!=TerrainInfoPlaza) {
        const StorageInfoDrawContext *d=a->content->drawing;
        InfoUiDrawMultiline(d->layout,d->wrapped,d->fontBlack,70,
            w->terrainKind==TerrainInfoWater?39:w->terrainKind+36,w->x+36,
            w->y+w->heightBlocks*16-113,(w->widthBlocks-4)*16,*u->fontBlack,0,w->x,w->y);
    }
    InfoDrawWalkerList(a);
}

/* Whole50EFB0. The road child is the genuine47FE60 radius-search owner. */
void InfoDrawVacantLot(const InfoHouseContentContext *c)
{
    const InfoContentDrawContext *d=c->walkers->content;
    const BuildingInfoLiveState *w=Ui(d)->window;
    InfoPrepareWalkerPictures(d->previews);Outer(d);
    Centered(d,128,0,w->y+8,d->drawing->fontTitle,*Ui(d)->fontTitle);
    Centered(d,13,1,w->y+w->heightBlocks*16-22,d->drawing->fontBlack,*Ui(d)->fontBlack);
    InfoDrawWalkerList(c->walkers);
    const BuildingTypeRecord *b=Building(d);
    const uint32_t road=MapRoadExistsWithinDistance(c->roads,b->x,b->y,1,2);
    Description(d,128,road?1:2,w->y+w->heightBlocks*16-113);
}

_Static_assert(offsetof(HouseEconomyRecord,evolveText)==0x85&&
    offsetof(BuildingTypeRecord,renderWarning087)==0x87&&
    offsetof(BuildingTypeRecord,nativeF0)==0xf0,"native house condition overlays");
static int32_t HouseInventoryIndex(int32_t resource)
{
    if(resource>=1&&resource<=GameMeat)return resource-1;
    switch(resource) {
    case Pottery:return 9;case Beer:return 8;case Linen:return 10;case LuxuryGoods:return 11;
    default:return -1;
    }
}
static void HouseGood(const InfoHouseContentContext *c,int32_t resource,
    int32_t dx,int32_t y)
{
    const InfoContentDrawContext *a=c->walkers->content;
    const StorageInfoDrawContext *d=a->drawing;
    BuildingInfoLiveContext *u=Ui(a);const BuildingInfoLiveState *w=u->window;
    (void)ImageDraw(d->layout->innerPanel->drawing,*u->resourceImages+resource,w->x+dx+32,y);
    const HouseEconomyRecord *h=&c->houses[w->buildingId];
    const int32_t index=HouseInventoryIndex(resource);
    const uint32_t bits=h->unsupportedFood;
    const int32_t amount=index>=0?h->marketStock[index]:
        bits<=INT16_MAX?(int32_t)bits:(int32_t)bits-65536;
    UiTextDrawNumber(d->text,d->fontBlack,amount,'@',d->employeeSuffix,
        w->x+dx+64,y,*u->fontBlack,0,w->x,w->y);
}
static void HouseLabel(const InfoHouseContentContext *c,int32_t group,
    int32_t entry,int32_t x,int32_t y,uint16_t color)
{
    const InfoContentDrawContext *a=c->walkers->content;
    const StorageInfoDrawContext *d=a->drawing;
    const BuildingInfoLiveState *w=Ui(a)->window;
    UiTextDrawLanguage(d->text,d->fontBlack,group,entry,x,y,*Ui(a)->fontBlack,
        color,w->x,w->y);
}
static void HouseRaw(const InfoHouseContentContext *c,const uint8_t *text,int32_t x,int32_t y)
{
    const StorageInfoDrawContext *d=c->walkers->content->drawing;
    BitmapTextDrawNative(d->fontBlack,d->text->drawing,text,x,y,
        *d->ui->fontBlack,0);
}
static void HouseNeededGoods(const InfoHouseContentContext *c,
    const int32_t counts[16],int32_t count,int32_t imports)
{
    const InfoContentDrawContext *a=c->walkers->content;
    BuildingInfoLiveContext *u=Ui(a);
    int32_t *const advance=a->drawing->text->drawing->cursorY;
    const int32_t firstY=*advance;int32_t drawn=0;
    for(int32_t i=0;i<16;++i)if(counts[i]) {
        int32_t line=imports?firstY:*advance;
        if(count>1&&drawn==count-1)
            HouseRaw(c,c->listOr,u->window->x+32+*u->textWidth,u->window->y+line+23);
        else if(drawn>0)
            HouseRaw(c,c->comma,u->window->x+32+*u->textWidth,u->window->y+line+23);
        line=imports?firstY:*advance;
        HouseLabel(c,23,i+39,u->window->x+32+*u->textWidth,u->window->y+line+23,0);
        if(++drawn>=count)return;
    }
}
static void HouseEvolveGoods(const InfoHouseContentContext *c,int32_t imports)
{
    int32_t counts[16]={0};
    int32_t count=InfoHouseTradeGoods(c->trade,counts,imports);
    if(count>4)count=4;
    else if(count==0){count=1;counts[0]=1;}
    const InfoContentDrawContext *a=c->walkers->content;
    BuildingInfoLiveContext *u=Ui(a);
    *u->textWidth=0;*a->drawing->text->drawing->cursorY=0;
    Description(a,127,c->houses[u->window->buildingId].evolveText+40,u->window->y+36);
    *a->drawing->text->drawing->cursorY=Add32(*a->drawing->text->drawing->cursorY,16);
    *u->textWidth=0;HouseNeededGoods(c,counts,count,imports);
}
static void HouseWorst(const InfoHouseContentContext *c)
{
    const InfoContentDrawContext *a=c->walkers->content;
    BuildingInfoLiveContext *u=Ui(a);const BuildingInfoLiveState *w=u->window;
    *u->textWidth=0;*a->drawing->text->drawing->cursorY=0;
    HouseLabel(c,127,c->houses[w->buildingId].evolveText+40,w->x+32,w->y+36,0);
    const BuildingTypeRecord *worst=&u->buildings[w->worstDesirabilityBuilding];
    const int32_t vacant=worst->buildingType==HouseCrudeHut&&worst->housePopulation==0;
    HouseLabel(c,vacant?128:41,vacant?0:worst->buildingType,w->x+32+*u->textWidth,w->y+36,0xf800);
    HouseRaw(c,c->closeParenthesis,w->x+32+*u->textWidth,w->y+36);
    Description(a,127,c->houses[w->buildingId].evolveText+41,w->y+52);
}
/* Whole50E570. Inventory WORDs, evolve BYTE, sickness BYTE and elapsed
 * condition DWORD retain their Native widths and actual pool aliases. */
void InfoDrawHouse(const InfoHouseContentContext *c)
{
    const InfoContentDrawContext *a=c->walkers->content;
    const StorageInfoDrawContext *d=a->drawing;
    BuildingInfoLiveContext *u=Ui(a);BuildingInfoLiveState *w=u->window;
    const int32_t levelTitle=Building(a)->buildingType-10;
    w->helpId=56;ResetFirstDraw(a);
    if(Building(a)->housePopulation<=0&&Building(a)->renderWarning087==0) {
        InfoDrawVacantLot(c);return;
    }
    Outer(a);Centered(a,29,levelTitle,w->y+10,d->fontTitle,*u->fontTitle);
    w->detailsShown=0;
    InfoLayoutDrawInnerPanel(d->layout,w->x+16,w->y+148,w->widthBlocks-2,10,w->x,w->y);
    InfoDrawHousePopulation(a,w->y+154);
    InfoDrawHouseTaxes(a,w->y+194);InfoDrawHouseCrime(a,w->y+214);
    if(c->models[c->houses[w->buildingId].level].foodTypes==0)
        InfoUiDrawMultiline(d->layout,d->wrapped,d->fontGreen,127,33,w->x+36,w->y+234,
            (w->widthBlocks-6)*16,*u->fontGreen,0,w->x,w->y);
    for(int32_t i=0;i<*u->foodCount;++i)
        if(u->foods[i]!=0)HouseGood(c,u->foods[i],i*110,w->y+110);
    static const int32_t goods[4]={Pottery,LuxuryGoods,Linen,Beer};
    for(int32_t i=0;i<4;++i)HouseGood(c,goods[i],i*110,w->y+130);
    const int32_t sickness=Building(a)->renderWarning087;
    if(sickness==1||sickness==2) {
        *u->textWidth=0;Description(a,127,sickness==1?107:109,w->y+76);
        InfoTextDrawAmount(d->text,d->fontBlack,d->numberSuffix,8,4,
            Building(a)->nativeF0,w->x+32+*u->textWidth,w->y+76,*u->fontBlack,0);
        return;
    }
    const int32_t evolve=c->houses[w->buildingId].evolveText;
    if(evolve==62)HouseWorst(c);
    else if(evolve==68||evolve==72)HouseEvolveGoods(c,0);
    else if(evolve==70||evolve==74)HouseEvolveGoods(c,1);
    else Description(a,127,evolve+40,w->y+36);
}
