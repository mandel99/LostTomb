#ifndef PHARAOH_MILITARY_BOAT_DOCK_STATES_H
#define PHARAOH_MILITARY_BOAT_DOCK_STATES_H

#include "pharaoh/walker/record_queries.h"

typedef struct PharaohBoatDockContext {
    PharaohWalkerQueryRecord *walkers;
    const PharaohWalkerTypeProperties *properties;
    void *user_data;
    void (*move_ticks)(void *user_data, int32_t walker_id, int32_t speed);
    void (*remove_route)(void *user_data, int32_t walker_id);
    uint8_t (*is_docked)(void *user_data, int32_t walker_id);
    void (*update_dock)(void *user_data, int32_t walker_id, int32_t building_id);
    int32_t (*find_closest)(void *user_data, int32_t walker_id,
        int32_t range, int32_t filter);
    uint32_t (*general_direction)(void *user_data,
        int32_t from_x, int32_t from_y, int32_t to_x, int32_t to_y);
    void (*pick_escape_point)(void *user_data, int32_t *x, int32_t *y,
        int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
        int32_t dx3, int32_t dy3, int32_t walker_id);
} PharaohBoatDockContext;

void pharaoh_boat_move_to_dock(PharaohBoatDockContext *context,
    int32_t walker_id, int32_t *moving);
void pharaoh_boat_evade(PharaohBoatDockContext *context,
    int32_t walker_id, int32_t *moving);

#endif
