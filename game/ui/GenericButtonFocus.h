#pragma once

#include <stdint.h>
#include <string.h>

#include "ui/MainMenu.h"
#include "ui/GenericButtonInput.h"

typedef struct GenericButtonFocusState {
    int32_t hitMouseY; /* 0x00E38E28 */
    int32_t hitMouseX; /* 0x00E38E2C */
} GenericButtonFocusState;

typedef struct ImageButtonRecord {
    int16_t x;
    int16_t y;
    int16_t width;
    int16_t height;
    int16_t trigger;
    int16_t imageGroup;
    int16_t imageOffset;
    uint8_t reserved[2];
    uint8_t leftAction[4];  /* address token of the left click */
    uint8_t rightAction[4];
    uint8_t enabled;
    uint8_t activationTicks;
    uint8_t pressed;
    uint8_t animation;
    uint8_t primaryParameter[4];
    uint8_t secondaryParameter[4];
} ImageButtonRecord;

/* The DWORD value of a four-byte action or parameter field. */
static inline uint32_t ImageButtonField(const uint8_t field[4])
{
    uint32_t value;
    memcpy(&value, field, sizeof value);
    return value;
}

typedef struct ImageButtonDrawState {
    const int32_t *spriteGroupBases; /* 0x00F55BB4 */
    int32_t *drawX; /* 0x00D3B5E0 */
    int32_t *drawY; /* 0x00D3B5DC */
    int32_t *activeSpriteImage; /* 0x00D3B5C0 */
    uint8_t *uiRedraw; /* 0x00E38DC9 */
    const uint8_t *windowRedrawRequested; /* 0x00E38DCA */
    uint8_t *forceRefresh; /* 0x00E38DC8 */
    /* 0x0053E590, receiver 0x00F55BB0 */
    void (*drawSprite)(void *userData, int32_t image,
        int32_t x, int32_t y);
    void *userData;
} ImageButtonDrawState;

typedef struct SquareButtonRecord {
    int16_t x;
    int16_t y;
    int16_t image;
    int16_t size;
    uint32_t callbackToken;
    uint8_t pressed;
    uint8_t countdown;
    uint8_t repeat;
    uint8_t trigger;
    uint32_t primaryParameter;
    uint32_t secondaryParameter;
} SquareButtonRecord;

typedef uint32_t (*SquareButtonClock)(void *userData);
typedef void (*SquareButtonDispatch)(
    void *userData, uint32_t callbackToken);

typedef struct SquareButtonInputState {
    uint32_t lastRepeatTick; /* 0x00705690 */
    int32_t cursorX; /* 0x00E38E34 */
    int32_t cursorY; /* 0x00E38E30 */
    int32_t editorMapPreview; /* 0x00605A38 */
    uint8_t currentWindowId; /* 0x00E38DDA */
    uint32_t editorMode; /* 0x00605A3C */
    uint8_t leftWentDown; /* 0x00E38E03 */
    uint8_t leftClicked; /* 0x00E38E02 */
    uint8_t leftDown; /* 0x00E38E00 */
    const uint8_t *repeatSchedule; /* 0x005C9268 */
    int32_t focusedBuilding; /* 0x007056B8 */
    uint32_t primaryParameter; /* 0x00D3B198 */
    uint32_t secondaryParameter; /* 0x00D3B194 */
    uint32_t repeatValue; /* 0x00D3B190 */
    SquareButtonClock clock; /* timeGetTime, IAT 0x0056F22C */
    SquareButtonDispatch dispatch;
    void *userData;
} SquareButtonInputState;

typedef struct MenuBarFocusRecord {
    int16_t left;
    int16_t right;
    int16_t top;
    int16_t menuId;
    uint8_t reserved[8];
} MenuBarFocusRecord;

/* Native16-byte menu-item view. Focus/draw observe these two signed WORDs;
 * callback/parameter bytes stay opaque until their own consumers are bound. */
typedef struct MenuDropdownRow {
    int16_t relativeY,textEntry;
    uint8_t reserved[8];
    uint8_t parameter[4];
} MenuDropdownRow;
typedef struct MenuDropdownFocusContext {
    const int32_t *cursorX; /* 0x00E38E34, logical, not the screen cursor */
    const int32_t *cursorY; /* 0x00E38E30 */
    const uint32_t *selectedHeader; /* 0x00705730 */
    const int32_t *columnWidths; /* 0x00E945D0, read through 0x004D5F60 */
} MenuDropdownFocusContext;
/* Complete00426150; source index, width multiply and coordinates wrap32. */
int32_t MenuDropdownFocus(const MenuDropdownFocusContext *,
    const MenuDropdownRow *,int32_t count,int32_t x,int32_t y);

typedef struct ButtonHitState {
    int32_t hitMouseX;
    int32_t hitMouseY;
    int32_t focusedId;
} ButtonHitState;

/* Host form of 0x00426450 over packed rectangles. Returns the first hit
   button as a one-based index and updates hitMouseY/x only on a hit. */
int32_t GenericRectsGetFocus(
    int32_t originX, int32_t originY,
    const MenuRect *rectangles, int32_t rectangleCount,
    int32_t cursorX, int32_t cursorY,
    GenericButtonFocusState *focusState);
/* Pharaoh.exe 0x00426450 over the native 0x1C-byte button records; the
   cursor is the native 0x00E38E34/0x00E38E30 pair. */
int32_t GenericButtonsGetFocus(int32_t originX,int32_t originY,
    const GenericButton *buttons,int32_t count,int32_t cursorX,int32_t cursorY,
    GenericButtonFocusState *state);
void ImageButtonsClearRadio(
    ImageButtonRecord *buttons, int32_t buttonCount,
    uint8_t *redrawRequested);
void ImageButtonsDecay(
    ImageButtonRecord *buttons, int32_t buttonCount,
    uint8_t *redrawRequested);
void ImageButtonsDraw(int32_t originX, int32_t originY,
    ImageButtonRecord *buttons, int32_t buttonCount,
    ImageButtonDrawState *state);
void ImageButtonsSetTooltip(int32_t originX, int32_t originY,
    const ImageButtonRecord *buttons, int32_t buttonCount,
    int32_t firstTooltipId, int32_t cursorX, int32_t cursorY,
    ButtonHitState *hitState);
void SquareButtonsGetFocus(int32_t originX, int32_t originY,
    const SquareButtonRecord *buttons, int32_t buttonCount,
    int32_t firstButtonId, int32_t cursorX, int32_t cursorY,
    ButtonHitState *hitState);
int32_t SquareButtonsHandleMouse(
    int32_t originX, int32_t originY,
    SquareButtonRecord *buttons, int32_t buttonCount,
    SquareButtonInputState *state);
int32_t MenuBarFocus(const MenuBarFocusRecord *entries,
    int32_t entryCount, int32_t cursorX, int32_t cursorY);
/* Native 0x00504630 reads the building info origin cells itself. */
void BuildingInfoDrawPalaceForeground(
    const int32_t *buildingInfoX, const int32_t *buildingInfoY,
    SquareButtonRecord taxArrowButtons[2],
    ButtonHitState *hitState,
    SquareButtonInputState *inputState);
void BuildingInfoDrawAdvisorButtons(
    int32_t buildingInfoX, int32_t buildingInfoY,
    int32_t buildingInfoHeight, const int32_t shown[15],
    const uint8_t tutorialFlags[15],
    ImageButtonRecord *const tutorialButtons[15],
    ImageButtonDrawState *drawState);
