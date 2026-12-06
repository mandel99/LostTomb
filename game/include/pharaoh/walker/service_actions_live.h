#ifndef PHARAOH_WALKER_SERVICE_ACTIONS_LIVE_H
#define PHARAOH_WALKER_SERVICE_ACTIONS_LIVE_H

#include "pharaoh/building/type_queries.h"
#include "pharaoh/walker/record_queries.h"

/* Walker actions of table 0x005DC28C that roam around their own building. */
typedef struct PharaohServiceActionContext {
    PharaohWalkerQueryRecord *walkers;          /* 0x00BCD5F8 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *current_walker;              /* 0x00D056F8 */
    const int32_t *view_orientation;            /* 0x00BCA2E0 */
    int32_t *image_direction;                   /* 0x00E94E00 */
    const int32_t (*image_groups)[2];           /* 0x00F55BB4, stride 8 */
    void *user;
    void (*roam)(void *);                       /* 0x00493610 */
} PharaohServiceActionContext;

/* 0x0048BFF0 (5), 0x00494200 (29), 0x004942F0 (30), 0x004943E0 (31),
   0x004944D0 (32), 0x004945C0 (33), 0x004946B0 (34), 0x0049B2A0 (64) and
   0x004ABD50 (87). Other types are left alone. */
void pharaoh_walker_service_action(const PharaohServiceActionContext *c);

#endif
