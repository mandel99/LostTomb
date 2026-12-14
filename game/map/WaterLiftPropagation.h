#pragma once

#include <stdint.h>
#include "building/BuildingRecord.h"

typedef struct WaterLiftOperations {
    void *userData;
    void (*resetWaterTiles)(void *);                                       /* 0x00468790 */
    uint8_t (*liftHasSource)(void *, int32_t building);                    /* 0x00487E60 AL */
    void (*liftStateChanged)(void *, int32_t building);                    /* 0x00487EC0 */
    void (*refreshFloods)(void *);                                          /* 0x004BEB90 on 0x00D05720 */
    int32_t (*waterOrientation)(void *, int32_t x, int32_t y, uint32_t rotate, uint8_t allow); /* 0x0047CC70 */
    void (*irrigateFrom)(void *, int32_t tile);                             /* 0x00468590 */
    void (*markTerrain)(void *, int32_t x, int32_t y, int32_t size, int32_t radius, uint32_t bits); /* 0x004824B0 */
    void (*setBuildingImage)(void *, uint16_t building, int32_t x, int32_t y, int32_t w, int32_t h,
        int32_t image, int32_t flags);                                       /* 0x0047BF50 */
} WaterLiftOperations;

typedef struct WaterLiftContext {
    uint32_t *terrain;                    /* 0x00AF598C, 0xCB10 tiles */
    BuildingRecord *buildings;                   /* 0x007999D8, stride 0x108 */
    const int32_t *highestBuilding;      /* 0x0078D790 */
    int16_t *workList;                   /* 0x0078E178, 8000 bytes */
    int32_t *workCount;                  /* 0x0078D83C */
    int32_t *workCursor;                 /* 0x0078D840 */
    const int32_t *liftsDisabled;        /* 0x0078D7B0 */
    int32_t *liftOrientation;            /* 0x00BC96DC */
    const int32_t *frontOffsets;         /* 0x005CD6C8, by orientation ^ 2 */
    const int32_t *backOffsets;          /* 0x005CD6D8 */
    const int8_t *desirability;           /* 0x00AC2D4C */
    const int32_t *wellImage;            /* 0x00F564D4 */
    const int32_t *fountainImage;        /* 0x00F56644 */
} WaterLiftContext;

/* Complete typed C translation of Pharaoh.exe 0x004555D0: clears the
   water terrain bits, re-evaluates every water lift (type 0x5A, state BYTE
   +0x35), propagates staffed active lifts in repeated work-list passes,
   marks their irrigation, then refreshes wells (0x5C) and water supplies
   (0xB4) with the desirable image variant. */
void WaterLiftPropagationRebuild(const WaterLiftContext *c,
    const WaterLiftOperations *o);
