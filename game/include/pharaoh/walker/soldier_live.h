#ifndef PHARAOH_WALKER_SOLDIER_LIVE_H
#define PHARAOH_WALKER_SOLDIER_LIVE_H
#include <stdint.h>
#include "pharaoh/walker/model_types.h"
#include "pharaoh/walker/record_queries.h"

typedef struct PharaohArmyFormation PharaohArmyFormation;
typedef struct PharaohScenarioPlayerRuntime PharaohScenarioPlayerRuntime;

/* Live context of the player soldier action (infantry 11, archer 12,
   charioteer 13) of walker action table 0x005DC28C. */
typedef struct PharaohSoldierLive {
    void *user_data;
    void (*ferry_drown)(void *, int32_t walker);                           /* 0x004BD250 */
    void (*melee)(void *, int32_t walker);                                 /* 0x004B17D0 */
    void (*corpse_tick)(void *, int32_t walker);                           /* 0x004B1D50 */
    void (*refresh_tile)(void *, int32_t walker);                          /* 0x004B53B0 */
    void (*move)(void *, int32_t walker, int32_t speed);                   /* 0x004A5DA0 */
    void (*detach_slot)(void *, int32_t walker);                           /* 0x004B3250 */
    int32_t (*combat_target)(void *, int32_t walker, int32_t range);       /* 0x00499B50 */
    int32_t (*nearest_enemy)(void *, int32_t x, int32_t y, int32_t range,
        int32_t walker);                                                   /* 0x004999E0 */
    uint8_t (*target_direction)(void *, int32_t x, int32_t y, int32_t tx,
        int32_t ty);                                                       /* 0x0051CD80 */
    void (*fire)(void *, int32_t walker, int32_t x, int32_t y, int32_t tx, int32_t ty,
        int32_t type);                                                     /* 0x004B45C0 */
    void (*scan_contacts)(void *, int32_t walker);                         /* 0x004B1700 */
    char (*queued_for_ferry)(void *, int32_t walker);                      /* 0x004A35E0 */
    void (*leave_tile)(void *, int32_t walker);                            /* 0x004B5420 */
    const int32_t *current_walker;     /* 0x00D056F8 */
    const int32_t *current_player;     /* 0x00EAAC28 */
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const uint32_t *terrain;           /* 0x00AF598C */
    const int32_t *grid_start;         /* 0x00BCA2D8 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *image_direction;          /* 0x00E94E00 */
    int32_t *distance_x;               /* 0x00D3B4FC */
    int32_t *distance_y;               /* 0x00D3B4F8 */
    const char *alternate_images;      /* 0x00784CBD */
    const int32_t (*image_groups)[2];  /* 0x00F55BB4, stride 8 */
    const uint8_t *turn_offsets;       /* 0x005CA500 */
    const uint8_t *formation_spots;    /* 0x005CD6F8 */
    const uint8_t *frame_tables;       /* 0x005D048C */
    const PharaohFigureModelRecord *figure_models; /* 0x007090CC */
    PharaohArmyFormation *formations;  /* 0x00BCB9C8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohSoldierLive;

/* Byte copies of the pinned EXE tables the soldier action reads. */
extern const uint8_t pharaoh_soldier_turn_offsets[0x300];     /* 0x005CA500 */
extern const uint8_t pharaoh_soldier_formation_spots[0xB08];  /* 0x005CD6F8 */
extern const uint8_t pharaoh_soldier_frame_tables[0x200];     /* 0x005D048C */

void pharaoh_walker_soldier_action_live(const PharaohSoldierLive *c); /* 0x0048E9E0 */
#endif
