#pragma once
#include "ui/WindowDrawOperations.h"
/* Background of the burial provisions dialog (window 0x4C): the panel with
   the open provision's image, title and the inner panel of the amount. */
typedef struct MonumentsOverseerBurialGoodsBackgroundContext {
    const WindowGlobals *window;
    const int32_t *resource;            /* 0x00EA41EC: player +0x297C */
    const int32_t *resourceImageBase; /* 0x00F571FC */
    const WindowDrawOperations *draw;
} MonumentsOverseerBurialGoodsBackgroundContext;
/* 0x00537940. */
void MonumentsOverseerBurialGoodsDrawBackground(const MonumentsOverseerBurialGoodsBackgroundContext *c);
/* Foreground of the burial provisions dialog (window 0x4C): the chosen amount
   and the focus of its buttons. */
typedef struct MonumentsOverseerBurialGoodsForegroundContext {
    const WindowGlobals *window;
    const int32_t *resource;        /* 0x00EA41EC: player +0x297C */
    const int32_t *amount;          /* 0x00EA41F4: player +0x2984 */
    const int32_t *secondaryFocus; /* 0x007056B0 */
    const char *suffix;
    const WindowDrawOperations *draw;
} MonumentsOverseerBurialGoodsForegroundContext;
/* 0x00537A50. Goods counted one by one show the amount, the others loads of 100. */
void MonumentsOverseerBurialGoodsDrawForeground(const MonumentsOverseerBurialGoodsForegroundContext *c);
