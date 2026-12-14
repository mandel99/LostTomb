#include "platform/WindowsBuildingInfo.h"

#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "platform/WindowsStartupHost.h"
#include "platform/WindowsSimulation.h"
#include "platform/WindowsCityConstruction.h"
#include "platform/WindowsCityMessages.h"
#include "scenario/MissionScene.h"
#include "scenario/SavedSceneNative.h"
#include "simulation/FloodBuild.h"
#include "monuments/BuildRequirements.h"
#include "ui/BuildingInfoInitSupport.h"
#include "ui/BuildingInfoActionsLive.h"
#include "commerce/LuxuryGoods.h"
#include "platform/WindowsEventText.h"
#include "ui/MonumentNames.h"

struct WindowsBuildingInfoWorld {
    CityWarningClearContext warnings;
    /* 0x005E44A8: the five warning positions {300, 30 + 25 * i};
       0x004E2AB0 rewrites the x of each. */
    CityWarningPositions warningPositions;
    InfoPyramidSelectionContext pyramidSelection;
    InfoWorstDesirabilityContext houseWorst;
    HouseEconomyContext houseEconomy;
    WalkerPhraseContext phrase;
    EventCalendarView calendar;
    InfoAdvisorButtonsContext advisors;
    InfoMonumentTextResources textResources; /* 0x00EADB30 */
    BuildingInfoInitReports reports; /* 0x00EADB38 */
    WindowsSimulationConstruction shared;
    InfoHouseTradeContext houseTrade;
    InfoHouseContentContext house;
    InfoMonumentsLiveContext monuments;
    WindowsStartupHost *host;
    const BuildingInfoLiveState *window; /* 0x00EADCB8 */
    MonumentNameContext names;           /* 0x00510DC0/0x00510F90 */
};

WindowsBuildingInfoWorld *WindowsBuildingInfoWorldCreate(void)
{
    WindowsBuildingInfoWorld *const w=calloc(1,sizeof *w);
    if(w==NULL) return NULL;
    for(int32_t i=0;i<5;++i) {
        w->warningPositions[i][0]=300;
        w->warningPositions[i][1]=30+25*i;
    }
    return w;
}

void WindowsBuildingInfoWorldDestroy(WindowsBuildingInfoWorld *w)
{
    free(w);
}

/* The original raises the IDIV fault of 0x004CDE60/0x0053C100 here. */
static _Noreturn void InfoDivideFault(void *data,uint32_t entry,
    enum BuildingInfoInitDivideFault kind)
{
    volatile int32_t zero=0,one=1;
    (void)data;(void)entry;(void)kind;
    one=one/zero;
    abort();
}

int32_t WindowsBuildingInfoWorldBind(WindowsBuildingInfoWorld *w,
    WindowsStartupHost *h,MissionScene *scene,
    WindowsSimulation *simulation,WindowsCityConstruction *construction,
    BuildingInfoLiveContext *ui,BuildingInfoInitProviders *p)
{
    if(w==NULL||h==NULL||scene==NULL||simulation==NULL||construction==NULL||ui==NULL||
       p==NULL||p->initializer==NULL||p->resources==NULL||ui->window==NULL) return 0;
    WindowsCityMessages *const messages=WindowsSimulationCityMessages(simulation);
    if(messages==NULL) return 0;
    const SavedSceneStorage *const saved=MissionSceneStorage(scene);
    const SavedSceneViews *const v=&saved->view;
    MapSurfaceContext *const surface=MissionSceneSurface(scene);
    MonumentBuildRequirements *const req=MissionSceneBuildMenuLive(scene)->monuments;
    FloodWorld *const flood=MissionSceneFloodWorld(scene);
    const BuildingInfoLiveInitContext *const init=p->initializer;
    if(surface==NULL||req==NULL||req->demand==NULL||flood==NULL) return 0;
    w->host=h;w->window=ui->window;
    WindowsSimulationBindConstruction(simulation,&w->shared);
    if(w->shared.events==NULL||w->shared.year==NULL) return 0;
    uint32_t *distanceX=NULL,*distanceY=NULL; /* 0x00D3B4FC/0x00D3B4F8 */
    WindowsCityConstructionDistanceCells(construction,&distanceX,&distanceY);
    if(distanceX==NULL||distanceY==NULL) return 0;

    w->warnings=(CityWarningClearContext){
        .screenWidth=h->graphics.screenWidth,                       /* 0x00E38DB0 */
        .warningState=(int32_t *)(void *)messages->warningState,      /* 0x00F53F34 */
        .warningPositions=&w->warningPositions,                     /* 0x005E44A8 */
        .warnings=&messages->warningSlots};                          /* 0x00E94E28 */
    w->pyramidSelection=(InfoPyramidSelectionContext){surface,
        (const uint32_t *)(const void *)req->demand->pyramid->partCounts,
        (const uint32_t *)(const void *)req->demand->pyramid->mastabaPartCounts};
    w->houseWorst=(InfoWorstDesirabilityContext){.ui=ui,.models=init->models,
        .buildingIds=init->buildingIds,.mapWidth=&surface->map->width,
        .mapHeight=&surface->map->height,.gridOrigin=init->gridStart,
        .worstDesirabilityBuilding=&ui->window->worstDesirabilityBuilding,
        .worstDesirabilityScore=&ui->window->worstDesirabilityScore,
        .distanceX=(int32_t *)(void *)distanceX,.distanceY=(int32_t *)(void *)distanceY};
    w->houseEconomy=(HouseEconomyContext){
        (HouseEconomyRecord *)(void *)v->buildings,h->houseModels,
        v->players,
        (const uint32_t *)(const void *)p->resources->supply->currentPlayer,
        ui->foodCount,ui->foods,
        (const uint32_t *)(const void *)&ui->window->worstDesirabilityBuilding}; /* EADCD4 */
    w->calendar=(EventCalendarView){w->shared.scenarioStartYear,
        w->shared.year,w->shared.month};
    w->phrase=(WalkerPhraseContext){
        .walkers=ui->walkers,.buildings=ui->buildings,
        .players=(WalkerPhrasePlayer *)(void *)v->players,
        .currentPlayer=w->houseEconomy.currentPlayer,.models=init->models,
        .storages=ui->storage,
        .traders=(const WalkerPhraseTrader *)(const void *)v->empireCities, /* 77DE00 */
        .resources=SavedSceneNativeAddress(saved,0x0077af00u,0x2260u),
        .routeLimits=SavedSceneNativeAddress(saved,0x0077646cu,
            20u*sizeof(EmpireTradeAmounts)),
        .routeTraded=SavedSceneNativeAddress(saved,0x0077592cu,
            20u*sizeof(EmpireTradeAmounts)),
        .exportKeep=MissionSceneExportKeep(scene),             /* 775810 */
        .events=(ScenarioEvent *)(uintptr_t)p->resources->events,.eventCount=(const int32_t *)(const void *)p->resources->eventCount,
        .invasionSearchFlag=w->shared.invasionSearchFlag,           /* 78A634 */
        .currentEventIndex=w->shared.currentEventIndex,             /* 5D9A40 */
        .calendar=&w->calendar,.occupancy=MissionSceneOccupancy(scene),
        .processingMode=(const uint32_t *)(const void *)&flood->state, /* D386D4 */
        .legionCount=SavedSceneNativeSymbol(saved,
            SceneNativeLegionCount,4),
        .randomSecond7=&h->gameRandomGenerator.values->random1_7Bit, /* D3B374 */
        /* D38374 and D386DC: the current flood quality and the floodplain flag. */
        .floodQuality=&flood->settings.quality,
        .hasFloodplain=&flood->hasFloodplain,
        .weights=MissionSceneInfoPhraseBank(scene)->weights,  /* F55BA4 */
        .sharedResult=(uint32_t *)(void *)&ui->window->walkerPhrase,    /* EADCDC */
        .distanceX=distanceX,.distanceY=distanceY};
    w->advisors=(InfoAdvisorButtonsContext){.ui=ui,.models=init->models,
        .requirements=req,.events=(ScenarioEvent *)(uintptr_t)p->resources->events,.eventCount=(const int32_t *)(const void *)p->resources->eventCount,
        .resourceAdvisors=SavedSceneNativeSymbol(saved,
            SceneNativeMonumentRequired,36u*4u)};                 /* 784DE8 */

    p->warnings=&w->warnings;
    p->pyramidSelection=&w->pyramidSelection;
    p->road=MissionSceneRoadAccess(scene);
    p->roadResultX=surface->areaX;p->roadResultY=surface->areaY;  /* D3B4E4/E0 */
    p->houseWorst=&w->houseWorst;p->houseEconomy=&w->houseEconomy;
    p->phrase=&w->phrase;p->advisors=&w->advisors;
    p->pyramidProgress=req->demand->pyramid;p->complexProgress=req->demand->complex;
    p->library=req->library;p->caesareum=req->caesareum;p->lighthouse=req->lighthouse;
    for(int32_t i=0;i<4;++i) p->royalTombs[i]=req->royalTombs; /* one receiver, 4 vtables */
    p->reports=&w->reports;
    p->divideFaultUserData=w;p->divideFault=InfoDivideFault;
    return 1;
}

/* 0x005F7E74 "or", 0x005E0400 "," and 0x005F7E78 ")". */
static const uint8_t houseListOr[]="or",houseComma[]=",",houseClose[]=")";

const InfoHouseContentContext *WindowsBuildingInfoWorldHouse(
    WindowsBuildingInfoWorld *w,WindowsStartupHost *h,
    MissionScene *scene,const InfoWalkerContentContext *walkers)
{
    if(w==NULL||h==NULL||scene==NULL||walkers==NULL) return NULL;
    const SavedSceneViews *const v=&MissionSceneStorage(scene)->view;
    const ResourceAvailabilityContext *const r=MissionSceneResourceAvailability(scene);
    if(r==NULL||r->supply==NULL||r->supply->currentPlayer==NULL) return NULL;
    /* Player records start at 0x00EA1870, 0x49D8 bytes each. */
    const uint8_t *const player=(const uint8_t *)(const void *)&v->players[*r->supply->currentPlayer];
    w->houseTrade=(InfoHouseTradeContext){.supply=r->supply,
        .cultures=(const InfoEmpireCulture *)(const void *)empireCultureTable,
        .luxuryIndustryCount=(const int32_t *)(const void *)
            &MissionSceneCounts(scene)->servicesTotal[19],   /* 0x0078D728 */
        .luxuryImportStatus=(const int16_t *)(const void *)(player+(0x00ea40bcu-0x00ea1870u))};
    w->house=(InfoHouseContentContext){.walkers=walkers,
        .houses=(const HouseEconomyRecord *)(const void *)v->buildings,
        .models=h->houseModels,.roads=MissionSceneAccessMap(scene),
        .trade=&w->houseTrade,.listOr=houseListOr,.comma=houseComma,
        .closeParenthesis=houseClose};
    return &w->house;
}

/* 0x004CC110 for the monument names. */
static void NamesSelect(void *data,int32_t group,int32_t index)
{
    WindowsBuildingInfoWorld *const w=data;
    TextSelect(&w->host->textSelection,group,index);
}

const InfoMonumentsLiveContext *WindowsBuildingInfoWorldMonuments(
    WindowsBuildingInfoWorld *w,MissionScene *scene,
    const StorageInfoDrawContext *drawing,const InfoServicesLiveContext *services,
    const InfoIndustryLiveContext *industry)
{
    if(w==NULL||scene==NULL||drawing==NULL||services==NULL||industry==NULL) return NULL;
    const SavedSceneViews *const v=&MissionSceneStorage(scene)->view;
    const MapSurfaceContext *const surface=MissionSceneSurface(scene);
    const FloodWorld *const flood=MissionSceneFloodWorld(scene);
    w->monuments=(InfoMonumentsLiveContext){.drawing=drawing,.services=services,
        .industry=industry,.currentPlayer=industry->currentPlayer,      /* EAAC28 */
        .roadAccess=MissionSceneRoadAccess(scene),
        .mapSweepCountdown=surface!=NULL?surface->sweepCountdown:NULL, /* 78D7B0 */
        .players=(const InfoMonumentPlayerRecord *)(const void *)v->players,
        .floodState=flood!=NULL?(const int32_t *)(const void *)&flood->state:NULL, /* D386D4 */
        .drawYAccum=drawing->text!=NULL&&drawing->text->drawing!=NULL?
            drawing->text->drawing->cursorY:NULL};                         /* E20774 */
    /* The report blocks EADB30..EADCB8 the info init fills, and the token rows
       0x005D2EC8 the pages expand through 0x00448370. */
    w->monuments.textResources=&w->textResources;
    w->monuments.pyramidReport=&w->reports.pyramid;
    w->monuments.sunTempleReport=w->reports.sunTemple;
    w->monuments.libraryReport=(const InfoLibraryReport *)(const void *)w->reports.library;
    w->monuments.caesareumReport=
        (const InfoScriptedMonumentReport *)(const void *)w->reports.caesareum;
    w->monuments.lighthouseReport=
        (const InfoScriptedMonumentReport *)(const void *)w->reports.lighthouse;
    w->monuments.abuSimbelReport=(const InfoAbuSimbelReport *)(const void *)w->reports.abuSimbel;
    w->monuments.mausoleumReport=(const InfoMausoleumReport *)(const void *)w->reports.mausoleum;
    w->monuments.tombReport=w->reports.royalTomb;
    const CityBuildingCounts *const counts=MissionSceneCounts(scene);
    if(counts!=NULL)
        w->monuments.buildingCountTotal=(const int32_t *)(const void *)counts->total; /* 705AF0 */
    if(surface!=NULL) w->monuments.tileBuildingIds=surface->buildingIds;          /* B4E6FC */
    /* The obelisk work spots 0x00586B08 (10) and 0x0058FE48 (18), 16 bytes each:
       one row seen as the assignment and as its type/count projection. */
    const SavedSceneStorage *const saved=MissionSceneStorage(scene);
    const MonumentSceneData *const spots=&saved->monumentData;
    w->monuments.smallObeliskSpots=(const MonumentWorkAssignment *)(const void *)spots->smallObelisk;
    w->monuments.largeObeliskSpots=(const MonumentWorkAssignment *)(const void *)spots->largeObelisk;
    w->monuments.smallObeliskCounts=(const ObeliskWorkSpot *)(const void *)spots->smallObelisk;
    w->monuments.largeObeliskCounts=(const ObeliskWorkSpot *)(const void *)spots->largeObelisk;
    /* The sphinx work spots (22 rows of 16 bytes) and the citizen routing grid
       0x00EE0C50 advanced by the grid start 0x00BCA2D8, as the native reads it. */
    w->monuments.sphinxAssignments=(const SphinxAssignment *)(const void *)spots->sphinx;
    w->monuments.sphinxPercentSpots=(const SphinxWorkSpot *)(const void *)spots->sphinx;
    w->monuments.sunTempleSpots=(const MonumentWorkAssignment *)(const void *)spots->sunTemple;
    w->monuments.librarySpots=(const MonumentWorkAssignment *)(const void *)spots->library;
    w->monuments.abuSimbelSpots=(const MonumentWorkAssignment *)(const void *)spots->abuSimbel;
    w->monuments.caesareumSpots=(const MonumentWorkAssignment *)(const void *)spots->caesareum;
    w->monuments.lighthouseSpots=(const MonumentWorkAssignment *)(const void *)spots->lighthouse;
    if(counts!=NULL)
        w->monuments.buildingCountActive=(const int32_t *)(const void *)counts->active; /* 70573C */
    w->monuments.pyramid=MissionScenePyramidSummary(scene);
    w->monuments.complex=MissionSceneComplexProgress(scene);
    w->monuments.kingdomAccess=MissionSceneKingdomAccess(scene);
    const BuildMenuContext *const menu=MissionSceneBuildMenuLive(scene);
    if(menu!=NULL&&menu->monuments!=NULL) w->monuments.libraryProgress=menu->monuments->library;
    /* 0x004EA930 compares the provisions delivered 0x00784E78 with the
       provisions required 0x00784DE8 (36 resources each). */
    w->monuments.victoryStored=SavedSceneNativeSymbol(saved,
        SceneNativeMonumentDelivered,36u*4u);
    w->monuments.victoryRequired=SavedSceneNativeSymbol(saved,
        SceneNativeMonumentRequired,36u*4u);
    const SceneRouting *const routing=MissionSceneRouting(scene);
    if(routing!=NULL&&routing->citizen!=NULL&&routing->geometry!=NULL)
        w->monuments.landCitizen=(const int8_t *)(const void *)
            (routing->citizen+routing->geometry->gridStart);
    const int16_t *const goals=SavedSceneNativeSymbol(saved,
        SceneNativeGoalDefinitions,6);                          /* 784DE0 */
    WindowsEventText *const text=w->host!=NULL&&w->window!=NULL&&surface!=NULL&&
        goals!=NULL?WindowsEventTextBind(w->host,saved,
        MissionSceneMessages(scene)):NULL;
    if(text!=NULL) {
        w->names=(MonumentNameContext){.buildings=v->buildings,
            .players=(const uint8_t *)(const void *)v->players,
            .currentPlayer=industry->currentPlayer,.goalDefinitionIds=goals,
            .definitions=monumentDefinitions,
            .pyramidStyle=(const int32_t *)(const void *)surface->pyramidStyle, /* 5E4EF4 */
            .userData=w,.selectText=NamesSelect,
            .currentText=&w->host->textSelection.current};             /* E20768 */
        const WindowsEventMonumentCells cells={.reports=&w->reports,
            .textResources=&w->textResources,.buildingId=&w->window->buildingId, /* EADD6C */
            .names=&w->names};
        WindowsEventTextBindMonuments(text,&cells);
        w->monuments.tokenEntries=WindowsEventTextTokens();
        w->monuments.tokenOperations=WindowsEventTextOperations(text);
    }
    /* The material and guild checks 0x004F5580/0x004F56D0/0x004F5BD0 read the
       definitions 0x005D19C8; the page reads the goal ids 0x00784DE0. */
    w->monuments.definitions=monumentDefinitions;
    w->monuments.goalDefinitionIds=goals;
    return &w->monuments;
}
