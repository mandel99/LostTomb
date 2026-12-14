#pragma once

#include "ui/BuildingInfoLive.h"
#include "ui/ButtonBorder.h"
#include "ui/UiTextLayout.h"
#include "city/Labor.h"

typedef struct InfoLayoutDrawContext {
    const UiLayoutContext *layout;
    const uint8_t *windowId; /* 0x00E38DDA */
    const int32_t *windowSevenLayoutBase; /* 0x00605A44 */
    LayoutHighlightState *highlight;
    const ButtonBorderContext *border;
    const PanelFrameNativeContext *innerPanel;
    const PanelFrameNativeContext *outerPanel;
} InfoLayoutDrawContext;

/* Complete4D63D0/4D65B0. layout/highlight must share the actual initialized
 * catalogue and edit/marked cells used by the existing UI text/layout owners.
 * Inner imageBase is F56844; outer imageBase is F5683C. */
void InfoLayoutDrawBorder(const InfoLayoutDrawContext *,
    int32_t style,int32_t x,int32_t y,int32_t width,int32_t height,
    int32_t flags,int32_t originX,int32_t originY);
void InfoLayoutDrawInnerPanel(const InfoLayoutDrawContext *,
    int32_t x,int32_t y,int32_t widthBlocks,int32_t heightBlocks,
    int32_t originX,int32_t originY);

typedef struct InfoSquareDrawContext {
    ImageDrawContext *drawing;
    uint32_t *currentImage; /* 0x00D3B5C0 */
    int32_t *drawX,*drawY; /* 0x00D3B5E0/D3B5DC */
    uint8_t *uiRedraw; /* 0x00E38DC8 */
} InfoSquareDrawContext;
/* Complete4256A0. The saved square records retain their24-byte native layout. */
void InfoSquareButtonsDraw(const InfoSquareDrawContext *,
    int32_t x,int32_t y,const SquareButtonRecord *,int32_t count);

/* Complete40D1B0. logical leftDown is nativeE38E00; cursor coordinates are
 * E38E34/E38E30. The selected building and order scroll remain in actual pools. */
int32_t InfoStorageScrollbar(BuildingInfoLiveContext *,
    uint8_t leftDown,int32_t cursorX,int32_t cursorY);

/* Complete4D6160. The wrapped context is a template borrowing the shared
 * selection/text/glyph/buffer state. Its font view is replaced locally with
 * font, matching the supplied native fontId; no renderer state is copied. */
void InfoUiDrawMultiline(const InfoLayoutDrawContext *,
    const BitmapTextCatalogWrappedNativeContext *,const BitmapFont *,
    int32_t group,int32_t entry,int32_t x,int32_t y,int32_t width,
    int32_t fontId,uint16_t color,int32_t originX,int32_t originY);
/* Complete4CCC30. suffix borrows the actual7027D4 number-suffix bytes. */
void InfoTextDrawAmount(const UiTextLayoutContext *,
    const BitmapFont *,const char *suffix,int32_t group,int32_t entry,
    int32_t value,int32_t x,int32_t y,int32_t fontId,uint16_t color);

typedef struct StorageInfoDrawContext {
    BuildingInfoLiveContext *ui;
    const InfoLayoutDrawContext *layout;
    const UiTextLayoutContext *text;
    const BitmapTextCatalogWrappedNativeContext *wrapped;
    const BitmapFont *fontBlack,*fontGreen,*fontRed,*fontWhite,*fontTitle;
    const BuildingModelRecord *models; /* 0x00705EA4, stride 40 */
    const LaborCategory *labor; /* selected player's 0x00EA439C, stride 20 */
    const int32_t *cityPopulation; /* selected player's 0x00EA1894 */
    const int32_t *kingdomSuppliesGrain; /* DWORD 0x00784BBC */
    const int32_t *contextIcons; /* 0x00F5684C */
    const char *numberSuffix; /* 0x007027D4 */
    const char *employeeSuffix; /* 0x0057C048 */
} StorageInfoDrawContext;

/* Whole normal500A40/5014A0/501FD0 and their real188-instruction4FC5C0 child.
 * ui.textWidth aliases text.drawing.cursorX(E20778). Each font asset view
 * matches the corresponding live ui font ID. No partial panel callbacks. */
void InfoDrawBazaar(const StorageInfoDrawContext *);
void InfoDrawGranary(const StorageInfoDrawContext *);
void InfoDrawStorageYard(const StorageInfoDrawContext *);
void InfoDrawEmployment(const StorageInfoDrawContext *,int32_t y);
