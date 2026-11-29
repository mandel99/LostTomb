#ifndef PHARAOH_UI_MESSAGE_LIST_DRAW_H
#define PHARAOH_UI_MESSAGE_LIST_DRAW_H

#include <stdint.h>

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct PharaohMessageListOperations {
    void *user_data;
    void (*city)(void *);                                              /* 0x004DDDC0 */
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536820 */
    void (*inner_panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536A30 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);               /* 0x004CCB30 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font_id, uint16_t color);                              /* 0x004CCBB0 */
    void (*wrapped)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color);               /* 0x004CCFD0 */
} PharaohMessageListOperations;

/* Message list window layout globals 0x00E950F4..0x00E95110. */
typedef struct PharaohMessageListLayout {
    int32_t inner_height_blocks;   /* 0x00E950F4 */
    int32_t inner_width_blocks;    /* 0x00E950F8 */
    int32_t inner_y;               /* 0x00E950FC */
    int32_t inner_x;               /* 0x00E95100 */
    int32_t height_blocks;         /* 0x00E95104 */
    int32_t width_blocks;          /* 0x00E95108 */
    int32_t y;                     /* 0x00E9510C */
    int32_t x;                     /* 0x00E95110 */
} PharaohMessageListLayout;

typedef struct PharaohMessageListState {
    PharaohMessageListLayout *layout;
    const int32_t *origin_x, *origin_y;              /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *message_count;                    /* 0x00E951EC */
    const int32_t *font_title, *font_normal, *font_empty; /* 0x00F56FB4/F8C/F94 */
} PharaohMessageListState;

/* Complete typed C translation of Pharaoh.exe 0x004E1870. */
void pharaoh_message_list_draw_background(const PharaohMessageListState *s,
    const PharaohMessageListOperations *o);

#endif
