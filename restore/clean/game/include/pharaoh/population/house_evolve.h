#ifndef PHARAOH_POPULATION_HOUSE_EVOLVE_H
#define PHARAOH_POPULATION_HOUSE_EVOLVE_H

#include <stdint.h>

/* Native globals and helpers shared by the per-type house evolve functions
 * of table 0x005DA3D4 (house types 10..29). Every helper is an existing C
 * owner, reached through the host so its own context stays in one place. */
typedef struct PharaohHouseEvolveContext {
    uint8_t *buildings;            /* 0x007999D8, stride 0x108 */
    const int32_t *house_id;       /* 0x0078D838, current house */
    int32_t *status;               /* 0x0078D7E4, -1 devolve / 0 stay / 1 evolve */
    int32_t *routing_dirty;        /* 0x0078D588 */
    void *user;
    int32_t (*try_merge)(void *, int32_t house);                         /* 0x0046B840 */
    int32_t (*refresh_image)(void *);                                     /* 0x004539A0 */
    int32_t (*check_desirability)(void *, int32_t house);                 /* 0x00453AF0 */
    uint32_t (*check_requirements)(void *, int32_t house, uint32_t next); /* 0x00453B40 */
    void (*change_type)(void *, int32_t house, int32_t type);             /* 0x0046CEA0 */
    uint32_t (*can_expand)(void *, int32_t house, int32_t tiles);         /* 0x0046B480 */
    void (*split_neighbours)(void *, int32_t house, int32_t tiles);       /* 0x0046B940 */
    int32_t (*collect_stock)(void *, int32_t house, int32_t tiles);       /* 0x0046B9E0 */
    void (*expand_2x2)(void *, int32_t house, int32_t people);            /* 0x0046BAB0 */
    void (*expand_3x3)(void *, int32_t house, int32_t people);            /* 0x0046BBC0 */
    void (*expand_4x4)(void *, int32_t house, int32_t people);            /* 0x0046BCB0 */
    void (*split_2x2)(void *, int32_t house);                             /* 0x0046C1C0 */
    void (*shrink_3x3)(void *, int32_t house);                            /* 0x0046CB30 */
    void (*shrink_4x4)(void *, int32_t house);                            /* 0x0046CCF0 */
    void (*refresh_gardens)(void *);                                      /* 0x00476530 */
} PharaohHouseEvolveContext;

/* Complete typed C translations of 0x00452980..0x00453900, one per house
 * type 10..29. Each takes the PharaohHouseEvolveContext as `context`, which
 * matches the lifecycle evolve table signature. */
void pharaoh_house_evolve_10(void *context); /* 0x00452980 */
void pharaoh_house_evolve_11(void *context); /* 0x00452A20 */
void pharaoh_house_evolve_12(void *context); /* 0x00452B00 */
void pharaoh_house_evolve_13(void *context); /* 0x00452BD0 */
void pharaoh_house_evolve_14(void *context); /* 0x00452CA0 */
void pharaoh_house_evolve_15(void *context); /* 0x00452D70 */
void pharaoh_house_evolve_16(void *context); /* 0x00452E40 */
void pharaoh_house_evolve_17(void *context); /* 0x00452F10 */
void pharaoh_house_evolve_18(void *context); /* 0x00452FE0 */
void pharaoh_house_evolve_19(void *context); /* 0x004530B0 */
void pharaoh_house_evolve_20(void *context); /* 0x004531C0 */
void pharaoh_house_evolve_21(void *context); /* 0x00453280 */
void pharaoh_house_evolve_22(void *context); /* 0x00453340 */
void pharaoh_house_evolve_23(void *context); /* 0x00453400 */
void pharaoh_house_evolve_24(void *context); /* 0x00453500 */
void pharaoh_house_evolve_25(void *context); /* 0x004535C0 */
void pharaoh_house_evolve_26(void *context); /* 0x00453680 */
void pharaoh_house_evolve_27(void *context); /* 0x00453740 */
void pharaoh_house_evolve_28(void *context); /* 0x00453840 */
void pharaoh_house_evolve_29(void *context); /* 0x00453900 */

/* Native table 0x005DA3D4 indexed by building type; entries 0..9 are unused. */
extern void (*const pharaoh_house_evolve_by_type[30])(void *context);

#endif
