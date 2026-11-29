#ifndef PHARAOH_MONUMENTS_MONUMENT_LABORER_CHECKS_H
#define PHARAOH_MONUMENTS_MONUMENT_LABORER_CHECKS_H

#include <stdint.h>

#include "pharaoh/commerce/storage_source.h"
#include "pharaoh/monuments/laborer_jobs.h"
#include "pharaoh/monuments/stages.h"

/* Logical view of a native scripted monument object (the receiver passed in
   ECX). `blocked` is its virtual slot +0x24, called with the building id; the
   bound C owner is supplied by the host (indirect target not yet resolved). */
typedef struct PharaohMonumentJobObject {
    void *self;
    uint8_t (*blocked)(void *self, int32_t building_id);
    const int32_t *stage_by_part;              /* self + 0x58, 13 DWORDs per part */
    uint8_t *fetch_flag;                       /* self + 0x4C BYTE */
    const PharaohMonumentWorkEntry *entries;   /* royal-tomb work table (75 rows) */
} PharaohMonumentJobObject;

typedef struct PharaohMonumentLaborerContext {
    PharaohBuildingTypeRecord *buildings;
    PharaohWalkerQueryRecord *walkers;
    const PharaohMonumentWorkAssignment *abu_simbel_assignments; /* 56 rows, 0x00420C40 */
    PharaohMonumentJobObject *abu_simbel;      /* 0x006DE650 */
    PharaohMonumentJobObject *tombs[4];        /* types 0xE5, 0xEA, 0xEB, 0xEC:
                                                  0x006F9320 0x006F5648 0x006DE9E0 0x006E9188 */
    PharaohStorageSourceContext *storage;      /* 0x0045BB50, result 0x00D3B4E4/0x00D3B4E0 */
} PharaohMonumentLaborerContext;

/* Complete typed C translations of Pharaoh.exe entries (native x/y arguments unused). */
uint8_t pharaoh_abu_simbel_check_worker_assignment(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign, uint8_t mode);                 /* 0x00401D40 */
int32_t pharaoh_abu_simbel_find_building_for_walker(PharaohMonumentLaborerContext *c,
    int32_t walker_id, uint8_t mode);                                                      /* 0x00401ED0 */
int32_t pharaoh_abu_simbel_find_work_for_laborer(PharaohMonumentLaborerContext *c,
    int32_t walker_id);                                                                    /* 0x00401F30 */
uint8_t pharaoh_royal_tomb_check_work_for_walker(PharaohMonumentLaborerContext *c,
    PharaohMonumentJobObject *tomb, int32_t building_id, int32_t walker_id, uint8_t assign); /* 0x00547C10 */
uint8_t pharaoh_royal_tomb_check_work(PharaohMonumentLaborerContext *c,
    PharaohMonumentJobObject *tomb, int32_t building_id, int32_t walker_id, uint8_t assign); /* 0x00559110 */
int32_t pharaoh_tomb_artisan_find_paint_task(PharaohMonumentLaborerContext *c, int32_t walker_id); /* 0x004BC2E0 */
int32_t pharaoh_tomb_artisan_find_lamp_task(PharaohMonumentLaborerContext *c, int32_t walker_id);  /* 0x004BC3B0 */

#endif
