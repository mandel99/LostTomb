#include "pharaoh/platform/windows_custom_scenario.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pharaoh/platform/windows_crt_runtime.h"
#include "pharaoh/runtime/crt_heap_alloc.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/runtime/file_directory_reset.h"
#include "pharaoh/runtime/lowio_read_live.h"
#include "pharaoh/scenario/map_file_load.h"
#include "pharaoh/scenario/saved_game_initialize.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/scenario/saved_scene_reader.h"
#include "pharaoh/scenario/scenario_state_read.h"
#include "pharaoh/simulation/flood_settings.h"
#include "pharaoh/commerce/empire_queries.h"
#include "pharaoh/core/memory_strings.h"
#include "pharaoh/editor/city_detail_buttons.h"
#include "pharaoh/editor/permission_buttons.h"
#include "pharaoh/events/event_queries.h"
#include "pharaoh/runtime/file_extension_operations.h"
#include "pharaoh/scenario/scenario_load_map.h"
#include "pharaoh/scenario/scenario_init_custom.h"
#include "pharaoh/scenario/campaign_mission_load.h"
#include "pharaoh/editor/map_reset.h"
#include "pharaoh/platform/windows_editor.h"
#include "pharaoh/scenario/scenario_new_game_setup.h"
#include "pharaoh/runtime/game_state_initialization.h"
#include "pharaoh/core/static_objects.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/commerce/storage_queries.h"
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/ui/city_message_text.h"
#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/map/surface_tiles.h"
#include "pharaoh/scenario/scenario_metadata.h"
#include "pharaoh/walker/create.h"
#include "pharaoh/scenario/scenario_save_live.h"
#include "pharaoh/editor/empire_file_routes.h"
#include "pharaoh/runtime/file_read_part.h"
#include "pharaoh/runtime/file_positioned_writing.h"
#include "pharaoh/runtime/crt_file_length.h"
#include "pharaoh/runtime/game_file_upgrade.h"
#include "pharaoh/commerce/empire_route_geometry.h"
#include "pharaoh/commerce/empire_images.h"
#include "pharaoh/scenario/saved_routes.h"
#include "pharaoh/platform/windows_startup_files.h"
#include "pharaoh/runtime/lowio_write_live.h"

enum {
    MAP_DESCRIPTORS = PHARAOH_WINDOWS_MAP_CHUNKS,
    /* 0x004D4AE0 reads 0x00784CE0..0x00784DA8: 100 WORDs, the first 50 set. */
    VERSION_75_WORDS = 100,
    VERSION_75_ONES = 50,
    /* 0x004D4AE0 clears 0x1B DWORDs and one WORD from 0x00784D3A. */
    VERSION_9B_BYTES = 0x1b * 4 + 2
};

/* The .map descriptor table 0x005E17D8, read from the pinned executable.
   Entry 0 is the 4-byte name read into 0x005E17C4; entries 1 to 20 have the
   destination of a saved-game chunk, named here by that chunk's index. The
   executable stores 21 as an empty codec-1 entry and 22, 23 as zero; its
   static constructor 0x004D4A60 (pharaoh_map_schema_finish) fills them before
   any map is read or written: 21 the floodplain settings (36 bytes, codec 1),
   22 the resource prices (36 x 8 bytes) and 23 the grass humidity grid
   (51984 bytes, codec 1), the saved-game chunks 147, 53 and 170. Every
   shipped map holds all 24 entries. Only entry 16 (the events) has a
   migration, 0x005E0960 = {15628, 1, 0x82}, which is the saved-game events
   migration as well. */
static const struct MapChunk {
    uint8_t saved_chunk;
    uint8_t codec;
    uint32_t element_size;
    uint32_t element_count;
} map_chunks[MAP_DESCRIPTORS] = {
    {0, 0, 4, 1},            /* 0x005E17C4 */
    {4, 0, 4, 1},            /* 0x00E945C0 file version */
    {5, 0, 4, 1},            /* 0x00E945C4 stored schema present */
    {6, 0, 20, 300},         /* 0x00E92E50 stored descriptors */
    {7, 0, 4, 51984},        /* 0x00B7482C */
    {8, 0, 1, 51984},        /* 0x00B67D1C */
    {10, 0, 4, 51984},       /* 0x00AF598C */
    {13, 0, 1, 51984},       /* 0x00B285CC */
    {15, 0, 1, 51984},       /* 0x00ACF85C */
    {17, 0, 1, 51984},       /* 0x00AB623C */
    {41, 0, 4, 1},           /* 0x00D3B384 */
    {42, 0, 4, 1},           /* 0x00D3B380 */
    {43, 0, 4, 1},           /* 0x00BCA2BC */
    {44, 0, 4, 1},           /* 0x00BCA2C0 */
    {75, 0, 1592, 1},        /* 0x007848D8 scenario record */
    {135, 0, 1, 51984},      /* 0x00A5D4CC */
    {136, 0, 18628, 1},      /* 0x00785D70 events */
    {141, 1, 32, 40},        /* 0x007843D8 */
    {142, 1, 98, 200},       /* 0x0077F748 */
    {143, 1, 324, 50},       /* 0x00776FB0 empire routes */
    {144, 0, 1, 51984},      /* 0x00A43EAC */
    {147, 1, 36, 1},         /* floodplain settings */
    {53, 0, 8, 36},          /* resource prices */
    {170, 1, 1, 51984}       /* grass humidity grid */
};

struct PharaohWindowsCustomScenario {
    PharaohWindowsCustomScenarioInputs inputs;
    PharaohSavedSceneReader *reader;
    const PharaohSavedSceneStorage *storage;
    int32_t bound;
    int32_t rating_reported;
    int32_t step_reported[17];
    int32_t editor_reported;

    /* 0x005E17C4 and 0x005E17CC: the name the file's first chunk is read
       into and the "MAPS" it must equal. Data-section cells of the
       executable, not shared with any other owner. */
    char map_name[8];
    char map_name_expected[8];
    PharaohChunkDescriptor descriptors[MAP_DESCRIPTORS];
    PharaohScenarioStateReadContext state_read;

    PharaohFileSizeOperations crt_files;
    PharaohFileSizeContext crt_file_context;
    PharaohMapFileLoadOperations map_file_operations;
    PharaohMapFileLoadContext map_file;

    PharaohScenarioLoadMapContext load_map;
    PharaohEditorCityDetailState cities;
    PharaohEditorPermissionState permissions;
    /* The generator cells 0x00D3B1C4..0x00D3B384 in the layout the event
       reset 0x00448A90 is written against; copied from and back to the
       host generator around it. */
    PharaohWindowsSimulationMapLoadCells distance;

    PharaohScenarioInitCustomContext init_custom;
    PharaohEmpireCityInitContext city_init;
    PharaohEmpireScrollBorrowedBounds scroll_bounds;
    int32_t river_reported;

    /* 0x00540A10 and 0x00540B50. */
    PharaohScenarioNewGameSetupContext setup;
    PharaohScenarioPlayerInitContext player_init;
    PharaohScenarioInvasionResetContext invasion_reset;
    PharaohScenarioWalkerNameInitContext walker_names;
    PharaohScenarioRuntimeStateResetContext runtime_reset;
    PharaohGameStateInitState game_state_cells;
    PharaohGameStateInitTextBuffers text_buffers;
    PharaohCityWarningClearContext warning_clear;
    PharaohMapRingInitContext rings;
    PharaohGameStateInitContext game_state;
    int32_t editor_setup_reported;
    /* The editor arms of 0x004DE600 and 0x00540A10. */
    PharaohWalkerReservedInitContext reserved_walkers;
    PharaohEditorMapResetState map_reset;
    /* The empire file open 0x00443EA0 and its file operations. */
    PharaohFileReadPartOperations empire_read_operations;
    PharaohFileReadPartContext empire_read;
    PharaohFileWriteOperations empire_write_operations;
    PharaohFileWriteContext empire_writer;
    PharaohFilePositionedWriteOperations empire_seek_operations;
    PharaohFilePositionedWriteContext empire_append;
    PharaohEmpireFileOperations empire_file_operations;
    PharaohEmpireFileContext empire_file;
    /* Cells no other owner in this host carries; only these resets write
       them. */
    uint32_t table_605a6c[51];               /* 0x00605A6C */
    uint8_t table_605b38[51];                /* 0x00605B38 */
    uint32_t table_70a8dc[1140];             /* 0x0070A8DC */
    PharaohShipPlayerResetRecord ships[10];  /* 0x009783D8 */
    int32_t walker_sequence_bcd5f4;          /* 0x00BCD5F4 */
    char cheat_text[256];                    /* 0x007027EC */
    /* 0x005E44A8: the five warning positions, {300, 30 + 25 * i} in the
       pinned EXE; 0x004E2AB0 rewrites the x of each. */
    PharaohCityWarningPositions warning_positions;
};

static void *cell(const PharaohWindowsCustomScenario *c, uint32_t address,
    uint32_t bytes)
{
    void *const p = pharaoh_saved_scene_native_address(c->storage, address,
        bytes);
    if (p == NULL) {
        char text[80];
        snprintf(text, sizeof text,
            "LostTomb: custom-scenario cell 0x%08X (%u bytes) unresolved\n",
            (unsigned)address, (unsigned)bytes);
        pharaoh_windows_diagnostic_log(text);
    }
    return p;
}

/* A cell the host may not own: the reset skips NULL, so a miss is silent. */
static void *optional_cell(const PharaohWindowsCustomScenario *c,
    uint32_t address, uint32_t bytes)
{
    return pharaoh_saved_scene_native_address(c->storage, address, bytes);
}

/* ---- 0x004D4AE0 -------------------------------------------------------- */

/* 0x00562370 is strcmp; it returns nonzero when the name is not "MAPS". */
static int32_t validate_map_header(void *user_data, const void *header,
    const void *expected)
{
    (void)user_data;
    return strcmp((const char *)header, (const char *)expected) != 0;
}

static void free_route_samples(void *user_data, void *samples)
{
    PharaohWindowsCustomScenario *const c = user_data;
    const PharaohSavedGameReadOperations *const ops = &c->reader->operations;
    ops->free_route_samples(ops->route_user_data != NULL ?
        ops->route_user_data : ops->user_data, samples);
}

static void rebuild_route(void *user_data, PharaohEditorRoute *route)
{
    PharaohWindowsCustomScenario *const c = user_data;
    const PharaohSavedGameReadOperations *const ops = &c->reader->operations;
    ops->rebuild_route(ops->route_user_data != NULL ?
        ops->route_user_data : ops->user_data, route);
}

/* The version upgrades are the saved-game reader's own: 0x004D4AE0 calls
   the same natives the saved-game read 0x004D41E0 does. */
static void run_upgrade(PharaohWindowsCustomScenario *c,
    enum PharaohSavedGameUpgrade step)
{
    const PharaohSavedGameReadOperations *const ops = &c->reader->operations;
    ops->upgrade[step](ops->upgrade_user_data[step] != NULL ?
        ops->upgrade_user_data[step] : ops->user_data);
}

static void upgrade_76(void *u) { run_upgrade(u, PHARAOH_SAVE_V76); }
static void upgrade_7f(void *u) { run_upgrade(u, PHARAOH_SAVE_V7F); }
static void upgrade_90(void *u) { run_upgrade(u, PHARAOH_SAVE_V90); }
static void upgrade_98(void *u) { run_upgrade(u, PHARAOH_SAVE_V98); }
static void upgrade_99(void *u) { run_upgrade(u, PHARAOH_SAVE_V99); }
static void upgrade_9b_first(void *u)
{ run_upgrade(u, PHARAOH_SAVE_V9B_BUILDINGS); }
static void upgrade_9b_second(void *u)
{ run_upgrade(u, PHARAOH_SAVE_V9B_WORDS); }
static void upgrade_9c(void *u) { run_upgrade(u, PHARAOH_SAVE_V9C); }

/* 0x004BD330 with ECX = 0x00D38360, the floodplain settings. */
static void upgrade_7d(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_floodplain_settings_set_defaults(c->storage->view.floodplain_settings);
}

static int32_t bind_descriptors(PharaohWindowsCustomScenario *c)
{
    const PharaohChunkDescriptor *const schema = c->reader->io.schema;
    uint32_t index;

    memset(c->descriptors, 0, sizeof(c->descriptors));
    c->descriptors[0] = (PharaohChunkDescriptor){0, c->map_name, 4, 1, NULL};
    for (index = 1; index < MAP_DESCRIPTORS; ++index) {
        const struct MapChunk *const m = &map_chunks[index];
        PharaohChunkDescriptor *const d = &c->descriptors[index];
        d->codec = m->codec;
        d->element_size = (int32_t)m->element_size;
        d->element_count = (int32_t)m->element_count;
        if (m->saved_chunk == 0) continue;
        {
            const PharaohChunkDescriptor *const s = &schema[m->saved_chunk];
            if (s->destination == NULL || (uint32_t)s->element_size *
                    (uint32_t)s->element_count !=
                    m->element_size * m->element_count)
                return 0;
            d->destination = s->destination;
            d->migrations = m->saved_chunk == 136 ? s->migrations : NULL;
        }
    }
    return 1;
}

/* ---- 0x004D5820 -------------------------------------------------------- */

/* The saved-game load reads its chunks through the CRT descriptor; the map
   load opens its file there too, so its reads take the same path. */
static int32_t read_chunk(void *user_data, int32_t file, void *out,
    uint32_t byte_count)
{
    PharaohWindowsCustomScenario *const c = user_data;
    return pharaoh_crt_read_descriptor_live(&c->inputs.host->crt.read,
        (uint32_t)file, out, byte_count);
}

/* 0x00568EAB, the CRT _open, and 0x005647EB, _close: the chunk reads go
   through the CRT descriptor, so the file is opened there too. */
static int32_t crt_open(void *user_data, const char *path, uint32_t flags)
{
    (void)user_data;
    return (int32_t)pharaoh_crt_open_default_sharing(
        pharaoh_windows_crt_runtime_open_shared, path, flags, 0);
}

static int32_t crt_close(void *user_data, int32_t file)
{
    PharaohWindowsCustomScenario *const c = user_data;
    return pharaoh_crt_close_descriptor(&c->inputs.host->crt.lowio,
        (uint32_t)file);
}

static int32_t crt_size(void *user_data, int32_t file)
{
    (void)user_data; (void)file;
    return -1;
}

static void restore_directory(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_file_directory_reset(&c->inputs.host->directory_reset);
}

static void load_scenario_settings(void *user_data)
{
    upgrade_7d(user_data);
}

static void parse_map_file(void *user_data, int32_t file)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_scenario_state_read(&c->state_read, file);
}

static void initialize_map_assets(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    PharaohMissionScene *const scene = c->inputs.scene;
    (void)pharaoh_mission_scene_run_init_step(scene,
        PHARAOH_INIT_MONUMENT_SCRIPTS);
    (void)pharaoh_mission_scene_run_init_step(scene,
        PHARAOH_INIT_EXTRA_SCRIPTS);
    (void)pharaoh_mission_scene_run_init_step(scene,
        PHARAOH_INIT_ENEMY_PROPERTIES);
}

/* 0x004F78A0(1) through 0x0056133C runs only when 0x00605A3C is 1, the
   editor, which this host does not run. The ratings bind 0x004F78A0 in the
   simulation; this editor arm reports once and keeps the cell. */
static int32_t calculate_monument_rating(void *user_data, int32_t factor)
{
    PharaohWindowsCustomScenario *const c = user_data;
    (void)factor;
    if (c->rating_reported == 0) {
        c->rating_reported = 1;
        pharaoh_windows_diagnostic_log(
            "LostTomb: map load monument rating 0x004F78A0 unbound\n");
    }
    return *c->map_file.stored_monument_rating;
}

/* ---- 0x004DE600 ---- */

static void reset_grids(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    c->inputs.reset_grids(c->inputs.runtime);
}

static void remove_extension(void *user_data, char *buffer)
{
    (void)user_data;
    pharaoh_file_remove_extension(buffer); /* 0x004CE3A0 */
}

static void copy_extension(void *user_data, const char *source,
    char *destination, int32_t count)
{
    (void)user_data;
    pharaoh_memory_copy_forward((const unsigned char *)source, /* 0x004CBEA0 */
        (unsigned char *)destination, count);
}

static void append_extension(void *user_data, char *buffer)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_file_append_extension(&c->inputs.host->file_path, buffer); /* 0x004CE3C0 */
}

static int32_t load_file(void *user_data, const char *path, int32_t mode)
{
    return pharaoh_windows_custom_scenario_load_map_file(user_data, path, mode);
}

/* 0x00444A80 reaches the empire objects 0x0077F748 through 0x00444A00,
   0x00443000, 0x00443040 and 0x00444A40. */
static int32_t trade_amount(void *user_data, int32_t city, int32_t resource)
{
    const PharaohWindowsCustomScenario *const c = user_data;
    return pharaoh_empire_object_trade_amount((const PharaohEmpireObjectRecord *)
        (const void *)c->storage->view.empire_objects, city, resource);
}

static int32_t city_sells(void *user_data, int32_t city, int32_t resource)
{
    const PharaohWindowsCustomScenario *const c = user_data;
    return (int32_t)pharaoh_empire_object_city_sells_resource(
        (const PharaohEmpireObjectRecord *)(const void *)c->storage->view.empire_objects,
        city, (uint32_t)resource);
}

static int32_t city_buys(void *user_data, int32_t city, int32_t resource)
{
    const PharaohWindowsCustomScenario *const c = user_data;
    return (int32_t)pharaoh_empire_object_city_buys_resource(
        (const PharaohEmpireObjectRecord *)(const void *)c->storage->view.empire_objects,
        city, (uint32_t)resource);
}

static void permission_set(void *user_data, int32_t city, int32_t resource,
    int32_t value)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_editor_permission_set(&c->permissions, city, resource, value);
}

static void normalize_permissions(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_editor_city_normalize_permissions(&c->cities);
}

static void initialize_map_grid(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    (void)pharaoh_mission_scene_run_init_step(c->inputs.scene,
        PHARAOH_INIT_MAP_GRID); /* 0x0046F7B0 */
}

static uint8_t map_inside(void *user_data, int32_t x, int32_t y)
{
    const PharaohSavedGameInitializeOperations *const ops =
        pharaoh_mission_scene_initialize(
            ((PharaohWindowsCustomScenario *)user_data)->inputs.scene)->operations;
    return ops->map_inside(ops->user_data, x, y); /* 0x0046F930 */
}

static void initialize_text_field(void *user_data, int32_t field,
    const char *text, int32_t max_length, int32_t width, int32_t restrict_punctuation,
    uint32_t font)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_text_input_field_initialize(&c->inputs.host->text_input, field, /* 0x004CC560 */
        (char *)(uintptr_t)text, max_length, width, (uint8_t)restrict_punctuation, font);
}

static void calculate_lookup(void *user_data, int32_t orientation,
    int32_t argument)
{
    const PharaohSavedGameInitializeOperations *const ops =
        pharaoh_mission_scene_initialize(
            ((PharaohWindowsCustomScenario *)user_data)->inputs.scene)->operations;
    ops->calculate_lookup(ops->user_data, orientation, argument); /* 0x00430530 */
}

/* The editor arm of 0x004DE600 (0x004BB090, then 0x004BBD40 on the river
   entry) runs when 0x00605A3C is 1: the front menu's Mission Editor row
   0x00418051 sets it before the editor's map selection. */
static int32_t bind_reserved_walkers(PharaohWindowsCustomScenario *c)
{
    PharaohWalkerCreateContext *const create =
        pharaoh_windows_simulation_walker_create(c->inputs.simulation);
    if (create == NULL) {
        if (c->editor_reported == 0) {
            c->editor_reported = 1;
            pharaoh_windows_diagnostic_log(
                "LostTomb: editor reserved walkers 0x004BB090 need the walker owner\n");
        }
        return 0;
    }
    c->reserved_walkers = (PharaohWalkerReservedInitContext){
        .walker_create = create, .invasion_reset = &c->invasion_reset,
        .cleared_counter = &c->walker_sequence_bcd5f4};
    return 1;
}
static void editor_prepare(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    if (bind_reserved_walkers(c))
        pharaoh_walker_reserved_initialize(&c->reserved_walkers); /* 0x004BB090 */
}
static void set_river_entry(void *user_data, int16_t x, int16_t y, int32_t enabled);
static void editor_center(void *user_data, int16_t x, int16_t y, int32_t mode)
{
    set_river_entry(user_data, x, y, mode); /* 0x004BBD40 */
}

static void report_step(PharaohWindowsCustomScenario *c, int32_t slot,
    uint32_t address)
{
    char line[80];
    if (c->step_reported[slot]) return;
    c->step_reported[slot] = 1;
    snprintf(line, sizeof line,
        "LostTomb: custom map load step 0x%08X unbound\n", (unsigned)address);
    pharaoh_windows_diagnostic_log(line);
}

static void simulation_step(PharaohWindowsCustomScenario *c, int32_t slot,
    uint32_t address)
{
    if (!pharaoh_windows_simulation_map_load_step(c->inputs.simulation, address,
            &c->distance))
        report_step(c, slot, address);
}

static void scene_step(PharaohWindowsCustomScenario *c, int32_t slot,
    int32_t step, uint32_t address)
{
    if (!pharaoh_mission_scene_run_init_step(c->inputs.scene, step))
        report_step(c, slot, address);
}

/* 0x004860D0 runs inside 0x004D5980 before the event reset; both draw
   from the one game generator. */
static void update_map(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    simulation_step(c, 2, 0x004860D0u);
}

static void flood_walkers(void *u) { simulation_step(u, 0, 0x004BBC10u); }
static void herds(void *u) { simulation_step(u, 1, 0x004BB3F0u); }
static void map_load_reset(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    if (!pharaoh_mission_scene_map_load_reset(c->inputs.scene,
            &c->inputs.host->game_random_generator, c, update_map)) {
        report_step(c, 3, 0x004D5980u);
    }
}
static void map_tiles(void *u) { scene_step(u, 4, PHARAOH_INIT_MAP_TILES, 0x004DEA50u); }
static void native_settlements(void *u) { simulation_step(u, 5, 0x0046D480u); }
static void map_bounds(void *u) { scene_step(u, 6, PHARAOH_INIT_MAP_BOUNDS, 0x004DDF90u); }
static void camera_bounds(void *u) { scene_step(u, 7, PHARAOH_INIT_CAMERA_BOUNDS, 0x004DE080u); }
static void route_reset(void *u) { scene_step(u, 8, PHARAOH_INIT_ROUTE_RESET, 0x00517A20u); }
static void water_routes(void *u) { scene_step(u, 9, PHARAOH_INIT_WATER_ROUTES, 0x005178B0u); }
static void citizen_routes(void *u) { scene_step(u, 10, PHARAOH_INIT_CITIZEN_ROUTES, 0x00517370u); }
static void noncitizen_routes(void *u)
{ scene_step(u, 11, PHARAOH_INIT_NONCITIZEN_ROUTES, 0x00517660u); }
static void wall_routes(void *u) { scene_step(u, 12, PHARAOH_INIT_WALL_ROUTES, 0x005178E0u); }

static int32_t bind_load_map(PharaohWindowsCustomScenario *c)
{
    PharaohSavedGameInitializeContext *const init =
        pharaoh_mission_scene_initialize(c->inputs.scene);
    PharaohScenarioLoadMapContext *const m = &c->load_map;
    PharaohWindowsStartupHost *const host = c->inputs.host;
    if (c->inputs.reset_grids == NULL || c->inputs.simulation == NULL ||
        c->inputs.construction == NULL || init->operations == NULL ||
        init->scenario_geometry == NULL || init->geometry == NULL ||
        init->invasion_x == NULL || init->invasion_y == NULL ||
        init->diamond_x_min == NULL || init->diamond_y_min == NULL ||
        init->city_view_orientation == NULL || host->sprite_tags == NULL ||
        host->game_random_generator.values == NULL ||
        host->game_random_generator.pool == NULL ||
        host->game_random_generator.pool_index == NULL ||
        c->storage->view.empire_objects == NULL)
        return 0;
    pharaoh_windows_city_construction_distance_cells(c->inputs.construction,
        &c->distance.distance_x, &c->distance.distance_y);
    c->permissions = (PharaohEditorPermissionState){
        .records = (PharaohEditorPermissionRecord *)(void *)c->storage->view.empire_objects};
    c->cities = (PharaohEditorCityDetailState){
        .cities = (PharaohEditorCityRecord *)(void *)c->storage->view.empire_objects,
        .trade_amount = trade_amount, .city_sells = city_sells,
        .city_buys = city_buys, .permission_set = permission_set, .user_data = c};
    *m = (PharaohScenarioLoadMapContext){
        .user_data = c,
        .reset_before_load = reset_grids,          /* 0x0046FA40 */
        .directory_capture = remove_extension,
        .select_filename = copy_extension,
        .directory_restore = append_extension,
        .path_prefix = "maps\\",                   /* 0x0057626C */
        .filename_source = "map",                  /* 0x00576274 */
        .directory_buffer = cell(c, 0x00e37078u, 64),
        .selected_filename = host->file_path.extension, /* 0x00E38AEC */
        .load_map_file = load_file,                /* 0x004D5820 */
        .after_file_load = normalize_permissions,  /* 0x00444A80 */
        .scenario_coordinates = (const uint32_t *)(const void *)init->scenario_geometry,
        .active_coordinates = (uint32_t *)(void *)init->geometry, /* 0x00BCA2D0 */
        .initialize_map_position = initialize_map_grid,
        .point_x = init->invasion_x,               /* 0x00784BC0 */
        .point_y = init->invasion_y,               /* 0x00784BE0 */
        .point_count = 16,
        .map_origin_x = init->diamond_x_min,       /* 0x00BCA2E8 */
        .map_origin_y = init->diamond_y_min,       /* 0x00BCA2EC */
        .valid_map_point = map_inside,
        .draw_text = initialize_text_field,
        .title = cell(c, 0x00784914u, 64),
        .description = cell(c, 0x00784954u, 512),
        .text_color = &host->sprite_tags[634].image_index, /* 0x00F56F84 */
        .calculate_lookup = calculate_lookup,
        .orientation = (const uint32_t *)(const void *)init->city_view_orientation, /* 0x00E94E04 */
        .editor_mode = c->inputs.editor_mode,
        .editor_prepare = editor_prepare,
        .editor_bounds = cell(c, 0x00784c8cu, 8),
        .editor_center = editor_center,
        .final_steps = {flood_walkers, herds, map_load_reset, map_tiles,
            native_settlements, map_bounds, camera_bounds, route_reset,
            water_routes, citizen_routes, noncitizen_routes, wall_routes}};
    return m->directory_buffer != NULL && m->title != NULL &&
        m->description != NULL && m->editor_bounds != NULL &&
        c->distance.distance_x != NULL;
}

/* ---- 0x004DE820 ---- */

static void load_map_step(void *user_data)
{
    pharaoh_windows_custom_scenario_load_map(user_data); /* 0x004DE600 */
}

static void copy_scenario_data(void *user_data, const void *source,
    void *destination, uint32_t count)
{
    (void)user_data;
    pharaoh_memory_copy_forward_words64(source, destination, (int)count); /* 0x0040F860 */
}

static void set_river_entry(void *user_data, int16_t x, int16_t y, int32_t enabled)
{
    PharaohWindowsCustomScenario *const c = user_data;
    if (pharaoh_windows_simulation_set_river_entry(c->inputs.simulation, x, y,
            enabled) || c->river_reported) return;
    c->river_reported = 1;
    pharaoh_windows_diagnostic_log(
        "LostTomb: custom map load step 0x004BBD40 unbound\n");
}

static void reset_scenario_records(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_editor_record_pool_clear(cell(c, 0x0077af00u, 0x2260), /* 0x00444B10 */
        cell(c, 0x0077aefcu, 4));
}

static void empire_scroll_bounds(void *user_data)
{
    PharaohWindowsCustomScenario *const c = user_data;
    pharaoh_empire_check_scroll_boundaries_borrowed(&c->scroll_bounds); /* 0x00442800 */
}

static void building_menu(void *u) { scene_step(u, 13, PHARAOH_INIT_BUILDING_MENU, 0x00404350u); }
static void sidebar(void *u) { scene_step(u, 14, PHARAOH_INIT_SIDEBAR, 0x004051A0u); }

/* 0x005D2A10..0x005D2A20: the empire map's content size and insets. */
static const int32_t empire_bounds[5] = {1200, 1600, 16, 16, 130};

static int32_t bind_init_custom(PharaohWindowsCustomScenario *c)
{
    PharaohSavedGameInitializeContext *const init =
        pharaoh_mission_scene_initialize(c->inputs.scene);
    const PharaohSavedSceneViews *const v = &c->storage->view;
    PharaohCampaignMissionEntry *const entry =
        pharaoh_mission_scene_entry(c->inputs.scene);
    PharaohWindowsStartupHost *const host = c->inputs.host;
    PharaohScenarioInitCustomContext *const m = &c->init_custom;
    if (entry == NULL || entry->start == NULL ||
        entry->start->difficulty_percentages == NULL ||
        v->current_player == NULL || v->players == NULL ||
        v->empire_cities == NULL || v->routes == NULL)
        return 0;
    c->city_init = (PharaohEmpireCityInitContext){
        .objects = (PharaohEmpireObjectRecord *)(void *)v->empire_objects,
        .cities = (PharaohEmpireCityRecord *)(void *)v->empire_cities, /* 0x0077DE00 */
        .routes = (const PharaohEmpireRouteRecord *)(const void *)v->routes, /* 0x00776FB0 */
        .trade_amounts = cell(c, 0x0077592cu, 20 * sizeof(PharaohEmpireTradeAmounts)),
        .trade_amount_defaults = cell(c, 0x0077646cu, 20 * sizeof(PharaohEmpireTradeAmounts))};
    c->scroll_bounds = (PharaohEmpireScrollBorrowedBounds){
        .x = cell(c, 0x00775910u, 4), .y = cell(c, 0x0077590cu, 4),
        .content_width = &empire_bounds[0], .content_height = &empire_bounds[1],
        .horizontal_inset = &empire_bounds[2], .top_inset = &empire_bounds[3],
        .bottom_inset = &empire_bounds[4],
        .window_width = &host->graphics.render_width,   /* 0x00E38D9C */
        .window_height = &host->graphics.render_height}; /* 0x00E38D98 */
    *m = (PharaohScenarioInitCustomContext){
        .user_data = c,
        .current_player = v->current_player,         /* 0x00EAAC28 */
        .load_map = load_map_step,
        .normalize_scenario_data = copy_scenario_data,
        .scenario_data = cell(c, 0x007848d8u, 0x638),
        .editor_mode = c->inputs.editor_mode,
        .river_entry_exit = cell(c, 0x00784c8cu, 8),
        .set_river_entry = set_river_entry,          /* 0x004BBD40 */
        .post_load_steps = {water_routes, citizen_routes, noncitizen_routes,
            wall_routes},
        .exit_coordinates = cell(c, 0x00784c64u, 4),
        .quake_coordinates = cell(c, 0x00784c68u, 4),
        .map_width = (const uint32_t *)(const void *)&init->geometry->width,
        .map_height = (const uint32_t *)(const void *)&init->geometry->height,
        .map_grid_start = (const uint32_t *)(const void *)&init->geometry->grid_start,
        .players = v->players,                       /* 0x00EA1870 */
        .empire_city_init = &c->city_init,           /* 0x00444720 */
        /* 0x00E39080. The difficulty the player chose is the settings
           cell, which 0x005405B0 also reads; the saved chunk holding the
           same address is the loaded game's copy. */
        .difficulty_index = (const uint32_t *)(const void *)&host->settings.difficulty,
        .difficulty_percentages = entry->start->difficulty_percentages, /* 0x005D1960 */
        .initial_funds = cell(c, 0x007848f8u, 4),
        .scenario_start_year = cell(c, 0x007848d8u, 2),
        .scenario_climate = cell(c, 0x007848dcu, 2),
        .housing_goal_enabled = cell(c, 0x00784c48u, 4),
        .housing_goal_years = cell(c, 0x00784c4cu, 4),
        .monument_goal_enabled = cell(c, 0x00784c50u, 4),
        .monument_goal_years = cell(c, 0x00784c54u, 4),
        .current_year = cell(c, 0x0078d7bcu, 4),
        .maximum_year = cell(c, 0x0078d7b8u, 4),
        .current_climate = init->current_climate,     /* 0x00784F10 */
        .reset_scenario_records = reset_scenario_records,
        .scroll_by_climate = cell(c, 0x007843d8u, 3 * 32),
        .scroll_climate_stride = 32,
        .scroll_x = c->scroll_bounds.x, .scroll_y = c->scroll_bounds.y,
        .final_steps = {empire_scroll_bounds, building_menu, sidebar}};
    return c->city_init.trade_amounts != NULL &&
        c->city_init.trade_amount_defaults != NULL &&
        c->scroll_bounds.x != NULL && c->scroll_bounds.y != NULL &&
        m->scenario_data != NULL && m->river_entry_exit != NULL &&
        m->exit_coordinates != NULL && m->quake_coordinates != NULL &&
        m->initial_funds != NULL && m->scenario_start_year != NULL &&
        m->scenario_climate != NULL && m->housing_goal_enabled != NULL &&
        m->housing_goal_years != NULL && m->monument_goal_enabled != NULL &&
        m->monument_goal_years != NULL && m->current_year != NULL &&
        m->maximum_year != NULL && m->scroll_by_climate != NULL &&
        cell(c, 0x0077af00u, 0x2260) != NULL && cell(c, 0x0077aefcu, 4) != NULL;
}

/* ---- 0x00540A10 ---- */

static PharaohWindowsCustomScenario *self(void *user_data) { return user_data; }

static void message_reset(void *u)
{
    pharaoh_city_message_initialize_scenario( /* 0x004E1770 */
        pharaoh_mission_scene_messages(self(u)->inputs.scene));
}
static void game_state_init(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    const int32_t *const collapsed =
        pharaoh_windows_city_ui_collapsed_cell(c->inputs.host);
    /* 0x00540B50 reads 0x00F53F78 when it runs. */
    c->game_state.viewport_mode = collapsed != NULL ? *collapsed : 0;
    /* 0x004E2AB0 reads 0x00E38DB0 when it runs. */
    c->warning_clear.screen_width = c->inputs.host->graphics.screen_width;
    pharaoh_game_state_initialize(&c->game_state);
}
static void tables_clear(void *u)
{
    pharaoh_native_tables_clear_0040f250(self(u)->table_605a6c, self(u)->table_605b38);
}
static void city_sound(void *u) { scene_step(u, 15, PHARAOH_INIT_CITY_SOUND, 0x0041D730u); }
static void state_pair(void *u) { scene_step(u, 16, PHARAOH_INIT_STATE_PAIR, 0x0041DF60u); }
static void fill_ones(void *u) { pharaoh_native_fill_ones_00404330(self(u)->table_70a8dc); }
static void buildings_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_building_clear_all(c->storage->view.buildings, /* 0x0046A230 */
        cell(c, 0x0078d78cu, 4), cell(c, 0x0078d7b4u, 4));
}
static void storages_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_building_storage_clear_all(cell(c, 0x007900b8u, /* 0x0046B0E0 */
        PHARAOH_BUILDING_STORAGE_COUNT * sizeof(PharaohBuildingStorageRecord)));
}
static void ferry_queues_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_ferry_queues_clear_all(cell(c, 0x00eaaf68u, /* 0x0046EFB0 */
        PHARAOH_FERRY_QUEUE_COUNT * sizeof(PharaohFerryQueueRecord)));
}
static void ferry_paths_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_ferry_paths_clear_all(cell(c, 0x009784d8u, /* 0x0046F120 */
        PHARAOH_FERRY_QUEUE_COUNT * sizeof(PharaohFerryPathRecord)));
}
static void ships_reset(void *u) { pharaoh_native_ship_records_reset_0046a260(self(u)->ships); }
static void walkers_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    PharaohWindowsSimulationNewGameCells cells;
    pharaoh_windows_simulation_new_game_cells(c->inputs.simulation, &cells);
    pharaoh_walker_init_scenario(c->storage->view.walkers, /* 0x004B4760 */
        cells.highest_walker, &c->walker_sequence_bcd5f4);
}
static void formations_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_formation_clear_all(cell(c, 0x00bcb9c8u, /* 0x004B8290 */
        50 * sizeof(PharaohFormationTotalsRecord)), cell(c, 0x00bcb9bcu, 4),
        cell(c, 0x00bcb9b8u, 4), cell(c, 0x00bcb9b4u, 4));
}
static void large_tables_clear(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_native_large_tables_clear_004b32a0( /* 0x004B32A0 */
        cell(c, 0x00c8ad38u, 125000u * 4u), cell(c, 0x00d04e58u, 500u * 4u));
}
static void initialize_custom(void *u) { pharaoh_windows_custom_scenario_init(u); }

/* ---- 0x004DE430, the editor's map reset ---- */

/* 0x005E2A64: width, height, grid start and border of the six map sizes. */
static const PharaohEditorMapSize editor_map_sizes[6] = {
    {56, 56, 19694, 172}, {84, 84, 16488, 144}, {112, 112, 13282, 116},
    {140, 140, 10076, 88}, {170, 170, 6641, 58}, {226, 226, 229, 2}};

/* The reset's values reach the scenario record before 0x0046F7B0 reads the
   live geometry: the size into 0x00784904 and 0x00BCA2D0, and -1 into the
   entry, exit, quake and river points, the invasion points and the
   short, fishing, wide and sea-landing point lists. */
static void map_reset_publish(PharaohWindowsCustomScenario *c)
{
    const PharaohEditorMapResetState *const s = &c->map_reset;
    PharaohSavedGameInitializeContext *const init =
        pharaoh_mission_scene_initialize(c->inputs.scene);
    PharaohScenarioMetadata *const m =
        (PharaohScenarioMetadata *)(void *)c->storage->view.metadata;
    int16_t *const words[PHARAOH_EDITOR_RESET_WORD_SLOTS] = {
        &m->land_entry_x, &m->land_entry_y, &m->land_exit_x, &m->land_exit_y,
        &m->quake_x, &m->quake_y, &m->river_entry_x, &m->river_entry_y,
        &m->river_exit_x, &m->river_exit_y};
    void *const dwords[PHARAOH_EDITOR_RESET_DWORD_SLOTS] = {
        &m->fishing_point_x[0], &m->fishing_point_y[0], &m->fishing_point_x[2],
        &m->fishing_point_y[2], &m->fishing_point_x[4], &m->fishing_point_y[4],
        &m->fishing_point_x[6], &m->wide_entry_x[0], &m->fishing_point_y[6],
        &m->wide_entry_x[1], &m->wide_entry_y[0], &m->wide_entry_x[2],
        &m->wide_entry_y[1], &m->wide_entry_x[3], &m->wide_entry_y[2],
        &m->sea_landing_x[0], &m->wide_entry_y[3], &m->sea_landing_x[1],
        &m->short_entry_y[0], &m->sea_landing_y[0], &m->sea_landing_x[2],
        &m->short_entry_y[2], &m->sea_landing_y[1], &m->short_entry_x[0],
        &m->sea_landing_y[2], &m->short_entry_x[2]};
    uint32_t i;
    m->map_width = s->dimensions[0];
    m->map_height = s->dimensions[1];
    m->map_grid_start = s->dimensions[2];
    m->map_grid_border = s->dimensions[3];
    for (i = 0; i < PHARAOH_EDITOR_RESET_WORD_SLOTS; ++i)
        *words[i] = s->word_slots[i];
    for (i = 0; i < PHARAOH_EDITOR_RESET_WORD_PAIRS; ++i) {
        init->invasion_x[i] = s->paired_words_low[i];
        init->invasion_y[i] = s->paired_words_high[i];
    }
    for (i = 0; i < PHARAOH_EDITOR_RESET_DWORD_SLOTS; ++i)
        memcpy(dwords[i], &s->dword_slots[i], sizeof(int32_t));
    init->geometry->width = m->map_width;
    init->geometry->height = m->map_height;
    init->geometry->grid_start = m->map_grid_start;
    init->geometry->grid_border = m->map_grid_border;
}
static void map_reset_rows(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    map_reset_publish(c);
    initialize_map_grid(c); /* 0x0046F7B0 */
}
static void map_reset_setup(void *u, int32_t orientation)
{
    calculate_lookup(u, orientation, 1); /* 0x00430530 */
}
static void map_reset_connect(void *u, int32_t left, int32_t top,
    int32_t right, int32_t bottom, int32_t first, int32_t second)
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_map_refresh_empty_region(pharaoh_mission_scene_surface(c->inputs.scene),
        left, top, right, bottom, (uint8_t)first, (uint8_t)second); /* 0x004767D0 */
}
/* 0x004DE430 for map size `size` (0..5). */
static void editor_map_reset_size(PharaohWindowsCustomScenario *c, int32_t size)
{
    PharaohSavedGameInitializeContext *const init =
        pharaoh_mission_scene_initialize(c->inputs.scene);
    const PharaohCityViewContext *const view =
        pharaoh_mission_scene_view(c->inputs.scene);
    PharaohEditorMapResetState *const s = &c->map_reset;
    *s = (PharaohEditorMapResetState){
        .sizes = editor_map_sizes,
        .grid = {.row_left = pharaoh_mission_scene_row_x_start(c->inputs.scene),
            .row_right = pharaoh_mission_scene_row_x_end(c->inputs.scene),
            .row_offsets = pharaoh_mission_scene_row_start_offset(c->inputs.scene),
            .images = pharaoh_saved_scene_native_symbol(c->storage,
                PHARAOH_SCENE_NATIVE_IMAGE_GRID, 228u * 228u * 4u)},
        .orientation = *init->city_view_orientation,
        .prepare_rows = map_reset_rows, .prepare_offsets = reset_grids,
        .setup_map = map_reset_setup, .connect_map = map_reset_connect,
        .refresh_terrain = map_bounds, .refresh_regions = camera_bounds,
        .refresh_editor = route_reset, .refresh_images = citizen_routes,
        .refresh_edges = noncitizen_routes, .refresh_final = wall_routes,
        .user_data = c};
    if (s->grid.images == NULL || c->storage->view.metadata == NULL) {
        report_step(c, 13, 0x004DE430u);
        return;
    }
    pharaoh_editor_map_reset(s, size);
    *view->state->camera_x = s->camera_x;            /* 0x00BCA2BC */
    *view->state->camera_y = s->camera_y;            /* 0x00BCA2C0 */
    *init->map_view_orientation = s->map_view_orientation; /* 0x00BCA2E0 */
}
/* 0x00540A10 calls 0x004DE430 with size 3 before 0x00443EA0. */
static void editor_map_reset(void *u) { editor_map_reset_size(u, 3); }
static int32_t editor_new_map(void *u, int32_t size, int32_t editor_records)
{
    return pharaoh_windows_custom_scenario_editor_new_map(u, size, editor_records);
}

/* ---- The empire file (0x00443EA0) ------------------------------------- */
/* The file names 0x005D2A24 ("Pharaoh.emp", 0x005D2EB4) and 0x005D2A28
   ("Pharaoh2.emp", 0x005D2EA4) and the open mode 0x005D2EC0. */
static const char *const empire_file_first = "Pharaoh.emp";
static const char *const empire_file_second = "Pharaoh2.emp";
static const char empire_file_mode[] = "r+b";

static int32_t empire_handle_read(void *user_data, int32_t file,
    void *out, uint32_t bytes)
{
    (void)user_data;
    return pharaoh_windows_startup_handle_read(file, out, bytes);
}
static int32_t empire_handle_seek(void *user_data, int32_t file,
    int32_t offset, int32_t origin)
{
    (void)user_data;
    return pharaoh_windows_startup_handle_seek(file, offset, origin);
}
/* 0x00568EAB, 0x005664D5 and 0x005647EB behind the append 0x004CE980;
   its seek is 0x005662E3. */
static int32_t empire_crt_open(void *user_data, const char *path,
    uint32_t flags, uint32_t permissions)
{
    (void)user_data;
    return (int32_t)pharaoh_crt_open_default_sharing(
        pharaoh_windows_crt_runtime_open_shared, path, flags, permissions);
}
static int32_t empire_crt_write(void *user_data, int32_t file,
    const void *buffer, uint32_t bytes)
{
    PharaohWindowsCustomScenario *const c = user_data;
    return pharaoh_crt_write_descriptor_live(&c->inputs.host->crt.write,
        (uint32_t)file, buffer, bytes);
}
static int32_t empire_crt_seek(void *user_data, int32_t file,
    int32_t offset, int32_t origin)
{
    PharaohWindowsCustomScenario *const c = user_data;
    return (int32_t)pharaoh_crt_seek_descriptor(&c->inputs.host->crt.lowio,
        (uint32_t)file, offset, (uint32_t)origin);
}
static void empire_read_part(void *u, const char *file, void *buffer,
    int32_t size, int32_t offset) /* 0x004CE480 */
{
    PharaohWindowsCustomScenario *const c = u;
    (void)pharaoh_file_read_part(&c->empire_read, file, buffer, size, offset);
}
static void empire_append(void *u, const char *file, const void *buffer,
    int32_t size) /* 0x004CE980 */
{
    PharaohWindowsCustomScenario *const c = u;
    (void)pharaoh_file_append(&c->empire_append, file, buffer, size);
}
static void empire_write_part(void *u, const char *file, const void *buffer,
    int32_t size, int32_t offset) /* 0x004CE920 */
{
    PharaohWindowsCustomScenario *const c = u;
    (void)pharaoh_file_write_part(&c->empire_append, file, buffer, size, offset);
}
static void empire_upgrade_flags(void *u) /* 0x004D19E0 */
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_game_file_upgrade_empire_object_flags(c->storage->view.empire_objects);
}
static void empire_free(void *u, void *block) /* 0x00561A2B */
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_crt_free(&c->inputs.host->crt.heap, block);
}
static void *empire_allocate(void *u, uint32_t size) /* 0x00561A1D */
{
    PharaohWindowsCustomScenario *const c = u;
    return pharaoh_crt_operator_new(&c->inputs.host->crt.heap, size);
}
static int32_t empire_samples(void *u, uint8_t *route, int32_t from,
    int32_t to, int32_t written) /* 0x00445D10 */
{
    (void)u;
    return pharaoh_empire_route_segment_generate_samples(
        (PharaohEmpireRouteRecord *)(void *)route, from, to, (uint32_t)written);
}
static void empire_bind_cities(void *u, uint8_t *route) /* 0x00407F90 */
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_saved_route_bind_cities((PharaohEditorRoute *)(void *)route,
        &pharaoh_mission_scene_reader(c->inputs.scene)->routes);
}
static void empire_object_images(void *u) /* 0x00442660 */
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_empire_refresh_object_images(
        pharaoh_mission_scene_empire_images(c->inputs.scene));
}
static void empire_city_dimensions(void *u) /* 0x004426C0 */
{
    PharaohWindowsCustomScenario *const c = u;
    pharaoh_empire_refresh_city_image_dimensions(
        pharaoh_mission_scene_empire_images(c->inputs.scene));
}
static void *empire_open(void *u, const char *file, const char *mode) /* 0x00561A0A */
{
    (void)u;
    return pharaoh_windows_crt_runtime_fopen(file, mode);
}
static int32_t empire_file_number(void *u, void *stream) /* 0x0056B22E */
{
    (void)u;
    return (int32_t)pharaoh_crt_stream_descriptor(
        (const PharaohCrtFileStream *)stream);
}
static int32_t empire_file_length(void *u, int32_t file) /* 0x0056B1B6 */
{
    PharaohWindowsCustomScenario *const c = u;
    return pharaoh_crt_file_length(&c->inputs.host->crt.lowio, (uint32_t)file);
}
static int32_t empire_close(void *u, void *stream) /* 0x00561994 */
{
    (void)u;
    return pharaoh_windows_crt_runtime_fclose(stream);
}
static int32_t bind_empire_file(PharaohWindowsCustomScenario *c)
{
    PharaohWindowsStartupHost *const h = c->inputs.host;
    PharaohSavedGameInitializeContext *const init =
        pharaoh_mission_scene_initialize(c->inputs.scene);
    c->empire_read_operations = (PharaohFileReadPartOperations){
        empire_handle_seek, empire_handle_read};
    c->empire_read = (PharaohFileReadPartContext){&h->file_size,
        &c->empire_read_operations, c, &h->media_root, &h->directory_reset,
        &h->text_selection, h->media_root_path};
    c->empire_write_operations = (PharaohFileWriteOperations){
        empire_crt_open, empire_crt_write, crt_close};
    c->empire_writer = (PharaohFileWriteContext){&c->empire_write_operations, c};
    c->empire_seek_operations = (PharaohFilePositionedWriteOperations){empire_crt_seek};
    c->empire_append = (PharaohFilePositionedWriteContext){&c->empire_writer,
        &c->empire_seek_operations};
    c->empire_file_operations = (PharaohEmpireFileOperations){.user_data = c,
        .read_part = empire_read_part, .write_part = empire_write_part,
        .upgrade_object_flags = empire_upgrade_flags, .free_memory = empire_free,
        .allocate = empire_allocate, .generate_samples = empire_samples,
        .bind_cities = empire_bind_cities, .refresh_object_images = empire_object_images,
        .refresh_city_dimensions = empire_city_dimensions, .open = empire_open,
        .file_number = empire_file_number, .file_length = empire_file_length,
        .close = empire_close, .append = empire_append};
    c->empire_file = (PharaohEmpireFileContext){.file_name = &empire_file_second,
        .first_file_name = &empire_file_first,
        .slot_headers = pharaoh_saved_scene_native_symbol(c->storage,
            PHARAOH_SCENE_NATIVE_EMPIRE_SLOT_VIEWS, 40u * 0x20u),
        .current_slot = init->current_climate,
        .objects = (uint8_t *)(void *)c->storage->view.empire_objects,
        .routes = (uint8_t *)(void *)c->storage->view.routes,
        .read_mode = empire_file_mode};
    return c->empire_file.slot_headers != NULL && c->empire_file.current_slot != NULL &&
        c->empire_file.objects != NULL && c->empire_file.routes != NULL &&
        pharaoh_mission_scene_empire_images(c->inputs.scene) != NULL;
}
/* 0x00443EA0 with 1 (0x00540A10): the second file Pharaoh2.emp. A file of
   the full size is only read; a short one would be padded first. The
   custom map load that follows replaces the objects and routes again. */
static void editor_empire_file(void *u)
{
    PharaohWindowsCustomScenario *const c = u;
    if (!bind_empire_file(c)) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: editor empire file 0x00443EA0 unbound\n");
        return;
    }
    pharaoh_empire_file_open(&c->empire_file, &c->empire_file_operations, 1);
}

void pharaoh_windows_custom_scenario_empire_load_slot(void *custom, int32_t slot)
{
    PharaohWindowsCustomScenario *const c = custom;
    if (c == NULL || !bind_empire_file(c)) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: empire file slot load 0x00444270 unbound\n");
        return;
    }
    pharaoh_empire_file_load_slot(&c->empire_file, &c->empire_file_operations, slot);
}

static int32_t bind_setup(PharaohWindowsCustomScenario *c)
{
    PharaohSavedGameInitializeContext *const init =
        pharaoh_mission_scene_initialize(c->inputs.scene);
    const PharaohSavedSceneViews *const v = &c->storage->view;
    PharaohWindowsStartupHost *const host = c->inputs.host;
    PharaohCampaignMissionEntry *const entry =
        pharaoh_mission_scene_entry(c->inputs.scene);
    PharaohWindowsCityMessages *const messages =
        pharaoh_windows_simulation_city_messages(c->inputs.simulation);
    const PharaohMissionSceneProgram *const program =
        pharaoh_mission_scene_program(c->inputs.scene);
    PharaohWindowsSimulationNewGameCells sim;
    PharaohScenarioPlayerRuntime *const player_one = &v->players[1];
    uint32_t i;

    pharaoh_windows_simulation_new_game_cells(c->inputs.simulation, &sim);
    if (sim.outcome == NULL || messages == NULL || program == NULL ||
        program->surface_tables == NULL || c->inputs.construction_tool == NULL ||
        entry->start->player_name_destination == NULL)
        return 0;
    for (i = 0; i < 5; ++i) {
        c->warning_positions[i][0] = 300;
        c->warning_positions[i][1] = (int32_t)(30 + 25 * i);
    }
    c->player_init = (PharaohScenarioPlayerInitContext){
        .player_records = (uint8_t *)(void *)v->players,     /* 0x00EA1870 */
        .word_00ea186c = cell(c, 0x00ea186cu, 2),
        .flag_00ea1820 = pharaoh_mission_scene_derived_flag(c->inputs.scene)};
    c->invasion_reset = (PharaohScenarioInvasionResetContext){
        .event_count = cell(c, 0x00785d70u, 4),
        .invasion_search_flag = sim.invasion_search_flag,
        .current_event_index = sim.current_event_index};
    c->invasion_reset.events = c->invasion_reset.event_count != NULL ?
        (PharaohScenarioEvent *)(void *)((uint8_t *)(void *)
            c->invasion_reset.event_count + 4) : NULL;
    for (i = 0; i < 5; ++i)
        c->invasion_reset.invasion_amounts[i] = cell(c, 0x00d0562cu + 4u * i, 4);
    for (i = 0; i < 41; ++i)
        c->walker_names.name_ids[i] = cell(c, 0x00d05640u + 4u * i, 4);
    c->walker_names.random = pharaoh_mission_scene_random(c->inputs.scene); /* 0x00604950 */
    for (i = 0; i < 17; ++i)
        c->runtime_reset.words_78d7a0[i] =
            optional_cell(c, 0x0078d7a0u + 4u * i, 4);
    for (i = 0; i < 12; ++i)
        c->runtime_reset.words_78d5c0[i] =
            optional_cell(c, 0x0078d5c0u + 4u * i, 4);
    /* 0x0078D5C8/5CC/5DC/5E0 are the simulation's tick-47 counters. */
    c->runtime_reset.words_78d5c0[2] = sim.tick47[0];
    c->runtime_reset.words_78d5c0[3] = sim.tick47[1];
    c->runtime_reset.words_78d5c0[7] = sim.tick47[2];
    c->runtime_reset.words_78d5c0[8] = sim.tick47[3];
    c->runtime_reset.word_78d78c = cell(c, 0x0078d78cu, 4);
    /* 0x0078D3EC and 0x0078D4B8 have no cell in this host; the reset skips
       a NULL cell. */
    for (i = 0; i < 51; ++i) {
        c->runtime_reset.words_78d3ec[i] =
            optional_cell(c, 0x0078d3ecu + 4u * i, 4);
        c->runtime_reset.words_78d4b8[i] =
            optional_cell(c, 0x0078d4b8u + 4u * i, 4);
    }
    c->game_state_cells = (PharaohGameStateInitState){
        .victory_state = sim.outcome,
        .debug_cell_78d7dc = (int32_t *)(void *)c->inputs.debug_78d7dc,
        .debug_cell_78d7d8 = (int32_t *)(void *)c->inputs.debug_78d7d8,
        .debug_cell_78d7d4 = (int32_t *)(void *)c->inputs.debug_78d7d4,
        .city_view_orientation = init->city_view_orientation,
        .map_view_orientation = init->map_view_orientation};
    c->text_buffers = (PharaohGameStateInitTextBuffers){
        /* 0x00E38E74, the settings record's player name: the cell field 1
           edits once the dispatch binds it. */
        .field_1_buffer = host->settings.player_name,
        /* 0x00E37100 belongs to the dispatch, which binds field 2 to it
           after this unit is made; setup reads it then. */
        .file_dialog_name = NULL,
        .scenario_map_name = c->load_map.directory_buffer,          /* 0x00E37078 */
        .field_5_buffer = (char *)(uintptr_t)c->load_map.title,     /* 0x00784914 */
        .field_6_buffer = (char *)(uintptr_t)c->load_map.description, /* 0x00784954 */
        .cheat_input_text = c->cheat_text};
    c->warning_clear = (PharaohCityWarningClearContext){
        .screen_width = host->graphics.screen_width,       /* 0x00E38DB0 */
        .warning_state = (int32_t *)(void *)messages->warning_state, /* 0x00F53F34 */
        .warning_positions = &c->warning_positions,
        .warnings = &messages->warning_slots};              /* 0x00E94E28 */
    c->rings = (PharaohMapRingInitContext){
        .ring_offsets = (PharaohRingOffsetTables *)(uintptr_t)program->surface_tables->rings,
        .distance_grid_offsets = (int16_t *)(uintptr_t)program->surface_tables->distance_offsets};
    c->game_state = (PharaohGameStateInitContext){
        .state = &c->game_state_cells, .text_buffers = &c->text_buffers,
        .text_input_state = &host->text_input, .city_warning_clear = &c->warning_clear,
        .map_ring = &c->rings,
        .city_view = (PharaohCityViewContext *)(uintptr_t)pharaoh_mission_scene_view(c->inputs.scene),
        .random_generator = &host->game_random_generator,
        .text_format_primary = host->sprite_tags[634].image_index,    /* 0x00F56F84 */
        .text_format_secondary = host->sprite_tags[637].image_index}; /* 0x00F56F9C */
    c->setup = (PharaohScenarioNewGameSetupContext){
        .user_data = c,
        .victory_state = sim.outcome, .victory_forced = sim.force_win,
        .victory_cheated = c->inputs.victory_cheated,
        .editor_construction_tool = (uint32_t *)(void *)c->inputs.construction_tool,
        .player_init = &c->player_init,
        .current_player = v->current_player,
        .player_flag_2 = &player_one->player_active,        /* 0x00EA624A */
        .player_flag_3 = &player_one->native_value_0003,    /* 0x00EA624B */
        .reset_steps_before_invasion = {message_reset, game_state_init,
            tables_clear, city_sound, state_pair, fill_ones, buildings_clear,
            storages_clear, ferry_queues_clear, ferry_paths_clear, ships_reset,
            walkers_clear},
        .invasion_reset = &c->invasion_reset,               /* 0x004B8C90 */
        .walker_name_init = &c->walker_names,               /* 0x004B58D0 */
        .reset_steps_after_walker_names = {formations_clear, large_tables_clear},
        .runtime_reset = &c->runtime_reset,                 /* 0x00451BE0 */
        .editor_mode = c->inputs.editor_mode,
        .current_climate = init->current_climate,
        .editor_steps_before_city_init = {editor_map_reset, editor_empire_file},
        .empire_city_init = &c->city_init,
        .editor_step_after_city_init = reset_scenario_records, /* 0x00444B10 */
        .walker_reserved_init = &c->reserved_walkers,          /* 0x004BB090 */
        .initialize_custom_scenario = initialize_custom,    /* 0x004DE820 */
        .current_player_name = host->settings.player_name,  /* 0x00E38E74 */
        .player_name = entry->start->player_name_destination, /* 0x00EA184C */
        .player_name_initialized = cell(c, 0x00ea186du, 1),
        .difficulty_index = (const uint32_t *)(const void *)&host->settings.difficulty,
        .difficulty_percentages = entry->start->difficulty_percentages,
        .player_treasury = &player_one->treasury}; /* 0x00EA6254 */
    if (c->player_init.word_00ea186c == NULL || c->invasion_reset.event_count == NULL ||
        c->walker_names.random == NULL || c->setup.player_name_initialized == NULL ||
        cell(c, 0x0078d78cu, 4) == NULL || cell(c, 0x0078d7b4u, 4) == NULL ||
        cell(c, 0x007900b8u, PHARAOH_BUILDING_STORAGE_COUNT *
            sizeof(PharaohBuildingStorageRecord)) == NULL ||
        cell(c, 0x00eaaf68u, PHARAOH_FERRY_QUEUE_COUNT *
            sizeof(PharaohFerryQueueRecord)) == NULL ||
        cell(c, 0x009784d8u, PHARAOH_FERRY_QUEUE_COUNT *
            sizeof(PharaohFerryPathRecord)) == NULL ||
        cell(c, 0x00bcb9c8u, 50 * sizeof(PharaohFormationTotalsRecord)) == NULL ||
        cell(c, 0x00bcb9bcu, 4) == NULL || cell(c, 0x00bcb9b8u, 4) == NULL ||
        cell(c, 0x00bcb9b4u, 4) == NULL || cell(c, 0x00c8ad38u, 125000u * 4u) == NULL ||
        cell(c, 0x00d04e58u, 500u * 4u) == NULL)
        return 0;
    return 1;
}

/* Logs the owner whose context left a cell or callback unresolved. */
static int32_t bind_stage(int32_t bound, const char *owner)
{
    if (bound == 0) {
        char text[80];
        snprintf(text, sizeof text,
            "LostTomb: custom-scenario %s context unbound\n", owner);
        pharaoh_windows_diagnostic_log(text);
    }
    return bound;
}

static int32_t bind(PharaohWindowsCustomScenario *c)
{
    const PharaohSavedSceneStorage *const st = c->storage;
    PharaohScenarioStateReadContext *const s = &c->state_read;

    if (!bind_descriptors(c)) return 0;
    *s = (PharaohScenarioStateReadContext){
        .chunk_io = &c->reader->io.chunks,
        .descriptors = c->descriptors,
        .header = c->map_name,
        .descriptor_count = c->map_name_expected,
        .validate_header = validate_map_header,
        .routes = st->view.routes,
        .route_count = 50,
        .route_state_word = cell(c, 0x007770e4u, 4),
        .route_state_flag = cell(c, 0x007770f1u, 1),
        .free_route_samples = free_route_samples,
        .rebuild_route = rebuild_route,
        .version_75_words = cell(c, 0x00784ce0u, VERSION_75_WORDS * 2),
        .version_75_word_count = VERSION_75_WORDS,
        .version_75_one_count = VERSION_75_ONES,
        .version_97_word = cell(c, 0x00784b94u, 2),
        .upgrade_76 = upgrade_76, .upgrade_7d = upgrade_7d,
        .upgrade_7f = upgrade_7f, .upgrade_90 = upgrade_90,
        .upgrade_98 = upgrade_98, .upgrade_99 = upgrade_99,
        .upgrade_9b_first = upgrade_9b_first,
        .upgrade_9b_second = upgrade_9b_second,
        .version_9b_bytes = cell(c, 0x00784d3au, VERSION_9B_BYTES),
        .version_9b_byte_count = VERSION_9B_BYTES,
        .upgrade_9c = upgrade_9c,
        .late_value_d7b0 = cell(c, 0x0078d7b0u, 4),
        .late_value_d7a8 = cell(c, 0x0078d7a8u, 4),
        .late_value_d7a4 = cell(c, 0x0078d7a4u, 4),
        .late_flags = cell(c, 0x00784cbcu, 2),
        .late_value_d7ac = cell(c, 0x0078d7acu, 4),
        .late_value_d798 = cell(c, 0x0078d798u, 4),
        .late_value_d7a0 = cell(c, 0x0078d7a0u, 4),
        .user_data = c
    };
    if (s->routes == NULL || s->route_state_word == NULL ||
        s->route_state_flag == NULL || s->version_75_words == NULL ||
        s->version_97_word == NULL || s->version_9b_bytes == NULL ||
        s->late_value_d7b0 == NULL || s->late_value_d7a8 == NULL ||
        s->late_value_d7a4 == NULL || s->late_flags == NULL ||
        s->late_value_d7ac == NULL || s->late_value_d798 == NULL ||
        s->late_value_d7a0 == NULL || c->reader->operations.rebuild_route == NULL ||
        c->reader->operations.free_route_samples == NULL)
        return 0;
    {
        static const enum PharaohSavedGameUpgrade used[] = {
            PHARAOH_SAVE_V76, PHARAOH_SAVE_V7F, PHARAOH_SAVE_V90,
            PHARAOH_SAVE_V98, PHARAOH_SAVE_V99, PHARAOH_SAVE_V9B_BUILDINGS,
            PHARAOH_SAVE_V9B_WORDS, PHARAOH_SAVE_V9C};
        uint32_t i;
        for (i = 0; i < sizeof(used) / sizeof(used[0]); ++i)
            if (c->reader->operations.upgrade[used[i]] == NULL) return 0;
    }

    c->crt_files = (PharaohFileSizeOperations){crt_open, crt_size, crt_close};
    c->crt_file_context = (PharaohFileSizeContext){&c->crt_files, c};
    c->map_file_operations = (PharaohMapFileLoadOperations){
        c, restore_directory, load_scenario_settings, parse_map_file,
        initialize_map_assets, calculate_monument_rating};
    c->map_file = (PharaohMapFileLoadContext){
        .files = &c->crt_file_context,
        .operations = &c->map_file_operations,
        /* 0x00784F10, the scene's current climate. */
        .current_map_environment = pharaoh_mission_scene_initialize(
            c->inputs.scene)->current_climate,
        .selected_environment = cell(c, 0x007848dcu, 2),
        .rating_update_enabled = c->inputs.editor_mode,
        .stored_monument_rating = cell(c, 0x00784c2cu, 4)
    };
    return c->map_file.selected_environment != NULL &&
        c->map_file.current_map_environment != NULL &&
        c->map_file.rating_update_enabled != NULL &&
        c->map_file.stored_monument_rating != NULL &&
        bind_stage(bind_load_map(c), "0x004DE600") &&
        bind_stage(bind_init_custom(c), "0x004DE820") &&
        bind_stage(bind_setup(c), "0x00540A10");
}

PharaohWindowsCustomScenario *pharaoh_windows_custom_scenario_create(
    const PharaohWindowsCustomScenarioInputs *inputs)
{
    PharaohWindowsCustomScenario *c;
    if (inputs == NULL || inputs->host == NULL || inputs->scene == NULL)
        return NULL;
    c = calloc(1, sizeof(*c));
    if (c == NULL) return NULL;
    c->inputs = *inputs;
    c->reader = pharaoh_mission_scene_reader(inputs->scene);
    c->storage = pharaoh_mission_scene_storage(inputs->scene);
    memcpy(c->map_name, "MAPS", 4);
    memcpy(c->map_name_expected, "MAPS", 4);
    c->bound = c->reader != NULL && c->storage != NULL && bind(c);
    if (c->bound == 0)
        pharaoh_windows_diagnostic_log(
            "LostTomb: custom-scenario chain has an unresolved cell\n");
    else
        pharaoh_windows_editor_bind_new_map(c, editor_new_map);
    return c;
}

void pharaoh_windows_custom_scenario_load_map(PharaohWindowsCustomScenario *c)
{
    if (c == NULL || c->bound == 0) return;
    pharaoh_scenario_load_map(&c->load_map);
}

int32_t pharaoh_windows_custom_scenario_map_write_table(PharaohWindowsCustomScenario *c,
    PharaohScenarioWriteChunkLive chunks[PHARAOH_WINDOWS_MAP_CHUNKS], uint8_t **format_name,
    const uint8_t **format_source)
{
    uint32_t index;
    if (c == NULL || c->bound == 0 || chunks == NULL || format_name == NULL ||
            format_source == NULL) return 0;
    /* 0x005E17D8 as the short save 0x004D5520 writes it: the load table's
       destinations, codecs and shapes, chunk 0 being the name 0x005E17C4. */
    for (index = 0; index < MAP_DESCRIPTORS; ++index) {
        const PharaohChunkDescriptor *const d = &c->descriptors[index];
        chunks[index] = (PharaohScenarioWriteChunkLive){.compressed = d->codec,
            .data = (const uint8_t *)d->destination, .size = (uint32_t)d->element_size,
            .count = (uint32_t)d->element_count};
    }
    *format_name = (uint8_t *)(void *)c->map_name;
    *format_source = (const uint8_t *)(const void *)c->map_name_expected;
    return 1;
}

void pharaoh_windows_custom_scenario_init(PharaohWindowsCustomScenario *c)
{
    if (c == NULL || c->bound == 0) return;
    pharaoh_scenario_init_custom(&c->init_custom);
}

int32_t pharaoh_windows_custom_scenario_setup(PharaohWindowsCustomScenario *c)
{
    if (c == NULL || c->bound == 0) return 0;
    /* The editor arm (0x004DE430, 0x00443EA0, 0x00444720, 0x00444B10,
       0x004BB090) runs when the front menu's Mission Editor row 0x00418051
       set 0x00605A3C. */
    if (*c->inputs.editor_mode == 1 && !bind_reserved_walkers(c)) {
        if (c->editor_setup_reported == 0) {
            c->editor_setup_reported = 1;
            pharaoh_windows_diagnostic_log(
                "LostTomb: custom setup editor arm needs the walker owner\n");
        }
        return 0;
    }
    c->text_buffers.file_dialog_name = c->inputs.host->text_input.text_buffers[2];
    if (c->text_buffers.file_dialog_name == NULL) {
        pharaoh_windows_diagnostic_log(
            "LostTomb: custom setup needs the dialog name 0x00E37100\n");
        return 0;
    }
    pharaoh_scenario_new_game_setup(&c->setup);
    return 1;
}

int32_t pharaoh_windows_custom_scenario_bound(const PharaohWindowsCustomScenario *c)
{
    return c != NULL && c->bound != 0;
}

void pharaoh_windows_custom_scenario_destroy(PharaohWindowsCustomScenario *c)
{
    if (c != NULL && c->bound != 0) pharaoh_windows_editor_bind_new_map(NULL, NULL);
    free(c);
}

/* The select list's New map choice (0x00403950): 0x004DE430, then with the
   editor flag 1 the trader records 0x00444B10 and reserved walkers 0x004BB090. */
int32_t pharaoh_windows_custom_scenario_editor_new_map(PharaohWindowsCustomScenario *c,
    int32_t size, int32_t editor_records)
{
    if (c == NULL || c->bound == 0) return 0;
    if (editor_records && !bind_reserved_walkers(c)) return 0;
    editor_map_reset_size(c, size);
    if (editor_records) {
        reset_scenario_records(c);
        editor_prepare(c);
    }
    return 1;
}

int32_t pharaoh_windows_custom_scenario_load_map_file(
    PharaohWindowsCustomScenario *c, const char *path, int32_t mode)
{
    PharaohChunkIoContext *external;
    PharaohChunkRead host_read;
    void *host_user;
    int32_t result;
    if (c == NULL || c->bound == 0) return 1;
    external = &c->reader->io.external;
    host_read = external->read_raw;
    host_user = external->user_data;
    external->read_raw = read_chunk;
    external->user_data = c;
    result = pharaoh_map_file_load(&c->map_file, path, mode);
    external->read_raw = host_read;
    external->user_data = host_user;
    return result;
}

char *pharaoh_windows_custom_scenario_cheat_text(PharaohWindowsCustomScenario *custom)
{
    return custom != NULL ? custom->cheat_text : NULL;
}
