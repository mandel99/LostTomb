#ifndef PHARAOH_UI_VIEW_INVALIDATION_H
#define PHARAOH_UI_VIEW_INVALIDATION_H

#include <stdint.h>

enum {
    PHARAOH_REDRAW_NONE = 0,
    PHARAOH_REDRAW_ALL = 1
};

/* The native tests the DWORD flag and stores the redraw BYTE. */
typedef struct PharaohViewState {
    int32_t layout_edit_active; /* 0x00E94D98 */
    uint8_t redraw_request;     /* 0x00E38DCA */
} PharaohViewState;

/* Complete typed translation of Pharaoh.exe 0x004D6070. */
void pharaoh_view_invalidate_if_editing(PharaohViewState *state);

#endif
