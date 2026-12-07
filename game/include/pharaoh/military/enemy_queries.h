#ifndef PHARAOH_MILITARY_ENEMY_QUERIES_H
#define PHARAOH_MILITARY_ENEMY_QUERIES_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/core/crt_random.h"
#include "pharaoh/walker/record_queries.h"

/* Native formation record (0x00BCB9C8, stride 0x90) as the enemy army code
   reads it. */
typedef struct PharaohEnemyFormation {
    uint8_t in_use;                         /* 0x00 */
    uint8_t reserved_001[7];
    int16_t walkers[16];                    /* 0x08 */
    uint8_t num_walkers;                    /* 0x28 */
    uint8_t reserved_029[0x2e - 0x29];
    int16_t x, y;                           /* 0x2E */
    uint8_t reserved_032[0x3a - 0x32];
    int16_t destination_x, destination_y;   /* 0x3A */
    int16_t destination_building_id;        /* 0x3E */
    uint8_t reserved_040[2];
    uint8_t is_legion;                      /* 0x42 */
    uint8_t reserved_043;
    int16_t attack_type;                    /* 0x44 */
    uint8_t reserved_046[0x90 - 0x46];
} PharaohEnemyFormation;
_Static_assert(sizeof(PharaohEnemyFormation) == 0x90 &&
    offsetof(PharaohEnemyFormation, num_walkers) == 0x28 &&
    offsetof(PharaohEnemyFormation, destination_x) == 0x3a &&
    offsetof(PharaohEnemyFormation, attack_type) == 0x44,
    "enemy formation view must keep the native offsets");

/* Native building record (0x007999D8, stride 0x108) as a target search reads it. */
typedef struct PharaohEnemyTargetBuilding {
    uint8_t state;                          /* 0x00 */
    uint8_t reserved_001[5];
    int16_t x, y;                           /* 0x06 */
    uint8_t reserved_00a[2];
    int32_t grid_offset;                    /* 0x0C */
    int16_t type;                           /* 0x10 */
    uint8_t reserved_012[0x108 - 0x12];
} PharaohEnemyTargetBuilding;
_Static_assert(sizeof(PharaohEnemyTargetBuilding) == 0x108 &&
    offsetof(PharaohEnemyTargetBuilding, grid_offset) == 0x0c &&
    offsetof(PharaohEnemyTargetBuilding, type) == 0x10,
    "target building view must keep the native offsets");

typedef struct PharaohEnemyQueryContext {
    PharaohWalkerQueryRecord *walkers;              /* 0x00BCD5F8 */
    PharaohEnemyFormation *formations;              /* 0x00BCB9C8 */
    const PharaohEnemyTargetBuilding *buildings;    /* 0x007999D8 */
    uint8_t *soldier_strength;                      /* 0x00A835FC */
    const int16_t *walker_grid;                     /* 0x00B350DC */
    const int32_t *routing_distance;                /* 0x00EED760 */
    const int32_t *map_width;                       /* 0x00BCA2D0 */
    const int32_t *map_height;                      /* 0x00BCA2D4 */
    const int32_t *grid_origin;                     /* 0x00BCA2D8 */
    int32_t *map_result_x;                          /* 0x00D3B4E4 */
    int32_t *map_result_y;                          /* 0x00D3B4E0 */
    int32_t *target_distance_x;                     /* 0x00D3B4FC */
    int32_t *target_distance_y;                     /* 0x00D3B4F8 */
    const uint32_t *current_player;                 /* 0x00EAAC28 */
    int32_t *enemies_to_leave;                      /* 0x00EA5E40, player stride 0x49D8 */
    int32_t *message_use_popup;                     /* 0x00E950DC */
    const int16_t *attack_priority;                 /* 0x005DEB9C, [attack type][100] */
    const int16_t *attack_fallback;                 /* 0x005DEEBC, 100 types */
    PharaohCrtRandom *crt_random;                   /* 0x00604950 */
    void (*post_message)(void *, int32_t message, int32_t param1, int32_t grid_offset,
        int32_t param2, int32_t param3);                                    /* 0x004E0CF0 */
    void (*build_enemy_routing)(void *, int32_t x, int32_t y, int32_t a,
        int32_t b);                                                         /* 0x0051B040 */
    void *user_data;
} PharaohEnemyQueryContext;

/* 0x004B9F90 */
void pharaoh_set_enemies_fleeing(const PharaohEnemyQueryContext *context);
/* 0x004BA040 */
void pharaoh_reset_enemy_walkers(const PharaohEnemyQueryContext *context, int32_t formation_id);
/* 0x004BA090 */
void pharaoh_update_soldier_strength(const PharaohEnemyQueryContext *context);
/* 0x004BA180 */
void pharaoh_add_soldier_strength(const PharaohEnemyQueryContext *context,
    int32_t x, int32_t y, int32_t radius, int32_t amount);
/* 0x004BA290 */
int32_t pharaoh_get_maximum_soldier_strength(const PharaohEnemyQueryContext *context,
    int32_t x, int32_t y, int32_t radius);
/* 0x004BA3B0 */
uint8_t pharaoh_set_enemy_target_building(const PharaohEnemyQueryContext *context,
    int32_t formation_id);

#endif
