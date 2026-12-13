#ifndef PHARAOH_PLATFORM_WINDOWS_SIMULATION_H
#define PHARAOH_PLATFORM_WINDOWS_SIMULATION_H

#include <stdint.h>

#include "pharaoh/platform/windows_startup_host.h"
#include "pharaoh/scenario/mission_scene.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/scenario/tutorial_complete.h"
#include "pharaoh/map/ferry_routing.h"
#include "pharaoh/scenario/tutorial_messages.h"
#include "pharaoh/building/construction_commit.h"
#include "pharaoh/ui/advisor_initialize.h"
#include "pharaoh/monuments/royal_tomb_images.h"
#include "pharaoh/walker/sound.h"

/* Host binding of the city simulation tick (0x00451C50) and day tick
   (0x00452370) to a loaded mission scene. Saved globals are resolved into
   the scene's chunks; runtime-only globals are owned here. Steps whose clean
   owners are not bound yet are skipped and reported by the masks below. */
typedef struct PharaohWindowsSimulation PharaohWindowsSimulation;

PharaohWindowsSimulation *pharaoh_windows_simulation_create(PharaohWindowsStartupHost *host,
    PharaohMissionScene *scene);
/* Connect the city message channel (needs the mission media/directory
 * contexts); steps that post messages stay unbound until this succeeds. */
int32_t pharaoh_windows_simulation_bind_messages(PharaohWindowsSimulation *simulation,
    PharaohFileMediaRootContext *media, const PharaohFileDirectoryResetContext *directory,
    PharaohRichTextState *rich_text);
/* Farm growth (0x00488350) redraws farm tiles through the mission renderer. */
struct PharaohFarmTileDrawContext;
void pharaoh_windows_simulation_bind_farm_draw(PharaohWindowsSimulation *simulation,
    const struct PharaohFarmTileDrawContext *draw);
void pharaoh_windows_simulation_destroy(PharaohWindowsSimulation *simulation);

/* One native simulation tick 0x004D7090: random and animation counters, undo timer,
   city phase 0x00451C50 (the day tick after 50), floods, walkers and outcome. */
void pharaoh_windows_simulation_tick(PharaohWindowsSimulation *simulation);

/* Bit n set: PharaohTickStep / PharaohDayTickStep n was reached but is not
   bound to its clean owner yet. */
uint64_t pharaoh_windows_simulation_unbound_tick_steps(const PharaohWindowsSimulation *simulation);
uint64_t pharaoh_windows_simulation_unbound_day_steps(const PharaohWindowsSimulation *simulation);
/* Bit 0 armies, 1 gods, 2 god effect, 3 sound close, 4 invasion,
   5 walker action, 6 monument animation, 7 ratings, 8 autosave, 9 message,
   10 tutorial flag, 11 mission outcome, 12 earthquake, 13 farm warning:
   callbacks reached without a bound owner. */
uint32_t pharaoh_windows_simulation_unbound_callbacks(const PharaohWindowsSimulation *simulation);
/* Saved tick, day, month and year (0x0078D7CC/C4/C0/BC). */
void pharaoh_windows_simulation_date(const PharaohWindowsSimulation *simulation, int32_t out[4]);

/* Read-only owners shared with the city ingame dispatcher. NULL when there is no
   simulation; the message queue is NULL until pharaoh_windows_simulation_bind_messages
   succeeds. The tutorial completion context and the undo commit are initialized
   by the simulation's bind step, so they are non-NULL whenever a simulation exists. */
/* The random tile sound of the city frame (0x004D6F73, 0x0053ACF0). */
void pharaoh_windows_simulation_ambient_frame(PharaohWindowsSimulation *simulation,
    PharaohCityPixelHit *mouse_hit);
/* The ferry landing map context (0x0047CBD0 and the crossing scans), NULL until bound. */
PharaohFerryMapContext *pharaoh_windows_simulation_ferry_map(PharaohWindowsSimulation *simulation);
const PharaohTutorialCompletionContext *pharaoh_windows_simulation_tutorial_completion(
    const PharaohWindowsSimulation *simulation);
const PharaohTutorialMissionMessagesContext *pharaoh_windows_simulation_tutorial_messages(
    const PharaohWindowsSimulation *simulation);
/* The walker sound context 0x0053C7B0 plays from, or NULL without a simulation. */
const PharaohWalkerSoundContext *pharaoh_windows_simulation_walker_sound(
    const PharaohWindowsSimulation *simulation);
const PharaohCityMessageQueueContext *pharaoh_windows_simulation_message_queue(
    const PharaohWindowsSimulation *simulation);
/* Live Native78D7BC owner used by the sidebar problem locator. */
const int32_t *pharaoh_windows_simulation_current_year(
    const PharaohWindowsSimulation *simulation);
/* 0x00F53FD0: set by tick phases 3 and 30, consumed by the sidebar minimap. */
int32_t *pharaoh_windows_simulation_minimap_dirty(PharaohWindowsSimulation *simulation);
/* 0x0044BB90 without creating: the next invasion event after `previous`
   (search flag 0x0078A634 and current index kept by the simulation). */
PharaohScenarioEvent *pharaoh_windows_simulation_next_invasion(
    PharaohWindowsSimulation *simulation, const PharaohScenarioEvent *previous);
/* The city warning poster 0x004E2970 the saved-game write 0x004D4E20 ends on. */
PharaohCityWarningContext *pharaoh_windows_simulation_city_warnings(
    PharaohWindowsSimulation *simulation);
PharaohWindowsCityMessages *pharaoh_windows_simulation_city_messages(
    PharaohWindowsSimulation *simulation);
/* The map rotation 0x00409EB0 (rotate buttons) over the live scene, or NULL
   before the scene, map leaf and messages are bound. */
struct PharaohCityRotationContext *pharaoh_windows_simulation_city_rotation(
    PharaohWindowsSimulation *simulation);
/* Cells the saved-game load 0x004D5100 needs: the music flag 0x00F55B94
   and the repair-queue owner the undo link pass rebuilds. */
int32_t *pharaoh_windows_simulation_sound_playing(
    PharaohWindowsSimulation *simulation);
PharaohBuildingAllocationContext *pharaoh_windows_simulation_building_allocation(
    PharaohWindowsSimulation *simulation);

/* Runtime-only cells and owners the construction host shares with the simulation. */
typedef struct PharaohWindowsSimulationConstruction {
    uint32_t *placement_cost;                 /* 0x00BC9728 */
    uint32_t *undo_cursor; int32_t *undo_ticks, *undo_ready; /* 0x00BC9684/88/8C */
    int32_t *undo_tool;                       /* 0x00BC9690 */
    uint32_t *placed_count;                   /* 0x00BC971C */
    uint32_t *tile_rows, *tile_columns;       /* 0x00BC9738/0x00BC973C */
    int32_t *raw_orientation, *adjusted_orientation; /* 0x00BC96D8/0x00BC96DC */
    uint32_t *route_start, *route_head, *route_tail, *route_calls; /* 0x00EAE004/00C/008, 0x00EADFD4 */
    uint8_t *route_marks;                     /* 0x00EAE010 */
    uint32_t *rotation;                       /* 0x00BC9714 */
    int32_t *dock_count;                      /* 0x00BCB9B0 */
    const PharaohRouteTilePlacementContext *roads;
    const PharaohDisplacedPopulationContext *displaced;
    const PharaohDockAccessContext *dock_access;
    PharaohFerryQueueRecord *ferry_queues;    /* 0x00EAAF68 */
    uint8_t *invasion_search_flag;            /* 0x0078A634 */
    int32_t *current_event_index;             /* 0x005D9A40 */
    const int16_t *scenario_start_year;
    const int32_t *year, *month;
    uint8_t *events;                          /* event manager: count, then records */
    const struct PharaohFarmTileDrawContext **farm_draw; /* bound by the runtime */
} PharaohWindowsSimulationConstruction;
void pharaoh_windows_simulation_bind_construction(PharaohWindowsSimulation *simulation,
    PharaohWindowsSimulationConstruction *out);
/* The player cells the city input owns: the construction tool 0x006059E8 the
   mission outcome clears, and the selected ship cells 0x00D05700..0x00D0570C
   the ship figures read. NULL cells keep the simulation's own zeros. */
struct PharaohWindowsUnitSelectionCells;
void pharaoh_windows_simulation_bind_player_cells(PharaohWindowsSimulation *simulation,
    int32_t *construction_tool, const struct PharaohWindowsUnitSelectionCells *units);
int32_t pharaoh_windows_simulation_wage_bonus(PharaohWindowsSimulation *simulation);
/* Native 0x0046EC70 for the current player. */
void pharaoh_windows_simulation_kingdom_explanation(PharaohWindowsSimulation *simulation);
int32_t *pharaoh_windows_simulation_cell_775678(PharaohWindowsSimulation *simulation);
const PharaohConstructionCommitContext *pharaoh_windows_simulation_undo_commit(
    const PharaohWindowsSimulation *simulation);
/* The undo context whose temple complex creation 0x004C3420 the loader uses. */
struct PharaohCityUndoLiveContext *pharaoh_windows_simulation_undo_live(
    PharaohWindowsSimulation *simulation);
/* Sidebar undo 0x00406010 -> 0x00485230: state, grids, maintenance,
   pyramid and capture members from the construction owner; NULL unbinds
   them. The remaining members are the simulation cells. */
void pharaoh_windows_simulation_bind_undo_backups(PharaohWindowsSimulation *simulation,
    const struct PharaohCityUndoLiveContext *backups);

/* Fills every member of the 0x0040A160 context from the live simulation; returns 0 if a member has no owner. */
/* Native 0x004E9890 and 0x004550E0 for the entertainment advisor page. */
void pharaoh_windows_simulation_update_god_mood(PharaohWindowsSimulation *simulation, int32_t advance);
void pharaoh_windows_simulation_calculate_culture(PharaohWindowsSimulation *simulation);
/* Native 0x00446610 (military advisor); -1 while unbound. */
int32_t pharaoh_windows_simulation_invasion_running(PharaohWindowsSimulation *simulation);
/* Fill the shared pools of the legion order owners (0x004B6C20 and the other
   native_orders.h commands): formations, walkers, slot links, the citizen route
   search with its water line and the warnings. The caller binds the UI cells
   (command lock, button parameter, selected formation, redraws). */
struct PharaohNativeLegionOrderContext;
/* The year-start autosave 0x004D4E20 ("last.sav") of the day tick writes
   through the mission's saved-game writer. */
/* The city ambient stream (channel 2) of the game frame 0x004D6F9F: the
   selector 0x0053B960 on the city windows, closed elsewhere. */
void pharaoh_windows_simulation_ambient_stream(PharaohWindowsSimulation *simulation,
    uint8_t window, const uint32_t scores[12], const uint32_t *total);
/* The tomb overlay refresh 0x00547A60 over the four royal tombs' image
   contexts; NULL while the tomb images are unbound. */
const struct PharaohCityOverlayRefreshContext *pharaoh_windows_simulation_tomb_overlay(
    PharaohWindowsSimulation *simulation);
/* Binds the monuments an earlier mission keeps (0x00418BF0) to this city. */
void pharaoh_windows_simulation_bind_mission_records(PharaohWindowsSimulation *simulation);
void pharaoh_windows_simulation_bind_autosave(PharaohWindowsSimulation *simulation,
    int32_t (*save)(void *user, const char *file), void *user);
int32_t pharaoh_windows_simulation_bind_legion_orders(PharaohWindowsSimulation *simulation,
    struct PharaohNativeLegionOrderContext *out);
/* The shipwright order queues 0x009783B0 the dock assignment 0x004A45D0
   reads; NULL before the repair queue is allocated. */
struct PharaohShipwrightOrderRecord;
const struct PharaohShipwrightOrderRecord *pharaoh_windows_simulation_shipwright_orders(
    PharaohWindowsSimulation *simulation);
int32_t pharaoh_windows_simulation_bind_advisors(PharaohWindowsSimulation *simulation, PharaohAdvisorInitializeContext *out);

struct PharaohLuxuryGoodsContext;
/* Luxury goods context (0x004B0A40 inputs) of the current player. */
int32_t pharaoh_windows_simulation_bind_luxury(PharaohWindowsSimulation *simulation,
    struct PharaohLuxuryGoodsContext *context);

struct PharaohMessageTokenContext;
/* Invasion-running inputs (0x00446610) for advisor pages; 0 while unbound. */
int32_t pharaoh_windows_simulation_bind_invasion_tokens(PharaohWindowsSimulation *simulation,
    struct PharaohMessageTokenContext *context);

/* The four map-load steps the custom map load 0x004DE600 runs with the
   simulation's own owners: 0x004BBC10 (flood walkers), 0x004BB3F0 (herds),
   0x0046D480 (native settlements) and 0x004860D0 (vegetation). distance_x/y
   are the scratch cells 0x00D3B4FC/0x00D3B4F8 the construction unit holds.
   Returns 0, and runs nothing, while an owner of the step is unbound. */
typedef struct PharaohWindowsSimulationMapLoadCells {
    uint32_t *distance_x, *distance_y;
} PharaohWindowsSimulationMapLoadCells;
int32_t pharaoh_windows_simulation_map_load_step(PharaohWindowsSimulation *simulation,
    uint32_t native_address, const PharaohWindowsSimulationMapLoadCells *cells);
/* 0x004BBD40, which 0x004DE820 runs for a custom map outside the editor:
   the river walkers at 0x00784B74/0x00784B84 and, when generate is set, the
   entry walkers at (x, y). 0 while an owner is unbound. */
/* The cells of the new-game setup 0x00540A10 this simulation owns. */
typedef struct PharaohWindowsSimulationNewGameCells {
    uint8_t *outcome;              /* 0x00E38DD9 */
    uint8_t *population_failure;   /* 0x00EA17FC */
    uint8_t *force_win;            /* 0x00E38DD8 */
    int32_t *highest_walker;       /* 0x00BCD5F0 */
    uint8_t *invasion_search_flag; /* 0x0078A634 */
    int32_t *current_event_index;  /* 0x005D9A40 */
    /* 0x0078D5C8, 0x0078D5CC, 0x0078D5DC and 0x0078D5E0: the four of the
       ten DWORDs 0x0046A080 clears that the tick-47 counters own. */
    uint32_t *tick47[4];
} PharaohWindowsSimulationNewGameCells;
void pharaoh_windows_simulation_new_game_cells(PharaohWindowsSimulation *simulation,
    PharaohWindowsSimulationNewGameCells *out);
/* The editor paint 0x00478440 over the simulation's owners: the building
   tiles 0x0047C480, the building delete 0x0046AC10, the animal terrain rule
   0x004EC410 and the desirability rings of the fertility refresh 0x00488E90.
   Each returns 0 while its owner is not bound. */
struct PharaohDesirabilityRingContext;
int32_t pharaoh_windows_simulation_editor_clear_building(PharaohWindowsSimulation *simulation,
    int32_t building,int32_t x,int32_t y);
int32_t pharaoh_windows_simulation_editor_delete_building(PharaohWindowsSimulation *simulation,
    int32_t building);
int32_t pharaoh_windows_simulation_editor_animal_terrain(PharaohWindowsSimulation *simulation,
    uint32_t terrain,int8_t wide,uint32_t *allowed);
const struct PharaohDesirabilityRingContext *pharaoh_windows_simulation_desirability_rings(
    PharaohWindowsSimulation *simulation);
/* The terrain kind rules of 0x004EC410 (animal rows 0x005E4C24/0x005E4CB4,
   climate, predator and the editor DWORD), as the map validation reads them.
   NULL until the herd owners are bound. */
struct PharaohEditorTerrainKindContext;
const struct PharaohEditorTerrainKindContext *pharaoh_windows_simulation_editor_terrain_kinds(
    PharaohWindowsSimulation *simulation);
int32_t pharaoh_windows_simulation_set_river_entry(PharaohWindowsSimulation *simulation,
    int32_t x, int32_t y, int32_t generate);
/* The walker creation owner 0x004B4800 over the live city, for the editor's
   reserved walkers 0x004BB090; NULL until every member is bound. */
struct PharaohWalkerCreateContext *pharaoh_windows_simulation_walker_create(
    PharaohWindowsSimulation *simulation);
/* The god-effect dispatcher 0x004C47A0 over the live city; 0 when one of its
   inputs has no host owner. */
int pharaoh_windows_simulation_god_effect(PharaohWindowsSimulation *simulation,
    int32_t god, int32_t forced);
/* The operations of the event cheats 0x0041CA80..0x0041CCB0 over the live
   city; 0 when the scene has no view. */
struct PharaohCheatEventOperations;
int pharaoh_windows_simulation_cheat_operations(PharaohWindowsSimulation *simulation,
    struct PharaohCheatEventOperations *operations);
/* Ancient Astronauts 0x0041CC80; 0 when the god-effect inputs are unbound. */
int pharaoh_windows_simulation_ancient_astronauts(PharaohWindowsSimulation *simulation);
/* The cheats mockattack1 0x00446530 (which 1) and mockattack2 0x004465A0
   (which 2) over the invasion launch 0x00446A30; 0 when it is not hosted. */
int pharaoh_windows_simulation_mock_attack(PharaohWindowsSimulation *simulation, int which);
/* Hippo Stomp 0x0041CD00 at the hovered tile 0x00BCA2C8/0x00BCA2CC; 0 when
   the herd owners are unbound. */
int pharaoh_windows_simulation_hippo_stomp(PharaohWindowsSimulation *simulation,
    const uint8_t *window, const int32_t *tile_x, const int32_t *tile_y);

/* Storage for one royal tomb image binding: small, medium, large or grand tomb. */
typedef struct PharaohWindowsTombImages {
    PharaohMonumentImageContext images;
    PharaohRoyalTombImageContext query;
    PharaohMapRockVariantContext rock;
} PharaohWindowsTombImages;
/* The advisor host owns the tomb objects' idle state (+0x54); the simulation
   binds the tomb image receivers 0x006F9320/0x006F5648/0x006DE9E0/0x006E9188
   through this binder. */
typedef int (*PharaohWindowsTombImageBinder)(void *data, int32_t kind, PharaohWindowsTombImages *out);
void pharaoh_windows_simulation_set_tomb_images(PharaohWindowsSimulation *simulation,
    PharaohWindowsTombImageBinder binder, void *data);

/* 0x0044E890 for the gift buttons 0x0044EE30/0x0044EEA0/0x0044EEF0. */
struct PharaohScenarioEvent;
void pharaoh_windows_simulation_process_gift(PharaohWindowsSimulation *simulation,
    struct PharaohScenarioEvent *event);

#endif
