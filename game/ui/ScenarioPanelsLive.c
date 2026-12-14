#include "commerce/ResourceIds.h"
#include "scenario/AllowedBuildings.h"
#include "ui/ScenarioPanelsLive.h"
#include "ui/WindowIds.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "scenario/DefinitionCounts.h"
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static void Reject(const ScenarioPermissionPanelLiveState *c,int32_t id,uint32_t key){
    c->allowed[id]=0;PopupWindowOpen(c->popup,key,ActorWalkingNoOperation,1);
}
#define ACTIVE(id) (c->allowed[id]!=0 && *c->window!=WindowPopup)
#define CHECK(id) c->prerequisite(d->user,id)
#define O *d->originX,*d->originY
void ScenarioPermissionPanelLive(const ScenarioPermissionPanelLiveState *c){
    const ScenarioPanelDrawLive *d=&c->draw;
    int32_t ox=*d->originX,oy=*d->originY,x=Add(ox,16),y=Add(oy,32);
    static const int32_t flags[]={AllowedMortuary,AllowedSenetHouse,AllowedZoo,AllowedScribalSchool,
        AllowedLibrary,AllowedWeaponsmith,AllowedChariotMaker};
    static const int32_t req[]={Linen,Beer,GameMeat,Papyrus,Papyrus,Copper,Chariots};
    static const uint32_t keys[]={0x36,0x38,0x8b,0x3a,0x3c,0x40,0x44};
    for(int32_t i=0;i<7;++i){if(ACTIVE(flags[i])&&(!CHECK(req[i])||(i==2&&!CHECK(Straw))))Reject(c,flags[i],keys[i]);}
    if(ACTIVE(AllowedInfantryFort)){
        if(!c->allowed[AllowedRecruiter]){Reject(c,AllowedInfantryFort,0x48);return;}
        if(!c->allowed[AllowedWeaponsmith]&&!CHECK(Weapons)){Reject(c,AllowedInfantryFort,0x54);*c->redraw=1;return;}
    }
    if(ACTIVE(AllowedArchersFort)&&!c->allowed[AllowedRecruiter]){Reject(c,AllowedArchersFort,0x4a);return;}
    if(ACTIVE(AllowedCharioteersFort)){
        if(!c->allowed[AllowedRecruiter]){Reject(c,AllowedCharioteersFort,0x4c);return;}
        if(!c->allowed[AllowedChariotMaker]&&!CHECK(Chariots)){Reject(c,AllowedCharioteersFort,0x56);*c->redraw=1;return;}
    }
    if(ACTIVE(AllowedMilitaryAcademy)&&!c->allowed[AllowedRecruiter])Reject(c,AllowedMilitaryAcademy,0x4e);
    d->panel(d->user,x,y,38,26);
    d->language(d->user,44,47,Add(ox,26),Add(oy,42),*d->titleFont,0,O);
    d->centered(d->user,13,3,x,Add(oy,424),608,*d->normalFont,0,O);
    for(int32_t i=2;i<ScenarioAllowedBuildingCount();++i){int32_t j=i-2,id=c->displayIds[j];int32_t dx=j<16?9:j<32?208:407;
        int32_t dy=-270+j*20+(j<16?320:j<32?0:-320);int32_t xx=Add(x,dx),yy=Add(y,dy);
        GraphicsDrawRect(c->graphics,xx,yy,190,18,*d->focus==i-1?0xfac1:0);
        d->centered(d->user,67,id,xx,Add(yy,4),190,c->allowed[id]?*d->normalFont:*d->disabledFont,0,O);
    }
}
void ScenarioTradePricePanelLive(const TradePricePanelLive *c){
    const ScenarioPanelDrawLive *d=&c->draw;
    int32_t x=Add(*d->originX,-19),y=*d->originY;
    d->panel(d->user,x,y,43,16);
    d->language(d->user,44,204,Add(x,10),Add(y,9),*d->titleFont,0,O);
    static const int32_t offsets[]={84,109,159,184};
    for(int32_t i=0;i<4;++i)d->language(d->user,44,205+(i&1),Add(x,10),Add(y,offsets[i]),*d->normalFont,0,O);
    int32_t col=1,ordinal=2;
    for(int32_t i=0;i<33;++i,ordinal+=2){int32_t id=c->displayIds[i];if(id<=0||id==27||id>=36)continue;
        if(id==18)col=1;
        int32_t row=id>=18?3:0,xx=Add(x,35*col),yy=Add(y,25*row);
        c->sprite(d->user,Add(*c->imageBase,id),Add(xx,40),Add(y,50+26*row));xx=Add(xx,34);
        c->border(d->user,0,xx,Add(yy,80),35,20,*d->focus==ordinal-1,O);
        c->border(d->user,0,xx,Add(yy,105),35,20,*d->focus==ordinal,O);
        if(!c->anySells(d->user,id)&&!c->anyBuys(d->user,id)){
            d->language(d->user,18,6,xx,Add(yy,85),*d->smallFont,0,O);
            d->language(d->user,18,6,xx,Add(yy,110),*d->smallFont,0,O);
        }else{
            c->numberCentered(d->user,c->prices[id].buy,'@',c->suffix,xx,Add(yy,85),30,*d->smallFont,0);
            c->numberCentered(d->user,c->prices[id].sell,'@',c->suffix,xx,Add(yy,110),30,*d->smallFont,0);
        }
        ++col;
    }
    c->menuBorder(d->user,0,c->finishRect,*d->focus==67,0,0);
    c->languageRect(d->user,44,211,c->finishRect,*d->normalFont,0,5,8,O);
    d->centered(d->user,13,1,x,Add(y,209),608,*d->normalFont,0,O);
}
