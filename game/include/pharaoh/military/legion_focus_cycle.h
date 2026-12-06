#ifndef PHARAOH_MILITARY_LEGION_FOCUS_CYCLE_H
#define PHARAOH_MILITARY_LEGION_FOCUS_CYCLE_H

#include <stdint.h>

#include "pharaoh/military/legion_orders.h"
#include "pharaoh/building/kingdom_access.h"
#include "pharaoh/runtime/city_view.h"

typedef struct PharaohLegionFocusCycleContext {
    const uint8_t *current_window;            /* 0x00E38DDA */
    int32_t *focused_legion;                  /* 0x00578C6C */
    const PharaohNativeLegionRecord *legions; /* 0x00BCB9C8, stride 0x90 */
    const int32_t *grid_start;                /* 0x00BCA2D8 */
    PharaohCityViewContext *view;             /* 0x00430CD0 */
    int32_t *focus_x;                         /* 0x00D3B4E4, written by 004304C0 */
    int32_t *focus_y;                         /* 0x00D3B4E0 */
    uint8_t *redraw_requested;                /* 0x00E38DCA */
} PharaohLegionFocusCycleContext;

/* Complete typed C translation of Pharaoh.exe 0x00416A20: in the city window,
   advance through legions 1..6 and centre the view on the first available
   one (in use, BYTE +0x69 clear, BYTE +0x42 set). */
void pharaoh_legion_focus_next(PharaohLegionFocusCycleContext *c);

#endif
