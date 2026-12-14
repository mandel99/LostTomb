#pragma once

#include "building/TypeQueries.h"
#include "walker/RecordQueries.h"

/* Walker actions of table 0x005DC28C that roam around their own building. */
typedef struct ServiceActionContext {
    WalkerQueryRecord *walkers;          /* 0x00BCD5F8 */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *currentWalker;              /* 0x00D056F8 */
    const int32_t *viewOrientation;            /* 0x00BCA2E0 */
    int32_t *imageDirection;                   /* 0x00E94E00 */
    const int32_t (*imageGroups)[2];           /* 0x00F55BB4, stride 8 */
    void *user;
    void (*roam)(void *);                       /* 0x00493610 */
} ServiceActionContext;

/* 0x0048BFF0 (5), 0x00494200 (29), 0x004942F0 (30), 0x004943E0 (31),
   0x004944D0 (32), 0x004945C0 (33), 0x004946B0 (34), 0x0049B2A0 (64) and
   0x004ABD50 (87). Other types are left alone. */
void WalkerServiceAction(const ServiceActionContext *c);
