#pragma once
#include "runtime/SmackerWindowVideoStart.h"

typedef struct MessageDialogLiveCloseContext {
    int32_t *showVideo; /*0x00D3B180*/
    const uint8_t *previousWindow; /*0x00D3B17C*/
    uint8_t *currentWindow; /*0x00E38DDA*/
    int32_t *messageCategory; /*0x00D3A6E8*/
    uint8_t *redraw; /*0x00E38DCA*/
    SmackerWindowVideoState *video;
    const SmackerWindowVideoStopOperations *videoStop;
} MessageDialogLiveCloseContext;

/* Complete004C7F30. Borrow the actual dialog/window fields and active video
   state/operations. Reload previousWindow after the actual00539170 C child. */
void MessageDialogCloseLive(
    const MessageDialogLiveCloseContext *);
