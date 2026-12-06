#ifndef PHARAOH_UI_FESTIVAL_WINDOW_H
#define PHARAOH_UI_FESTIVAL_WINDOW_H

#include <stdint.h>

/* Player record fields read by the festival window (0x00EA1870, stride 0x49D8). */
typedef struct PharaohFestivalPlayer {
    uint8_t reserved_0000[0x0c];
    int32_t treasury;
    uint8_t reserved_0010[0x44f0 - 0x10];
    int32_t selected_god;
    int32_t festival_size;
    uint8_t reserved_44f8[0x0c];
    int32_t small_cost, large_cost, grand_cost;
    int32_t grand_extra_amount;
    int32_t grand_unavailable;
    uint8_t reserved_4518[0x49d8 - 0x4518];
} PharaohFestivalPlayer;

/* Bind these to the canonical drawing owners named in the comments. The text
   draws update *text_width (0x00E20778) as the native ones do. */
typedef struct PharaohFestivalWindowOperations {
    void *user_data;
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536820 */
    void (*image)(void *, int32_t image, int32_t x, int32_t y);         /* 0x0053E590 */
    void (*grey_rect)(void *, int32_t x, int32_t y, int32_t width, int32_t height,
        uint32_t shift);                                               /* 0x004CF090 */
    void (*border)(void *, int32_t style, int32_t x, int32_t y, int32_t width,
        int32_t height, int32_t flags, int32_t origin_x, int32_t origin_y); /* 0x004D63D0 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                             /* 0x004D6250 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font_id, uint16_t color, int32_t origin_x, int32_t origin_y); /* 0x004D62F0 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value, int32_t x,
        int32_t y, int32_t font_id, uint16_t color);                   /* 0x004CCC30 */
} PharaohFestivalWindowOperations;

typedef struct PharaohFestivalWindowState {
    PharaohFestivalPlayer *players;
    const uint32_t *current_player;          /* 0x00EAAC28 */
    const int16_t *gods_enabled;             /* 0x007848E2, 5 WORDs */
    const int32_t *god_image_base;           /* 0x00F55C5C */
    const int32_t *coin_image_base;          /* 0x00F571FC */
    const int32_t *origin_x, *origin_y;      /* 0x00EADD90/0x00EADD8C */
    const int32_t *focus;                    /* 0x007056C8 */
    const int32_t *font_title, *font_normal; /* 0x00F56FB4/0x00F56F8C */
    int32_t *text_width;                     /* 0x00E20778 */
} PharaohFestivalWindowState;

/* Complete typed C translations of Pharaoh.exe entries. */
void pharaoh_festival_window_draw_background(const PharaohFestivalWindowState *s,
    const PharaohFestivalWindowOperations *o);                         /* 0x00516080 */
void pharaoh_festival_window_draw_foreground(const PharaohFestivalWindowState *s,
    const PharaohFestivalWindowOperations *o);                         /* 0x00516210 */

#endif
