#ifndef PHARAOH_MONUMENTS_MONUMENT_LABORER_CHECKS_H
#define PHARAOH_MONUMENTS_MONUMENT_LABORER_CHECKS_H

#include <stdint.h>

#include "pharaoh/commerce/storage_source.h"
#include "pharaoh/monuments/laborer_jobs.h"
#include "pharaoh/monuments/mausoleum_images.h"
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
    PharaohBuildingTypeRecord *buildings;      /* 0x007999D8 */
    PharaohWalkerQueryRecord *walkers;         /* 0x00BCD5F8 */
    const PharaohMonumentWorkAssignment *abu_simbel_assignments; /* 56 rows, 0x00420C40 */
    PharaohMonumentJobObject *abu_simbel;      /* C view of native object 006DE650 */
    PharaohMonumentJobObject *tombs[4];        /* types 0xE5, 0xEA, 0xEB, 0xEC:
                                                  0x006F9320 0x006F5648 0x006DE9E0 0x006E9188 */
    PharaohStorageSourceContext *storage;      /* 0x0045BB50, result 0x00D3B4E4/0x00D3B4E0 */
    PharaohMausoleumImageContext *mausoleum_images; /* 0x004DFBB0 */
    const uint32_t *mausoleum_parts;           /* 0x005E2AE4, 13 DWORDs per part */
    const PharaohMonumentWorkAssignment *sun_temple_assignments; /* 13 rows, 0x00420430 */
    const uint32_t *sun_temple_parts;          /* 0x00601DE4, 13 DWORDs per part */
} PharaohMonumentLaborerContext;

struct PharaohLaborerJobContext;

/* 0x004BC140 dispatch: the library, caesareum and lighthouse finders take their
   monument object and its building check as host-bound owners. */
typedef struct PharaohLaborerDispatchContext {
    struct PharaohLaborerJobContext *jobs;     /* 0x004F01E0, 0x004E5C00 */
    PharaohMonumentLaborerContext *monuments;
    const PharaohSphinxWorkEntry *sphinx_entries; /* 0x00420350 */
    const uint8_t *players;                    /* 0x00EA1870, stride 0x49D8; sphinx stage WORD +0x433A */
    const uint32_t *current_player;             /* 0x00EAAC28 */
    void *caesareum, *lighthouse, *library;    /* 0x006FD368, 0x006DE548, 0x006FD5D8 */
    PharaohMonumentCheckBuildingWork caesareum_check, lighthouse_check, library_check;
} PharaohLaborerDispatchContext;

/* Complete typed C translations of Pharaoh.exe entries (native x/y arguments unused). */
uint8_t pharaoh_abu_simbel_check_worker_assignment(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign, uint8_t mode);                 /* 0x00401D40 */
uint8_t pharaoh_abu_simbel_check_work_for_walker(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign);                                 /* 0x00401EB0 */
int32_t pharaoh_abu_simbel_find_building_for_walker(PharaohMonumentLaborerContext *c,
    int32_t walker_id, uint8_t mode);                                                      /* 0x00401ED0 */
int32_t pharaoh_abu_simbel_find_work_for_laborer(PharaohMonumentLaborerContext *c,
    int32_t walker_id);                                                                    /* 0x00401F30 */
uint8_t pharaoh_royal_tomb_check_work_for_walker(PharaohMonumentLaborerContext *c,
    PharaohMonumentJobObject *tomb, int32_t building_id, int32_t walker_id, uint8_t assign); /* 0x00547C10 */
uint8_t pharaoh_royal_tomb_check_work(PharaohMonumentLaborerContext *c,
    PharaohMonumentJobObject *tomb, int32_t building_id, int32_t walker_id, uint8_t assign); /* 0x00559110 */
uint8_t pharaoh_mausoleum_check_work_for_walker(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign);                                /* 0x004E05F0 */
int32_t pharaoh_mausoleum_find_work_for_walker(PharaohMonumentLaborerContext *c, int32_t walker_id); /* 0x004E0C00 */
uint8_t pharaoh_sun_temple_check_work_for_walker(PharaohMonumentLaborerContext *c,
    int32_t building_id, int32_t walker_id, uint8_t assign);                                /* 0x005421D0 */
int32_t pharaoh_sun_temple_find_work_for_laborer(PharaohMonumentLaborerContext *c, int32_t walker_id); /* 0x00542A80 */
int32_t pharaoh_laborer_find_monument_job(PharaohLaborerDispatchContext *c, int32_t x, int32_t y,
    int32_t walker_id);                                                                     /* 0x004BC140 */
int32_t pharaoh_tomb_artisan_find_paint_task(PharaohMonumentLaborerContext *c, int32_t walker_id); /* 0x004BC2E0 */
int32_t pharaoh_tomb_artisan_find_lamp_task(PharaohMonumentLaborerContext *c, int32_t walker_id);  /* 0x004BC3B0 */

/* Bound `object` of the library/caesareum/lighthouse checks below, as passed
   through PharaohMonumentCheckBuildingWork by 0x004BC140. `job->blocked` is the
   native virtual slot +0x24; a non-zero result lets laborers fetch material. */
typedef struct PharaohMonumentCheckObject {
    PharaohMonumentLaborerContext *c;
    PharaohMonumentJobObject *job;
    const PharaohMonumentWorkAssignment *assignments; /* table of the find-work child */
} PharaohMonumentCheckObject;

/* Complete typed C translations of the thiscall entries (ret 0xC). AL is the
   logical result. */
uint8_t pharaoh_library_check_work_for_walker(void *object, int32_t building_id,
    int32_t walker_id, uint8_t assign);                                     /* 0x0040ED70 */
uint8_t pharaoh_caesareum_check_work_for_walker(void *object, int32_t building_id,
    int32_t walker_id, uint8_t assign);                                     /* 0x004176A0 */
uint8_t pharaoh_lighthouse_check_work_for_walker(void *object, int32_t building_id,
    int32_t walker_id, uint8_t assign);                                     /* 0x004E6C10 */

#endif
