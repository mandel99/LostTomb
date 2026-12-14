#pragma once
#include "city/WarningTypes.h"
#include "ui/WindowDrawOperations.h"
#include "runtime/TextLoading.h"
typedef struct WarningDrawLiveState {
    CityWarningTable *warnings; /* 0x00E94E28 */
    int32_t *animations; /* 0x00F53F34, slots 9..13 of the native shared animation table */
    const uint8_t *windowId; /* 0x00E38DDA */
    const uint8_t *extraOffset; /* 0x00E38E60 */
    uint8_t *refresh; /* 0x00E38DC8 */
    int32_t *activeCount; /* 0x00E950D8 */
    const int32_t *clock; /* 0x00E92E0C */
    const int32_t *warningImage; /* 0x00F5684C */
    const WindowGlobals *window;
    const WindowDrawOperations *draw;
    const TextSelection *hint;
    void (*clear)(void *); /* 0x004E2AB0 */
    uint8_t (*selectHint)(void *); /* 0x004E2530 */
    void (*animated)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t); /* 0x00537000 */
    int32_t (*click)(void *,int32_t); /* 0x00536FD0 */
    void (*rawCentered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC720 */
} WarningDrawLiveState;
void WarningDrawLive(const WarningDrawLiveState *); /* 0x004E2720 */
