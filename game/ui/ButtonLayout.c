#include "ui/ButtonLayout.h"

#include "ui/WindowLayoutKey.h"

#include <stddef.h>
#include <stdint.h>

_Static_assert(offsetof(UiLayoutEntry, lists) == 0 &&
    offsetof(UiLayoutEntry, buttonsInitialized) == 0x0c,
    "native 004D6740 entry list/flag offsets");

enum {
    ButtonLayoutClipSize = 6,
    ButtonLayoutHighlightMode = 2,
    ButtonLayoutStyle = 0,
    ButtonLayoutColor = 0xffff
};

static int32_t WrapAdd(int32_t left, int32_t right)
{
    const uint32_t resultBits = (uint32_t)left + (uint32_t)right;
    if ((resultBits & UINT32_C(0x80000000)) != 0) {
        return (int32_t)((int64_t)resultBits - INT64_C(0x100000000));
    }
    return (int32_t)resultBits;
}

/* Complete hot-C translation of native 0x004D6090. */
void UiLayoutHighlight(LayoutHighlightState *state,
    int32_t kind, int32_t x, int32_t y, int32_t width, int32_t height,
    int32_t baseX, int32_t baseY, int32_t offsetX, int32_t offsetY)
{
    const int32_t screenX = WrapAdd(baseX, offsetX);
    const int32_t screenY = WrapAdd(baseY, offsetY);
    if (kind != state->editMode || screenX >= state->mouseX ||
        state->mouseX >= WrapAdd(screenX, width) ||
        screenY >= state->mouseY ||
        state->mouseY >= WrapAdd(screenY, height)) return;
    state->clearHighlight(state->userData);
    state->markedX = baseX;
    state->markedKeyX = (int32_t)((uint32_t)x - (uint32_t)offsetX);
    state->markedKeyY = (int32_t)((uint32_t)y - (uint32_t)offsetY);
    state->markedY = baseY;
    state->markedWidth = width;
    state->markedHeight = height;
    state->drawBorder(state->userData, 1, screenX, screenY,
        width, height, 0xffff);
    state->drawBorder(state->userData, 0, screenX, screenY,
        width, height, 0xffff);
}

int32_t UiLayoutButtons(ButtonLayoutState *state,
    const ButtonLayoutOperations *operations,
    int32_t originX, int32_t originY,
    GenericButton *buttons, int32_t buttonCount,
    int32_t buttonIndex)
{
    const int32_t layoutKey = UiLayoutWindowKey(
        state->windowKey, state->windowSevenLayoutBase);
    (void)buttonCount;
    if (state->actualEntriesByKey != 0) {
        UiLayoutEntry *const entry =
            &state->actualEntriesByKey[layoutKey];
        if (entry->buttonsInitialized == 0) {
            MenuButtonsInitializeActual(buttons, entry->lists[1]);
            entry->buttonsInitialized = 1;
            return 0;
        }
    } else {
        MenuLayoutSlot *const slot = &state->slotsByKey[layoutKey];
        if (slot->initialized == 0) {
            MenuButtonsInitialize(buttons, slot->node);
            slot->initialized = 1;
            return 0;
        }
    }
    if (buttonIndex == 0) {
        return 0;
    }

    const GenericButton *const button = &buttons[buttonIndex - 1];
    if (state->highlightMode == ButtonLayoutHighlightMode) {
        const int32_t left = button->bounds.left;
        const int32_t top = button->bounds.top;
        const int32_t width =
            (int32_t)button->bounds.right - button->bounds.left;
        const int32_t height =
            (int32_t)button->bounds.bottom - button->bounds.top;
        const int32_t highlightX = WrapAdd(originX, left);
        const int32_t highlightY = WrapAdd(originY, top);

        operations->setClipRectangle(operations->context, 0, 0,
            ButtonLayoutClipSize,
            ButtonLayoutClipSize);
        state->selectedButton = button;
        state->selectedButtonIndex = buttonIndex;
        state->selectedLeft = left;
        state->selectedTop = top;
        state->selectedWidth = width;
        state->selectedHeight = height;
        state->highlightedButtonIndex = buttonIndex;
        state->highlightAuxiliaryState = 0;

        operations->drawHighlightRectangle(operations->context,
            ButtonLayoutStyle, highlightX, highlightY,
            width, height, ButtonLayoutColor);
    }

    return buttonIndex;
}
