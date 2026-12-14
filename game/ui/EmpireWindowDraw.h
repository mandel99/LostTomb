#pragma once

#include <stdint.h>

#include "ui/EmpireHitTesting.h"

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct EmpireWindowOperations {
    void *userData;
    void (*image)(void *, int32_t image, int32_t x, int32_t y);         /* 0x0053E590 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6250 */
    void (*cityTrade)(void *);                                        /* 0x0052DB10 */
    void (*routeInfo)(void *);                                        /* 0x0052E610 */
    void (*multiline)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t fontId, uint16_t color, int32_t originX,
        int32_t originY);                                             /* 0x004D6160 */
} EmpireWindowOperations;

/* Native city route view (0x0077DE00, stride 0x6A): BYTE +3 is the name id. */
typedef struct EmpireCityNameView {
    uint8_t reserved00[3];
    uint8_t nameId;
    uint8_t reserved04[0x6a - 4];
} EmpireCityNameView;

typedef struct EmpireWindowState {
    const int32_t *originX, *originY;          /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *screenWidth, *screenHeight; /* 0x00E38DB0/0x00E38DAC */
    const int32_t *borderImageBase;            /* 0x00F5697C */
    const int32_t *fontTitle;                   /* 0x00F56FB4 */
    const uint32_t *editorActive;               /* 0x00605A3C */
    const int32_t *selectedObject;              /* 0x00784F14, 1-based */
    const int32_t *selectedCity;                /* 0x00784F18 */
    const uint8_t *editorNames;                 /* 0x00E39088 */
    const EmpireHitObject *objects;       /* 0x0077F748 */
    const EmpireCityNameView *cities;     /* 0x0077DE00 */
    const int32_t *fontNormal;                  /* 0x00F56F8C */
    const int32_t *selectedRoute;               /* 0x005D2E88 */
    const uint8_t *windowId;                    /* 0x00E38DDA */
    const EmpireEventMarker *markers;     /* 0x00F535D0 */
    const uint8_t *events;                       /* 0x00785D74, stride 0x7C */
    const int32_t *eventCount;                  /* 0x00785D70 */
} EmpireWindowState;

/* Complete typed C translations of the empire window draw entries. */
void EmpireWindowDrawBorder(const EmpireWindowState *s,
    const EmpireWindowOperations *o);                           /* 0x0052D630 */
void EmpireWindowDrawCityName(const EmpireWindowState *s,
    const EmpireWindowOperations *o);                           /* 0x0052D940 */
void EmpireWindowDrawInfoPanel(const EmpireWindowState *s,
    const EmpireWindowOperations *o);                           /* 0x0052DA40 */
void EmpireWindowDrawRouteInfo(const EmpireWindowState *s,
    const EmpireWindowOperations *o);                           /* 0x0052E610 */
