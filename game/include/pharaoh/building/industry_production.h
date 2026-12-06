#ifndef PHARAOH_BUILDING_INDUSTRY_PRODUCTION_H
#define PHARAOH_BUILDING_INDUSTRY_PRODUCTION_H

#include <stdint.h>

typedef struct PharaohIndustryProductionOperations {
    void *user_data;
    void (*prepare_farms)(void *);                                   /* 0x00488630 on 0x00BCA350 */
    uint8_t (*is_floodplain_farm)(void *, int32_t building);         /* 0x00488050 AL */
    uint32_t (*resource_blocked)(void *, int32_t building);          /* 0x00459240 */
    uint8_t (*production_paused)(void *, int32_t building);          /* 0x00488350 AL */
    int32_t (*god_group)(void *, int32_t god);                       /* 0x004C5120 */
    uint8_t (*temple_upgrade_present)(void *, int32_t god, int32_t level); /* 0x004C52D0 AL */
    uint8_t (*is_farm)(void *, int32_t building);                    /* 0x00488030 AL */
} PharaohIndustryProductionOperations;

typedef struct PharaohIndustryProductionContext {
    uint8_t *buildings;                  /* 0x007999D8, stride 0x108 */
    const int32_t *highest_building;     /* 0x0078D790 */
    const uint8_t *model_workers;        /* 0x00705EB8 WORD, stride 0x28 by type */
    const uint8_t *players;              /* 0x00EA1870, stride 0x49D8 */
    const uint32_t *current_player;      /* 0x00EAAC28 */
} PharaohIndustryProductionContext;

/* Complete typed C translation of Pharaoh.exe 0x00455900: advances the
   production progress (WORD +0x54) of working industries by their workers
   (+0x40), with a half bonus from the festival god of group 2 (some types
   also need its temple upgrade), capped at 200 (400 with raw input) except
   for farms; floodplain farms take their model workforce while permitted.
   Inactive type 0xB1 still progresses up to 400. */
void pharaoh_industry_production_update(const PharaohIndustryProductionContext *c,
    const PharaohIndustryProductionOperations *o);

#endif
