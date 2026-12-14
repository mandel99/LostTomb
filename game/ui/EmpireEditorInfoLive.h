#pragma once
#include "ui/WindowDrawOperations.h"
#include "commerce/EmpireQueries.h"
#include "assets/SpriteLibraries.h"

typedef struct EmpireEditorInfoLive {
    WindowGlobals g;
    const WindowDrawOperations *draw;
    const int32_t *mode, *objectMode, *selectedImage, *selectedObject; /* 0x00775928, 0x00775920, 0x00775924, 0x0077591C */
    const int32_t *selectedRoute; /* 0x005D2A30 */
    const int32_t *imageCount; /* 126517C */
    SpriteImageRecordContext *images; /* 10D69F8 */
    const EmpireObjectRecord *objects; /* 0x0077F748 */
    const EmpireRouteRecord *routes; /* 0x00776FB0 */
    const uint8_t *alternateNames; /* 0x00E39088 */
    const int32_t *resourceImageBase; /* 0x00F571FC */
    int32_t *clipLeft, *clipRight, *clipTop, *clipBottom; /* 0x00D3B55C, 0x00D3B554, 0x00D3B558, 0x00D3B550 */
    const int32_t *smallFont; /* 0x00F56F84 */
    const char *numberSuffix, *routeSuffix; /* 0x0057C048, 0x007027D4 */
    void *user;
    void (*raised)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD930 */
    void (*inset)(void *,int32_t,int32_t,int32_t,int32_t); /* 0x004CD890 */
    void (*centeredNumber)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    uint8_t (*nextFrame)(void *,int32_t,uint8_t); /* 0x0052F790 */
    void (*hint)(void *); /* 0x0052F850, previously translated */
} EmpireEditorInfoLive;
void EmpireEditorInfoDrawLive(const EmpireEditorInfoLive *); /* 0052EC50 */
