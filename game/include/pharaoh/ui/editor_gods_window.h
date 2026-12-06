#ifndef PHARAOH_UI_EDITOR_GODS_WINDOW_H
#define PHARAOH_UI_EDITOR_GODS_WINDOW_H

#include <stdint.h>

/* Native 28-byte generic button record (0x005C6CD8 and 0x005C6DF0 rows). */
typedef struct PharaohEditorGodsButton {
    uint8_t bytes[0x1c];
} PharaohEditorGodsButton;

/* Bind these to the canonical drawing owners named in the comments. */
typedef struct PharaohEditorGodsOperations {
    void *user_data;
    void (*panel)(void *, int32_t x, int32_t y, int32_t width_blocks,
        int32_t height_blocks);                                        /* 0x00536820 */
    void (*text)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t font_id, uint16_t color, int32_t origin_x, int32_t origin_y); /* 0x004D62F0 */
    void (*centered)(void *, int32_t group, int32_t entry, int32_t x, int32_t y,
        int32_t width, int32_t font_id, uint16_t color, int32_t origin_x,
        int32_t origin_y);                                             /* 0x004D6250 */
    void (*border)(void *, int32_t style, const PharaohEditorGodsButton *button,
        int32_t selected, int32_t dx, int32_t dy);                     /* 0x004CD1A0 */
    void (*button_text)(void *, int32_t group, int32_t entry,
        const PharaohEditorGodsButton *button, int32_t font_id, uint16_t color,
        int32_t padding_x, int32_t padding_y, int32_t origin_x, int32_t origin_y); /* 0x004D6380 */
} PharaohEditorGodsOperations;

typedef struct PharaohEditorGodsState {
    const int32_t *origin_x, *origin_y;                 /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *focus;                               /* 0x007056C8 */
    const int32_t *font_title, *font_normal, *font_label; /* 0x00F56FB4/F8C/F9C */
    const int16_t *gods_enabled;                        /* 0x007848E2, 5 WORDs */
    const int16_t *gods_known;                          /* 0x00784DB0, 5 WORDs */
    const PharaohEditorGodsButton *enabled_buttons;     /* 0x005C6CD8 */
    const PharaohEditorGodsButton *known_buttons;       /* 0x005C6DF0 */
} PharaohEditorGodsState;

/* Complete typed C translation of Pharaoh.exe 0x00537260. */
void pharaoh_editor_gods_window_draw(const PharaohEditorGodsState *s,
    const PharaohEditorGodsOperations *o);

#endif
