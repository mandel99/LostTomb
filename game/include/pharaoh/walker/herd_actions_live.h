#ifndef PHARAOH_WALKER_HERD_ACTIONS_LIVE_H
#define PHARAOH_WALKER_HERD_ACTIONS_LIVE_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/walker/animal_choices.h"
#include "pharaoh/walker/speed_schedule_live.h"

/* Herd animals of table 0x005DC28C: ostrich (69) and antelope (70). */
typedef struct PharaohHerdAnimalContext {
    PharaohWalkerQueryRecord *walkers;            /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings;   /* 0x007999D8 */
    const int32_t *current_walker;                /* 0x00D056F8 */
    const PharaohWalkerTypeProperties *properties;/* 0x007090CC */
    uint8_t *players;                             /* 0x00EA1870, animals WORD +0x447A */
    const uint32_t *current_player;               /* 0x00EAAC28 */
    const uint8_t *formations;                    /* 0x00BCB9C8, stride 144, destination +0x3A/+0x3C */
    const int32_t *view_orientation;              /* 0x00BCA2E0 */
    int32_t *image_direction;                     /* 0x00E94E00 */
    const int32_t (*image_groups)[2];             /* 0x00F55BB4, stride 8 */
    PharaohRandomGeneratorContext random;         /* 0x00D3B364, pool 0x00D3B1C8 */
    int16_t *slot_walkers;                        /* 0x00D04E58 */
    const PharaohSpeedScheduleContext *speed;     /* 0x004A5DA0 */
    const PharaohAnimalCandidateContext *candidate; /* 0x004EAB10 */
    void *user;
    void (*melee)(void *, int32_t walker);        /* 0x004B17D0 */
    void (*react)(void *, int32_t walker);        /* 0x004EB000 */
    void (*die_sound)(void *, int32_t walker);    /* 0x004B5050 */
} PharaohHerdAnimalContext;

void pharaoh_walker_ostrich_action(const PharaohHerdAnimalContext *c);  /* 0x0049BD40 */
void pharaoh_walker_antelope_action(const PharaohHerdAnimalContext *c); /* 0x0049C750 */

#endif
