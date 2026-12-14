#pragma once

#include <stdint.h>

typedef struct FullscreenImageOperations {
    void *userData;
    void (*clear)(void *);                                   /* 0x004CF1C0 */
    void (*image)(void *, int32_t image, int32_t x, int32_t y); /* 0x0053E590 */
} FullscreenImageOperations;

typedef struct FullscreenImageState {
    const int32_t *originX, *originY;       /* 0x00E38DA8/0x00E38DA4 */
    const int32_t *firstEndPicture, *secondEndPicture, *thirdEndPicture; /* 0x00F55BE4/0x00F55BDC/0x00F55BD4 */
} FullscreenImageState;

/* Complete typed C translations of Pharaoh.exe entries: clear the screen and
   draw one full-screen image at the UI origin. */
void FirstEndPictureDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o);   /* 0x00417E80 */
void SecondEndPictureDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o);   /* 0x00417EB0 */
void ThirdEndPictureDraw(const FullscreenImageState *s,
    const FullscreenImageOperations *o);   /* 0x00417EE0 */
