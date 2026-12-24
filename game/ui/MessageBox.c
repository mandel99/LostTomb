#include "ui/MessageBox.h"

enum { MessageBoxButtonTextGroup = 18 };

static int32_t ConfigureButtons(MessageBoxState *state, uint32_t type)
{
    static const int32_t labels[6][3] = {
        {3, 0, 0}, {3, 2, 0}, {10, 9, 11},
        {1, 0, 2}, {1, 0, 0}, {9, 2, 0}
    };
    static const int32_t results[6][3] = {
        {1, 0, 0}, {1, 2, 0}, {3, 4, 5},
        {6, 7, 2}, {6, 7, 0}, {4, 2, 0}
    };
    static const int32_t counts[6] = {1, 2, 3, 3, 2, 2};
    uint32_t style = type & 15u;
    int32_t index;

    if (style > 5u) style = 0;
    state->buttonCount = counts[style];
    for (index = 0; index < state->buttonCount; ++index) {
        state->buttons[index].label = labels[style][index];
        state->buttons[index].result = results[style][index];
    }
    return state->buttonCount;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x00538920. */
void MessageBoxSelect(MessageBoxState *state,
    int32_t selectedIndex)
{
    state->activated = 1;
    state->selectedIndex = selectedIndex;
}

int32_t MessageBoxDraw(MessageBoxState *state,
    const MessageBoxOperations *operations,
    const char *title, const char *body, uint32_t type)
{
    const int32_t middleX = state->screenWidth / 2;
    const int32_t middleY = state->screenHeight / 2;
    const int32_t bodyWidth = operations->measureText(
        operations->userData, body, state->bodyFont);
    const int32_t titleWidth = operations->measureText(
        operations->userData, title, state->titleFont);
    const int32_t textWidth = titleWidth > bodyWidth ?
        titleWidth : bodyWidth;
    const int32_t span = textWidth + 20;
    const int32_t left = middleX - span / 2;
    const int32_t top = middleY - 50;
    const int32_t panelUnits = span / 16; /* 0x00538940: total/16 */
    const int32_t count = ConfigureButtons(state, type);
    const int32_t buttonWidth = span / 3;
    const int32_t buttonY = middleY + 20;
    const int32_t buttonHeight = 25;
    int32_t buttonX = middleX - (buttonWidth / 2) * count;
    int32_t index;

    operations->drawPanel(operations->userData, left, top,
        panelUnits + 1, 7);
    operations->drawInnerPanel(operations->userData, left + 8, top + 5,
        panelUnits, 2);
    operations->drawCenteredText(operations->userData, title,
        left + 16, top + 10, span, state->titleDrawFont);
    operations->drawCenteredText(operations->userData, body,
        left + 5, top + 48, span - 10, state->bodyFont);

    for (index = 0; index < count; ++index) {
        MessageBoxButton *const button = &state->buttons[index];
        const uint32_t color = state->focusedButton == index + 1 ?
            UINT32_C(0xf800) : 0;
        operations->drawButtonLabel(operations->userData,
            MessageBoxButtonTextGroup, button->label,
            buttonX, buttonY + 8, buttonWidth, state->bodyFont);
        operations->drawButton(operations->userData, buttonX, buttonY,
            buttonWidth, buttonHeight, color);
        button->left = (int16_t)buttonX;
        button->top = (int16_t)buttonY;
        button->right = (int16_t)(buttonX + buttonWidth);
        button->bottom = (int16_t)(buttonY + buttonHeight);
        buttonX += buttonWidth;
    }
    if (state->activated == 0) return -1;
    return state->buttons[state->selectedIndex].result;
}

int32_t MessageBoxShow(MessageBoxModalState *state,
    const MessageBoxModalOperations *operations,
    const char *title, const char *body, uint32_t type)
{
    const uint8_t previousWindow = *state->currentWindowId;
    int32_t selected = 0;
    uint8_t finished = 0;

    *state->currentWindowId = UINT8_C(0x54);
    state->box->activated = 0;
    do {
        if (operations->hasMessage(operations->userData) != 0) {
            if (operations->getTranslateDispatch(
                    operations->userData) == 0) {
                *state->redrawRequest = 1;
                *state->currentWindowId = previousWindow;
                return selected;
            }
        } else if (*state->displayUnavailable == 0 &&
                *state->displayReady != 0) {
            selected = operations->runFrame(operations->userData,
                title, body, type);
            finished = (uint8_t)(selected != -1);
        } else {
            operations->waitMessage(operations->userData);
        }
        /* Native 00538D70: the close request is served before the loop
           test, also after the frame that chose a button. */
        if (*state->postCloseRequested == 1) {
            operations->postClose(operations->userData);
            *state->postCloseRequested = 0;
        }
    } while (!finished);
    *state->currentWindowId = previousWindow;
    *state->redrawRequest = 1;
    return selected;
}
