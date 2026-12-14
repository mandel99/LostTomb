#pragma once
#include "ui/PanelFrame.h"
#include "ui/BuildingInfoDrawLive.h"
#include "ui/UiTextLayout.h"
#include "ui/LabelText.h"
#include "ui/MainMenu.h"
#include "commerce/EmpireQueries.h"
#include "rendering/ImageDraw.h"
_Static_assert(sizeof(EmpireCityRecord)==106,"city stride");
_Static_assert(offsetof(EmpireCityRecord,isSeaTrade)==0x58,"route kind offset");
typedef struct LiveMenuRect {
    union { MenuRect bounds; int16_t rect[4]; };
    uint8_t reserved[20];
} LiveMenuRect;
_Static_assert(sizeof(LiveMenuRect)==28,"native button stride");
typedef struct LiveMenuPanels {
    const int32_t *originX,*originY; /* 0x00E38DA8, 0x00E38DA4 */
    const int32_t *normalFont,*titleFont; /* 0x00F56F8C, 0x00F56FB4 */
    const BitmapFont *normalFontView,*titleFontView;
    const PanelFrameNativeContext *frame;
    const UiTextLayoutContext *text;
    const InfoLayoutDrawContext *layout;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
} LiveMenuPanels;
typedef struct LiveMenuList {
    LiveMenuPanels ui;
    const int32_t *displayMode; /* 0x00E38E68 */
    const int32_t *focused,*selected; /* 0x007056C8, 0x006059FC */
    const int32_t *focusedFont,*selectedFont; /* 0x00F56FAC, 0x00F56FA4 */
    const LiveMenuRect *buttons; /* 0x005C4358, 43 records */
    const LabelRenderer *labels;
    const MenuRenderer *menu;
} LiveMenuList;
void UiMenuListDraw(const LiveMenuList *c); /* 0x00520D00 */
void UiTradeRoutePanelDraw(const LiveMenuPanels *c,const EmpireCityRecord *cities,const int32_t *cityIndex); /* 0x00525B90; cities 0x0077DE00, index 0x00784F18 */
