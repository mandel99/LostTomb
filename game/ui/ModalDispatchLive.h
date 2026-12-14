#pragma once
#include "runtime/MouseUpdate.h"
#include "runtime/ScreenBackgroundDispatch.h"
#include "runtime/GraphicsRefresh.h"
#include "runtime/InputTransientReset.h"
#include "runtime/CursorSelection.h"
typedef struct ModalDispatchContext {
    MouseUpdateState *mouse;
    const MouseUpdateOperations *mouseOps;
    SoundEffectRequestState *sound;
    const SoundEffectRequestOperations *soundOps;
    const ScreenBackgroundDispatchContext *background;
    GraphicsRefreshState *graphics;
    const GraphicsRefreshOperations *graphicsOps;
    InputTransientResetState *input;
    ApplicationWindowState *window;
    const CursorSelectionOperations *cursorOps;
    uint32_t (*dialog)(uint32_t, uint32_t, uint32_t); /* 0x00538940 */
    void (*dispatchInput)(void); /* 0x004D8310 */
} ModalDispatchContext;
uint32_t UiModalDispatch(const ModalDispatchContext *,uint32_t,uint32_t,uint32_t); /* 0x00538C80 */
