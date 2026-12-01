#ifndef PHARAOH_OBJECTIVE_PANEL_LIVE_H
#define PHARAOH_OBJECTIVE_PANEL_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
typedef struct PharaohObjectivePanelContext {
    const PharaohWindowGlobals *window;
    const int32_t *goal_type,*goal_value,*secondary_focus;
    const char *suffix;
    const PharaohWindowDrawOperations *draw;
} PharaohObjectivePanelContext;
void pharaoh_objective_panel_draw_live(const PharaohObjectivePanelContext *c);
#endif
