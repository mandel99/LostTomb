#pragma once
#include "ui/UnitPanelLive.h"
typedef struct HelpPanelLive {
    const int32_t *buttonParameter; /* 0x00D3B198 */
    const int32_t *panelX,*panelY; /* 0x00F53F0C, 0x00F53F08 */
    const int32_t *originX,*originY; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *fontId; /* 0x00F56F8C */
    const BitmapFont *font;
    const UnitPanelLiveContext *unitPanel;
    const PanelFrameNativeContext *frame;
    const InfoLayoutDrawContext *layout;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
    const UiTextLayoutContext *text;
} HelpPanelLive;
void HelpPanelDrawLive(const HelpPanelLive *); /* 0x00538850 */
