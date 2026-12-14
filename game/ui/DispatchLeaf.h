#pragma once
#include <stdint.h>
#include <stddef.h>

#include <stdint.h>
typedef struct WindowModeDispatch {
    const int32_t *mode; /* 0x00D3B180 */
    void (*modeZero)(void); /* 0x004C5E60 */
    void (*modeNonzero)(void); /* 0x004C6C70 */
} WindowModeDispatch;

/* 0x004C5CC0 */
void WindowDispatchMode(const WindowModeDispatch *c);
