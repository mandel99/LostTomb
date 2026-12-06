#ifndef PHARAOH_POPULATION_CRIMINALS_H
#define PHARAOH_POPULATION_CRIMINALS_H

#include <stdint.h>

/* Native state for house criminal spawning (0x00469B90..0x00469E40). */
typedef struct PharaohCriminalContext {
    uint8_t *buildings;              /* 0x007999D8, stride 0x108 */
    uint8_t *walkers;                /* 0x00BCD5F8, stride 0x184 */
    const int32_t *highest_building; /* 0x0078D790 */
    const uint8_t *house_models;     /* 0x0070CDF8, stride 88, crime base DWORD +0x14 */
    const uint8_t *players;          /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;  /* 0x00EAAC28 */
    int32_t *tick;                   /* 0x00978D80 */
    const uint8_t *const *scenario;  /* 0x00E20768, kind BYTE +4 */
    const int8_t *robber_warning;    /* 0x00E38EA8 */
    const int32_t *resources;        /* 0x00784E7C, 35 DWORD amounts */
    const int32_t *road_x;           /* 0x00D3B4E4 */
    const int32_t *road_y;           /* 0x00D3B4E0 */
    void *user;
    void (*select_text)(void *user, int32_t group, int32_t entry);             /* 0x004CC110 */
    int32_t (*road_within)(void *user, int32_t x, int32_t y, int32_t size, int32_t distance); /* 0x0047FE60 */
    int32_t (*create_walker)(void *user, uint8_t owner, int32_t type, int32_t x, int32_t y,
        int8_t direction);                                                      /* 0x004B4800 */
} PharaohCriminalContext;

/* 0x00469B90: every tenth call, spawn up to 2% of the city population (player
   DWORD +0x24) as criminals from houses whose crime counter reached 1000. */
void pharaoh_criminals_update(PharaohCriminalContext *c);
/* 0x00469C60: count times, spawn from the house with the largest crime counter.
   The crime counter reset keeps the native index after the scan (highest + 1). */
void pharaoh_criminals_spawn_worst(PharaohCriminalContext *c, int32_t count);
/* 0x00469D50: whether tomb robbers have a target: an unrobbed tomb building in
   scenario kinds 'A'/'V', or a stocked valuable resource. Only AL is defined. */
uint8_t pharaoh_criminals_robbers_have_target(PharaohCriminalContext *c);
/* 0x00469E40: spawn walker 0x17 (thief) or 0x18 (tomb robber) for a house. */
void pharaoh_criminals_spawn(PharaohCriminalContext *c, int32_t building_id, uint8_t robber);

#endif
