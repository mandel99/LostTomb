#ifndef PHARAOH_TOWER_SENTRY_LIVE_H
#define PHARAOH_TOWER_SENTRY_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

typedef struct PharaohTowerSentryLive {
    void *user_data;
    void (*set_dead)(void *, int32_t walker); /* 0x004BD250 */
    void (*melee)(void *, int32_t walker); /* 0x004B17D0 */
    void (*wait)(void *, int32_t walker); /* 0x004B1D50 */
    void (*move)(void *, int32_t walker, int32_t speed); /* 0x004A5DA0 */
    void (*detach)(void *, int32_t walker); /* 0x004B3250 */
    int32_t (*find_free_tile)(void *, int32_t x, int32_t y, int32_t size); /* 0x004807D0 */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *sentry_image; /* 0x00F563BC */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const uint32_t *terrain; /* 0x00AF598C */
    const int32_t *free_tile_x; /* 0x00D3B4E4, written by find_free_tile */
    const int32_t *free_tile_y; /* 0x00D3B4E0 */
    const int16_t *alert_point; /* 0x00BCBA02: x, y and target of formation 0 */
    uint8_t *players; /* 0x00EA1870, stride 0x49D8 */
    const PharaohWalkerTypeProperties *properties; /* 0x007090CC */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohTowerSentryLive;
void pharaoh_walker_tower_sentry_action_live(const PharaohTowerSentryLive *c); /* 0x00497010 */
#endif
