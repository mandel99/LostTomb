#include "pharaoh/platform/windows_custom_scenario.h"

#include <stdlib.h>
#include <string.h>

#include "pharaoh/platform/windows_crt_runtime.h"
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

enum {
    MAP_DESCRIPTORS = 24,
    /* 0x004D4AE0 reads 0x00784CE0..0x00784DA8: 100 WORDs, the first 50 set. */
    VERSION_75_WORDS = 100,
    VERSION_75_ONES = 50,
    /* 0x004D4AE0 clears 0x1B DWORDs and one WORD from 0x00784D3A. */
    VERSION_9B_BYTES = 0x1b * 4 + 2
};

/* The .map descriptor table 0x005E17D8, read from the pinned executable.
   Entry 0 is the 4-byte name read into 0x005E17C4; entries 1 to 20 have the
   destination of a saved-game chunk, named here by that chunk's index; 21 is
   an empty codec-1 entry and 22, 23 are zero. Only entry 16 (the events) has
   a migration, 0x005E0960 = {15628, 1, 0x82}, which is the saved-game
   events migration as well. */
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
    {0, 1, 0, 0},
    {0, 0, 0, 0},
    {0, 0, 0, 0}
};

struct PharaohWindowsCustomScenario {
    PharaohWindowsCustomScenarioInputs inputs;
    PharaohSavedSceneReader *reader;
    const PharaohSavedSceneStorage *storage;
    int32_t bound;
    int32_t rating_reported;
    /* 0x00784F10, the current climate. It follows chunk 75 and is not
       saved; 0x004D5820 and 0x004DE820 both write it from the WORD at
       0x007848DC. No other owner in this host carries it. */
    int32_t current_climate;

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
};

static void *cell(const PharaohWindowsCustomScenario *c, uint32_t address,
    uint32_t bytes)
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
   editor, which this host does not run; the simulation's own 0x004F78A0 is
   not bound for monument goals either. Report once and keep the cell. */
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
        .current_map_environment = &c->current_climate,
        .selected_environment = cell(c, 0x007848dcu, 2),
        .rating_update_enabled = c->inputs.editor_mode,
        .stored_monument_rating = cell(c, 0x00784c2cu, 4)
    };
    return c->map_file.selected_environment != NULL &&
        c->map_file.rating_update_enabled != NULL &&
        c->map_file.stored_monument_rating != NULL;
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
    return c;
}

void pharaoh_windows_custom_scenario_destroy(PharaohWindowsCustomScenario *c)
{
    free(c);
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
