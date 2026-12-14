#pragma once

#include <stdint.h>

typedef struct EventListScrollContext {
    int32_t eventCount;            /* 0x00785D70 */
    int32_t scrollPosition;        /* 0x0078A620 */
    int32_t panelX;                /* 0x00E38DA8 */
    int32_t panelY;                /* 0x00E38DA4 */
    int32_t mouseX, mouseY;
    uint8_t mouseLeftDown;
    uint8_t *redrawRequested;
    int32_t scrollbarImageBase;   /* 0x00F56494 */
    void (*drawImage)(void *userData, int32_t imageId, int32_t x, int32_t y); /* 0x0053E590 */
    void *userData;
} EventListScrollContext;

uint32_t EventListDragScrollbar(EventListScrollContext *context);
void EventListDrawScrollDot(const EventListScrollContext *context);
