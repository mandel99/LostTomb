#pragma once

#include <stdint.h>
#include "building/BuildingRecord.h"

/* Native globals and helpers shared by the per-type house evolve functions
 * of table 0x005DA3D4 (house types 10..29). Every helper is an existing C
 * owner, reached through the host so its own context stays in one place. */
typedef struct HouseEvolveContext {
    BuildingRecord *buildings;            /* 0x007999D8, stride 0x108 */
    const int32_t *houseId;       /* 0x0078D838, current house */
    int32_t *status;               /* 0x0078D7E4, -1 devolve / 0 stay / 1 evolve */
    int32_t *routingDirty;        /* 0x0078D588 */
    void *user;
    int32_t (*tryMerge)(void *, int32_t house);                         /* 0x0046B840 */
    int32_t (*refreshImage)(void *);                                     /* 0x004539A0 */
    int32_t (*checkDesirability)(void *, int32_t house);                 /* 0x00453AF0 */
    uint32_t (*checkRequirements)(void *, int32_t house, uint32_t next); /* 0x00453B40 */
    void (*changeType)(void *, int32_t house, int32_t type);             /* 0x0046CEA0 */
    uint32_t (*canExpand)(void *, int32_t house, int32_t tiles);         /* 0x0046B480 */
    void (*splitNeighbours)(void *, int32_t house, int32_t tiles);       /* 0x0046B940 */
    int32_t (*collectStock)(void *, int32_t house, int32_t tiles);       /* 0x0046B9E0 */
    void (*expand2x2)(void *, int32_t house, int32_t people);            /* 0x0046BAB0 */
    void (*expand3x3)(void *, int32_t house, int32_t people);            /* 0x0046BBC0 */
    void (*expand4x4)(void *, int32_t house, int32_t people);            /* 0x0046BCB0 */
    void (*split2x2)(void *, int32_t house);                             /* 0x0046C1C0 */
    void (*shrink3x3)(void *, int32_t house);                            /* 0x0046CB30 */
    void (*shrink4x4)(void *, int32_t house);                            /* 0x0046CCF0 */
    void (*refreshGardens)(void *);                                      /* 0x00476530 */
} HouseEvolveContext;

/* Complete typed C translations of 0x00452980..0x00453900, one per house
 * type 10..29. Each takes the HouseEvolveContext as `context`, which
 * matches the lifecycle evolve table signature. */
void HouseCheckEvolutions10(void *context); /* 0x00452980 */
void HouseCheckEvolutions11(void *context); /* 0x00452A20 */
void HouseCheckEvolutions12(void *context); /* 0x00452B00 */
void HouseCheckEvolutions13(void *context); /* 0x00452BD0 */
void HouseCheckEvolutions14(void *context); /* 0x00452CA0 */
void HouseCheckEvolutions15(void *context); /* 0x00452D70 */
void HouseCheckEvolutions16(void *context); /* 0x00452E40 */
void HouseCheckEvolutions17(void *context); /* 0x00452F10 */
void HouseCheckEvolutions18(void *context); /* 0x00452FE0 */
void HouseCheckEvolutions19(void *context); /* 0x004530B0 */
void HouseCheckEvolutions20(void *context); /* 0x004531C0 */
void HouseCheckEvolutions21(void *context); /* 0x00453280 */
void HouseCheckEvolutions22(void *context); /* 0x00453340 */
void HouseCheckEvolutions23(void *context); /* 0x00453400 */
void HouseCheckEvolutions24(void *context); /* 0x00453500 */
void HouseCheckEvolutions25(void *context); /* 0x004535C0 */
void HouseCheckEvolutions26(void *context); /* 0x00453680 */
void HouseCheckEvolutions27(void *context); /* 0x00453740 */
void HouseCheckEvolutions28(void *context); /* 0x00453840 */
void HouseCheckEvolutions29(void *context); /* 0x00453900 */

/* Native table 0x005DA3D4 indexed by building type; entries 0..9 are unused. */
extern void (*const houseEvolveByType[30])(void *context);
