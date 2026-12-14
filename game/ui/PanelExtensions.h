#pragma once
#include "ui/BuildingInfoDrawLive.h"
#include "ui/CityPendingActions.h"
#include "ui/MainMenu.h"
#include "commerce/EmpireQueries.h"
#include "scenario/PlayerRecord.h"

typedef struct PanelExtensions {
    const InfoLayoutDrawContext *layout;
    const UiTextLayoutContext *text;
    const PanelFrameNativeContext *panel;
    const BitmapTextCenteredNativeContext *numberDraw;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
    const CityBuildPopupDrawContext *popup;
    const MenuRenderer *menu;
    ImageDrawContext *image;
    const BitmapFont *(*resolveFont)(void *, int32_t);
    void *fontContext;
    const int32_t *originX; /* 0x00E38DA8 */
    const int32_t *originY; /* 0x00E38DA4 */
    const int32_t *panelX; /* 0x00F53F0C */
    const int32_t *panelY; /* 0x00F53F08 */
    const int32_t *focused; /* 0x007056C8 */
    const int32_t *fontNormal; /* 0x00F56F8C */
    const int32_t *fontAlt; /* 0x00F56F94 */
    const int32_t *fontWhite; /* 0x00F56F9C */
    const int32_t *fontSelected; /* 0x00F56FA4 */
    const int32_t *fontTitle; /* 0x00F56FB4 */
    const int32_t *iconBase; /* 0x00F571FC */
    int32_t *textWidth; /* 0x00E20778, shared with text drawing */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    const char *amountSuffix; /* 0x007027D4 */
    const char *numberSuffix; /* 0x0057C048 */
    const char *rateSuffix; /* 0x005E03EC */
    const char *moneySuffix; /* 0x005F89CC */
    char *numberScratch; /* shared 256-byte formatter buffer */
    const int32_t *rateValues; /* 0x005D0320, 11 DWORDs */
    const int32_t *popupRight, *popupLeft, *popupSide; /* 0x00F53F64, 0x00F53F60, 0x00F53F78 */
    const int32_t *popupY, *submenu, *submenuRow, *submenuCount, *submenuFocus; /* 0x007056E8, 0x007056DC, 0x007056D0, 0x007056D8, 0x007056C4 */
    const int32_t *popupLabels, *submenuLabels; /* 0x005CF734, 0x005CF75C */
    const int32_t *submenuArrow; /* 0x00F5690C */
    const int32_t *tradeResources; /* 0x00705650, 16 entries */
    const int32_t *tradeObject; /* 0x0077591C */
    const EmpireObjectRecord *empireObjects; /* 0x0077F748 */
    const int16_t *scenarioValue; /* 0x007848D8 */
    const int32_t *editorValues[3]; /* 0x00D38360, 0x00D38364, 0x00D38368 */
    const uint8_t *editorRects; /* 0x005C5E20, 3 records stride 1C */
} PanelExtensions;
void UiFinanceAmountButtons(const PanelExtensions *); /* 005253C0 */
void UiFinanceAmountPanel(const PanelExtensions *); /* 005250F0 */
void UiFinanceRatesPanel(const PanelExtensions *); /* 00524E20 */
void UiFinanceValuePanel(const PanelExtensions *); /* 005255A0 */
void UiFinanceGiftButtons(const PanelExtensions *); /* 00525720 */
void UiBuildMenuLabels(const PanelExtensions *); /* 005208F0 */
void UiEmpireTradeResourcePanel(const PanelExtensions *); /* 00534320 */
void UiEditorSignedValuePanel(const PanelExtensions *); /* 005305E0 */
void UiEditorThreeValuesPanel(const PanelExtensions *); /* 00530780 */
