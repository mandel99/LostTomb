#include "ui/MessageDialogLive.h"

void MessageDialogCloseLive(
    const MessageDialogLiveCloseContext *c)
{
    if(*c->showVideo!=0)
        SmackerWindowVideoStop(c->video,c->videoStop);
    const uint8_t previous=*c->previousWindow;
    *c->showVideo=0;
    *c->currentWindow=previous;
    *c->messageCategory=0;
    *c->redraw=1;
}
