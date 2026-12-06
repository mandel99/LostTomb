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

/* The send button 0x0040B1F0. The four royal tomb progress methods take the
   building and an optional statistics block; the native receivers are the tomb
   objects 0x006F9320, 0x006F5648, 0x006DE9E0 and 0x006E9188. */
struct PharaohBuildingTypeRecord;
typedef struct MonumentsOverseerBurialGoodsSendContext {
    MonumentsOverseerBurialGoodsContext dialog;
    int32_t player_id;                          /* 0x00EAAC28 */
    struct PharaohBuildingTypeRecord *buildings; /* 0x007999D8, stride 0x108 */
    const int32_t *building_count;              /* 0x0078D790 */
    void *user_data;
    int32_t (*withdraw)(void *user_data, int32_t player, int32_t resource,
        int32_t amount);                                              /* 0x0045B4D0 */
    uint8_t (*resources_complete)(void *user_data);                   /* 0x004EA930 */
    int32_t (*small_tomb_progress)(void *user_data, int32_t building,
        int32_t *statistics);                                         /* 0x00545740 */
    int32_t (*medium_tomb_progress)(void *user_data, int32_t building,
        int32_t *statistics);                                         /* 0x00558BE0 */
    int32_t (*large_tomb_progress)(void *user_data, int32_t building,
        int32_t *statistics);                                         /* 0x00555E80 */
    int32_t (*grand_tomb_progress)(void *user_data, int32_t building,
        int32_t *statistics);                                         /* 0x0054F470 */
    void (*tomb_update_map)(void *user_data, int32_t building);       /* 0x005468D0 */
    void (*map_refresh)(void *user_data);                             /* 0x004DEA50 */
} MonumentsOverseerBurialGoodsSendContext;

/* 0x0040B1F0: send the chosen amount; once every provision is delivered, mark
   finished royal tombs complete and redraw their map images. */
void MonumentsOverseerBurialGoodsConsumeGoods(const MonumentsOverseerBurialGoodsSendContext *c);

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
