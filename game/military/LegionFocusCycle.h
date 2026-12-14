#pragma once

#include <stdint.h>

#include "military/LegionOrders.h"
#include "building/KingdomAccess.h"
#include "runtime/CityView.h"
#include "military/FormationRecord.h"

typedef struct LegionFocusCycleContext {
    const uint8_t *currentWindow;            /* 0x00E38DDA */
    int32_t *focusedLegion;                  /* 0x00578C6C */
    const FormationRecord *legions; /* 0x00BCB9C8, stride 0x90 */
    const int32_t *gridStart;                /* 0x00BCA2D8 */
    CityViewContext *view;             /* 0x00430CD0 */
    int32_t *focusX;                         /* 0x00D3B4E4, written by 004304C0 */
    int32_t *focusY;                         /* 0x00D3B4E0 */
    uint8_t *redrawRequested;                /* 0x00E38DCA */
} LegionFocusCycleContext;

/* Complete typed C translation of Pharaoh.exe 0x00416A20: in the city window,
   advance through legions 1..6 and centre the view on the first available
   one (in use, BYTE +0x69 clear, BYTE +0x42 set). */
void LegionFocusNext(LegionFocusCycleContext *c);
