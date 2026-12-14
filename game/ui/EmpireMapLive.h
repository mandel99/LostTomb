#pragma once
#include "ui/WindowDrawOperations.h"
#include "ui/EmpireHitTesting.h"
#include "assets/SpriteLibraries.h"
#include "events/EventQueries.h"
#include <stddef.h>
typedef struct EmpireMapLive {
    const WindowGlobals *g;
    const WindowDrawOperations *draw;
    int32_t *animation; /* 0x00F53FD8 */
    int32_t *routeAnimation; /* 0x00F53FE0 */
    const int32_t *displayWidth; /* 0x00E38D9C */
    const int32_t *displayHeight; /* 0x00E38D98 */
    const int32_t *insetX; /* 0x005D2A18 */
    const int32_t *insetY; /* 0x005D2A1C */
    const int32_t *insetBottom; /* 0x005D2A20 */
    const int32_t *contentWidth; /* 0x005D2A10 */
    const int32_t *contentHeight; /* 0x005D2A14 */
    int32_t *viewWidth; /* 0x00D3B574 */
    int32_t *viewHeight; /* 0x00D3B570 */
    int32_t *scrollX; /* 0x00775910 */
    int32_t *scrollY; /* 0x0077590C */
    int32_t *drawScrollX; /* 0x00D3B56C */
    int32_t *drawScrollY; /* 0x00D3B568 */
    int32_t *clipLeft; /* 0x00D3B55C */
    int32_t *clipTop; /* 0x00D3B554 */
    int32_t *clipRight; /* 0x00D3B558 */
    int32_t *clipBottom; /* 0x00D3B550 */
    const int32_t *background; /* 0x00F56DB4 */
    const int32_t *pixelMode; /* 0x00E92DFC */
    const int32_t *font; /* 0x00F56F84 */
    const int32_t *imageCount; /* 0x0126517C */
    const int32_t *banner; /* 0x00F56B0C */
    const int32_t *dots; /* 0x00F568C4 */
    const int32_t *ship; /* 0x00F569B4 */
    const int32_t *land; /* 0x00F569AC */
    const uint8_t *window; /* 0x00E38DDA */
    const uint8_t *editorNames; /* 0x00E39088 */
    const int32_t *expanded; /* 0x00784CB4 */
    const int32_t *selectedObject; /* 0x0077591C */
    const int32_t *selectedRoute; /* 0x005D2A30 */
    const int32_t *empireTool; /* 0x00775928, EmpireEditorToolContext */
    EmpireObjectRecord *objects; /* 0x0077F748, 200 */
    EmpireRouteRecord *routes; /* 0x00776FB0, 50 */
    const EmpireCityRecord *cities; /* 0x0077DE00 */
    const SpriteImageRecordContext *images; /* 0x010D69F8 */
    EmpireEventMarker *markers; /* 0x00F535D0, 100 */
    int32_t *markerCount; /* 0x00F53FDC */
    const char *suffix; /* 0x0057C048 */
    void (*dashBlink)(void *); /* 0x004CD810 */
    void (*dashedRect)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD710 */
    void (*cityRouteProbe)(void *,int32_t); /* 0x00444920 */
    int32_t (*textMeasure)(void *,int32_t,int32_t,int32_t); /* 0x004CC6C0 */
    uint8_t (*nextFrame)(void *,int32_t,uint8_t); /* 0x0052F790 */
    ScenarioEvent *(*nextInvasion)(void *,ScenarioEvent *,int32_t); /* 0x0044BB90 */
    uint8_t (*eventRunning)(void *,ScenarioEvent *); /* 0x0044D700 */
    int32_t (*monthsRemaining)(void *,ScenarioEvent *); /* 0x0044D750 */
    ScenarioEvent *(*nextRequest)(void *,ScenarioEvent *); /* 0x0044BAF0 */
    uint8_t (*requestProgress)(void *,ScenarioEvent *,int32_t *,int32_t *,uint8_t *,int32_t *); /* 0x00449750 */
} EmpireMapLive;
void EmpireMapDrawLive(const EmpireMapLive *c); /* 0x0052F8B0 */
