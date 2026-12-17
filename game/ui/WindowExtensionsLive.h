#pragma once
#include "ui/PanelExtensions.h"
#include "ui/ImageButtonInput.h"
#include "ui/EmpireWindowDraw.h"
#include "commerce/ResourceSupply.h"
#include "rendering/Primitives.h"
#include "runtime/TextInputState.h"
typedef struct SidebarTooltipsLiveState {
    const int32_t *rows; /* 0x00EADD84 */
    const int32_t *x; /* 0x00EADD90 */
    const int32_t *y; /* 0x00EADD8C */
    const int32_t *available; /* 0x00EADCE8,15 DWORDs */
    const uint8_t *enabled; /* 0x006FDC88: native reads 0x006FDC60[40+i] */
    ImageButtonRecord *const *buttons; /* 0x005F78F0 */
    /* Native trailing trigger immediately after each single-record list. */
    const int16_t *(*trailingTrigger)(const ImageButtonRecord *);
    uint8_t *active; /* 0x00E38DC9 */
    uint8_t *hover; /* 0x00E38DC8 */
    const int32_t *cursorX,*cursorY;
    ButtonHitState *hit;
    ImageButtonInputState *input;
} SidebarTooltipsLiveState;
void SidebarTooltipsLive(const SidebarTooltipsLiveState *); /* 00515C60 */
typedef struct WindowExtensionsLive {
    const PanelExtensions *panel;
    GraphicsPrimitives *graphics;
    const ResourceAvailabilityContext *availability;
    const int32_t *animation; /* 0x00F53F48 */
    int32_t *panelX; /* 0x00F53F0C */
    int32_t *panelY; /* 0x00F53F08 */
    int32_t *panelWidth; /* 0x00F53F04 */
    int32_t *panelHeight; /* 0x00F53F00 */
    const int32_t *resourceIconBase; /* 0x00F5681C */
    const EmpireWindowState *empire;
    const EmpireWindowOperations *empireOps;
    void (*drawEmpireControls)(void); /* 0x0052E6F0 */
    void (*drawEmpireDetails)(void); /* 0x0052EC50 */
    TextInputState *textInput;
    BitmapTextDrawState *bitmapText;
    const uint8_t *name; /* 0x00E38E74 */
    void (*drawCaret)(int32_t,int32_t,uint16_t); /* 0x00537140 */
} WindowExtensionsLive;
void UiResourceAvailabilityPanel(const WindowExtensionsLive *); /* 00559E10 */
void UiEmpireTradeWindow(const WindowExtensionsLive *); /* 0052D4E0 */
void UiNameEntryPanel(const WindowExtensionsLive *); /* 00520B90 */
