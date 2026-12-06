#ifndef PHARAOH_MONUMENTS_GUILD_SPAWNERS_H
#define PHARAOH_MONUMENTS_GUILD_SPAWNERS_H

#include <stdint.h>

/* Native state for the monument guild walker spawners 0x004612C0,
   0x00461490, 0x004615D0 and 0x00461720. Callees owned elsewhere are
   host-bound operations. */
typedef struct PharaohGuildSpawnContext {
    uint8_t *buildings;            /* 0x007999D8, stride 0x108 */
    uint8_t *walkers;              /* 0x00BCD5F8, stride 0x184 */
    const uint8_t *models;         /* 0x00705EA4, stride 40 */
    const int32_t *road_x;         /* 0x00D3B4E4 */
    const int32_t *road_y;         /* 0x00D3B4E0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    void *user;
    int32_t (*has_road_access)(void *user, int32_t x, int32_t y, int32_t size); /* 0x00480180 */
    void (*spawn_floodplain_walker)(void *user, int32_t building_id);           /* 0x00467220 */
    int32_t (*create_walker)(void *user, uint8_t owner, int32_t type, int32_t x, int32_t y,
        int8_t direction);                                                      /* 0x004B4800 */
    void (*set_patrol_target)(void *user, int32_t walker_id);                   /* 0x004B1DF0 */
    void (*detach_slot_link)(void *user, int32_t walker_id);                    /* 0x004B3250 */
    int32_t (*find_monument_job)(void *user, int32_t x, int32_t y, int32_t walker_id); /* 0x004BC140 */
    int32_t (*find_paint_task)(void *user, int32_t x, int32_t y, int32_t walker_id);   /* 0x004BC2E0 */
    int32_t (*find_lamp_task)(void *user, int32_t x, int32_t y, int32_t walker_id);    /* 0x004BC3B0 */
} PharaohGuildSpawnContext;

/* 0x004612C0: walker type 0x4F, needs 400 stock at +0x54 and a monument job. */
void pharaoh_guild_spawn_monument_worker(PharaohGuildSpawnContext *c, int32_t building_id);
/* 0x00461490: walker type 0x51. */
void pharaoh_guild_spawn_walker_51(PharaohGuildSpawnContext *c, int32_t building_id);
/* 0x004615D0: walker type 0x50, also clears the stored loads. */
void pharaoh_guild_spawn_walker_50(PharaohGuildSpawnContext *c, int32_t building_id);
/* 0x00461720: artisan walker type 0x6C with paint/lamp tasks. */
void pharaoh_guild_spawn_artisan(PharaohGuildSpawnContext *c, int32_t building_id);

#endif
