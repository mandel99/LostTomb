#pragma once

#include <stdint.h>

#include "commerce/StorageSource.h"
#include "monuments/LaborerJobs.h"
#include "monuments/MausoleumImages.h"
#include "monuments/Stages.h"

/* Logical view of a native scripted monument object (the receiver passed in
   ECX). `blocked` is its virtual slot +0x24, called with the building id; the
   bound C owner is supplied by the host (indirect target not yet resolved). */
typedef struct MonumentJobObject {
    void *self;
    uint8_t (*blocked)(void *self, int32_t buildingId);
    const int32_t *stageByPart;              /* self + 0x58, 13 DWORDs per part */
    uint8_t *fetchFlag;                       /* self + 0x4C BYTE */
    const MonumentWorkEntry *entries;   /* royal-tomb work table (75 rows) */
} MonumentJobObject;

typedef struct MonumentLaborerContext {
    BuildingTypeRecord *buildings;      /* 0x007999D8 */
    WalkerQueryRecord *walkers;         /* 0x00BCD5F8 */
    const MonumentWorkAssignment *abuSimbelAssignments; /* 56 rows, 0x00420C40 */
    MonumentJobObject *abuSimbel;      /* C view of native object 006DE650 */
    MonumentJobObject *tombs[4];        /* types 0xE5, 0xEA, 0xEB, 0xEC:
                                                  0x006F9320 0x006F5648 0x006DE9E0 0x006E9188 */
    StorageSourceContext *storage;      /* 0x0045BB50, result 0x00D3B4E4/0x00D3B4E0 */
    MausoleumImageContext *mausoleumImages; /* 0x004DFBB0 */
    const uint32_t *mausoleumParts;           /* 0x005E2AE4, 13 DWORDs per part */
    const MonumentWorkAssignment *sunTempleAssignments; /* 13 rows, 0x00420430 */
    const uint32_t *sunTempleParts;          /* 0x00601DE4, 13 DWORDs per part */
} MonumentLaborerContext;

struct LaborerJobContext;

/* 0x004BC140 dispatch: the library, caesareum and lighthouse finders take their
   monument object and its building check as host-bound owners. */
typedef struct LaborerDispatchContext {
    struct LaborerJobContext *jobs;     /* 0x004F01E0, 0x004E5C00 */
    MonumentLaborerContext *monuments;
    const SphinxWorkEntry *sphinxEntries; /* 0x00420350 */
    const uint8_t *players;                    /* 0x00EA1870, stride 0x49D8; sphinx stage WORD +0x433A */
    const uint32_t *currentPlayer;             /* 0x00EAAC28 */
    void *caesareum, *lighthouse, *library;    /* 0x006FD368, 0x006DE548, 0x006FD5D8 */
    MonumentCheckBuildingWork caesareumCheck, lighthouseCheck, libraryCheck;
} LaborerDispatchContext;

/* Complete typed C translations of Pharaoh.exe entries (native x/y arguments unused). */
uint8_t AbuSimbelCheckWorkerAssignment(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign, uint8_t mode);                 /* 0x00401D40 */
uint8_t AbuSimbelCheckWorkForWalker(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign);                                 /* 0x00401EB0 */
int32_t AbuSimbelFindBuildingForWalker(MonumentLaborerContext *c,
    int32_t walkerId, uint8_t mode);                                                      /* 0x00401ED0 */
int32_t AbuSimbelFindWorkForLaborer(MonumentLaborerContext *c,
    int32_t walkerId);                                                                    /* 0x00401F30 */
uint8_t RoyalTombCheckWorkForWalker(MonumentLaborerContext *c,
    MonumentJobObject *tomb, int32_t buildingId, int32_t walkerId, uint8_t assign); /* 0x00547C10 */
uint8_t RoyalTombCheckWork(MonumentLaborerContext *c,
    MonumentJobObject *tomb, int32_t buildingId, int32_t walkerId, uint8_t assign); /* 0x00559110 */
uint8_t MausoleumCheckWorkForWalker(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign);                                /* 0x004E05F0 */
int32_t MausoleumFindWorkForWalker(MonumentLaborerContext *c, int32_t walkerId); /* 0x004E0C00 */
uint8_t SunTempleCheckWorkForWalker(MonumentLaborerContext *c,
    int32_t buildingId, int32_t walkerId, uint8_t assign);                                /* 0x005421D0 */
int32_t SunTempleFindWorkForLaborer(MonumentLaborerContext *c, int32_t walkerId); /* 0x00542A80 */
int32_t LaborerFindMonumentJob(LaborerDispatchContext *c, int32_t x, int32_t y,
    int32_t walkerId);                                                                     /* 0x004BC140 */
int32_t TombArtisanFindPaintTask(MonumentLaborerContext *c, int32_t walkerId); /* 0x004BC2E0 */
int32_t TombArtisanFindLampTask(MonumentLaborerContext *c, int32_t walkerId);  /* 0x004BC3B0 */

/* Bound `object` of the library/caesareum/lighthouse checks below, as passed
   through MonumentCheckBuildingWork by 0x004BC140. `job->blocked` is the
   native virtual slot +0x24; a non-zero result lets laborers fetch material. */
typedef struct MonumentCheckObject {
    MonumentLaborerContext *c;
    MonumentJobObject *job;
    const MonumentWorkAssignment *assignments; /* table of the find-work child */
} MonumentCheckObject;

/* Complete typed C translations of the thiscall entries (ret 0xC). AL is the
   logical result. */
uint8_t LibraryCheckWorkForWalker(void *object, int32_t buildingId,
    int32_t walkerId, uint8_t assign);                                     /* 0x0040ED70 */
uint8_t CaesareumCheckWorkForWalker(void *object, int32_t buildingId,
    int32_t walkerId, uint8_t assign);                                     /* 0x004176A0 */
uint8_t LighthouseCheckWorkForWalker(void *object, int32_t buildingId,
    int32_t walkerId, uint8_t assign);                                     /* 0x004E6C10 */
