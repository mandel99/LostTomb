#ifndef PHARAOH_UI_LABEL_TEXT_H
#define PHARAOH_UI_LABEL_TEXT_H

#include <stdint.h>

#include "pharaoh/ui/panel_blocks.h"

/* Native label strips draw 16-pixel blocks of the panel button group: the
   large strip opens through the ten frames of 0x005F81E4 (animation values
   5..14) and then grows one block per value from 15 on; the small strip
   grows from value 20 and uses the images 40 further on. */
typedef struct PharaohLabelRenderer {
    int32_t origin_x;                    /* 0x00E38DA8 */
    int32_t origin_y;                    /* 0x00E38DA4 */
    const int32_t *animations;           /* 0x00F53F10 */
    const PharaohPanelOpeningFrame *opening_frames; /* 0x005F81E4 */
    int32_t panel_button_images;         /* 0x00F56494 */
    int32_t *draw_x;                     /* 0x00D3B5E0 */
    int32_t *draw_y;                     /* 0x00D3B5DC */
    int32_t *current_image;              /* 0x00D3B5C0 */
    void (*draw_number)(void *, int32_t, int32_t, const char *, int32_t,
        int32_t, int32_t, int32_t);      /* 0x004CCE00 */
    void (*draw_language)(void *, int32_t, int32_t, int32_t, int32_t,
        int32_t, int32_t, int32_t, int32_t); /* 0x004D62F0 */
    void (*draw_image)(void *, int32_t, int32_t, int32_t); /* 0x0053E590, receiver 0x00F55BB0 */
    void *user_data;
} PharaohLabelRenderer;

/* The opening frames of the native table 0x005F81E4. */
extern const PharaohPanelOpeningFrame pharaoh_label_opening_frames[10];

int32_t pharaoh_label_animation_click(int32_t *animations, int32_t style);
void pharaoh_text_draw_number_rect(const PharaohLabelRenderer *renderer,
    int32_t value, int32_t prefix, const char *postfix, const int16_t rect[4],
    int32_t font, int32_t color, int32_t dx, int32_t dy);
void pharaoh_text_draw_language_rect(const PharaohLabelRenderer *renderer,
    int32_t group, int32_t index, const int16_t rect[4], int32_t font,
    int32_t color, int32_t dx, int32_t dy, int32_t offset_x,
    int32_t offset_y);
/* Native animated label strip 0x00537000. */
void pharaoh_label_draw_animated(const PharaohLabelRenderer *renderer,
    int32_t id, int32_t x, int32_t y, int32_t width_blocks,
    int32_t force, int32_t type);
/* Native large animated label strip 0x00536710. */
void pharaoh_large_label_draw_animated(const PharaohLabelRenderer *renderer,
    int32_t id, int32_t x, int32_t y, int32_t width_blocks, int32_t type);

#endif
