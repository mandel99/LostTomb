#pragma once
#include "walker/RecordQueries.h"
#include "building/TypeQueries.h"

/* Building-bound roamers sharing one native body: they die when their home
   stops working or sends another walker, roam on roads and draw a walk or
   corpse image from their own image group. */
typedef struct ServiceRoamerLive {
    void *userData;
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *imageDirection; /* 0x00E94E00 */
    const int32_t *imageGroups; /* 0x00F55BB4, 8-byte entries */
    const uint8_t *corpseOffsets; /* 0x005D048C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} ServiceRoamerLive;
void WalkerLaborSeekerActionLive(const ServiceRoamerLive *c); /* 0x0048BFF0, type 5 */
void WalkerTeacherActionLive(const ServiceRoamerLive *c); /* 0x00494200, type 29 */
void WalkerLibrarianActionLive(const ServiceRoamerLive *c); /* 0x004942F0, type 30 */
void WalkerDentistActionLive(const ServiceRoamerLive *c); /* 0x004943E0, type 31 */
void WalkerPhysicianActionLive(const ServiceRoamerLive *c); /* 0x004944D0, type 32 */
void WalkerApothecaryActionLive(const ServiceRoamerLive *c); /* 0x004945C0, type 33 */
void WalkerEmbalmerActionLive(const ServiceRoamerLive *c); /* 0x004946B0, type 34 */
void WalkerMissionaryActionLive(const ServiceRoamerLive *c); /* 0x0049B2A0, type 64 */

/* 0x0049B280, type 63: only shows the first image of group 62. */
typedef struct StaticImageLive {
    const int32_t *currentWalker; /* 0x00D056F8 */
    const int32_t *image; /* 0x00F55DA4 */
    WalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} StaticImageLive;
void WalkerStaticImageActionLive(const StaticImageLive *c); /* 0x0049B280 */
