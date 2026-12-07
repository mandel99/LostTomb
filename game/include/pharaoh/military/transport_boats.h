#ifndef PHARAOH_MILITARY_TRANSPORT_BOATS_H
#define PHARAOH_MILITARY_TRANSPORT_BOATS_H

#include <stddef.h>
#include <stdint.h>
#include "pharaoh/military/enemy_ship_queries.h"
#include "pharaoh/walker/record_queries.h"

/* Native formation record (0x00BCB9C8, stride 0x90) as the transport ship
   code reads it. */
typedef struct PharaohTransportFormation {
    uint8_t reserved_000[3];
    uint8_t is_at_fort;                 /* 0x03 */
    uint8_t reserved_004[4];
    int16_t walkers[16];                /* 0x08 */
    uint8_t num_walkers;                /* 0x28 */
    uint8_t reserved_029[0x2e - 0x29];
    int16_t x, y;                       /* 0x2E */
    int16_t order_x, order_y;           /* 0x32 */
    uint8_t reserved_036[0x84 - 0x36];
    int32_t ship_walker_id;             /* 0x84 */
    uint8_t reserved_088[0x90 - 0x88];
} PharaohTransportFormation;
_Static_assert(sizeof(PharaohTransportFormation) == 0x90 &&
    offsetof(PharaohTransportFormation, num_walkers) == 0x28 &&
    offsetof(PharaohTransportFormation, order_x) == 0x32 &&
    offsetof(PharaohTransportFormation, ship_walker_id) == 0x84,
    "transport formation view must keep the native offsets");

typedef struct PharaohTransportContext {
    PharaohNavalWalker *walkers;                    /* 0x00BCD5F8 */
    PharaohTransportFormation *formations;          /* 0x00BCB9C8 */
    const PharaohWalkerTypeProperties *properties;  /* 0x007090CC, stride 0x38 */
    const int32_t *grid_origin;                     /* 0x00BCA2D8 */
    void (*move_ticks)(void *, int32_t walker_id, int32_t speed);        /* 0x004A5DA0 */
    void (*remove_route)(void *, int32_t walker_id);                     /* 0x004B3250 */
    void (*detach_from_tile)(void *, int32_t walker_id);                 /* 0x004B5420 */
    void (*attach_to_tile)(void *, int32_t walker_id);                   /* 0x004B52F0 */
    void (*wait_tick)(void *, int32_t walker_id);                        /* 0x004B1D50 */
    void (*calculate_figures)(void *);                                   /* 0x004B7C80 */
    int32_t (*dock_order_rank)(void *, int32_t dock_building_id);        /* 0x004069E0 */
    int32_t (*find_best_dock)(void *, int32_t walker_id);                /* 0x00406A30 */
    void (*assign_dock)(void *, int32_t walker_id);                      /* 0x004A45D0 */
    void (*enqueue_for_building)(void *, int32_t walker_id,
        int32_t building_id);                                            /* 0x004A4340 */
    void (*land_farthest_on_line)(void *, int32_t x, int32_t y, int32_t to_x,
        int32_t to_y, int32_t *out_x, int32_t *out_y);                   /* 0x0040BDA0 */
    void (*nearest_free_land)(void *, int32_t *x, int32_t *y);           /* 0x004AD880 */
    void (*legion_move_to)(void *, int32_t x, int32_t y, int32_t formation_id,
        int32_t mode);                                                   /* 0x004B6400 */
    int32_t (*find_nearest_enemy)(void *, int32_t walker_id, int32_t kind); /* 0x004BCD60 */
    uint8_t (*target_direction)(void *, int32_t x, int32_t y, int32_t to_x,
        int32_t to_y);                                                   /* 0x0051CD80 */
    void *user_data;
} PharaohTransportContext;

/* 0x004A43F0: the formation of a ship whose soldiers all reached it. */
int32_t pharaoh_transport_legion_ready(const PharaohTransportContext *, int32_t walker_id);
int32_t pharaoh_formation_legion_is_on_ship(
    const int16_t formation_walkers[16],
    const PharaohWalkerQueryRecord *walkers);
/* 0x004A4470 */
void pharaoh_transport_legion_board(const PharaohTransportContext *, int32_t formation_id);
/* 0x004A44F0 */
void pharaoh_transport_legion_land(const PharaohTransportContext *, int32_t formation_id,
    int32_t x, int32_t y);
/* 0x004A46F0 */
void pharaoh_transport_sink(const PharaohTransportContext *, int32_t walker_id);
/* 0x004A4C40 */
void pharaoh_transport_sail_to_dock(const PharaohTransportContext *, int32_t walker_id,
    int32_t *moving);
/* 0x004A4D00 */
void pharaoh_transport_sail_to_legion(const PharaohTransportContext *, int32_t walker_id,
    int32_t *moving);
/* 0x004A4E10 */
void pharaoh_transport_sail_to_landing(const PharaohTransportContext *, int32_t walker_id,
    int32_t *moving);
/* 0x004A4F60 */
void pharaoh_transport_docked(const PharaohTransportContext *, int32_t walker_id);
/* 0x004AD450 */
void pharaoh_transport_enemy_move(const PharaohTransportContext *, int32_t walker_id,
    int32_t *moving);

#endif
