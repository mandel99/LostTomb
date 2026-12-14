#pragma once

#include <stdint.h>

typedef struct MissionViewOperations {
    /* 0x00425730 */
    void (*drawImageButtons)(void *userData, int32_t x, int32_t y,
        const void *buttons, int32_t count);
    void (*drawScrollbarDot)(void *userData); /* 0x004C72B0 */
} MissionViewOperations;

typedef struct MissionViewContext {
    int32_t uiPanelX; /* 0x006FDCA0 */
    int32_t uiPanelY; /* 0x006FDC9C */
    uint8_t windowUiRedraw; /* 0x00E38DC9 */
    int32_t dialogScrollMax; /* 0x00D3B134 */
    const void *scrollUpButtons; /* 0x005C7DF8 */
    const void *scrollDownButtons; /* 0x005C7E20 */
    MissionViewOperations operations;
    void *userData;
} MissionViewContext;

void MissionBriefingDrawScroll(MissionViewContext *context);
