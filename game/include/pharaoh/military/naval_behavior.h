#ifndef PHARAOH_MILITARY_NAVAL_BEHAVIOR_H
#define PHARAOH_MILITARY_NAVAL_BEHAVIOR_H

#include <stddef.h>
#include <stdint.h>

#include "pharaoh/core/crt_random.h"
#include "pharaoh/military/enemy_ship_queries.h"
#include "pharaoh/walker/record_queries.h"

/* Native formation record (0x00BCB9C8, stride 0x90) as an invasion landing
   fills it. */
typedef struct PharaohNavalFormation {
    uint8_t reserved_000[0x44];
    int16_t invasion_param;             /* 0x44 */
    uint8_t reserved_046[0x6a - 0x46];
    uint8_t invasion_nation;            /* 0x6A */
    uint8_t reserved_06b[0x71 - 0x6b];
    uint8_t orientation;                /* 0x71 */
    uint8_t reserved_072[0x78 - 0x72];
    int16_t invasion_event_id;          /* 0x78 */
    uint8_t reserved_07a[0x88 - 0x7a];
    int16_t invasion_sequence;          /* 0x88 */
    uint8_t reserved_08a[0x90 - 0x8a];
} PharaohNavalFormation;
_Static_assert(sizeof(PharaohNavalFormation) == 0x90 &&
    offsetof(PharaohNavalFormation, invasion_nation) == 0x6a &&
    offsetof(PharaohNavalFormation, invasion_sequence) == 0x88,
    "naval formation view must keep the native offsets");

typedef struct PharaohNavalContext {
    PharaohNavalWalker *walkers;                    /* 0x00BCD5F8 */
    PharaohNavalFormation *formations;              /* 0x00BCB9C8 */
    const PharaohWalkerTypeProperties *properties;  /* 0x007090CC, stride 0x38 */
    const int32_t *current_walker_id;               /* 0x00D056F8 */
    const uint32_t *current_player;                 /* 0x00EAAC28 */
    int32_t *enemy_ship_ticks;                      /* 0x00EA5EA4, player stride 0x49D8 */
    const int32_t *game_month;                      /* 0x0078D7C0 */
    const int32_t *random_value;                    /* 0x00D3B374 */
    PharaohCrtRandom *crt_random;                   /* 0x00604950 */
    int16_t *invasion_sequence;                     /* 0x00775900 */
    const int16_t *river_entry;                     /* 0x00784C8C, x then y */
    const int16_t *river_exit;                      /* 0x00784C90, x then y */
    const uint32_t *terrain;                        /* 0x00AF598C */
    const int32_t *grid_origin;                     /* 0x00BCA2D8 */
    const int32_t *view_orientation;                /* 0x00BCA2E0 */
    int32_t *image_direction;                       /* 0x00E94E00 */
    const uint8_t *ram_divisors;                    /* 0x005DC24C, [target][ship] */
    int32_t *target_distance_x;                     /* 0x00D3B4FC */
    int32_t *target_distance_y;                     /* 0x00D3B4F8 */
    const int32_t *sinking_image;                   /* 0x00F56E14 */
    const int32_t *enemy_transport_moving_image;    /* 0x00F563D4 */
    const int32_t *enemy_transport_corpse_image;    /* 0x00F563DC */
    const int32_t *enemy_transport_idle_image;      /* 0x00F563E4 */
    const int32_t *enemy_warship_moving_image;      /* 0x00F563EC */
    const int32_t *enemy_warship_corpse_image;      /* 0x00F563F4 */
    const int32_t *enemy_warship_idle_image;        /* 0x00F563FC */
    const int32_t *egyptian_warship_moving_image;   /* 0x00F56FC4 */
    const int32_t *egyptian_warship_corpse_image;   /* 0x00F56FCC */
    const int32_t *egyptian_warship_idle_image;     /* 0x00F56FD4 */
    const int32_t *egyptian_transport_moving_image; /* 0x00F56FE4 */
    const int32_t *egyptian_transport_corpse_image; /* 0x00F56FEC */
    const int32_t *egyptian_transport_idle_image;   /* 0x00F56FF4 */
    void (*move_ticks)(void *, int32_t walker_id, int32_t speed);           /* 0x004A5DA0 */
    void (*remove_route)(void *, int32_t walker_id);                        /* 0x004B3250 */
    void (*nearest_free_land)(void *, int32_t *x, int32_t *y);              /* 0x004AD880 */
    void (*collapse_cell)(void *, int32_t x, int32_t y, int32_t grid);      /* 0x00469140 */
    void (*invasion_warning)(void *, int32_t event_id, int32_t grid);       /* 0x004463C0 */
    int32_t (*adjust_by_percentage)(void *, int32_t value, int32_t percent); /* 0x004CDE40 */
    int32_t (*percent_of)(void *, int32_t value, int32_t total);           /* 0x004CDE60 */
    int32_t (*allocate_formation)(void *, int32_t type, int32_t layout,
        int32_t legion, int32_t x, int32_t y);                              /* 0x004B6FF0 */
    int32_t (*create_walker)(void *, int32_t zero, int32_t type, int32_t x,
        int32_t y, int32_t direction);                                      /* 0x004B4800 */
    void (*name_walker)(void *, int32_t walker_id);                         /* 0x004B5AF0 */
    void (*move_ship)(void *, int32_t walker_id, int32_t cautious);         /* 0x004A5680 */
    int32_t (*warship_find_ram_target)(void *, int32_t walker_id);          /* 0x004A5A80 */
    int32_t (*enemy_find_ram_target)(void *, int32_t walker_id);            /* 0x004A5C10 */
    void (*play_ram_sound)(void *, int32_t divisor);                        /* 0x004A5880 */
    void (*spawn_dust)(void *, int32_t x, int32_t y, int32_t a, int32_t b); /* 0x0048C0E0 */
    uint8_t (*ship_is_docked)(void *, int32_t walker_id);                   /* 0x004A4300 */
    int32_t (*find_enemy)(void *, int32_t walker_id, int32_t range);        /* 0x004BCAE0 */
    void (*create_projectile)(void *, int32_t walker_id, int32_t x, int32_t y,
        int32_t target_x, int32_t target_y, int32_t kind);                  /* 0x004B45C0 */
    int32_t (*find_closest_ship)(void *, int32_t walker_id, int32_t size,
        int32_t any);                                                       /* 0x004A5560 */
    uint8_t (*general_direction)(void *, int32_t x, int32_t y,
        int32_t to_x, int32_t to_y);                                        /* 0x0051CBA0 */
    void (*pick_escape)(void *, int32_t *x, int32_t *y, int32_t dx0, int32_t dy0,
        int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2, int32_t walker_id); /* 0x004A4850 */
    uint8_t (*landing_water_tile)(void *, int32_t *x, int32_t *y);          /* 0x004AEAB0 */
    void (*reroute_tick)(void *);                                           /* 0x004AECE0 */
    void (*sink)(void *, int32_t walker_id);                                /* 0x004AD340 */
    void (*transport_wait)(void *, int32_t walker_id, int32_t *moving);     /* 0x004AD350 */
    void (*transport_move)(void *, int32_t walker_id, int32_t *moving);     /* 0x004AD450 */
    void (*warship_wait)(void *, int32_t walker_id, int32_t *moving);       /* 0x004AE1F0 */
    void (*warship_move)(void *, int32_t walker_id, int32_t *moving);       /* 0x004AE270 */
    void (*warship_attack)(void *, int32_t walker_id, int32_t *moving);     /* 0x004AE650 */
    void (*warship_leave)(void *, int32_t walker_id, int32_t *moving);      /* 0x004AEC80 */
    void (*warship_shoot)(void *, int32_t walker_id);                       /* 0x004AED10 */
    void *user_data;
} PharaohNavalContext;

void pharaoh_enemy_transport_unload(const PharaohNavalContext *, int32_t walker_id, int32_t x, int32_t y);
void pharaoh_enemy_transport_go_to_landing(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_enemy_transport_go_away(const PharaohNavalContext *, int32_t walker_id);
void pharaoh_enemy_transport_evade(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_enemy_transport_action(const PharaohNavalContext *);
void pharaoh_egyptian_transport_action(const PharaohNavalContext *);
void pharaoh_enemy_warship_ram(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_enemy_warship_evade(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_enemy_warship_patrol(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_enemy_warship_action(const PharaohNavalContext *);
void pharaoh_egyptian_warship_action(const PharaohNavalContext *);
void pharaoh_warship_move_to_attack(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_warship_sail_to_destination(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_warship_evade(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);
void pharaoh_warship_attack_ship(const PharaohNavalContext *, int32_t walker_id, int32_t *moving);

#endif
