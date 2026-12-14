#include "ui/BuildingInfoDrawLive.h"
#include "walker/WalkerActionIds.h"
#include "commerce/ResourceIds.h"
#include "ui/WindowIds.h"
#include "core/IntegerClamp.h"
#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"
#include "core/StaticObjects.h"
#include <stddef.h>
#include "walker/WalkerStateIds.h"

static int32_t SignedBits(uint32_t x)
{ return x<=INT32_MAX?(int32_t)x:(int32_t)(x&INT32_MAX)-INT32_MAX-1; }
static int32_t Add32(int32_t a,int32_t b)
{ return SignedBits((uint32_t)a+(uint32_t)b); }
static int32_t Sub32(int32_t a,int32_t b)
{ return SignedBits((uint32_t)a-(uint32_t)b); }
static int32_t Mul32(int32_t a,uint32_t b)
{ return SignedBits((uint32_t)a*b); }

static UiLayoutNode *LayoutNode(const InfoLayoutDrawContext *c,
    int32_t kind,int32_t x,int32_t y,int32_t originX,int32_t originY,
    int32_t *relativeX,int32_t *relativeY)
{
    if(c->layout->state->initialized==0)UiLayoutInitialize(c->layout);
    *relativeX=Sub32(x,originX);*relativeY=Sub32(y,originY);
    const uint8_t window=*c->windowId;
    const int32_t key=UiLayoutWindowKey(window,
        window==WindowAdvisors?*c->windowSevenLayoutBase:0);
    return UiLayoutFind(c->layout->state->entries,kind,key,*relativeX,*relativeY);
}

/* Whole4D63D0, using the real layout/highlight/border child algorithms. */
void InfoLayoutDrawBorder(const InfoLayoutDrawContext *c,
    int32_t style,int32_t x,int32_t y,int32_t width,int32_t height,
    int32_t flags,int32_t originX,int32_t originY)
{
    int32_t relativeX,relativeY;
    const UiLayoutNode *node=LayoutNode(c,3,x,y,originX,originY,&relativeX,&relativeY);
    if(node) {
        relativeX=node->values08[0];relativeY=node->values08[1];
        width=node->values08[2];height=node->values08[3];
    }
    UiLayoutHighlight(c->highlight,3,x,y,width,height,
        relativeX,relativeY,originX,originY);
    ButtonBorderDraw(c->border,style,Add32(relativeX,originX),
        Add32(relativeY,originY),width,height,(uint32_t)flags);
}

/* Whole4D65B0. Marked dimensions are blocks, while the two edit borders
 * use pixels; the generic text/frame highlight helper cannot substitute. */
void InfoLayoutDrawInnerPanel(const InfoLayoutDrawContext *c,
    int32_t x,int32_t y,int32_t widthBlocks,int32_t heightBlocks,
    int32_t originX,int32_t originY)
{
    int32_t keyX,keyY;
    const UiLayoutNode *node=LayoutNode(c,4,x,y,originX,originY,&keyX,&keyY);
    int32_t relativeX=keyX,relativeY=keyY;
    if(node) {
        relativeX=node->values08[0];relativeY=node->values08[1];
        widthBlocks=node->values08[2];heightBlocks=node->values08[3];
    }
    const int32_t screenX=Add32(relativeX,originX),screenY=Add32(relativeY,originY);
    LayoutHighlightState *highlight=c->highlight;
    if(highlight->editMode==4) {
        const int32_t width=Mul32(widthBlocks,16),height=Mul32(heightBlocks,16);
        if(screenX<highlight->mouseX&&highlight->mouseX<Add32(screenX,width)&&
           screenY<highlight->mouseY&&highlight->mouseY<Add32(screenY,height)) {
            highlight->clearHighlight(highlight->userData);
            highlight->markedX=relativeX;highlight->markedY=relativeY;
            highlight->markedWidth=widthBlocks;highlight->markedHeight=heightBlocks;
            highlight->markedKeyX=keyX;highlight->markedKeyY=keyY;
            ButtonBorderDraw(c->border,1,screenX,screenY,width,height,0xffffu);
            ButtonBorderDraw(c->border,0,screenX,screenY,width,height,0xffffu);
        }
    }
    InnerPanelFrameDrawNative(c->innerPanel,screenX,screenY,widthBlocks,heightBlocks);
}

/* Whole4256A0. Image/coordinate globals remain shared with the real draw. */
void InfoSquareButtonsDraw(const InfoSquareDrawContext *c,
    int32_t x,int32_t y,const SquareButtonRecord *buttons,int32_t count)
{
    for(int32_t i=0;i<count;++i) {
        const SquareButtonRecord *button=&buttons[i];
        *c->drawX=Add32(x,button->x);*c->drawY=Add32(y,button->y);
        int32_t Image=button->image;
        if(button->trigger==4||button->trigger==5) {
            if(button->countdown)Image=Add32(Image,-1);
        } else if(button->pressed)Image=Add32(Image,1);
        *c->currentImage=(uint32_t)Image;
        (void)ImageDraw(c->drawing,Image,*c->drawX,*c->drawY);
        if(button->countdown)*c->uiRedraw=1;
    }
}

/* Whole40D1B0; successful drag requests redraw2 before storing the DWORD. */
int32_t InfoStorageScrollbar(BuildingInfoLiveContext *c,
    uint8_t leftDown,int32_t cursorX,int32_t cursorY)
{
    int32_t rows=StorageOrdersVisibleRows(*c->displayMode);
    if(*c->resourceCount<=rows||!leftDown)return 0;
    rows=StorageOrdersVisibleRows(*c->displayMode);
    const int32_t extra=Sub32(*c->resourceCount,rows);
    rows=StorageOrdersVisibleRows(*c->displayMode);
    const int32_t span=Mul32(Sub32(Int32DivideRoundUp(Mul32(rows,4),3),6),16);
    const int32_t origin=c->window->x;
    if(cursorX<Add32(origin,414)||cursorX>Add32(origin,446)||
       cursorY<106||cursorY>Add32(span,122))return 0;
    int32_t position=Sub32(cursorY,106);
    if(position>span)position=span;
    const int32_t percentage=ScaleValueToPercent(position,span).value;
    const int32_t value=Add32(AdjustByPercentage(extra,percentage),1);
    const int32_t Building=c->window->buildingId;
    *c->redrawRequested=2;c->buildings[Building].firstResourceRow=value;
    return 1;
}

/* Whole4D6160, reusing the mapped4CCFD0 wrapped bitmap-text owner. */
void InfoUiDrawMultiline(const InfoLayoutDrawContext *c,
    const BitmapTextCatalogWrappedNativeContext *wrapped,const BitmapFont *font,
    int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width,
    int32_t fontId,uint16_t color,int32_t originX,int32_t originY)
{
    int32_t relativeX,relativeY;
    const UiLayoutNode *node=LayoutNode(c,1,x,y,originX,originY,&relativeX,&relativeY);
    if(node) {
        relativeX=node->values08[0];relativeY=node->values08[1];width=node->values08[2];
    }
    UiLayoutHighlight(c->highlight,1,x,y,width,24,relativeX,relativeY,originX,originY);
    BitmapWrappedNativeContext drawing=*wrapped->drawing;
    drawing.font=font;
    BitmapTextCatalogWrappedNativeContext catalog=*wrapped;
    catalog.drawing=&drawing;
    BitmapTextDrawCatalogWrappedNative(&catalog,group,entry,
        Add32(relativeX,originX),Add32(relativeY,originY),width,fontId,color);
}

/* Whole4CCC30; singular is exactly+1/-1 and native NEG wraps for INT_MIN. */
void InfoTextDrawAmount(const UiTextLayoutContext *c,
    const BitmapFont *font,const char *suffix,int32_t group,int32_t entry,
    int32_t value,int32_t x,int32_t y,int32_t fontId,uint16_t color)
{
    const int32_t plural=value==1||value==-1?0:1;
    *c->drawing->cursorX=0;
    const char prefix=value<0?'-':' ';
    if(value<0)value=SignedBits(0u-(uint32_t)value);
    BitmapTextDrawNumberNative(font,c->drawing,c->numberText,value,prefix,
        suffix,x,y,fontId,color);
    BitmapTextDrawSelectionNative(font,c->drawing,c->selection,group,
        Add32(entry,plural),Add32(*c->drawing->cursorX,x),y,fontId,color);
}

_Static_assert(offsetof(BuildingTypeRecord,granaryResourceStored)==0x56,
    "market inventory/granary capacity WORD origin");
_Static_assert(offsetof(BuildingTypeRecord,loadsStoredRender)==0x3c,
    "storage-part amount signed WORD");
_Static_assert(offsetof(BuildingTypeRecord,ordersView)==0xdc,
    "normal storage panel clamp DWORD, distinct from order scroll+E0");
_Static_assert(offsetof(BuildingTypeRecord,shipwrightBoatId)==0xb6,
    "granary/storage second-cart signed WORD overlay");
_Static_assert(offsetof(BuildingTypeRecord,laborCategory)==0x42,
    "native labor-category BYTE overlay");

static BuildingTypeRecord *Building(const StorageInfoDrawContext *c)
{ return &c->ui->buildings[c->ui->window->buildingId]; }
static void Image(const StorageInfoDrawContext *c,int32_t id,int32_t x,int32_t y)
{ (void)ImageDraw(c->layout->innerPanel->drawing,id,x,y); }
static void ResourceImage(const StorageInfoDrawContext *c,int32_t resource,int32_t x,int32_t y)
{ Image(c,Add32(*c->ui->resourceImages,resource),x,y); }
static void Text(const StorageInfoDrawContext *c,const BitmapFont *font,
    int32_t fontId,int32_t group,int32_t entry,int32_t x,int32_t y)
{
    UiTextDrawLanguage(c->text,font,group,entry,x,y,fontId,0,
        c->ui->window->x,c->ui->window->y);
}
static void Multiline(const StorageInfoDrawContext *c,const BitmapFont *font,
    int32_t fontId,int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width)
{
    InfoUiDrawMultiline(c->layout,c->wrapped,font,group,entry,x,y,width,
        fontId,0,c->ui->window->x,c->ui->window->y);
}
static void Number(const StorageInfoDrawContext *c,const BitmapFont *font,
    int32_t fontId,int32_t value,char prefix,int32_t x,int32_t y)
{
    UiTextDrawNumber(c->text,font,value,prefix,c->employeeSuffix,x,y,
        fontId,0,c->ui->window->x,c->ui->window->y);
}
static void Amount(const StorageInfoDrawContext *c,int32_t value,int32_t entry,
    int32_t x,int32_t y,const BitmapFont *font,int32_t fontId)
{
    InfoTextDrawAmount(c->text,font,c->numberSuffix,8,entry,value,x,y,fontId,0);
}
static void Description(const StorageInfoDrawContext *c,int32_t group,int32_t entry,int32_t y)
{
    Multiline(c,c->fontBlack,*c->ui->fontBlack,group,entry,c->ui->window->x+32,y,
        (c->ui->window->widthBlocks-4)*16);
}
static void Inner(const StorageInfoDrawContext *c,int32_t y,int32_t height)
{
    InfoLayoutDrawInnerPanel(c->layout,c->ui->window->x+16,
        c->ui->window->y+y,c->ui->window->widthBlocks-2,height,c->ui->window->x,c->ui->window->y);
}
static void Title(const StorageInfoDrawContext *c,int32_t help,int32_t group)
{
    BuildingInfoLiveState *w=c->ui->window;
    w->helpId=help;
    if(w->firstDraw) {
        (void)NativeReturnZero();w->firstDraw=0;
    }
    PanelFrameDrawNative(c->layout->outerPanel,w->x,w->y,w->widthBlocks,w->heightBlocks);
    UiTextDrawCenteredLanguage(c->text,c->fontTitle,group,0,w->x,w->y+10,
        w->widthBlocks*16,*c->ui->fontTitle,0,w->x,w->y);
}

static void Employees(const StorageInfoDrawContext *c,int32_t y)
{
    Amount(c,Building(c)->numWorkers,12,c->ui->window->x+60,y,c->fontGreen,*c->ui->fontGreen);
    const int32_t laborers=c->models[Building(c)->buildingType].laborers;
    Number(c,c->fontGreen,*c->ui->fontGreen,laborers,'(',
        *c->ui->textWidth+c->ui->window->x+70,y);
    Text(c,c->fontGreen,*c->ui->fontGreen,69,0,
        *c->ui->textWidth+c->ui->window->x+70,y);
}
/* Whole4FC5C0. Text IDs0/16/17/18/19/20 come from Native, not the partial
 * BuildingInfoPanels.c model. Category+42 indexes the real20-byte rows. */
void InfoDrawEmployment(const StorageInfoDrawContext *c,int32_t y)
{
    const BuildingTypeRecord *b=Building(c);
    const int32_t laborers=c->models[b->buildingType].laborers;
    int32_t entry;
    if(b->numWorkers>=laborers)entry=b->housesCovered<40?20:0;
    else if(*c->cityPopulation<=0)entry=16;
    else if(b->housesCovered<=0)entry=17;
    else if(b->housesCovered<40)entry=20;
    else entry=c->labor[b->laborCategory].allocated>0?19:18;
    Image(c,*c->contextIcons+14,c->ui->window->x+40,y+6);
    *c->ui->textWidth=0;
    if(entry==0){Employees(c,y+16);return;}
    Employees(c,y+10);*c->ui->textWidth=0;
    Multiline(c,c->fontGreen,*c->ui->fontGreen,69,entry,c->ui->window->x+70,y+26,400);
}

static int32_t InventoryIndex(int32_t resource)
{
    if(resource>=1&&resource<=GameMeat)return resource-1;
    switch(resource) {
    case Beer:return 8;case Pottery:return 9;case Linen:return 10;case LuxuryGoods:return 11;
    default:return -1;
    }
}
static int32_t MarketInventory(const BuildingTypeRecord *b,int32_t resource)
{
    const int32_t index=InventoryIndex(resource);
    /* A native -1 index reads the preceding WORD(+54), not an invented zero. */
    return index<0?b->farmProgress:b->granaryResourceStored[index];
}
static int WalkerAlive(const StorageInfoDrawContext *c,int32_t id)
{ return id!=0&&c->ui->walkers[id].state==WalkerStateAlive; }
static void WalkerText(const StorageInfoDrawContext *c,int32_t group,int32_t entry,
    int32_t x,int32_t y,int32_t widthBlocks)
{ Multiline(c,c->fontGreen,*c->ui->fontGreen,group,entry,x,y,widthBlocks*16); }
static void BazaarStock(const StorageInfoDrawContext *c)
{
    const BuildingTypeRecord *b=Building(c);
    int32_t total=0;
    for(int32_t i=0;i<*c->ui->foodCount;++i)
        if(c->ui->foods[i]!=0)total=Add32(total,MarketInventory(b,c->ui->foods[i]));
    if(*c->ui->foodCount<1||total==0)Description(c,97,4,c->ui->window->y+45);
    for(int32_t i=0;i<*c->ui->foodCount;++i) {
        const int32_t resource=c->ui->foods[i];
        if(resource==ResourceNone)continue;
        const int32_t x=c->ui->window->x+32+i*110,y=c->ui->window->y+84;
        ResourceImage(c,resource,x,y);
        Number(c,c->fontBlack,*c->ui->fontBlack,MarketInventory(Building(c),resource),'@',x+32,y);
    }
    static const int32_t goods[4]={Pottery,LuxuryGoods,Linen,Beer};
    for(int32_t i=0;i<4;++i) {
        const int32_t x=c->ui->window->x+32+i*110;
        ResourceImage(c,goods[i],x,c->ui->window->y+104);
        Number(c,c->fontBlack,*c->ui->fontBlack,MarketInventory(Building(c),goods[i]),'@',x+32,c->ui->window->y+110);
    }
}
static void DrawBazaarTrader(const StorageInfoDrawContext *c)
{
    const BuildingTypeRecord *b=Building(c);
    if(WalkerAlive(c,b->walkerId)) {
        const WalkerQueryRecord *w=&c->ui->walkers[b->walkerId];
        const int returning=w->actionState==ServiceRoamerActionReturning;
        ResourceImage(c,w->resourceId,c->ui->window->x+32,c->ui->window->y+(returning?190:184));
        WalkerText(c,97,returning?12:11,c->ui->window->x+64,c->ui->window->y+184,c->ui->window->widthBlocks-6);
    } else if(b->numWorkers>0)
        WalkerText(c,97,10,c->ui->window->x+32,c->ui->window->y+184,c->ui->window->widthBlocks-4);
}
/* Whole500A40, including the inventory and trader paths. */
void InfoDrawBazaar(const StorageInfoDrawContext *c)
{
    Title(c,2,97);
    if(c->ui->window->details.roadAccess<1)Description(c,69,25,c->ui->window->y+56);
    else if(Building(c)->numWorkers<1)Description(c,97,2,c->ui->window->y+56);
    else BazaarStock(c);
    Inner(c,128,5);InfoDrawEmployment(c,c->ui->window->y+142);DrawBazaarTrader(c);
}

static void GranaryStock(const StorageInfoDrawContext *c)
{
    int32_t stored=0;
    const BuildingTypeRecord *b=Building(c);
    for(int32_t resource=Grain;resource<9;++resource)stored=Add32(stored,b->granaryResourceStored[resource]);
    int32_t y=c->ui->window->y+40;
    *c->ui->textWidth=0;
    Text(c,c->fontBlack,*c->ui->fontBlack,98,2,c->ui->window->x+34,y);
    Amount(c,stored,16,*c->ui->textWidth+c->ui->window->x+34,y,c->fontBlack,*c->ui->fontBlack);
    *c->ui->textWidth=0;
    Text(c,c->fontBlack,*c->ui->fontBlack,98,3,c->ui->window->x+220,y);
    Amount(c,Building(c)->granaryResourceStored[0],16,*c->ui->textWidth+c->ui->window->x+220,y,c->fontBlack,*c->ui->fontBlack);
    for(int32_t i=0;i<*c->ui->foodCount;++i) {
        const int32_t resource=c->ui->foods[i];
        if(resource==ResourceNone)continue;
        const int32_t x=c->ui->window->x+(i<2?34:240);
        y=c->ui->window->y+(i%2==0?68:92);
        ResourceImage(c,resource,x,y);*c->ui->textWidth=0;
        Number(c,c->fontBlack,*c->ui->fontBlack,Building(c)->granaryResourceStored[resource],'@',x+34,y+7);
        Text(c,c->fontBlack,*c->ui->fontBlack,23,resource,*c->ui->textWidth+x+34,y+7);
    }
}
static int32_t CartText(const WalkerQueryRecord *cart)
{
    uint8_t action=cart->actionState;
    if(action==WalkerActionOnFerry||action==WalkerActionWaitingForFerry)action=cart->actionStateBeforeWait;
    switch(action) {
    case CartPusherActionToWorkshop:case CartPusherActionAtWorkshop:case CartPusherActionAtRecruiter:return 17;
    case CartPusherActionReturning:case CartPusherActionToRecruiter:case 18:case 19:case 20:case 21:return 33;
    default:return 16;
    }
}
static void CartWalker(const StorageInfoDrawContext *c,int32_t iconY,int32_t textY)
{
    const BuildingTypeRecord *b=Building(c);
    int32_t id=b->walkerId;
    if(!WalkerAlive(c,id)) {
        id=b->shipwrightBoatId;
        if(!WalkerAlive(c,id)) {
            if(b->numWorkers>0)
                WalkerText(c,99,15,c->ui->window->x+32,c->ui->window->y+textY,c->ui->window->widthBlocks-4);
            return;
        }
    }
    const WalkerQueryRecord *cart=&c->ui->walkers[id];
    ResourceImage(c,cart->resourceId,c->ui->window->x+32,c->ui->window->y+iconY);
    WalkerText(c,99,CartText(cart),c->ui->window->x+64,c->ui->window->y+textY,c->ui->window->widthBlocks-6);
}
/* Whole5014A0. */
void InfoDrawGranary(const StorageInfoDrawContext *c)
{
    Title(c,3,98);
    if(c->ui->window->details.roadAccess<1)Description(c,69,25,c->ui->window->y+40);
    else if(*c->kingdomSuppliesGrain==0)GranaryStock(c);
    else Description(c,98,4,c->ui->window->y+40);
    Inner(c,163,5);InfoDrawEmployment(c,c->ui->window->y+163);CartWalker(c,200,200);
}

static int CountedBlocks(int32_t resource)
{ return resource==PlainStone||resource==Limestone||resource==Granite||resource==Sandstone||resource==Marble; }
static int CountedUnits(int32_t resource)
{ return CountedBlocks(resource)||resource==Chariots||resource==Weapons||resource==Deben; }
static void StorageGood(const StorageInfoDrawContext *c,int32_t resource,int32_t row,int32_t partsUsed)
{
    int32_t amountStored=StorageyardResourceAmount(c->ui->buildings,c->ui->window->buildingId,resource);
    const int right=row>=4;
    const int32_t x=c->ui->window->x+(right?220:10);
    const int32_t y=c->ui->window->y+45+(row-(right?4:0))*30;
    ResourceImage(c,resource,x,y);
    const int red=amountStored%400==0&&partsUsed==8;
    const BitmapFont *font=red?c->fontRed:c->fontBlack;
    const int32_t fontId=red?*c->ui->fontRed:*c->ui->fontBlack;
    *c->ui->textWidth=0;
    if(CountedUnits(resource))amountStored/=100;
    int32_t textY=y+7,name=resource;
    Number(c,font,fontId,amountStored,'@',x+24,textY);
    const int32_t nameX=*c->ui->textWidth+x+24;
    if(CountedBlocks(resource)) {
        Text(c,font,fontId,99,amountStored==1?23:24,nameX,textY);textY=y+22;
    } else if((resource==Chariots||resource==Weapons)&&amountStored!=1)name+=54;
    Text(c,font,fontId,23,name,nameX,textY);
}
/* Whole501FD0. Its normal-panel list clamp is+DC; order scroll remains+E0. */
void InfoDrawStorageYard(const StorageInfoDrawContext *c)
{
    int32_t amounts[36]={0},partsUsed=0,total=0;
    Title(c,4,99);
    BuildingTypeRecord *b=Building(c);
    if(b->ordersView==0)b->ordersView=1;
    if(*c->ui->resourceCount<=b->ordersView)
        b->ordersView=*c->ui->resourceCount<16?1:*c->ui->resourceCount-15;
    int32_t part=c->ui->window->buildingId;
    for(int32_t i=0;i<8;++i) {
        part=c->ui->buildings[part].nextPartBuildingId;
        if(part>0) {
            const BuildingTypeRecord *room=&c->ui->buildings[part];
            if(room->loadsStoredRender>0) {
                amounts[room->subtype]=Add32(amounts[room->subtype],room->loadsStoredRender);
                total=Add32(total,room->loadsStoredRender);++partsUsed;
            }
        }
    }
    if(c->ui->window->details.roadAccess<1)Description(c,69,25,c->ui->window->y+56);
    else if(total==0)Description(c,99,22,c->ui->window->y+56);
    else {
        int32_t row=0;
        for(int32_t resource=Grain;resource<36;++resource)
            if(amounts[resource]!=0)StorageGood(c,resource,row++,partsUsed);
    }
    Inner(c,183,5);InfoDrawEmployment(c,c->ui->window->y+188);CartWalker(c,228,231);
    const int32_t y=c->ui->window->heightBlocks*16-85+c->ui->window->y;
    if(c->ui->window->storageState==1)Description(c,99,13,y);
    else if(c->ui->window->storageState==2)Description(c,99,14,y);
}
