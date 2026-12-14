#include "ui/MissionViews.h"

/* Complete typed rendering translation of Pharaoh.exe 0x00418F70,
 * migrated from the prior LostTomb C owner. */
void MissionBriefingDrawScroll(MissionViewContext *context)
{
    context->windowUiRedraw = 1;
    if (context->dialogScrollMax == 0) return;
    context->operations.drawImageButtons(context->userData,
        context->uiPanelX + 554, context->uiPanelY + 168,
        context->scrollUpButtons, 1);
    context->operations.drawImageButtons(context->userData,
        context->uiPanelX + 554, context->uiPanelY + 382,
        context->scrollDownButtons, 1);
    context->operations.drawScrollbarDot(context->userData);
}

