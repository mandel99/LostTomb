#ifndef PHARAOH_UI_DISPATCH_LEAF_H
#define PHARAOH_UI_DISPATCH_LEAF_H
#include <stdint.h>
#include <stddef.h>

#include <stdint.h>
typedef struct PharaohWindowModeDispatch {
    const int32_t *mode; /* 0x00D3B180 */
    void (*mode_zero)(void); /* 0x004C5E60 */
    void (*mode_nonzero)(void); /* 0x004C6C70 */
} PharaohWindowModeDispatch;

/* 0x004C5CC0 */
void pharaoh_window_dispatch_mode(const PharaohWindowModeDispatch *c);
#endif
