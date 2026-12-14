#include "walker/WalkerMotionIds.h"
#include "walker/WalkerActionIds.h"
#include "ui/UnitPanelLive.h"
#include "military/ShipStatus.h"
#include "walker/WalkerTypeIds.h"
#include <stddef.h>
#include "map/OrientationIds.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"

_Static_assert(sizeof(BuildingInfoLiveState)==224 &&
    offsetof(BuildingInfoLiveState,transportId)==16 &&
    offsetof(BuildingInfoLiveState,detailsShown)==140 &&
    offsetof(BuildingInfoLiveState,helpId)==156,
    "native unit panel window fields");
_Static_assert(sizeof(WalkerRecord)==388 &&
    offsetof(WalkerRecord,shipFormationId)==0x92 &&
    offsetof(WalkerRecord,hasLegionAboard)==0x130 &&
    offsetof(WalkerRecord,movementPhase)==0x154,
    "native ship panel BYTE fields");
_Static_assert(offsetof(SpriteImageRecordContext,width)==0x14 &&
    offsetof(SpriteImageRecordContext,height)==0x16,
    "native unit panel image dimensions");

static int32_t Add32(int32_t a,int32_t b)
{return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Mul32(int32_t a,uint32_t b)
{return (int32_t)((uint32_t)a*b);}
static int32_t Px(const UnitPanelLiveContext *c,int32_t offset)
{return Add32(c->window->x,offset);}
static int32_t Py(const UnitPanelLiveContext *c,int32_t offset)
{return Add32(c->window->y,offset);}
static int32_t AfterText(const UnitPanelLiveContext *c,int32_t offset)
{return Add32(Px(c,offset),*c->textWidth);}
static uint8_t FormationLegionId(const volatile FormationRecord *f)
{return f->legionId;}

static void Label(const UnitPanelLiveContext *c,const UnitPanelFont *font,
    int32_t group,int32_t entry,int32_t x,int32_t y)
{
    UiTextDrawLanguage(c->text,font->font,group,entry,x,y,*font->id,0,
        c->window->x,c->window->y);
}
static void Centered(const UnitPanelLiveContext *c,const UnitPanelFont *font,
    int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width)
{
    UiTextDrawCenteredLanguage(c->text,font->font,group,entry,x,y,width,
        *font->id,0,c->window->x,c->window->y);
}
static void Description(const UnitPanelLiveContext *c,int32_t group,int32_t entry)
{
    InfoUiDrawMultiline(c->layout,c->wrapped,c->description.font,
        group,entry,Px(c,24),Py(c,252),Mul32(Add32(c->window->widthBlocks,-4),16),
        *c->description.id,0,c->window->x,c->window->y);
}
static void Border(const UnitPanelLiveContext *c,int32_t x,int32_t y,
    int32_t width,int32_t height,int32_t flags)
{
    InfoLayoutDrawBorder(c->layout,0,x,y,width,height,flags,
        c->window->x,c->window->y);
}
static void OrdersInner(const UnitPanelLiveContext *c)
{
    InfoLayoutDrawInnerPanel(c->layout,Px(c,16),Py(c,230),
        Add32(c->window->widthBlocks,-2),5,c->window->x,c->window->y);
}
static PercentageScaleResult ShipPercentage(const UnitPanelLiveContext *c,int32_t id)
{
    const volatile WalkerRecord *const w=&c->walkers[id];
    const int32_t maximum=w->maximumHitPoints,value=w->hitPoints;
    return ScaleValueToPercent(value,maximum);
}

/* Whole33-instruction50FC10; every normal branch assigns the entire EAX. */
PercentageScaleResult UnitPanelHullText(const UnitPanelLiveContext *c,int32_t id)
{
    PercentageScaleResult result=ShipPercentage(c,id);
    if(result.status!=PercentageScaleValue)return result;
    const int32_t percentage=result.value;
    result.value=percentage<=15?8:percentage<=30?7:percentage<=50?6:
        percentage<=70?5:percentage<=90?4:3;
    return result;
}

/* Whole50FC70 reuses the existing complete crew classifier. Only its one
 * observed BYTE is borrowed; this is a query value, not a copied game pool. */
int32_t UnitPanelCrewText(const UnitPanelLiveContext *c,int32_t id)
{
    const ShipStatus ship={0,0,c->walkers[id].movementPhase};
    const ShipStatusRules rules={{0,0,0,0},0,0,28,29,30};
    return ShipCrewText(&ship,&rules);
}

/* Complete107-instruction Unit01765 C. Each real pixel read updates605B70.
 * Entire format DWORD is reloaded after the native WORD clear. */
void UnitPanelGreyRect(const UnitPanelLiveContext *c,
    int32_t x,int32_t y,int32_t width,int32_t height,uint32_t shift)
{
    uint32_t row=(uint32_t)y;
    const uint32_t endY=row+(uint32_t)height,endX=(uint32_t)x+(uint32_t)width;
    if((int32_t)row>=(int32_t)endY)return;
    do{
        for(uint32_t column=(uint32_t)x;(int32_t)column<(int32_t)endX;++column){
            int32_t red,green;
            const uint8_t *const pixels=(const uint8_t *)(const void *)c->pixels->rgb565Pixels;
            const int32_t pitch=c->pixels->rgb565PitchBytes;
            if(*c->pixelFormat==0x565u){
                red=(int32_t)GraphicsReadPixelMasked(pixels,pitch,(int32_t)column,row,0xf800u,c->pixelReadScratch)>>11;
                green=(int32_t)GraphicsReadPixelMasked(pixels,pitch,(int32_t)column,row,0x7e0u,c->pixelReadScratch)>>6;
            }else{
                red=(int32_t)GraphicsReadPixelMasked(pixels,pitch,(int32_t)column,row,0x7c00u,c->pixelReadScratch)>>10;
                green=(int32_t)GraphicsReadPixelMasked(pixels,pitch,(int32_t)column,row,0x3e0u,c->pixelReadScratch)>>5;
            }
            const uint32_t blue=GraphicsReadPixelMasked(pixels,pitch,(int32_t)column,row,0x1fu,c->pixelReadScratch);
            uint32_t grey=(uint32_t)((int32_t)((uint32_t)red+(uint32_t)green+blue)/3);
            grey=(uint32_t)((int32_t)grey>>(shift&31u));
            GraphicsAndPixelRaw(c->pixels,(int32_t)column,(int32_t)row,0);
            if(*c->pixelFormat==0x565u){
                GraphicsOrPixelRaw(c->pixels,(int32_t)column,(int32_t)row,(uint16_t)(grey<<11));
                GraphicsOrPixelRaw(c->pixels,(int32_t)column,(int32_t)row,(uint16_t)(grey<<6));
            }else{
                GraphicsOrPixelRaw(c->pixels,(int32_t)column,(int32_t)row,(uint16_t)(grey<<10));
                GraphicsOrPixelRaw(c->pixels,(int32_t)column,(int32_t)row,(uint16_t)(grey<<5));
            }
            GraphicsOrPixelRaw(c->pixels,(int32_t)column,(int32_t)row,(uint16_t)grey);
        }
        ++row;
    }while((int32_t)row<(int32_t)endY);
}

static int RepairAction(uint8_t action,int warship)
{return action==(warship?WarshipActionReturningToDock:TransportShipActionSailingToDock) || action==WarshipActionDocked;}
static int FallbackOrder(uint8_t action,int warship)
{
    if(action==WarshipActionHoldingPosition)return 0;
    if(warship){if(action==WarshipActionPatrolling)return 1;if(action==WarshipActionHunting)return 2;if(action==WarshipActionReturningToDock)return 3;}
    else{if(action==TransportShipActionEvading)return 1;if(action==TransportShipActionSailingToLegion || action==TransportShipActionSailingToLanding)return 2;if(action==TransportShipActionSailingToDock)return 3;}
    return 4;
}

/* The two existing native order bodies share this complete algorithm. Their
 * action maps/title maps differ, while every child is a real draw/query. */
static PercentageScaleStatus ShipOrders(const UnitPanelLiveContext *c,int32_t id,int warship)
{
    OrdersInner(c);
    const PercentageScaleResult percentage=ShipPercentage(c,id);
    if(percentage.status!=PercentageScaleValue)return percentage.status;
    const volatile WalkerRecord *const w=&c->walkers[id];
    int32_t selected=1;
    if(!RepairAction(w->actionState,warship) || percentage.value>15){
        int fallback=0;
        for(int32_t i=0;i<5;++i){
            const int32_t hover=Add32(*c->focusPrimary,-1);
            switch(hover){
            case 0:case 1:case 2:if(i==hover)selected=i;break;
            case 3:
                if(i==3){if(RepairAction(w->actionState,warship) || percentage.value==100)fallback=1;else selected=i;}
                break;
            case 4:
                if(i==4){if(ShipIsDocked(c->walkers,c->buildings,id))fallback=1;else selected=i;}
                break;
            default:selected=1;fallback=1;break;
            }
        }
        if(fallback)selected=FallbackOrder(w->actionState,warship);
    }
    for(int32_t i=0;i<5;++i){
        const int32_t x=Px(c,Add32(Mul32(i,85),19));
        Border(c,x,Py(c,139),84,84,selected==i);
        const uint8_t action=w->actionState;
        int disabled=RepairAction(action,warship) && percentage.value<16;
        if(!disabled && i==3)disabled=RepairAction(action,warship) || percentage.value==100;
        else if(!disabled && i==4)disabled=ShipIsDocked(c->walkers,c->buildings,id);
        if(disabled)UnitPanelGreyRect(c,Px(c,Add32(Mul32(i,85),19)),Py(c,139),84,84,0);
    }
    int32_t title;
    const int32_t focus=*c->focusPrimary;
    if(focus==0){
        const uint8_t action=w->actionState;
        if(warship)title=action==WarshipActionHunting?13:action==WarshipActionReturningToDock?15:action==WarshipActionHoldingPosition?9:action==WarshipActionPatrolling?11:17;
        else title=action==TransportShipActionEvading?21:action==TransportShipActionSailingToDock?15:action==TransportShipActionSailingToLegion?23:action==TransportShipActionSailingToLanding?25:action==TransportShipActionHoldingPosition?19:17;
    }else if(warship)title=focus==1?9:focus==2?11:focus==3?13:focus==4?15:17;
    else title=focus==1?19:focus==2?21:focus==3?(w->hasLegionAboard!=0?25:23):focus==4?15:17;
    Label(c,&c->heading,184,title,Px(c,24),Py(c,236));
    Description(c,184,Add32(title,1));
    return PercentageScaleValue;
}

/* Whole Unit02260/2264 C; the private shared core retains their distinct maps. */
PercentageScaleStatus UnitPanelDrawTransportOrders(const UnitPanelLiveContext *c,int32_t id)
{return ShipOrders(c,id,0);}
PercentageScaleStatus UnitPanelDrawWarshipOrders(const UnitPanelLiveContext *c,int32_t id)
{return ShipOrders(c,id,1);}

/* Whole447-instruction50F320. Native53E590 uses the actual loaded asset view. */
PercentageScaleStatus UnitPanelDrawTransport(const UnitPanelLiveContext *c)
{
    static const int32_t orderOffset[5]={0,1,2,4,5}; /* pinned5F78DC */
    const int32_t id=c->window->transportId;
    const volatile WalkerRecord *const w=&c->walkers[id];
    c->window->helpId=0x16f;
    PanelFrameDrawNative(c->layout->outerPanel,c->window->x,c->window->y,c->window->widthBlocks,c->window->heightBlocks);
    Centered(c,&c->title,184,0,c->window->x,Py(c,10),Mul32(c->window->widthBlocks,16));
    const PercentageScaleResult p=ShipPercentage(c,id);
    if(p.status!=PercentageScaleValue)return p.status;
    Label(c,&c->normal,184,2,Px(c,100),Py(c,40));
    const int32_t hull=p.value<1?8:p.value<31?7:p.value<51?6:p.value<71?5:p.value<91?4:3;
    Label(c,&c->normal,184,hull,Px(c,300),Py(c,40));
    if(w->hasLegionAboard!=0){
        const uint8_t group=w->shipFormationId;
        const volatile FormationRecord *const f=&c->formations[group];
        const int32_t company=f->walkerType==Archer?31:f->walkerType==Infantry?33:32;
        *c->textWidth=0;
        Label(c,&c->normal,184,company,Px(c,100),Py(c,60));
        Label(c,&c->normal,138,FormationLegionId(f),AfterText(c,100),Py(c,60));
        Label(c,&c->normal,184,34,AfterText(c,100),Py(c,60));
        Label(c,&c->normal,138,23,Px(c,100),Py(c,76));
        UiTextDrawNumber(c->text,c->normal.font,f->memberCount,'@'," ",Px(c,294),Py(c,76),
            *c->normal.id,0,c->window->x,c->window->y);
        const PercentageScaleResult damage=ScaleValueToPercent(f->damageTotal,f->hitPointsTotal);
        if(damage.status!=PercentageScaleValue)return damage.status;
        Label(c,&c->normal,138,24,Px(c,100),Py(c,92));
        const int32_t damaged=damage.value<1?26:damage.value<21?27:damage.value<41?28:
            damage.value<56?29:damage.value<71?30:damage.value>90?32:31;
        Label(c,&c->normal,138,damaged,Px(c,300),Py(c,92));
        *c->textWidth=0;
        Label(c,&c->normal,138,73,Px(c,100),Py(c,108));
        Label(c,&c->normal,138,25,AfterText(c,100),Py(c,108));
        const int32_t experience=(f->strength+10)/20;
        (void)ImageDraw(c->images,Add32(*c->experienceIconBase,experience),Px(c,275),Py(c,108));
        Label(c,&c->normal,138,(f->strength+10)/20+60,Px(c,300),Py(c,108));
        if(f->cursedBySeth==0){
            *c->textWidth=0;
            Label(c,&c->normal,138,73,Px(c,100),Py(c,124));
            Label(c,&c->normal,138,36,AfterText(c,100),Py(c,124));
            Label(c,&c->normal,138,f->morale/5+37,Px(c,300),Py(c,124));
        }else Label(c,&c->normal,138,59,Px(c,100),Py(c,124));
    }
    for(int32_t i=0;i<5;++i){
        int32_t image=Add32(*c->transportButtonBase,orderOffset[i]);
        if(i==2 && w->hasLegionAboard!=0)image=Add32(*c->transportButtonBase,3);
        else if(i==4 && ShipIsDocked(c->walkers,c->buildings,id))image=Add32(*c->transportButtonBase,6);
        (void)ImageDraw(c->images,image,Px(c,Add32(Mul32(i,85),21)),Py(c,141));
    }
    return UnitPanelDrawTransportOrders(c,id);
}

/* Whole135-instruction50FCA0. Hull and crew children have fullDWORD results. */
PercentageScaleStatus UnitPanelDrawWarship(const UnitPanelLiveContext *c)
{
    const int32_t id=c->window->warshipId;
    c->window->helpId=0x16d;
    PanelFrameDrawNative(c->layout->outerPanel,c->window->x,c->window->y,c->window->widthBlocks,c->window->heightBlocks);
    Centered(c,&c->title,184,1,c->window->x,Py(c,10),Mul32(c->window->widthBlocks,16));
    Label(c,&c->normal,184,2,Px(c,100),Py(c,60));
    const PercentageScaleResult hull=UnitPanelHullText(c,id);
    if(hull.status!=PercentageScaleValue)return hull.status;
    Label(c,&c->normal,184,hull.value,Px(c,300),Py(c,60));
    Label(c,&c->normal,184,27,Px(c,100),Py(c,80));
    Label(c,&c->normal,184,UnitPanelCrewText(c,id),Px(c,300),Py(c,80));
    for(int32_t i=0;i<5;++i){
        *c->layout->outerPanel->drawY=Py(c,141);
        *c->layout->outerPanel->drawX=Px(c,Add32(Mul32(i,85),21));
        const int32_t offset=i==4 && ShipIsDocked(c->walkers,c->buildings,id)?5:i;
        (void)ImageDraw(c->images,Add32(*c->warshipButtonBase,offset),
            *c->layout->outerPanel->drawX,*c->layout->outerPanel->drawY);
    }
    return UnitPanelDrawWarshipOrders(c,id);
}

/* Whole220-instruction510B00. Actual formation fields and live hover states. */
void UnitPanelDrawLegionForeground(const UnitPanelLiveContext *c,int32_t id)
{
    const volatile FormationRecord *const f=&c->formations[id];
    if(f->memberCount==0)return;
    for(int32_t i=0;i<5;++i){
        int32_t selected=0;
        if(*c->focusPrimary==0){
            const int16_t order=f->layout;
            selected=((order==FormationLayoutTightLine || order==FormationLayoutTightLineTurned) && i==0) ||
                ((order==FormationLayoutLooseLine || order==FormationLayoutLooseLineTurned) && i==1) ||
                (order==0 && i==1 && f->moveOrderActive==0) ||
                (order==15 && i==2) || (order==6 && i==3);
        }else selected=i==Add32(*c->focusPrimary,-1);
        Border(c,Px(c,Add32(Mul32(i,85),19)),Py(c,139),84,84,selected);
    }
    OrdersInner(c);
    int32_t title,help;
    const int32_t focus=*c->focusPrimary;
    if(focus==1){title=12;help=13;}
    else if(focus==2){if(f->walkerType==Charioteer){title=20;help=21;}else{title=14;help=15;}}
    else if(focus==3){title=16;help=17;}
    else if(focus==4){title=18;help=19;}
    else if(focus==5){title=58;help=22;}
    else{
        const int16_t order=f->layout;
        if(order==FormationLayoutTightLine || order==FormationLayoutTightLineTurned){title=12;help=13;}
        else if(order==FormationLayoutLooseLine || order==FormationLayoutLooseLineTurned){title=14;help=15;}
        else if(order==FormationLayoutColumn){title=20;help=21;}
        else if(order==FormationLayoutCharge){title=16;help=17;}
        else if(order==FormationLayoutMopUp){title=18;help=19;}
        else{title=58;help=22;}
    }
    Label(c,&c->heading,138,title,Px(c,24),Py(c,236));
    Description(c,138,help);
    const int32_t x=Px(c,Mul32(Add32(c->window->widthBlocks,-20),16)/2);
    Border(c,x,Py(c,Add32(Mul32(c->window->heightBlocks,16),-40)),320,30,*c->focusSecondary==1);
    Centered(c,&c->normal,138,77,Px(c,Mul32(Add32(c->window->widthBlocks,-20),16)/2),
        Py(c,Mul32(Add32(c->window->heightBlocks,-2),16)),320);
}

/* Native parent dimension queries use the original image index, an upper
 * bound fallback to record0, and signed WORD dimensions. The renderer's own
 * linked-variant selection happens later and does not change this centering. */
static const SpriteImageRecordContext *PanelImageMetadata(
    const UnitPanelLiveContext *c,int32_t image)
{
    const int32_t index=image>=*c->images->imageCount?0:image;
    return &c->images->images[index];
}
static void LegionColumnImage(const UnitPanelLiveContext *c,int32_t image,int32_t y)
{
    const int32_t width=PanelImageMetadata(c,image)->width;
    (void)ImageDraw(c->images,image,Px(c,(40-width)/2+16),y);
}

/* Whole765-instruction Unit02265 C. Both orientation paths reach the actual
 * distinct renderers, including the standard's special move-order/return art.
 * The only exceptional result is the real percentage child's IDIV boundary. */
PercentageScaleStatus UnitPanelDrawLegion(const UnitPanelLiveContext *c,int32_t id)
{
    const volatile FormationRecord *const f=&c->formations[id];
    c->window->helpId=0x57;
    PanelFrameDrawNative(c->layout->outerPanel,c->window->x,c->window->y,
        c->window->widthBlocks,c->window->heightBlocks);
    c->window->detailsShown=0;
    Centered(c,&c->title,138,FormationLegionId(f),c->window->x,Py(c,10),
        Mul32(c->window->widthBlocks,16));

    int32_t image=Add32(*c->legionBadgeBase,FormationLegionId(f));
    const int32_t badgeHeight=PanelImageMetadata(c,image)->height;
    LegionColumnImage(c,image,Py(c,16));
    int32_t typeTitle;
    if(f->walkerType==Charioteer){typeTitle=76;image=*c->legionTypeBase;}
    else if(f->walkerType==Infantry){typeTitle=74;image=Add32(*c->legionTypeBase,18);}
    else{typeTitle=75;image=Add32(*c->legionTypeBase,9);}
    if(f->allMembersInPlace!=0)image=Add32(image,8);
    const int16_t typeHeight=PanelImageMetadata(c,image)->height;
    LegionColumnImage(c,image,Py(c,Add32(16,badgeHeight)));
    Centered(c,&c->title,138,typeTitle,c->window->x,Py(c,30),
        Mul32(c->window->widthBlocks,16));
    image=Add32(Add32(*c->legionMoraleBase,-(f->morale/5)),20);
    LegionColumnImage(c,image,Py(c,Add32(Add32(typeHeight,16),badgeHeight)));
    image=Add32(Add32(*c->legionExperienceBase,-((f->strength+3)/5)),20);
    LegionColumnImage(c,image,Py(c,Add32(Add32(typeHeight,16),badgeHeight)));

    Label(c,&c->normal,138,23,Px(c,100),Py(c,60));
    UiTextDrawNumber(c->text,c->normal.font,f->memberCount,'@'," ",
        Px(c,294),Py(c,60),*c->normal.id,0,c->window->x,c->window->y);
    const PercentageScaleResult damage=ScaleValueToPercent(
        f->damageTotal,f->hitPointsTotal);
    if(damage.status!=PercentageScaleValue)return damage.status;
    Label(c,&c->normal,138,24,Px(c,100),Py(c,80));
    const int32_t damageText=damage.value<1?26:damage.value<21?27:
        damage.value<41?28:damage.value<56?29:damage.value<71?30:damage.value<91?31:32;
    Label(c,&c->normal,138,damageText,Px(c,300),Py(c,80));
    *c->textWidth=0;
    Label(c,&c->normal,138,73,Px(c,100),Py(c,100));
    Label(c,&c->normal,138,25,AfterText(c,100),Py(c,100));
    (void)ImageDraw(c->images,Add32(*c->experienceIconBase,(f->strength+10)/20),
        Px(c,275),Py(c,100));
    Label(c,&c->normal,138,(f->strength+10)/20+60,Px(c,300),Py(c,100));
    if(f->cursedBySeth==0){
        *c->textWidth=0;
        Label(c,&c->normal,138,73,Px(c,100),Py(c,120));
        Label(c,&c->normal,138,36,AfterText(c,100),Py(c,120));
        Label(c,&c->normal,138,f->morale/5+37,Px(c,300),Py(c,120));
    }else Label(c,&c->normal,138,59,Px(c,100),Py(c,120));

    if(f->memberCount==0){
        const int32_t group=f->cursedBySeth!=0?89:138;
        const int32_t entry=group==89?1:*c->activeRecruiterCount==0?11:10;
        InfoUiDrawMultiline(c->layout,c->wrapped,c->normal.font,group,entry,
            Px(c,32),Py(c,172),Mul32(Add32(c->window->widthBlocks,-4),16),
            *c->normal.id,0,c->window->x,c->window->y);
        return PercentageScaleValue;
    }
    for(int32_t i=0;i<5;++i){
        *c->layout->outerPanel->drawY=Py(c,141);
        *c->layout->outerPanel->drawX=Px(c,Add32(Mul32(i,85),21));
        const int16_t kind=f->walkerType;
        const int32_t base=kind==Charioteer?*c->charioteerButtonBase:
            kind==Archer?*c->archerButtonBase:*c->infantryButtonBase;
        int reflected=0;
        if(kind==Charioteer && i==1)image=Add32(base,f->moveOrderActive==0?1:6);
        else if(i==4 && f->isAtFort!=0)image=Add32(base,5);
        else{
            image=Add32(base,i);
            const int32_t orientation=*c->mapOrientation;
            const int axis=orientation==OrientationTop || orientation==OrientationBottom;
            const int alternate=i<4 && f->layoutToggled!=0;
            reflected=alternate!=axis;
        }
        const int32_t x=*c->layout->outerPanel->drawX;
        const int32_t y=*c->layout->outerPanel->drawY;
        if(reflected)(void)ImageDrawMirrored(c->images,image,x,y);
        else (void)ImageDraw(c->images,image,x,y);
    }
    return PercentageScaleValue;
}
