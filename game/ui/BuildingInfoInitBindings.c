#include "ui/BuildingInfoInitBindings.h"
#include "building/BuildingTypeIds.h"
#include "core/PercentageScale.h"
#include "core/StaticObjects.h"
#include "map/TerrainQueries.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(BuildingInfoInitReports)==0x180,
    "native EADB38..EADCB8 reports");
_Static_assert(offsetof(BuildingInfoInitReports,mausoleum)==0x20 &&
    offsetof(BuildingInfoInitReports,lighthouse)==0x50 &&
    offsetof(BuildingInfoInitReports,caesareum)==0x70 &&
    offsetof(BuildingInfoInitReports,abuSimbel)==0x90 &&
    offsetof(BuildingInfoInitReports,library)==0xa0 &&
    offsetof(BuildingInfoInitReports,sunTemple)==0xd8 &&
    offsetof(BuildingInfoInitReports,pyramid)==0x110,
    "native report destinations passed by 4F7E50");
_Static_assert(sizeof(NativeLegionRecord)==0x90 &&
    offsetof(NativeLegionRecord,kind)==0x42 &&
    offsetof(NativeLegionRecord,recruitType)==0x46,
    "4B7590 record view");

static const BuildingInfoInitProviders *Providers(void *userData)
{ return &((BuildingInfoInitBindings *)userData)->providers; }

static _Noreturn void DivideFault(const BuildingInfoInitProviders *p,
    uint32_t entry,enum BuildingInfoInitDivideFault kind)
{
    p->divideFault(p->divideFaultUserData,entry,kind);
    abort(); /* The required platform endpoint violated its no-return contract. */
}

static void ResetWarning(void *v)
{ CityWarningClearAll(Providers(v)->warnings); }
static void RebuildResources(void *v)
{ CityResourceDetermineAvailable(Providers(v)->resources); }
static int32_t PyramidFromComplex(void *v,int32_t building)
{ return InfoPyramidFromComplex(Providers(v)->pyramidSelection,building); }
static int32_t BuildingMain(void *v,int32_t building)
{ return BuildingFollowLink(Providers(v)->initializer->ui->buildings,building); }
static int32_t Percentage(void *v,int32_t value,int32_t denominator)
{
    const PercentageScaleResult r=ScaleValueToPercent(value,denominator);
    if(r.status!=PercentageScaleValue)
        DivideFault(Providers(v),0x004cde60u,InfoInitSignedDivideOverflow);
    return r.value;
}
static int32_t AnyLegionWithSoldiers(void *v)
{
    /* Native BCBA9A points to +42 of record1; end BCD62A excludes record50. */
    const NativeLegionRecord *r=Providers(v)->initializer->ui->formations;
    return NativeRecord90HasReady004b7590(
        (const uint8_t *)&r[1],NativeLegionCount);
}
static void HouseWorstDesirability(void *v)
{ InfoHouseFindWorstDesirability(Providers(v)->houseWorst); }
static void HouseEvolveText(void *v,int32_t building)
{ HouseUpdateEvolveText(Providers(v)->houseEconomy,building); }

static int32_t PublishRoadResult(const BuildingInfoInitProviders *p,int32_t Result)
{
    /* All four whole C children update their result fields only on success;
     * native failure leaves the genuine shared DWORD outputs untouched. */
    if(Result) {
        *p->roadResultX=p->road->resultX;
        *p->roadResultY=p->road->resultY;
    }
    return Result;
}
static int32_t HasRoadAccess(void *v,int32_t x,int32_t y,int32_t size)
{
    const BuildingInfoInitProviders *p=Providers(v);
    return PublishRoadResult(p,MapHasRoadAccess(p->road,x,y,size));
}
static int32_t GranaryRoad(void *v,int32_t x,int32_t y)
{
    const BuildingInfoInitProviders *p=Providers(v);
    return PublishRoadResult(p,MapHasRoadAccessGranary(p->road,x,y));
}
static int32_t NearbyRoad(void *v,int32_t x,int32_t y)
{
    const BuildingInfoInitProviders *p=Providers(v);
    return PublishRoadResult(p,MapHasRoadAccessNearby(p->road,x,y));
}
static int32_t TempleRoad(void *v,int32_t x,int32_t y,int32_t orientation)
{
    const BuildingInfoInitProviders *p=Providers(v);
    return PublishRoadResult(p,MapHasRoadAccessTempleComplex(p->road,x,y,orientation));
}
static void WalkerMessage(void *v,int32_t walker)
{
    const BuildingInfoInitProviders *p=Providers(v);
    const WalkerPhraseStatus s=WalkerPhraseUpdate(p->phrase,walker);
    if(s!=WalkerPhraseValue)
        DivideFault(p,0x0053c100u,s==WalkerPhraseDivideByZero?
            InfoInitDivideByZero:InfoInitSignedDivideOverflow);
}
static void AdvisorButtons(void *v,uint32_t output[15])
{ InfoAdvisorButtons(Providers(v)->advisors,output); }
static void PyramidProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    PyramidBuildProgressReport(p->pyramidProgress,building,&p->reports->pyramid);
}
static void LocalSunTempleProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    (void)SunTempleProgress(p->complexProgress,building,p->reports->sunTemple);
}
static void LocalLibraryProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    (void)LibraryProgress(p->library,building,p->reports->library);
}
static void LocalAbuSimbelProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    (void)AbuSimbelProgress(p->initializer->ui->buildings,building,p->reports->abuSimbel);
}
static void LocalCaesareumProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    (void)CaesareumProgress(p->caesareum,building,p->reports->caesareum);
}
static void LocalLighthouseProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    (void)LighthouseProgress(p->lighthouse,building,p->reports->lighthouse);
}
static void LocalMausoleumProgress(void *v,int32_t building)
{
    const BuildingInfoInitProviders *p=Providers(v);
    (void)MausoleumProgress(p->complexProgress,building,p->reports->mausoleum);
}
#define TOMB_ADAPTER(name,index,child) \
static void name(void *v,int32_t building) \
{ const BuildingInfoInitProviders *p=Providers(v); \
  (void)child(p->royalTombs[index],building,p->reports->royalTomb); }
TOMB_ADAPTER(smallTombProgress,0,SmallRoyalTombProgress)
TOMB_ADAPTER(mediumTombProgress,1,MediumRoyalTombProgress)
TOMB_ADAPTER(largeTombProgress,2,LargeRoyalTombProgress)
TOMB_ADAPTER(grandTombProgress,3,GrandRoyalTombProgress)
#undef TOMB_ADAPTER

void BuildingInfoInitBindingsBind(BuildingInfoInitBindings *b,
    const BuildingInfoInitProviders *p)
{
    if(!b)return;
    if(p)b->providers=*p;else memset(&b->providers,0,sizeof(b->providers));
    const BuildingInfoLiveInitOperations o={
        b,ResetWarning,RebuildResources,PyramidFromComplex,BuildingMain,
        Percentage,AnyLegionWithSoldiers,HouseWorstDesirability,HouseEvolveText,
        HasRoadAccess,GranaryRoad,NearbyRoad,TempleRoad,WalkerMessage,AdvisorButtons,
        {PyramidProgress,LocalSunTempleProgress,LocalLibraryProgress,LocalAbuSimbelProgress,
         LocalCaesareumProgress,LocalLighthouseProgress,LocalMausoleumProgress,
         smallTombProgress,mediumTombProgress,largeTombProgress,grandTombProgress}
    };
    b->operations=o;
    if(b->providers.initializer)b->providers.initializer->operations=&b->operations;
}

static BuildingInfoInitResult Result(enum BuildingInfoInitSupport s,
    uint32_t entry,const char *field)
{ const BuildingInfoInitResult r={s,entry,field,0};return r; }
static int Same(const volatile void *a,const volatile void *b)
{ return a==b; }

#define NEED(x,entry) do { if(!(x))return Result(InfoInitMissingData,entry,#x); } while(0)
#define CONTEXT(x,entry) do { if(!(x))return Result(InfoInitMissingContext,entry,#x); } while(0)
#define ALIAS(a,b,entry) do { if(!Same(a,b))return Result(InfoInitStateMismatch,entry,#a " == " #b); } while(0)
#define DISTINCT(a,b,entry) do { if(Same(a,b))return Result(InfoInitStateMismatch,entry,#a " != " #b); } while(0)

static BuildingInfoInitResult PyramidReady(const PyramidSummaryContext *c,
    const BuildingInfoLiveContext *ui)
{
    CONTEXT(c,0x004f1310u);
    NEED(c->buildings,0x004f1310u);NEED(c->walkers,0x004f1310u);
    NEED(c->style,0x004f1310u);NEED(c->frontierCount,0x004f1310u);
    NEED(c->frontierParts,0x004f1310u);NEED(c->partCounts,0x004f1310u);
    NEED(c->mastabaPartCounts,0x004f1310u);NEED(c->layerCounts,0x004f1310u);
    NEED(c->bentLayerCounts,0x004f1310u);NEED(c->mastabaLayerCounts,0x004f1310u);
    NEED(c->bentCasingTotals,0x004f1310u);NEED(c->blockTotals,0x004f1310u);
    NEED(c->steppedBlockTotals,0x004f1310u);NEED(c->bentBlockTotals,0x004f1310u);
    NEED(c->mastabaBlockTotals,0x004f1310u);NEED(c->prepTotals,0x004f1310u);
    NEED(c->mastabaPrepTotals,0x004f1310u);NEED(c->pyramidLayout,0x004f1310u);
    NEED(c->mastabaLayout,0x004f1310u);NEED(c->bentHalfLayerBytes,0x004f1310u);
    ALIAS(c->buildings,ui->buildings,0x004f1310u);ALIAS(c->walkers,ui->walkers,0x004f1310u);
    return Result(InfoInitReady,0,NULL);
}
static BuildingInfoInitResult ComplexReady(const ComplexProgressContext *c,
    const BuildingInfoLiveContext *ui)
{
    CONTEXT(c,0x004df040u);NEED(c->buildings,0x004df040u);NEED(c->walkers,0x004df040u);
    NEED(c->mausoleumParts,0x004df040u);NEED(c->sunTempleParts,0x00542ad0u);
    NEED(c->referenceIds,0x00542ad0u);
    if(c->referenceWalkerIds!=NULL) {
        for(int32_t i=0;i<13;++i)NEED(c->referenceWalkerIds[i],0x00542ad0u);
    } else {
        NEED(c->referenceTargets,0x00542ad0u);
        for(int32_t i=0;i<13;++i)NEED(c->referenceTargets[i],0x00542ad0u);
    }
    ALIAS(c->buildings,ui->buildings,0x004df040u);ALIAS(c->walkers,ui->walkers,0x004df040u);
    return Result(InfoInitReady,0,NULL);
}
static BuildingInfoInitResult BaseReady(const BaseMonumentProgress *c,
    const BuildingInfoLiveContext *ui,uint32_t entry)
{
    CONTEXT(c,entry);NEED(c->buildings,entry);NEED(c->walkers,entry);
    ALIAS(c->buildings,ui->buildings,entry);ALIAS(c->walkers,ui->walkers,entry);
    return Result(InfoInitReady,0,NULL);
}

static BuildingInfoInitResult ResourcesReady(
    const BuildingInfoInitProviders *p,const BuildingInfoLiveContext *ui)
{
    CONTEXT(p->resources,0x005596d0u);
    const ResourceAvailabilityContext *r=p->resources;
    CONTEXT(r->supply,0x005596d0u);NEED(r->supply->cities,0x005596d0u);
    NEED(r->supply->routeLimits,0x005596d0u);NEED(r->supply->allowedBuildings,0x005596d0u);
    NEED(r->supply->players,0x005596d0u);NEED(r->supply->currentPlayer,0x005596d0u);
    NEED(r->events,0x005596d0u);NEED(r->eventCount,0x005596d0u);
    NEED(r->resourceCount,0x005596d0u);NEED(r->resources,0x005596d0u);
    NEED(r->foodCount,0x005596d0u);NEED(r->foods,0x005596d0u);
    ALIAS(r->resourceCount,ui->resourceCount,0x005596d0u);
    ALIAS(r->resources,ui->resources,0x005596d0u);
    ALIAS(r->foodCount,ui->foodCount,0x005596d0u);ALIAS(r->foods,ui->foods,0x005596d0u);
    return Result(InfoInitReady,0,NULL);
}

BuildingInfoInitResult BuildingInfoInitBindingsSupport(
    const BuildingInfoInitBindings *b)
{
    CONTEXT(b,0x004f7e50u);
    const BuildingInfoInitProviders *p=&b->providers;
    BuildingInfoLiveInitContext *c=p->initializer;
    CONTEXT(c,0x004f7e50u);CONTEXT(c->ui,0x004f7e50u);
    BuildingInfoLiveContext *ui=c->ui;
    NEED(ui->window,0x004f7e50u);NEED(ui->buildings,0x004f7e50u);
    NEED(ui->walkers,0x004f7e50u);NEED(ui->formations,0x004f7e50u);
    NEED(ui->foodCount,0x004f7e50u);NEED(ui->foods,0x004f7e50u);
    NEED(ui->resourceCount,0x004f7e50u);NEED(ui->resources,0x004f7e50u);
    NEED(ui->displayMode,0x004f7e50u);NEED(ui->focusPrimary,0x004f7e50u);
    NEED(ui->focusSecondary,0x004f7e50u);NEED(ui->focusBuilding,0x004f7e50u);
    NEED(ui->currentWindow,0x004f7e50u);NEED(ui->redrawRequested,0x004f7e50u);
    NEED(c->models,0x004f7e50u);NEED(c->editorActive,0x004f7e50u);
    NEED(c->pendingWarningCount,0x004f7e50u);NEED(c->cursorTileX,0x004f7e50u);
    NEED(c->cursorTileY,0x004f7e50u);NEED(c->gridStart,0x004f7e50u);
    NEED(c->buildingIds,0x004f7e50u);NEED(c->walkerIds,0x004f7e50u);
    NEED(c->rubbleTypes,0x004f7e50u);NEED(c->canals,0x004f7e50u);
    NEED(c->bitfields,0x004f7e50u);NEED(c->sprites,0x004f7e50u);
    NEED(c->terrain,0x004f7e50u);NEED(c->entryFlag,0x004f7e50u);
    NEED(c->exitFlag,0x004f7e50u);NEED(c->neighbours,0x004f7e50u);
    NEED(c->sentryRequest,0x004f7e50u);NEED(c->displayHeight,0x004f7e50u);
    NEED(c->mouseY,0x004f7e50u);NEED(c->panelPositionMode,0x004f7e50u);
    ALIAS(c->operations,&b->operations,0x004f7e50u);
    ALIAS(b->operations.userData,b,0x004f7e50u);
    if(!p->divideFault)return Result(InfoInitMissingFaultEndpoint,
        0x004cde60u,"providers.divide_fault (synchronous non-returning)");

    CONTEXT(p->warnings,0x004e2ab0u);NEED(p->warnings->warningState,0x004e2ab0u);
    NEED(p->warnings->warningPositions,0x004e2ab0u);NEED(p->warnings->warnings,0x004e2ab0u);
    const BuildingInfoInitResult resourceStatus=ResourcesReady(p,ui);
    if(resourceStatus.support!=InfoInitReady)return resourceStatus;
    const ResourceAvailabilityContext *r=p->resources;

    CONTEXT(p->pyramidSelection,0x004f5d90u);
    const InfoPyramidSelectionContext *selection=p->pyramidSelection;
    CONTEXT(selection->surface,0x004f5d90u);
    const MapSurfaceContext *s=selection->surface;
    NEED(selection->partCounts,0x004f5d90u);NEED(selection->mastabaPartCounts,0x004f5d90u);
    NEED(s->map,0x004f5d90u);NEED(s->map->terrain,0x004f5d90u);
    NEED(s->geometry,0x004f5d90u);NEED(s->pyramidPlacement,0x004f5d90u);
    NEED(s->pyramidStyle,0x004f5d90u);NEED(s->pyramidComplexOffsets,0x004f5d90u);
    NEED(s->buildings,0x004f5d90u);NEED(s->buildingIds,0x004f5d90u);
    NEED(s->previewCount,0x004f5d90u); /* Whole ED360 loads it even in mode6. */
    ALIAS(s->buildings,ui->buildings,0x004f5d90u);ALIAS(s->buildingIds,c->buildingIds,0x004f5d90u);
    ALIAS(s->map->terrain,c->terrain,0x004f5d90u);
    if(s->map->origin!=*c->gridStart)return Result(InfoInitStateMismatch,
        0x004f5d90u,"pyramid surface map origin == initializer grid_start");

    CONTEXT(p->road,0x00480180u);NEED(p->road->terrain,0x00480180u);
    NEED(p->road->buildingIds,0x00480180u);NEED(p->road->buildings,0x00480180u);
    NEED(p->road->regions,0x00480180u);NEED(p->road->players,0x00480180u);
    NEED(p->road->ringOffsets,0x00480180u);NEED(p->road->ringXy,0x00480180u);
    NEED(p->roadResultX,0x00480180u);NEED(p->roadResultY,0x00480180u);
    ALIAS(p->road->terrain,c->terrain,0x00480180u);
    ALIAS(p->road->buildingIds,c->buildingIds,0x00480180u);
    ALIAS(p->road->buildings,ui->buildings,0x00480180u);
    if(p->road->gridStart!=*c->gridStart)return Result(InfoInitStateMismatch,
        0x00480180u,"road grid_start == initializer grid_start");

    CONTEXT(p->houseWorst,0x0050f0f0u);
    const InfoWorstDesirabilityContext *w=p->houseWorst;
    NEED(w->models,0x0050f0f0u);NEED(w->buildingIds,0x0050f0f0u);
    NEED(w->mapWidth,0x0050f0f0u);NEED(w->mapHeight,0x0050f0f0u);
    NEED(w->gridOrigin,0x0050f0f0u);NEED(w->distanceX,0x0050f0f0u);
    NEED(w->distanceY,0x0050f0f0u);
    ALIAS(w->ui,ui,0x0050f0f0u);ALIAS(w->models,c->models,0x0050f0f0u);
    ALIAS(w->buildingIds,c->buildingIds,0x0050f0f0u);ALIAS(w->gridOrigin,c->gridStart,0x0050f0f0u);
    ALIAS(w->worstDesirabilityBuilding,&ui->window->worstDesirabilityBuilding,0x0050f0f0u);
    ALIAS(w->worstDesirabilityScore,&ui->window->worstDesirabilityScore,0x0050f0f0u);
    CONTEXT(p->houseEconomy,0x00454190u);
    const HouseEconomyContext *h=p->houseEconomy;
    NEED(h->buildings,0x00454190u);NEED(h->models,0x00454190u);
    NEED(h->players,0x00454190u);NEED(h->currentPlayer,0x00454190u);
    NEED(h->foodCount,0x00454190u);NEED(h->foods,0x00454190u);
    ALIAS(h->buildings,ui->buildings,0x00454190u);
    ALIAS(h->foodCount,ui->foodCount,0x00454190u);ALIAS(h->foods,ui->foods,0x00454190u);
    ALIAS(h->negativeInfluence,&ui->window->worstDesirabilityBuilding,0x00454190u);
    ALIAS(h->currentPlayer,r->supply->currentPlayer,0x00454190u);

    CONTEXT(p->phrase,0x0053c100u);
    const WalkerPhraseContext *f=p->phrase;
    NEED(f->walkers,0x0053c100u);NEED(f->buildings,0x0053c100u);
    NEED(f->players,0x0053c100u);NEED(f->currentPlayer,0x0053c100u);
    NEED(f->models,0x0053c100u);NEED(f->storages,0x0053c100u);
    NEED(f->traders,0x0053c100u);NEED(f->resources,0x0053c100u);
    NEED(f->routeLimits,0x0053c100u);NEED(f->routeTraded,0x0053c100u);
    NEED(f->exportKeep,0x0053c100u);NEED(f->events,0x0053c100u);
    NEED(f->eventCount,0x0053c100u);NEED(f->invasionSearchFlag,0x0053c100u);
    NEED(f->currentEventIndex,0x0053c100u);NEED(f->calendar,0x0053c100u);
    NEED(f->calendar->scenarioStartYear,0x0053c100u);
    NEED(f->calendar->currentYear,0x0053c100u);NEED(f->calendar->currentMonth,0x0053c100u);
    NEED(f->occupancy,0x0053c100u);NEED(f->occupancy->offsets,0x0053c100u);
    NEED(f->occupancy->terrain,0x0053c100u);NEED(f->occupancy->objects,0x0053c100u);
    NEED(f->processingMode,0x0053c100u);NEED(f->nativeBcb9b4,0x0053c100u);
    NEED(f->randomSecond7,0x0053c100u);NEED(f->nativeD38374,0x0053c100u);
    NEED(f->nativeD386dc,0x0053c100u);NEED(f->weights,0x0053c100u);
    ALIAS(f->walkers,ui->walkers,0x0053c100u);ALIAS(f->buildings,ui->buildings,0x0053c100u);
    ALIAS(f->models,c->models,0x0053c100u);ALIAS(f->storages,ui->storage,0x0053c100u);
    ALIAS(f->currentPlayer,h->currentPlayer,0x0053c100u);
    ALIAS(f->events,r->events,0x0053c100u);ALIAS(f->eventCount,r->eventCount,0x0053c100u);
    ALIAS(f->sharedResult,&ui->window->walkerPhrase,0x0053c100u);
    ALIAS(f->distanceX,w->distanceX,0x0053c100u);ALIAS(f->distanceY,w->distanceY,0x0053c100u);
    DISTINCT(w->distanceX,w->distanceY,0x0050f0f0u);
    DISTINCT(p->roadResultX,p->roadResultY,0x00480180u);
    DISTINCT(p->roadResultX,w->distanceX,0x00480180u);
    DISTINCT(p->roadResultX,w->distanceY,0x00480180u);
    DISTINCT(p->roadResultY,w->distanceX,0x00480180u);
    DISTINCT(p->roadResultY,w->distanceY,0x00480180u);
    ALIAS(f->occupancy->terrain,c->terrain,0x0053c100u);
    if(f->occupancy->gridOrigin!=(uint32_t)*c->gridStart)
        return Result(InfoInitStateMismatch,0x0053c100u,
            "phrase occupancy grid_origin == initializer grid_start");

    CONTEXT(p->reports,0x004f1310u);
    BuildingInfoInitResult status=PyramidReady(p->pyramidProgress,ui);
    if(status.support!=InfoInitReady)return status;
    status=ComplexReady(p->complexProgress,ui);
    if(status.support!=InfoInitReady)return status;
    status=BaseReady(p->library,ui,0x0040d940u);if(status.support!=InfoInitReady)return status;
    status=BaseReady(p->caesareum,ui,0x00417050u);if(status.support!=InfoInitReady)return status;
    status=BaseReady(p->lighthouse,ui,0x004e6710u);if(status.support!=InfoInitReady)return status;
    const uint32_t tombEntries[4]={0x00545740u,0x00558be0u,0x00555e80u,0x0054f470u};
    for(int32_t i=0;i<4;++i) {
        status=BaseReady(p->royalTombs[i],ui,tombEntries[i]);
        if(status.support!=InfoInitReady)return status;
    }
    ALIAS(p->pyramidProgress->style,s->pyramidStyle,0x004f1310u);
    ALIAS(p->pyramidProgress->partCounts,selection->partCounts,0x004f1310u);
    ALIAS(p->pyramidProgress->mastabaPartCounts,selection->mastabaPartCounts,0x004f1310u);

    CONTEXT(p->advisors,0x00515130u);
    const InfoAdvisorButtonsContext *a=p->advisors;
    NEED(a->models,0x00515130u);NEED(a->events,0x00515130u);
    NEED(a->eventCount,0x00515130u);NEED(a->resourceAdvisors,0x00515130u);
    CONTEXT(a->requirements,0x00515130u);
    MonumentBuildRequirements *q=a->requirements;
    NEED(q->definitions,0x00515130u);CONTEXT(q->demand,0x00515130u);
    NEED(q->demand->players,0x00515130u);NEED(q->demand->currentPlayer,0x00515130u);
    NEED(q->demand->plannedKinds,0x00515130u);
    ALIAS(a->ui,ui,0x00515130u);ALIAS(a->models,c->models,0x00515130u);
    ALIAS(a->events,r->events,0x00515130u);ALIAS(a->eventCount,r->eventCount,0x00515130u);
    ALIAS(q->demand->complex,p->complexProgress,0x00515130u);
    ALIAS(q->demand->pyramid,p->pyramidProgress,0x00515130u);
    ALIAS(q->demand->players,r->supply->players,0x00515130u);
    ALIAS(q->demand->currentPlayer,h->currentPlayer,0x00515130u);
    ALIAS(q->library,p->library,0x00515130u);
    ALIAS(q->caesareum,p->caesareum,0x00515130u);
    ALIAS(q->lighthouse,p->lighthouse,0x00515130u);
    status=BaseReady(q->library,ui,0x00515130u);if(status.support!=InfoInitReady)return status;
    status=BaseReady(q->caesareum,ui,0x00515130u);if(status.support!=InfoInitReady)return status;
    status=BaseReady(q->lighthouse,ui,0x00515130u);if(status.support!=InfoInitReady)return status;
    status=BaseReady(q->royalTombs,ui,0x00515130u);if(status.support!=InfoInitReady)return status;
    return Result(InfoInitReady,0,NULL);
}

BuildingInfoInitResult BuildingInfoInitBindingsInitialize(
    const BuildingInfoInitBindings *b)
{
    BuildingInfoInitResult r=BuildingInfoInitBindingsSupport(b);
    if(r.support==InfoInitReady)
        r.opened=BuildingInfoLiveInitialize(b->providers.initializer);
    return r;
}

BuildingInfoInitResult BuildingInfoInitBindingsEmptyTerrainSupport(
    const BuildingInfoInitBindings *b,const BuildingInfoEmptyTerrainInitDomain *domain)
{
    CONTEXT(b,0x004f7e50u);
    const BuildingInfoInitProviders *p=&b->providers;
    const BuildingInfoLiveInitContext *c=p->initializer;
    CONTEXT(c,0x004f7e50u);CONTEXT(c->ui,0x004f7e50u);
    NEED(c->editorActive,0x004f7e50u);NEED(c->pendingWarningCount,0x004f7e50u);
    if(*c->editorActive==1)
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: editor arm");
    if(*c->pendingWarningCount>0)
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: warning/reset arm");
    const BuildingInfoLiveContext *ui=c->ui;
    NEED(ui->window,0x004f7e50u);NEED(ui->buildings,0x004f7e50u);
    NEED(ui->focusPrimary,0x004f7e50u);NEED(ui->focusSecondary,0x004f7e50u);
    NEED(ui->focusBuilding,0x004f7e50u);NEED(ui->currentWindow,0x004f7e50u);
    NEED(ui->redrawRequested,0x004f7e50u);
    NEED(c->cursorTileX,0x004f7e50u);NEED(c->cursorTileY,0x004f7e50u);
    NEED(c->gridStart,0x004f7e50u);NEED(c->buildingIds,0x004f7e50u);
    NEED(c->walkerIds,0x004f7e50u);NEED(c->neighbours,0x004f7e50u);
    NEED(c->rubbleTypes,0x004f7e50u);NEED(c->canals,0x004f7e50u);
    NEED(c->terrain,0x004f7e50u);NEED(c->sprites,0x004f7e50u);
    NEED(c->bitfields,0x004f7e50u);NEED(c->entryFlag,0x004f7e50u);NEED(c->exitFlag,0x004f7e50u);
    NEED(c->displayHeight,0x004f7e50u);NEED(c->mouseY,0x004f7e50u);
    NEED(c->panelPositionMode,0x004f7e50u);
    ALIAS(c->operations,&b->operations,0x004f7e50u);ALIAS(b->operations.userData,b,0x004f7e50u);
    if(b->operations.rebuildResources!=RebuildResources)
        return Result(InfoInitStateMismatch,0x005596d0u,"genuine resources adapter");

    CONTEXT(domain,0x004f7e50u);CONTEXT(domain->map,0x004f7e50u);
    CONTEXT(domain->geometry,0x004f7e50u);
    const MapTerrainView *map=domain->map;
    const MapGridGeometry *g=domain->geometry;
    ALIAS(map->terrain,c->terrain,0x004f7e50u);
    if(map->origin!=*c->gridStart || map->width!=g->width || map->height!=g->height)
        return Result(InfoInitStateMismatch,0x004f7e50u,"empty terrain: actual map origin/dimensions");
    if(map->width<=0||map->width>MapGridWidth ||
        map->height<=0||map->height>MapGridWidth ||
        g->diamondXMin<0||g->diamondYMin<0 ||
        g->diamondXMax>=MapGridWidth||g->diamondYMax>=MapGridWidth ||
        g->diamondXMin>g->diamondXMax||g->diamondYMin>g->diamondYMax ||
        g->diamondXCenter<0||g->diamondXCenter>=MapGridWidth ||
        g->diamondYCenter<0||g->diamondYCenter>=MapGridWidth)
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: allocated map geometry");
    const int32_t x=*c->cursorTileX,y=*c->cursorTileY;
    if(x<0||y<0||x>=map->width||y>=map->height)
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: actual cursor rectangle");
    /* Accepted arithmetic cannot wrap32: every resulting index lies in the
     * real51984-cell backing. Bounds use actual physical grid coordinates. */
    const int64_t grid=(int64_t)*c->gridStart+x+(int64_t)y*MapGridWidth;
    if(grid<0||grid>=MapGridWidth*MapGridWidth)
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: actual cursor grid index");
    const int32_t index=(int32_t)grid;
    if(!MapGridIsInside(g,index%MapGridWidth,index/MapGridWidth))
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: actual cursor diamond");
    if(c->buildingIds[index]!=0 || ui->buildings[0].buildingType!=BuildingNone)
        return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: grid building0 / record0 sentinel");
    for(int32_t i=0;i<9;++i) {
        const int64_t neighbour=grid+c->neighbours[i];
        if(neighbour<0||neighbour>=MapGridWidth*MapGridWidth)
            return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: neighbour allocation index");
        if(c->walkerIds[(int32_t)neighbour]>0)
            return Result(InfoInitOutsideEmptyTerrainDomain,0x004f7e50u,"empty terrain: positive neighbour walker head");
    }
    /* With buildingID0 every terrainKind return is a terrain value or-1,
     * never the-2 building arm. The whole native classifier remains single.
     * Nine nonpositive heads skip all walker record/phrase reads; the whole
     * initializer clears seven slots, so military selection also stays mode1. */
    return ResourcesReady(p,ui);
}

BuildingInfoInitResult BuildingInfoInitBindingsInitializeEmptyTerrain(
    const BuildingInfoInitBindings *b,const BuildingInfoEmptyTerrainInitDomain *domain)
{
    BuildingInfoInitResult r=BuildingInfoInitBindingsEmptyTerrainSupport(b,domain);
    if(r.support==InfoInitReady)
        r.opened=BuildingInfoLiveInitialize(b->providers.initializer);
    return r;
}

#undef NEED
#undef CONTEXT
#undef ALIAS
#undef DISTINCT
