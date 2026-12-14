#include "ui/MessageActions.h"
#include "ui/WindowIds.h"
#include "core/MemoryFill.h"
#include "ui/RichText.h"

#include <stddef.h>

_Static_assert(sizeof(MenuMessageRecord) == 48,
    "native menu message record size");
_Static_assert(offsetof(MenuMessageRecord, message) == 10 &&
    offsetof(MenuMessageRecord, read) == 14 &&
    offsetof(MenuMessageRecord, templateId) == 16,
    "native menu message record fields");
_Static_assert(sizeof(MessageInputRow) == 20,
    "native message input row size");

void MessageDialogShow(MessageDialogOpenState *state,
    int32_t messageId, uint32_t parameter, uint8_t hasPhrases)
{
    *state->hasPhrases = hasPhrases;
    if (hasPhrases == 0) {
        *state->phraseCount = 0;
    } else {
        *state->phraseCount = state->messages[*state->shownIndex].native26;
    }

    MemoryFillBytes(state->dialogWordsA, 200u * 4u, 0);
    MemoryFillBytes(state->dialogWordsB, 200u * 4u, 0);
    *state->messageId = messageId;
    *state->messageParameter = parameter;
    *state->dialogStateAae0 = 0;
    *state->dialogStateB130 = 0;
    *state->dialogStateB138 = 0;
    *state->dialogVisible = state->layouts[messageId].mediaOffset != 0u;
    if (*state->event54Popup != 1u) *state->dialogVisible = 0;
    *state->dialogStateB12c = 0;

    RichTextResetLinks(state->richText);
    *state->redrawRequested = 1;
    *state->previousWindowId = *state->currentWindowId;
    *state->currentWindowId = WindowMessageDialog;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004B3320. */
int32_t MessageCountEmptySlots(const int16_t slots[1000])
{
    int32_t count = 0;
    for (int32_t index = 1; index < 1000; ++index)
        if (slots[index] == 0) ++count;
    return count;
}

/* Complete zero-callee C translation of Pharaoh.exe 0x004C7F70. */
int32_t MessageInputHitTest(uint8_t active,
    const MessageInputRow *rows, int32_t count,
    int32_t mouseX, int32_t mouseY)
{
    if (active != 0) {
        for (int32_t index = 0; index < count; ++index) {
            const MessageInputRow *row = &rows[index];
            if (row->top <= mouseY && mouseY <= row->bottom &&
                row->left <= mouseX && mouseX <= row->right)
                return row->value;
        }
    }
    return -1;
}

void MessageDialogClose(MessageDialogCloseState *state)
{
    if (state->showVideo != 0) state->stopVideo(state->userData);
    state->showVideo = 0;
    state->currentWindow = state->previousWindow;
    state->messageCategory = 0;
    state->redrawRequested = 1;
}

void MenuMessageTen(MenuMessageState *state)
{
    state->closeMessagePanel(state->userData);
    state->showMessage(state->userData, 10, 0, 0);
}

void MenuMessageGoTo(MenuMessageState *state)
{
    MenuMessageRecord *event = &state->messages[state->selectedDetail];
    const uint16_t category = state->messageCategory(state->userData,
        state->activeMessageId);
    uint32_t tile = event->second;
    if (category == 7u) {
        const uint32_t located = state->groupTile(state->userData,
            (int32_t)event->first);
        if ((int32_t)located > 0) tile = located;
    }
    if ((int32_t)tile > 0 && (int32_t)tile < 0xcb10)
        state->goToTile(state->userData, tile);
    state->currentScreen = 1;
    state->redrawRequested = 1;
}

void MenuMessageHelp(MenuMessageState *state)
{
    state->showMessage(state->userData, 34, 0, 0);
    state->redrawRequested = 1;
}

void MenuMessageScroll(MenuMessageState *state)
{
    if (state->buttonParameter == 0u) {
        if (state->scrollIndex > 0) --state->scrollIndex;
    } else if (state->buttonParameter == 1u &&
        state->scrollIndex < state->visibleCount) {
        ++state->scrollIndex;
    }
    state->scrollReset = 0;
    state->redrawRequested = 1;
}

void MenuMessageOpen(MenuMessageState *state)
{
    int32_t selected = (int32_t)((uint32_t)state->scrollIndex +
        state->buttonParameter);
    MenuMessageRecord *event;
    uint8_t templated;
    state->selectedMessage = selected;
    state->selectedDetail = selected;
    if (selected >= state->messageCount) return;
    event = &state->messages[selected];
    event->read = 1;
    state->messageKind = (uint32_t)(int32_t)event->kind;
    state->messageSource = event->source;
    state->messageFirst = event->first;
    state->messageSecond = event->second;
    state->currentMessage = event->message;
    state->prepareMessage(state->userData, state->currentMessage);
    selected = state->selectedMessage;
    templated = state->messages[selected].templateId >= 0;
    state->showMessage(state->userData, state->currentMessage, 0,
        templated);
}

void MenuMessageDelete(MenuMessageState *state)
{
    const int32_t selected = (int32_t)((uint32_t)state->scrollIndex +
        state->buttonParameter);
    state->selectedMessage = selected;
    if (selected >= state->messageCount) return;
    state->messages[selected].message = 0;
    state->sortMessages(state->userData);
    if (state->scrollIndex >= state->visibleCount) --state->scrollIndex;
    if (state->scrollIndex < 0) state->scrollIndex = 0;
    state->redrawRequested = 1;
}

void MenuMessageDeleteRead(MenuMessageState *state)
{
    int32_t index;
    for (index = 0; index < 999; ++index) {
        MenuMessageRecord *event = &state->messages[index];
        const int16_t message = event->message;
        if (message != 0 && event->read != 0 &&
            state->messageCategory(state->userData, message) != 4u) {
            event->message = 0;
        }
    }
    state->sortMessages(state->userData);
    if (state->scrollIndex >= state->visibleCount)
        state->scrollIndex = state->visibleCount - 1;
    if (state->scrollIndex < 0) state->scrollIndex = 0;
    state->redrawRequested = 1;
}

void MenuOverlaySelect(MenuMessageState *state)
{
    const uint32_t value =
        state->overlayValues[state->overlayGroup * 30u +
            state->buttonParameter];
    if (value != 0u) {
        state->overlaySecondary = 0;
        state->currentOverlay = value;
    }
    state->currentScreen = 1;
    state->redrawRequested = 1;
    state->refreshOverlay(state->userData);
}
