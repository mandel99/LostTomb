#pragma once
#include "ui/WindowDrawOperations.h"
typedef struct ModalButtonNativeRecord { int16_t bounds[4]; uint8_t opaque[20]; } ModalButtonNativeRecord;
_Static_assert(sizeof(ModalButtonNativeRecord)==28,"native modal stride");
typedef struct ModalButtonsLive {
    const WindowGlobals *window;
    const WindowDrawOperations *draw;
    ModalButtonNativeRecord *buttons; /* 0x005F8910 */
    int32_t *count; /* 0x00F535C8 */
    const int32_t *selected; /* 0x00F535C4 */
    const uint8_t *confirmed; /* 0x00F535C0 */
    int32_t (*textWidth)(void *,const uint8_t *,int32_t); /* 0x004CBF30 */
    void (*rawCentered)(void *,const uint8_t *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CC720 */
} ModalButtonsLive;
int32_t ModalButtonsDrawLive(const ModalButtonsLive *,const uint8_t *,const uint8_t *,uint32_t); /* 0x00538940 */
