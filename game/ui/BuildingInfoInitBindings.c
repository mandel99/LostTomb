#include "core/NativeFunctionIds.h"
#include "ui/BuildingInfoInitBindings.h"
#include "building/BuildingTypeIds.h"
#include "core/PercentageScale.h"
#include "core/StaticObjects.h"
#include "map/TerrainQueries.h"
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "military/FormationRecord.h"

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
        DivideFault(Providers(v),FunctionScaleValueToPercent,InfoInitSignedDivideOverflow);
    return r.value;
}
static int32_t AnyLegionWithSoldiers(void *v)
{
    /* Native BCBA9A points to +42 of record1; end BCD62A excludes record50. */
    const FormationRecord *r=Providers(v)->initializer->ui->formations;
    return NativeLegionHasRecruiting(
        &r[1],NativeLegionCount);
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
        *p->roadResultX=*p->road->resultX;
        *p->roadResultY=*p->road->resultY;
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
        DivideFault(p,FunctionWalkerPhraseUpdate,s==WalkerPhraseDivideByZero?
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
    CONTEXT(c,FunctionPyramidBuildProgressReport);
    NEED(c->buildings,FunctionPyramidBuildProgressReport);NEED(c->walkers,FunctionPyramidBuildProgressReport);
    NEED(c->style,FunctionPyramidBuildProgressReport);NEED(c->frontierCount,FunctionPyramidBuildProgressReport);
    NEED(c->frontierParts,FunctionPyramidBuildProgressReport);NEED(c->partCounts,FunctionPyramidBuildProgressReport);
    NEED(c->mastabaPartCounts,FunctionPyramidBuildProgressReport);NEED(c->layerCounts,FunctionPyramidBuildProgressReport);
    NEED(c->bentLayerCounts,FunctionPyramidBuildProgressReport);NEED(c->mastabaLayerCounts,FunctionPyramidBuildProgressReport);
    NEED(c->bentCasingTotals,FunctionPyramidBuildProgressReport);NEED(c->blockTotals,FunctionPyramidBuildProgressReport);
    NEED(c->steppedBlockTotals,FunctionPyramidBuildProgressReport);NEED(c->bentBlockTotals,FunctionPyramidBuildProgressReport);
    NEED(c->mastabaBlockTotals,FunctionPyramidBuildProgressReport);NEED(c->prepTotals,FunctionPyramidBuildProgressReport);
    NEED(c->mastabaPrepTotals,FunctionPyramidBuildProgressReport);NEED(c->pyramidLayout,FunctionPyramidBuildProgressReport);
    NEED(c->mastabaLayout,FunctionPyramidBuildProgressReport);NEED(c->bentHalfLayerBytes,FunctionPyramidBuildProgressReport);
    ALIAS(c->buildings,ui->buildings,FunctionPyramidBuildProgressReport);ALIAS(c->walkers,ui->walkers,FunctionPyramidBuildProgressReport);
    return Result(InfoInitReady,0,NULL);
}
static BuildingInfoInitResult ComplexReady(const ComplexProgressContext *c,
    const BuildingInfoLiveContext *ui)
{
    CONTEXT(c,FunctionMausoleumProgress);NEED(c->buildings,FunctionMausoleumProgress);NEED(c->walkers,FunctionMausoleumProgress);
    NEED(c->mausoleumParts,FunctionMausoleumProgress);NEED(c->sunTempleParts,FunctionSunTempleProgress);
    NEED(c->referenceIds,FunctionSunTempleProgress);
    if(c->referenceWalkerIds!=NULL) {
        for(int32_t i=0;i<13;++i)NEED(c->referenceWalkerIds[i],FunctionSunTempleProgress);
    } else {
        NEED(c->referenceTargets,FunctionSunTempleProgress);
        for(int32_t i=0;i<13;++i)NEED(c->referenceTargets[i],FunctionSunTempleProgress);
    }
    ALIAS(c->buildings,ui->buildings,FunctionMausoleumProgress);ALIAS(c->walkers,ui->walkers,FunctionMausoleumProgress);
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
    CONTEXT(p->resources,FunctionCityResourceDetermineAvailable);
    const ResourceAvailabilityContext *r=p->resources;
    CONTEXT(r->supply,FunctionCityResourceDetermineAvailable);NEED(r->supply->cities,FunctionCityResourceDetermineAvailable);
    NEED(r->supply->routeLimits,FunctionCityResourceDetermineAvailable);NEED(r->supply->allowedBuildings,FunctionCityResourceDetermineAvailable);
    NEED(r->supply->players,FunctionCityResourceDetermineAvailable);NEED(r->supply->currentPlayer,FunctionCityResourceDetermineAvailable);
    NEED(r->events,FunctionCityResourceDetermineAvailable);NEED(r->eventCount,FunctionCityResourceDetermineAvailable);
    NEED(r->resourceCount,FunctionCityResourceDetermineAvailable);NEED(r->resources,FunctionCityResourceDetermineAvailable);
    NEED(r->foodCount,FunctionCityResourceDetermineAvailable);NEED(r->foods,FunctionCityResourceDetermineAvailable);
    ALIAS(r->resourceCount,ui->resourceCount,FunctionCityResourceDetermineAvailable);
    ALIAS(r->resources,ui->resources,FunctionCityResourceDetermineAvailable);
    ALIAS(r->foodCount,ui->foodCount,FunctionCityResourceDetermineAvailable);ALIAS(r->foods,ui->foods,FunctionCityResourceDetermineAvailable);
    return Result(InfoInitReady,0,NULL);
}

BuildingInfoInitResult BuildingInfoInitBindingsSupport(
    const BuildingInfoInitBindings *b)
{
    CONTEXT(b,FunctionBuildingInfoLiveInitialize);
    const BuildingInfoInitProviders *p=&b->providers;
    BuildingInfoLiveInitContext *c=p->initializer;
    CONTEXT(c,FunctionBuildingInfoLiveInitialize);CONTEXT(c->ui,FunctionBuildingInfoLiveInitialize);
    BuildingInfoLiveContext *ui=c->ui;
    NEED(ui->window,FunctionBuildingInfoLiveInitialize);NEED(ui->buildings,FunctionBuildingInfoLiveInitialize);
    NEED(ui->walkers,FunctionBuildingInfoLiveInitialize);NEED(ui->formations,FunctionBuildingInfoLiveInitialize);
    NEED(ui->foodCount,FunctionBuildingInfoLiveInitialize);NEED(ui->foods,FunctionBuildingInfoLiveInitialize);
    NEED(ui->resourceCount,FunctionBuildingInfoLiveInitialize);NEED(ui->resources,FunctionBuildingInfoLiveInitialize);
    NEED(ui->displayMode,FunctionBuildingInfoLiveInitialize);NEED(ui->focusPrimary,FunctionBuildingInfoLiveInitialize);
    NEED(ui->focusSecondary,FunctionBuildingInfoLiveInitialize);NEED(ui->focusBuilding,FunctionBuildingInfoLiveInitialize);
    NEED(ui->currentWindow,FunctionBuildingInfoLiveInitialize);NEED(ui->redrawRequested,FunctionBuildingInfoLiveInitialize);
    NEED(c->models,FunctionBuildingInfoLiveInitialize);NEED(c->editorActive,FunctionBuildingInfoLiveInitialize);
    NEED(c->pendingWarningCount,FunctionBuildingInfoLiveInitialize);NEED(c->cursorTileX,FunctionBuildingInfoLiveInitialize);
    NEED(c->cursorTileY,FunctionBuildingInfoLiveInitialize);NEED(c->gridStart,FunctionBuildingInfoLiveInitialize);
    NEED(c->buildingIds,FunctionBuildingInfoLiveInitialize);NEED(c->walkerIds,FunctionBuildingInfoLiveInitialize);
    NEED(c->rubbleTypes,FunctionBuildingInfoLiveInitialize);NEED(c->canals,FunctionBuildingInfoLiveInitialize);
    NEED(c->bitfields,FunctionBuildingInfoLiveInitialize);NEED(c->sprites,FunctionBuildingInfoLiveInitialize);
    NEED(c->terrain,FunctionBuildingInfoLiveInitialize);NEED(c->entryFlag,FunctionBuildingInfoLiveInitialize);
    NEED(c->exitFlag,FunctionBuildingInfoLiveInitialize);NEED(c->neighbours,FunctionBuildingInfoLiveInitialize);
    NEED(c->sentryRequest,FunctionBuildingInfoLiveInitialize);NEED(c->displayHeight,FunctionBuildingInfoLiveInitialize);
    NEED(c->mouseY,FunctionBuildingInfoLiveInitialize);NEED(c->panelPositionMode,FunctionBuildingInfoLiveInitialize);
    ALIAS(c->operations,&b->operations,FunctionBuildingInfoLiveInitialize);
    ALIAS(b->operations.userData,b,FunctionBuildingInfoLiveInitialize);
    if(!p->divideFault)return Result(InfoInitMissingFaultEndpoint,
        FunctionScaleValueToPercent,"providers.divide_fault (synchronous non-returning)");

    CONTEXT(p->warnings,FunctionCityWarningClearAll);NEED(p->warnings->warningState,FunctionCityWarningClearAll);
    NEED(p->warnings->warningPositions,FunctionCityWarningClearAll);NEED(p->warnings->warnings,FunctionCityWarningClearAll);
    const BuildingInfoInitResult resourceStatus=ResourcesReady(p,ui);
    if(resourceStatus.support!=InfoInitReady)return resourceStatus;
    const ResourceAvailabilityContext *r=p->resources;

    CONTEXT(p->pyramidSelection,FunctionInfoPyramidFromComplex);
    const InfoPyramidSelectionContext *selection=p->pyramidSelection;
    CONTEXT(selection->surface,FunctionInfoPyramidFromComplex);
    const MapSurfaceContext *s=selection->surface;
    NEED(selection->partCounts,FunctionInfoPyramidFromComplex);NEED(selection->mastabaPartCounts,FunctionInfoPyramidFromComplex);
    NEED(s->map,FunctionInfoPyramidFromComplex);NEED(s->map->terrain,FunctionInfoPyramidFromComplex);
    NEED(s->geometry,FunctionInfoPyramidFromComplex);NEED(s->pyramidPlacement,FunctionInfoPyramidFromComplex);
    NEED(s->pyramidStyle,FunctionInfoPyramidFromComplex);NEED(s->pyramidComplexOffsets,FunctionInfoPyramidFromComplex);
    NEED(s->buildings,FunctionInfoPyramidFromComplex);NEED(s->buildingIds,FunctionInfoPyramidFromComplex);
    NEED(s->previewCount,FunctionInfoPyramidFromComplex); /* Whole ED360 loads it even in mode6. */
    ALIAS(s->buildings,ui->buildings,FunctionInfoPyramidFromComplex);ALIAS(s->buildingIds,c->buildingIds,FunctionInfoPyramidFromComplex);
    ALIAS(s->map->terrain,c->terrain,FunctionInfoPyramidFromComplex);
    if(s->map->origin!=*c->gridStart)return Result(InfoInitStateMismatch,
        FunctionInfoPyramidFromComplex,"pyramid surface map origin == initializer grid_start");

    CONTEXT(p->road,FunctionMapHasRoadAccess);NEED(p->road->terrain,FunctionMapHasRoadAccess);
    NEED(p->road->buildingIds,FunctionMapHasRoadAccess);NEED(p->road->buildings,FunctionMapHasRoadAccess);
    NEED(p->road->regions,FunctionMapHasRoadAccess);NEED(p->road->players,FunctionMapHasRoadAccess);
    NEED(p->road->ringOffsets,FunctionMapHasRoadAccess);NEED(p->road->ringXy,FunctionMapHasRoadAccess);
    NEED(p->roadResultX,FunctionMapHasRoadAccess);NEED(p->roadResultY,FunctionMapHasRoadAccess);
    ALIAS(p->road->terrain,c->terrain,FunctionMapHasRoadAccess);
    ALIAS(p->road->buildingIds,c->buildingIds,FunctionMapHasRoadAccess);
    ALIAS(p->road->buildings,ui->buildings,FunctionMapHasRoadAccess);
    if(p->road->gridStart!=*c->gridStart)return Result(InfoInitStateMismatch,
        FunctionMapHasRoadAccess,"road grid_start == initializer grid_start");

    CONTEXT(p->houseWorst,FunctionInfoHouseFindWorstDesirability);
    const InfoWorstDesirabilityContext *w=p->houseWorst;
    NEED(w->models,FunctionInfoHouseFindWorstDesirability);NEED(w->buildingIds,FunctionInfoHouseFindWorstDesirability);
    NEED(w->mapWidth,FunctionInfoHouseFindWorstDesirability);NEED(w->mapHeight,FunctionInfoHouseFindWorstDesirability);
    NEED(w->gridOrigin,FunctionInfoHouseFindWorstDesirability);NEED(w->distanceX,FunctionInfoHouseFindWorstDesirability);
    NEED(w->distanceY,FunctionInfoHouseFindWorstDesirability);
    ALIAS(w->ui,ui,FunctionInfoHouseFindWorstDesirability);ALIAS(w->models,c->models,FunctionInfoHouseFindWorstDesirability);
    ALIAS(w->buildingIds,c->buildingIds,FunctionInfoHouseFindWorstDesirability);ALIAS(w->gridOrigin,c->gridStart,FunctionInfoHouseFindWorstDesirability);
    ALIAS(w->worstDesirabilityBuilding,&ui->window->worstDesirabilityBuilding,FunctionInfoHouseFindWorstDesirability);
    ALIAS(w->worstDesirabilityScore,&ui->window->worstDesirabilityScore,FunctionInfoHouseFindWorstDesirability);
    CONTEXT(p->houseEconomy,FunctionHouseUpdateEvolveText);
    const HouseEconomyContext *h=p->houseEconomy;
    NEED(h->buildings,FunctionHouseUpdateEvolveText);NEED(h->models,FunctionHouseUpdateEvolveText);
    NEED(h->players,FunctionHouseUpdateEvolveText);NEED(h->currentPlayer,FunctionHouseUpdateEvolveText);
    NEED(h->foodCount,FunctionHouseUpdateEvolveText);NEED(h->foods,FunctionHouseUpdateEvolveText);
    ALIAS(h->buildings,ui->buildings,FunctionHouseUpdateEvolveText);
    ALIAS(h->foodCount,ui->foodCount,FunctionHouseUpdateEvolveText);ALIAS(h->foods,ui->foods,FunctionHouseUpdateEvolveText);
    ALIAS(h->negativeInfluence,&ui->window->worstDesirabilityBuilding,FunctionHouseUpdateEvolveText);
    ALIAS(h->currentPlayer,r->supply->currentPlayer,FunctionHouseUpdateEvolveText);

    CONTEXT(p->phrase,FunctionWalkerPhraseUpdate);
    const WalkerPhraseContext *f=p->phrase;
    NEED(f->walkers,FunctionWalkerPhraseUpdate);NEED(f->buildings,FunctionWalkerPhraseUpdate);
    NEED(f->players,FunctionWalkerPhraseUpdate);NEED(f->currentPlayer,FunctionWalkerPhraseUpdate);
    NEED(f->models,FunctionWalkerPhraseUpdate);NEED(f->storages,FunctionWalkerPhraseUpdate);
    NEED(f->traders,FunctionWalkerPhraseUpdate);NEED(f->resources,FunctionWalkerPhraseUpdate);
    NEED(f->routeLimits,FunctionWalkerPhraseUpdate);NEED(f->routeTraded,FunctionWalkerPhraseUpdate);
    NEED(f->exportKeep,FunctionWalkerPhraseUpdate);NEED(f->events,FunctionWalkerPhraseUpdate);
    NEED(f->eventCount,FunctionWalkerPhraseUpdate);NEED(f->invasionSearchFlag,FunctionWalkerPhraseUpdate);
    NEED(f->currentEventIndex,FunctionWalkerPhraseUpdate);NEED(f->calendar,FunctionWalkerPhraseUpdate);
    NEED(f->calendar->scenarioStartYear,FunctionWalkerPhraseUpdate);
    NEED(f->calendar->currentYear,FunctionWalkerPhraseUpdate);NEED(f->calendar->currentMonth,FunctionWalkerPhraseUpdate);
    NEED(f->occupancy,FunctionWalkerPhraseUpdate);NEED(f->occupancy->offsets,FunctionWalkerPhraseUpdate);
    NEED(f->occupancy->terrain,FunctionWalkerPhraseUpdate);NEED(f->occupancy->objects,FunctionWalkerPhraseUpdate);
    NEED(f->processingMode,FunctionWalkerPhraseUpdate);NEED(f->legionCount,FunctionWalkerPhraseUpdate);
    NEED(f->randomSecond7,FunctionWalkerPhraseUpdate);NEED(f->floodQuality,FunctionWalkerPhraseUpdate);
    NEED(f->hasFloodplain,FunctionWalkerPhraseUpdate);NEED(f->weights,FunctionWalkerPhraseUpdate);
    ALIAS(f->walkers,ui->walkers,FunctionWalkerPhraseUpdate);ALIAS(f->buildings,ui->buildings,FunctionWalkerPhraseUpdate);
    ALIAS(f->models,c->models,FunctionWalkerPhraseUpdate);ALIAS(f->storages,ui->storage,FunctionWalkerPhraseUpdate);
    ALIAS(f->currentPlayer,h->currentPlayer,FunctionWalkerPhraseUpdate);
    ALIAS(f->events,r->events,FunctionWalkerPhraseUpdate);ALIAS(f->eventCount,r->eventCount,FunctionWalkerPhraseUpdate);
    ALIAS(f->sharedResult,&ui->window->walkerPhrase,FunctionWalkerPhraseUpdate);
    ALIAS(f->distanceX,w->distanceX,FunctionWalkerPhraseUpdate);ALIAS(f->distanceY,w->distanceY,FunctionWalkerPhraseUpdate);
    DISTINCT(w->distanceX,w->distanceY,FunctionInfoHouseFindWorstDesirability);
    DISTINCT(p->roadResultX,p->roadResultY,FunctionMapHasRoadAccess);
    DISTINCT(p->roadResultX,w->distanceX,FunctionMapHasRoadAccess);
    DISTINCT(p->roadResultX,w->distanceY,FunctionMapHasRoadAccess);
    DISTINCT(p->roadResultY,w->distanceX,FunctionMapHasRoadAccess);
    DISTINCT(p->roadResultY,w->distanceY,FunctionMapHasRoadAccess);
    ALIAS(f->occupancy->terrain,c->terrain,FunctionWalkerPhraseUpdate);
    if(f->occupancy->gridOrigin!=(uint32_t)*c->gridStart)
        return Result(InfoInitStateMismatch,FunctionWalkerPhraseUpdate,
            "phrase occupancy grid_origin == initializer grid_start");

    CONTEXT(p->reports,FunctionPyramidBuildProgressReport);
    BuildingInfoInitResult status=PyramidReady(p->pyramidProgress,ui);
    if(status.support!=InfoInitReady)return status;
    status=ComplexReady(p->complexProgress,ui);
    if(status.support!=InfoInitReady)return status;
    status=BaseReady(p->library,ui,FunctionLibraryProgress);if(status.support!=InfoInitReady)return status;
    status=BaseReady(p->caesareum,ui,FunctionCaesareumProgress);if(status.support!=InfoInitReady)return status;
    status=BaseReady(p->lighthouse,ui,FunctionLighthouseProgress);if(status.support!=InfoInitReady)return status;
    const uint32_t tombEntries[4]={FunctionSmallRoyalTombProgress,FunctionMediumRoyalTombProgress,FunctionLargeRoyalTombProgress,FunctionGrandRoyalTombProgress};
    for(int32_t i=0;i<4;++i) {
        status=BaseReady(p->royalTombs[i],ui,tombEntries[i]);
        if(status.support!=InfoInitReady)return status;
    }
    ALIAS(p->pyramidProgress->style,s->pyramidStyle,FunctionPyramidBuildProgressReport);
    ALIAS(p->pyramidProgress->partCounts,selection->partCounts,FunctionPyramidBuildProgressReport);
    ALIAS(p->pyramidProgress->mastabaPartCounts,selection->mastabaPartCounts,FunctionPyramidBuildProgressReport);

    CONTEXT(p->advisors,FunctionInfoAdvisorButtons);
    const InfoAdvisorButtonsContext *a=p->advisors;
    NEED(a->models,FunctionInfoAdvisorButtons);NEED(a->events,FunctionInfoAdvisorButtons);
    NEED(a->eventCount,FunctionInfoAdvisorButtons);NEED(a->resourceAdvisors,FunctionInfoAdvisorButtons);
    CONTEXT(a->requirements,FunctionInfoAdvisorButtons);
    MonumentBuildRequirements *q=a->requirements;
    NEED(q->definitions,FunctionInfoAdvisorButtons);CONTEXT(q->demand,FunctionInfoAdvisorButtons);
    NEED(q->demand->players,FunctionInfoAdvisorButtons);NEED(q->demand->currentPlayer,FunctionInfoAdvisorButtons);
    NEED(q->demand->plannedKinds,FunctionInfoAdvisorButtons);
    ALIAS(a->ui,ui,FunctionInfoAdvisorButtons);ALIAS(a->models,c->models,FunctionInfoAdvisorButtons);
    ALIAS(a->events,r->events,FunctionInfoAdvisorButtons);ALIAS(a->eventCount,r->eventCount,FunctionInfoAdvisorButtons);
    ALIAS(q->demand->complex,p->complexProgress,FunctionInfoAdvisorButtons);
    ALIAS(q->demand->pyramid,p->pyramidProgress,FunctionInfoAdvisorButtons);
    ALIAS(q->demand->players,r->supply->players,FunctionInfoAdvisorButtons);
    ALIAS(q->demand->currentPlayer,h->currentPlayer,FunctionInfoAdvisorButtons);
    ALIAS(q->library,p->library,FunctionInfoAdvisorButtons);
    ALIAS(q->caesareum,p->caesareum,FunctionInfoAdvisorButtons);
    ALIAS(q->lighthouse,p->lighthouse,FunctionInfoAdvisorButtons);
    status=BaseReady(q->library,ui,FunctionInfoAdvisorButtons);if(status.support!=InfoInitReady)return status;
    status=BaseReady(q->caesareum,ui,FunctionInfoAdvisorButtons);if(status.support!=InfoInitReady)return status;
    status=BaseReady(q->lighthouse,ui,FunctionInfoAdvisorButtons);if(status.support!=InfoInitReady)return status;
    status=BaseReady(q->royalTombs,ui,FunctionInfoAdvisorButtons);if(status.support!=InfoInitReady)return status;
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
    CONTEXT(b,FunctionBuildingInfoLiveInitialize);
    const BuildingInfoInitProviders *p=&b->providers;
    const BuildingInfoLiveInitContext *c=p->initializer;
    CONTEXT(c,FunctionBuildingInfoLiveInitialize);CONTEXT(c->ui,FunctionBuildingInfoLiveInitialize);
    NEED(c->editorActive,FunctionBuildingInfoLiveInitialize);NEED(c->pendingWarningCount,FunctionBuildingInfoLiveInitialize);
    if(*c->editorActive==1)
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: editor arm");
    if(*c->pendingWarningCount>0)
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: warning/reset arm");
    const BuildingInfoLiveContext *ui=c->ui;
    NEED(ui->window,FunctionBuildingInfoLiveInitialize);NEED(ui->buildings,FunctionBuildingInfoLiveInitialize);
    NEED(ui->focusPrimary,FunctionBuildingInfoLiveInitialize);NEED(ui->focusSecondary,FunctionBuildingInfoLiveInitialize);
    NEED(ui->focusBuilding,FunctionBuildingInfoLiveInitialize);NEED(ui->currentWindow,FunctionBuildingInfoLiveInitialize);
    NEED(ui->redrawRequested,FunctionBuildingInfoLiveInitialize);
    NEED(c->cursorTileX,FunctionBuildingInfoLiveInitialize);NEED(c->cursorTileY,FunctionBuildingInfoLiveInitialize);
    NEED(c->gridStart,FunctionBuildingInfoLiveInitialize);NEED(c->buildingIds,FunctionBuildingInfoLiveInitialize);
    NEED(c->walkerIds,FunctionBuildingInfoLiveInitialize);NEED(c->neighbours,FunctionBuildingInfoLiveInitialize);
    NEED(c->rubbleTypes,FunctionBuildingInfoLiveInitialize);NEED(c->canals,FunctionBuildingInfoLiveInitialize);
    NEED(c->terrain,FunctionBuildingInfoLiveInitialize);NEED(c->sprites,FunctionBuildingInfoLiveInitialize);
    NEED(c->bitfields,FunctionBuildingInfoLiveInitialize);NEED(c->entryFlag,FunctionBuildingInfoLiveInitialize);NEED(c->exitFlag,FunctionBuildingInfoLiveInitialize);
    NEED(c->displayHeight,FunctionBuildingInfoLiveInitialize);NEED(c->mouseY,FunctionBuildingInfoLiveInitialize);
    NEED(c->panelPositionMode,FunctionBuildingInfoLiveInitialize);
    ALIAS(c->operations,&b->operations,FunctionBuildingInfoLiveInitialize);ALIAS(b->operations.userData,b,FunctionBuildingInfoLiveInitialize);
    if(b->operations.rebuildResources!=RebuildResources)
        return Result(InfoInitStateMismatch,FunctionCityResourceDetermineAvailable,"genuine resources adapter");

    CONTEXT(domain,FunctionBuildingInfoLiveInitialize);CONTEXT(domain->map,FunctionBuildingInfoLiveInitialize);
    CONTEXT(domain->geometry,FunctionBuildingInfoLiveInitialize);
    const MapTerrainView *map=domain->map;
    const MapGridGeometry *g=domain->geometry;
    ALIAS(map->terrain,c->terrain,FunctionBuildingInfoLiveInitialize);
    if(map->origin!=*c->gridStart || map->width!=g->width || map->height!=g->height)
        return Result(InfoInitStateMismatch,FunctionBuildingInfoLiveInitialize,"empty terrain: actual map origin/dimensions");
    if(map->width<=0||map->width>MapGridWidth ||
        map->height<=0||map->height>MapGridWidth ||
        g->diamondXMin<0||g->diamondYMin<0 ||
        g->diamondXMax>=MapGridWidth||g->diamondYMax>=MapGridWidth ||
        g->diamondXMin>g->diamondXMax||g->diamondYMin>g->diamondYMax ||
        g->diamondXCenter<0||g->diamondXCenter>=MapGridWidth ||
        g->diamondYCenter<0||g->diamondYCenter>=MapGridWidth)
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: allocated map geometry");
    const int32_t x=*c->cursorTileX,y=*c->cursorTileY;
    if(x<0||y<0||x>=map->width||y>=map->height)
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: actual cursor rectangle");
    /* Accepted arithmetic cannot wrap32: every resulting index lies in the
     * real51984-cell backing. Bounds use actual physical grid coordinates. */
    const int64_t grid=(int64_t)*c->gridStart+x+(int64_t)y*MapGridWidth;
    if(grid<0||grid>=MapGridWidth*MapGridWidth)
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: actual cursor grid index");
    const int32_t index=(int32_t)grid;
    if(!MapGridIsInside(g,index%MapGridWidth,index/MapGridWidth))
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: actual cursor diamond");
    if(c->buildingIds[index]!=0 || ui->buildings[0].buildingType!=BuildingNone)
        return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: grid building0 / record0 sentinel");
    for(int32_t i=0;i<9;++i) {
        const int64_t neighbour=grid+c->neighbours[i];
        if(neighbour<0||neighbour>=MapGridWidth*MapGridWidth)
            return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: neighbour allocation index");
        if(c->walkerIds[(int32_t)neighbour]>0)
            return Result(InfoInitOutsideEmptyTerrainDomain,FunctionBuildingInfoLiveInitialize,"empty terrain: positive neighbour walker head");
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
