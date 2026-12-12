#ifndef PHARAOH_MILITARY_INVASION_LAUNCH_H
#define PHARAOH_MILITARY_INVASION_LAUNCH_H

#include <stdint.h>

#include "pharaoh/runtime/random_generator.h"

typedef struct PharaohInvasionLaunchOperations {
    void *user_data;
    int32_t (*create_walker)(void *, uint8_t owner, int32_t type, int32_t x, int32_t y, int32_t direction); /* 0x004B4800 */
    void (*free_water_tile)(void *, int32_t *x, int32_t *y);                   /* 0x004467A0 */
    void (*name_walker)(void *, int32_t walker);                              /* 0x004B5AF0 */
    void (*init_combat)(void *, int32_t walker);                              /* 0x00446650 */
    void (*init_transport)(void *, int32_t walker);                           /* 0x004620C0 */
    void (*collapse_cell)(void *, int32_t x, int32_t y, int32_t tile);        /* 0x00469140 */
    int32_t (*allocate_formation)(void *, int32_t type, int32_t rank, int32_t direction,
        int32_t x, int32_t y);                                                /* 0x004B6FF0 */
    /* A sea launch for an event index outside the table reads BYTE +0x36 of
       the null event record: the native access fault. Must not return. */
    void (*null_event_fault)(void *);
} PharaohInvasionLaunchOperations;

typedef struct PharaohInvasionLaunchContext {
    uint8_t *events;                     /* 0x00785D74, stride 0x7C */
    const int32_t *event_count;          /* 0x00785D70 */
    int16_t *invasion_counter;           /* 0x00775900, 1..32000 */
    const int16_t *point_x, *point_y;    /* 0x00784BC0/0x00784BE0, [16]: land 0..7, sea 8..15 */
    const int32_t *sea_points;           /* 0x00784DC4: x[3], then y[3] */
    const int16_t *entry_x, *entry_y;    /* 0x00784C68/0x00784C6A */
    const int16_t *exit_x, *exit_y;      /* 0x00784C64/0x00784C66 */
    const int32_t *map_width, *map_height; /* 0x00784904/0x00784908 */
    const int32_t *map_grid_start;       /* 0x00BCA2D8 */
    const uint32_t *terrain;             /* 0x00AF598C */
    const int32_t *difficulty;           /* 0x00E39080 */
    const int32_t *difficulty_percent;   /* 0x005D19B0 */
    const int32_t *enemy_percent_a, *enemy_percent_b, *enemy_percent_c; /* 0x00709A90/0x00709A58/0x00709AC8 */
    const int32_t *kingdom_percent_a, *kingdom_percent_b, *kingdom_percent_c; /* 0x00709CC0/0x00709CF8/0x00709D30 */
    const int32_t *pharaoh_percent;      /* 0x0070A698 */
    uint8_t *walkers;                    /* 0x00BCD5F8, stride 0x184 */
    uint8_t *formation_fields;           /* 0x00BCBA00, stride 0x90 */
    const int32_t *month;                /* 0x0078D7C0 */
    PharaohRandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8, index 0x00D3B1C4 */
} PharaohInvasionLaunchContext;

/* Complete typed C translation of Pharaoh.exe 0x00446A30: launches an
   invasion of `kind` (0xC kingdom, 0xD Pharaoh, other enemy `type` 0x7848FC)
   with `size` soldiers at `point` (1..8 land, 8 random, 9..16 sea). Land
   troops are split into up to three groups of up to three formations at the
   chosen entry; sea invasions send transport boats with up to 16 soldiers
   each. EAX is the entry tile, or -1 for an impassable land entry. */
int32_t pharaoh_invasion_launch(const PharaohInvasionLaunchContext *c,
    const PharaohInvasionLaunchOperations *o, int32_t kind, int32_t size, int32_t point,
    int32_t target, int32_t event);

#endif
