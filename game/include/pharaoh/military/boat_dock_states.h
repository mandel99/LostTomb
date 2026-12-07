#ifndef PHARAOH_MILITARY_BOAT_DOCK_STATES_H
#define PHARAOH_MILITARY_BOAT_DOCK_STATES_H

#include <stddef.h>

#include "pharaoh/walker/record_queries.h"

/* Native building record (0x007999D8, stride 0x108) as a docking boat reads it. */
typedef struct PharaohBoatDockBuilding {
    uint8_t reserved_000[3];
    uint8_t size;                           /* 0x03 */
    uint8_t reserved_004[2];
    int16_t x, y;                           /* 0x06 */
    uint8_t reserved_00a[0xb4 - 0x0a];
    int16_t docked_boat_id;                 /* 0xB4 */
    uint8_t reserved_0b6[0x108 - 0xb6];
} PharaohBoatDockBuilding;
_Static_assert(sizeof(PharaohBoatDockBuilding) == 0x108 &&
    offsetof(PharaohBoatDockBuilding, docked_boat_id) == 0xb4,
    "dock building view must keep the native offsets");

typedef struct PharaohBoatDockContext {
    PharaohWalkerQueryRecord *walkers;                  /* 0x00BCD5F8 */
    const PharaohWalkerTypeProperties *properties;      /* 0x007090CC */
    PharaohBoatDockBuilding *buildings;                 /* 0x007999D8 */
    const int32_t *map_result_x;                        /* 0x00D3B4E4 */
    const int32_t *map_result_y;                        /* 0x00D3B4E0 */
    void *user_data;
    void (*move_ticks)(void *user_data, int32_t walker_id, int32_t speed);  /* 0x004A5DA0 */
    void (*remove_route)(void *user_data, int32_t walker_id);               /* 0x004B3250 */
    uint8_t (*is_docked)(void *user_data, int32_t walker_id);               /* 0x004A4300 */
    void (*water_tile_next_to)(void *user_data, int32_t x, int32_t y,
        int32_t size);                                                      /* 0x004806C0 */
    int32_t (*find_closest)(void *user_data, int32_t walker_id,
        int32_t range, int32_t filter);                                     /* 0x004A5560 */
    uint32_t (*general_direction)(void *user_data,
        int32_t from_x, int32_t from_y, int32_t to_x, int32_t to_y);        /* 0x0051CBA0 */
    void (*pick_escape_point)(void *user_data, int32_t *x, int32_t *y,
        int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
        int32_t dx3, int32_t dy3, int32_t walker_id);                       /* 0x004A4850 */
} PharaohBoatDockContext;

void pharaoh_boat_move_to_dock(PharaohBoatDockContext *context,
    int32_t walker_id, int32_t *moving);
void pharaoh_boat_evade(PharaohBoatDockContext *context,
    int32_t walker_id, int32_t *moving);

#endif
