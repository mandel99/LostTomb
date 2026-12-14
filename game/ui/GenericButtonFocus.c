#include "ui/GenericButtonFocus.h"
#include "ui/WindowIds.h"
#include "ui/WindowLayoutKey.h"

#include <stdint.h>
#include <stddef.h>

_Static_assert(sizeof(ImageButtonRecord) == 0x24 &&
    offsetof(ImageButtonRecord, trigger) == 8 &&
    offsetof(ImageButtonRecord, imageGroup) == 0x0a &&
    offsetof(ImageButtonRecord, imageOffset) == 0x0c &&
    offsetof(ImageButtonRecord, enabled) == 0x18 &&
    offsetof(ImageButtonRecord, activationTicks) == 0x19 &&
    offsetof(ImageButtonRecord, pressed) == 0x1a &&
    offsetof(ImageButtonRecord, animation) == 0x1b,
    "native image-button record layout");
_Static_assert(sizeof(SquareButtonRecord) == 0x18,
    "native square-button record layout");
_Static_assert(sizeof(MenuBarFocusRecord) == 0x10,
    "native menu-bar focus record layout");

static int32_t SignedDwordFromBits(uint32_t bits)
{
    if ((bits & UINT32_C(0x80000000)) != 0) {
        return (int32_t)((int64_t)bits - INT64_C(0x100000000));
    }
    return (int32_t)bits;
}

static int32_t WrapAdd(int32_t left, int32_t right)
{
    return SignedDwordFromBits((uint32_t)left + (uint32_t)right);
}

static int32_t FocusRectangle(const MenuRect *r,int32_t originX,
    int32_t originY,int32_t cursorX,int32_t cursorY,GenericButtonFocusState *s)
{
    if(WrapAdd(originX,r->left)<=cursorX&&cursorX<WrapAdd(originX,r->right)&&
       WrapAdd(originY,r->top)<=cursorY&&cursorY<WrapAdd(originY,r->bottom)) {
        s->hitMouseY=cursorY;s->hitMouseX=cursorX;return 1;
    }
    return 0;
}

int32_t GenericRectsGetFocus(int32_t originX,int32_t originY,
    const MenuRect *rectangles,int32_t count,int32_t cursorX,int32_t cursorY,
    GenericButtonFocusState *state)
{
    for(int32_t i=0;i<count;++i)
        if(FocusRectangle(&rectangles[i],originX,originY,cursorX,cursorY,state))return i+1;
    return 0;
}

/* Same native focus algorithm over the mutable typed button owner. Its
 * bounds can be changed by real4D66F0 layout initialization after first focus;
 * immutable PE geometry must not replace those later native reads. */
int32_t GenericButtonsGetFocus(int32_t originX,int32_t originY,
    const GenericButton *buttons,int32_t count,int32_t cursorX,int32_t cursorY,
    GenericButtonFocusState *state)
{
    for(int32_t i=0;i<count;++i)
        if(FocusRectangle(&buttons[i].bounds,originX,originY,cursorX,cursorY,state))return i+1;
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00425B50. */
void ImageButtonsClearRadio(
    ImageButtonRecord *buttons, int32_t buttonCount,
    uint8_t *redrawRequested)
{
    int32_t index;
    for (index = 0; index < buttonCount; ++index) {
        if (buttons[index].activationTicks != 0 &&
            buttons[index].trigger == 2) {
            buttons[index].activationTicks = 0;
            *redrawRequested = 1;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00425B80. */
void ImageButtonsDecay(
    ImageButtonRecord *buttons, int32_t buttonCount,
    uint8_t *redrawRequested)
{
    int32_t index;
    for (index = 0; index < buttonCount; ++index) {
        ImageButtonRecord *button = &buttons[index];
        if (button->activationTicks != 0 &&
            (button->trigger == 4 || button->trigger == 6) &&
            --button->activationTicks == 0) {
            button->activationTicks = 0;
            *redrawRequested = 1;
        }
    }
}

/* Complete one-callee C translation of Pharaoh.exe 0x00425730. */
void ImageButtonsDraw(int32_t originX, int32_t originY,
    ImageButtonRecord *buttons, int32_t buttonCount,
    ImageButtonDrawState *state)
{
    for (int32_t index = 0; index < buttonCount; ++index) {
        ImageButtonRecord *const button = &buttons[index];
        uint32_t variant;
        *state->drawX = WrapAdd(originX, button->x);
        *state->drawY = WrapAdd(originY, button->y);
        *state->activeSpriteImage =
            state->spriteGroupBases[button->imageGroup * 2] +
            button->imageOffset;
        if (*state->uiRedraw == 0 &&
            *state->windowRedrawRequested == 0 &&
            button->animation == 0) {
            continue;
        }
        if (button->enabled == 0) {
            *state->activeSpriteImage += 3;
        } else if (button->animation == 0) {
            if (button->activationTicks == 0) {
                if (button->pressed != 0) ++*state->activeSpriteImage;
            } else {
                if (button->activationTicks == 20) *state->forceRefresh = 1;
                *state->activeSpriteImage += 2;
            }
        } else {
            uint8_t phase = (uint8_t)(button->animation >> 2);
            variant = button->animation & 3u;
            if (phase == 0) {
                variant = (variant != 2u) + 1u;
                phase = 16;
            }
            button->animation = (uint8_t)(
                ((uint32_t)(phase + 63u) * 4u) | variant);
            *state->activeSpriteImage += (int32_t)variant - 1;
        }
        state->drawSprite(state->userData, *state->activeSpriteImage,
            *state->drawX, *state->drawY);
    }
}

/* Complete C translation of Pharaoh.exe 0x00425BC0. */
void ImageButtonsSetTooltip(int32_t originX, int32_t originY,
    const ImageButtonRecord *buttons, int32_t buttonCount,
    int32_t firstTooltipId, int32_t cursorX, int32_t cursorY,
    ButtonHitState *hitState)
{
    int32_t index;
    for (index = 0; index < buttonCount; ++index) {
        const ImageButtonRecord *button = &buttons[index];
        const int32_t left = WrapAdd(originX, button->x);
        const int32_t top = WrapAdd(originY, button->y);
        if (left <= cursorX && cursorX < WrapAdd(left, button->width) &&
            top <= cursorY && cursorY < WrapAdd(top, button->height)) {
            hitState->hitMouseX = cursorX;
            hitState->hitMouseY = cursorY;
            hitState->focusedId = firstTooltipId + index;
            return;
        }
    }
}

/* Complete C translation of Pharaoh.exe 0x00425E80. */
void SquareButtonsGetFocus(int32_t originX, int32_t originY,
    const SquareButtonRecord *buttons, int32_t buttonCount,
    int32_t firstButtonId, int32_t cursorX, int32_t cursorY,
    ButtonHitState *hitState)
{
    int32_t index;
    for (index = 0; index < buttonCount; ++index) {
        const SquareButtonRecord *button = &buttons[index];
        const int32_t left = WrapAdd(originX, button->x);
        const int32_t top = WrapAdd(originY, button->y);
        if (left <= cursorX && cursorX < WrapAdd(left, button->size) &&
            top <= cursorY && cursorY < WrapAdd(top, button->size)) {
            hitState->hitMouseX = cursorX;
            hitState->hitMouseY = cursorY;
            hitState->focusedId = firstButtonId + index;
            return;
        }
    }
}

static void LocalSquareButtonDispatch(SquareButtonInputState *state,
    const SquareButtonRecord *button)
{
    state->primaryParameter = button->primaryParameter;
    state->secondaryParameter = button->secondaryParameter;
    state->dispatch(state->userData, button->callbackToken);
}

/* Complete typed translation of Pharaoh.exe 0x00425C40. */
int32_t SquareButtonsHandleMouse(
    int32_t originX, int32_t originY,
    SquareButtonRecord *buttons, int32_t buttonCount,
    SquareButtonInputState *state)
{
    uint32_t now = state->clock(state->userData);
    const int32_t repeatTick =
        (int32_t)(now - state->lastRepeatTick) >= 30;
    int32_t index;
    if (repeatTick) state->lastRepeatTick = now;

    for (index = 0; index < buttonCount; ++index) {
        SquareButtonRecord *button = &buttons[index];
        if (button->countdown != 0) {
            --button->countdown;
            if (button->countdown == 0) {
                button->pressed = 1;
                button->repeat = 0;
                if (button->trigger == 5)
                    LocalSquareButtonDispatch(state, button);
            }
        } else {
            button->repeat = 0;
        }
        if (button->trigger == 3) button->pressed = 0;
    }

    for (index = 0; index < buttonCount; ++index) {
        SquareButtonRecord *button = &buttons[index];
        const int32_t left = WrapAdd(originX, button->x);
        const int32_t top = WrapAdd(originY, button->y);
        if (left > state->cursorX ||
            WrapAdd(left, button->size) <= state->cursorX ||
            top > state->cursorY ||
            WrapAdd(top, button->size) <= state->cursorY) continue;

        if (state->editorMapPreview > 0 &&
            state->currentWindowId == WindowCity && state->editorMode == 1)
            state->focusedBuilding = 21;

        if (button->trigger == 4) {
            if (state->leftWentDown != 0 || state->leftClicked != 0) {
                button->pressed = 1;
                button->countdown = 3;
                button->repeat = 0;
                state->repeatValue = 0;
                LocalSquareButtonDispatch(state, button);
                return index + 1;
            }
            if (state->leftDown == 0) return 0;
            button->countdown = 3;
            if (!repeatTick) return 0;
            ++button->repeat;
            if (button->repeat >= 48) button->repeat = 47;
            else if (button->repeat < 8 ||
                     state->repeatSchedule[button->repeat] == 0) return 0;
            state->repeatValue = button->repeat;
            LocalSquareButtonDispatch(state, button);
            return index + 1;
        }
        if (button->trigger == 2) {
            button->countdown = 1;
            if (button->repeat == 0) {
                button->pressed ^= 1;
                LocalSquareButtonDispatch(state, button);
            }
            return index + 1;
        }
        if (button->trigger == 5) {
            if (state->leftWentDown == 0 && state->leftClicked == 0)
                return 0;
            button->countdown = 10;
            button->pressed = 1;
            return index + 1;
        }
    }
    return 0;
}

/* Complete C translation of Pharaoh.exe 0x00426100. */
int32_t MenuBarFocus(const MenuBarFocusRecord *entries,
    int32_t entryCount, int32_t cursorX, int32_t cursorY)
{
    int32_t index;
    for (index = 0; index < entryCount; ++index) {
        if (entries[index].left <= cursorX && cursorX < entries[index].right &&
            entries[index].top <= cursorY &&
            cursorY < entries[index].top + 12) return index + 1;
    }
    return 0;
}

/* Complete two-callee C translation of Pharaoh.exe 0x00504630. */
void BuildingInfoDrawPalaceForeground(
    const int32_t *buildingInfoX, const int32_t *buildingInfoY,
    SquareButtonRecord taxArrowButtons[2],
    ButtonHitState *hitState,
    SquareButtonInputState *inputState)
{
    SquareButtonsGetFocus(*buildingInfoX + 226,
        *buildingInfoY - 37, taxArrowButtons, 2, 10,
        inputState->cursorX, inputState->cursorY, hitState);
    (void)SquareButtonsHandleMouse(*buildingInfoX + 226,
        *buildingInfoY - 37, taxArrowButtons, 2, inputState);
}

/* Complete one-callee C translation of Pharaoh.exe 0x00515BF0. */
void BuildingInfoDrawAdvisorButtons(
    int32_t buildingInfoX, int32_t buildingInfoY,
    int32_t buildingInfoHeight, const int32_t shown[15],
    const uint8_t tutorialFlags[15],
    ImageButtonRecord *const tutorialButtons[15],
    ImageButtonDrawState *drawState)
{
    const uint32_t yOffset =
        (uint32_t)buildingInfoHeight * 16u - 40u;
    uint32_t xOffset = 0;
    *drawState->uiRedraw = 1;
    for (int32_t advisor = 0; advisor < 15; ++advisor) {
        if (shown[advisor] != 0 && tutorialFlags[advisor] != 0) {
            const int32_t x = SignedDwordFromBits(
                (uint32_t)buildingInfoX + 40u + xOffset);
            const int32_t y = SignedDwordFromBits(
                (uint32_t)buildingInfoY + yOffset);
            ImageButtonsDraw(
                x, y, tutorialButtons[advisor], 1, drawState);
            xOffset += 27u;
        }
    }
    *drawState->forceRefresh = 0;
}

/* Complete native00426150, reusing mixed Unit00415 with typed live cells. */
int32_t MenuDropdownFocus(const MenuDropdownFocusContext *c,
    const MenuDropdownRow *items,int32_t count,int32_t x,int32_t y)
{
    _Static_assert(sizeof(MenuDropdownRow)==16,"native menu-item stride");
    int32_t cursorX=*c->cursorX;
    for(int32_t index=0;index<count;++index) {
        const int32_t top=WrapAdd(WrapAdd(items[index].relativeY,30),y);
        if(x<=cursorX) {
            const int32_t column=SignedDwordFromBits(*c->selectedHeader-1u);
            const int32_t width=UiLayoutColumnWidth(c->columnWidths,column);
            cursorX=*c->cursorX; /* native reload after the actual getter */
            const int32_t right=WrapAdd(x,SignedDwordFromBits((uint32_t)width*16u));
            if(cursorX<right && top<=*c->cursorY && *c->cursorY<WrapAdd(top,15))
                return index+1;
        }
    }
    return 0;
}
