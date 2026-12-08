#ifndef PHARAOH_WALKER_PREDATOR_LIVE_H
#define PHARAOH_WALKER_PREDATOR_LIVE_H
#include <stdint.h>
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/walker/record_queries.h"

/* Live context of the predator walker actions of table 0x005DC28C. */
typedef struct PharaohPredatorLive {
    void *user_data;
    void (*sound)(void *, int32_t walker, int32_t sound, int32_t variant); /* 0x0053B4A0 */
    void (*melee)(void *, int32_t);                                        /* 0x004B17D0 */
    void (*corpse_tick)(void *, int32_t);                                  /* 0x004B1D50 */
    void (*move)(void *, int32_t, int32_t);                                /* 0x004A5DA0 */
    void (*detach_slot)(void *, int32_t);                                  /* 0x004B3250 */
    void (*choose_action)(void *, int32_t);                                /* 0x004ECD40 */
    void (*hunt)(void *, int32_t);                                         /* 0x004EAEC0 */
    void (*die_sound)(void *, int32_t);                                    /* 0x004B5050 */
    int32_t (*find_spot)(void *, int32_t x, int32_t y, int32_t start, int32_t from_x,
        int32_t from_y, int32_t kind);                                     /* 0x004EAB10 */
    void (*fallback)(void *, int32_t);                                     /* 0x004EC7C0 */
    void (*search_target)(void *, int32_t);                                /* 0x004EC990 */
    PharaohRandomGeneratorContext random; /* 0x00D3B364, pool 0x00D3B1C8 */
    const int32_t *current_walker;     /* 0x00D056F8 */
    const uint32_t *current_player;    /* 0x00EAAC28 */
    uint8_t *players;                  /* 0x00EA1870, animals WORD +0x447A */
    const uint32_t *terrain;           /* 0x00AF598C */
    const uint8_t *formations;         /* 0x00BCB9C8, stride 144 */
    const int32_t *orientation;        /* 0x00BCA2E0 */
    int32_t *image_direction;          /* 0x00E94E00 */
    const int32_t (*image_groups)[2];  /* 0x00F55BB4, stride 8 */
    const int32_t (*spot_offsets)[2];  /* 0x005CD978, 16 pairs */
    const int32_t (*far_offsets)[2];   /* 0x005CDB78, 16 pairs */
    const uint8_t *side_show;          /* 0x007027E1 */
    const int32_t *walker_type_stats;  /* 0x007090D0, 56-byte entries */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohPredatorLive;

void pharaoh_walker_crocodile_action_live(const PharaohPredatorLive *c); /* 0x0049D0F0 */
void pharaoh_walker_hyena_action_live(const PharaohPredatorLive *c);     /* 0x0049DC50 */
void pharaoh_walker_hippo_action_live(const PharaohPredatorLive *c);     /* 0x0049E8B0 */
void pharaoh_walker_asp_action_live(const PharaohPredatorLive *c);       /* 0x004A1130 */
void pharaoh_walker_lion_action_live(const PharaohPredatorLive *c);      /* 0x004A04D0 */
void pharaoh_walker_scorpion_action_live(const PharaohPredatorLive *c);  /* 0x0049F710 */
#endif
