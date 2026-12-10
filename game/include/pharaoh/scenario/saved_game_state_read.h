#ifndef PHARAOH_SCENARIO_SAVED_GAME_STATE_READ_H
#define PHARAOH_SCENARIO_SAVED_GAME_STATE_READ_H

#include "pharaoh/scenario/scenario_state_read.h"
#include "pharaoh/scenario/scenario_init_custom.h"
#include "pharaoh/runtime/settings_ini.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/rendering/monument_spot_animation.h"
#include "pharaoh/simulation/flood_settings.h"

typedef void (*PharaohSavedGameStep)(void *user_data);

/* Ordered legacy calls in native 0x004D41E0. Slots own typed C adapters,
 * never native-address calls or a fallback to an IL interpreter. */
enum PharaohSavedGameUpgrade {
    PHARAOH_SAVE_V76,       /* 004D17E0 */
    PHARAOH_SAVE_V78,       /* 004D1840 */
    PHARAOH_SAVE_V79,       /* 004D1860 */
    PHARAOH_SAVE_V7A,       /* 004D1880 */
    PHARAOH_SAVE_V7B,       /* 004D18B0 */
    PHARAOH_SAVE_V7C_CITIES, /* 004D18F0 */
    PHARAOH_SAVE_V7C_1AD0,  /* 004D1AD0 */
    PHARAOH_SAVE_V7C_BUILDINGS, /* 004D2FA0 */
    PHARAOH_SAVE_V7C_STORAGES,  /* 004D3200 */
    PHARAOH_SAVE_V7F,       /* 004D32D0 */
    PHARAOH_SAVE_V81,       /* 004D32A0 */
    PHARAOH_SAVE_ALWAYS_32F0, /* 004D32F0 */
    PHARAOH_SAVE_V88,       /* 004D3C20 */
    PHARAOH_SAVE_V8B,       /* 004D3CC0 */
    PHARAOH_SAVE_V8F,       /* 004DE140 */
    PHARAOH_SAVE_V90,       /* 004D3D80 */
    PHARAOH_SAVE_V92_MONUMENTS, /* 004D3DA0 */
    PHARAOH_SAVE_V92_FORMATIONS, /* 004D3F40 */
    PHARAOH_SAVE_V94,       /* 004D3D00 */
    PHARAOH_SAVE_V95,       /* 004D3F60 */
    PHARAOH_SAVE_V96,       /* 004D4040 */
    PHARAOH_SAVE_V98,       /* 004D40C0 */
    PHARAOH_SAVE_V99,       /* 004D19E0 */
    PHARAOH_SAVE_V9B_BUILDINGS, /* 004D4080 */
    PHARAOH_SAVE_V9B_WORDS, /* 004D40A0 */
    PHARAOH_SAVE_V9C,       /* 004D1A70 */
    PHARAOH_SAVE_VA0,       /* 004D4180 */
    PHARAOH_SAVE_UPGRADE_COUNT
};

typedef struct PharaohSavedGameReadOperations {
    void *user_data;
    PharaohScenarioRouteFree free_route_samples; /* 0x00561A2B */
    PharaohScenarioRouteRebuild rebuild_route; /* 0x004D4720 */
    PharaohSavedGameStep reset_mission_records; /* 0x004D3C40 */
    void (*apply_loaded_settings)(void *user_data, int32_t mode); /* 0x004D0A40 */
    PharaohSavedGameStep upgrade[PHARAOH_SAVE_UPGRADE_COUNT];
    /* Caesareum, lighthouse, library, Abu Simbel, royal tombs. */
    PharaohSavedGameStep reset_work_spots[5]; /* 0x00420D10 0x00421010 0x004206A0 0x004209E0 0x004212F0 */
    /* C integration contexts; a null override retains the shared user_data. */
    void *upgrade_user_data[PHARAOH_SAVE_UPGRADE_COUNT];
    void *settings_user_data;
    void *reset_records_user_data;
    void *reset_spots_user_data[5];
    void *route_user_data;
} PharaohSavedGameReadOperations;

typedef struct PharaohSavedGameReadContext {
    PharaohChunkIoContext *chunk_io;
    PharaohChunkDescriptor *descriptors; /* 0x005E09A0 */
    PharaohEditorRoute *routes; /* 0x00776FB0, 50 native records */
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8, 4000 native records */
    PharaohMonumentSpotAnimation *work_spots[4]; /* 0x005E45B0 0x005E46A0 0x005C1140 0x005C1350: 10,18,22,13 records */
    PharaohSettingsFile *settings; /* 0x00E38E58 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    uint16_t *allowed_buildings; /* 0x00784CE0, 100 words; first50 default to1 */
    uint16_t *predator_variant; /* 0x00784B94 */
    void *service_visit_grid; /* 0x00978D9C, 0x32c40 bytes */
    uint8_t *game_is_replay; /* 0x007027B4 */
    PharaohFloodplainSettings *floodplain_settings; /* 0x00D38360 */
    void *allowed_buildings_tail; /* 0x00784D3A, 110 bytes */
    int32_t *map_sweep_countdown; /* 0x0078D7B0 */
    int32_t *frogs_countdown; /* 0x0078D7A8 */
    int32_t *pyramid_speedup_countdown; /* 0x0078D7A4 */
    int32_t *map_sweep_total; /* 0x0078D7AC */
    int32_t *locusts_countdown; /* 0x0078D79C */
    int32_t *mummies_max; /* 0x0078D798 */
    int32_t *hailstorm_countdown; /* 0x0078D7A0 */
    uint8_t *animation_set_bytes; /* 0x00784CBC, two separately written bytes */
    uint8_t *pyramid_speedup_active; /* 0x00EAAF5C */
    const PharaohSavedGameReadOperations *operations;
} PharaohSavedGameReadContext;

/* Complete typed C reuse of Unit01821.c, native 0x004D41E0.
 * Full saved-state reader; distinct from map-only 0x004D4AE0. */
void pharaoh_saved_game_state_read(PharaohSavedGameReadContext *context,
    int32_t file);

#endif
