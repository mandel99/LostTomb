#ifndef PHARAOH_UI_FULLSCREEN_IMAGES_H
#define PHARAOH_UI_FULLSCREEN_IMAGES_H

#include <stdint.h>

typedef struct PharaohFullscreenImageOperations {
    void *user_data;
    void (*clear)(void *);                                   /* 0x004CF1C0 */
    void (*image)(void *, int32_t image, int32_t x, int32_t y); /* 0x0053E590 */
} PharaohFullscreenImageOperations;

typedef struct PharaohFullscreenImageState {
    const int32_t *origin_x, *origin_y;       /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *image_e4, *image_dc, *image_d4; /* 0x00F55BE4/0x00F55BDC/0x00F55BD4 */
} PharaohFullscreenImageState;

/* Complete typed C translations of Pharaoh.exe entries: clear the screen and
   draw one full-screen image at the UI origin. */
void pharaoh_fullscreen_image_e4_draw(const PharaohFullscreenImageState *s,
    const PharaohFullscreenImageOperations *o);   /* 0x00417E80 */
void pharaoh_fullscreen_image_dc_draw(const PharaohFullscreenImageState *s,
    const PharaohFullscreenImageOperations *o);   /* 0x00417EB0 */
void pharaoh_fullscreen_image_d4_draw(const PharaohFullscreenImageState *s,
    const PharaohFullscreenImageOperations *o);   /* 0x00417EE0 */

#endif
