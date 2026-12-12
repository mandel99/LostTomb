#ifndef PHARAOH_EDITOR_EMPIRE_OBJECT_NUDGE_H
#define PHARAOH_EDITOR_EMPIRE_OBJECT_NUDGE_H

#include <stdint.h>

typedef struct PharaohEmpireObjectPosition {
    uint8_t in_use;
    int16_t x;
    int16_t y;
    int16_t expanded_x;
    int16_t expanded_y;
} PharaohEmpireObjectPosition;

typedef struct PharaohEmpireObjectNudgeState {
    uint8_t current_window;
    uint8_t empire_tool; /* 0x00775928, PharaohEmpireEditorTool */
    uint8_t expanded_layout;
    int32_t selected_object;
    PharaohEmpireObjectPosition *objects;
    int32_t route_dragging;
} PharaohEmpireObjectNudgeState;

void pharaoh_editor_empire_nudge_object(PharaohEmpireObjectNudgeState *state,
    int32_t direction, int16_t amount);

#endif
