#include "core/NativeFunctionIds.h"
#include "ui/BuildingInfoActionBindings.h"
#include "ui/WindowStateActions.h"
#include "ui/SmallButtonCallbacks.h"
#include "runtime/PlatformMeasureSpeed.h"
#include <stddef.h>
#include <stdlib.h>
#include "military/FormationRecord.h"

_Static_assert(offsetof(BuildingRecord,storageId)==0xc1 &&
    sizeof(BuildingStorageRecord)==196 &&
    offsetof(BuildingStorageRecord,resourceState)==10,
    "native selection storage fields");
_Static_assert(offsetof(BuildingInfoLiveState,detailsShown)==0x8c &&
    offsetof(BuildingInfoLiveState,helpId)==0x9c,
    "native EADD44/EADD54 info fields");

enum InputSource { InputGeneric,InputImage,InputSquare };

static BuildingInfoActionResult ActionResult(
    enum BuildingInfoActionSupport support,uint32_t token,const char *field)
{ const BuildingInfoActionResult r={support,token,field};return r; }
static int Same(const volatile void *a,const volatile void *b)
{ return a==b; }
static int32_t SignedBits(uint32_t value)
{ return value<=INT32_MAX?(int32_t)value:(int32_t)((int64_t)value-INT64_C(0x100000000)); }

static _Noreturn void DivideFault(const BuildingInfoActionProviders *p)
{
    p->divideFault(p->divideFaultUserData,FunctionScaleValueToPercent,
        InfoInitSignedDivideOverflow);
    abort(); /* A returning platform endpoint violated its required contract. */
}
static void PercentageStatus(const BuildingInfoActionProviders *p,
    PercentageScaleStatus status)
{ if(status!=PercentageScaleValue)DivideFault(p); }

static LegionOrderBorrowedState ActualOrderFields(
    const UnitCommandUiContext *c,uint32_t id)
{
    FormationRecord *f=&c->orders->formations[id];
    const LegionOrderBorrowedState s={id,
        {&f->walkerType,f->memberIds,&f->hasMilitaryTraining,&f->layout,&f->morale,
         &f->previousLayout,&f->resumeLayout,
         &f->moveOrderActive,&f->requestEventId,
         &f->monthsLowMorale,&f->enemyType,&f->monthsVeryLowMorale,
         &f->layoutToggled,(uint32_t *)(void *)&f->targetFormationId},
        {(uint8_t *)(void *)c->orders->walkers,sizeof(*c->orders->walkers),
         offsetof(WalkerRecord,alternativeLocationIndex),offsetof(WalkerRecord,animationFrame),
            offsetof(WalkerRecord,x),offsetof(WalkerRecord,y),offsetof(WalkerRecord,actionState),
            offsetof(WalkerRecord,marchTilesMoved),offsetof(WalkerRecord,marchLastX),offsetof(WalkerRecord,marchLastY)},
        c->buttonParameter,c->orders->currentWalkerId,c->activeFormationId,
        c->orders->commandLocked,c->orders->redrawUnits,c->orders->redrawCity};
    return s;
}

static void SelectionAction(const BuildingInfoActionProviders *p,uint32_t token)
{
    BuildingInfoLiveContext *u=p->ui;
    SelectionButtonBorrowedState s={0};
    s.toggle=(uint32_t *)(void *)&u->window->detailsShown;
    s.selectedBuilding=(const uint32_t *)(const void *)&u->window->buildingId;
    s.buttonParameter=(const uint32_t *)(const void *)p->live->buttonParameter;
    s.primaryCount=u->foodCount; /* Native F53DD8 count with F53E70 offsets. */
    s.secondaryCount=u->resourceCount;
    s.offsets=(const uint32_t *)(const void *)u->resources;
    s.redrawRequested=u->redrawRequested;
    if(token==ActionToggleSelection){SelectionToggleBorrowed(&s);return;}
    const uint8_t owner=u->buildings[u->window->buildingId].storageId;
    if(token==ActionMarkSelection) {
        if(*s.primaryCount>0)s.resourceStates=u->storage[owner].resourceState;
        SelectionMarkPrimaryBorrowed(&s);return;
    }
    const uint32_t parameter=*s.buttonParameter;
    if(parameter==1u)s.playerSelectedBuilding=
        (uint32_t *)(void *)&p->players[*p->currentPlayer].accessAnchorBuildingId;
    else if(parameter==2u&&*s.secondaryCount>0)
        s.resourceStates=u->storage[owner].resourceState;
    SelectionApplyBorrowed(&s);
}

static void StorageLimit(const BuildingInfoActionProviders *p)
{
    BuildingInfoLiveContext *u=p->ui;
    BuildingRecord *b=&u->buildings[u->window->buildingId];
    BuildingStorageRecord *storage=&u->storage[b->storageId];
    /* Resolve the real owner once; normalized owner0 addresses this selected
     * record directly. The shared whole C algorithm sees its original fields,
     * not fabricated packed arrays or copied storage records. */
    StorageLimitState s={b->buildingType,0,&b->firstResourceRow,
        *p->live->displayMode,*u->resourceCount,u->resources,u->foods,
        *p->live->buttonSecondaryParameter,(uint32_t)*p->live->buttonParameter,
        storage->resourceState,storage->acceptAmount,storage->getAmount,u->redrawRequested};
    StorageOrdersAdjustLimit(&s);
}

static void LegionToggle(const BuildingInfoActionProviders *p)
{
    const UnitCommandUiContext *c=p->units;
    const uint32_t previous=*c->activeFormationId,current=*c->orders->selectedFormationId;
    /* Native chosen is current in both the equal and unequal cases. */
    FormationRecord *f=&c->orders->formations[current];
    LegionOrderBorrowedState previousButton;
    const LegionOrderBorrowedState *previousFields=NULL;
    if(*c->orders->commandLocked==0&&*p->live->buttonSecondaryParameter==1) {
        previousButton=ActualOrderFields(c,previous);previousFields=&previousButton;
    }
    const LegionToggleBorrowedState s={previous,c->orders->commandLocked,
        &f->layoutToggled,&f->layout,c->buttonParameter,
        (uint32_t *)(void *)&p->ui->window->formationId,
        (const uint32_t *)(const void *)p->live->buttonSecondaryParameter,previousFields};
    LegionOrderToggleBorrowed(&s);
}

typedef struct TransportAdapter {
    const BuildingInfoActionProviders *providers;
    TransportShipButtonState *state;
} TransportAdapter;

static void TransportAssign(void *user,int32_t walker)
{
    const TransportAdapter *a=user;
    UnitAssignDock((void *)a->providers->units,walker);
}
static void TransportShore(void *user,int32_t x,int32_t y,uint8_t size,
    int16_t *resultX,int16_t *resultY)
{
    const TransportAdapter *a=user;
    FerryMapContext *shore=a->providers->units->shore;
    (void)MapWaterTileNextTo(shore,x,y,size);
    *resultX=(int16_t)*shore->resultX;*resultY=(int16_t)*shore->resultY;
}
static void TransportAction(const BuildingInfoActionProviders *p,uint8_t returning)
{
    const UnitCommandUiContext *c=p->units;
    BuildingInfoLiveContext *u=p->ui;
    const int32_t id=u->window->transportId;
    /* Both Native parents publish D05700 before ID/lock/percentage checks.
     * The normalized providers discard percentage status; enforce its actual
     * #DE here before their remaining algorithm, after that exact early store.
     * This pure whole percentage child has no other state effects. */
    *c->selectedTransportId=(uint32_t)id;
    if(id>0&&(returning!=0||*c->orders->commandLocked==0)) {
        const WalkerRecord *w=&c->orders->walkers[id];
        const PercentageScaleResult r=ScaleValueToPercent(w->hitPoints,w->maximumHitPoints);
        PercentageStatus(p,r.status);
    }
    TransportShipButtonState s={c->orders->walkers,&u->window->transportId,
        c->orders->commandLocked,c->buttonParameter,c->selectedTransportId,
        c->transportActive,u->currentWindow,u->redrawRequested,NULL,TransportAssign};
    const TransportAdapter adapter={p,&s};s.callbackContext=(void *)&adapter;
    if(returning!=0)
        TransportShipReturnButton(&s,c->buildings,c->orders->slotWalkers,
            SignedBits(*c->orders->currentWalkerId),TransportShore,(void *)&adapter);
    else TransportShipButton(&s);
}

static void ShowSelectedMessage(void *user,int32_t message,int32_t background,int32_t templated)
{
    const BuildingInfoActionProviders *p=user;
    /* The whole511C50 provider always supplies background0. */
    (void)background;
    CityMessageDialogShow(p->actions->messages,message,(uint8_t)templated);
}
static void SelectedMessage(const BuildingInfoActionProviders *p)
{
    SmallButtonState s={0};
    s.messageId=p->ui->window->helpId;s.openMessage=ShowSelectedMessage;s.userData=(void *)p;
    s.redrawRequested=*p->ui->redrawRequested;
    SmallButtonShowSelectedMessage(&s);
    *p->ui->redrawRequested=s.redrawRequested;
}

static void RunAction(const BuildingInfoActionProviders *p,uint32_t token)
{
    switch(token) {
    case ActionToggleSelection:case ActionMarkSelection:case ActionApplySelection:SelectionAction(p,token);break;
    case ActionShowOrders:BuildingInfoShowOrders(&p->ui->window->ordersShown,p->ui->redrawRequested);break;
    case ActionToggleResource:BuildingInfoLiveToggleResource(p->ui);break;
    case ActionStorageLimit:StorageLimit(p);break;
    case ActionSelectWalker:BuildingInfoActionsSelectWalker(p->actions);break;
    case ActionLegionOrder:UnitLegionOrderButton(p->units);break;
    case ActionTransportOrder:TransportAction(p,0);break;
    case ActionWarshipOrder:PercentageStatus(p,UnitWarshipButton(p->units));break;
    case ActionWarshipReturn:PercentageStatus(p,UnitWarshipReturnButton(p->units));break;
    case ActionTransportReturn:TransportAction(p,1);break;
    case ActionLegionReturn:LegionReturnButtonNative(p->units->orders);break;
    case ActionLegionToggle:LegionToggle(p);break;
    case ActionLegionExit:UnitLegionExit(p->units);break;
    case ActionShowAdvisor:PercentageStatus(p,AdvisorsShowChecked(p->advisors));break;
    case ActionHoldFestival:BuildingInfoActionsHoldFestival(p->actions);break;
    case ActionOpenSalary:BuildingInfoActionsOpenSalary(p->actions);break;
    case ActionScrollOrders:StorageOrdersScroll((uint32_t)*p->live->buttonParameter,
        *p->live->displayMode,*p->ui->resourceCount,
        &p->ui->buildings[p->ui->window->buildingId].firstResourceRow,p->ui->redrawRequested);break;
    case ActionBuildingHelp:BuildingInfoActionsShowMessageHelp(p->actions);break;
    case ActionShowSelectedMessage:SelectedMessage(p);break;
    case ActionNone:ActorWalkingNoOperation();break;
    case ActionNextPhrase:BuildingInfoActionsNextPhrase(p->actions);break;
    }
}

static uint32_t InputClock(void *user)
{
    const BuildingInfoActionBindings *b=user;
    return b->clock(b->clockUserData);
}

#define NEED(x) do { if(!(x))return ActionResult(InfoActionMissingData,token,#x); } while(0)
#define CONTEXT(x) do { if(!(x))return ActionResult(InfoActionMissingContext,token,#x); } while(0)
#define ALIAS(a,c) do { if(!Same(a,c))return ActionResult(InfoActionStateMismatch,token,#a " == " #c); } while(0)

static BuildingInfoActionResult CommonSupport(
    const BuildingInfoActionBindings *b,uint32_t token,uint8_t installed)
{
    CONTEXT(b);
    const BuildingInfoActionProviders *p=&b->providers;
    CONTEXT(p->ui);CONTEXT(p->live);
    const InfoProgramBorrowed *l=p->live;
    NEED(p->ui->window);NEED(p->ui->buildings);NEED(p->ui->walkers);
    NEED(p->ui->formations);NEED(p->ui->storage);NEED(p->ui->currentWindow);
    NEED(p->ui->redrawRequested);NEED(p->ui->resourceCount);NEED(p->ui->resources);
    NEED(p->ui->foodCount);NEED(p->ui->foods);NEED(l->displayMode);
    NEED(l->buttonParameter);NEED(l->buttonSecondaryParameter);
    if(Same(l->buttonParameter,l->buttonSecondaryParameter))
        return ActionResult(InfoActionStateMismatch,token,"distinct D3B198/D3B194 parameter cells");
    NEED(l->genericInput);NEED(l->imageInput);NEED(l->squareInput);
    NEED(l->squareInput->repeatSchedule);NEED(b->clock);
    if(p->ui->buttonParameter)ALIAS(p->ui->buttonParameter,l->buttonParameter);
    if(p->ui->genericInput)ALIAS(p->ui->genericInput,l->genericInput);
    if(p->ui->imageInput)ALIAS(p->ui->imageInput,l->imageInput);
    if(p->ui->squareInput)ALIAS(p->ui->squareInput,l->squareInput);
    if(installed!=0) {
        ALIAS(l->genericInput->actionContext,b);ALIAS(l->imageInput->userData,b);
        ALIAS(l->squareInput->userData,b);
        if(l->imageInput->dispatch!=BuildingInfoActionBindingsImageDispatch ||
            l->squareInput->dispatch!=BuildingInfoActionBindingsSquareDispatch ||
            l->squareInput->clock!=InputClock)
            return ActionResult(InfoActionStateMismatch,token,"installed info input callbacks");
    }
    return ActionResult(InfoActionReady,token,NULL);
}

static BuildingInfoActionResult MessageSupport(
    const BuildingInfoActionProviders *p,uint32_t token)
{
    CONTEXT(p->actions);CONTEXT(p->actions->messages);
    const CityMessageQueueContext *m=p->actions->messages;
    NEED(m->layouts);NEED(m->dialog);
    const MessageDialogOpenState *d=m->dialog;
    NEED(d->hasPhrases);NEED(d->phraseCount);NEED(d->dialogWordsA);NEED(d->dialogWordsB);
    NEED(d->messageId);NEED(d->messageParameter);NEED(d->dialogHistoryCount);
    NEED(d->dialogScroll);NEED(d->dialogLineCount);NEED(d->dialogLinkState);
    NEED(d->dialogVisible);NEED(d->previousWindowId);NEED(d->event54Popup);
    NEED(d->currentWindowId);NEED(d->redrawRequested);NEED(d->richText);
    ALIAS(d->currentWindowId,p->ui->currentWindow);ALIAS(d->redrawRequested,p->ui->redrawRequested);
    return ActionResult(InfoActionReady,token,NULL);
}
static BuildingInfoActionResult CloseSupport(
    const BuildingInfoActionProviders *p,uint32_t token)
{
    CONTEXT(p->actions);CONTEXT(p->actions->dialogClose);
    const MessageDialogLiveCloseContext *d=p->actions->dialogClose;
    NEED(d->showVideo);NEED(d->previousWindow);NEED(d->currentWindow);
    NEED(d->messageCategory);NEED(d->redraw);NEED(d->video);NEED(d->videoStop);
    NEED(d->videoStop->resolveMediaPath);NEED(d->videoStop->closeMovie);
    NEED(d->videoStop->closeMediaResources);NEED(d->videoStop->reportUserStop);
    NEED(d->videoStop->availableMemory);NEED(d->videoStop->reportMemoryAfterStop);
    ALIAS(d->currentWindow,p->ui->currentWindow);ALIAS(d->redraw,p->ui->redrawRequested);
    return ActionResult(InfoActionReady,token,NULL);
}
static BuildingInfoActionResult VoiceSupport(
    const BuildingInfoActionProviders *p,uint32_t token)
{
    CONTEXT(p->actions);CONTEXT(p->actions->selectionVoice);
    const InfoWalkerSelectionVoiceContext *v=p->actions->selectionVoice;
    ALIAS(v->ui,p->ui);NEED(v->portrait);NEED(v->sound);NEED(v->voice);
    NEED(v->portrait->walkers);NEED(v->portrait->buildings);NEED(v->portrait->portraitCodes);
    NEED(v->portrait->scripts);NEED(v->portrait->selectedScenario);
    ALIAS(v->portrait->walkers,p->ui->walkers);ALIAS(v->portrait->buildings,p->ui->buildings);
    const WalkerSoundContext *s=v->sound;
    NEED(s->walkers);NEED(s->cityView);NEED(s->projection);NEED(s->mapBounds);
    NEED(s->enabled);NEED(s->effectsEnabled);NEED(s->fullscreen);NEED(s->fullscreenWidth);
    NEED(s->windowWidth);NEED(s->screenHeight);NEED(s->volume);NEED(s->sampleIds);
    NEED(s->request);NEED(s->device);NEED(s->operations);
    NEED(s->operations->getWindowsVersion);NEED(s->operations->ailStartup);
    NEED(s->operations->ailSetPreference);NEED(s->operations->waveOutOpen);
    NEED(s->operations->outputDebugString);NEED(s->operations->endSpatialSample);
    NEED(s->operations->allocateBytes);NEED(s->operations->deallocateBytes);
    NEED(s->operations->releaseSampleHandle);NEED(s->operations->freeLockedMemory);
    NEED(s->operations->sampleStatus);NEED(s->operations->endSample);
    NEED(s->operations->allocateSampleHandle);NEED(s->operations->fileRead);
    NEED(s->operations->initializeSample);NEED(s->operations->setSampleFile);
    NEED(s->operations->setSampleLoopCount);NEED(s->operations->setSamplePan);
    NEED(s->operations->setSampleVolume);NEED(s->operations->setSampleReverb);
    NEED(s->operations->startSample);
    ALIAS(s->walkers,p->ui->walkers);
    NEED(v->voice->stream);NEED(v->voice->voiceNames);NEED(v->voice->specialVoiceNames);
    const InfoVoiceStreamContext *stream=v->voice->stream;
    NEED(stream->enabled);NEED(stream->volume);NEED(stream->voiceEnabled);NEED(stream->prefix);
    NEED(stream->filenameScratch);NEED(stream->device);NEED(stream->operations);
    NEED(stream->operations->ailCloseStream);NEED(stream->operations->ailStreamStatus);
    NEED(stream->operations->ailStreamVolume);NEED(stream->operations->ailSetStreamVolume);
    NEED(stream->operations->ailOpenStream);NEED(stream->operations->ailSetStreamLoopCount);
    NEED(stream->operations->ailStartStream);
    return ActionResult(InfoActionReady,token,NULL);
}
static BuildingInfoActionResult UnitsSupport(
    const BuildingInfoActionProviders *p,uint32_t token)
{
    CONTEXT(p->units);CONTEXT(p->units->orders);
    /*4071C0 has a real short close path with no formation/order children. */
    if(token==ActionLegionExit) {
        const UnitCommandUiContext *c=p->units;
        NEED(c->ordersOpen);NEED(c->panelMode);NEED(c->orders->redrawCity);NEED(c->orders->redrawUnits);
        ALIAS(c->ordersOpen,&p->ui->window->ordersShown);ALIAS(c->panelMode,&p->ui->window->mode);
        ALIAS(c->orders->redrawCity,p->ui->redrawRequested);ALIAS(c->orders->redrawUnits,p->ui->currentWindow);
        if(*c->ordersOpen!=0||*c->panelMode!=4)return ActionResult(InfoActionReady,token,NULL);
    }
    const UnitCommandUiContext *u=p->units;
    const NativeLegionOrderContext *o=u->orders;
    NEED(o->formations);NEED(o->walkers);NEED(o->slotWalkers);NEED(o->commandLocked);
    NEED(o->buttonParameter);NEED(o->currentWalkerId);NEED(o->selectedFormationId);
    NEED(o->redrawUnits);NEED(o->redrawCity);NEED(o->warnings);
    NEED(o->route.search);NEED(o->route.friendly);NEED(o->line.water);NEED(o->line.terrain);
    NEED(u->buildings);NEED(u->buildingGrid);NEED(u->shipwrightOrders);NEED(u->shore);
    NEED(u->panelWarshipId);NEED(u->selectedWarshipId);NEED(u->selectedTransportId);
    NEED(u->warshipActive);NEED(u->transportActive);NEED(u->activeFormationId);
    NEED(u->buttonParameter);NEED(u->ordersOpen);NEED(u->panelMode);
    NEED(u->shore->origin);NEED(u->shore->orientation);NEED(u->shore->terrain);
    NEED(u->shore->shorePatterns);NEED(u->shore->cornerOffsets);NEED(u->shore->ringOffsets);
    NEED(u->shore->ringXy);NEED(u->shore->currentTile);NEED(u->shore->adjacentFlags);
    NEED(u->shore->resultX);NEED(u->shore->resultY);
    ALIAS(o->formations,p->ui->formations);ALIAS(o->walkers,p->ui->walkers);
    ALIAS(u->buildings,p->ui->buildings);ALIAS(u->buttonParameter,p->live->buttonParameter);
    ALIAS(o->buttonParameter,p->live->buttonParameter);
    ALIAS(o->selectedFormationId,&p->ui->window->formationId);
    ALIAS(u->panelWarshipId,&p->ui->window->warshipId);
    ALIAS(u->ordersOpen,&p->ui->window->ordersShown);ALIAS(u->panelMode,&p->ui->window->mode);
    ALIAS(o->redrawUnits,p->ui->currentWindow);ALIAS(o->redrawCity,p->ui->redrawRequested);
    if(!p->divideFault)return ActionResult(InfoActionMissingFaultEndpoint,token,"non-returning #DE endpoint");
    return ActionResult(InfoActionReady,token,NULL);
}

BuildingInfoActionResult BuildingInfoActionBindingsSupport(
    const BuildingInfoActionBindings *b,uint32_t token)
{
    BuildingInfoActionResult r=CommonSupport(b,token,1);
    if(r.support!=InfoActionReady)return r;
    const BuildingInfoActionProviders *p=&b->providers;
    switch(token) {
    case ActionToggleSelection:case ActionShowOrders:case ActionToggleResource:case ActionStorageLimit:
    case ActionMarkSelection:case ActionScrollOrders:case ActionNone:break;
    case ActionApplySelection:
        NEED(p->players);NEED(p->currentPlayer);
        if(p->actions) {
            NEED(p->actions->players);
            ALIAS(p->currentPlayer,p->actions->currentPlayer);
            ALIAS(p->players,p->actions->players);
        }
        break;
    case ActionLegionOrder:case ActionTransportOrder:case ActionWarshipOrder:case ActionWarshipReturn:
    case ActionTransportReturn:case ActionLegionReturn:case ActionLegionToggle:case ActionLegionExit:
        return UnitsSupport(p,token);
    case ActionSelectWalker:case ActionHoldFestival:case ActionOpenSalary:case ActionBuildingHelp:case ActionNextPhrase: {
        CONTEXT(p->actions);
        const BuildingInfoActionsLiveContext *a=p->actions;
        NEED(a->window);NEED(a->walkers);NEED(a->players);NEED(a->currentPlayer);
        NEED(a->buttonParameter);NEED(a->currentWindow);NEED(a->redraw);
        ALIAS(a->window,p->ui->window);ALIAS(a->walkers,p->ui->walkers);
        ALIAS(a->buttonParameter,p->live->buttonParameter);
        ALIAS(a->currentWindow,p->ui->currentWindow);ALIAS(a->redraw,p->ui->redrawRequested);
        if(p->currentPlayer)ALIAS(a->currentPlayer,p->currentPlayer);
        if(token==ActionSelectWalker)return VoiceSupport(p,token);
        if(token==ActionHoldFestival||token==ActionOpenSalary) {
            NEED(a->popup);NEED(a->originX);NEED(a->originY);
            if(token==ActionOpenSalary) {
                NEED(a->uiOriginX);NEED(a->uiOriginY);NEED(a->panelX);
                NEED(a->panelY);NEED(a->inputTransient);
            }
        } else if(token==ActionBuildingHelp) {
            r=MessageSupport(p,token);if(r.support!=InfoActionReady)return r;
            return CloseSupport(p,token);
        } else {
            NEED(a->phraseBank);NEED(p->live->phraseCounts);
            ALIAS(p->live->phraseCounts,a->phraseBank->weights);
            if(p->ui->phraseCounts)ALIAS(p->ui->phraseCounts,a->phraseBank->weights);
        }
        break;
    }
    case ActionShowSelectedMessage:return MessageSupport(p,token);
    case ActionShowAdvisor: {
        CONTEXT(p->advisors);
        const AdvisorOpenContext *a=p->advisors;
        NEED(a->tutorialOverride);NEED(a->requestedAdvisor);NEED(a->tutorialAdvisors);
        NEED(a->currentWindow);NEED(a->redraw);NEED(a->activeAdvisor);NEED(a->savedAdvisor);
        NEED(a->animationStep);NEED(a->players);NEED(a->initialize);
        NEED(a->closeDialog);NEED(a->warnings);
        NEED(a->initialize->labor);NEED(a->initialize->ferry);NEED(a->initialize->taxes);
        NEED(a->initialize->finance);NEED(a->initialize->reasons);NEED(a->initialize->coverage);
        NEED(a->initialize->food);NEED(a->initialize->formations);NEED(a->initialize->walkers);
        NEED(a->initialize->currentPlayer);NEED(a->initialize->transportShipCount);
        NEED(a->initialize->warshipCount);NEED(a->initialize->readyWarshipCount);
        NEED(a->initialize->culture);NEED(a->initialize->prosperity);NEED(a->initialize->kingdom);
        NEED(a->initialize->buildings);NEED(a->initialize->winHouseThreshold);NEED(a->initialize->winHouseCount);
        ALIAS(a->requestedAdvisor,p->live->buttonParameter);
        ALIAS(a->tutorialAdvisors,p->live->tutorialFlags);
        ALIAS(a->currentWindow,p->ui->currentWindow);ALIAS(a->redraw,p->ui->redrawRequested);
        ALIAS(a->initialize->buildings,p->ui->buildings);ALIAS(a->initialize->walkers,p->ui->walkers);
        if(p->currentPlayer)ALIAS(a->initialize->currentPlayer,p->currentPlayer);
        if(!p->divideFault)return ActionResult(InfoActionMissingFaultEndpoint,token,"non-returning #DE endpoint");
        break;
    }
    default:return ActionResult(InfoActionUnknownToken,token,"info native action catalogue");
    }
    return ActionResult(InfoActionReady,token,NULL);
}

static void Invoke(BuildingInfoActionBindings *b,uint32_t token,enum InputSource source)
{
    if(!b)return;
    b->lastResult=CommonSupport(b,token,1);
    if(b->lastResult.support!=InfoActionReady)return;
    const InfoProgramBorrowed *l=b->providers.live;
    if(source==InputGeneric) {
        *l->buttonParameter=l->genericInput->selectedPrimaryParameter;
        *l->buttonSecondaryParameter=l->genericInput->selectedSecondaryParameter;
    } else if(source==InputImage) {
        *l->buttonParameter=SignedBits(l->imageInput->primaryParameter);
        *l->buttonSecondaryParameter=SignedBits(l->imageInput->secondaryParameter);
    } else {
        *l->buttonParameter=SignedBits(l->squareInput->primaryParameter);
        *l->buttonSecondaryParameter=SignedBits(l->squareInput->secondaryParameter);
    }
    b->lastResult=BuildingInfoActionBindingsSupport(b,token);
    if(b->lastResult.support==InfoActionReady)RunAction(&b->providers,token);
    /* These normalized output fields view the same two Native DWORDs.
     * A real action such as407110 may change them; never republish stale
     * pre-action arguments over those Native stores on return to the host. */
    l->genericInput->selectedPrimaryParameter=*l->buttonParameter;
    l->genericInput->selectedSecondaryParameter=*l->buttonSecondaryParameter;
    l->imageInput->primaryParameter=(uint32_t)*l->buttonParameter;
    l->imageInput->secondaryParameter=(uint32_t)*l->buttonSecondaryParameter;
    l->squareInput->primaryParameter=(uint32_t)*l->buttonParameter;
    l->squareInput->secondaryParameter=(uint32_t)*l->buttonSecondaryParameter;
}

/* The window procedure keys store the button parameters themselves and then
   call the action (for example 0x00407110 for the legion key). */
void BuildingInfoActionBindingsRunKeyed(BuildingInfoActionBindings *b,
    uint32_t nativeToken)
{
    if(!b)return;
    b->lastResult=BuildingInfoActionBindingsSupport(b,nativeToken);
    if(b->lastResult.support==InfoActionReady)RunAction(&b->providers,nativeToken);
}

#define ACTION(name,token) static void name(void *b){Invoke(b,token,InputGeneric);}
ACTION(DetailsToggleAction,ActionToggleSelection) ACTION(ShowOrdersAction,ActionShowOrders)
ACTION(ToggleResourceAction,ActionToggleResource) ACTION(StorageLimitAction,ActionStorageLimit)
ACTION(ResourceOrderAction,ActionMarkSelection) ACTION(DetailsChoiceAction,ActionApplySelection)
ACTION(SelectWalkerAction,ActionSelectWalker) ACTION(LegionOrderAction,ActionLegionOrder)
ACTION(TransportSailAction,ActionTransportOrder) ACTION(WarshipOrderAction,ActionWarshipOrder)
ACTION(WarshipReturnAction,ActionWarshipReturn) ACTION(TransportReturnAction,ActionTransportReturn)
ACTION(LegionReturnAction,ActionLegionReturn) ACTION(LegionToggleAction,ActionLegionToggle)
ACTION(LegionExitAction,ActionLegionExit) ACTION(ShowAdvisorAction,ActionShowAdvisor)
ACTION(FestivalAction,ActionHoldFestival) ACTION(SalaryAction,ActionOpenSalary)
ACTION(OrdersScrollAction,ActionScrollOrders) ACTION(MessageHelpAction,ActionBuildingHelp)
ACTION(SelectedMessageAction,ActionShowSelectedMessage) ACTION(NoOperationAction,ActionNone)
ACTION(NextPhraseAction,ActionNextPhrase)
#undef ACTION

GenericButtonAction BuildingInfoActionBindingsResolveCompiled(void *user,uint32_t token)
{
    (void)user; /*code lookup only; every adapter still checks runtime support*/
    switch(token) {
#define RESOLVE(token,name) case token:return name;
    RESOLVE(ActionToggleSelection,DetailsToggleAction) RESOLVE(ActionShowOrders,ShowOrdersAction)
    RESOLVE(ActionToggleResource,ToggleResourceAction) RESOLVE(ActionStorageLimit,StorageLimitAction)
    RESOLVE(ActionMarkSelection,ResourceOrderAction) RESOLVE(ActionApplySelection,DetailsChoiceAction)
    RESOLVE(ActionSelectWalker,SelectWalkerAction) RESOLVE(ActionLegionOrder,LegionOrderAction)
    RESOLVE(ActionTransportOrder,TransportSailAction) RESOLVE(ActionWarshipOrder,WarshipOrderAction)
    RESOLVE(ActionWarshipReturn,WarshipReturnAction) RESOLVE(ActionTransportReturn,TransportReturnAction)
    RESOLVE(ActionLegionReturn,LegionReturnAction) RESOLVE(ActionLegionToggle,LegionToggleAction)
    RESOLVE(ActionLegionExit,LegionExitAction) RESOLVE(ActionShowAdvisor,ShowAdvisorAction)
    RESOLVE(ActionHoldFestival,FestivalAction) RESOLVE(ActionOpenSalary,SalaryAction)
    RESOLVE(ActionScrollOrders,OrdersScrollAction) RESOLVE(ActionBuildingHelp,MessageHelpAction)
    RESOLVE(ActionShowSelectedMessage,SelectedMessageAction) RESOLVE(ActionNone,NoOperationAction)
    RESOLVE(ActionNextPhrase,NextPhraseAction)
#undef RESOLVE
    default:return NULL;
    }
}

GenericButtonAction BuildingInfoActionBindingsResolve(void *user,uint32_t token)
{
    BuildingInfoActionBindings *b=user;
    if(!b)return NULL;
    b->lastResult=BuildingInfoActionBindingsSupport(b,token);
    return b->lastResult.support==InfoActionReady?
        BuildingInfoActionBindingsResolveCompiled(user,token):NULL;
}
void BuildingInfoActionBindingsImageDispatch(void *b,uint32_t token)
{ Invoke(b,token,InputImage); }
void BuildingInfoActionBindingsSquareDispatch(void *b,uint32_t token)
{ Invoke(b,token,InputSquare); }

BuildingInfoActionResult BuildingInfoActionBindingsBind(
    BuildingInfoActionBindings *b,const BuildingInfoActionProviders *p)
{
    if(!b)return ActionResult(InfoActionMissingContext,0,"action bindings");
    if(!p)return ActionResult(InfoActionMissingContext,0,"action providers");
    b->providers=*p;
    if(p->live&&p->live->squareInput) {
        SquareButtonInputState *s=p->live->squareInput;
        if(s->clock!=InputClock||s->userData!=b) {
            b->clock=s->clock;b->clockUserData=s->userData;
        }
    } else {b->clock=NULL;b->clockUserData=NULL;}
    b->lastResult=CommonSupport(b,0,0);
    if(b->lastResult.support!=InfoActionReady)return b->lastResult;
    GenericButtonInputState *g=p->live->genericInput;
    ImageButtonInputState *i=p->live->imageInput;
    SquareButtonInputState *s=p->live->squareInput;
    g->actionContext=b;i->userData=b;i->dispatch=BuildingInfoActionBindingsImageDispatch;
    s->userData=b;s->clock=InputClock;s->dispatch=BuildingInfoActionBindingsSquareDispatch;
    return b->lastResult;
}

#undef NEED
#undef CONTEXT
#undef ALIAS
