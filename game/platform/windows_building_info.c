#include "pharaoh/platform/windows_building_info.h"

#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/platform/windows_simulation.h"
#include "pharaoh/platform/windows_city_construction.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/simulation/flood_build.h"
#include "pharaoh/monuments/build_requirements.h"
#include "pharaoh/ui/building_info_init_support.h"
#include "pharaoh/ui/building_info_actions_live.h"
#include "pharaoh/commerce/luxury_goods.h"
#include "pharaoh/platform/windows_event_text.h"
#include "pharaoh/ui/monument_names.h"

struct PharaohWindowsBuildingInfoWorld {
    PharaohCityWarningClearContext warnings;
    /* 0x005E44A8: the five warning positions {300, 30 + 25 * i};
       0x004E2AB0 rewrites the x of each. */
    PharaohCityWarningPositions warning_positions;
    PharaohInfoPyramidSelectionContext pyramid_selection;
    PharaohInfoWorstDesirabilityContext house_worst;
    PharaohHouseEconomyContext house_economy;
    PharaohWalkerPhraseContext phrase;
    PharaohEventCalendarView calendar;
    PharaohInfoAdvisorButtonsContext advisors;
    PharaohInfoMonumentTextResources text_resources; /* 0x00EADB30 */
    PharaohBuildingInfoInitReports reports; /* 0x00EADB38 */
    PharaohWindowsSimulationConstruction shared;
    PharaohInfoHouseTradeContext house_trade;
    PharaohInfoHouseContentContext house;
    PharaohInfoMonumentsLiveContext monuments;
    PharaohWindowsStartupHost *host;
    const PharaohBuildingInfoLiveState *window; /* 0x00EADCB8 */
    PharaohMonumentNameContext names;           /* 0x00510DC0/0x00510F90 */
};

PharaohWindowsBuildingInfoWorld *pharaoh_windows_building_info_world_create(void)
{
    PharaohWindowsBuildingInfoWorld *const w=calloc(1,sizeof *w);
    if(w==NULL) return NULL;
    for(int32_t i=0;i<5;++i) {
        w->warning_positions[i][0]=300;
        w->warning_positions[i][1]=30+25*i;
    }
    return w;
}

void pharaoh_windows_building_info_world_destroy(PharaohWindowsBuildingInfoWorld *w)
{
    free(w);
}

/* The original raises the IDIV fault of 0x004CDE60/0x0053C100 here. */
static _Noreturn void info_divide_fault(void *data,uint32_t entry,
    enum PharaohBuildingInfoInitDivideFault kind)
{
    volatile int32_t zero=0,one=1;
    (void)data;(void)entry;(void)kind;
    one=one/zero;
    abort();
}

int32_t pharaoh_windows_building_info_world_bind(PharaohWindowsBuildingInfoWorld *w,
    PharaohWindowsStartupHost *h,PharaohMissionScene *scene,
    PharaohWindowsSimulation *simulation,PharaohWindowsCityConstruction *construction,
    PharaohBuildingInfoLiveContext *ui,PharaohBuildingInfoInitProviders *p)
{
    if(w==NULL||h==NULL||scene==NULL||simulation==NULL||construction==NULL||ui==NULL||
       p==NULL||p->initializer==NULL||p->resources==NULL||ui->window==NULL) return 0;
    PharaohWindowsCityMessages *const messages=pharaoh_windows_simulation_city_messages(simulation);
    if(messages==NULL) return 0;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(scene);
    const PharaohSavedSceneViews *const v=&saved->view;
    PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(scene);
    PharaohMonumentBuildRequirements *const req=pharaoh_mission_scene_build_menu_live(scene)->monuments;
    PharaohFloodWorld *const flood=pharaoh_mission_scene_flood_world(scene);
    const PharaohBuildingInfoLiveInitContext *const init=p->initializer;
    if(surface==NULL||req==NULL||req->demand==NULL||flood==NULL) return 0;
    w->host=h;w->window=ui->window;
    pharaoh_windows_simulation_bind_construction(simulation,&w->shared);
    if(w->shared.events==NULL||w->shared.year==NULL) return 0;
    uint32_t *distance_x=NULL,*distance_y=NULL; /* 0x00D3B4FC/0x00D3B4F8 */
    pharaoh_windows_city_construction_distance_cells(construction,&distance_x,&distance_y);
    if(distance_x==NULL||distance_y==NULL) return 0;

    w->warnings=(PharaohCityWarningClearContext){
        .screen_width=h->graphics.screen_width,                       /* 0x00E38DB0 */
        .warning_state=(int32_t *)(void *)messages->warning_state,      /* 0x00F53F34 */
        .warning_positions=&w->warning_positions,                     /* 0x005E44A8 */
        .warnings=&messages->warning_slots};                          /* 0x00E94E28 */
    w->pyramid_selection=(PharaohInfoPyramidSelectionContext){surface,
        (const uint32_t *)(const void *)req->demand->pyramid->part_counts,
        (const uint32_t *)(const void *)req->demand->pyramid->mastaba_part_counts};
    w->house_worst=(PharaohInfoWorstDesirabilityContext){.ui=ui,.models=init->models,
        .building_ids=init->building_ids,.map_width=&surface->map->width,
        .map_height=&surface->map->height,.grid_origin=init->grid_start,
        .worst_desirability_building=&ui->window->worst_desirability_building,
        .worst_desirability_score=&ui->window->worst_desirability_score,
        .distance_x=(int32_t *)(void *)distance_x,.distance_y=(int32_t *)(void *)distance_y};
    w->house_economy=(PharaohHouseEconomyContext){
        (PharaohHouseEconomyRecord *)(void *)v->buildings,h->house_models,
        v->players,
        (const uint32_t *)(const void *)p->resources->supply->current_player,
        ui->food_count,ui->foods,
        (const uint32_t *)(const void *)&ui->window->worst_desirability_building}; /* EADCD4 */
    w->calendar=(PharaohEventCalendarView){w->shared.scenario_start_year,
        w->shared.year,w->shared.month};
    w->phrase=(PharaohWalkerPhraseContext){
        .walkers=ui->walkers,.buildings=ui->buildings,
        .players=(PharaohWalkerPhrasePlayer *)(void *)v->players,
        .current_player=w->house_economy.current_player,.models=init->models,
        .storages=ui->storage,
        .traders=(const PharaohWalkerPhraseTrader *)(const void *)v->empire_cities, /* 77DE00 */
        .resources=pharaoh_saved_scene_native_address(saved,0x0077af00u,0x2260u),
        .route_limits=pharaoh_saved_scene_native_address(saved,0x0077646cu,
            20u*sizeof(PharaohEmpireTradeAmounts)),
        .route_traded=pharaoh_saved_scene_native_address(saved,0x0077592cu,
            20u*sizeof(PharaohEmpireTradeAmounts)),
        .export_keep=pharaoh_mission_scene_export_keep(scene),             /* 775810 */
        .events=(PharaohScenarioEvent *)(uintptr_t)p->resources->events,.event_count=(const int32_t *)(const void *)p->resources->event_count,
        .invasion_search_flag=w->shared.invasion_search_flag,           /* 78A634 */
        .current_event_index=w->shared.current_event_index,             /* 5D9A40 */
        .calendar=&w->calendar,.occupancy=pharaoh_mission_scene_occupancy(scene),
        .processing_mode=(const uint32_t *)(const void *)&flood->state, /* D386D4 */
        .native_bcb9b4=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_LEGION_COUNT,4),
        .random_second_7=&h->game_random_generator.values->random_1_7_bit, /* D3B374 */
        /* D38374 and D386DC: the current flood quality and the floodplain flag. */
        .native_d38374=&flood->settings.quality,
        .native_d386dc=&flood->has_floodplain,
        .weights=pharaoh_mission_scene_info_phrase_bank(scene)->weights,  /* F55BA4 */
        .shared_result=(uint32_t *)(void *)&ui->window->walker_phrase,    /* EADCDC */
        .distance_x=distance_x,.distance_y=distance_y};
    w->advisors=(PharaohInfoAdvisorButtonsContext){.ui=ui,.models=init->models,
        .requirements=req,.events=(PharaohScenarioEvent *)(uintptr_t)p->resources->events,.event_count=(const int32_t *)(const void *)p->resources->event_count,
        .resource_advisors=pharaoh_saved_scene_native_symbol(saved,
            PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED,36u*4u)};                 /* 784DE8 */

    p->warnings=&w->warnings;
    p->pyramid_selection=&w->pyramid_selection;
    p->road=pharaoh_mission_scene_road_access(scene);
    p->road_result_x=surface->area_x;p->road_result_y=surface->area_y;  /* D3B4E4/E0 */
    p->house_worst=&w->house_worst;p->house_economy=&w->house_economy;
    p->phrase=&w->phrase;p->advisors=&w->advisors;
    p->pyramid_progress=req->demand->pyramid;p->complex_progress=req->demand->complex;
    p->library=req->library;p->caesareum=req->caesareum;p->lighthouse=req->lighthouse;
    for(int32_t i=0;i<4;++i) p->royal_tombs[i]=req->royal_tombs; /* one receiver, 4 vtables */
    p->reports=&w->reports;
    p->divide_fault_user_data=w;p->divide_fault=info_divide_fault;
    return 1;
}

/* 0x005F7E74 "or", 0x005E0400 "," and 0x005F7E78 ")". */
static const uint8_t house_list_or[]="or",house_comma[]=",",house_close[]=")";

const PharaohInfoHouseContentContext *pharaoh_windows_building_info_world_house(
    PharaohWindowsBuildingInfoWorld *w,PharaohWindowsStartupHost *h,
    PharaohMissionScene *scene,const PharaohInfoWalkerContentContext *walkers)
{
    if(w==NULL||h==NULL||scene==NULL||walkers==NULL) return NULL;
    const PharaohSavedSceneViews *const v=&pharaoh_mission_scene_storage(scene)->view;
    const PharaohResourceAvailabilityContext *const r=pharaoh_mission_scene_resource_availability(scene);
    if(r==NULL||r->supply==NULL||r->supply->current_player==NULL) return NULL;
    /* Player records start at 0x00EA1870, 0x49D8 bytes each. */
    const uint8_t *const player=(const uint8_t *)(const void *)&v->players[*r->supply->current_player];
    w->house_trade=(PharaohInfoHouseTradeContext){.supply=r->supply,
        .cultures=(const PharaohInfoEmpireCulture *)(const void *)pharaoh_empire_culture_table,
        .luxury_industry_count=(const int32_t *)(const void *)
            &pharaoh_mission_scene_counts(scene)->services_total[19],   /* 0x0078D728 */
        .luxury_import_status=(const int16_t *)(const void *)(player+(0x00ea40bcu-0x00ea1870u))};
    w->house=(PharaohInfoHouseContentContext){.walkers=walkers,
        .houses=(const PharaohHouseEconomyRecord *)(const void *)v->buildings,
        .models=h->house_models,.roads=pharaoh_mission_scene_access_map(scene),
        .trade=&w->house_trade,.list_or=house_list_or,.comma=house_comma,
        .close_parenthesis=house_close};
    return &w->house;
}

/* 0x004CC110 for the monument names. */
static void names_select(void *data,int32_t group,int32_t index)
{
    PharaohWindowsBuildingInfoWorld *const w=data;
    pharaoh_text_select(&w->host->text_selection,group,index);
}

const PharaohInfoMonumentsLiveContext *pharaoh_windows_building_info_world_monuments(
    PharaohWindowsBuildingInfoWorld *w,PharaohMissionScene *scene,
    const PharaohStorageInfoDrawContext *drawing,const PharaohInfoServicesLiveContext *services,
    const PharaohInfoIndustryLiveContext *industry)
{
    if(w==NULL||scene==NULL||drawing==NULL||services==NULL||industry==NULL) return NULL;
    const PharaohSavedSceneViews *const v=&pharaoh_mission_scene_storage(scene)->view;
    const PharaohMapSurfaceContext *const surface=pharaoh_mission_scene_surface(scene);
    const PharaohFloodWorld *const flood=pharaoh_mission_scene_flood_world(scene);
    w->monuments=(PharaohInfoMonumentsLiveContext){.drawing=drawing,.services=services,
        .industry=industry,.current_player=industry->current_player,      /* EAAC28 */
        .road_access=pharaoh_mission_scene_road_access(scene),
        .map_sweep_countdown=surface!=NULL?surface->sweep_countdown:NULL, /* 78D7B0 */
        .players=(const PharaohInfoMonumentPlayerRecord *)(const void *)v->players,
        .flood_state=flood!=NULL?(const int32_t *)(const void *)&flood->state:NULL, /* D386D4 */
        .draw_y_accum=drawing->text!=NULL&&drawing->text->drawing!=NULL?
            drawing->text->drawing->cursor_y:NULL};                         /* E20774 */
    /* The report blocks EADB30..EADCB8 the info init fills, and the token rows
       0x005D2EC8 the pages expand through 0x00448370. */
    w->monuments.text_resources=&w->text_resources;
    w->monuments.pyramid_report=&w->reports.pyramid;
    w->monuments.sun_temple_report=w->reports.sun_temple;
    w->monuments.library_report=(const PharaohInfoLibraryReport *)(const void *)w->reports.library;
    w->monuments.caesareum_report=
        (const PharaohInfoScriptedMonumentReport *)(const void *)w->reports.caesareum;
    w->monuments.lighthouse_report=
        (const PharaohInfoScriptedMonumentReport *)(const void *)w->reports.lighthouse;
    w->monuments.abu_simbel_report=(const PharaohInfoAbuSimbelReport *)(const void *)w->reports.abu_simbel;
    w->monuments.mausoleum_report=(const PharaohInfoMausoleumReport *)(const void *)w->reports.mausoleum;
    w->monuments.tomb_report=w->reports.royal_tomb;
    const PharaohCityBuildingCounts *const counts=pharaoh_mission_scene_counts(scene);
    if(counts!=NULL)
        w->monuments.building_count_total=(const int32_t *)(const void *)counts->total; /* 705AF0 */
    if(surface!=NULL) w->monuments.tile_building_ids=surface->building_ids;          /* B4E6FC */
    /* The obelisk work spots 0x00586B08 (10) and 0x0058FE48 (18), 16 bytes each:
       one row seen as the assignment and as its type/count projection. */
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(scene);
    const PharaohMonumentSceneData *const spots=&saved->monument_data;
    w->monuments.small_obelisk_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->small_obelisk;
    w->monuments.large_obelisk_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->large_obelisk;
    w->monuments.small_obelisk_counts=(const PharaohObeliskWorkSpot *)(const void *)spots->small_obelisk;
    w->monuments.large_obelisk_counts=(const PharaohObeliskWorkSpot *)(const void *)spots->large_obelisk;
    /* The sphinx work spots (22 rows of 16 bytes) and the citizen routing grid
       0x00EE0C50 advanced by the grid start 0x00BCA2D8, as the native reads it. */
    w->monuments.sphinx_assignments=(const PharaohSphinxAssignment *)(const void *)spots->sphinx;
    w->monuments.sphinx_percent_spots=(const PharaohSphinxWorkSpot *)(const void *)spots->sphinx;
    w->monuments.sun_temple_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->sun_temple;
    w->monuments.library_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->library;
    w->monuments.abu_simbel_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->abu_simbel;
    w->monuments.caesareum_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->caesareum;
    w->monuments.lighthouse_spots=(const PharaohMonumentWorkAssignment *)(const void *)spots->lighthouse;
    if(counts!=NULL)
        w->monuments.building_count_active=(const int32_t *)(const void *)counts->active; /* 70573C */
    w->monuments.pyramid=pharaoh_mission_scene_pyramid_summary(scene);
    w->monuments.complex=pharaoh_mission_scene_complex_progress(scene);
    w->monuments.kingdom_access=pharaoh_mission_scene_kingdom_access(scene);
    const PharaohBuildMenuContext *const menu=pharaoh_mission_scene_build_menu_live(scene);
    if(menu!=NULL&&menu->monuments!=NULL) w->monuments.library_progress=menu->monuments->library;
    /* 0x004EA930 compares the provisions delivered 0x00784E78 with the
       provisions required 0x00784DE8 (36 resources each). */
    w->monuments.victory_stored=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_MONUMENT_DELIVERED,36u*4u);
    w->monuments.victory_required=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_MONUMENT_REQUIRED,36u*4u);
    const PharaohSceneRouting *const routing=pharaoh_mission_scene_routing(scene);
    if(routing!=NULL&&routing->citizen!=NULL&&routing->geometry!=NULL)
        w->monuments.land_citizen=(const int8_t *)(const void *)
            (routing->citizen+routing->geometry->grid_start);
    const int16_t *const goals=pharaoh_saved_scene_native_symbol(saved,
        PHARAOH_SCENE_NATIVE_GOAL_DEFINITIONS,6);                          /* 784DE0 */
    PharaohWindowsEventText *const text=w->host!=NULL&&w->window!=NULL&&surface!=NULL&&
        goals!=NULL?pharaoh_windows_event_text_bind(w->host,saved,
        pharaoh_mission_scene_messages(scene)):NULL;
    if(text!=NULL) {
        w->names=(PharaohMonumentNameContext){.buildings=v->buildings,
            .players=(const uint8_t *)(const void *)v->players,
            .current_player=industry->current_player,.goal_definition_ids=goals,
            .definitions=pharaoh_monument_definitions,
            .pyramid_style=(const int32_t *)(const void *)surface->pyramid_style, /* 5E4EF4 */
            .user_data=w,.select_text=names_select,
            .current_text=&w->host->text_selection.current};             /* E20768 */
        const PharaohWindowsEventMonumentCells cells={.reports=&w->reports,
            .text_resources=&w->text_resources,.building_id=&w->window->building_id, /* EADD6C */
            .names=&w->names};
        pharaoh_windows_event_text_bind_monuments(text,&cells);
        w->monuments.token_entries=pharaoh_windows_event_text_tokens();
        w->monuments.token_operations=pharaoh_windows_event_text_operations(text);
    }
    /* The material and guild checks 0x004F5580/0x004F56D0/0x004F5BD0 read the
       definitions 0x005D19C8; the page reads the goal ids 0x00784DE0. */
    w->monuments.definitions=pharaoh_monument_definitions;
    w->monuments.goal_definition_ids=goals;
    return &w->monuments;
}
