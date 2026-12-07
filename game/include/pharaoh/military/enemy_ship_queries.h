#ifndef PHARAOH_MILITARY_ENEMY_SHIP_QUERIES_H
#define PHARAOH_MILITARY_ENEMY_SHIP_QUERIES_H
#include <stddef.h>
#include <stdint.h>

enum {
    PharaohShipGridStride = 228,
    PharaohWalkerTypeFishingBoat = 25,
    PharaohWalkerTypeTransportShip = 77,
    PharaohWalkerTypeWarship = 78,
    PharaohShipRerouteTicks = 100,
    PharaohRamSoundFirst = 11,  /* sound effects 11..15 by ram divisor 1..5 */
    PharaohRamDivisorMaximum = 5
};

/* Native walker record (0x00BCD5F8, stride 0x184) as the ship and invasion
   code reads it. */
typedef struct PharaohNavalWalker {
    uint8_t alternative_location_index; /* 0x00 */
    uint8_t animation_frame;            /* 0x01 */
    uint8_t reserved_002[2];
    int32_t image_id;                   /* 0x04 */
    int16_t next_walker_on_tile;        /* 0x08 */
    uint8_t type;                       /* 0x0A */
    uint8_t reserved_00b[2];
    uint8_t invader_flag_00d;           /* 0x0D, cleared on landed invaders */
    uint8_t state;                      /* 0x0E */
    uint8_t reserved_00f;
    uint8_t action_before_attack;       /* 0x10 */
    int8_t direction;                   /* 0x11 */
    int8_t previous_direction;          /* 0x12 */
    uint8_t reserved_013;
    int16_t x, y;                       /* 0x14 */
    int16_t previous_x, previous_y;     /* 0x18 */
    uint8_t reserved_01c[4];
    int32_t grid_offset;                /* 0x20 */
    int16_t destination_x, destination_y; /* 0x24 */
    uint8_t reserved_028[8];
    int16_t landing_x, landing_y;       /* 0x30 */
    uint8_t reserved_034[2];
    int16_t wait_ticks;                 /* 0x36 */
    uint8_t action_state;               /* 0x38 */
    uint8_t reserved_039[0x4a - 0x39];
    int16_t cross_country_x, cross_country_y; /* 0x4A */
    uint8_t reserved_04e[0x5e - 0x4e];
    int16_t dock_building_id;           /* 0x5E */
    int16_t formation_id;               /* 0x60 */
    uint8_t reserved_062[3];
    uint8_t is_ghost;                   /* 0x65 */
    uint8_t reserved_066[4];
    uint8_t missile_fired;              /* 0x6A */
    uint8_t missile_ticks;              /* 0x6B */
    uint8_t reserved_06c[0x76 - 0x6c];
    uint8_t is_boat;                    /* 0x76 */
    uint8_t reserved_077[0x80 - 0x77];
    uint8_t leave_month;                /* 0x80 */
    uint8_t reserved_081;
    int16_t target_id;                  /* 0x82 */
    uint8_t reserved_084[0x92 - 0x84];
    union { uint8_t reroute_ticks, ship_formation_id; }; /* 0x92 */
    uint8_t reserved_093[0x128 - 0x93];
    int32_t hit_points;                 /* 0x128 */
    int32_t max_hit_points;             /* 0x12C */
    uint8_t troops_on_board;            /* 0x130 */
    uint8_t reserved_131[3];
    int32_t straight_run_tiles;         /* 0x134 */
    uint8_t reserved_138[0x14c - 0x138];
    int16_t patrol_x, patrol_y;         /* 0x14C */
    int32_t ram_damage_long_run;        /* 0x150 */
    uint8_t move_mode;                  /* 0x154 */
    uint8_t reserved_155[3];
    int32_t ram_damage_short_run;       /* 0x158 */
    int32_t secondary_action;           /* 0x15C */
    uint8_t reserved_160[4];
    int32_t ram_cooldown;               /* 0x164 */
    uint8_t reserved_168[4];
    int32_t invasion_soldiers;          /* 0x16C */
    uint8_t reserved_170[4];
    int32_t invasion_nation;            /* 0x174 */
    int32_t invasion_formation_param;   /* 0x178 */
    int32_t invasion_event_id;          /* 0x17C */
    uint8_t reserved_180[4];
} PharaohNavalWalker;
_Static_assert(sizeof(PharaohNavalWalker) == 0x184 &&
    offsetof(PharaohNavalWalker, action_state) == 0x38 &&
    offsetof(PharaohNavalWalker, formation_id) == 0x60 &&
    offsetof(PharaohNavalWalker, missile_fired) == 0x6a &&
    offsetof(PharaohNavalWalker, target_id) == 0x82 &&
    offsetof(PharaohNavalWalker, reroute_ticks) == 0x92 &&
    offsetof(PharaohNavalWalker, hit_points) == 0x128 &&
    offsetof(PharaohNavalWalker, patrol_x) == 0x14c &&
    offsetof(PharaohNavalWalker, secondary_action) == 0x15c &&
    offsetof(PharaohNavalWalker, ram_cooldown) == 0x164 &&
    offsetof(PharaohNavalWalker, invasion_nation) == 0x174,
    "naval walker view must keep the native offsets");

typedef struct PharaohEnemyShipContext {
    PharaohNavalWalker *walkers;          /* 0x00BCD5F8 */
    const int16_t *walker_grid;           /* 0x00B350DC, first walker per tile */
    const int32_t *grid_origin;           /* 0x00BCA2D8 */
    const int32_t *current_walker_id;     /* 0x00D056F8 */
    const int32_t *landing_x;             /* 0x00784DC4, three landing points */
    const int32_t *landing_y;             /* 0x00784DD0 */
    int32_t (*warship_find_target_at)(void *, int32_t grid_offset,
        int32_t walker_id);                                          /* 0x004A5A20 */
    int32_t (*water_farthest_on_line)(void *, int32_t x, int32_t y,
        int32_t to_x, int32_t to_y, int32_t *out_x, int32_t *out_y); /* 0x0040C180 */
    void (*water_find_free_tile)(void *, int32_t *x, int32_t *y);    /* 0x004467A0 */
    void (*play_sound)(void *, int32_t sound);                       /* 0x0053B090 */
    void (*remove_route)(void *, int32_t walker_id);                 /* 0x004B3250 */
    void *user_data;
} PharaohEnemyShipContext;

/* 0x004A4850: the farthest water point of three probe lines from the ship. */
void pharaoh_enemy_ship_pick_escape_point(const PharaohEnemyShipContext *c,
    int32_t *x, int32_t *y, int32_t dx0, int32_t dy0, int32_t dx1, int32_t dy1,
    int32_t dx2, int32_t dy2, int32_t walker_id);
/* 0x004A5880 */
void pharaoh_enemy_ship_play_ram_sound(const PharaohEnemyShipContext *c, int32_t divisor);
/* 0x004A59C0 */
int32_t pharaoh_enemy_ship_find_ship_at(const PharaohEnemyShipContext *c,
    int32_t grid_offset, int32_t excluded);
/* 0x004A5C10 */
int32_t pharaoh_enemy_ship_find_ram_target(const PharaohEnemyShipContext *c, int32_t walker_id);
/* 0x004A5560 */
int32_t pharaoh_ship_find_closest(const PharaohEnemyShipContext *c,
    int32_t walker_id, int32_t size, int32_t any);
/* 0x004AECE0: the current ship drops its route every 100 ticks. */
void pharaoh_enemy_ship_reroute_tick(const PharaohEnemyShipContext *c);
/* 0x004AEAB0 */
uint8_t pharaoh_enemy_ship_landing_water_tile(const PharaohEnemyShipContext *c,
    int32_t *x, int32_t *y);
#endif
