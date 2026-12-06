#ifndef PHARAOH_MONUMENTS_BURIAL_GOODS_H
#define PHARAOH_MONUMENTS_BURIAL_GOODS_H

#include <stdint.h>

/* Burial provisions dialog (window 0x4C) of the monuments overseer. reference
   calls these goods MonumentsOverseerBurialGoods. */
enum {
    BURIAL_GOODS_KIND_COUNT = 36,
    /* Player record offsets (EA1870 + player * 0x49D8). */
    BURIAL_GOODS_PLAYER_RESOURCE = 0x297c,  /* EA41EC: resource of the open dialog */
    BURIAL_GOODS_PLAYER_DELIVERED = 0x2980, /* EA41F0: delivered when it opened */
    BURIAL_GOODS_PLAYER_AMOUNT = 0x2984,    /* EA41F4: amount chosen to send */
    BURIAL_GOODS_PLAYER_STORED = 0x48f0,    /* EA6160: stored per resource, 100 per load */
    /* Popups of the opener (0x004264D0 with the callback 0x0051F780). */
    BURIAL_GOODS_POPUP_NOT_ENOUGH = 0x1e,
    BURIAL_GOODS_POPUP_ALL_DELIVERED = 0x20
};

typedef struct MonumentsOverseerBurialGoodsContext {
    uint8_t *player;              /* EA1870 + current * 0x49D8 */
    const int32_t *required;      /* 0x00784DE8, 36 resources */
    int32_t *delivered;           /* 0x00784E78, 36 resources */
    uint8_t *current_window;      /* 0x00E38DDA */
    uint8_t *redraw_requested;    /* 0x00E38DCA */
    const uint8_t *left_pressed;  /* 0x00E38E03 */
    int32_t button_parameter;     /* 0x00D3B198 */
    void *user_data;
    void (*popup_open)(void *user_data, uint32_t key, uint32_t mode); /* 0x004264D0 */
} MonumentsOverseerBurialGoodsContext;

/* 0x0040CD30: the resource of the n-th required provision (1-based), else 0. */
int32_t MonumentsOverseerBurialGoodsResourceAt(const int32_t *required, int32_t n);
/* 0x0040AE00: show window 0x4C. */
void MonumentsOverseerBurialGoodsShow(uint8_t *current_window, uint8_t *redraw_requested);
/* 0x0040CD70: open the dialog for provision row button_parameter. */
void MonumentsOverseerBurialGoodsOpen(const MonumentsOverseerBurialGoodsContext *c);
/* 0x0040B380: back to the monuments page, restoring the delivered amount. */
void MonumentsOverseerBurialGoodsBack(const MonumentsOverseerBurialGoodsContext *c);
/* 0x0040B3B0: choose all that is still needed, at most the stored loads. */
void MonumentsOverseerBurialGoodsSelectAll(const MonumentsOverseerBurialGoodsContext *c);
/* 0x0040B420 and 0x0040B4B0: the amount arrows. */
void MonumentsOverseerBurialGoodsIncrease(const MonumentsOverseerBurialGoodsContext *c);
void MonumentsOverseerBurialGoodsDecrease(const MonumentsOverseerBurialGoodsContext *c);

#endif
