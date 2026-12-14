#pragma once

#include "rendering/ImageDraw.h"
#include "rendering/WalkerOverlay.h"

typedef struct FormationDrawRecord {
    uint8_t reserved00[2], legionId, reserved03[0x76];
    int16_t experience;
    uint8_t reserved7c[6];
    int16_t requestEventId;
    int32_t shipWalkerId;
    uint8_t reserved88[8];
} FormationDrawRecord;

typedef struct WalkerDrawOperations {
    void *userData;
    void (*pyramidWalkerOffset)(void *,int32_t,int32_t *,int32_t *); /*004F0D30*/
    void (*drawNumber)(void *,int32_t,int32_t,const char *,int32_t,int32_t,int32_t,int32_t); /*004CCE00*/
} WalkerDrawOperations;

typedef struct WalkerDrawContext {
    const WalkerQueryRecord *walkers;        /* 0x00BCD5F8 */
    const FormationDrawRecord *formations;   /* 0x00BCB9C8 */
    const SpriteGroupRecord *groups;         /* 0x00F55BB0 */
    ImageDrawContext *draw;
    const WalkerOverlayContext *overlay;
    const uint32_t *orientation;                    /* 0x00BCA2E0 */
    const int32_t *tileHalfWidth;                 /* 0x0070E45C */
    const int32_t *tileHalfHeight;                /* 0x0070E44C */
    int32_t *selectedX;                            /* 0x0070E3E4 */
    int32_t *selectedY;                            /* 0x0070E3E0 */
    const uint8_t *skipDraw;                       /* 0x00978D78 */
    int32_t *imageDirection;                       /* 0x00E94E00 */
    const WalkerDrawOperations *operations;
} WalkerDrawContext;

void CityDrawWalker(WalkerDrawContext *,int32_t walkerId,
    int32_t x,int32_t y,uint32_t selection);
