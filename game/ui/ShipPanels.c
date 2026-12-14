#include "ui/ShipPanels.h"
enum {
    BoatOrderTypeMask = 0x0fff,
    BoatOrderForCity = 0x1000,
    BoatOrderRepair = 0x2000,
    BoatOrderKindMask = 0xf000,
    FishingActionOut = 9,
    FishingActionFishing = 10,
    FishingActionBack = 11,
    FishingActionDocked = 12,
    FishingActionReturning = 13,
    WalkerFishingBoat = 25,
    DockTextServicing = 2,
    DockTextWaiting = 6
};
int32_t ShipFerryStatus(const ShipPanelState *s,const ShipPanelRules *r)
{
    if(s->linkedBuildingId<1)return r->ferryNoLanding;
    if(!s->linkedBuildingHasRoad)return r->ferryNoRoad;
    return s->linkedWorkers!=0 ? -1 : r->ferryNoWorkers;
}
int32_t ShipFishingStatus(const ShipPanelState *s,const ShipPanelRules *r)
{
    if(s->fishMothballed)return r->fishingHalted;
    if(s->fishingAction<FishingActionOut)return r->fishingWaitingForBoat;
    if(s->fishingAction==r->fishingActionOut)return r->fishingOut;
    if(s->fishingAction==r->fishingActionFishing)return r->fishingActive;
    if(s->fishingAction==r->fishingActionBack)return r->fishingBack;
    if(s->fishingAction==r->fishingActionReturning)return r->fishingCatch;
    if(s->fishingAction==r->fishingActionDocked)return s->sweepCountdown<1?r->fishingResting:r->fishingPolluted;
    return r->fishingNoGround;
}
int32_t ShipwrightStatus(const ShipPanelState *s,const ShipPanelRules *r)
{
    if((s->boatOrder&r->orderKindMask)==r->orderNone){
        if(!s->boatNeeded)return r->shipwrightNoDemand;
        return s->timberStored<r->woodPerBoat&&s->neededBoatType!=r->fishingBoatType?r->shipwrightNeedsWood:-1;
    }
    if((s->boatOrder&BoatOrderKindMask)==BoatOrderForCity){
        if(s->timberStored<r->woodPerBoat&&(s->boatOrder&BoatOrderTypeMask)!=WalkerFishingBoat)return r->shipwrightNeedsWood;
        return r->shipwrightBuilding;
    }
    if((s->boatOrder&BoatOrderKindMask)==BoatOrderRepair)
        return s->timberStored<1?r->shipwrightRepairNeedsWood:r->shipwrightRepairing;
    return -1;
}
int32_t ShipDockStatus(const ShipPanelState *s,const ShipPanelRules *r)
{ return (s->dockShipId==0?DockTextWaiting:DockTextServicing)+DockStaffStep(s,r); }
int32_t DockStaffStep(const ShipPanelState *s,const ShipPanelRules *r)
{
    if(s->workerPercentage<1)return 0;
    if(s->workerPercentage<r->dockStaffFew)return 1;
    return s->workerPercentage<r->dockStaffMost?2:3;
}

static void PanelEmit(ShipPanelDrawContext *c,
    enum ShipPanelCommandKind kind,int32_t group,int32_t text,
    int32_t value,int32_t x,int32_t y)
{
    ShipPanelCommand command={kind,group,text,value,x,y};
    c->emit(c->userData,&command);
}
static void PanelStart(ShipPanelDrawContext *c)
{ PanelEmit(c,ShipPanelStart,c->group,c->titleText,c->help,0,0); }
static void PanelWorkers(ShipPanelDrawContext *c)
{ PanelEmit(c,ShipPanelWorkers,0,0,0,0,0); }
static void PanelWharf(ShipPanelDrawContext *c)
{
    PanelStart(c);
    if(!c->state.linkedBuildingHasRoad)PanelEmit(c,ShipPanelNoRoad,0,0,0,0,0);
    PanelEmit(c,ShipPanelText,c->group,c->descriptionText,0,0,0);PanelWorkers(c);
}

/* Complete semantic UI translation of Pharaoh.exe 0x00502F70. */
void ShipPanelDrawShipwright(ShipPanelDrawContext *c)
{
    int32_t text; PanelStart(c);PanelEmit(c,ShipPanelIcon,0,0,c->resourceIcon,0,0);
    PanelEmit(c,ShipPanelAmount,c->group,0,c->state.timberStored<1?0:c->state.timberStored,0,0);
    if(!c->state.linkedBuildingHasRoad)PanelEmit(c,ShipPanelNoRoad,0,0,0,0,0);
    else if((text=ShipwrightStatus(&c->state,c->rules))>=0){
        if((c->state.boatOrder&c->rules->orderKindMask)==c->rules->orderKindForCity)
            PanelEmit(c,ShipPanelAmount,c->group,0,c->state.shipyardProgress*100/c->rules->progressMax,0,0);
        PanelEmit(c,ShipPanelText,c->group,text,0,0,0);
    }
    PanelWorkers(c);
}
/* Complete semantic UI translation of Pharaoh.exe 0x00503360. */
void ShipPanelDrawDock(ShipPanelDrawContext *c)
{ PanelStart(c);if(!c->state.linkedBuildingHasRoad)PanelEmit(c,ShipPanelNoRoad,0,0,0,0,0);else PanelEmit(c,ShipPanelText,c->group,ShipDockStatus(&c->state,c->rules),0,0,0);PanelWorkers(c); }
/* Complete semantic UI translation of Pharaoh.exe 0x005035F0. */
void ShipPanelDrawFishingWharf(ShipPanelDrawContext *c)
{ PanelStart(c);PanelEmit(c,ShipPanelIcon,0,0,c->resourceIcon,0,0);if(!c->state.linkedBuildingHasRoad)PanelEmit(c,ShipPanelNoRoad,0,0,0,0,0);else PanelEmit(c,ShipPanelText,c->group,ShipFishingStatus(&c->state,c->rules),0,0,0);PanelWorkers(c); }
/* Complete semantic UI translation of Pharaoh.exe 0x00503940. */
void ShipPanelDrawTransportWharf(ShipPanelDrawContext *c){PanelWharf(c);}
/* Complete semantic UI translation of Pharaoh.exe 0x00503AA0. */
void ShipPanelDrawWarshipWharf(ShipPanelDrawContext *c){PanelWharf(c);}
/* Complete semantic UI translation of Pharaoh.exe 0x00503C00. */
void ShipPanelDrawFerry(ShipPanelDrawContext *c)
{ int32_t text;PanelStart(c);if(!c->state.linkedBuildingHasRoad)PanelEmit(c,ShipPanelNoRoad,0,0,0,0,0);else if((text=ShipFerryStatus(&c->state,c->rules))>=0)PanelEmit(c,ShipPanelText,c->group,text,0,0,0);PanelWorkers(c); }

/* Complete semantic UI translation of Pharaoh.exe 0x0050F320. */
void ShipPanelDrawBoat(ShipPanelDrawContext *c)
{
    PanelEmit(c,ShipPanelTitle,c->group,c->titleText,c->help,0,0);
    PanelEmit(c,ShipPanelLine,c->group,c->hullLabel,0,0,c->hullY);
    PanelEmit(c,ShipPanelLine,c->group,c->hullText(c->userData,c->ship,0),0,1,c->hullY);
    if(c->ship->troopsOnBoard)PanelEmit(c,ShipPanelCompany,0,0,c->ship->formationId,0,0);
    for(int32_t order=0;order<c->orderCount;++order){int32_t image=c->orderImageBase+order;if(order==c->thirdOrder&&c->ship->troopsOnBoard)image=c->orderImageBase+c->embarkedImage;else if(order==c->returnOrder&&c->ship->docked)image=c->orderImageBase+c->dockedReturnImage;PanelEmit(c,ShipPanelOrderImage,0,order,image,order,0);}
    PanelEmit(c,ShipPanelOrders,0,0,c->ship->id,0,0);
}
/* Complete semantic UI translation of Pharaoh.exe 0x0050FCA0. */
void ShipPanelDrawShip(ShipPanelDrawContext *c)
{
    PanelEmit(c,ShipPanelTitle,c->group,c->titleText,c->help,0,0);
    PanelEmit(c,ShipPanelLine,c->group,c->hullLabel,0,0,c->hullY);
    PanelEmit(c,ShipPanelLine,c->group,c->hullText(c->userData,c->ship,1),0,1,c->hullY);
    PanelEmit(c,ShipPanelLine,c->group,c->crewLabel,0,0,c->crewY);
    PanelEmit(c,ShipPanelLine,c->group,c->crewText(c->userData,c->ship),0,1,c->crewY);
    for(int32_t order=0;order<c->orderCount;++order){int32_t image=c->orderImageBase+order;if(order==c->returnOrder&&c->ship->docked)image=c->orderImageBase+c->dockedReturnImage;PanelEmit(c,ShipPanelOrderImage,0,order,image,order,0);}
    PanelEmit(c,ShipPanelOrders,0,0,c->ship->id,0,0);
}
