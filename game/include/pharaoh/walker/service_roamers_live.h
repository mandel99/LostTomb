#ifndef PHARAOH_SERVICE_ROAMERS_LIVE_H
#define PHARAOH_SERVICE_ROAMERS_LIVE_H
#include "pharaoh/walker/record_queries.h"
#include "pharaoh/building/type_queries.h"

/* Building-bound roamers sharing one native body: they die when their home
   stops working or sends another walker, roam on roads and draw a walk or
   corpse image from their own image group. */
typedef struct PharaohServiceRoamerLive {
    void *user_data;
    void (*roam)(void *); /* 0x00493610, its pushed argument is unused */
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *orientation; /* 0x00BCA2E0 */
    int32_t *image_direction; /* 0x00E94E00 */
    const int32_t *image_groups; /* 0x00F55BB4, 8-byte entries */
    const uint8_t *corpse_offsets; /* 0x005D048C */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohServiceRoamerLive;
void pharaoh_walker_labor_seeker_action_live(const PharaohServiceRoamerLive *c); /* 0x0048BFF0, type 5 */
void pharaoh_walker_teacher_action_live(const PharaohServiceRoamerLive *c); /* 0x00494200, type 29 */
void pharaoh_walker_librarian_action_live(const PharaohServiceRoamerLive *c); /* 0x004942F0, type 30 */
void pharaoh_walker_dentist_action_live(const PharaohServiceRoamerLive *c); /* 0x004943E0, type 31 */
void pharaoh_walker_physician_action_live(const PharaohServiceRoamerLive *c); /* 0x004944D0, type 32 */
void pharaoh_walker_apothecary_action_live(const PharaohServiceRoamerLive *c); /* 0x004945C0, type 33 */
void pharaoh_walker_embalmer_action_live(const PharaohServiceRoamerLive *c); /* 0x004946B0, type 34 */
void pharaoh_walker_missionary_action_live(const PharaohServiceRoamerLive *c); /* 0x0049B2A0, type 64 */

/* 0x0049B280, type 63: only shows the first image of group 62. */
typedef struct PharaohStaticImageLive {
    const int32_t *current_walker; /* 0x00D056F8 */
    const int32_t *image; /* 0x00F55DA4 */
    PharaohWalkerQueryRecord *walkers; /* 0x00BCD5F8 */
} PharaohStaticImageLive;
void pharaoh_walker_static_image_action_live(const PharaohStaticImageLive *c); /* 0x0049B280 */
#endif
