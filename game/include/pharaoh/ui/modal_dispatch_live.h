#ifndef PHARAOH_MODAL_DISPATCH_LIVE_H
#define PHARAOH_MODAL_DISPATCH_LIVE_H
#include "pharaoh/runtime/mouse_update.h"
#include "pharaoh/runtime/screen_background_dispatch.h"
#include "pharaoh/runtime/graphics_refresh.h"
#include "pharaoh/runtime/input_transient_reset.h"
#include "pharaoh/runtime/cursor_selection.h"
typedef struct PharaohModalDispatchContext {
    PharaohMouseUpdateState *mouse;
    const PharaohMouseUpdateOperations *mouse_ops;
    PharaohSoundEffectRequestState *sound;
    const PharaohSoundEffectRequestOperations *sound_ops;
    const PharaohScreenBackgroundDispatchContext *background;
    PharaohGraphicsRefreshState *graphics;
    const PharaohGraphicsRefreshOperations *graphics_ops;
    PharaohInputTransientResetState *input;
    PharaohApplicationWindowState *window;
    const PharaohCursorSelectionOperations *cursor_ops;
    uint32_t (*dialog)(uint32_t, uint32_t, uint32_t); /* 0x00538940 */
    void (*dispatch_input)(void); /* 0x004D8310 */
} PharaohModalDispatchContext;
uint32_t pharaoh_ui_modal_dispatch(const PharaohModalDispatchContext *,uint32_t,uint32_t,uint32_t); /* 0x00538C80 */
#endif
