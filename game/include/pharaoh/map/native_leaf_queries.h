#ifndef PHARAOH_MAP_NATIVE_LEAF_QUERIES_H
#define PHARAOH_MAP_NATIVE_LEAF_QUERIES_H

#include "pharaoh/building/type_queries.h"

typedef struct PharaohNativeMapLeafContext {
    volatile PharaohBuildingTypeRecord *buildings;  /* 0x007999D8 */
    const volatile int16_t *building_grid;          /* 0x00B4E6FC */
    const volatile int32_t *width;                  /* 0x00BCA2D0 */
    const volatile int32_t *height;                 /* 0x00BCA2D4 */
    const volatile uint32_t *origin;                /* 0x00BCA2D8 */
    const volatile int32_t *row_tiles;              /* 0x00BC9804 */
    const volatile int32_t *row_left;               /* 0x00BC9F24 */
    const volatile int32_t *row_right;              /* 0x00BC9B94 */
    const volatile int32_t *corner_rotation;        /* 0x00E94E04 */
    const volatile uint32_t *bridge_turn;           /* 0x00BC96C8 */
    const volatile uint32_t *terrain;               /* 0x00AF598C */
    volatile uint8_t *bridge_sprites;               /* 0x00ADC36C */
    volatile uint8_t *markers;                      /* 0x00B67D1C */
    const volatile uint8_t *bitfields;              /* 0x00B285CC */
    volatile uint32_t *result_x;                    /* 0x00D3B4E4 */
    volatile uint32_t *result_y;                    /* 0x00D3B4E0 */
    volatile uint32_t *cursor;                      /* 0x00BC9768 */
} PharaohNativeMapLeafContext;

typedef struct PharaohNativeDockPlayer {
    int16_t dock_ids[10]; /* EA5CD0 + player*49D8 */
    uint8_t reserved_014[0x49d8-20];
} PharaohNativeDockPlayer;

typedef struct PharaohWaterTargetContext {
    const volatile PharaohWalkerQueryRecord *walkers;   /* 0x00BCD5F8 */
    volatile PharaohBuildingTypeRecord *buildings;      /* 0x007999D8 */
    const volatile int16_t *walker_heads;               /* 0x00B350DC */
    const volatile uint32_t *terrain;                   /* 0x00AF598C */
    const volatile int32_t *width;                      /* 0x00BCA2D0 */
    const volatile int32_t *height;                     /* 0x00BCA2D4 */
    const volatile uint32_t *origin;                    /* 0x00BCA2D8 */
    const volatile uint32_t *current_player;            /* 0x00EAAC28 */
    const volatile int32_t *dock_count;                 /* 0x00705C1C */
    const volatile PharaohNativeDockPlayer *players;    /* 0x00EA5CD0 */
    const volatile int16_t *point_x;                    /* 0x00784B74 */
    const volatile int16_t *point_y;                    /* 0x00784B84 */
    const int32_t (*perimeter_offsets)[24];             /* 0x005CC9E0 */
    const int32_t (*coordinate_offsets)[24][2];         /* 0x005CCE98 */
    volatile uint32_t *result_x;                        /* 0x00D3B4E4 */
    volatile uint32_t *result_y;                        /* 0x00D3B4E0 */
    volatile uint32_t *difference_x;                    /* 0x00D3B4FC */
    volatile uint32_t *difference_y;                    /* 0x00D3B4F8 */
} PharaohWaterTargetContext;

void pharaoh_map_update_orientation_corners(const PharaohNativeMapLeafContext *c);
void pharaoh_map_rotate_bridge_sprites(const PharaohNativeMapLeafContext *c);
void pharaoh_map_mark_well_access(const PharaohNativeMapLeafContext *c,int32_t building_id,int32_t radius);
void pharaoh_map_native_land_mark(const PharaohNativeMapLeafContext *c,int32_t x,int32_t y,int32_t size,int32_t radius);
void pharaoh_map_native_land_unmark(const PharaohNativeMapLeafContext *c,int32_t x,int32_t y,int32_t size,int32_t radius);

int32_t pharaoh_map_find_permitted_neighbor(const PharaohWaterTargetContext *c,int32_t x,int32_t y,int32_t row);
int32_t pharaoh_dock_claim_position(const PharaohWaterTargetContext *c,int32_t id);
int32_t pharaoh_dock_find_waiting_position(const PharaohWaterTargetContext *c,int32_t id);
int32_t pharaoh_water_find_available_building(const PharaohWaterTargetContext *c,int32_t id);
int32_t pharaoh_water_find_nearest_waypoint(const PharaohWaterTargetContext *c,int32_t id);
int32_t pharaoh_water_space_blocked(const PharaohWaterTargetContext *c,int32_t id);
int32_t pharaoh_water_find_unoccupied_cross(const PharaohWaterTargetContext *c,int32_t id);
uint32_t pharaoh_map_no_fighting_enemy(const PharaohWaterTargetContext *c,int32_t tile);
uint32_t pharaoh_map_no_fighting_friendly(const PharaohWaterTargetContext *c,int32_t tile);
int32_t pharaoh_map_distance_with_penalty(const PharaohWaterTargetContext *c,
    int32_t x1,int32_t y1,int32_t x2,int32_t y2,int32_t region1,int32_t region2);

#endif
