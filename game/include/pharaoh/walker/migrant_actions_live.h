#ifndef PHARAOH_WALKER_MIGRANT_ACTIONS_LIVE_H
#define PHARAOH_WALKER_MIGRANT_ACTIONS_LIVE_H

#include "pharaoh/walker/contact.h"
#include "pharaoh/walker/speed_schedule_live.h"
#include "pharaoh/map/building_access_queries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/scenario/scenario_init_custom.h"

/* Walker actions of table 0x005DC28C for immigrants, emigrants and the
   homeless (types 1, 2 and 3). All pointers are the live native cells. */
typedef struct PharaohMigrantActionContext {
    PharaohWalkerQueryRecord *walkers;            /* 0x00BCD5F8 */
    const int32_t *current_walker;                /* 0x00D056F8 */
    PharaohBuildingTypeRecord *buildings;         /* 0x007999D8 */
    const int32_t *highest_building;              /* 0x0078D790 */
    int32_t *distance_x, *distance_y;             /* 0x00D3B4FC/0x00D3B4F8 */
    const uint32_t *terrain;                      /* 0x00AF598C */
    const uint8_t *water_tile_byte;               /* 0x00ADC36C */
    const PharaohWalkerTypeProperties *properties;/* 0x007090CC, speed at +0x20 */
    const PharaohHouseModel *house_models;        /* 0x0070CDCC, capacity +0x48 */
    const uint8_t *players;                       /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;               /* 0x00EAAC28 */
    const int32_t *view_orientation;              /* 0x00BCA2E0 */
    int32_t *image_direction;                     /* 0x00E94E00 */
    int32_t *cart_direction;                      /* 0x00BCB9A0 */
    const int32_t *sweep_countdown;               /* 0x0078D7B0, read by 0x0047A1C0 */
    const int32_t *sweep_start;                   /* 0x0078D7AC */
    const int32_t *image_refresh_enabled;         /* 0x00978D70 */
    const int32_t (*image_groups)[2];             /* 0x00F55BB4, stride 8 */
    const PharaohRoadAccessMap *road;             /* 0x0047FE60, results D3B4E4/E0 */
    int16_t *slot_walkers;                        /* 0x00D04E58 */
    const PharaohWalkerMotionContext *motion;     /* 0x004B3FF0 */
    const PharaohSpeedScheduleContext *speed;     /* 0x004A5DA0 */
    void *user;
    void (*melee)(void *, int32_t walker);                             /* 0x004B17D0 */
    void (*house_type)(void *, int32_t house, int16_t type);           /* 0x0046CEA0 */
    void (*population_change)(void *, int32_t player, int32_t people); /* 0x004E90F0 */
    void (*add_displaced)(void *, int32_t player, int32_t people);     /* 0x004E91E0 */
} PharaohMigrantActionContext;

void pharaoh_walker_immigrant_action(const PharaohMigrantActionContext *c); /* 0x00489CA0 */
void pharaoh_walker_emigrant_action(const PharaohMigrantActionContext *c);  /* 0x0048A260 */
void pharaoh_walker_homeless_action(const PharaohMigrantActionContext *c);  /* 0x0048A720 */

#endif
