#ifndef PHARAOH_OBJECTIVE_PANEL_LIVE_H
#define PHARAOH_OBJECTIVE_PANEL_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
/* Foreground of the burial provisions dialog (window 0x4C): the chosen amount
   and the focus of its buttons; the background is 0x00537940. */
typedef struct MonumentsOverseerBurialGoodsForeground {
    const PharaohWindowGlobals *window;
    const int32_t *resource;        /* 0x00EA41EC: player +0x297C */
    const int32_t *amount;          /* 0x00EA41F4: player +0x2984 */
    const int32_t *secondary_focus; /* 0x007056B0 */
    const char *suffix;
    const PharaohWindowDrawOperations *draw;
} MonumentsOverseerBurialGoodsForeground;
/* 0x00537A50. Goods counted one by one show the amount, the others loads of 100. */
void MonumentsOverseerBurialGoodsDrawForeground(const MonumentsOverseerBurialGoodsForeground *c);
#endif
