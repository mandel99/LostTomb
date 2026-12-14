#pragma once

#include <stdint.h>

typedef struct EmpireObjectPosition {
    uint8_t inUse;
    int16_t x;
    int16_t y;
    int16_t expandedX;
    int16_t expandedY;
} EmpireObjectPosition;

typedef struct EmpireObjectNudgeState {
    uint8_t currentWindow;
    uint8_t empireTool; /* 0x00775928, EmpireEditorToolContext */
    uint8_t expandedLayout;
    int32_t selectedObject;
    EmpireObjectPosition *objects;
    int32_t routeDragging;
} EmpireObjectNudgeState;

void EditorEmpireNudgeObject(EmpireObjectNudgeState *state,
    int32_t direction, int16_t amount);
